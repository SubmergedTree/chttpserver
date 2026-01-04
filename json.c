
#include <string.h>
#include <stdio.h>

#include "json.h"


JsonBuilder json_make(Arena* arena, size_t initial_cap) {
    JsonBuilder jb;
    jb.sb = (StrBuilder){
        .ptr = arena_alloc(arena, initial_cap),
        .len = 0,
        .capacity = initial_cap,
        .arena = arena
    };

    jb.stack_cap = 8;
    jb.stack_len = 0;
    jb.stack = arena_alloc(arena, jb.stack_cap * sizeof(JsonContext));
    jb.arena = arena;

    return jb;
}

static void json_push_ctx(JsonBuilder* jb, JsonContextKind kind) {
    if (jb->stack_len == jb->stack_cap) {
        size_t new_cap = jb->stack_cap * 2;
        JsonContext* new_stack = arena_alloc(jb->arena, new_cap * sizeof(JsonContext));
        memcpy(new_stack, jb->stack, jb->stack_len * sizeof(JsonContext));
        jb->stack = new_stack;
        jb->stack_cap = new_cap;
    }
    jb->stack[jb->stack_len++] = (JsonContext){ .kind = kind, .first = true };
}

static JsonContext* json_top(JsonBuilder* jb) {
    return jb->stack_len ? &jb->stack[jb->stack_len - 1] : NULL;
}

static void json_before_value(JsonBuilder* jb) {
    JsonContext* top = json_top(jb);
    if (!top) return;

    if (!top->first) {
        sb_push_char(&jb->sb, ',');
    } else {
        top->first = false;
    }
}

static void json_escape_string(JsonBuilder* jb, StrSlice s) {
    sb_push_char(&jb->sb, '"');
    for (size_t i = 0; i < s.len; i++) {
        unsigned char c = (unsigned char)s.ptr[i];
        switch (c) {
            case '\"': sb_push_cstr(&jb->sb, "\\\""); break;
            case '\\': sb_push_cstr(&jb->sb, "\\\\"); break;
            case '\b': sb_push_cstr(&jb->sb, "\\b");  break;
            case '\f': sb_push_cstr(&jb->sb, "\\f");  break;
            case '\n': sb_push_cstr(&jb->sb, "\\n");  break;
            case '\r': sb_push_cstr(&jb->sb, "\\r");  break;
            case '\t': sb_push_cstr(&jb->sb, "\\t");  break;
            default:
                if (c < 0x20) {
                    // minimal: escape as \u00XX
                    char buf[7];
                    snprintf(buf, sizeof(buf), "\\u%04X", c);
                    sb_push_cstr(&jb->sb, buf);
                } else {
                    sb_push_char(&jb->sb, (char)c);
                }
        }
    }
    sb_push_char(&jb->sb, '"');
}

void json_begin_object(JsonBuilder* jb) {
    json_before_value(jb);
    sb_push_char(&jb->sb, '{');
    json_push_ctx(jb, JSON_CTX_OBJECT);
}

void json_end_object(JsonBuilder* jb) {
    jb->stack_len--;
    sb_push_char(&jb->sb, '}');
}

void json_begin_array(JsonBuilder* jb) {
    json_before_value(jb);
    sb_push_char(&jb->sb, '[');
    json_push_ctx(jb, JSON_CTX_ARRAY);
}

void json_end_array(JsonBuilder* jb) {
    jb->stack_len--;
    sb_push_char(&jb->sb, ']');
}

void json_string(JsonBuilder* jb, StrSlice value) {
    json_before_value(jb);
    json_escape_string(jb, value);
}

void json_string_c(JsonBuilder* jb, const char* s) {
    json_string(jb, slice_from_cstr(s));
}

void json_bool(JsonBuilder* jb, bool b) {
    json_before_value(jb);
    sb_push_cstr(&jb->sb, b ? "true" : "false");
}

void json_null(JsonBuilder* jb) {
    json_before_value(jb);
    sb_push_cstr(&jb->sb, "null");
}

void json_number_i64(JsonBuilder* jb, long long v) {
    json_before_value(jb);
    char buf[32];
    int n = snprintf(buf, sizeof(buf), "%lld", v);
  //  sb_push_slice(&jb->sb, slice_from_cstr(buf));
    sb_push_slice(&jb->sb, (StrSlice){ buf, (size_t)n });
}

void json_number_f64(JsonBuilder* jb, double v) {
    json_before_value(jb);
    char buf[64];
    int n = snprintf(buf, sizeof(buf), "%.17g", v);
    sb_push_slice(&jb->sb, (StrSlice){ buf, (size_t)n });
}

StrSlice json_finish_slice(JsonBuilder* jb) {
    return sb_to_slice(&jb->sb);
    //return (StrSlice){ jb->sb.ptr, jb->sb.len };
}


/*
Arena* arena = arena_make_ptr(4096, true);
JsonBuilder jb = json_make(arena, 256);

json_begin_object(&jb);
    json_key(&jb, ss_from_cstr("name"));
    json_string_c(&jb, "Bazz");

    json_key(&jb, ss_from_cstr("age"));
    json_number_i64(&jb, 7);

    json_key(&jb, ss_from_cstr("tags"));
    json_begin_array(&jb);
        json_string_c(&jb, "cat");
        json_string_c(&jb, "pet");
    json_end_array(&jb);
json_end_object(&jb);

char* out = json_finish_cstr(&jb);
printf("%s\n", out);


*/