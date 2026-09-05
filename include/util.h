#ifndef UTIL_H
#define UTIL_H

/*
 * util.h - Reusable input-validation and string helpers.
 *
 * All input functions are EOF-safe: on EOF they return HS_ERR_CANCELLED
 * (or 0 for confirm) so the menu loop can exit gracefully instead of
 * spinning forever, which was possible with the old scanf-based loop.
 */

#include <stddef.h>
#include "common.h"

/* ---------- line / string input ---------- */

/* Read one line from stdin into buf (max cap bytes incl. NUL).
 * Strips the trailing newline/CR. Discards overflowing characters so
 * they never leak into the next prompt. Returns NULL on EOF/error. */
char* util_read_line(char* buf, size_t cap);

/* When enabled, every line successfully read from stdin is echoed back
 * to stdout. Used for piped/demo sessions and CI logs so the typed
 * input is visible next to each prompt. */
void util_set_echo(int enable);

/* Prompt + read a string. Trims whitespace. If required, refuses empty
 * input. Returns HS_OK, HS_ERR_CANCELLED (EOF) or HS_ERR_INVALID. */
HsStatus util_read_string(const char* prompt, char* buf, size_t cap,
                          int required);

/* Prompt + read an integer in [min, max]. Re-asks on bad input.
 * Returns HS_OK or HS_ERR_CANCELLED on EOF. */
HsStatus util_read_int(const char* prompt, int min, int max, int* out);

/* Prompt + read a double. Returns HS_OK or HS_ERR_CANCELLED. */
HsStatus util_read_double(const char* prompt, double min, double max,
                          double* out);

/* Yes/no confirmation. Blank input or EOF counts as "no". */
int util_confirm(const char* prompt);

/* ---------- string handling ---------- */

/* Trim leading/trailing whitespace in place. */
void util_trim(char* s);

/* Case-insensitive strcmp. */
int util_strcasecmp(const char* a, const char* b);

/* Case-insensitive substring search; returns index or -1. */
int util_strcasestr(const char* haystack, const char* needle);

/* Lowercase in place. */
void util_str_lower(char* s);

/* Bounded copy that always NUL-terminates. Returns dst. */
char* util_safe_copy(char* dst, size_t cap, const char* src);

int util_is_blank(const char* s);

/* ---------- field validators (1 = valid, 0 = invalid) ---------- */

/* 7+ chars from digits, space, + - ( ) . */
int util_valid_phone(const char* s);

/* Loose RFC-ish check: one '@', text on both sides, no spaces,
 * a dot in the domain part. */
int util_valid_email(const char* s);

/* Exactly one of A+, A-, B+, B-, AB+, AB-, O+, O- (case-insensitive). */
int util_valid_blood(const char* s);

/* 0..130 */
int util_valid_age(int age);

#endif /* UTIL_H */
