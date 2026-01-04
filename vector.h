#pragma once

#include "arena.h"

#define VECTOR(T)                                                     \
typedef struct {                                                      \
    T* data;                                                          \
    size_t len;                                                       \
    size_t cap;                                                       \
} T##Vec;                                                             \
                                                                      \
static inline T##Vec T##Vec_make(Arena* arena, size_t capacity) {     \
    return (T##Vec){                                                  \
        .data = arena_alloc(arena, sizeof(T) * capacity),             \
        .len = 0,                                                     \
        .cap = capacity                                               \
    };                                                                \
}                                                                     \
                                                                      \
static inline void T##Vec_grow(Arena* arena, T##Vec* vec) {           \
    size_t new_cap = vec->cap == 0 ? 4 : vec->cap * 2;                \
    T* new_data = arena_alloc(arena, sizeof(T) * new_cap);            \
    for (size_t i = 0; i < vec->len; i++)                             \
        new_data[i] = vec->data[i];                                   \
    vec->data = new_data;                                             \
    vec->cap = new_cap;                                               \
}                                                                     \
                                                                      \
static inline void T##Vec_push(Arena* arena, T##Vec* vec, T value) {  \
    if (vec->len >= vec->cap)                                         \
        T##Vec_grow(arena, vec);                                      \
    vec->data[vec->len++] = value;                                    \
}
