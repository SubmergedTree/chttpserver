#pragma once

#include <stdbool.h>

#include "arena.h"
#include "vector.h"

// *** Slice ***

#define EMPTY_SLICE (StrSlice){0}

typedef struct { 
    const char* ptr;
    size_t len;
} StrSlice;

VECTOR(StrSlice);

#define make_str_slice_vec(arena, cap) vec_make(arena, SliceVec, StrSlice, cap);

StrSlice slice_from_cstr(const char* s);
StrSlice slice_from_cstr_len(const char* s, size_t length);
StrSlice slice_sub(StrSlice s, size_t start, size_t len);
bool slice_eq(StrSlice a, StrSlice b);
char* slice_to_cstr(StrSlice s, Arena* arena);
size_t slice_until(StrSlice s, size_t start, const char c);
void slice_print(StrSlice s);
bool slice_is_empty(StrSlice s);
void slice_split_vec(StrSlice s, char splitter, StrSliceVec* out_vec, Arena* arena);
bool slice_contains(StrSlice s, const char c);

// TODO slice_get -> access slice with bound check

// *** StrBuilder ***

typedef struct { 
    char* ptr; // pointer inside the arena 
    size_t len; // current length 
    size_t capacity; // reserved space 
    Arena* arena; // where memory comes from 
} StrBuilder;

StrBuilder sb_make(Arena* arena, size_t initial_capacity);
void sb_push_char(StrBuilder* sb, char c);
void sb_push_slice(StrBuilder* sb, StrSlice s);
void sb_push_cstr(StrBuilder* sb, const char* s);
StrSlice sb_to_slice(StrBuilder* sb);
