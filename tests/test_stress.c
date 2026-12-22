/* 隨機壓力測試：多個種子、多種密度（含滿圖），逐回合檢查不變量。
 * 「一格最多一個生物」由二維陣列結構保證，這裡檢查每格的內容合法、
 * 總數不超過 1920，以及一回合內族群不會超過可能的增加量。 */
#include "sim.h"
#include "test_util.h"

static World w;

static void check_cells(void) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) {
            const Cell *c = &w.cell[y][x];
            CHECK(c->kind == EMPTY || c->kind == PRODUCER || c->kind == CONSUMER);
            if (c->kind == EMPTY) CHECK(c->age == 0 && c->hungry == 0);
            if (c->kind == PRODUCER) CHECK(c->age >= 0 && c->age <= 3 && c->hungry == 0);
            if (c->kind == CONSUMER) CHECK(c->hungry >= 0 && c->hungry <= 3 && c->age == 0);
        }
}

static void run(uint64_t seed, int producers, int consumers, int turns) {
    world_clear(&w, seed);
    CHECK(world_populate(&w, producers, consumers));
    int p = producers, c = consumers;
    for (int turn = 0; turn < turns; turn++) {
        int old_p = p, old_c = c;
        world_update(&w);
        world_count(&w, &p, &c);
        CHECK(p + c <= MAP_CELLS);
        CHECK(p <= 2 * old_p); /* 每個生產者最多多一個 */
        CHECK(c <= 2 * old_c); /* 每個消費者最多多一個 */
        check_cells();
    }
}

int main(void) {
    static const int mixes[][2] = {
        {0, 0},      {1, 1},      {100, 20},  {400, 140},  {1900, 20},
        {20, 1900},  {960, 960},  {1920, 0},  {0, 1920},   {1919, 1}};
    for (uint64_t seed = 1; seed <= 20; seed++)
        for (int m = 0; m < 10; m++) run(seed, mixes[m][0], mixes[m][1], 100);
    return test_summary("test_stress");
}
