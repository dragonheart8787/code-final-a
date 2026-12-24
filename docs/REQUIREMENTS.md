# 老師強制規格對照表

來源：`main` 分支開發任務書 `SPEC.md` 的**第 3 節**（以 `git show origin/main:SPEC.md` 讀取）。
任務書其他章節不是老師的強制規格。第 4 節的暫定決策見 [ASSUMPTIONS.md](ASSUMPTIONS.md)。

本表只涵蓋 C 版（作業主體）。網頁版是額外功能。

**狀態**：「已驗證」表示有實際執行過的測試或腳本支持（本機 Linux；CI 另在 Linux 與 Windows 跑 CTest）；
其他一律「未驗證」。實際輸出見 [TEST_REPORT.md](TEST_REPORT.md)。
`pty_check` 指 `scripts/pty_check.sh`，是自動化的偽終端機執行，不是人工操作；CI 沒有跑它。

測試檔：`timing` = `tests/test_timing.c`，`strategy` = `tests/test_strategy.c`，
`input` = `tests/test_input.c`，`stress` = `tests/test_stress.c`。

## 3.1 模擬環境

| 編號 | 規格 | 實作位置 | 對應測試 | 狀態 |
|---|---|---|---|---|
| 1-1 | 地圖 24×80，共 1920 格 | `sim.h`：`MAP_ROWS`、`MAP_COLS` | `timing`：`borders`、`full_map_producers`；`pty_check` 第 2、3 項 | 已驗證 |
| 1-2 | 每格最多一個生物 | `sim.h`：`World.cell`（每格一個元素） | `timing`：`populate_counts`；`stress`。由資料結構保證 | 已驗證 |
| 1-3 | 用二維陣列管理地圖 | `sim.h`：`Cell cell[MAP_ROWS][MAP_COLS]` | 所有核心測試都使用此陣列 | 已驗證 |
| 1-4 | 開始時輸入生產者與消費者數量 | `input.c`：`read_counts`、`parse_counts`；`ui.c`：`main` | `input`；`pty_check` 第 1、7 項 | 已驗證 |
| 1-5 | 總和不超過 1920 | `input.c`：`parse_counts`；`sim.c`：`world_populate` | `input`；`timing`：`populate_counts` | 已驗證 |
| 1-6 | 初始位置隨機且不重疊 | `sim.c`：`world_populate`（洗牌） | `timing`：`populate_counts`（不重疊）、`same_seed_same_result`（不同種子結果不同）。未做分布均勻性檢定 | 已驗證 |
| 1-7 | 全部行動完才更新畫面 | `ui.c`：`main` 迴圈在 `stats_step` 回傳後才呼叫 `draw` | 無直接測試，只有程式結構可檢視 | **未驗證** |
| 1-8a | 終端機介面使用 ncurses（Linux） | `ui.c`；`CMakeLists.txt`：`find_package(Curses)` | 本機與 CI 編譯；`pty_check` | 已驗證 |
| 1-8b | 可用 PDCurses 編譯出 Windows 終端機程式 | `cmake/Curses.cmake`、`ui.c`、`console.c` | CI job「Windows (curses interface, PDCurses)」 | 已驗證 |
| 1-8c | 介面在 Windows 上的實際行為（畫面、按鍵、中文、縮放） | 同上 | 人工驗收（Windows Terminal，2026-12-24，見文末「人工驗收」）。CI 本身只啟動到參數錯誤就結束 | 已驗證（人工，只限 Windows Terminal） |
| — | 真人在實體終端機上操作 | `ui.c` | 人工驗收：真人在 Windows Terminal 按鍵操作。Linux 終端機與 Windows 傳統主控台（conhost）沒有人工操作過 | 部分驗證（只有 Windows Terminal） |

## 3.2 八方向移動

| 編號 | 規格 | 實作位置 | 對應測試 | 狀態 |
|---|---|---|---|---|
| 2-1 | 方向編號 0 1 2 / 7 X 3 / 6 5 4 | `sim.c`：`direction_dy`、`direction_dx` | `timing`：`direction_numbering`；反向檢查對調 0 與 2 | 已驗證 |
| 2-2 | 每回合最多移動一次 | `sim.c`：`world_update`、`Cell.acted` | `timing`：`borders`（一回合後距離為 1） | 已驗證 |
| 2-3 | 不超出地圖範圍 | `sim.c`：`neighbor`、`consumer_choose_target` | `timing`：`borders`（四角四邊）；ASan/UBSan | 已驗證 |

## 3.3 生產者

