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

static int use_color; /* 終端機支援顏色時為 1 */

/* 顏色只是輔助，沒有顏色時仍靠符號分辨。 */
static void init_colors(void) {
    if (!has_colors() || start_color() == ERR) return;
    short background = COLOR_BLACK;
    if (use_default_colors() == OK) background = -1; /* 沿用終端機背景 */
    init_pair(1, COLOR_GREEN, background);  /* * */
    init_pair(2, COLOR_YELLOW, background); /* C */
    init_pair(3, COLOR_RED, background);    /* ! */
    init_pair(4, COLOR_CYAN, background);   /* @ */
    use_color = 1;
}

static chtype appearance(char symbol) {
    int pair = symbol == '*' ? 1 : symbol == 'C' ? 2 : symbol == '!' ? 3 : symbol == '@' ? 4 : 0;
    if (use_color && pair) return (chtype)symbol | (chtype)COLOR_PAIR(pair);
    return (chtype)symbol;
}

/* 畫地圖上的一格。畫面右下角那一格如果用 mvaddch，游標無法再往後移，
 * curses 會回傳 ERR；改用不移動游標的 mvinsch。 */
static void put_cell(int y, int x, char symbol) {
    if (y == getmaxy(stdscr) - 1 && x == getmaxx(stdscr) - 1)
        mvinsch(y, x, appearance(symbol));
    else
        mvaddch(y, x, appearance(symbol));
}

static void draw_map(void) {
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) put_cell(y, x, world_symbol(&world, y, x));
}

static int is_extinct(void) {
    int producers, consumers;
    world_count(&world, &producers, &consumers);
    return producers + consumers == 0;
}

/* 緊湊模式用的全螢幕資訊面板。 */
static void draw_info(int map_full) {
    int producers, consumers, starving = 0, veterans = 0;
    world_count(&world, &producers, &consumers);
    for (int y = 0; y < MAP_ROWS; y++)
        for (int x = 0; x < MAP_COLS; x++) {
            char symbol = world_symbol(&world, y, x);
            starving += symbol == '!';
            veterans += symbol == '@';
        }
    mvprintw(0, 0, "Information (paused)");
    mvprintw(2, 0, "Turn: %lu", stats.turn);
    mvprintw(3, 0, "Producers (*): %d", producers);
    mvprintw(4, 0, "Consumers (C ! @): %d", consumers);
    mvprintw(5, 0, "  shown as !: %d", starving);
    mvprintw(6, 0, "  shown as @: %d", veterans);
    mvprintw(7, 0, "Seed: %llu", (unsigned long long)seed);
    mvprintw(9, 0, "Legend:  * producer   C consumer");
    mvprintw(10, 0, "         ! starving consumer (dies next turn unless it eats)");
    mvprintw(11, 0, "         @ long-lived consumer (%d turns or more)", CONSUMER_VETERAN_TURNS);
    mvprintw(13, 0, "Keys:    p add producer   c add consumer");
    mvprintw(14, 0, "         space pause/resume   n next step (while paused)");
    mvprintw(15, 0, "         i back to map   q quit");
    if (map_full) mvprintw(17, 0, "Map is full: nothing added.");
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

static void draw(int paused, int info, int map_full) {
    int height, width;
    getmaxyx(stdscr, height, width);
    erase();
    if (height < MAP_ROWS || width < MAP_COLS) {
        mvprintw(0, 0, "Please resize terminal to at least 80x24.");
    } else if (is_extinct()) {
        draw_result();
    } else if (info) {
        draw_info(map_full);
    } else {
        draw_map();
        if (height >= STATUS_HEIGHT) {
            int producers, consumers;
            world_count(&world, &producers, &consumers);
            mvprintw(MAP_ROWS, 0, "Turn: %lu  Producers (*): %d  Consumers (C): %d %s%s",
                     stats.turn, producers, consumers, paused ? "[PAUSED]" : "",
                     map_full ? " MAP FULL" : "");
            mvprintw(MAP_ROWS + 1, 0,
                     "q:quit space:pause n:step p:add* c:addC  !:starving C  @:long-lived C");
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
    printf("按鍵：q 離開、空白鍵暫停/繼續、n 單步（暫停時）、p 加生產者、c 加消費者、"
           "i 資訊面板（終端機少於 26 列時）\n");
    printf("圖例：* 生產者、C 消費者、! 快餓死的消費者、@ 長壽消費者\n");
    printf("亂數種子：%llu\n", (unsigned long long)seed);
    initscr();
    cbreak(); noecho(); curs_set(0); keypad(stdscr, TRUE);
    init_colors();
    stats_reset(&stats, &world);
    int paused = 0;
    int info = 0;     /* 資訊面板是否開啟 */
    int map_full = 0; /* 剛才按加入鍵時是否已滿圖 */
    for (;;) {
        draw(paused, info, map_full);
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
                map_full = 0;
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
            map_full = 0;
        } else if (key == ' ' && !info) {
            paused = !paused;
        } else if ((key == 'p' || key == 'P' || key == 'c' || key == 'C') && !info) {
            /* 回合之間加入，下一回合開始行動。 */
            Kind kind = (key == 'p' || key == 'P') ? PRODUCER : CONSUMER;
            map_full = !stats_add(&stats, &world, kind);
            if (map_full && compact) { /* 緊湊模式沒有狀態列，用面板提示 */
                info = 1;
                paused = 1;
            }
        } else if (key == 'n' && paused && !info) {
            stats_step(&stats, &world);
            map_full = 0;
        } else if (key == ERR && !paused) {
            stats_step(&stats, &world);
            map_full = 0;
        }
    }
    endwin();
    return 0;
}
