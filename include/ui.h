#ifndef UI_H
#define UI_H

/*
 * ui.h - Screen/menu formatting: colored output, boxed headers,
 *        simple tables and pagination.
 *
 * Colors use ANSI escapes. On Windows the virtual-terminal mode is
 * enabled once via ui_init(); if that fails (or NO_COLOR is set) all
 * output degrades gracefully to plain text.
 */

#include <stddef.h>

/* Call once at program start. */
void ui_init(void);

/* 1 if ANSI colors are active. */
int ui_colors_enabled(void);

/* Boxed banner used for the main menu, e.g. ui_banner("HOSPITAL RECORD SYSTEM"). */
void ui_banner(const char* title);

/* Small section header, e.g. "--- ADD NEW PATIENT ---". */
void ui_subheader(const char* title);

/* Horizontal separator line. */
void ui_line(void);

/* Colored message helpers (printf-style). */
void ui_ok(const char* fmt, ...);
void ui_error(const char* fmt, ...);
void ui_warn(const char* fmt, ...);
void ui_info(const char* fmt, ...);

/* "Press Enter to continue..." */
void ui_pause(void);

/* ---------- tables ---------- */

/* Print a header row. widths[i] is the column width; headers are
 * truncated to fit. Example:
 *   int w[] = {6, 30, 5};
 *   ui_table_sep(3, w);
 *   ui_table_row(3, w, "ID", "NAME", "AGE");
 *   ui_table_sep(3, w); */
void ui_table_sep(int ncols, const int* widths);
void ui_table_row(int ncols, const int* widths, ...);

/* ---------- pagination ---------- */

/* Render one page slice [offset, offset+count) of the collection. */
typedef void (*UiPageFn)(int offset, int count, void* ctx);

/* Paginated display of `total` items, `page_size` per page. The user can
 * navigate with n/p and quit with q (or Enter). render_page is called
 * with the current slice; it must print exactly the requested items. */
void ui_paginate(int total, int page_size, void* ctx, UiPageFn render_page);

#endif /* UI_H */
