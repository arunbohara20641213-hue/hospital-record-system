#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "util.h"

static int g_echo = 0;

void util_set_echo(int enable) {
    g_echo = enable ? 1 : 0;
}

char* util_read_line(char* buf, size_t cap) {
    size_t len;
    if (buf == NULL || cap == 0) return NULL;
    if (fgets(buf, (int)cap, stdin) == NULL) return NULL; /* EOF: flag stays set */
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r') buf[--len] = '\0';
    } else {
        /* Buffer filled without newline: the rest of the line is still
         * in stdin - discard it so it never leaks into the next prompt. */
        int c;
        while ((c = getchar()) != EOF && c != '\n') {
            /* discard */
        }
    }
    if (g_echo) {
        printf("%s\n", buf);
        fflush(stdout);
    }
    return buf;
}

HsStatus util_read_string(const char* prompt, char* buf, size_t cap,
                          int required) {
    if (buf == NULL || cap == 0) return HS_ERR_INVALID;
    for (;;) {
        if (prompt != NULL) printf("%s", prompt);
        if (util_read_line(buf, cap) == NULL) return HS_ERR_CANCELLED;
        util_trim(buf);
        if (buf[0] != '\0' || !required) return HS_OK;
        printf("Input cannot be empty. Please try again.\n");
    }
}

HsStatus util_read_int(const char* prompt, int min, int max, int* out) {
    char line[64];
    char* end;
    long v;
    if (out == NULL || min > max) return HS_ERR_INVALID;
    for (;;) {
        printf("%s (%d-%d): ", prompt != NULL ? prompt : "Enter a number",
               min, max);
        fflush(stdout);
        if (util_read_line(line, sizeof line) == NULL) return HS_ERR_CANCELLED;
        util_trim(line);
        if (line[0] == '\0') continue;
        v = strtol(line, &end, 10);
        if (end == line || *end != '\0') {
            printf("Please enter a whole number.\n");
            continue;
        }
        if (v < (long)min || v > (long)max) {
            printf("Please enter a value between %d and %d.\n", min, max);
            continue;
        }
        *out = (int)v;
        return HS_OK;
    }
}

HsStatus util_read_double(const char* prompt, double min, double max,
                          double* out) {
    char line[64];
    char* end;
    double v;
    if (out == NULL || min > max) return HS_ERR_INVALID;
    for (;;) {
        printf("%s (%g-%g): ", prompt != NULL ? prompt : "Enter a number",
               min, max);
        fflush(stdout);
        if (util_read_line(line, sizeof line) == NULL) return HS_ERR_CANCELLED;
        util_trim(line);
        if (line[0] == '\0') continue;
        v = strtod(line, &end);
        if (end == line || *end != '\0') {
            printf("Please enter a number.\n");
            continue;
        }
        if (v < min || v > max) {
            printf("Please enter a value between %g and %g.\n", min, max);
            continue;
        }
        *out = v;
        return HS_OK;
    }
}

int util_confirm(const char* prompt) {
    char line[16];
    printf("%s (y/n): ", prompt != NULL ? prompt : "Are you sure");
    fflush(stdout);
    if (util_read_line(line, sizeof line) == NULL) return 0;
    util_trim(line);
    util_str_lower(line);
    return (strcmp(line, "y") == 0 || strcmp(line, "yes") == 0);
}

void util_trim(char* s) {
    size_t len;
    char* start;
    if (s == NULL) return;
    start = s;
    while (*start != '\0' && isspace((unsigned char)*start)) start++;
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}

int util_strcasecmp(const char* a, const char* b) {
    if (a == NULL || b == NULL) return (a == b) ? 0 : (a == NULL ? -1 : 1);
    for (;;) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        if (*a == '\0') return 0;
        a++;
        b++;
    }
}

int util_strcasestr(const char* haystack, const char* needle) {
    size_t nlen, i;
    const char* p;
    if (haystack == NULL || needle == NULL) return -1;
    nlen = strlen(needle);
    if (nlen == 0) return 0;
    for (p = haystack; *p != '\0'; p++) {
        for (i = 0; i < nlen; i++) {
            if (p[i] == '\0') break;
            if (tolower((unsigned char)p[i]) !=
                tolower((unsigned char)needle[i])) break;
        }
        if (i == nlen) return (int)(p - haystack);
    }
    return -1;
}

void util_str_lower(char* s) {
    if (s == NULL) return;
    for (; *s != '\0'; s++) *s = (char)tolower((unsigned char)*s);
}

char* util_safe_copy(char* dst, size_t cap, const char* src) {
    size_t len;
    if (dst == NULL || cap == 0) return dst;
    if (src == NULL) src = "";
    len = strlen(src);
    if (len >= cap) len = cap - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
    return dst;
}

int util_is_blank(const char* s) {
    if (s == NULL) return 1;
    for (; *s != '\0'; s++) {
        if (!isspace((unsigned char)*s)) return 0;
    }
    return 1;
}

int util_valid_phone(const char* s) {
    int digits = 0;
    if (util_is_blank(s)) return 0;
    for (; *s != '\0'; s++) {
        if (*s >= '0' && *s <= '9') {
            digits++;
        } else if (*s != ' ' && *s != '+' && *s != '-' && *s != '(' &&
                   *s != ')' && *s != '.') {
            return 0;
        }
    }
    return digits >= 7;
}

int util_valid_email(const char* s) {
    const char* at;
    const char* p;
    if (util_is_blank(s)) return 0;
    at = strchr(s, '@');
    if (at == NULL || at == s || at[1] == '\0') return 0;
    if (strchr(at + 1, '@') != NULL) return 0; /* only one @ allowed */
    for (p = s; *p != '\0'; p++) {
        if (*p == ' ' || *p == '\t') return 0;
    }
    return strchr(at + 1, '.') != NULL;
}

int util_valid_blood(const char* s) {
    static const char* const groups[] = {
        "A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"
    };
    size_t i;
    if (s == NULL) return 0;
    for (i = 0; i < (int)(sizeof groups / sizeof groups[0]); i++) {
        if (util_strcasecmp(s, groups[i]) == 0) return 1;
    }
    return 0;
}

int util_valid_age(int age) {
    return age >= 0 && age <= 130;
}

