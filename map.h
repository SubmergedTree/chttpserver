#pragma once

#include "str_slice.h"
#include "arena.h"

typedef struct { 
    StrSlice key; 
    StrSlice value; 
} KeyValue; 

typedef struct { 
    KeyValue* entries; 
    size_t len; 
    size_t cap; 
} Map;

Map create_map(Arena* arena, size_t capacity);
void map_put(Map* m, StrSlice key, StrSlice value);
StrSlice map_get(Map* m, StrSlice key);
void print_map(Map* m);