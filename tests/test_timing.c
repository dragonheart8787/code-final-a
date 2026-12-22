/* 時間語意與基本規則。期望值由作業規格推得，不是抄程式輸出。 */
#include "sim.h"
#include "test_util.h"

static World w;

static void place(int y, int x, Kind kind, int age, int hungry) {
    w.cell[y][x] = (Cell){kind, age, hungry, 0};
}

static void count(int *p, int *c) { world_count(&w, p, c); }

static void fill(Kind kind, int age) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) place(y, x, kind, age, 0);
}

/* 單一生產者在第 4、8、12 回合繁殖：1 -> 2 -> 4 -> 8。
 * 從地圖中央出發，12 回合內一定有空位。 */
static void producer_breeds_every_fourth_turn(void) {
    for (uint64_t seed = 0; seed < 200; seed++) {
        world_clear(&w, seed);
        place(12, 40, PRODUCER, 0, 0);
        for (int turn = 1; turn <= 12; turn++) {
            int p, c;
            world_update(&w);
            count(&p, &c);
            int expected = turn < 4 ? 1 : turn < 8 ? 2 : turn < 12 ? 4 : 8;
            CHECK(p == expected);
            CHECK(c == 0);
        }
    }
}

/* 沒有食物的消費者：第 1 到 3 回合活著，第 4 回合死亡。 */
static void consumer_starves_on_fourth_turn(void) {
    for (uint64_t seed = 0; seed < 200; seed++) {
        world_clear(&w, seed);
        place(12, 40, CONSUMER, 0, 0);
        for (int turn = 1; turn <= 4; turn++) {
            int p, c;
            world_update(&w);
            count(&p, &c);
            CHECK(c == (turn < 4 ? 1 : 0));
        }
    }
}

/* 除了角落的消費者，整張圖都是生產者（生產者因此無法移動或繁殖）。
 * 消費者的合法目標只有生產者，所以第 4 回合一定吃到。
 * 同時檢查：進食後繁殖、飢餓歸零、新生者出生回合不行動。 */
static void consumer_eats_on_fourth_turn_and_breeds(int cy, int cx) {
    for (uint64_t seed = 0; seed < 200; seed++) {
        world_clear(&w, seed);
        fill(PRODUCER, 0);
        place(cy, cx, CONSUMER, 0, 3);
        world_update(&w);
        int p, c;
        count(&p, &c);
        CHECK(p == MAP_CELLS - 2); /* 吃掉 1 個，原本的格子生出 1 個消費者 */
        CHECK(c == 2);
        CHECK(w.cell[cy][cx].kind == CONSUMER); /* 唯一的空位就是原本的格子 */
        CHECK(w.cell[cy][cx].hungry == 0);      /* 新生者若有行動，這裡不會是 0 */
        for (int y = 0; y < MAP_ROWS; y++)
            for (int x = 0; x < MAP_COLS; x++)
                if (w.cell[y][x].kind == CONSUMER) CHECK(w.cell[y][x].hungry == 0);
    }
}

/* 剛出生的生產者在出生回合不行動（age 仍是 0）。 */
static void newborn_producer_waits(void) {
    for (uint64_t seed = 0; seed < 200; seed++) {
        world_clear(&w, seed);
        place(0, 0, PRODUCER, 3, 0); /* 左上角：新生者在掃描順序的後面 */
        world_update(&w);
        int p, c;
        count(&p, &c);
        CHECK(p == 2);
        /* 新生者若在出生回合行動，age 會變成 1。 */
        for (int y = 0; y < MAP_ROWS; y++)
            for (int x = 0; x < MAP_COLS; x++)
                if (w.cell[y][x].kind == PRODUCER) CHECK(w.cell[y][x].age == 0);
    }
}

/* 繁殖回合也要先移動。親代移到 8 個鄰格之一，新生者再放到親代新位置
 * 周圍 8 格之一（其中一格是原位），所以原位空著的機率是 7/8。 */
static void producer_moves_before_breeding(void) {
    int origin_empty = 0;
    for (uint64_t seed = 0; seed < 2000; seed++) {
        world_clear(&w, seed);
        place(12, 40, PRODUCER, 3, 0);
        world_update(&w);
        int p, c;
        count(&p, &c);
        CHECK(p == 2);
        if (w.cell[12][40].kind == EMPTY) origin_empty++;
    }
    double rate = origin_empty / 2000.0;
    printf("origin empty after breeding turn: %.4f\n", rate);
    CHECK(rate > 0.85 && rate < 0.90);
}

/* 方向編號必須是 0 1 2 / 7 X 3 / 6 5 4。 */
static void direction_numbering(void) {
    static const int layout[3][3] = {{0, 1, 2}, {7, -1, 3}, {6, 5, 4}};
    for (int d = 0; d < 8; d++) {
        int row = 1 + direction_dy[d], col = 1 + direction_dx[d];
        int inside = row >= 0 && row < 3 && col >= 0 && col < 3;
        CHECK(inside);
        if (inside) CHECK(layout[row][col] == d);
    }
}

