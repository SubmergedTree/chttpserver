#include "http.h"

#include <stdio.h> 
#include <stdlib.h> 
#include <string.h> 
#include <unistd.h> 
#include <arpa/inet.h>

#include "vector.h"
#include "map.h"
#include "str_slice_result.h"

#define MAX_REQUEST_LINE_SIZE 4096 // 4 Kibibytes
#define MAX_AMOUNT_HEADERS 100
#define MAX_HEADER_SIZE 16384 // 16 Kibibytes
#define MAX_REQUEST_SIZE MAX_REQUEST_LINE_SIZE + (MAX_HEADER_SIZE * MAX_AMOUNT_HEADERS)
#define MAX_REQUEST_SIZE_ERR "Max Request size reached"
#define MAX_BODY_LENGTH 4294967295


typedef struct {
    StrSlice method; // TODO map to method enum
    StrSlice path;
    StrSlice version;
    HeaderVec headers;
    StrSlice body;
} Request;

RESULT(Request);

typedef struct {
    StrSlice head; 
    StrSlice leftover;
} HttpHead;

RESULT(HttpHead);

// TODO does not work. We can't gurantee that there is no bit of body in the readed bytes.
HttpHeadResult read_http_head(int client_fd, Arena* arena) {
    StrBuilder sb = sb_make(arena, 4096);
    size_t req_size = 0;
    char temp[2048];

    while (1) {
        int n = read(client_fd, temp, sizeof(temp));
        if (n <= 0) {
            return HttpHeadResult_fail(make_error("Client disconnected"));
        }
        req_size += n;
        if (req_size > MAX_REQUEST_SIZE) {
            return HttpHeadResult_fail(make_error(MAX_REQUEST_SIZE_ERR));
        }


        void* pos = memmem(temp, n, "\r\n\r\n", 4);
        if (pos != NULL) {
            size_t head_bytes = (char*)pos - temp + 4;
            sb_push_slice(&sb, slice_from_cstr_len(temp, head_bytes));
            StrSlice head = sb_to_slice(&sb);

            size_t leftover_bytes = n - head_bytes; 
            StrSlice leftover = slice_from_cstr_len(temp + head_bytes, leftover_bytes);

            HttpHead head_with_leftover = (HttpHead) { 
                .head = head, 
                .leftover = leftover 
            };

            return HttpHeadResult_success(head_with_leftover);
        }

        sb_push_slice(&sb, slice_from_cstr_len(temp, n));
    }     
}

// Non complete list..
bool valid_http_method(StrSlice method) {
    return slice_eq(method, slice_from_cstr("GET")) ||
        slice_eq(method, slice_from_cstr("POST")) ||
        slice_eq(method, slice_from_cstr("PUT")) ||
        slice_eq(method, slice_from_cstr("PATCH")) ||
        slice_eq(method, slice_from_cstr("DELETE"));
}

bool valid_http_version(StrSlice version) {
    return slice_eq(version, slice_from_cstr("HTTP/1.1"));
}


HeaderVecResult http_parse_headers(StrSlice req, Arena* arena) {
    StrSliceVec splitted_req = StrSliceVec_make(arena, 10);
    slice_split_vec(req, '\n', &splitted_req, arena);
    if (splitted_req.len > 100) {
        return HeaderVecResult_fail(make_error("Too many headers"));
    }

    bool invalid_headers = false;
    HeaderVec headers = HeaderVec_make(arena, 5);
    for (size_t i  = 1; i < splitted_req.len; i++) {
        StrSlice header_line = splitted_req.data[i];

        // Hack to remove \r from Header. It would be better to split on \r\n
        if (header_line.len > 0 && header_line.ptr[header_line.len - 1] == '\r') {
             header_line.len -= 1; 
        }

        // Skip empty lines (end of headers) 
        if (header_line.len == 0) { 
            continue; 
        }

        if (header_line.len > MAX_HEADER_SIZE) {
            invalid_headers = true;
            break;
        }
        size_t split_index = slice_until(header_line, 0, ':');
        if (split_index == header_line.len) {
            printf("error: %s", slice_to_cstr(header_line, arena));
            // No ':' found -> invalid Headers -> Invalid Http Request
            invalid_headers = true;
            break;
        }
        StrSlice name = slice_sub(header_line, 0, split_index);
        StrSlice value = slice_sub(header_line, split_index + 2, header_line.len);
        Header header = (Header) {
            .name = name,
            .value = value
        };
        HeaderVec_push(arena, &headers, header);
    }

    if (invalid_headers) {
        return HeaderVecResult_fail(make_error("Invalid Headers"));
    }

    return HeaderVecResult_success(headers);
}

