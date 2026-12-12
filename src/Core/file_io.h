#ifndef UTIL_FILE_H
#define UTIL_FILE_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

struct hash_map_t;
struct SDL_Texture;
struct arena_t;
struct renderer_t;
struct SDL_Surface;
struct stack_t;
struct texture_asset_t;

int load_textures(
    struct renderer_t *renderer,
    const char *path,
    struct arena_t *arena,
    struct texture_asset_t **asset,
    struct hash_map_t **hash_table);

string_t *read_file_into_stack(const char *filename, struct stack_t *stack_allocator);

string_t *read_file(const char *filename, struct arena_t *arena_allocator);

/**
 * Remember to free the resource.
 */
struct SDL_Surface *load_sdl_surface(const char *path);

struct SDL_Texture *load_sdl_texture(struct renderer_t *ctx, const char *path);

#ifdef __cplusplus
}
#endif
#endif // UTIL_FILE_H