/* 繁殖時新生者在親代（移動後）的相鄰空格：繁殖後的兩個生產者一定相鄰。
 * 包含中央、四個角落與四條邊。 */
static void newborn_is_next_to_parent(void) {
    static const int spot[9][2] = {{12, 40}, {0, 0},  {0, 79},  {23, 0}, {23, 79},
                                   {0, 40},  {23, 40}, {12, 0}, {12, 79}};
    for (int s = 0; s < 9; s++) {
        for (uint64_t seed = 0; seed < 500; seed++) {
            world_clear(&w, seed);
            place(spot[s][0], spot[s][1], PRODUCER, 3, 0);
            world_update(&w);
            int ys[2] = {0, 0}, xs[2] = {0, 0}, found = 0;
            for (int y = 0; y < MAP_ROWS; y++)
                for (int x = 0; x < MAP_COLS; x++) {
                    if (w.cell[y][x].kind != PRODUCER) continue;
                    if (found < 2) {
                        ys[found] = y;
                        xs[found] = x;
                    }
                    found++;
                }
            CHECK(found == 2); /* 兩個佔不同的格子：新生者放在空格 */
            if (found != 2) continue;
            int ady = ys[0] > ys[1] ? ys[0] - ys[1] : ys[1] - ys[0];
            int adx = xs[0] > xs[1] ? xs[0] - xs[1] : xs[1] - xs[0];
            CHECK(ady <= 1 && adx <= 1);
        }
    }
}

/* 四個角落與四條邊：只能移到地圖內的相鄰格，而且每個合法方向都會出現。 */
static void borders(Kind kind) {
    static const int spot[8][3] = { /* y, x, 合法鄰格數 */
        {0, 0, 3},  {0, 79, 3}, {23, 0, 3}, {23, 79, 3},
        {0, 40, 5}, {23, 40, 5}, {12, 0, 5}, {12, 79, 5}};
    for (int s = 0; s < 8; s++) {
        int y0 = spot[s][0], x0 = spot[s][1];
        static int seen[MAP_ROWS][MAP_COLS];
        for (int y = 0; y < MAP_ROWS; y++)
            for (int x = 0; x < MAP_COLS; x++) seen[y][x] = 0;
        int distinct = 0;
        for (uint64_t seed = 0; seed < 500; seed++) {
            world_clear(&w, seed);
            place(y0, x0, kind, 0, 0);
            world_update(&w);
            int found = 0;
            for (int y = 0; y < MAP_ROWS; y++)
                for (int x = 0; x < MAP_COLS; x++) {
                    if (w.cell[y][x].kind == EMPTY) continue;
                    found++;
                    int ady = y > y0 ? y - y0 : y0 - y;
                    int adx = x > x0 ? x - x0 : x0 - x;
                    CHECK(ady <= 1 && adx <= 1 && ady + adx > 0);
                    if (!seen[y][x]) distinct++;
                    seen[y][x] = 1;
                }
            CHECK(found == 1);
        }
        CHECK(distinct == spot[s][2]);
    }
}

/* 1920 個生產者、age=3：沒有空位，繁殖失敗、age 保持。 */
static void full_map_producers(void) {
    world_clear(&w, 1);
    fill(PRODUCER, 3);
    for (int turn = 0; turn < 10; turn++) world_update(&w);
    int p, c;
    count(&p, &c);
    CHECK(p == MAP_CELLS);
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) CHECK(w.cell[y][x].age == 3);
}

/* 1920 個消費者：第 4 回合全部死亡。 */
static void full_map_consumers(void) {
    world_clear(&w, 1);
    CHECK(world_populate(&w, 0, MAP_CELLS));
    for (int turn = 1; turn <= 4; turn++) {
        int p, c;
        world_update(&w);
        count(&p, &c);
        CHECK(c == (turn < 4 ? MAP_CELLS : 0));
    }
}

static int same_world(const World *a, const World *b);

/* 生產者找不到空位繁殖。正常流程中，四周全滿時會走到這裡：
 * 直接呼叫要回傳 0、地圖不變；整回合更新後 age 保持、下回合再試。 */
static void producer_breeding_without_space(void) {
    static World before;
    static const int spot[3][2] = {{0, 0}, {23, 79}, {12, 40}};
    for (int s = 0; s < 3; s++) {
        int y = spot[s][0], x = spot[s][1];
        world_clear(&w, 3);
        fill(CONSUMER, 0);
        place(y, x, PRODUCER, 3, 0);
        before = w;
        CHECK(world_try_breed(&w, y, x, PRODUCER) == 0);
        CHECK(same_world(&before, &w));
    }
    world_clear(&w, 3);
    fill(PRODUCER, 3);
    world_update(&w);
    int p, c;
    count(&p, &c);
    CHECK(p == MAP_CELLS && w.cell[12][40].age == 3);
}