RequestResult validate_and_parse_head(StrSlice head, Arena* arena) {
    size_t method_end = slice_until(head, 0, ' ');
    if (method_end == head.len) {
        return RequestResult_fail(make_error("Invalid head"));
    }
    StrSlice method = slice_sub(head, 0, method_end);
    if (valid_http_method(method) == false) {
        return RequestResult_fail(make_error("Invalid Http method"));
    }

    size_t path_start = method_end + 1; // skip space
    size_t path_end = slice_until(head, path_start, ' ');
    if (path_end == head.len) {
        return RequestResult_fail(make_error("Invalid head"));
    }
    StrSlice path = slice_sub(head, path_start, path_end);

    size_t version_start = path_end + 1; // skip space
    size_t version_end = slice_until(head, version_start, '\r');
    StrSlice version = slice_sub(head, version_start, version_end);
    if (valid_http_version(version) == false) {
        return RequestResult_fail(make_error("Invalid Http version"));
    }

    HeaderVecResult headers = http_parse_headers(head, arena);
    if (headers.ok == false) {
        return RequestResult_fail(make_error("Invalid headers"));
    }

    Request res = (Request){
        .method = method,
        .path = path,
        .version = version,
        .headers = headers.result
    };

    return RequestResult_success(res);
}

StrSliceResult read_http_body(int client_fd, Arena* arena, size_t bytes_to_read, StrSlice already_consumed_body) {
   // printf("Already consumed body: %zu \n", already_consumed_body.len);
    slice_print(already_consumed_body);
    StrBuilder sb = sb_make(arena, 4096);
    sb_push_slice(&sb, already_consumed_body);
    size_t total = sb.len;
    char temp[2048];

    while (total < bytes_to_read) {
        size_t remaining = bytes_to_read - total;
        size_t to_read = remaining < sizeof(temp) ? remaining : sizeof(temp);

        ssize_t n = read(client_fd, temp, to_read);
        if (n < 0) {
            return StrSliceResult_fail(make_error("read() failed"));
        }
        if (n == 0) {
            return StrSliceResult_fail(make_error("Client closed connection early"));
        }

        sb_push_slice(&sb, slice_from_cstr_len(temp, n));
        total += n;
    }

    return StrSliceResult_success(sb_to_slice(&sb));
}


RequestResult http_read_and_validate_request(int client_fd, Arena* arena) {
    HttpHeadResult head = read_http_head(client_fd, arena);
    if (head.ok == false) {
        return RequestResult_fail(head.error);
    }

    RequestResult req_res = validate_and_parse_head(head.result.head, arena);
    if (req_res.ok == false) {
        return RequestResult_fail(req_res.error);
    }

    bool content_length_header_present = false;
    size_t body_length = 0;
    for (size_t i = 0; i < req_res.result.headers.len; i++) {
            Header h = req_res.result.headers.data[i];
            if (slice_eq(h.name, slice_from_cstr("Content-Length"))) {
                body_length = atol(slice_to_cstr(h.value, arena));
                content_length_header_present = true;
            }
    }

   if (content_length_header_present) {
        if (body_length == 0) {
            return RequestResult_fail(make_error("Body length can't be zero"));
        }

        if (body_length > MAX_BODY_LENGTH) {
            return RequestResult_fail(make_error("Body is to large"));
        }
        StrSliceResult body_res = read_http_body(client_fd, arena, body_length, head.result.leftover);
        if(body_res.ok == false) {
            return RequestResult_fail(body_res.error);
        }
        req_res.result.body = body_res.result;
   }

    return req_res;
}

HttpMethod http_method_from_slice(StrSlice slice) {
    if (slice_eq(slice, slice_from_cstr("GET"))) {
        return METHOD_GET;
    } else if (slice_eq(slice, slice_from_cstr("POST"))) {
        return METHOD_POST;
    }

    return METHOD_UNKNOWN;
}

