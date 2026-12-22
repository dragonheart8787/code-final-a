#include <curses.h>
#include <stdio.h>
#include <time.h>

#include "console.h"
#include "input.h"
#include "sim.h"

static World world;
static Stats stats;
static uint64_t seed; /* 顯示用，方便重現 */

#define STATUS_HEIGHT (MAP_ROWS + 2) /* 有這麼多列才放得下狀態列 */

/* 畫地圖上的一格。畫面右下角那一格如果用 mvaddch，游標無法再往後移，
 * curses 會回傳 ERR；改用不移動游標的 mvinsch。 */
static void put_cell(int y, int x, char symbol) {
    if (y == getmaxy(stdscr) - 1 && x == getmaxx(stdscr) - 1)
        mvinsch(y, x, (chtype)symbol);
    else
        mvaddch(y, x, (chtype)symbol);
}

static void draw_map(void) {
    for (int y = 0; y < MAP_ROWS; y++) {
        for (int x = 0; x < MAP_COLS; x++) {
            Kind kind = world.cell[y][x].kind;
            put_cell(y, x, kind == PRODUCER ? '*' : kind == CONSUMER ? 'C' : ' ');
        }
    }
}

static int is_extinct(void) {
    int producers, consumers;
    world_count(&world, &producers, &consumers);
    return producers + consumers == 0;
}

/* 緊湊模式用的全螢幕資訊面板。 */
static void draw_info(void) {
    int producers, consumers;
    world_count(&world, &producers, &consumers);
    mvprintw(0, 0, "Information (paused)");
    mvprintw(2, 0, "Turn: %lu", stats.turn);
    mvprintw(3, 0, "Producers (*): %d", producers);
    mvprintw(4, 0, "Consumers (C): %d", consumers);
    mvprintw(5, 0, "Seed: %llu", (unsigned long long)seed);
    mvprintw(7, 0, "i: back to map   q: quit");
}

/* 全部滅絕時的結果畫面。 */
static void draw_result(void) {
    mvprintw(0, 0, "All organisms are extinct.");
    mvprintw(2, 0, "Extinction turn: %lu", stats.turn);
    mvprintw(3, 0, "Peak total population: %d", stats.peak_total);
    mvprintw(4, 0, "Peak producers: %d", stats.peak_producers);
    mvprintw(5, 0, "Peak consumers: %d", stats.peak_consumers);
    mvprintw(6, 0, "Seed: %llu", (unsigned long long)seed);
    mvprintw(8, 0, "r: restart with the same initial counts   q: quit");
}

static void draw(int paused, int info) {
    int height, width;
    getmaxyx(stdscr, height, width);
    erase();
    if (height < MAP_ROWS || width < MAP_COLS) {
        mvprintw(0, 0, "Please resize terminal to at least 80x24.");
    } else if (is_extinct()) {
        draw_result();
    } else if (info) {
        draw_info();
    } else {
        draw_map();
        if (height >= STATUS_HEIGHT) {
            int producers, consumers;
            world_count(&world, &producers, &consumers);
            mvprintw(MAP_ROWS, 0, "Turn: %lu  Producers (*): %d  Consumers (C): %d %s",
                     stats.turn, producers, consumers, paused ? "[PAUSED]" : "");
            mvprintw(MAP_ROWS + 1, 0, "q: quit   space: pause/resume   n: next step (while paused)");
        }
    }
    refresh();
}

int main(int argc, char **argv) {
    console_use_utf8();
    seed = (uint64_t)time(NULL);
    if (argc > 2 || (argc == 2 && !parse_seed(argv[1], &seed))) {
        fprintf(stderr, "用法：%s [亂數種子（0 以上的整數）]\n", argv[0]);
        return 1;
    }
    int producers, consumers;
    if (!read_counts(stdin, stdout, &producers, &consumers)) return 1;
    world_clear(&world, seed);
    world_populate(&world, producers, consumers);
    printf("按鍵：q 離開、空白鍵暫停/繼續、n 單步（暫停時）、i 資訊面板（終端機少於 26 列時）\n");
    printf("亂數種子：%llu\n", (unsigned long long)seed);
    initscr();
    cbreak(); noecho(); curs_set(0); keypad(stdscr, TRUE);
    stats_reset(&stats, &world);
    int paused = 0;
    int info = 0; /* 資訊面板是否開啟 */
    for (;;) {
        draw(paused, info);
        int extinct = is_extinct();
        timeout(extinct ? -1 : 300); /* 模擬中每 0.3 秒一個單位時間；結果畫面等按鍵 */
        int key = getch();
#ifdef PDCURSES
        /* PDCurses 要呼叫 resize_term 才會更新視窗大小。 */
        if (key == KEY_RESIZE) resize_term(0, 0);
#endif
        if (key == 'q' || key == 'Q') break;
        if (extinct) {
            if (key == 'r' || key == 'R') {
                /* 相同的初始數量；亂數沿用，所以位置會不同。 */
                world_populate(&world, producers, consumers);
                stats_reset(&stats, &world);
                paused = 0;
                info = 0;
            } else if (key == ERR) {
                break; /* 輸入已關閉，避免空轉 */
            }
            continue;
        }
        int compact = getmaxy(stdscr) < STATUS_HEIGHT;
        if (!compact) info = 0;
        if ((key == 'i' || key == 'I') && compact) {
            info = !info;
            if (info) paused = 1; /* 面板只在暫停中顯示；關閉後按空白鍵繼續 */
        } else if (key == ' ' && !info) {
            paused = !paused;
        } else if (key == 'n' && paused && !info) {
            stats_step(&stats, &world);
        } else if (key == ERR && !paused) {
            stats_step(&stats, &world);
        }
    }
    endwin();
    return 0;
}
