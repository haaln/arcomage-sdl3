#ifndef UTIL_FILE_H
#define UTIL_FILE_H

struct hash_map_t;
struct SDL_Texture;
struct string_t;
struct StackAllocator;
struct ArenaAllocator;
struct renderer_t;
struct texture_asset_t;
struct arena_t;
struct SDL_Surface;

int load_textures(
    renderer_t *renderer,
    const char *path,
    arena_t *arena,
    texture_asset_t **asset,
    hash_map_t **hash_table);

string_t *read_file(const char *filename, StackAllocator *stack_allocator);

string_t *read_file(const char *filename, ArenaAllocator *arena_allocator);

string_t *read_file(const char *filename, arena_t *arena_allocator);

/**
 * Remember to free the resource.
 */
SDL_Surface *load_sdl_surface(const char *path);

SDL_Texture *load_sdl_texture(renderer_t *ctx, const char *path);

#endif // UTIL_FILE_H
