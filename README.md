# 小小生態系（Project A，接手組員版本）

> **本分支（`dev/fix-from-teammate`）是獨立於 `dev/classic` 的另一條開發路線，兩者沒有共同歷史。**
>
> - 來源 repo：<https://github.com/anne051925-create/ecosystem-simulation>
> - 原作者：Yun en（依原始 commit 的作者欄位）
> - 接手起點 commit：`04bc9e6b80914591ddcbc1882534af755cfd5b3e`
> - 原始程式 commit：`f93166ae31b9c85e8843b71ef53eb2a669640dcd`

本分支以組員的作品為起點修正問題。原作者的 README 與程式可在上面的起點 commit 查看。
`main` 分支的 `SPEC.md` 是開發任務書，其中只有第 3 節是老師的強制規格；本分支不含該檔。

生產者與消費者在 24×80 的地圖上移動、繁殖與死亡。作業主體是 C11 + ncurses 的終端機程式；
`web/index.html` 是額外的網頁版。

## 編譯

需要 C 編譯器與 ncurses 開發套件（Ubuntu：`sudo apt-get install libncurses-dev`）。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

沒有 CMake 時：

```sh
cc -std=c11 -Isrc src/ui.c src/sim.c src/input.c -lncurses -o ecosystem
```

| CMake 選項 | 預設 | 說明 |
|---|---|---|
| `ECOSIM_WITH_CURSES` | `ON` | 關閉後只編譯核心與測試。找不到 curses 時也只編譯這兩部分 |
| `ECOSIM_SANITIZE` | `OFF` | 開啟 AddressSanitizer 與 UBSan（GCC/Clang） |

Windows 搭配 PDCurses 編譯介面程式**尚未驗證**；CI 在 Windows 只編譯核心與測試。

## 執行

```sh
./build/ecosystem          # 亂數種子取目前時間
./build/ecosystem 42       # 指定種子，方便重現
```

依提示輸入「生產者 消費者」兩個數量，例如 `100 20`，總和最多 1920。
輸入錯誤會重新詢問，最多 5 次；遇到 EOF 直接結束。

## 操作

| 按鍵 | 功能 |
|---|---|
| 空白鍵 | 暫停或繼續 |
| `n` | 暫停時前進一回合 |
| `i` | 終端機少於 26 列時，開關資訊面板（開啟時會暫停，關閉後按空白鍵繼續） |
| `r` | 全部滅絕的結果畫面中，以相同初始數量重新開始 |
| `q` | 離開 |

符號：`*` 生產者、`C` 消費者。

終端機大小：26 列以上顯示地圖與狀態列；24 或 25 列只顯示完整地圖；
小於 24 列或 80 欄時顯示放大視窗的提示。

## 網頁版

用瀏覽器開啟 `web/index.html`。持續模擬模式預設關閉。
分解者擴充版中，屍體以淡灰色 ✕ 顯示。網頁版的規則與 C 版不完全相同，見 `docs/ASSUMPTIONS.md`。

## 檔案

| 路徑 | 內容 |
|---|---|
| `src/sim.c`、`src/sim.h` | 模擬規則（不使用 curses） |
| `src/input.c`、`src/input.h` | 輸入檢查（不使用 curses） |
| `src/ui.c` | curses 介面與主程式 |
| `tests/` | CTest 測試 |
| `scripts/pty_check.sh` | 用 tmux 檢查不同終端機大小（需要 tmux） |
| `scripts/web_check.js` | 用 Chromium 檢查網頁版（需要 playwright） |

## 文件

- [強制規格對照表](docs/REQUIREMENTS.md)
- [規則假設與已知限制](docs/ASSUMPTIONS.md)
- [測試報告](docs/TEST_REPORT.md)
- [開發紀錄](docs/DEVELOPMENT_LOG.md)
- [AI 使用揭露](docs/AI_DISCLOSURE.md)