/* 消費者找不到空位繁殖。這個分支在正常流程走不到：消費者吃掉生產者時
 * 先移動到該格，原本的格子一定空出來，而且與新位置相鄰。
 * 所以只能直接餵入沒有空位的地圖，呼叫繁殖函式。 */
static void consumer_breeding_without_space(void) {
    static World before;
    static const int spot[3][2] = {{0, 0}, {23, 79}, {12, 40}};
    for (int s = 0; s < 3; s++) {
        int y = spot[s][0], x = spot[s][1];
        world_clear(&w, 4);
        fill(PRODUCER, 0);
        place(y, x, CONSUMER, 0, 0);
        before = w;
        CHECK(world_try_breed(&w, y, x, CONSUMER) == 0);
        CHECK(same_world(&before, &w)); /* 不可覆蓋鄰格的生產者 */

        /* 對照：只留一個空格時要成功，新生者放在那裡且本回合不行動。 */
        int ey = y > 0 ? y - 1 : y + 1;
        place(ey, x, EMPTY, 0, 0);
        CHECK(world_try_breed(&w, y, x, CONSUMER) == 1);
        CHECK(w.cell[ey][x].kind == CONSUMER && w.cell[ey][x].acted == 1);
    }
}

static int same_world(const World *a, const World *b) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) {
            const Cell *p = &a->cell[y][x], *q = &b->cell[y][x];
            if (p->kind != q->kind || p->age != q->age || p->hungry != q->hungry) return 0;
        }
    return 1;
}

static void same_seed_same_result(void) {
    static World a, b, other;
    world_clear(&a, 1234);
    world_clear(&b, 1234);
    world_clear(&other, 1235);
    CHECK(world_populate(&a, 400, 100));
    CHECK(world_populate(&b, 400, 100));
    CHECK(world_populate(&other, 400, 100));
    CHECK(same_world(&a, &b));
    CHECK(!same_world(&a, &other));
    for (int turn = 0; turn < 100; turn++) {
        world_update(&a);
        world_update(&b);
        CHECK(same_world(&a, &b));
    }
}

static void populate_counts(void) {
    static const int cases[][2] = {{0, 0}, {1, 0}, {0, 1}, {100, 20}, {1920, 0}, {0, 1920}, {960, 960}};
    for (int i = 0; i < 7; i++) {
        world_clear(&w, 7);
        CHECK(world_populate(&w, cases[i][0], cases[i][1]));
        int p, c;
        count(&p, &c);
        CHECK(p == cases[i][0] && c == cases[i][1]); /* 有重疊的話數量會變少 */
    }
    CHECK(!world_populate(&w, 1921, 0));
    CHECK(!world_populate(&w, 960, 961));
    CHECK(!world_populate(&w, -1, 0));
    CHECK(!world_populate(&w, 0, -1));
}

/* 滅絕回合與最大族群。單一消費者：第 4 回合滅絕。
 * 單一生產者 12 回合：最大族群 8。 */
static void statistics(void) {
    Stats s;
    world_clear(&w, 5);
    place(12, 40, CONSUMER, 0, 0);
    stats_reset(&s, &w);
    CHECK(s.turn == 0 && s.peak_total == 1 && s.peak_consumers == 1 && s.peak_producers == 0);
    int p = 0, c = 1;
    while (p + c > 0 && s.turn < 100) {
        stats_step(&s, &w);
        count(&p, &c);
    }
    CHECK(s.turn == 4);
    CHECK(s.peak_total == 1 && s.peak_consumers == 1 && s.peak_producers == 0);

    world_clear(&w, 5);
    place(12, 40, PRODUCER, 0, 0);
    stats_reset(&s, &w);
    for (int turn = 0; turn < 12; turn++) stats_step(&s, &w);
    CHECK(s.turn == 12 && s.peak_producers == 8 && s.peak_total == 8 && s.peak_consumers == 0);
}

int main(void) {
    statistics();
    producer_breeds_every_fourth_turn();
    consumer_starves_on_fourth_turn();
    consumer_eats_on_fourth_turn_and_breeds(0, 0);
    consumer_eats_on_fourth_turn_and_breeds(23, 79);
    consumer_eats_on_fourth_turn_and_breeds(12, 40);
    newborn_producer_waits();
    producer_moves_before_breeding();
    producer_breeding_without_space();
    consumer_breeding_without_space();
    direction_numbering();
    newborn_is_next_to_parent();
    borders(PRODUCER);
    borders(CONSUMER);
    full_map_producers();
    full_map_consumers();
    same_seed_same_result();
    populate_counts();
    return test_summary("test_timing");
}
