/* 很小的測試工具。不用 assert()，因為定義 NDEBUG 時 assert 會被關掉。 */
#ifndef ECOSIM_TEST_UTIL_H
#define ECOSIM_TEST_UTIL_H

#include <stdio.h>

static int checks_run = 0;
static int checks_failed = 0;

#define CHECK(condition)                                                      \
    do {                                                                      \
        checks_run++;                                                         \
        if (!(condition)) {                                                   \
            checks_failed++;                                                  \
            if (checks_failed <= 20)                                          \
                printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition);   \
        }                                                                     \
    } while (0)

static int test_summary(const char *name) {
    printf("%s: %d checks, %d failed\n", name, checks_run, checks_failed);
    return checks_failed ? 1 : 0;
}

#endif
