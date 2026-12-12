#include "arena.h"

#include "Core/ASSERT.h"
#include "Core/math.h"
#include "Core/mem.h"
#include <stdlib.h>

void *arena_alloc(arena_t *arena, size_t size)
{
    uintptr_t curr_ptr = (uintptr_t)arena->buffer + (uintptr_t)arena->offset;

    uintptr_t offset = align_forward(curr_ptr, arena->alignment);
    offset -= (uintptr_t)arena->buffer;

    if(offset + size <= arena->capacity) {
        void *ptr = &arena->buffer[offset];
        arena->prev_offset = offset;
        arena->offset = offset + size;

        CLEAN_MEMORY(ptr, size);

        return ptr;
    }
    return NULL;
}

/*
 * Initializes an arena allocator, optionally using a stack buffer.
 */
arena_t *arena_init(size_t size, char *user_buffer, size_t align)
{
    ASSERT(size > 0 && "Capacity must be > 0");
    ASSERT(is_power_of_two(align) && "align must be power of 2");

    if(user_buffer) {
        // User provided buffer.

        CLEAN_MEMORY(user_buffer, size);
        const size_t ALIGN = MAX(alignof(arena_t), align);
        const size_t HEADER_SIZE = align_forward(sizeof(arena_t), ALIGN);
        ASSERT(size >= HEADER_SIZE + 8 && "arena size too small.");

        arena_t *arena = (arena_t *)user_buffer;
        arena->buffer = (char *)arena + HEADER_SIZE;
        arena->capacity = size - HEADER_SIZE;
        arena->alignment = ALIGN;

        return arena;

    } else {
        // Dynamically allocate.

        size_t total_size = size + sizeof(arena_t);
        uint8_t *mem = (uint8_t *)malloc(total_size);
        if(!mem) return NULL;

        CLEAN_MEMORY(mem, size + sizeof(arena_t));

        arena_t *arena = (arena_t *)mem;
        arena->buffer = (char *)(arena + 1);
        arena->offset = 0;
        arena->prev_offset = 0;
        arena->capacity = size;
        arena->alignment = align;
        return arena;
    }

    ASSERT(0 && "Invalid parameter combination");
    return NULL;
}

void arena_clear(arena_t *arena)
{
    ASSERT(arena);

#ifndef NDEBUG
    POISON_MEMORY(arena->buffer, arena->capacity);
#endif

    arena->offset = 0;
}
