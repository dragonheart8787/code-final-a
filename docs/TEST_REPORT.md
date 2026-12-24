# 測試報告

以下都是實際執行的輸出。本機路徑替換成 `<build>`。C 程式、測試與 CMake 設定對應 `dev/advanced` 的 commit `45366364d2172776c827b4d6ef78af5dcc981b92`（之後只改文件）。

本機環境：Ubuntu 24.04、GCC 13.3.0、CMake 3.28.3、ncurses 6.4。

## 編譯警告

旗標：`-Wall -Wextra -Wpedantic -Wshadow -Wconversion`。

| 建置 | 編譯警告 |
|---|---|
| GCC | 0 |
| GCC + ASan/UBSan | 0 |
| Clang | 0 |
| GCC，`ECOSIM_WITH_CURSES=OFF` | 0 |

## CTest

### GCC

```text
Internal ctest changing into directory: <build>
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................   Passed    0.29 sec
    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.53 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.01 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    1.53 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................   Passed    0.05 sec
    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.06 sec

100% tests passed, 0 tests failed out of 6

Total Test time (real) =   2.47 sec
```

### GCC + ASan/UBSan

```text
Internal ctest changing into directory: <build>
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................   Passed    0.95 sec
    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    1.59 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.01 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    5.18 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................   Passed    0.19 sec
    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.31 sec

100% tests passed, 0 tests failed out of 6

Total Test time (real) =   8.24 sec
```

### Clang

```text
Internal ctest changing into directory: <build>
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................   Passed    0.26 sec
    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.45 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.00 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    1.54 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................   Passed    0.05 sec
    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.06 sec

100% tests passed, 0 tests failed out of 6

Total Test time (real) =   2.35 sec
```

### 無 curses

```text
Internal ctest changing into directory: <build>
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................   Passed    0.30 sec
    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.53 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.00 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    1.59 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................   Passed    0.05 sec
    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.06 sec

100% tests passed, 0 tests failed out of 6

Total Test time (real) =   2.54 sec
```

## 策略測試：修改前（舊規則，預期失敗）

```text
Internal ctest changing into directory: <build>
Test project <build>
    Start 2: test_strategy
1/1 Test #2: test_strategy ....................***Failed    0.57 sec
eating rate in a real turn: 0.5672
FAIL tests/test_strategy.c:26  rate > 0.060 && rate < 0.085
fourth-turn survival rate: 0.5672
FAIL tests/test_strategy.c:48  rate > 0.060 && rate < 0.085
test_strategy: 20002 checks, 2 failed


0% tests passed, 1 tests failed out of 1

Total Test time (real) =   0.57 sec

The following tests FAILED:
	  2 - test_strategy (Failed)
```

## 生產者移動測試：修改前（舊行為，預期失敗）

```text
1: origin empty after breeding turn: 0.0000
1: FAIL tests/test_timing.c:101  rate > 0.85 && rate < 0.90
1: test_timing: 30070 checks, 1 failed
The following tests FAILED:
```

## 基準測試

