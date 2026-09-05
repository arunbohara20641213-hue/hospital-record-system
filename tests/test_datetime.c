/* test_datetime.c - strict parsing, validation, round-trips. */

#include "test_framework.h"
#include "datetime.h"

static void test_parse_date_valid(void) {
    DateTime dt;
    TF_ASSERT_INT_EQ(dt_parse_date("2026-09-05", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt.year, 2026);
    TF_ASSERT_INT_EQ(dt.month, 9);
    TF_ASSERT_INT_EQ(dt.day, 5);
    TF_ASSERT_INT_EQ(dt.hour, 0);
    TF_ASSERT_INT_EQ(dt.min, 0);
    TF_OK();
}

static void test_parse_date_invalid(void) {
    DateTime dt;
    TF_ASSERT_INT_EQ(dt_parse_date("2025-2-3", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-02-30", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-13-01", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-00-10", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-01-00", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("garbage", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-02-30 extra", &dt),
                     HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-02-30x", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date(NULL, &dt), HS_ERR_NULL);
    TF_OK();
}

static void test_leap_years(void) {
    DateTime dt;
    TF_ASSERT_INT_EQ(dt_parse_date("2024-02-29", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt_parse_date("2025-02-29", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_date("2000-02-29", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt_parse_date("1900-02-29", &dt), HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_days_in_month(2024, 2), 29);
    TF_ASSERT_INT_EQ(dt_days_in_month(2023, 2), 28);
    TF_ASSERT_INT_EQ(dt_days_in_month(2023, 4), 30);
    TF_ASSERT_INT_EQ(dt_days_in_month(2023, 13), 0);
    TF_OK();
}

static void test_parse_datetime(void) {
    DateTime dt;
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 14:30", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt.hour, 14);
    TF_ASSERT_INT_EQ(dt.min, 30);
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05T14:30", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 24:00", &dt),
                     HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 12:60", &dt),
                     HS_ERR_INVALID_DATE);
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 12", &dt),
                     HS_ERR_INVALID_DATE);
    TF_OK();
}

static void test_round_trip(void) {
    DateTime in, out;
    time_t t;
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 14:30", &in), HS_OK);
    t = dt_to_time_t(&in);
    dt_from_time_t(t, &out);
    TF_ASSERT_INT_EQ(dt_compare(&in, &out), 0);
    TF_OK();
}

static void test_weekday(void) {
    DateTime dt;
    /* 2026-09-05 is a Saturday (index 5, 0 = Monday). */
    TF_ASSERT_INT_EQ(dt_parse_date("2026-09-05", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt_weekday_mon0(&dt), 5);
    TF_ASSERT_INT_EQ(dt_parse_date("2026-09-07", &dt), HS_OK);
    TF_ASSERT_INT_EQ(dt_weekday_mon0(&dt), 0); /* Monday */
    TF_OK();
}

static void test_format(void) {
    DateTime dt;
    char buf[32];
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 08:05", &dt), HS_OK);
    dt_format(&dt, buf, sizeof buf);
    TF_ASSERT_STR_EQ(buf, "2026-09-05 08:05");
    dt_format_date(&dt, buf, sizeof buf);
    TF_ASSERT_STR_EQ(buf, "2026-09-05");
    TF_OK();
}

static void test_same_date(void) {
    DateTime a, b;
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 08:00", &a), HS_OK);
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-05 17:30", &b), HS_OK);
    TF_ASSERT(dt_same_date(&a, &b));
    TF_ASSERT_INT_EQ(dt_parse_datetime("2026-09-06 08:00", &b), HS_OK);
    TF_ASSERT(!dt_same_date(&a, &b));
    TF_OK();
}

void run_tests_datetime(void) {
    tf_begin_suite("datetime");
    test_parse_date_valid();
    test_parse_date_invalid();
    test_leap_years();
    test_parse_datetime();
    test_round_trip();
    test_weekday();
    test_format();
    test_same_date();
}
