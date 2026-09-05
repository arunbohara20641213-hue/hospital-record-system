#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#include "ui.h"
#include "util.h"

#define UI_WIDTH 40

static int g_colors = 0;

#ifdef _WIN32
#include <windows.h>

static int ui_enable_vt(void) {
    HANDLE h;
    DWORD mode = 0;
    h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h == INVALID_HANDLE_VALUE || h == NULL) return 0;
    if (!GetConsoleMode(h, &mode)) return 0;
    if (!SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        return 0;
    return 1;
}
#else
static int ui_enable_vt(void) {
    return 1;
}
#endif

void ui_init(void) {
    const char* no_color = getenv("NO_COLOR");
    if (no_color != NULL && no_color[0] != '\0') {
        g_colors = 0;
        return;
    }
    g_colors = ui_enable_vt();
}

int ui_colors_enabled(void) {
    return g_colors;
}

static const char* col_cyan(void) {
    return g_colors ? "\033[36m" : "";
}
static const char* col_green(void) {
    return g_colors ? "\033[32m" : "";
}
static const char* col_red(void) {
    return g_colors ? "\033[31m" : "";
}
static const char* col_yellow(void) {
    return g_colors ? "\033[33m" : "";
}
static const char* col_reset(void) {
    return g_colors ? "\033[0m" : "";
}

static void ui_hrule(void) {
    int i;
    printf("+");
    for (i = 0; i < UI_WIDTH - 2; i++) printf("-");
    printf("+\n");
}

void ui_banner(const char* title) {
    char line[UI_WIDTH + 1];
    int w = UI_WIDTH - 2; /* space between the pipes */
    int len, left, right, i, pos;
    if (title == NULL) title = "";
    len = (int)strlen(title);
    if (len > w) len = w;
    left = (w - len) / 2;
    right = w - len - left;

    pos = 0;
    line[pos++] = '|';
    line[pos++] = ' ';
    for (i = 0; i < left; i++) line[pos++] = ' ';
    memcpy(line + pos, title, (size_t)len);
    pos += len;
    for (i = 0; i < right; i++) line[pos++] = ' ';
    line[pos++] = ' ';
    line[pos++] = '|';
    line[pos] = '\0';

    printf("%s", col_cyan());
    ui_hrule();
    printf("%s\n", line);
    ui_hrule();
    printf("%s", col_reset());
}

void ui_subheader(const char* title) {
    printf("\n%s--- %s ---%s\n", col_cyan(), title != NULL ? title : "",
           col_reset());
}

void ui_line(void) {
    int i;
    for (i = 0; i < 60; i++) printf("-");
    printf("\n");
}

void ui_ok(const char* fmt, ...) {
    va_list ap;
    printf("%s[OK] ", col_green());
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("%s\n", col_reset());
}

void ui_error(const char* fmt, ...) {
    va_list ap;
    printf("%s[ERROR] ", col_red());
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("%s\n", col_reset());
}

void ui_warn(const char* fmt, ...) {
    va_list ap;
    printf("%s[WARN] ", col_yellow());
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("%s\n", col_reset());
}

void ui_info(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

void ui_pause(void) {
    char tmp[8];
    printf("Press Enter to continue...");
    fflush(stdout);
    util_read_line(tmp, sizeof tmp); /* EOF is fine here */
}

void ui_table_sep(int ncols, const int* widths) {
    int i, j;
    printf("+");
    for (i = 0; i < ncols; i++) {
        for (j = 0; j < widths[i] + 2; j++) printf("-");
        printf("+");
    }
    printf("\n");
}

void ui_table_row(int ncols, const int* widths, ...) {
    va_list ap;
    int i;
    va_start(ap, widths);
    printf("|");
    for (i = 0; i < ncols; i++) {
        const char* cell = va_arg(ap, const char*);
        printf(" %-*.*s |", widths[i], widths[i], cell != NULL ? cell : "");
    }
    printf("\n");
    va_end(ap);
}

void ui_paginate(int total, int page_size, void* ctx, UiPageFn render_page) {
    char line[16];
    int offset = 0;
    if (page_size < 1) page_size = 1;
    if (total <= 0 || render_page == NULL) return;

    for (;;) {
        int count = total - offset;
        if (count > page_size) count = page_size;
        render_page(offset, count, ctx);
        if (offset + count >= total) {
            printf("-- End of list (%d item%s) --\n", total,
                   total == 1 ? "" : "s");
            return;
        }
        printf("-- Showing %d-%d of %d -- [n]ext, [p]rev, [q]uit: ",
               offset + 1, offset + count, total);
        fflush(stdout);
        if (util_read_line(line, sizeof line) == NULL) return;
        util_trim(line);
        if (line[0] == 'n' || line[0] == 'N') {
            offset += count;
        } else if (line[0] == 'p' || line[0] == 'P') {
            offset -= page_size;
            if (offset < 0) offset = 0;
        } else {
            return; /* q, Enter or anything else quits */
        }
    }
}
