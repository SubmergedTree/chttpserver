#include <stdio.h>
#include <stdlib.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdbool.h>

#include "arena.h"
#include "http.h"
#include "vector.h"

// Function declarations
int add(int a, int b);
int subtract(int a, int b);
int multiply(int a, int b);
int divide(int a, int b);

// Typedef for function pointer
typedef int (*OperationFunc)(int, int);

typedef struct
{
    int x;
    int y;
} Player;

Player *player_create(Arena *arena, int x, int y)
{
    // Player* p = malloc(sizeof(Player));
    Player *p = arena_alloc(arena, sizeof(Player));
    if (!p)
        return NULL;
    p->x = x;
    p->y = y;
    return p;
}

void player_release(Player *p)
{
    if (p)
    {
        printf("Freeing player at (%d, %d)\n", p->x, p->y);
        free(p);
    }
}

int save_player(Player *p)
{
    if (p)
    {
        FILE *fptr;

        // Open file in write mode ("w" overwrites existing content)
        fptr = fopen("output.txt", "w");
        if (fptr == NULL)
        {
            printf("Error opening file!\n");
            return 1;
        }

        // Write text to the file
        fprintf(fptr, "{");
        fprintf(fptr, " \"x\": %i", p->x);
        fprintf(fptr, " \"y\": %i", p->y);
        fprintf(fptr, "}");

        // Close the file
        fclose(fptr);

        return 0;
    }
    return -1;
}

void print_player(Player *player)
{
    printf("Player %i %i \n", player->x, player->y);
}

typedef struct
{
    char name[256];
} Cat;

typedef struct
{
    OperationFunc doCalc;
} CalcService;

int my_function()
{
    FILE *fp = fopen("data.txt", "r");
    if (!fp)
        return -1;

    char *buffer = malloc(1024);
    if (!buffer)
        goto cleanup_fp;

    // ... do stuff ...
    goto cleanup_buffer;

cleanup_buffer:
    free(buffer);
cleanup_fp:
    fclose(fp);
    return 0;
}

CalcService createCalcService();

HttpResponse handle_http_ping(Map path_params, Map query_params, HeaderVec headers, StrSlice body)
{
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
    /*  Cat cats[2] = {
          {.name = "Bazz"},
          {.name = "Foo"}
      };
      */

    Arena *arena = arena_make_ptr(sizeof(Player) * 2, true);

  /*  Player *p1 = player_create(arena, 10, 20);
    Player *p2 = player_create(arena, 10, 20);
    Player *p3 = player_create(arena, 10, 20);

    if (p1 != NULL)
    {
        printf("Expected\n");
    }

    if (p2 != NULL)
    {
        printf("Expected\n");
    }

    if (p3 != NULL)
    {
        printf("Expected\n");
    }*/

    /* print_player(p1);
     int ok = save_player(p1);
     if (ok) {
         printf("Data written to output.txt\n");
     }*/

    HttpHandlerDescriptor handler_descriptors[2] = {
        {.method = METHOD_GET,
         .path = slice_from_cstr("/foo/${bar}"),
         .handler = handle_http_ping},
         {.method = METHOD_POST,
         .path = slice_from_cstr("/api/login"),
         .handler = handle_http_ping}};

    Handlers handlers = {.handlers_len = 2, .handlers = handler_descriptors};

    http_start_server(8080, handlers);

    arena_free(arena);
    // player_release(p1);

    /*
        OperationFunc op = NULL;
        op = add;
        int result = op(5, 5);
        printf("Result: %d\n", result);
        op = multiply;
        result = op(5, 5);
        printf("Result: %d\n", result);

        CalcService calcService = createCalcService();

        result = calcService.doCalc(3,3);
        printf("Result: %d\n", result);

    */
    return 0;
}

CalcService createCalcService()
{
    CalcService calcService = {
        .doCalc = add};
    return calcService;
}

int add(int a, int b) { return a + b; }
int subtract(int a, int b) { return a - b; }
int multiply(int a, int b) { return a * b; }
int divide(int a, int b) { return b != 0 ? a / b : 0; }