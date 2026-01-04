#include "map.h"

#include <stdio.h>

Map create_map(Arena* arena, size_t capacity) {
    return (Map) { 
        .entries = arena_alloc(arena, sizeof(KeyValue) * capacity),
        .len = 0,
        .cap = capacity 
    };
}

void map_put(Map* m, StrSlice key, StrSlice value) { 
    if (m->len >= m->cap) {
        fprintf(stderr, "map_put: capacity exceeded (%zu/%zu)\n", m->len, m->cap);
        return;
     }

    m->entries[m->len++] = (KeyValue) { 
        key, value 
    };
}

StrSlice map_get(Map* m, StrSlice key) {
    for (size_t i = 0; i < m->len; i++) {
        if (slice_eq(m->entries[i].key, key))
            return m->entries[i].value;
    }
    return EMPTY_SLICE;
}

void print_map(Map* m) {
    for (size_t i = 0; i < m->len; i++) {
        StrSlice key = m->entries[i].key;
        StrSlice value = m->entries[i].value;
        printf("Key: ");
        slice_print(key);
        printf("Value: ");
        slice_print(value);
    }
}
