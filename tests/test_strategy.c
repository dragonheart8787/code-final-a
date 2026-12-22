/* 消費者策略：在合法鄰格（空格或生產者）中均勻隨機選一格。 */
#include "sim.h"
#include "test_util.h"

static World w;

#define TRIALS 20000

/* 生產者在第 1 回合一定先移動。消費者在 (12,40)、生產者在 (12,41)：
 * 生產者有 7 個空格可去，其中 4 個仍與消費者相鄰；之後消費者在 8 個
 * 合法格中選 1 個。吃到的機率 = 4/7 * 1/8 = 1/14，約 0.0714。
 * 「相鄰就一定吃」的舊規則會得到約 0.57。 */
static void eating_frequency_in_a_real_turn(void) {
    int eaten = 0;
    for (uint64_t seed = 0; seed < TRIALS; seed++) {
        world_clear(&w, seed);
        w.cell[12][40] = (Cell){CONSUMER, 0, 0, 0};
        w.cell[12][41] = (Cell){PRODUCER, 0, 0, 0};
        world_update(&w);
        int p, c;
        world_count(&w, &p, &c);
        if (p == 0) eaten++;
    }
    double rate = (double)eaten / TRIALS;
    printf("eating rate in a real turn: %.4f\n", rate);
    CHECK(rate > 0.060 && rate < 0.085);
}

/* 第 4 回合仍先嘗試行動：隨機走到生產者才活下來，走到空格就死亡。 */
static void fourth_turn_is_still_random(void) {
    int survived = 0;
    for (uint64_t seed = 0; seed < TRIALS; seed++) {
        world_clear(&w, seed);
        w.cell[12][40] = (Cell){CONSUMER, 0, 3, 0};
        w.cell[12][41] = (Cell){PRODUCER, 0, 0, 0};
        world_update(&w);
        int p, c;
        world_count(&w, &p, &c);
        if (p == 0) {
            survived++;
            CHECK(c >= 1);
        } else {
            CHECK(c == 0);
        }
    }
    double rate = (double)survived / TRIALS;
    printf("fourth-turn survival rate: %.4f\n", rate);
    CHECK(rate > 0.060 && rate < 0.085);
}

/* 直接檢查策略函式：1 個生產者 + 7 個空格，生產者應佔約 1/8；
 * 同類佔住的格子永遠不會被選到。 */
static void choice_is_uniform_over_legal_cells(void) {
    int hits[3][3] = {{0}};
    world_clear(&w, 99);
    w.cell[11][39] = (Cell){PRODUCER, 0, 0, 0};
    for (int i = 0; i < TRIALS * 4; i++) {
        int ny = 0, nx = 0;
        CHECK(consumer_choose_target(&w, 12, 40, &ny, &nx));
        hits[ny - 11][nx - 39]++;
    }
    CHECK(hits[1][1] == 0); /* 原地不算移動 */
    for (int y = 0; y < 3; y++)
        for (int x = 0; x < 3; x++)
            if (y != 1 || x != 1) CHECK(hits[y][x] > 9500 && hits[y][x] < 10500);

    w.cell[11][40] = (Cell){CONSUMER, 0, 0, 0};
    for (int i = 0; i < TRIALS; i++) {
        int ny = 0, nx = 0;
        CHECK(consumer_choose_target(&w, 12, 40, &ny, &nx));
        CHECK(!(ny == 11 && nx == 40));
    }

    for (int y = 11; y <= 13; y++)
        for (int x = 39; x <= 41; x++) w.cell[y][x] = (Cell){CONSUMER, 0, 0, 0};
    int ny, nx;
    CHECK(!consumer_choose_target(&w, 12, 40, &ny, &nx));
}

int main(void) {
    choice_is_uniform_over_legal_cells();
    eating_frequency_in_a_real_turn();
    fourth_turn_is_still_random();
    return test_summary("test_strategy");
}