HttpResponse match_http_handler(Request request, Handlers handlers, Arena* arena) {
    for (size_t i = 0; i < handlers.handlers_len; i++) {
        HttpHandlerDescriptor handler_desc = handlers.handlers[i];

        if (http_method_from_slice(request.method) != handler_desc.method) {
            continue;
        }

        StrSliceVec query_param_separated_request_path = StrSliceVec_make(arena, 2);
        slice_split_vec(request.path, '?', &query_param_separated_request_path, arena);

        if (query_param_separated_request_path.len == 0 || query_param_separated_request_path.len > 2) {
            //printf(stderr, "Invalid path\n");
            // TODO Error. Abort.
            continue;
        }
        
        StrSlice request_path = query_param_separated_request_path.data[0];

        bool contains_question_mark = slice_contains(request_path, '?');
        bool contains_dollar_sign = slice_contains(request_path, '$');
        if (contains_question_mark || contains_dollar_sign) {
            //printf(stderr, "Contains invalid characters\n");
            // TODO Error. Abort.
            continue;
        }

        StrSliceVec request_path_parts = StrSliceVec_make(arena, 4);
        slice_split_vec(request_path, '/', &request_path_parts, arena);

        StrSliceVec handler_path_parts = StrSliceVec_make(arena, 4);
        slice_split_vec(handler_desc.path, '/', &handler_path_parts, arena);

        if (request_path_parts.len != handler_path_parts.len) {
            continue;
        }

        Map path_params = create_map(arena, 4);
        bool correct_path = true;

        for (size_t i = 0; i < request_path_parts.len; i++) {
            StrSlice req_path_segment =  request_path_parts.data[i];
            StrSlice h_path_segment =  handler_path_parts.data[i];
            if (h_path_segment.len > 0 && h_path_segment.ptr[0] == '$') {
                StrSlice key = slice_sub(h_path_segment, 2, h_path_segment.len - 1); // remove ${}
                map_put(&path_params, key, req_path_segment);
            } else {
                if (slice_eq(req_path_segment, h_path_segment) == false) {
                    correct_path = false;
                    break;
                }
            }
        }
        
        if (correct_path == false) {
            continue;
        }

        Map query_params = create_map(arena, 4);
        if (query_param_separated_request_path.len == 2) {
            StrSlice query_param_str = query_param_separated_request_path.data[1];
            StrSliceVec query_params_splitted = StrSliceVec_make(arena, 4);
            slice_split_vec(query_param_str, '&', &query_params_splitted, arena);
            for (size_t i = 0; i < query_params_splitted.len; i++) {
                StrSlice query_param_str = query_params_splitted.data[i];
                StrSliceVec query_param_splitted = StrSliceVec_make(arena, 2);
                slice_split_vec(query_param_str, '=', &query_param_splitted, arena);
                if (query_param_splitted.len == 2) {
                    StrSlice k = query_param_splitted.data[0];
                    StrSlice v = query_param_splitted.data[1];
                    map_put(&query_params, k, v);
                } else {
                    // TODO error -> malformed query string
                }
            }
        }

        return handler_desc.handler(path_params, query_params, request.headers, request.body);
    }

    return (HttpResponse) {
        .body = slice_from_cstr("Not Found"),
        .http_status = HTTP_NOT_FOUND
    };
}

void send_http_response(HttpResponse response, Arena* arena, int client_fd) {
    const char* body = slice_to_cstr(response.body, arena);
    int body_len = body ? strlen(body) : 0;

    const long buffer_size = body_len + 1024;
    if (buffer_size > MAX_BODY_LENGTH) {
        // TODO error log max response length reached
        return;
    }

    char buffer[buffer_size];
    
    int n = snprintf(buffer, sizeof(buffer),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        response.http_status.status_code, response.http_status.status_message, body_len, body ? body : ""
    );

    write(client_fd, buffer, n);
}

HttpResponse create_bad_request() {
    return (HttpResponse) {
        .body = slice_from_cstr(HTTP_BAD_REQUEST.status_message),
        .http_status = HTTP_BAD_REQUEST
    };
}

void http_start_server(int port, Handlers handlers) {
    int server_fd, client_fd;
    struct sockaddr_in addr; 
    socklen_t addrlen = sizeof(addr); 

    server_fd = socket(AF_INET, SOCK_STREAM, 0); 
    if (server_fd < 0) { perror("socket"); exit(1); } 

    // Allow quick restart after closing
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)); 

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port); 
    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { 
        perror("bind"); exit(1); 
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen"); 
        exit(1); 
    }

    printf("Server running on http://localhost:%d\n", port);

    while (1) {
        Arena* request_arena = arena_make_ptr(4096, true); // TODO allocate 1 MB to have enough room for Post requests
        client_fd = accept(server_fd, (struct sockaddr*)&addr, &addrlen);
        printf("New client accepted\n");
        if (client_fd < 0) { 
            perror("accept"); 
            goto close_connection;
        }

        RequestResult request_res = http_read_and_validate_request(client_fd, request_arena);
        if (request_res.ok == false) {
            printf("Invalid request: %s\n", slice_to_cstr(request_res.error.message, request_arena));
            goto close_connection;
        }
        Request request = request_res.result;

        HttpResponse http_response = match_http_handler(request, handlers, request_arena);
        send_http_response(http_response, request_arena, client_fd);
close_connection:
        close(client_fd);
        arena_free(request_arena);
    }

    close(server_fd);
}