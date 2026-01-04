#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "str_slice.h"

// *** StrSlice***

StrSlice slice_from_cstr(const char* s) { 
    return (StrSlice) { 
        .ptr = s, 
        .len = strlen(s) 
    }; 
}

StrSlice slice_from_cstr_len(const char* s, size_t length) {
       return (StrSlice) { 
        .ptr = s, 
        .len = length
    };
}

StrSlice slice_sub(StrSlice s, size_t start, size_t end) {
    if (start > s.len) start = s.len;
    if (end > s.len) end = s.len;
    if (end < start) end = start;
    return (StrSlice){ 
        .ptr = s.ptr + start, 
        .len = end - start 
    };
}

bool slice_eq(StrSlice a, StrSlice b) { 
    if (a.len != b.len) return false; 
    return memcmp(a.ptr, b.ptr, a.len) == 0; 
}

char* slice_to_cstr(StrSlice s, Arena* arena) {
    char* out = arena_alloc(arena, s.len + 1);
    memcpy(out, s.ptr, s.len);
    out[s.len] = '\0';
    return out;
}

size_t slice_until(StrSlice s, size_t start, const char c) {
    size_t i = start;
    while (i < s.len && s.ptr[i] != c) i++;
    return i;
}

void slice_print(StrSlice s) {
    printf("%.*s\n", (int)s.len, s.ptr);
}

bool slice_is_empty(StrSlice s) {
    return s.len == 0 || s.ptr == NULL;
}

void slice_split_vec(StrSlice s, char splitter, StrSliceVec* out_vec, Arena* arena) {
    size_t start = 0;

    for (size_t i = 0; i < s.len; i++) {
        if (s.ptr[i] == splitter) {
            StrSlice slice = {
                .ptr = s.ptr + start,
                .len = i - start
            };
            //vec_push(*out_vec, slice);
            StrSliceVec_push(arena, out_vec, slice);
            start = i + 1;
        }
    }

    StrSlice final_slice = {
        .ptr = s.ptr + start,
        .len = s.len - start
    };
    StrSliceVec_push(arena, out_vec, final_slice);
    //  vec_push(*out_vec, final_slice);
}

bool slice_contains(StrSlice s, const char c) {
    for (size_t i = 0; i < s.len; i++) {
        if (s.ptr[i] == c) {
            return true;
        }
    }
    return false;
}

// *** StrBuilder ***

StrBuilder sb_make(Arena* arena, size_t initial_capacity) {
    char* mem = arena_alloc(arena, initial_capacity);
    return (StrBuilder){
        .ptr = mem,
        .len = 0,
        .capacity = initial_capacity,
        .arena = arena
    };
}

static void sb_grow(StrBuilder* sb, size_t min_capacity) {
    size_t new_cap = sb->capacity * 2;
    if (new_cap < min_capacity) {
        new_cap = min_capacity;
    }

    char* new_mem = arena_alloc(sb->arena, new_cap);

    memcpy(new_mem, sb->ptr, sb->len);

    sb->ptr = new_mem;
    sb->capacity = new_cap;
}

void sb_push_char(StrBuilder* sb, char c) {
    if (sb->len + 1 > sb->capacity)
        sb_grow(sb, sb->len + 1);

    sb->ptr[sb->len++] = c;
}

void sb_push_slice(StrBuilder* sb, StrSlice s) {
    if (sb->len + s.len > sb->capacity) {
        sb_grow(sb, sb->len + s.len);
    }

    memcpy(sb->ptr + sb->len, s.ptr, s.len);
    sb->len += s.len;
}

void sb_push_cstr(StrBuilder* sb, const char* s) { 
    sb_push_slice(sb, slice_from_cstr(s)); 
}

StrSlice sb_to_slice(StrBuilder* sb) { 
    return (StrSlice) {
         .ptr = sb->ptr, 
         .len = sb->len 
    };
}
