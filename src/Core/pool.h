#ifndef UTIL_POOL_H
#define UTIL_POOL_H

#include "Core/types.h"

typedef struct freelist_t {
    struct freelist_t *next;
} freelist_t;

struct PoolAllocator {
    static PoolAllocator *create_in_buffer(
        u64 chunk_size,
        u64 chunk_count,
        void *buffer,
        u64 buffer_length,
        u64 alignment = alignof(PoolAllocator));
    static PoolAllocator *create_on_heap(u64 chunk_size, u64 chunk_count, u64 alignment = alignof(PoolAllocator));

    void *allocate();
    void deallocate(void *ptr);
    void clear();

    // NOTE: Because C++ is such a good language,
    // we have to set m_buffer to void* and cast it to u8* to make things work.
    void *m_buffer; // Cast to u8* to perform pointer arithmetics.
    u64 m_capacity = 0;
    u64 m_peak = 0;
    u64 m_previous_allocation = 0;
    u64 m_chunk_size = 0;
    u64 m_alignment = 0;
    u64 m_chunk_count = 0;
    u64 m_chunks_in_use = 0;
    u64 m_buffer_length = 0;
    void *m_user_buffer = nullptr;
    void *m_raw_allocation = nullptr;
    freelist_t *m_head = nullptr;

    PoolAllocator(u64 size, u64 chunk_size, u64 align = sizeof(void *));
};

extern "C" {

typedef struct pool_t {
    uint8_t *buffer; // memory &
    u64 capacity;    // pool size
    u64 chunk_size;  // size of one chunk
    u64 chunk_count; // number of chunks

    freelist_t *head; // first free block;

    i16 chunks_in_use;
    bool is_heap_based; // check if we are stack allocated or dynamic
    void *raw_allocation;
} pool_t;

void pool_free_all(pool_t *pool);
void pool_free(pool_t *pool, void *ptr);
void *pool_alloc(pool_t *pool);
void pool_destroy(pool_t *pool);
pool_t *
pool_init(u64 chunk_size, u64 chunk_count, void *user_buffer = NULL, u64 buffer_length = 0, u64 align = sizeof(void *));
} // extern "C"

#endif
