// 用 Chromium 實際開啟 web/index.html 檢查本次修改。
// 用法：node scripts/web_check.js [截圖輸出路徑]（需要 playwright 套件）
const path = require('path');
const { pathToFileURL } = require('url');
const { chromium } = require('playwright');

let failed = 0;
function check(name, ok, detail) {
  if (!ok) failed++;
  console.log(`${ok ? 'PASS' : 'FAIL'}  ${name}${detail === undefined ? '' : '  -> ' + JSON.stringify(detail)}`);
}

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1400, height: 1000 } });
  const errors = [];
  page.on('pageerror', (e) => errors.push(e.message));
  await page.goto(pathToFileURL(path.join(__dirname, '..', 'web', 'index.html')).href);

  const counts = () => page.evaluate(() => [1, 2, 3, 4].map((t) => grid.filter((a) => a && a.type === t).length));
  const apply = async (p, c) => {
    await page.fill('#producers', String(p));
    await page.fill('#consumers', String(c));
    await page.click('#apply');
  };
  const stepTo = async (target) => {
    while ((await page.evaluate(() => turn)) < target) await page.click('#step');
  };

  check('持續模擬模式預設關閉', !(await page.isChecked('#sustain')));
  await apply(0, 0);
  await stepTo(2);
  check('輸入 0/0 維持 0/0', (await counts()).every((n) => n === 0), await counts());

  await page.check('#sustain');
  check('手動開啟持續模式仍會各補 20', JSON.stringify((await counts()).slice(0, 2)) === '[20,20]', await counts());
  await page.uncheck('#sustain');

  const cardText = await page.textContent('.stats');
  const rulesText = await page.textContent('.rules');
  check('繁殖說明統一為第 4 回合',
    cardText.includes('第 4 回合嘗試繁殖') && rulesText.includes('第 4 回合嘗試繁殖') &&
    !cardText.includes('每 4 個時間單位') && !rulesText.includes('每經過三個回合後'));

  check('基本版不顯示屍體圖例', !(await page.isVisible('#corpseLegend')));
  await apply(0, 100);
  await stepTo(4);
  check('基本版消費者第 4 回合死亡且不留屍體', (await counts())[1] === 0 && (await counts())[3] === 0, await counts());

  await page.selectOption('#mode', 'extended');
  await page.fill('#decomposers', '0');
  await apply(0, 100);
  check('擴充版顯示屍體圖例', await page.isVisible('#corpseLegend'));
  await stepTo(3);
  check('第 3 回合消費者仍活著', (await counts())[1] === 100, await counts());
  await stepTo(4);
  check('第 4 回合死亡並留下屍體', (await counts())[1] === 0 && (await counts())[3] === 100, await counts());
  const drawn = () => page.evaluate(() => {
    const ctx = document.querySelector('#world').getContext('2d');
    let cells = 0;
    for (let y = 0; y < 24; y++)
      for (let x = 0; x < 80; x++) {
        const d = ctx.getImageData(x * 20 + 10, y * 20 + 10, 1, 1).data;
        if (d[0] === 0xc3 && d[1] === 0xcc && d[2] === 0xd6) cells++;
      }
    return cells;
  });
  check('100 個屍體都畫出淡灰色符號', (await drawn()) === 100, await drawn());
  if (process.argv[2]) await page.screenshot({ path: process.argv[2] });
  await stepTo(16);
  check('屍體到期後消失', (await counts())[3] === 0 && (await drawn()) === 0, await counts());
  // 生產者：每回合先移動（含繁殖回合），再嘗試繁殖。直接擺放單一生產者在中央。
  await page.selectOption('#mode', 'base');
  await apply(0, 0);
  const origin = 12 * 80 + 40;
  const moved = await page.evaluate((origin) => {
    const trials = 2000;
    let originEmpty = 0, always2 = true;
    for (let k = 0; k < trials; k++) {
      grid = Array(1920).fill(null);
      grid[origin] = { type: 1, age: 3, hungry: 0, acted: false };
      update();
      if (grid.filter((a) => a && a.type === 1).length !== 2) always2 = false;
      if (!grid[origin]) originEmpty++;
    }
    return { rate: originEmpty / trials, always2 };
  }, origin);
  // 親代移走後，新生者有 1/8 機率放回原位，所以原位空著的機率是 7/8；舊規則是 0。
  check('繁殖回合先移動再繁殖（原位空著約 7/8）',
    moved.always2 && moved.rate > 0.85 && moved.rate < 0.9, moved);

  const series = await page.evaluate((origin) => {
    const bad = [];
    for (let k = 0; k < 50; k++) {
      grid = Array(1920).fill(null);
      grid[origin] = { type: 1, age: 0, hungry: 0, acted: false };
      for (let t = 1; t <= 12; t++) {
        update();
        const n = grid.filter((a) => a && a.type === 1).length;
        const want = t < 4 ? 1 : t < 8 ? 2 : t < 12 ? 4 : 8;
        if (n !== want) bad.push([k, t, n]);
      }
    }
    return bad.slice(0, 5);
  }, origin);
  check('單一生產者第 4、8、12 回合是 2、4、8', series.length === 0, series);

  await page.selectOption('#mode', 'extended');
  await page.fill('#decomposers', '0');
  await apply(0, 0);
  const boosted = await page.evaluate((origin) => {
    grid = Array(1920).fill(null);
    nutrients = Array(1920).fill(0);
    grid[origin] = { type: 1, age: 0, hungry: 0, acted: false };
    nutrients[origin] = 12;
    update();
    return grid.filter((a) => a && a.type === 1).map((a) => a.age);
  }, origin);
  check('養分格加速規則不變（age 加 2）', JSON.stringify(boosted) === '[2]', boosted);

  // 長壽消費者：存活滿 12 回合改畫方形。方形的角落像素有顏色，圓形沒有。
  await page.selectOption('#mode', 'base');
  await apply(0, 0);
  const corner = (lived) => page.evaluate((lived) => {
    grid = Array(1920).fill(null);
    grid[12 * 80 + 40] = { type: 2, age: 0, hungry: 0, lived, acted: false };
    update();
    const i = grid.findIndex((a) => a && a.type === 2);
    const ctx = document.querySelector('#world').getContext('2d');
    const d = ctx.getImageData((i % 80) * 20 + 10 + 4, Math.floor(i / 80) * 20 + 10 + 4, 1, 1).data;
    return { lived: grid[i].lived, square: d[0] === 0xff && d[1] === 0x89 && d[2] === 0x79 };
  }, lived);
  const before12 = await corner(10);
  check('存活 11 回合仍是圓形', before12.lived === 11 && !before12.square, before12);
  const at12 = await corner(11);
  check('存活 12 回合改為方形', at12.lived === 12 && at12.square, at12);
  check('圖例列出長壽消費者', (await page.textContent('.legend')).includes('長壽消費者'));

  check('沒有 JavaScript 錯誤', errors.length === 0, errors);

  await browser.close();
  console.log(`failed: ${failed}`);
  process.exit(failed ? 1 : 0);
})();
