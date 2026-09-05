/* test_main.c - test suite entry point. */

#include <stdio.h>
#include "test_framework.h"

void run_tests_util(void);
void run_tests_datetime(void);
void run_tests_vector(void);
void run_tests_hospital(void);

int main(void) {
    printf("========================================\n");
    printf("Hospital Record System - test suite\n");
    printf("========================================\n");

    run_tests_util();
    run_tests_datetime();
    run_tests_vector();
    run_tests_hospital();

    printf("\n========================================\n");
    printf("Tests passed: %d, failed: %d\n", tf_passed, tf_failed);
    printf("========================================\n");
    return tf_failed == 0 ? 0 : 1;
}
