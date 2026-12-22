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
| 1-8c | 介面在 Windows 上的實際行為（畫面、按鍵、中文、縮放） | 同上 | 無。CI 只啟動到參數錯誤就結束，沒有顯示 curses 畫面 | **未驗證** |
| — | 真人在實體終端機上操作 | `ui.c` | 無 | **未驗證** |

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
| A-1 | 快餓死的消費者顯示 `!` | `sim.c`：`world_symbol` | `features`：`symbols`、`starving_symbol_means_dies_next_turn`；`pty_check` 第 8 項 | 已驗證 | **未驗證** |
| A-2 | 長壽消費者顯示 `@`（12 回合） | `sim.c`：`update_consumer`、`world_symbol` | `features`：`veteran_after_twelve_turns`、`newborn_is_not_veteran`；`pty_check` 第 8 項 | 已驗證 | **未驗證** |
| A-3 | 按鍵在隨機空格加入生物，下一回合行動 | `sim.c`：`world_add_random`、`stats_add`；`ui.c`：`main` | `features`：`add_to_random_empty_cell`、`added_organism_acts_next_turn`、`adding_updates_peaks`；`pty_check` 第 10 項 | 已驗證 | **未驗證** |
| A-4 | 滿圖時忽略並提示 | `sim.c`：`world_add_random`；`ui.c`：`draw`、`draw_info` | `features`：`add_on_full_map_is_ignored`；`pty_check` 第 11、12 項 | 已驗證 | **未驗證** |
| A-5 | 有顏色時加顏色，無顏色靠符號 | `ui.c`：`init_colors`、`appearance` | `pty_check` 第 8 項（4 種顏色碼）、第 9 項（`TERM=vt100`，0 個顏色碼） | 已驗證 | **未驗證** |
| A-6 | 列出按鍵與圖例，24×80 仍完整顯示地圖 | `ui.c`：`draw`、`draw_info` | `pty_check` 第 2、8、12 項 | 已驗證 | **未驗證** |
| A-7 | 沒按加入鍵時結果與 `3ef97c0` 一致 | 全部核心 | `baseline`（8 組種子，含滿圖） | 已驗證 | 已驗證（CI 的 CTest，不含介面） |
| A-8 | 網頁版長壽消費者符號與圖例 | `web/index.html` | `scripts/web_check.js`（本機 Chromium） | 已驗證 | 不適用 |

