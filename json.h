#pragma once

#include <stdbool.h>

#include "str_slice.h"
#include "arena.h"

typedef enum {
    JSON_CTX_OBJECT,
    JSON_CTX_ARRAY
} JsonContextKind;

typedef struct {
    JsonContextKind kind;
    bool first; // true if no elements written yet
} JsonContext;

typedef struct {
    StrBuilder sb;
    JsonContext* stack;
    size_t stack_len;
    size_t stack_cap;
    Arena* arena;
} JsonBuilder;

JsonBuilder json_make(Arena* arena, size_t initial_cap);
void json_begin_object(JsonBuilder* jb);
void json_end_object(JsonBuilder* jb);
void json_begin_array(JsonBuilder* jb);
void json_end_array(JsonBuilder* jb);
void json_string(JsonBuilder* jb, StrSlice value);
void json_string_c(JsonBuilder* jb, const char* s) ;
void json_bool(JsonBuilder* jb, bool b);
void json_null(JsonBuilder* jb);
void json_number_i64(JsonBuilder* jb, long long v);
void json_number_f64(JsonBuilder* jb, double v);
StrSlice json_finish_slice(JsonBuilder* jb);