| 編號 | 規格 | 實作位置 | 對應測試 | 狀態 |
|---|---|---|---|---|
| 3-1 | 可移到周圍八方向的空格 | `sim.c`：`update_producer`、`neighbor` | `timing`：`borders`、`full_map_producers` | 已驗證 |
| 3-2 | 第 4 個時間單位嘗試繁殖 | `sim.c`：`update_producer`；`sim.h`：`PRODUCER_BREED_TURN` | `timing`：`producer_breeds_every_fourth_turn`、`statistics`；反向檢查 4→3 | 已驗證 |
| 3-3 | 繁殖產生一個新生產者 | `sim.c`：`world_try_breed` | `timing`：`producer_breeds_every_fourth_turn` | 已驗證 |
| 3-4 | 新生者放在相鄰空格 | `sim.c`：`world_try_breed` | `timing`：`newborn_is_next_to_parent`（中央、四角、四邊）；反向檢查改以移動前位置繁殖 | 已驗證 |
| 3-5 | 周圍沒有空格時繁殖失敗 | `sim.c`：`world_try_breed` | `timing`：`producer_breeding_without_space`、`full_map_producers` | 已驗證 |
| 3-6 | 周圍全被占用時無法移動 | `sim.c`：`update_producer` | `timing`：`full_map_producers` | 已驗證 |

## 3.4 消費者

| 編號 | 規格 | 實作位置 | 對應測試 | 狀態 |
|---|---|---|---|---|
| 4-1 | 可向周圍八方向移動 | `sim.c`：`consumer_choose_target` | `timing`：`borders`；`strategy`：`choice_is_uniform_over_legal_cells` | 已驗證 |
| 4-2 | 可移到空格 | `sim.c`：`update_consumer` | `timing`：`borders` | 已驗證 |
| 4-3 | 移到生產者位置時吃掉它 | `sim.c`：`update_consumer` | `timing`：`consumer_eats_on_fourth_turn_and_breeds`；`strategy` | 已驗證 |
| 4-4 | 進食後嘗試繁殖一個消費者 | `sim.c`：`update_consumer`、`world_try_breed` | `timing`：`consumer_eats_on_fourth_turn_and_breeds` | 已驗證 |
| 4-5 | 周圍沒有空格時繁殖失敗 | `sim.c`：`world_try_breed` | `timing`：`consumer_breeding_without_space`（直接呼叫；正常流程走不到） | 已驗證 |
| 4-6 | 第 4 個時間單位仍未進食則死亡 | `sim.c`：`update_consumer`；`sim.h`：`CONSUMER_STARVE_TURN` | `timing`：`consumer_starves_on_fourth_turn`、`full_map_consumers`；`strategy`：`fourth_turn_is_still_random`；反向檢查 4→5 | 已驗證 |
| 4-7 | 多個消費者不可占同一格 | `sim.c`：`consumer_choose_target`、`World.cell` | `strategy`：同類格不會被選到；`stress` | 已驗證 |

## 追加功能（不是老師的強制規格）

狀態定義同上。Windows 欄是指在 Windows 主控台上的實際行為。

`features` = `tests/test_features.c`，`baseline` = `tests/test_baseline.c`。

| 編號 | 功能 | 實作位置 | 對應測試 | Linux | Windows |
|---|---|---|---|---|---|
| A-1 | 快餓死的消費者顯示 `!` | `sim.c`：`world_symbol` | `features`：`symbols`、`starving_symbol_means_dies_next_turn`；`pty_check` 第 8 項 | 已驗證 | 已驗證（人工：紅色 `!`） |
| A-2 | 長壽消費者顯示 `@`（12 回合） | `sim.c`：`update_consumer`、`world_symbol` | `features`：`veteran_after_twelve_turns`、`newborn_is_not_veteran`；`pty_check` 第 8 項 | 已驗證 | 已驗證（人工：第 12 回合出現青色 `@`） |
| A-3 | 按鍵在隨機空格加入生物，下一回合行動 | `sim.c`：`world_add_random`、`stats_add`；`ui.c`：`main` | `features`：`add_to_random_empty_cell`、`added_organism_acts_next_turn`、`adding_updates_peaks`；`pty_check` 第 10 項 | 已驗證 | 部分驗證（人工：`p`、`c` 各使數量加 1；「下一回合才行動」沒有人工觀察） |
| A-4 | 滿圖時忽略並提示 | `sim.c`：`world_add_random`；`ui.c`：`draw`、`draw_info` | `features`：`add_on_full_map_is_ignored`；`pty_check` 第 11、12 項 | 已驗證 | 部分驗證（人工：只測 `p`，顯示 `MAP FULL`，數量維持 1920；`c` 與緊湊模式的面板提示沒有人工測） |
| A-5 | 有顏色時加顏色，無顏色靠符號 | `ui.c`：`init_colors`、`appearance` | `pty_check` 第 8 項（4 種顏色碼）、第 9 項（`TERM=vt100`，0 個顏色碼） | 已驗證 | 部分驗證（人工：有顏色的 Windows Terminal 上 4 種顏色正確；沒有顏色時的行為沒有人工測） |
| A-6 | 列出按鍵與圖例，24×80 仍完整顯示地圖 | `ui.c`：`draw`、`draw_info` | `pty_check` 第 2、8、12 項 | 已驗證 | 已驗證（人工：見下方；24 列整的邊界沒有單獨測，只測了 25 列） |
| A-7 | 沒按加入鍵時結果與 `3ef97c0` 一致 | 全部核心 | `baseline`（8 組種子，含滿圖） | 已驗證 | 已驗證（CI 的 CTest，不含介面） |
| A-8 | 網頁版長壽消費者符號與圖例 | `web/index.html` | `scripts/web_check.js`（本機 Chromium） | 已驗證 | 不適用 |


