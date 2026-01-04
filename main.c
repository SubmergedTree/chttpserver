#include <stdio.h>
#include <stdlib.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdbool.h>

#include "arena.h"
#include "http.h"
#include "vector.h"

HttpResponse handle_http_ping(Arena *arena, Map path_params, Map query_params, HeaderVec headers, StrSlice body)
{
    (void)arena; // Fix unused compiler warning

    printf("Headers: \n");
    for (size_t i = 0; i < headers.len; i++) {
        Header h = headers.data[i];
        printf("---\n");
        slice_print(h.name);
        slice_print(h.value);
    }
    printf("PathParams: \n");
    print_map(&path_params);

    printf("QueryParams: \n");
    print_map(&query_params);

    printf("Body: \n");
    slice_print(body);

    printf("Handler handle_http_ping called \n");

    return (HttpResponse) {
        .body = slice_from_cstr("Test body"),
        .http_status = HTTP_OK
    };
}

int main()
{
    HttpHandlerDescriptor handler_descriptors[2] = {
        {.method = METHOD_GET,
         .path = slice_from_cstr("/foo/${bar}"),
         .handler = handle_http_ping},
         {.method = METHOD_POST,
         .path = slice_from_cstr("/api/login"),
         .handler = handle_http_ping}};

    Handlers handlers = {.handlers_len = 2, .handlers = handler_descriptors};

    http_start_server(8080, handlers);
    return 0;
}