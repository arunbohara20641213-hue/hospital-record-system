#ifndef VECTOR_H
#define VECTOR_H

/*
 * vector.h - Minimal generic dynamic arrays with geometric growth.
 *
 * Usage:
 *   VEC_DECL(Patient*, patient_ptr)   in a header  (typedef + prototypes)
 *   VEC_IMPL(Patient*, patient_ptr)   in one .c    (implementations)
 *
 * Growth doubles capacity starting at 8, so push() is amortized O(1).
 * remove_at() shifts trailing elements (stable order, O(n)).
 * clear() releases the buffer without touching elements (for views of
 * shared pointers); free() releases elements via the callback too.
 */

#include <stdlib.h>
#include <stddef.h>

#include "common.h"

#define VEC_TYPEDEF(T, name)                                  \
    typedef struct vec_##name {                               \
        T* items;                                             \
        size_t count;                                         \
        size_t capacity;                                      \
    } vec_##name

#define VEC_DECL(T, name)                                     \
    VEC_TYPEDEF(T, name);                                     \
    HsStatus vec_##name##_init(vec_##name* v);                \
    HsStatus vec_##name##_reserve(vec_##name* v, size_t min); \
    HsStatus vec_##name##_push(vec_##name* v, T item);        \
    void vec_##name##_remove_at(vec_##name* v, size_t index); \
    void vec_##name##_clear(vec_##name* v);                   \
    void vec_##name##_free(vec_##name* v, void (*elem_free)(T))

#define VEC_IMPL(T, name)                                                     \
    HsStatus vec_##name##_init(vec_##name* v) {                               \
        if (v == NULL) return HS_ERR_NULL;                                    \
        v->items = NULL;                                                      \
        v->count = 0;                                                         \
        v->capacity = 0;                                                      \
        return HS_OK;                                                         \
    }                                                                         \
    HsStatus vec_##name##_reserve(vec_##name* v, size_t min) {                \
        size_t cap;                                                           \
        T* grown;                                                             \
        if (v == NULL) return HS_ERR_NULL;                                    \
        if (min <= v->capacity) return HS_OK;                                 \
        cap = (v->capacity == 0) ? 8 : v->capacity * 2;                       \
        while (cap < min) cap *= 2;                                           \
        grown = (T*)realloc(v->items, cap * sizeof(T));                       \
        if (grown == NULL) return HS_ERR_ALLOC;                               \
        v->items = grown;                                                     \
        v->capacity = cap;                                                    \
        return HS_OK;                                                         \
    }                                                                         \
    HsStatus vec_##name##_push(vec_##name* v, T item) {                       \
        HsStatus st;                                                          \
        if (v == NULL) return HS_ERR_NULL;                                    \
        st = vec_##name##_reserve(v, v->count + 1);                           \
        if (st != HS_OK) return st;                                           \
        v->items[v->count++] = item;                                          \
        return HS_OK;                                                         \
    }                                                                         \
    void vec_##name##_remove_at(vec_##name* v, size_t index) {                \
        size_t i;                                                             \
        if (v == NULL || index >= v->count) return;                           \
        for (i = index; i + 1 < v->count; i++)                                \
            v->items[i] = v->items[i + 1];                                    \
        v->count--;                                                           \
    }                                                                         \
    void vec_##name##_clear(vec_##name* v) {                                  \
        if (v != NULL) {                                                      \
            v->items = NULL;                                                  \
            v->count = 0;                                                     \
            v->capacity = 0;                                                  \
        }                                                                     \
    }                                                                         \
    void vec_##name##_free(vec_##name* v, void (*elem_free)(T)) {             \
        size_t i;                                                             \
        if (v == NULL) return;                                                \
        if (elem_free != NULL)                                                \
            for (i = 0; i < v->count; i++) elem_free(v->items[i]);            \
        free(v->items);                                                       \
        v->items = NULL;                                                      \
        v->count = 0;                                                         \
        v->capacity = 0;                                                      \
    }

#endif /* VECTOR_H */
