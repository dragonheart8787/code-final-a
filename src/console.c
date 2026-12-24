/* windows.h 和 curses.h 有名稱衝突，所以放在獨立的檔案。 */
#include "console.h"

#ifdef _WIN32
#include <stdlib.h>
#include <windows.h>

static UINT original_code_page;

static void restore_code_page(void) { SetConsoleOutputCP(original_code_page); }

void console_use_utf8(void) {
    original_code_page = GetConsoleOutputCP();
    if (SetConsoleOutputCP(CP_UTF8)) atexit(restore_code_page);
}
#else
void console_use_utf8(void) {}
#endif
