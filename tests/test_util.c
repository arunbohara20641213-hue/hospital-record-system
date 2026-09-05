/* test_util.c - string helpers and validators. */

#include "test_framework.h"
#include "util.h"

static void test_trim(void) {
    char s1[] = "  hello world  ";
    char s2[] = "\t\ra\nb\n";
    char s3[] = "notrim";
    util_trim(s1);
    TF_ASSERT_STR_EQ(s1, "hello world");
    util_trim(s2);
    TF_ASSERT_STR_EQ(s2, "a\nb");
    util_trim(s3);
    TF_ASSERT_STR_EQ(s3, "notrim");
    TF_OK();
}

static void test_strcasecmp(void) {
    TF_ASSERT_INT_EQ(util_strcasecmp("Cardiology", "cardiology"), 0);
    TF_ASSERT_INT_EQ(util_strcasecmp("", ""), 0);
    TF_ASSERT(util_strcasecmp("a", "b") < 0);
    TF_ASSERT(util_strcasecmp("B", "a") > 0);
    TF_OK();
}

static void test_strcasestr(void) {
    TF_ASSERT_INT_EQ(util_strcasestr("Hello World", "WORLD"), 6);
    TF_ASSERT_INT_EQ(util_strcasestr("Hello", ""), 0);
    TF_ASSERT_INT_EQ(util_strcasestr("Hello", "xyz"), -1);
    TF_ASSERT_INT_EQ(util_strcasestr("Dr. John Smith", "john sm"), 4);
    TF_OK();
}

static void test_safe_copy(void) {
    char buf[6];
    util_safe_copy(buf, sizeof buf, "short");
    TF_ASSERT_STR_EQ(buf, "short");
    util_safe_copy(buf, sizeof buf, "truncated string");
    TF_ASSERT_STR_EQ(buf, "trunc");
    util_safe_copy(buf, sizeof buf, NULL);
    TF_ASSERT_STR_EQ(buf, "");
    TF_OK();
}

static void test_valid_phone(void) {
    TF_ASSERT(util_valid_phone("+1-555-0100"));
    TF_ASSERT(util_valid_phone("555 0100 ext") == 0); /* letters invalid */
    TF_ASSERT(util_valid_phone("5550100"));
    TF_ASSERT(util_valid_phone("(555) 010-0000"));
    TF_ASSERT(util_valid_phone("12") == 0);      /* too few digits */
    TF_ASSERT(util_valid_phone("") == 0);
    TF_ASSERT(util_valid_phone("abcdef1") == 0);
    TF_OK();
}

static void test_valid_email(void) {
    TF_ASSERT(util_valid_email("john@example.com"));
    TF_ASSERT(util_valid_email("a.b@sub.domain.org"));
    TF_ASSERT(util_valid_email("no-at-sign.com") == 0);
    TF_ASSERT(util_valid_email("@nowhere.com") == 0);
    TF_ASSERT(util_valid_email("user@") == 0);
    TF_ASSERT(util_valid_email("two@@ats.com") == 0);
    TF_ASSERT(util_valid_email("user@nodot") == 0);
    TF_ASSERT(util_valid_email("has space@x.com") == 0);
    TF_OK();
}

static void test_valid_blood(void) {
    TF_ASSERT(util_valid_blood("O+"));
    TF_ASSERT(util_valid_blood("ab-"));
    TF_ASSERT(util_valid_blood("o") == 0);
    TF_ASSERT(util_valid_blood("A++") == 0);
    TF_ASSERT(util_valid_blood("") == 0);
    TF_OK();
}

static void test_valid_age(void) {
    TF_ASSERT(util_valid_age(0));
    TF_ASSERT(util_valid_age(130));
    TF_ASSERT(util_valid_age(131) == 0);
    TF_ASSERT(util_valid_age(-1) == 0);
    TF_OK();
}

void run_tests_util(void) {
    tf_begin_suite("util");
    test_trim();
    test_strcasecmp();
    test_strcasestr();
    test_safe_copy();
    test_valid_phone();
    test_valid_email();
    test_valid_blood();
    test_valid_age();
}
