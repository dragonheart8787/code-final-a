/* 輸入檢查：各種壞輸入、重試上限與 EOF。 */
#include <string.h>

#include "input.h"
#include "test_util.h"

static void good(const char *line, int want_p, int want_c) {
    int p = -7, c = -7;
    CHECK(parse_counts(line, &p, &c) == COUNTS_OK);
    CHECK(p == want_p && c == want_c);
}

static void bad(const char *line, CountsError want) {
    int p = -7, c = -7;
    CountsError got = parse_counts(line, &p, &c);
    if (got != want) printf("input \"%s\": error %d, expected %d\n", line, (int)got, (int)want);
    CHECK(got == want);
    CHECK(p == -7 && c == -7); /* 失敗時不可改動輸出 */
}

/* 把 text 寫進暫存檔當作使用者輸入。回傳 read_counts 的結果。 */
static int run_read(const char *text, int *p, int *c, int *prompts) {
    FILE *in = fopen("test_input_in.tmp", "wb");
    FILE *out = fopen("test_input_out.tmp", "wb+");
    CHECK(in && out);
    if (!in || !out) return -1;
    fputs(text, in);
    fclose(in);
    in = fopen("test_input_in.tmp", "rb");
    CHECK(in != NULL);
    if (!in) return -1;
    int result = read_counts(in, out, p, c);
    rewind(out);
    char line[256];
    *prompts = 0;
    while (fgets(line, sizeof line, out))
        if (strstr(line, "請輸入生產者")) (*prompts)++;
    fclose(in);
    fclose(out);
    remove("test_input_in.tmp");
    remove("test_input_out.tmp");
    return result;
}

int main(void) {
    good("100 20\n", 100, 20);
    good("  100\t20  \r\n", 100, 20);
    good("0 0", 0, 0);
    good("1920 0\n", 1920, 0);
    good("0 1920\n", 0, 1920);
    good("960 960\n", 960, 960);

    bad("", COUNTS_NOT_NUMBER);
    bad("\n", COUNTS_NOT_NUMBER);
    bad("abc def\n", COUNTS_NOT_NUMBER);
    bad("10\n", COUNTS_NOT_NUMBER);
    bad("10abc 5\n", COUNTS_NOT_NUMBER);
    bad("10 5abc\n", COUNTS_NOT_NUMBER);
    bad("10,5\n", COUNTS_NOT_NUMBER);
    bad("10+5\n", COUNTS_NOT_NUMBER);
    bad("3.5 2\n", COUNTS_NOT_NUMBER);
    bad("10 5 7\n", COUNTS_TRAILING);
    bad("10 5 x\n", COUNTS_TRAILING);
    bad("-1 5\n", COUNTS_NEGATIVE);
    bad("5 -1\n", COUNTS_NEGATIVE);
    bad("-99999999999999999999 1\n", COUNTS_NEGATIVE);
    bad("1921 0\n", COUNTS_TOO_LARGE);
    bad("0 1921\n", COUNTS_TOO_LARGE);
    bad("960 961\n", COUNTS_TOO_LARGE);
    bad("4294967301 10\n", COUNTS_TOO_LARGE); /* 舊版會當成 5 */
    bad("10 4294967301\n", COUNTS_TOO_LARGE);
    bad("99999999999999999999 1\n", COUNTS_TOO_LARGE);

    int p = 0, c = 0, prompts = 0;
    CHECK(run_read("3 4\n", &p, &c, &prompts) == 1);
    CHECK(p == 3 && c == 4 && prompts == 1);
    CHECK(run_read("x\n-1 2\n3 4\n", &p, &c, &prompts) == 1);
    CHECK(p == 3 && c == 4 && prompts == 3);
    CHECK(run_read("x\nx\nx\nx\n7 8\n", &p, &c, &prompts) == 1); /* 第 5 次仍可成功 */
    CHECK(p == 7 && c == 8 && prompts == 5);
    CHECK(run_read("x\nx\nx\nx\nx\n7 8\n", &p, &c, &prompts) == 0); /* 只給 5 次 */
    CHECK(prompts == 5);
    CHECK(run_read("", &p, &c, &prompts) == 0); /* EOF 立即結束 */
    CHECK(prompts == 1);
    CHECK(run_read("x\n", &p, &c, &prompts) == 0);
    CHECK(prompts == 2);

    char long_line[600];
    memset(long_line, ' ', sizeof long_line);
    memcpy(long_line, "1 2", 3);
    memcpy(long_line + 400, "9 9\n5 6\n", 9); /* 含結尾的 '\0' */
    CHECK(run_read(long_line, &p, &c, &prompts) == 1);
    CHECK(p == 5 && c == 6 && prompts == 2); /* 過長的整行只算一次錯誤 */

    uint64_t seed = 1;
    CHECK(parse_seed("0", &seed) && seed == 0);
    CHECK(parse_seed("42", &seed) && seed == 42);
    CHECK(parse_seed("18446744073709551615", &seed) && seed == UINT64_MAX);
    CHECK(!parse_seed("18446744073709551616", &seed));
    CHECK(!parse_seed("-1", &seed));
    CHECK(!parse_seed("", &seed));
    CHECK(!parse_seed("12x", &seed));
    CHECK(!parse_seed(" 12", &seed));
    return test_summary("test_input");
}
