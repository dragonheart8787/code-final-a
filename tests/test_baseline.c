/* 沒有按加入鍵時，逐回合的地圖必須和基準版本（commit 3ef97c0）完全一致。
 * 雜湊涵蓋每一格的 kind、age、hungry。同一份基準在 Linux 和 Windows 都要通過。 */
#include <inttypes.h>
#include <stddef.h>

#include "baseline_hashes.h"
#include "sim.h"
#include "test_util.h"

typedef struct {
    uint64_t seed;
    int producers, consumers;
    const uint64_t *expected; /* 第 0 回合起，每回合一個 */
    size_t count;
} Scenario;

#define SCENARIO(seed, p, c, i) {seed, p, c, hashes_##i, sizeof hashes_##i / sizeof hashes_##i[0]}

static const Scenario scenarios[] = {
    SCENARIO(1, 400, 100, 0), SCENARIO(2, 100, 20, 1), SCENARIO(3, 960, 960, 2),
    SCENARIO(4, 1920, 0, 3),  SCENARIO(5, 0, 1920, 4), SCENARIO(6, 1900, 20, 5),
    SCENARIO(7, 20, 1900, 6), SCENARIO(8, 1919, 1, 7)};

static uint64_t map_hash(const World *w) {
    uint64_t h = 1469598103934665603ULL; /* FNV-1a */
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) {
            const Cell *c = &w->cell[y][x];
            int v[3] = {(int)c->kind, c->age, c->hungry};
            for (int i = 0; i < 3; i++) {
                h ^= (uint64_t)(unsigned char)v[i];
                h *= 1099511628211ULL;
            }
        }
    return h;
}

int main(void) {
    static World w;
    for (size_t s = 0; s < sizeof scenarios / sizeof scenarios[0]; s++) {
        const Scenario *sc = &scenarios[s];
        world_clear(&w, sc->seed);
        CHECK(world_populate(&w, sc->producers, sc->consumers));
        for (size_t turn = 0; turn < sc->count; turn++) {
            if (turn) world_update(&w);
            uint64_t got = map_hash(&w);
            CHECK(got == sc->expected[turn]);
            if (got != sc->expected[turn]) {
                printf("seed %" PRIu64 ": first difference at turn %zu\n", sc->seed, turn);
                break;
            }
        }
    }
    return test_summary("test_baseline");
}
