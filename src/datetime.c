#include <stdio.h>
#include <string.h>
#include <time.h>

#include "datetime.h"

/* ---------- strict scanning helpers ---------- */

/* Scan exactly `ndigits` decimal digits (no more, no fewer). */
static HsStatus scan_exact(const char** p, int ndigits, int* out) {
    int v = 0;
    int n = 0;
    while (n < ndigits && **p >= '0' && **p <= '9') {
        v = v * 10 + (**p - '0');
        (*p)++;
        n++;
    }
    if (n != ndigits) return HS_ERR_INVALID_DATE;
    if (**p >= '0' && **p <= '9') return HS_ERR_INVALID_DATE; /* too many */
    *out = v;
    return HS_OK;
}

static HsStatus scan_sep(const char** p, char c) {
    if (**p != c) return HS_ERR_INVALID_DATE;
    (*p)++;
    return HS_OK;
}

static HsStatus scan_date_part(const char** p, DateTime* out) {
    HsStatus st;
    st = scan_exact(p, 4, &out->year);
    if (st != HS_OK) return st;
    st = scan_sep(p, '-');
    if (st != HS_OK) return st;
    st = scan_exact(p, 2, &out->month);
    if (st != HS_OK) return st;
    st = scan_sep(p, '-');
    if (st != HS_OK) return st;
    st = scan_exact(p, 2, &out->day);
    if (st != HS_OK) return st;
    return HS_OK;
}

/* ---------- parsing ---------- */

HsStatus dt_parse_date(const char* text, DateTime* out) {
    const char* p = text;
    HsStatus st;
    if (text == NULL || out == NULL) return HS_ERR_NULL;
    memset(out, 0, sizeof *out);
    st = scan_date_part(&p, out);
    if (st != HS_OK) return st;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0') return HS_ERR_INVALID_DATE; /* trailing garbage */
    return dt_validate(out);
}

HsStatus dt_parse_datetime(const char* text, DateTime* out) {
    const char* p = text;
    HsStatus st;
    if (text == NULL || out == NULL) return HS_ERR_NULL;
    memset(out, 0, sizeof *out);
    st = scan_date_part(&p, out);
    if (st != HS_OK) return st;
    if (*p != ' ' && *p != 'T') return HS_ERR_INVALID_DATE;
    p++;
    while (*p == ' ') p++;
    st = scan_exact(&p, 2, &out->hour);
    if (st != HS_OK) return st;
    st = scan_sep(&p, ':');
    if (st != HS_OK) return st;
    st = scan_exact(&p, 2, &out->min);
    if (st != HS_OK) return st;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0') return HS_ERR_INVALID_DATE;
    return dt_validate(out);
}

/* ---------- validation ---------- */

int dt_is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int dt_days_in_month(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    if (month == 2 && dt_is_leap_year(year)) return 29;
    return days[month - 1];
}

HsStatus dt_validate(const DateTime* dt) {
    struct tm tmv;
    time_t t;
    struct tm* chk;
    if (dt == NULL) return HS_ERR_NULL;
    if (dt->year < 1900 || dt->year > 2100) return HS_ERR_INVALID_DATE;
    if (dt->month < 1 || dt->month > 12) return HS_ERR_INVALID_DATE;
    if (dt->day < 1 || dt->day > dt_days_in_month(dt->year, dt->month))
        return HS_ERR_INVALID_DATE;
    if (dt->hour < 0 || dt->hour > 23) return HS_ERR_INVALID_DATE;
    if (dt->min < 0 || dt->min > 59) return HS_ERR_INVALID_DATE;

    /* Round-trip through mktime: catches anything the calendar math
     * might normalize away. */
    memset(&tmv, 0, sizeof tmv);
    tmv.tm_year = dt->year - 1900;
    tmv.tm_mon = dt->month - 1;
    tmv.tm_mday = dt->day;
    tmv.tm_hour = dt->hour;
    tmv.tm_min = dt->min;
    tmv.tm_sec = 0;
    tmv.tm_isdst = -1;
    t = mktime(&tmv);
    if (t == (time_t)-1) return HS_ERR_INVALID_DATE;
    chk = localtime(&t);
    if (chk == NULL) return HS_ERR_INVALID_DATE;
    if (chk->tm_year != dt->year - 1900 || chk->tm_mon != dt->month - 1 ||
        chk->tm_mday != dt->day || chk->tm_hour != dt->hour ||
        chk->tm_min != dt->min) {
        return HS_ERR_INVALID_DATE;
    }
    return HS_OK;
}

