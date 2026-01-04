#pragma once

#include "arena.h"
#include "str_slice.h"
#include "map.h"
#include "result.h"

typedef enum {
    METHOD_GET,
    METHOD_POST,
    METHOD_PUT,
    METHOD_DELETE,
    METHOD_UNKNOWN
} HttpMethod;

typedef struct {
    int status_code;
    const char* status_message;
} HttpStatus;

typedef struct {
    StrSlice name;
    StrSlice value;
} Header;

VECTOR(Header);
RESULT(HeaderVec);

static const HttpStatus HTTP_OK = (HttpStatus) {
    .status_code = 200,
    .status_message = "OK"
};

static const HttpStatus HTTP_BAD_REQUEST = (HttpStatus) {
    .status_code = 400,
    .status_message = "Bad Request"
};

static const HttpStatus HTTP_METHOD_NOT_ALLOWED = (HttpStatus) {
    .status_code = 405,
    .status_message = "Method Not Allowed"
};

static const HttpStatus HTTP_NOT_FOUND= (HttpStatus) {
    .status_code = 404,
    .status_message = "Not Found"
};

static const HttpStatus HTTP_INTERNAL_SERVER_ERROR= (HttpStatus) {
    .status_code = 500,
    .status_message = "Internal Server Error"
};

typedef struct {
    StrSlice body;
    HttpStatus http_status;
} HttpResponse;


// PathParams, QueryParams, Headers, Body -> ResponseBody
typedef HttpResponse (*HttpHandler)(Map, Map, HeaderVec, StrSlice); // TODO Headers

typedef struct {
    HttpMethod method;
    StrSlice path;
    HttpHandler handler;
} HttpHandlerDescriptor;

typedef struct {
    HttpHandlerDescriptor* handlers;
    size_t handlers_len;
} Handlers;

void http_start_server(int port, Handlers handlers);