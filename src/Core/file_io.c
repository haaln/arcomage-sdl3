#include "file_io.h"

#include "Core/StdAfx.h"

#include <stdio.h>

/**
 * Remember to free the string you get.
 */
string_t *read_file_into_stack(const char *filename, struct stack_t *stack_allocator)
{
    string_t *result = NULL;
    FILE *handle = fopen(filename, "r");

    if(handle) {
        fseek(handle, 0, SEEK_END);
        long len = ftell(handle);
        fseek(handle, 0, SEEK_SET);

        // memory: ... | result | result->data | ....
        void *mem = stack_allocate(stack_allocator, (size_t)len + 1 + sizeof(string_t), 8);
        result = (string_t *)mem;
        result->data = (char *)(result + 1);
        result->length = len;

        fread(result->data, 1, (size_t)len, handle);
        result->data[len] = '\0';

        fclose(handle);
    }

    return result;
}

/**
 * Remember to free the string you get.
 */
string_t *read_file(const char *filename, struct arena_t *arena_allocator)
{
    string_t *result = NULL;
    FILE *handle = fopen(filename, "r");

    if(handle) {
        fseek(handle, 0, SEEK_END);
        long len = ftell(handle);
        fseek(handle, 0, SEEK_SET);

        // memory: ... | result | result->data | ....
        void *mem = arena_alloc(arena_allocator, (u64)len + 1 + sizeof(string_t));
        result = (string_t *)mem;
        result->data = (char *)(result + 1);
        result->length = len;

        fread(result->data, 1, (size_t)len, handle);
        result->data[len] = '\0';

        fclose(handle);
    }

    return result;
}