/* ---------- conversions ---------- */

time_t dt_to_time_t(const DateTime* dt) {
    struct tm tmv;
    if (dt == NULL) return (time_t)-1;
    memset(&tmv, 0, sizeof tmv);
    tmv.tm_year = dt->year - 1900;
    tmv.tm_mon = dt->month - 1;
    tmv.tm_mday = dt->day;
    tmv.tm_hour = dt->hour;
    tmv.tm_min = dt->min;
    tmv.tm_sec = 0;
    tmv.tm_isdst = -1;
    return mktime(&tmv);
}

void dt_from_time_t(time_t t, DateTime* out) {
    struct tm* tmv;
    memset(out, 0, sizeof *out);
    tmv = localtime(&t);
    if (tmv == NULL) return;
    out->year = tmv->tm_year + 1900;
    out->month = tmv->tm_mon + 1;
    out->day = tmv->tm_mday;
    out->hour = tmv->tm_hour;
    out->min = tmv->tm_min;
}

void dt_today(DateTime* out) {
    dt_from_time_t(time(NULL), out);
}

/* ---------- comparisons ---------- */

int dt_compare(const DateTime* a, const DateTime* b) {
    if (a == NULL || b == NULL) return (a == b) ? 0 : (a == NULL ? -1 : 1);
    if (a->year != b->year) return a->year - b->year;
    if (a->month != b->month) return a->month - b->month;
    if (a->day != b->day) return a->day - b->day;
    if (a->hour != b->hour) return a->hour - b->hour;
    if (a->min != b->min) return a->min - b->min;
    return 0;
}

int dt_same_date(const DateTime* a, const DateTime* b) {
    if (a == NULL || b == NULL) return 0;
    return a->year == b->year && a->month == b->month && a->day == b->day;
}

int dt_weekday_mon0(const DateTime* dt) {
    time_t t;
    struct tm* tmv;
    if (dt == NULL) return -1;
    t = dt_to_time_t(dt);
    if (t == (time_t)-1) return -1;
    tmv = localtime(&t);
    if (tmv == NULL) return -1;
    return (tmv->tm_wday + 6) % 7; /* tm_wday: 0=Sun..6=Sat -> 0=Mon..6=Sun */
}

int dt_minutes_of_day(const DateTime* dt) {
    if (dt == NULL) return 0;
    return dt->hour * 60 + dt->min;
}

/* ---------- formatting ---------- */

void dt_format(const DateTime* dt, char* buf, size_t cap) {
    if (dt == NULL || buf == NULL || cap == 0) return;
    snprintf(buf, cap, "%04d-%02d-%02d %02d:%02d",
             dt->year, dt->month, dt->day, dt->hour, dt->min);
}

void dt_format_date(const DateTime* dt, char* buf, size_t cap) {
    if (dt == NULL || buf == NULL || cap == 0) return;
    snprintf(buf, cap, "%04d-%02d-%02d", dt->year, dt->month, dt->day);
}

void dt_format_time_t(time_t t, char* buf, size_t cap) {
    DateTime dt;
    if (buf == NULL || cap == 0) return;
    dt_from_time_t(t, &dt);
    dt_format(&dt, buf, cap);
}

void dt_format_date_t(time_t t, char* buf, size_t cap) {
    DateTime dt;
    if (buf == NULL || cap == 0) return;
    dt_from_time_t(t, &dt);
    dt_format_date(&dt, buf, cap);
}

