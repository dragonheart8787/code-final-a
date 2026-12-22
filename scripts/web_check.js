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
  check('沒有 JavaScript 錯誤', errors.length === 0, errors);

  await browser.close();
  console.log(`failed: ${failed}`);
  process.exit(failed ? 1 : 0);
})();
