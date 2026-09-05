#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

/*
 * test_framework.h - Minimal zero-dependency test framework.
 *
 * Unlike assert(), which disappears under -DNDEBUG, TF_* failures are
 * always recorded and reported. Every test must end with TF_OK().
 */

#include <stdio.h>
#include <string.h>

extern int tf_passed;
extern int tf_failed;

void tf_begin_suite(const char* name);

#define TF_ASSERT(cond)                                                   \
    do {                                                                  \
        if (!(cond)) {                                                    \
            tf_failed++;                                                  \
            printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            return;                                                       \
        }                                                                 \
    } while (0)

#define TF_ASSERT_INT_EQ(a, b)                                            \
    do {                                                                  \
        long long _a = (long long)(a), _b = (long long)(b);               \
        if (_a != _b) {                                                   \
            tf_failed++;                                                  \
            printf("    FAIL %s:%d: %s == %s (%lld != %lld)\n",          \
                   __FILE__, __LINE__, #a, #b, _a, _b);                   \
            return;                                                       \
        }                                                                 \
    } while (0)

#define TF_ASSERT_STR_EQ(a, b)                                            \
    do {                                                                  \
        if (strcmp((a), (b)) != 0) {                                      \
            tf_failed++;                                                  \
            printf("    FAIL %s:%d: %s == %s (\"%s\" != \"%s\")\n",      \
                   __FILE__, __LINE__, #a, #b, (a), (b));                 \
            return;                                                       \
        }                                                                 \
    } while (0)

#define TF_ASSERT_PTR_EQ(a, b)                                            \
    do {                                                                  \
        if ((void*)(a) != (void*)(b)) {                                   \
            tf_failed++;                                                  \
            printf("    FAIL %s:%d: %s == %s\n", __FILE__, __LINE__,     \
                   #a, #b);                                               \
            return;                                                       \
        }                                                                 \
    } while (0)

#define TF_ASSERT_PTR_NULL(p) TF_ASSERT((void*)(p) == NULL)

#define TF_OK()                                                           \
    do {                                                                  \
        tf_passed++;                                                      \
        printf("    ok\n");                                               \
    } while (0)

#endif /* TEST_FRAMEWORK_H */
