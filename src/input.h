/* 輸入檢查。不使用 curses。 */
#ifndef ECOSIM_INPUT_H
#define ECOSIM_INPUT_H

#include <stdint.h>
#include <stdio.h>

#define INPUT_ATTEMPTS 5

typedef enum {
    COUNTS_OK,
    COUNTS_NOT_NUMBER, /* 缺少數字，或數字後面黏著其他字元 */
    COUNTS_NEGATIVE,
    COUNTS_TOO_LARGE,  /* 單一數字或總和超過地圖格數（含溢位） */
    COUNTS_TRAILING    /* 兩個數字後面還有東西 */
} CountsError;

/* 解析「生產者 消費者」一行。失敗時不改變 producers 和 consumers。 */
CountsError parse_counts(const char *line, int *producers, int *consumers);

/* 從 in 讀取數量，最多嘗試 INPUT_ATTEMPTS 次，訊息寫到 out。
 * 成功回傳 1；遇到 EOF 或次數用完回傳 0。 */
int read_counts(FILE *in, FILE *out, int *producers, int *consumers);

/* 解析亂數種子（0 以上的十進位整數）。成功回傳 1。 */
int parse_seed(const char *text, uint64_t *seed);

#endif
