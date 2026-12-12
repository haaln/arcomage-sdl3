#ifndef UTIL_POOL_H
#define UTIL_POOL_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

struct freelist_t;

typedef struct pool_t {
    uint8_t *buffer; // memory &
    u64 capacity;    // pool size
    u64 chunk_size;  // size of one chunk
    u64 chunk_count; // number of chunks

    struct freelist_t *head;

    i16 chunks_in_use;
    bool is_heap_based; // check if we are stack allocated or dynamic
    void *raw_allocation;
} pool_t;

pool_t *pool_init(u64 chunk_size, u64 chunk_count, void *user_buffer, u64 buffer_length, u64 align);
void *pool_alloc(pool_t *pool);
void pool_free(pool_t *pool, void *ptr);
void pool_free_all(pool_t *pool);
void pool_destroy(pool_t *pool);

#ifdef __cplusplus
}
#endif
#endif
