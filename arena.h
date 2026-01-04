#pragma once

#include <stdlib.h>
#include <stdbool.h>


typedef struct Arena {
    size_t length;
    size_t capacity;
    bool expandable;
    void* mem;
    struct Arena* next;
} Arena;

Arena* arena_make_ptr(size_t capacity, bool expandable);
void* arena_alloc(Arena* arena, size_t size);
void arena_free(Arena* arena);