#include "input.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"

/* 讀一個數字，成功時 *text 移到數字後面。 */
static CountsError parse_one(const char **text, int *value) {
    char *end;
    errno = 0;
    long number = strtol(*text, &end, 10);
    if (end == *text) return COUNTS_NOT_NUMBER;
    if (*end != '\0' && !isspace((unsigned char)*end)) return COUNTS_NOT_NUMBER;
    if (number < 0) return COUNTS_NEGATIVE;
    if (errno == ERANGE || number > MAP_CELLS) return COUNTS_TOO_LARGE;
    *value = (int)number;
    *text = end;
    return COUNTS_OK;
}

CountsError parse_counts(const char *line, int *producers, int *consumers) {
    int p, c;
    CountsError error = parse_one(&line, &p);
    if (error != COUNTS_OK) return error;
    error = parse_one(&line, &c);
    if (error != COUNTS_OK) return error;
    while (isspace((unsigned char)*line)) line++;
    if (*line != '\0') return COUNTS_TRAILING;
    if (p > MAP_CELLS - c) return COUNTS_TOO_LARGE;
    *producers = p;
    *consumers = c;
    return COUNTS_OK;
}

static const char *error_text(CountsError error) {
    switch (error) {
    case COUNTS_NOT_NUMBER: return "請輸入兩個整數。";
    case COUNTS_NEGATIVE: return "數量不可以是負數。";
    case COUNTS_TOO_LARGE: return "總數不可超過 1920。";
    case COUNTS_TRAILING: return "兩個數字後面有多餘的內容。";
    default: return "";
    }
}

int read_counts(FILE *in, FILE *out, int *producers, int *consumers) {
    char line[128];
    for (int attempt = 1; attempt <= INPUT_ATTEMPTS; attempt++) {
        fprintf(out, "請輸入生產者與消費者數量（例如 100 20；總數最多 1920）：\n");
        fflush(out);
        if (!fgets(line, sizeof line, in)) {
            fprintf(out, "沒有輸入，程式結束。\n");
            return 0;
        }
        CountsError error;
        if (!strchr(line, '\n') && !feof(in)) {
            /* 一行太長：把剩下的部分丟掉，避免被當成下一次輸入。 */
            int ch;
            while ((ch = fgetc(in)) != '\n' && ch != EOF) {
            }
            error = COUNTS_TRAILING;
        } else {
            error = parse_counts(line, producers, consumers);
        }
        if (error == COUNTS_OK) return 1;
        fprintf(out, "輸入錯誤：%s（第 %d/%d 次）\n", error_text(error), attempt, INPUT_ATTEMPTS);
    }
    fprintf(out, "錯誤次數過多，程式結束。\n");
    return 0;
}

int parse_seed(const char *text, uint64_t *seed) {
    if (!isdigit((unsigned char)text[0])) return 0; /* 擋掉負號與空字串 */
    char *end;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno == ERANGE || *end != '\0' || value > UINT64_MAX) return 0;
    *seed = (uint64_t)value;
    return 1;
}
