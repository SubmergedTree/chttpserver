#pragma once

#include <stdbool.h>

typedef struct {
    StrSlice message;
} Error;

static inline Error make_error(const char* error_msg) {
    return (Error) {
        .message = slice_from_cstr(error_msg)
    };
}

#define RESULT(R)                                                       \
typedef struct {                                                        \
    bool ok;                                                            \
    R result;                                                           \
    Error error;                                                        \
} R##Result;                                                            \
                                                                        \
static inline R##Result R##Result_success(R r) {                        \
    return (R##Result) {                                                \
        .ok = true,                                                     \
        .result = r                                                     \
    };                                                                  \
}                                                                       \
                                                                        \
static inline R##Result R##Result_fail(Error e) {                       \
    return (R##Result) {                                                \
        .ok = false,                                                    \
        .error = e                                                      \
    };                                                                  \
}
