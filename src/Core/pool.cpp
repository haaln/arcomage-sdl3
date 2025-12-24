#include "pool.h"

#include "Core/StdAfx.h"

#ifndef __cplusplus
    #error "CXX Necessary for default paramaters"
#endif

PoolAllocator::PoolAllocator(size_t chunk_size, size_t chunk_count, size_t alignment)
{
    m_chunk_size = chunk_size;
    m_chunk_count = chunk_count;
    m_alignment = alignment;
    m_capacity = chunk_size * chunk_count;
    m_head = nullptr;
    m_chunks_in_use = 0;
}

PoolAllocator *PoolAllocator::create_on_heap(size_t chunk_size, size_t chunk_count, size_t alignment)
{
    ASSERT(chunk_size >= sizeof(freelist_t));
    ASSERT(chunk_count > 0);

    size_t header_size = align_forward(sizeof(PoolAllocator), alignment);
    size_t pool_size = chunk_size * chunk_count;
    size_t total_size = header_size + pool_size;

    void *raw = std::aligned_alloc(alignment, total_size);
    ASSERT(raw);

#ifndef NDEBUG
    POISON_MEMORY(raw, pool_size);
#endif

    PoolAllocator *allocator = new(raw) PoolAllocator(chunk_size, chunk_count, alignment);

    u8 *pool_memory = (u8 *)raw + header_size;

    allocator->m_buffer = (char *)pool_memory;
    allocator->m_raw_allocation = raw;

    allocator->clear();

    return allocator;
}

PoolAllocator *PoolAllocator::create_in_buffer(
    size_t chunk_size,
    size_t chunk_count,
    void *user_buffer,
    size_t buffer_length,
    size_t alignment)
{
    ASSERT(user_buffer);

    uintptr_t base = (uintptr_t)user_buffer;
    uintptr_t aligned = mem_align_forward(base, alignment);
    size_t alignment_offset = aligned - base;

    size_t header_size = align_forward(sizeof(PoolAllocator), alignment);
    size_t pool_size = chunk_size * chunk_count;
    size_t total_required = header_size + pool_size + alignment_offset;

    ASSERT(buffer_length >= total_required);

#ifndef NDEBUG
    POISON_MEMORY((u8 *)aligned, pool_size);
#endif

    PoolAllocator *allocator = new((void *)aligned) PoolAllocator(chunk_size, chunk_count, alignment);
    allocator->m_buffer = (u8 *)user_buffer + header_size;
    allocator->m_raw_allocation = nullptr;
    allocator->m_user_buffer = user_buffer;

    allocator->clear();

    return allocator;
}

void *PoolAllocator::allocate()
{
    if(!m_buffer) {
        ASSERT(false && "pool_alloc: NULL or uninitialized pool\n");
        return nullptr;
    }

    if(!m_head) {
        ASSERT(false && "pool_alloc: out of memory");
        return nullptr;
    }

    freelist_t *block = m_head;

    // TODO: Clean memory after obtaining a chunk of it (previously poisoned).
#if 0
    CLEAN_MEMORY()
#endif

    m_head = m_head->next;
    m_chunks_in_use++;

    return block;
}

/**
 * clears all used memory and builds freelists.
 */
void PoolAllocator::clear()
{
    ASSERT(m_buffer);
    ASSERT(m_chunk_size >= sizeof(freelist_t));
    ASSERT(m_chunk_count > 0);

#ifndef NDEBUG
    CLEAN_MEMORY(m_buffer, m_capacity);
#endif

#if 0
    // using pointer arithmetics
    size_t chunk_count = pool->capacity / pool->chunk_size;
    for(int i = 0; i < chunk_count; i++) {
        void *ptr = &pool->buffer[i * pool->chunk_size];
        freelist_t *block = (freelist_t *)ptr;
        block->next = pool->head;
        pool->head = block;
    }
#else
    u8 *chunk = (u8 *)m_buffer;

    for(size_t i = 0; i < m_chunk_count; i++) {
        freelist_t *block = (freelist_t *)chunk;
        block->next = m_head;
        m_head = block;
        chunk += m_chunk_size;
    }
#endif

    m_chunks_in_use = 0;
}

void PoolAllocator::deallocate(void *ptr)
{
    ASSERT(ptr && "Invalid pointer address");

    // TODO: Poison the memory after freeing it.

    uintptr_t buffer_start = (uintptr_t)m_buffer;
    uintptr_t buffer_end = buffer_start + m_capacity;

    ASSERT(
        buffer_start <= (uintptr_t)ptr && (uintptr_t)ptr < buffer_end &&
        "Memory does not belong to this pool allocator");

    uintptr_t offset = (uintptr_t)ptr - buffer_start;
    if(offset % m_chunk_size != 0) {
        ASSERT(false && "pool_free: pointer is not aligned to chunk boundary (corrupted pointer?)");
    }

    freelist_t *block = (freelist_t *)ptr;
    block->next = m_head;
    m_head = block;
    m_chunks_in_use--;
}