基準由 `3ef97c0` 的程式產生一次（commit `1b9b263`，[CI](https://github.com/dragonheart8787/code-final-a/actions/runs/51008897214) success），之後沒有重新產生。
下面是暫時把繁殖週期改成 3 時的輸出，確認基準會失敗：

```text
seed 1: first difference at turn 3
seed 2: first difference at turn 3
seed 4: first difference at turn 3
seed 6: first difference at turn 3
seed 8: first difference at turn 3
test_baseline: 157 checks, 5 failed
```

## 新功能測試：實作前（空殼，預期失敗）

```text
FAIL tests/test_features.c:38  world_symbol(&w, 0, 0) == '!'
FAIL tests/test_features.c:43  world_symbol(&w, 0, 0) == '@'
FAIL tests/test_features.c:45  world_symbol(&w, 0, 0) == '!'
FAIL tests/test_features.c:57  world_symbol(&w, y, x) == (turn < 3 ? 'C' : '!')
FAIL tests/test_features.c:57  world_symbol(&w, y, x) == (turn < 3 ? 'C' : '!')
...
test_features: 9917 checks, 6107 failed
```

## 反向檢查

暫時修改常數後重新編譯並跑 CTest，之後以 `git checkout` 還原，還原後 6/6 通過。每個測試只保留前 3 行 `FAIL` 或分歧訊息。

### 繁殖週期 4 改成 3

```text
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................***Failed    0.37 sec
FAIL tests/test_timing.c:308  s.turn == 12 && s.peak_producers == 8 && s.peak_total == 8 && s.peak_consumers == 0
FAIL tests/test_timing.c:29  p == expected
FAIL tests/test_timing.c:29  p == expected
origin empty after breeding turn: 0.8825
test_timing: 38905 checks, 1401 failed

    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.76 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.00 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    1.85 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................***Failed    0.02 sec
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 1: first difference at turn 3
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 2: first difference at turn 3
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 4: first difference at turn 3
test_baseline: 157 checks, 5 failed

    Start 6: test_features
6/6 Test #6: test_features ....................***Failed    0.08 sec
FAIL tests/test_features.c:149  p == (turn < 4 ? 1 : 2)
FAIL tests/test_features.c:149  p == (turn < 4 ? 1 : 2)
FAIL tests/test_features.c:149  p == (turn < 4 ? 1 : 2)
test_features: 9917 checks, 100 failed


50% tests passed, 3 tests failed out of 6

Total Test time (real) =   3.09 sec

The following tests FAILED:
	  1 - test_timing (Failed)
	  5 - test_baseline (Failed)
	  6 - test_features (Failed)
Errors while running CTest
```

### 飢餓上限 4 改成 5

```text
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................***Failed    0.42 sec
FAIL tests/test_timing.c:301  s.turn == 4
FAIL tests/test_timing.c:44  c == (turn < 4 ? 1 : 0)
FAIL tests/test_timing.c:44  c == (turn < 4 ? 1 : 0)
origin empty after breeding turn: 0.8825
test_timing: 38905 checks, 202 failed

    Start 2: test_strategy
2/6 Test #2: test_strategy ....................***Failed    0.60 sec
eating rate in a real turn: 0.0694
FAIL tests/test_strategy.c:43  c == 0
FAIL tests/test_strategy.c:43  c == 0
FAIL tests/test_strategy.c:43  c == 0
fourth-turn survival rate: 0.0694
test_strategy: 140012 checks, 18611 failed

    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.00 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................***Failed    1.57 sec
FAIL tests/test_stress.c:16  c->hungry >= 0 && c->hungry <= 3 && c->age == 0
FAIL tests/test_stress.c:16  c->hungry >= 0 && c->hungry <= 3 && c->age == 0
FAIL tests/test_stress.c:16  c->hungry >= 0 && c->hungry <= 3 && c->age == 0
test_stress: 76860200 checks, 297715 failed

    Start 5: test_baseline
5/6 Test #5: test_baseline ....................***Failed    0.01 sec
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 1: first difference at turn 4
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 2: first difference at turn 4
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 3: first difference at turn 4
test_baseline: 62 checks, 7 failed

    Start 6: test_features
6/6 Test #6: test_features ....................***Failed    0.09 sec
FAIL tests/test_features.c:38  world_symbol(&w, 0, 0) == '!'
FAIL tests/test_features.c:45  world_symbol(&w, 0, 0) == '!'
FAIL tests/test_features.c:57  world_symbol(&w, y, x) == (turn < 3 ? 'C' : '!')
test_features: 9917 checks, 202 failed


17% tests passed, 5 tests failed out of 6

Total Test time (real) =   2.69 sec

The following tests FAILED:
	  1 - test_timing (Failed)
	  2 - test_strategy (Failed)
	  4 - test_stress (Failed)
	  5 - test_baseline (Failed)
	  6 - test_features (Failed)
Errors while running CTest
```

### 方向編號：對調 0 與 2

```text
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................***Failed    0.46 sec
origin empty after breeding turn: 0.8820
FAIL tests/test_timing.c:111  layout[row][col] == d
FAIL tests/test_timing.c:111  layout[row][col] == d
test_timing: 38905 checks, 2 failed

    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.87 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.00 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    2.02 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................***Failed    0.01 sec
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 1: first difference at turn 1
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 2: first difference at turn 1
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 3: first difference at turn 1
test_baseline: 41 checks, 6 failed

    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.08 sec

67% tests passed, 2 tests failed out of 6

Total Test time (real) =   3.45 sec

The following tests FAILED:
	  1 - test_timing (Failed)
	  5 - test_baseline (Failed)
Errors while running CTest
```

### 新生者以親代移動前的位置繁殖

```text
Test project <build>
    Start 1: test_timing
1/6 Test #1: test_timing ......................***Failed    0.46 sec
origin empty after breeding turn: 1.0000
FAIL tests/test_timing.c:101  rate > 0.85 && rate < 0.90
FAIL tests/test_timing.c:139  ady <= 1 && adx <= 1
FAIL tests/test_timing.c:139  ady <= 1 && adx <= 1
test_timing: 38905 checks, 1063 failed

    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.60 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.00 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    2.02 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................***Failed    0.01 sec
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 1: first difference at turn 4
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 2: first difference at turn 4
FAIL tests/test_baseline.c:47  got == sc->expected[turn]
seed 6: first difference at turn 8
test_baseline: 178 checks, 4 failed

    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.09 sec

67% tests passed, 2 tests failed out of 6

Total Test time (real) =   3.19 sec

The following tests FAILED:
	  1 - test_timing (Failed)
	  5 - test_baseline (Failed)
Errors while running CTest
```

## 偽終端機實測（`scripts/pty_check.sh`）

```text
== 1. 26x80, status lines
----- terminal 26 rows x 80 cols
[paused]
 1| * C    * * **    ******* C   !      !      *    *   **    C   * **    ** **|
 2|  *CC! * *****  * ***C***C   *** CC    ***   * *C *    * *CC CC  *       *C*C|
 3| C C  C ** *     **  *C    *  **C       *!*    C  C     * C**   ****     C CCCC|
 4|*   ** C**  * *    **C *   ***  *    C *      * *         * ****** *   *  CC|
 5|*C* * *  * * **     *CC C  ***  *       * *  *   **  C CC   C***** *C  *   C  *|
 6|*C C   * CC    **         * **  *  *   *   *    * *  C   C ** **   C  **!   ** *|
 7|*            ** * **        *    * * *          * **      **** *    * CC C  *!|
 8|C   * * C     *  *******        *  C** **         * *C   **   C      *C*  ! **|
 9|CC  ***  CC     * *** ** **   *   *   * *CC   !   * * **  **   *        C ** *|
10| C* *   ******    **  *    * * *  C    *C**C    C * ** *  *** * * * **    C* *|
11| ** **   ***!  *CC** *   ** *****C*  ***  ! *   C   * *     **** ** *    C|
12| *      *   CC CCCC***        * * * ****  C **!    CCC   !*CC******  * C    *C*|
13|  *    *!* *  ****** ***   *   * **   * * C  **  !**      *** *  * *  **** *  C|
14|       *   *    *   !***   *  * ! **   * *   *    *   *  ****     !  *   ****C|
15| *      *  ! !  *   C!  *   C*   *   *  ***C *  ** !   *******    * ** C**** * C|
16|  ** ****       **  C   **        * ***   **C*     * C CC*   *C !**** C  *   C *|
17| ** **  ***C   *   *C *****    !! *  *     * !  C   * !  *  **C  *******   ** C|
18|**** ** *            **  ** C  * *  * **   *C         !C   ** *  ***        *C|
19|  *** *  **    *C   C  **  ***** *C! * *  *C   C   C C    * ** **** *C    **|
20|  * *    * **   *     ****** *   * C        ** **  C       ******  ***     * **|
21|*   *  *  ******* C   * ****    **         *  C    **      C *  **        *|
22| *  C   C * * C** *  **  **  ** *   CC        C    **** *      ***** **   ** **|
23|    *C CC* * C    * * * *   *  ***   C     *         **  *  *  C******* * *|
24|        *  *         * **   *  * C* *     * C      **       *  ** *** ** ****|
25|Turn: 4  Producers (*): 624  Consumers (C): 172 [PAUSED]|
26|q:quit space:pause n:step p:add* c:addC  !:starving C  @:long-lived C|
after n:
Turn: 5  Producers (*): 579  Consumers (C): 193 [PAUSED]
after i (ignored at 26 rows):
Turn: 5  Producers (*): 579  Consumers (C): 193 [PAUSED]
EXIT=0
== 2. 24x80, full map of producers (bottom-right cell)
----- terminal 24 rows x 80 cols
map rows=24 full rows=24 producers drawn=1920 cell(23,79)="*"
[after i]
 1|Information (paused)|
 2||
 3|Turn: 4|
 4|Producers (*): 1920|
 5|Consumers (C ! @): 0|
 6|  shown as !: 0|
 7|  shown as @: 0|
 8|Seed: 1|
 9||
10|Legend:  * producer   C consumer|
11|         ! starving consumer (dies next turn unless it eats)|
12|         @ long-lived consumer (12 turns or more)|
13||
14|Keys:    p add producer   c add consumer|
15|         space pause/resume   n next step (while paused)|
16|         i back to map   q quit|
17||
18||
19||
20||
21||
22||
23||
24||
after i again:
map rows=24 full rows=24 producers drawn=1920 cell(23,79)="*"
== 3. 26x80, full map of producers
----- terminal 26 rows x 80 cols
map rows=24 full rows=24 producers drawn=1920 cell(23,79)="*"
Turn: 4  Producers (*): 1920  Consumers (C): 0
q:quit space:pause n:step p:add* c:addC  !:starving C  @:long-lived C
== 4. 24x80, ordinary run
----- terminal 24 rows x 80 cols
[paused map]
 1| * C    * * **    ******* C   !      !      *    *   **    C   * **    ** **|
 2|  *CC! * *****  * ***C***C   *** CC    ***   * *C *    * *CC CC  *       *C*C|
 3| C C  C ** *     **  *C    *  **C       *!*    C  C     * C**   ****     C CCCC|
 4|*   ** C**  * *    **C *   ***  *    C *      * *         * ****** *   *  CC|
 5|*C* * *  * * **     *CC C  ***  *       * *  *   **  C CC   C***** *C  *   C  *|
 6|*C C   * CC    **         * **  *  *   *   *    * *  C   C ** **   C  **!   ** *|
 7|*            ** * **        *    * * *          * **      **** *    * CC C  *!|
 8|C   * * C     *  *******        *  C** **         * *C   **   C      *C*  ! **|
 9|CC  ***  CC     * *** ** **   *   *   * *CC   !   * * **  **   *        C ** *|
10| C* *   ******    **  *    * * *  C    *C**C    C * ** *  *** * * * **    C* *|
11| ** **   ***!  *CC** *   ** *****C*  ***  ! *   C   * *     **** ** *    C|
12| *      *   CC CCCC***        * * * ****  C **!    CCC   !*CC******  * C    *C*|
13|  *    *!* *  ****** ***   *   * **   * * C  **  !**      *** *  * *  **** *  C|
14|       *   *    *   !***   *  * ! **   * *   *    *   *  ****     !  *   ****C|
15| *      *  ! !  *   C!  *   C*   *   *  ***C *  ** !   *******    * ** C**** * C|
16|  ** ****       **  C   **        * ***   **C*     * C CC*   *C !**** C  *   C *|
17| ** **  ***C   *   *C *****    !! *  *     * !  C   * !  *  **C  *******   ** C|
18|**** ** *            **  ** C  * *  * **   *C         !C   ** *  ***        *C|
19|  *** *  **    *C   C  **  ***** *C! * *  *C   C   C C    * ** **** *C    **|
20|  * *    * **   *     ****** *   * C        ** **  C       ******  ***     * **|
21|*   *  *  ******* C   * ****    **         *  C    **      C *  **        *|
22| *  C   C * * C** *  **  **  ** *   CC        C    **** *      ***** **   ** **|
23|    *C CC* * C    * * * *   *  ***   C     *         **  *  *  C******* * *|
24|        *  *         * **   *  * C* *     * C      **       *  ** *** ** ****|
== 5. extinction, restart, quit (24x80)
----- terminal 24 rows x 80 cols
[result]
 1|All organisms are extinct.|
 2||
 3|Extinction turn: 4|
 4|Peak total population: 5|
 5|Peak producers: 0|
 6|Peak consumers: 5|
 7|Seed: 1|
 8||
 9|r: restart with the same initial counts   q: quit|
10||
11||
12||
13||
14||
15||
16||
17||
18||
19||
20||
21||
22||
23||
24||
after r, map consumers=5
[result again]
 1|All organisms are extinct.|
 2||
 3|Extinction turn: 4|
 4|Peak total population: 5|
 5|Peak producers: 0|
 6|Peak consumers: 5|
 7|Seed: 1|
 8||
 9|r: restart with the same initial counts   q: quit|
10||
11||
12||
13||
14||
15||
16||
17||
18||
19||
20||
21||
22||
23||
24||
EXIT=0
== 6. too small
----- terminal 23 rows x 80 cols
[80x23]
 1|Please resize terminal to at least 80x24.|
 2||
 3||
 4||
 5||
 6||
 7||
 8||
 9||
10||
11||
12||
13||
14||
15||
16||
17||
18||
19||
20||
21||
22||
23||
----- terminal 24 rows x 79 cols
[79x24]
 1|Please resize terminal to at least 80x24.|
 2||
 3||
 4||
 5||
 6||
 7||
 8||
 9||
10||
11||
12||
13||
14||
15||
16||
17||
18||
19||
20||
21||
22||
23||
24||
== 7. bad input, then EOF
----- terminal 24 rows x 80 cols
[input]
 1|請輸入生產者與消費者數量（例如 100 20；總數最多 1920）：|
 2|4294967301 10|
 3|輸入錯誤：總數不可超過 1920。（第 1/5 次）|
 4|請輸入生產者與消費者數量（例如 100 20；總數最多 1920）：|
 5|abc|
 6|輸入錯誤：請輸入兩個整數。（第 2/5 次）|
 7|請輸入生產者與消費者數量（例如 100 20；總數最多 1920）：|
 8|沒有輸入，程式結束。|
 9|EXIT=1|
10||
11||
12||
13||
14||
15||
16||
17||
18||
19||
20||
21||
22||
23||
24||
== 8. 24x80, new symbols at turn 15
----- terminal 24 rows x 80 cols
[turn 15]
 1|    !! C!CCCCCCC!C! !!    ! C!       CC**** *!C CCCC    ! C !CCCCCCCCCC CCC|
 2| ! C!C@!!CCCCCCCC! !    ! !!     CC CC*C C**C! CC CCC C  ! C CCCCCCCCCC !  C*|
 3|    CCCC CCCC@C!! !   !!!   C  CC C*CCC C**C*   CCC CC      !CCCCCC!! C C     **|
 4|         CCCCC!!!   C     ! !! !  C!*C !** * C *CC  C !     C  CCCC !C    C    *|
 5|! C C !!!@CC! !C     C!! C!C !C!!CC    ****CCCC C CC! C!     CC!C!!! CC       CC|
 6|       C CCC C  !  C  !!! CC   CCCC  !   C***CCCC* C        C@!@ ! !!!C    !  !|
 7|   CC  !CC !  !      C!CC!! !CCC C!!!CCCCC!***C  CCC CC  !   C   !!! !*CC|
 8| C  C!   ! CC !      CCCC!  CCC! C! !   C  * *C! CCCC !             ! CC   C|
 9| C  CC   CC !      C C@CCC  C CCC! !!   C CC  * C !C!! !       !!!     ! !C!!!|
10|   !   !!    C !  C  CCCCCCCC !!!C!  !C C    ! @ C  !           !  !C    C  C  !|
11|!C   @!!  C !    ! CCC CC CCCCCC!C  !         C   C !! !         C! !     C C|
12|!! C! C ! !       ! CCCCCCCCCCC !! C!!CC  C** C CC   C               !   ! C !C|
13|!! CCCC! !!     ! ! CCCCCCC CCC!CCC@  C!C!  * ** C*CC C               !!!C!!  !C|
14|CCCC CCC C         !  CCCCCCCCCCCC!CCC CC * **  CC                     C C!! !|
15| CCC C C!C! !   !C C!!!C!CC C!CCCC* CC  CC C@  C!C   * !              !CCC !!CC|
16|CC CCCCC!C       C !CCCCCCC  CCCCCCCCCC !   !  C  !  C!!!   ! !    ! !!CC!  CC**|
17|CCCCC C@!CC     !! CC!!CCCCCCCC CCCCCC C !!  *C        !CC!          !CCCCC C!C*|
18|*@CCC!CC C! !   ! CC! !CCCCCCCC*CCCCCC  !C CCC       !C! !C   !   C  !CC!CCC  **|
19|***CC   C !! C!      ! ! C@CC C*CCCC CCCCCC      !  !  CC C !     ! !CC CCCCCC *|
20|**C CCC!!C       CCCC!CCCC *CC****C CC CC  * *          CCCC!  !C!C CCCCCCCCC***|
21|**CCCCCCCCCC  !  !    CCCCC**** **C   C C  *   C    *  C  CC     !CCCCCCCCC C***|
22| *C*   C!           !!CCCCC****** CCC      CC        **C C@  CC  C CCCC**C@C****|
23|**   C!C CC C   ! !    C CCC****   C       **C**  *   **CCC C ! !!CC  **C*******|
24|    * C     ! *   !  C C CCC**  **C* *    C     C        *C*CC     C************|
drawn: *=145 C=620 !=258 @=15  color codes=4
[info panel]
 1|Information (paused)|
 2||
 3|Turn: 15|
 4|Producers (*): 145|
 5|Consumers (C ! @): 893|
 6|  shown as !: 258|
 7|  shown as @: 15|
 8|Seed: 1|
 9||
10|Legend:  * producer   C consumer|
11|         ! starving consumer (dies next turn unless it eats)|
12|         @ long-lived consumer (12 turns or more)|
13||
14|Keys:    p add producer   c add consumer|
15|         space pause/resume   n next step (while paused)|
16|         i back to map   q quit|
17||
18||
19||
20||
21||
22||
23||
24||
== 9. 24x80, terminal without colors (TERM=vt100)
drawn: *=145 C=620 !=258 @=15  color codes=0
== 10. add keys (24x80)
----- terminal 24 rows x 80 cols
Turn: 1
Producers (*): 1
Consumers (C ! @): 0
after p p c:
Turn: 1
Producers (*): 3
Consumers (C ! @): 1
== 11. full map: add is ignored (24x80)
----- terminal 24 rows x 80 cols
Turn: 1
Producers (*): 184
Consumers (C ! @): 1736
map occupied cells=1920
----- terminal 24 rows x 80 cols
[after p on a full map]
 1|Information (paused)|
 2||
 3|Turn: 1|
 4|Producers (*): 1920|
 5|Consumers (C ! @): 0|
 6|  shown as !: 0|
 7|  shown as @: 0|
 8|Seed: 1|
 9||
10|Legend:  * producer   C consumer|
11|         ! starving consumer (dies next turn unless it eats)|
12|         @ long-lived consumer (12 turns or more)|
13||
14|Keys:    p add producer   c add consumer|
15|         space pause/resume   n next step (while paused)|
16|         i back to map   q quit|
17||
18|Map is full: nothing added.|
19||
20||
21||
22||
23||
24||
map rows=24 full rows=24 producers drawn=1920 cell(23,79)="*"
== 12. 26x80, key line and MAP FULL
----- terminal 26 rows x 80 cols
Turn: 1  Producers (*): 1920  Consumers (C): 0 [PAUSED] MAP FULL
q:quit space:pause n:step p:add* c:addC  !:starving C  @:long-lived C
```

### 右下角寫入探針（24×80）

```text
size 24x80 mvaddch=ERR mvinsch=OK
```

## Windows CI（MSVC）

四個 job（Linux curses、Linux ASan/UBSan、Windows 核心、Windows 介面）都是 success，log 中沒有編譯警告。以下是「Windows (curses interface, PDCurses)」job 的 log 節錄：CTest、`dumpbin /dependents`、用錯誤參數啟動。

```text
Test project D:/a/code-final-a/code-final-a/build
    Start 1: test_timing
1/6 Test #1: test_timing ......................   Passed    0.11 sec
    Start 2: test_strategy
2/6 Test #2: test_strategy ....................   Passed    0.15 sec
    Start 3: test_input
3/6 Test #3: test_input .......................   Passed    0.01 sec
    Start 4: test_stress
4/6 Test #4: test_stress ......................   Passed    0.40 sec
    Start 5: test_baseline
5/6 Test #5: test_baseline ....................   Passed    0.02 sec
    Start 6: test_features
6/6 Test #6: test_features ....................   Passed    0.02 sec
100% tests passed out of 6
Total Test time (real) =   0.76 sec
Dump of file build\Release\ecosystem.exe
    USER32.dll
    KERNEL32.dll
用法：D:\a\code-final-a\code-final-a\build\Release\ecosystem.exe [亂數種子（0 以上的整數）]
```

## 網頁版（`scripts/web_check.js`，Chromium）

網頁版對應 commit `45366364d2172776c827b4d6ef78af5dcc981b92`。

```text
PASS  持續模擬模式預設關閉
PASS  輸入 0/0 維持 0/0  -> [0,0,0,0]
PASS  手動開啟持續模式仍會各補 20  -> [20,20,0,0]
PASS  繁殖說明統一為第 4 回合
PASS  基本版不顯示屍體圖例
PASS  基本版消費者第 4 回合死亡且不留屍體  -> [0,0,0,0]
PASS  擴充版顯示屍體圖例
PASS  第 3 回合消費者仍活著  -> [0,100,0,0]
PASS  第 4 回合死亡並留下屍體  -> [0,0,0,100]
PASS  100 個屍體都畫出淡灰色符號  -> 100
PASS  屍體到期後消失  -> [0,0,0,0]
PASS  繁殖回合先移動再繁殖（原位空著約 7/8）  -> {"rate":0.8845,"always2":true}
PASS  單一生產者第 4、8、12 回合是 2、4、8  -> []
PASS  養分格加速規則不變（age 加 2）  -> [2]
PASS  存活 11 回合仍是圓形  -> {"lived":11,"square":false}
PASS  存活 12 回合改為方形  -> {"lived":12,"square":true}
PASS  圖例列出長壽消費者
PASS  沒有 JavaScript 錯誤  -> []
failed: 0
```

### 生產者規則修改前（新增檢查預期失敗）

```text
PASS  持續模擬模式預設關閉
PASS  輸入 0/0 維持 0/0  -> [0,0,0,0]
PASS  手動開啟持續模式仍會各補 20  -> [20,20,0,0]
PASS  繁殖說明統一為第 4 回合
PASS  基本版不顯示屍體圖例
PASS  基本版消費者第 4 回合死亡且不留屍體  -> [0,0,0,0]
PASS  擴充版顯示屍體圖例
PASS  第 3 回合消費者仍活著  -> [0,100,0,0]
PASS  第 4 回合死亡並留下屍體  -> [0,0,0,100]
PASS  100 個屍體都畫出淡灰色符號  -> 100
PASS  屍體到期後消失  -> [0,0,0,0]
FAIL  繁殖回合先移動再繁殖（原位空著約 7/8）  -> {"rate":0,"always2":true}
PASS  單一生產者第 4、8、12 回合是 2、4、8  -> []
PASS  養分格加速規則不變（age 加 2）  -> [2]
PASS  沒有 JavaScript 錯誤  -> []
failed: 1
```

### 長壽消費者：修改前（新增檢查預期失敗）

```text
FAIL  存活 11 回合仍是圓形  -> {"lived":10,"square":false}
FAIL  存活 12 回合改為方形  -> {"lived":11,"square":false}
FAIL  圖例列出長壽消費者
failed: 3
```

### 原始網頁（`teammate` 的 `index.html`，用步驟 12 時的腳本）

```text
FAIL  持續模擬模式預設關閉
FAIL  輸入 0/0 維持 0/0  -> [18,22,0,0]
FAIL  手動開啟持續模式仍會各補 20  -> [18,22,0,0]
FAIL  繁殖說明統一為第 4 回合
PASS  基本版不顯示屍體圖例
PASS  基本版消費者第 4 回合死亡且不留屍體  -> [0,0,0,0]
FAIL  擴充版顯示屍體圖例
PASS  第 3 回合消費者仍活著  -> [0,100,0,0]
PASS  第 4 回合死亡並留下屍體  -> [0,0,0,100]
FAIL  100 個屍體都畫出淡灰色符號  -> 0
PASS  屍體到期後消失  -> [0,0,0,0]
FAIL  繁殖回合先移動再繁殖（原位空著約 7/8）  -> {"rate":0,"always2":true}
PASS  單一生產者第 4、8、12 回合是 2、4、8  -> []
PASS  養分格加速規則不變（age 加 2）  -> [2]
PASS  沒有 JavaScript 錯誤  -> []
failed: 7
```

## 未驗證

- 介面在 Windows 上的實際行為（畫面、按鍵、中文顯示、視窗縮放、右下角那一格）。
- 下載 artifact 後在另一台 Windows 電腦執行。
- 新功能在 Windows 主控台上的行為：顏色、`p`／`c` 按鍵、`!`／`@` 顯示。
- 基準情境以外的種子在 Linux 與 Windows 是否逐格相同。
- macOS。
- 真人在實體終端機上操作（只用 tmux 偽終端機）。
- 執行中調整終端機大小。
- 手機瀏覽器與 Chromium 以外的瀏覽器。
- 長時間執行的記憶體使用量。
