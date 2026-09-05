#ifndef DATETIME_H
#define DATETIME_H

/*
 * datetime.h - Strict date/time parsing, validation and formatting.
 *
 * Accepted formats:
 *   dt_parse_date     "YYYY-MM-DD"
 *   dt_parse_datetime "YYYY-MM-DD HH:MM"  (a single 'T' is accepted
 *                                       instead of the space)
 *
 * Anything else - including "2025-2-3", trailing garbage or impossible
 * dates such as 2025-02-30 - is rejected. Leap years are handled.
 */

#include <time.h>
#include <stddef.h>
#include "common.h"

typedef struct {
    int year;  /* 1900..2100 */
    int month; /* 1..12      */
    int day;   /* 1..31      */
    int hour;  /* 0..23      */
    int min;   /* 0..59      */
} DateTime;

/* Parsing (strict). */
HsStatus dt_parse_date(const char* text, DateTime* out);
HsStatus dt_parse_datetime(const char* text, DateTime* out);

/* Field validation (range, month lengths, leap years, and a full
 * mktime round-trip check). */
HsStatus dt_validate(const DateTime* dt);

/* Conversions. dt_to_time_t uses the local timezone; the pair
 * dt_to_time_t/dt_from_time_t always round-trips consistently. */
time_t dt_to_time_t(const DateTime* dt);
void   dt_from_time_t(time_t t, DateTime* out);

void   dt_today(DateTime* out);

/* Comparisons. dt_compare returns <0/0/>0 like strcmp; dt_same_date
 * compares only the calendar date part. */
int dt_compare(const DateTime* a, const DateTime* b);
int dt_same_date(const DateTime* a, const DateTime* b);

/* Day of week, 0 = Monday .. 6 = Sunday. */
int dt_weekday_mon0(const DateTime* dt);

int dt_minutes_of_day(const DateTime* dt);

/* Formatting into caller buffers ("YYYY-MM-DD HH:MM" / "YYYY-MM-DD"). */
void dt_format(const DateTime* dt, char* buf, size_t cap);
void dt_format_date(const DateTime* dt, char* buf, size_t cap);
void dt_format_time_t(time_t t, char* buf, size_t cap);
void dt_format_date_t(time_t t, char* buf, size_t cap);

/* Helpers. */
int dt_is_leap_year(int year);
int dt_days_in_month(int year, int month);

#endif /* DATETIME_H */
