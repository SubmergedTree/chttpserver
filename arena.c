#include <stddef.h>
#include <stdbool.h>
#include <stdalign.h> 
#include <stdio.h>

#include "arena.h"

Arena* arena_make_ptr(size_t capacity, bool expandable) {
    Arena* arena = malloc(sizeof(Arena));
    arena->capacity = capacity;
    arena->length = 0;
    arena->expandable = expandable;
    arena->mem = malloc(capacity);
    arena->next = NULL; 
    return arena; 
}

static size_t align_up(size_t value, size_t alignment) {
    size_t mask = alignment - 1; 
    return (value + mask) & ~mask; 
}

void* arena_alloc(Arena *arena, size_t size) {
    size_t alignment = alignof(max_align_t);
    size_t aligned_length = align_up(arena->length, alignment);
    if (aligned_length + size > arena->capacity) { 
        if (arena->expandable == true) {
            if (arena->next == NULL) {
                //printf("Create new arena\n");
                size_t next_capacity = size > arena->capacity ? size : arena->capacity;
                Arena* next_arena  = arena_make_ptr(next_capacity, arena->expandable);
                arena->next = next_arena;
            }
            return arena_alloc(arena->next, size);
        } else {
            return NULL; 
        }
    }

    void* ptr = (char*)arena->mem + aligned_length;
    arena->length = aligned_length + size;;
    return ptr;
}


void arena_free(Arena* arena) {
    while (arena) {
        Arena* next = arena->next;
        free(arena->mem);
        free(arena);
        arena = next;
    }
}