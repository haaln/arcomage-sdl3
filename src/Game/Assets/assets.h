#ifndef ASSETS_H
#define ASSETS_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>

#define MAX_TEXTURES 256
#define MAX_SOUNDS   32

struct TTF_Font;
struct TTF_TextEngine;
struct renderer_t;
struct MIX_Audio;
struct SDL_Texture;
struct hash_map_t;
struct arena_t;

typedef enum texture_id_t {
    TEXTURE_NONE,

    TEXTURE_UI_BUTTON_START_GAME_HOVER,
    TEXTURE_UI_BUTTON_START_GAME,
    TEXTURE_UI_BUTTON_CREDITS_HOVER,
    TEXTURE_UI_BUTTON_CREDITS,
    TEXTURE_UI_BUTTON_EXIT_GAME_HOVER,
    TEXTURE_UI_BUTTON_EXIT_GAME,
    TEXTURE_UI_BUTTON_NEW_GAME_HOVER,
    TEXTURE_UI_BUTTON_NEW_GAME,
    TEXTURE_NUMBERS_RESOURCE,
    TEXTURE_UI_BUTTON_RESUME,
    TEXTURE_UI_BUTTON_RESUME_HOVER,
    TEXTURE_UI_BUTTON_MAIN_MENU_HOVER,
    TEXTURE_UI_BUTTON_MAIN_MENU,
    TEXTURE_CARD_BACK,
    TEXTURE_ARCOMAP,
    TEXTURE_DISCARD_OVERLAY,
    TEXTURE_BKG_MAIN_MENU,
    TEXTURE_BKG_GAME,
    TEXTURE_BKG_GAME2,
    TEXTURE_BKG_CREDITS,
    TEXTURE_BKG_SETTINGS,
    TEXTURE_BKG_PAUSE,
    TEXTURE_TOWER,
    TEXTURE_ENEMY_TOWER,
    TEXTURE_WALL,
    TEXTURE_BLUE_TOWER,
    TEXTURE_RED_TOWER,
    TEXTURE_BOX_PLAYER_TOWER,
    TEXTURE_BOX_ENEMY_TOWER,
    TEXTURE_BOX_PLAYER_WALL,
    TEXTURE_BOX_ENEMY_WALL,

    TEXTURE_COUNT,
} texture_id_t;

typedef struct texture_asset_t {
    const char *filename;
    SDL_Texture *texture;
    u16 texture_id; // NOTE: This is a placeholder, not used yet.
} texture_asset_t;

typedef struct sound_asset_t {
    const char *filename;
    struct MIX_Audio *audio;
} sound_asset_t;

typedef struct asset_manager_t {
    texture_asset_t *texture_asset[MAX_TEXTURES];
    struct hash_map_t *texture_hash_table;
    texture_asset_t *texture_cache[MAX_TEXTURES];
    u16 texture_count;

    struct TTF_Font *ttf;
    struct TTF_TextEngine *ttf_engine;

    sound_asset_t *sound_asset[MAX_SOUNDS];
    u16 sound_count;

} asset_manager_t;

SDL_FRect assets_get_card_texture(u16 card_id);

i32 load_textures_manager(struct renderer_t *Renderer, const char *path, struct arena_t *arena, asset_manager_t *AssetManager);

texture_asset_t *assets_get_texture(const char *name);

asset_manager_t *assets_create_manager(struct arena_t *arena_allocator);

/*
 * Retrieves the mine/magic/dungeon texture based on the number.
 */
SDL_Texture *assets_get_resource_number(u16 card_id);

/**
 * Populates an array with the most commonly used textures to avoid using the hashmap for lookups
 */
void assets_populate_texture_cache(void);

/*
 *
 * 0 = red,
 * 1 = blue,
 * 2 = green.
 * TODO: Change to enum
 */
SDL_FRect assets_get_res_number(u8 number, u8 type);

/*
 * 0 = red,
 * 1 = blue,
 * 2 = green
 * TODO: Change to enum
 */
SDL_FRect assets_get_res_box(u8 type);

/**
 * Gets the digit texture for stats (mine, magic, dungeon).
 */
SDL_FRect assets_get_stats_number(u8 number);
#ifdef __cplusplus
}
#endif
#endif // ASSETS_H
