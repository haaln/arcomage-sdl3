#ifndef UTIL_ARENA_H
#define UTIL_ARENA_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

typedef struct arena_t {
    char *buffer;
    u64 capacity;
    u64 offset;
    u64 prev_offset;
    u64 alignment;
} arena_t;

arena_t *arena_init(u64 size, char *user_buffer, u64 align);
void *arena_alloc(arena_t *arena, u64 size);
void arena_clear(arena_t *arena);
void arena_destroy(arena_t *arena);

#ifdef __cplusplus
}
#endif
#endif
