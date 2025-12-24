#include "arena.h"
#include "Core/mem.h"

ArenaAllocator *create_on_heap(size_t bufferLength, size_t alignment)
{
    size_t header_size = align_forward(sizeof(ArenaAllocator), alignment);
    size_t total_required = header_size + bufferLength;

    void *raw = std::aligned_alloc(alignment, total_required);
    ASSERT(raw);

    ArenaAllocator *allocator = new(raw) ArenaAllocator(bufferLength, alignment);

#ifndef NDEBUG
    POISON_MEMORY((void *)(allocator + header_size), bufferLength);
#endif

    u8 *buffer_memory = (u8 *)allocator + header_size;
    allocator->m_buffer = buffer_memory;
    allocator->m_rawAllocation = raw;

    allocator->clear();

    return allocator;
}

ArenaAllocator *ArenaAllocator::create_in_buffer(void *buffer, size_t bufferLength, size_t alignment)
{
    uintptr_t base = (uintptr_t)buffer;
    uintptr_t aligned = mem_align_forward(base, alignment);

    size_t alignment_offset = aligned - base;
    size_t header_size = align_forward(sizeof(ArenaAllocator), alignment);
    size_t required_space = alignment_offset + header_size;

    ASSERT(bufferLength >= required_space && "Buffer too small for header + alignment");

    u8 *arena_start = (u8 *)aligned + header_size;
    size_t arena_capacity = bufferLength - required_space;

#ifndef NDEBUG
    POISON_MEMORY(arena_start, arena_capacity);
#endif

    ArenaAllocator *allocator = new((void *)aligned) ArenaAllocator(arena_capacity, alignment);

    allocator->m_buffer = arena_start;
    allocator->m_rawAllocation = nullptr;

    allocator->clear();

    return allocator;
}

ArenaAllocator::ArenaAllocator(size_t bufferLength, size_t alignment)
{
    m_offset = 0;
    m_previousOffset = 0;
    m_capacity = bufferLength;
    m_alignment = alignment;
}

void ArenaAllocator::clear()
{
    m_offset = 0;
}

void *ArenaAllocator::allocate(size_t allocSize)
{
    uintptr_t curr_ptr = (uintptr_t)m_buffer + (uintptr_t)m_offset;

    uintptr_t offset = align_forward(curr_ptr, m_alignment);
    offset -= (uintptr_t)m_buffer;

    if(offset + allocSize <= m_capacity) {
        void *ptr = &m_buffer[offset];
        m_previousOffset = offset;
        m_offset = offset + allocSize;

#ifndef NDEBUG
        CLEAN_MEMORY(ptr, allocSize);
#endif

        return ptr;
    }
    return nullptr;
}

void *arena_alloc(arena_t *arena, size_t size, size_t align)
{
    uintptr_t curr_ptr = (uintptr_t)arena->buffer + (uintptr_t)arena->offset;

    uintptr_t offset = align_forward(curr_ptr, align);
    offset -= (uintptr_t)arena->buffer;

    if(offset + size <= arena->capacity) {
        void *ptr = &arena->buffer[offset];
        arena->prev_offset = offset;
        arena->offset = offset + size;

        CLEAN_MEMORY(ptr, size);

        return ptr;
    }
    return nullptr;
}

/*
 * Initializes an arena allocator, optionally using a stack buffer.
 */
arena_t *arena_init(size_t size, arena_t *arena, char *user_buffer, size_t align)
{
    ASSERT(size > 0 && "Capacity must be > 0");
    ASSERT(is_power_of_two(align) && "align must be power of 2");

    if(arena && user_buffer) {
        // User provided buffer.
        CLEAN_MEMORY(user_buffer, size);

        arena->buffer = user_buffer;
        arena->offset = 0;
        arena->prev_offset = 0;
        arena->capacity = size;
        arena->alignment = align;
        return arena;

    } else if(!arena && !user_buffer) {
        // Dynamically allocate.

        size_t total_size = size + sizeof(arena_t);
        uint8_t *mem = (uint8_t *)malloc(total_size);
        if(!mem) return nullptr;

        CLEAN_MEMORY(mem, size + sizeof(arena_t));

        arena_t *arena = (arena_t *)mem;
        arena->buffer = (char *)(arena + 1);
        arena->offset = 0;
        arena->prev_offset = 0;
        arena->capacity = size;
        arena->alignment = align;
        return arena;
    } else {
        ASSERT(0 && "Invalid parameter combination");
        return nullptr;
    }
}

void arena_clear(arena_t *arena)
{
    ASSERT(arena);

#ifndef NDEBUG
    POISON_MEMORY(arena->buffer, arena->capacity);
#endif

    arena->offset = 0;
}
