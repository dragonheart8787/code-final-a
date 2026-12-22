#include <curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "sim.h"

static World world;

static void draw(unsigned long turn, int paused) {
    int height, width, producers = 0, consumers = 0;
    getmaxyx(stdscr, height, width);
    erase();
    if (height < MAP_ROWS + 2 || width < MAP_COLS) {
        mvprintw(0, 0, "Please resize terminal to at least 80 columns x 26 rows.");
        refresh();
        return;
    }
    for (int y = 0; y < MAP_ROWS; y++) {
        for (int x = 0; x < MAP_COLS; x++) {
            Kind kind = world.cell[y][x].kind;
            if (kind == PRODUCER) producers++;
            if (kind == CONSUMER) consumers++;
            mvaddch(y, x, (chtype)(kind == PRODUCER ? '*' : kind == CONSUMER ? 'C' : ' '));
        }
    }
    mvprintw(MAP_ROWS, 0, "Turn: %lu  Producers (*): %d  Consumers (C): %d %s",
             turn, producers, consumers, paused ? "[PAUSED]" : "");
    mvprintw(MAP_ROWS + 1, 0, "q: quit   space: pause/resume   n: next step (while paused)");
    refresh();
}

static int read_counts(int *producers, int *consumers) {
    char line[128], extra;
    printf("請輸入生產者與消費者數量（例如 100 20；總數最多 1920）：\n");
    if (!fgets(line, sizeof line, stdin) ||
        sscanf(line, "%d %d %c", producers, consumers, &extra) != 2 ||
        *producers < 0 || *consumers < 0 ||
        *producers > MAP_CELLS || *consumers > MAP_CELLS - *producers) {
        fprintf(stderr, "輸入錯誤：請輸入兩個非負整數，總數不可超過 1920。\n");
        return 0;
    }
    return 1;
}

int main(void) {
    int producers, consumers;
    if (!read_counts(&producers, &consumers)) return 1;
    world_clear(&world, (uint64_t)time(NULL));
    world_populate(&world, producers, consumers);
    initscr();
    cbreak(); noecho(); curs_set(0);
    timeout(300); /* 每 0.3 秒一個單位時間 */
    unsigned long turn = 0;
    int paused = 0;
    draw(turn, paused);
    for (;;) {
        int key = getch();
        if (key == 'q' || key == 'Q') break;
        if (key == ' ') paused = !paused;
        else if (key == 'n' && paused) { world_update(&world); turn++; }
        else if (key == ERR && !paused) { world_update(&world); turn++; }
        draw(turn, paused);
    }
    endwin();
    return 0;
}
