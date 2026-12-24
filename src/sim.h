/* 生態系規則。這個檔案和 sim.c 不使用 curses，可以單獨編譯與測試。 */
#ifndef ECOSIM_SIM_H
#define ECOSIM_SIM_H

#include <stdint.h>

#define MAP_ROWS 24
#define MAP_COLS 80 /* 不叫 COLS：curses 已經有一個叫 COLS 的變數。 */
#define MAP_CELLS (MAP_ROWS * MAP_COLS)

#define PRODUCER_BREED_TURN 4  /* 生產者在第幾個回合嘗試繁殖 */
#define CONSUMER_STARVE_TURN 4 /* 消費者第幾個回合仍沒吃到就死亡 */
#define CONSUMER_VETERAN_TURNS 12 /* 消費者存活滿這麼多回合，顯示為長壽 */

/* 八個方向，編號順序：
 *   0 1 2
 *   7 X 3
 *   6 5 4
 * 方向 d 的位移是 (direction_dy[d], direction_dx[d])。 */
#define DIRECTIONS 8
extern const int direction_dy[DIRECTIONS];
extern const int direction_dx[DIRECTIONS];

typedef enum { EMPTY, PRODUCER, CONSUMER } Kind;

typedef struct {
    Kind kind;
    int age;    /* 生產者距離上次繁殖的回合數 */
    int hungry; /* 消費者連續沒有吃到東西的回合數 */
    int acted;  /* 本回合是否已經處理過 */
} Cell;

typedef struct {
    Cell cell[MAP_ROWS][MAP_COLS]; /* 一格一個元素，所以一格最多一個生物 */
    uint64_t rng;                  /* 亂數產生器狀態 */
    int lived[MAP_ROWS][MAP_COLS]; /* 該格消費者已存活的回合數（其他格不使用） */
} World;

/* 清空地圖並設定亂數種子。 */
void world_clear(World *world, uint64_t seed);

/* 隨機放置生物。數量不合法時回傳 0，地圖不變。亂數狀態會繼續沿用。 */
int world_populate(World *world, int producers, int consumers);

/* 前進一個時間單位。 */
void world_update(World *world);

void world_count(const World *world, int *producers, int *consumers);

/* 消費者策略：選出 (y, x) 的消費者這回合的目標格。沒有合法格時回傳 0。 */
int consumer_choose_target(World *world, int y, int x, int *ny, int *nx);

/* 回合數與最大族群（以每回合結束時的數量計算）。 */
typedef struct {
    unsigned long turn;
    int peak_producers;
    int peak_consumers;
    int peak_total;
} Stats;

/* 以目前地圖為第 0 回合，重新開始統計。 */
void stats_reset(Stats *stats, const World *world);

/* 前進一個時間單位並更新統計。 */
void stats_step(Stats *stats, World *world);

/* 在 (y, x) 周圍隨機一個空格放入新生的 kind。
 * 沒有空格時回傳 0，地圖不變。 */
int world_try_breed(World *world, int y, int x, Kind kind);

/* (y, x) 要顯示的符號：' ' 空格、'*' 生產者、'C' 消費者、
 * '!' 快餓死（下一回合沒吃到就死）、'@' 長壽。快餓死優先於長壽。 */
char world_symbol(const World *world, int y, int x);

/* 在隨機空格加入一個生物，下一回合開始行動。
 * 滿圖時回傳 0，地圖與亂數狀態都不變。 */
int world_add_random(World *world, Kind kind);

/* world_add_random，成功時同時更新最大族群。 */
int stats_add(Stats *stats, World *world, Kind kind);

/* 回傳 0 到 n-1 的亂數（n 必須大於 0）。 */
int world_random(World *world, int n);

#endif