extern "C" {

pool_t *pool_init(size_t chunk_size, size_t chunk_count, void *user_buffer, size_t buffer_length, size_t align)
{
    ASSERT((chunk_size && chunk_count) && "Chunk size is zero || chunk_count is zero");
    ASSERT((chunk_size >= sizeof(freelist_t)) && "Chunk size is smaller than freelist_t");
    ASSERT((chunk_count <= SIZE_MAX / chunk_size) && "Integer overflow");

    pool_t *pool = NULL;
    bool is_heap_based = false;

    if(user_buffer && buffer_length > 0) {
        // User provided buffer case

        uintptr_t buffer_start = (uintptr_t)user_buffer;
        uintptr_t aligned_start = mem_align_forward(buffer_start, align);
        size_t alignment_offset = aligned_start - buffer_start;

        size_t header_size = align_forward(sizeof(pool_t), align);
        size_t pool_size = chunk_size * chunk_count;
        size_t total_required = header_size + pool_size + alignment_offset;

        ASSERT((buffer_length >= total_required) && "Not enough space");

#ifndef NDEBUG
        CLEAN_MEMORY((void *)aligned_start, pool_size);
#endif

        pool = (pool_t *)aligned_start;
        pool->buffer = (uint8_t *)pool + header_size;
        pool->raw_allocation = user_buffer;
    } else {
        // Dynamically allocate buffer

        size_t header_size = align_forward(sizeof(pool_t), align);
        size_t buffer_size = chunk_size * chunk_count;
        size_t total_size = header_size + buffer_size + align - 1; // Extra for alignment

        uint8_t *memory = (uint8_t *)malloc(total_size);
        ASSERT(memory && "malloc returned NULL");

#ifndef NDEBUG
        CLEAN_MEMORY((void *)memory, total_size);
#endif

        uintptr_t aligned_start = align_forward((uintptr_t)memory, align);

        pool = (pool_t *)aligned_start;
        pool->raw_allocation = memory;
        pool->buffer = (uint8_t *)pool + header_size;
        is_heap_based = true;
    }

    // Initialize pool structure
    pool->chunk_count = chunk_count;
    pool->capacity = chunk_size * chunk_count;
    pool->chunk_size = chunk_size;
    pool->head = NULL;
    pool->is_heap_based = is_heap_based;
    pool->chunks_in_use = 0;

    // Build the initial free list
    pool_free_all(pool);

    return pool;
}

void pool_free_all(pool_t *pool)
{
    ASSERT(pool);
    ASSERT(pool->buffer);
    ASSERT(pool->chunk_size >= sizeof(freelist_t));
    ASSERT(pool->chunk_count > 0);

#ifndef NDEBUG
    CLEAN_MEMORY(pool->buffer, pool->capacity);
#endif

#if 0
    // using pointer arithmetics
    size_t chunk_count = pool->capacity / pool->chunk_size;
    for(int i = 0; i < chunk_count; i++) {
        void *ptr = &pool->buffer[i * pool->chunk_size];
        freelist_t *block = (freelist_t *)ptr;
        block->next = pool->head;
        pool->head = block;
    }
#else
    uint8_t *chunk = pool->buffer;

    for(size_t i = 0; i < pool->chunk_count; i++) {
        freelist_t *block = (freelist_t *)chunk;
        block->next = pool->head;
        pool->head = block;
        chunk += pool->chunk_size;
    }
#endif

    pool->chunks_in_use = 0;
}

void pool_free(pool_t *pool, void *ptr)
{
    if(!ptr || !pool) {
        ASSERT(false && "pool_free: pool or pointer is NULL");
        return;
    }

    uintptr_t buffer_start = (uintptr_t)pool->buffer;
    uintptr_t buffer_end = buffer_start + pool->capacity;
    ASSERT(
        buffer_start <= (uintptr_t)ptr && (uintptr_t)ptr < buffer_end &&
        "Memory does not belong to this pool allocator");

    uintptr_t offset = (uintptr_t)ptr - buffer_start;
    if(offset % pool->chunk_size != 0) {
        ASSERT(false && "pool_free: pointer is not aligned to chunk boundary (corrupted pointer?)");
        return;
    }

    freelist_t *block = (freelist_t *)ptr;
    block->next = pool->head;
    pool->head = block;
    pool->chunks_in_use--;

    // #ifndef NDEBUG
    //     POISON_MEMORY(block, pool->chunk_size);
    // #endif
}

void *pool_alloc(pool_t *pool)
{
    if(!pool || !pool->buffer) {
        ASSERT(false && "pool_alloc: NULL or uninitialized pool\n");
        return nullptr;
    }

    if(!pool->head) {
        ASSERT(false && "pool_alloc: out of memory");
        return nullptr;
    }

    // TODO: Need to clean memory here.

    freelist_t *block = pool->head;

    pool->head = pool->head->next;
    pool->chunks_in_use++;

    return block;
}

void pool_destroy(pool_t *pool)
{
    if(!pool) return;

#ifndef NDEBUG
    if(pool->chunks_in_use != 0) {
        ASSERT(false && "pool_destroy: memory leak! Not every chunk is free");
    }
    if(pool->head && pool->chunk_count > 0) {
        // walk the freelist and count, if it doesnt match, do something
        // or poison/clean the memory
    }
#endif

    if(pool->is_heap_based) {
#if 0 // pointer arithmetic
      // uintptr_t pool_addr = (uintptr_t)pool;
      // uintptr_t header_size = align_forward_size(sizeof(pool_t), sizeof(void *));
    #ifndef NDEBUG
        POISON_MEMORY(pool->raw_allocation, pool->capacity);
    #endif
      free(void*(pool_addr + header_size));
#else

        // #ifndef NDEBUG
        //         POISON_MEMORY(pool->raw_allocation, pool->capacity);
        // #endif

        free(pool->raw_allocation);
#endif
    } else {
        POISON_MEMORY(pool->raw_allocation, pool->capacity);
    }
}
} // extern "C"