## 人工驗收（Windows，2026-12-24）

**環境**：Windows 11；`dev/advanced` 的 `f968296` 以 MSVC 19.51（Release、PDCurses）建置，`ctest` 6/6 通過；
在 Windows Terminal（PowerShell 分頁）執行 `ecosystem.exe 42`。
**做法**：按鍵與輸入全部由真人操作；每一項由另一方（Claude）對視窗截圖後判讀。這不是自動化腳本。
這些結果只代表上述一台機器、一種終端機。

| # | 項目 | 操作 | 觀察到的結果 | 結論 |
|---|---|---|---|---|
| 1 | 中文提示 | 啟動 | 顯示「請輸入生產者與消費者數量（例如 100 20；總數最多 1920）：」，無亂碼 | 通過 |
| 2 | 完整地圖含右下角 | `1920 0` 填滿地圖 | 24 列 × 80 欄全部為 `*`，四角都有顯示，下方有狀態列與按鍵列 | 通過 |
| 3 | 空白鍵／`n`／`q` | 空白鍵暫停；暫停時 `n` 單步；`q` 離開 | 暫停後兩次截圖相隔 3 秒以上，回合數不變（114）；按 `n` 三次後 117；`q` 後回到 PowerShell 提示字元 | 通過 |
| 4 | `i` 面板 | 視窗 26 列以上按 `i`；縮到 25 列後按 `i` | 26 列以上按 `i` 沒有變化；25 列時狀態列消失、只剩地圖，按 `i` 出現 `Information (paused)` 面板，列出回合、數量、種子、圖例、按鍵 | 通過 |
| 5 | 縮放視窗 | 拖曳視窗下緣 | 26 列：地圖＋兩行狀態列；25 列：只有完整 24 列地圖；少於 24 列：`Please resize terminal to at least 80x24.` | 通過（沒有測寬度小於 80 欄） |
| 6 | `0 1` 滅絕畫面 | 輸入 `0 1` | `All organisms are extinct.`，滅絕回合 4，最大總族群 1、生產者 0、消費者 1，種子 42，並有 `r`／`q` 提示 | 通過 |
| 7 | `1920 1` 與 `abc` 被拒絕 | 依序輸入 | `輸入錯誤：總數不可超過 1920。（第 1/5 次）`、`輸入錯誤：請輸入兩個整數。（第 2/5 次）`，並重新詢問；之後 `400 100` 被接受 | 通過 |
| 8 | `p`／`c` | 暫停在第 0 回合時按 `p`、`c` 各一次 | 生產者 400→401、消費者 100→101，回合數仍為 0 | 通過 |
| 9 | `!` 與 `@` 的顏色 | `400 100` 單步到第 7、12 回合 | `*` 綠、`C` 黃、`!` 紅、`@` 青；第 12 回合出現第一批 `@` | 通過 |
| 10 | 滿圖按 `p` | `1920 0` 暫停後按 `p` | 狀態列顯示 `Producers (*): 1920 … [PAUSED] MAP FULL`，數量沒有增加 | 通過 |

**沒有驗證的部分**（不算通過）：

- `r` 重新開始；滿圖時按 `c`；緊湊模式（25 列以下）下滿圖按 `p` 的面板提示。
- 視窗寬度小於 80 欄；剛好 24 列的視窗。
- Windows 傳統主控台（conhost）、其他終端機、Linux 實體終端機、沒有顏色的終端機。
- 「手動加入的生物下一回合才行動」「`!` 表示下一回合會死」只有自動測試，沒有人工逐回合觀察。
- 持續模擬模式與網頁版。

過程中一個記錄：第一次單步到第 7 回合而不是預期的第 3 回合，原因是操作者中途取消過暫停；之後單步 5 次對應 12 回合，結果一致，不是程式問題。
