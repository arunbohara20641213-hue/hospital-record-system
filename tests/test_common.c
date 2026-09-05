/* test_common.c - shared state for the test framework. */

#include "test_framework.h"

int tf_passed = 0;
int tf_failed = 0;

void tf_begin_suite(const char* name) {
    printf("\n--- %s ---\n", name != NULL ? name : "");
}
