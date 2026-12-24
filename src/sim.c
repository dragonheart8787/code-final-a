#include "sim.h"

#include <string.h>

const int direction_dy[DIRECTIONS] = {-1, -1, -1, 0, 1, 1, 1, 0};
const int direction_dx[DIRECTIONS] = {-1, 0, 1, 1, 1, 0, -1, -1};

/* splitmix64：短小的亂數產生器。不用 rand() 是為了讓同一個種子
 * 在 Linux 和 Windows 得到相同結果。 */
int world_random(World *world, int n) {
    uint64_t z = (world->rng += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= z >> 31;
    return (int)(z % (uint64_t)n);
}

void world_clear(World *world, uint64_t seed) {
    memset(world->cell, 0, sizeof world->cell);
    memset(world->lived, 0, sizeof world->lived);
    world->rng = seed;
}

int world_populate(World *world, int producers, int consumers) {
    if (producers < 0 || consumers < 0 || producers > MAP_CELLS ||
        consumers > MAP_CELLS - producers)
        return 0;
    memset(world->cell, 0, sizeof world->cell);
    memset(world->lived, 0, sizeof world->lived);
    int positions[MAP_CELLS];
    for (int i = 0; i < MAP_CELLS; i++) positions[i] = i;
    /* Fisher-Yates 洗牌，避免重複放在同一格。 */
    for (int i = MAP_CELLS - 1; i > 0; i--) {
        int j = world_random(world, i + 1);
        int temp = positions[i];
        positions[i] = positions[j];
        positions[j] = temp;
    }
    for (int i = 0; i < producers + consumers; i++) {
        int p = positions[i];
        world->cell[p / MAP_COLS][p % MAP_COLS].kind = i < producers ? PRODUCER : CONSUMER;
    }
    return 1;
}

void world_count(const World *world, int *producers, int *consumers) {
    *producers = 0;
    *consumers = 0;
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) {
            if (world->cell[y][x].kind == PRODUCER) (*producers)++;
            if (world->cell[y][x].kind == CONSUMER) (*consumers)++;
        }
}

/* 從周圍符合條件的位置中隨機挑選一格；超出邊界不允許。 */
static int neighbor(World *world, int y, int x, Kind kind, int *ny, int *nx) {
    int candidates[8], count = 0;
    for (int d = 0; d < 8; d++) {
        int yy = y + direction_dy[d], xx = x + direction_dx[d];
        if (yy >= 0 && yy < MAP_ROWS && xx >= 0 && xx < MAP_COLS &&
            world->cell[yy][xx].kind == kind)
            candidates[count++] = d;
    }
    if (!count) return 0;
    int d = candidates[world_random(world, count)];
    *ny = y + direction_dy[d];
    *nx = x + direction_dx[d];
    return 1;
}

int world_try_breed(World *world, int y, int x, Kind kind) {
    int ny, nx;
    if (!neighbor(world, y, x, EMPTY, &ny, &nx)) return 0;
    world->cell[ny][nx] = (Cell){kind, 0, 0, 1}; /* acted=1：下一回合才行動 */
    world->lived[ny][nx] = 0;
    return 1;
}

static void update_producer(World *world, int y, int x) {
    Cell animal = world->cell[y][x];
    animal.acted = 1;

    /* 每回合先移動（周圍沒有空格就留在原地）。 */
    int ny, nx;
    if (neighbor(world, y, x, EMPTY, &ny, &nx)) {
        world->cell[y][x] = (Cell){0};
        y = ny;
        x = nx;
    }
    world->cell[y][x] = animal; /* 親代先佔好位置，新生者才不會蓋到牠 */

    /* 移動後，第 4 回合起嘗試繁殖；沒空位就保留資格，下一回合再試。 */
    if (animal.age >= PRODUCER_BREED_TURN - 1) {
        if (world_try_breed(world, y, x, PRODUCER)) world->cell[y][x].age = 0;
    } else {
        world->cell[y][x].age++;
    }
}

/* 消費者策略只寫在這個函式，之後要改策略只動這裡。
 * Classic：在 8 個鄰格中「空格或生產者」裡均勻隨機選一格。 */
