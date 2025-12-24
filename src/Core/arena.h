#ifndef UTIL_ARENA_H
#define UTIL_ARENA_H

#include <stddef.h>
#include <stdint.h>

// TODO: Allow for custom arena behaviour based on some flags (e.g clear on alloc/dealloc etc.)

#ifndef __cplusplus
    #error "CXX Necessary for default paramaters"
#endif

struct ArenaAllocator {
    ArenaAllocator(size_t bufferLength, size_t alignment = sizeof(size_t));

    static ArenaAllocator *create_in_buffer(void *buffer, size_t bufferLength, size_t alignment = sizeof(void *));
    static ArenaAllocator *create_on_heap(size_t bufferLength, size_t alignment = sizeof(void *));

    void *allocate(size_t allocSize);
    void clear();

    size_t m_offset;
    size_t m_capacity;
    size_t m_alignment;
    size_t m_previousOffset;
    uint8_t *m_buffer;
    void *m_rawAllocation;
};

typedef struct arena_t {
    char *buffer = nullptr;
    size_t capacity = 0;
    size_t offset = 0;
    size_t prev_offset = 0;
    size_t alignment = 0;
} arena_t;

void *arena_alloc(arena_t *arena, size_t size, size_t align = (2 * sizeof(void *)));
arena_t *arena_init(size_t size, arena_t *arena = NULL, char *user_buffer = NULL, size_t align = 2);
void arena_clear(arena_t *arena);
void arena_destroy(arena_t *arena);

#endif // UTIL_ARENA_H
