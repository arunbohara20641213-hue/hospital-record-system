/* test_vector.c - dynamic array behaviour incl. growth past old limits. */

#include "test_framework.h"
#include "vector.h"
#include <stdlib.h>

VEC_DECL(int*, intp);
VEC_IMPL(int*, intp)

static void test_push_and_growth(void) {
    vec_intp v;
    static int values[5000];
    int i;
    TF_ASSERT_INT_EQ(vec_intp_init(&v), HS_OK);
    /* Grow well beyond the old 1000-record limit and the initial cap. */
    for (i = 0; i < 5000; i++) {
        values[i] = i;
        if (vec_intp_push(&v, &values[i]) != HS_OK) break;
    }
    TF_ASSERT_INT_EQ((int)v.count, 5000);
    TF_ASSERT_INT_EQ(*v.items[0], 0);
    TF_ASSERT_INT_EQ(*v.items[4999], 4999);
    TF_ASSERT(v.capacity >= v.count);
    vec_intp_free(&v, NULL); /* NULL: do not free static addresses */
    TF_OK();
}

static void test_remove_at(void) {
    vec_intp v;
    int values[5] = {0, 1, 2, 3, 4};
    int i;
    vec_intp_init(&v);
    for (i = 0; i < 5; i++) vec_intp_push(&v, &values[i]);
    vec_intp_remove_at(&v, 2); /* remove 2 -> 0,1,3,4 */
    TF_ASSERT_INT_EQ((int)v.count, 4);
    TF_ASSERT_INT_EQ(*v.items[0], 0);
    TF_ASSERT_INT_EQ(*v.items[1], 1);
    TF_ASSERT_INT_EQ(*v.items[2], 3);
    TF_ASSERT_INT_EQ(*v.items[3], 4);
    vec_intp_remove_at(&v, 99); /* out of range: no-op */
    TF_ASSERT_INT_EQ((int)v.count, 4);
    vec_intp_free(&v, NULL);
    TF_OK();
}

static void test_clear_vs_free(void) {
    vec_intp v;
    int values[20];
    int i;
    vec_intp_init(&v);
    for (i = 0; i < 20; i++) {
        values[i] = i;
        vec_intp_push(&v, &values[i]);
    }
    vec_intp_clear(&v); /* shared-element view semantics */
    TF_ASSERT_INT_EQ((int)v.count, 0);
    TF_ASSERT(v.items == NULL);
    vec_intp_free(&v, NULL); /* safe to free after clear */
    TF_OK();
}

static int g_freed = 0;
static void free_count(int* p) {
    (void)p;
    g_freed++;
}

static void test_free_calls_elem_free(void) {
    vec_intp v;
    int i;
    vec_intp_init(&v);
    for (i = 0; i < 5; i++) {
        int* heap_val = (int*)malloc(sizeof(int));
        *heap_val = i;
        vec_intp_push(&v, heap_val);
    }
    g_freed = 0;
    vec_intp_free(&v, free_count);
    TF_ASSERT_INT_EQ(g_freed, 5);
    TF_OK();
}

void run_tests_vector(void) {
    tf_begin_suite("vector");
    test_push_and_growth();
    test_remove_at();
    test_clear_vs_free();
    test_free_calls_elem_free();
}