int consumer_choose_target(World *world, int y, int x, int *ny, int *nx) {
    int candidates[8], count = 0;
    for (int d = 0; d < 8; d++) {
        int yy = y + direction_dy[d], xx = x + direction_dx[d];
        if (yy >= 0 && yy < MAP_ROWS && xx >= 0 && xx < MAP_COLS &&
            world->cell[yy][xx].kind != CONSUMER)
            candidates[count++] = d;
    }
    if (!count) return 0;
    int d = candidates[world_random(world, count)];
    *ny = y + direction_dy[d];
    *nx = x + direction_dx[d];
    return 1;
}

static void update_consumer(World *world, int y, int x) {
    Cell *current = &world->cell[y][x];
    Cell animal = *current;
    animal.acted = 1;
    int lived = world->lived[y][x] + 1; /* 存活回合數要跟著消費者移動 */
    int ny, nx;
    int found = consumer_choose_target(world, y, x, &ny, &nx);
    if (found && world->cell[ny][nx].kind == PRODUCER) {
        /* 移到生產者的格子：吃掉牠，再嘗試繁殖。 */
        animal.hungry = 0;
        world->cell[ny][nx] = animal;
        world->lived[ny][nx] = lived;
        *current = (Cell){0};
        world_try_breed(world, ny, nx, CONSUMER);
    } else if (animal.hungry >= CONSUMER_STARVE_TURN - 1) {
        *current = (Cell){0}; /* 第 4 回合也先選過目標，沒吃到才死。 */
    } else {
        animal.hungry++;
        if (found) {
            world->cell[ny][nx] = animal;
            world->lived[ny][nx] = lived;
            *current = (Cell){0};
        } else {
            *current = animal;
            world->lived[y][x] = lived;
        }
    }
}

void world_update(World *world) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) world->cell[y][x].acted = 0;

    /* 先處理全部生產者，再處理全部消費者。新生個體下一回合才行動。 */
    for (int kind = PRODUCER; kind <= CONSUMER; kind++) {
        for (int y = 0; y < MAP_ROWS; y++) {
            for (int x = 0; x < MAP_COLS; x++) {
                const Cell *current = &world->cell[y][x];
                if (current->kind != (Kind)kind || current->acted) continue;
                if (kind == PRODUCER)
                    update_producer(world, y, x);
                else
                    update_consumer(world, y, x);
            }
        }
    }
}

static void record_peaks(Stats *stats, const World *world) {
    int producers, consumers;
    world_count(world, &producers, &consumers);
    if (producers > stats->peak_producers) stats->peak_producers = producers;
    if (consumers > stats->peak_consumers) stats->peak_consumers = consumers;
    if (producers + consumers > stats->peak_total) stats->peak_total = producers + consumers;
}

void stats_reset(Stats *stats, const World *world) {
    *stats = (Stats){0, 0, 0, 0};
    record_peaks(stats, world);
}

void stats_step(Stats *stats, World *world) {
    world_update(world);
    stats->turn++;
    record_peaks(stats, world);
}

char world_symbol(const World *world, int y, int x) {
    const Cell *cell = &world->cell[y][x];
    if (cell->kind == PRODUCER) return '*';
    if (cell->kind != CONSUMER) return ' ';
    if (cell->hungry >= CONSUMER_STARVE_TURN - 1) return '!'; /* 較急迫，優先顯示 */
    if (world->lived[y][x] >= CONSUMER_VETERAN_TURNS) return '@';
    return 'C';
}

int world_add_random(World *world, Kind kind) {
    int empty[MAP_CELLS];
    int count = 0;
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++)
            if (world->cell[y][x].kind == EMPTY) empty[count++] = y * MAP_COLS + x;
    if (!count) return 0; /* 不取亂數，滿圖時按鍵不影響之後的結果 */
    int p = empty[world_random(world, count)];
    world->cell[p / MAP_COLS][p % MAP_COLS] = (Cell){kind, 0, 0, 0};
    world->lived[p / MAP_COLS][p % MAP_COLS] = 0;
    return 1;
}

int stats_add(Stats *stats, World *world, Kind kind) {
    if (!world_add_random(world, kind)) return 0;
    record_peaks(stats, world);
    return 1;
}
