/* 快餓死與長壽符號、手動加入生物。期望值依功能需求寫。 */
#include <string.h>

#include "sim.h"
#include "test_util.h"

static World w;

static void place(int y, int x, Kind kind, int hungry) { w.cell[y][x] = (Cell){kind, 0, hungry, 0}; }

static void fill(Kind kind) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) place(y, x, kind, 0);
}

/* 找出地圖上唯一的消費者；找不到回傳 0。 */
static int find_consumer(int *cy, int *cx) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++)
            if (w.cell[y][x].kind == CONSUMER) {
                *cy = y;
                *cx = x;
                return 1;
            }
    return 0;
}

static void symbols(void) {
    world_clear(&w, 1);
    CHECK(world_symbol(&w, 0, 0) == ' ');
    place(0, 0, PRODUCER, 0);
    CHECK(world_symbol(&w, 0, 0) == '*');
    for (int hungry = 0; hungry <= 2; hungry++) {
        place(0, 0, CONSUMER, hungry);
        CHECK(world_symbol(&w, 0, 0) == 'C');
    }
    place(0, 0, CONSUMER, 3);
    CHECK(world_symbol(&w, 0, 0) == '!');
    place(0, 0, CONSUMER, 0);
    w.lived[0][0] = 11;
    CHECK(world_symbol(&w, 0, 0) == 'C');
    w.lived[0][0] = 12;
    CHECK(world_symbol(&w, 0, 0) == '@');
    place(0, 0, CONSUMER, 3); /* 同時長壽又快餓死：顯示快餓死 */
    CHECK(world_symbol(&w, 0, 0) == '!');
}

/* 沒有食物：第 3 回合後顯示 '!'，下一回合就死。 */
static void starving_symbol_means_dies_next_turn(void) {
    for (uint64_t seed = 0; seed < 100; seed++) {
        world_clear(&w, seed);
        place(12, 40, CONSUMER, 0);
        int y = 12, x = 40;
        for (int turn = 1; turn <= 3; turn++) {
            world_update(&w);
            CHECK(find_consumer(&y, &x));
            CHECK(world_symbol(&w, y, x) == (turn < 3 ? 'C' : '!'));
        }
        world_update(&w);
        CHECK(!find_consumer(&y, &x));
    }
}

/* 存活回合數跟著消費者移動，滿 12 回合變 '@'。每回合前清掉飢餓讓它活著。 */
static void veteran_after_twelve_turns(void) {
    for (uint64_t seed = 0; seed < 100; seed++) {
        world_clear(&w, seed);
        place(12, 40, CONSUMER, 0);
        int y = 12, x = 40;
        for (int turn = 1; turn <= 20; turn++) {
            w.cell[y][x].hungry = 0;
            world_update(&w);
            CHECK(find_consumer(&y, &x));
            CHECK(world_symbol(&w, y, x) == (turn < 12 ? 'C' : '@'));
        }
    }
}

/* 吃到後繁殖：親代保留存活回合數，新生者從 0 開始（即使原格有舊資料）。 */
static void newborn_is_not_veteran(void) {
    for (uint64_t seed = 0; seed < 100; seed++) {
        world_clear(&w, seed);
        fill(PRODUCER);
        place(0, 0, CONSUMER, 0);
        w.lived[0][0] = 20;
        world_update(&w);
        CHECK(world_symbol(&w, 0, 0) == 'C'); /* 唯一空格是原格，新生者在這裡 */
        int veterans = 0;
        for (int y = 0; y < MAP_ROWS; y++)
            for (int x = 0; x < MAP_COLS; x++) veterans += world_symbol(&w, y, x) == '@';
        CHECK(veterans == 1);
    }
}

static void add_to_random_empty_cell(void) {
    static int seen[MAP_ROWS][MAP_COLS];
    int distinct = 0;
    for (uint64_t seed = 0; seed < 2000; seed++) {
        world_clear(&w, seed);
        CHECK(world_add_random(&w, seed % 2 ? PRODUCER : CONSUMER) == 1);
        int p, c;
        world_count(&w, &p, &c);
        CHECK(p == (int)(seed % 2) && c == 1 - (int)(seed % 2));
        for (int y = 0; y < MAP_ROWS; y++)
            for (int x = 0; x < MAP_COLS; x++)
                if (w.cell[y][x].kind != EMPTY && !seen[y][x]) {
                    seen[y][x] = 1;
                    distinct++;
                }
    }
    CHECK(distinct > 1000); /* 位置是隨機的，不是固定某幾格 */

    /* 只剩一個空格時一定放在那裡。 */
    for (uint64_t seed = 0; seed < 100; seed++) {
        world_clear(&w, seed);
        fill(PRODUCER);
        place(5, 7, EMPTY, 0);
        w.lived[5][7] = 30; /* 上一隻消費者留下的資料 */
        CHECK(world_add_random(&w, CONSUMER) == 1);
        CHECK(w.cell[5][7].kind == CONSUMER && world_symbol(&w, 5, 7) == 'C');
    }
}

static void add_on_full_map_is_ignored(void) {
    static World before;
    world_clear(&w, 9);
    CHECK(world_populate(&w, 960, 960));
    before = w;
    CHECK(world_add_random(&w, PRODUCER) == 0);
    CHECK(world_add_random(&w, CONSUMER) == 0);
    CHECK(memcmp(&before, &w, sizeof w) == 0); /* 地圖與亂數狀態都不變 */
}

/* 回合之間加入的生物，下一回合行動一次。 */
static void added_organism_acts_next_turn(void) {
    for (uint64_t seed = 0; seed < 100; seed++) {
        int y = 0, x = 0, p, c;
        world_clear(&w, seed);
        CHECK(world_add_random(&w, CONSUMER) == 1);
        CHECK(find_consumer(&y, &x) && w.cell[y][x].hungry == 0 && w.lived[y][x] == 0);
        world_update(&w);
        CHECK(find_consumer(&y, &x) && w.cell[y][x].hungry == 1 && w.lived[y][x] == 1);

        world_clear(&w, seed);
        CHECK(world_add_random(&w, PRODUCER) == 1);
        for (int turn = 1; turn <= 4; turn++) {
            world_update(&w);
            world_count(&w, &p, &c);
            CHECK(p == (turn < 4 ? 1 : 2));
        }
    }
}

static void adding_updates_peaks(void) {
    Stats s;
    world_clear(&w, 2);
    stats_reset(&s, &w);
    CHECK(stats_add(&s, &w, PRODUCER) == 1);
    CHECK(stats_add(&s, &w, CONSUMER) == 1);
    CHECK(s.turn == 0 && s.peak_producers == 1 && s.peak_consumers == 1 && s.peak_total == 2);
}

int main(void) {
    symbols();
    starving_symbol_means_dies_next_turn();
    veteran_after_twelve_turns();
    newborn_is_not_veteran();
    add_to_random_empty_cell();
    add_on_full_map_is_ignored();
    added_organism_acts_next_turn();
    adding_updates_peaks();
    return test_summary("test_features");
}
