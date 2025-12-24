#ifndef HASH_H
#define HASH_H

#include "Core/types.h"

#define HASH_TABLE_SIZE 256

struct arena_t;

typedef struct hash_entry {
    char *key;
    u32 value;
    struct hash_entry *next; // for collision
} hash_entry_t;

typedef struct hash_map_t {
    hash_entry_t *buckets[HASH_TABLE_SIZE];
    arena_t *allocator;
    u32 next_handle = 1;
    u32 count = 0; // Total unique hash entries.
} hash_map_t;

extern "C" {

void hash_table_init(hash_map_t *table, arena_t *arena);

i32 hash_table_insert(hash_map_t *table, const char *key, uint16_t value);

i32 hash_table_find(hash_map_t *table, const char *key, uint16_t *value);

} // extern "C"
#endif // HASH_H
