#include "assets.h"

#include "Core/StdAfx.h"
#include "Game/game.h"
#include "Platform/Renderer/sdl_renderer.h"

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>

SDL_Surface *load_sdl_surface(const char *path)
{
    SDL_Surface *surface = IMG_Load(path);

    if(!surface) {
        LOG_ERROR("Couldn't create surface from (%s) image: %s\n", path, SDL_GetError());
        return nullptr;
    }

    return surface;
}

SDL_Texture *load_sdl_texture(renderer_t *ctx, const char *path)
{
    SDL_Surface *surface = IMG_Load(path);

    if(!surface) {
        LOG_ERROR("Couldn't create surface from (%s) image: %s\n", path, SDL_GetError());
        return nullptr;
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(ctx->Renderer, surface);
    if(!texture) {
        LOG_ERROR("Couldn't create texture from (%s) surface: %s\n", path, SDL_GetError());
    }
    SDL_DestroySurface(surface);
    return texture;
}

static void *load_texture(renderer_t *ctx, const char *path, bool is_surface)
{
    SDL_Surface *surface = IMG_Load(path);

    if(!surface) {
        LOG_ERROR("Couldn't create surface from (%s) image: %s\n", path, SDL_GetError());
        return NULL;
    }

    if(is_surface) {
        return surface;
    } else {
        SDL_Texture *texture = SDL_CreateTextureFromSurface(ctx->Renderer, surface);
        if(!texture) {
            LOG_ERROR("Couldn't create texture from (%s) surface: %s\n", path, SDL_GetError());
        }
        SDL_DestroySurface(surface);
        return texture;
    }
}

i32 load_textures_manager(renderer_t *ctx, const char *path, arena_t *arena, asset_manager_t *AssetManager)
{
    const std::filesystem::path texture_path{ path };

    hash_map_t *memory = (hash_map_t *)arena_alloc(arena, sizeof(hash_map_t));
    AssetManager->texture_hash_table = memory;
    hash_map_t *hash_table = AssetManager->texture_hash_table;
    texture_asset_t **asset = AssetManager->texture_asset;
    hash_table = (hash_map_t *)memory;
    hash_table_init(hash_table, arena);

    i32 index = 0;
    for(const std::filesystem::directory_entry &dir_entry :
        std::filesystem::recursive_directory_iterator(texture_path)) {
        auto filename = dir_entry.path().filename();

        if(dir_entry.is_directory() || dir_entry.path().extension() == ".txt") {
            continue;
        }
        AssetManager->texture_count++;
        asset[index] = (texture_asset_t *)arena_alloc(arena, sizeof(texture_asset_t));
        asset[index]->texture = (SDL_Texture *)load_texture(ctx, dir_entry.path().c_str(), 0);
        if(filename.empty() || !asset[index]->texture) {
            LOG_ERROR("Could not load texture for %s", filename.c_str());
            return -1;
        }

        asset[index]->texture_id = index;

#ifdef DEBUGLOGS
        LOG_DEBUG("filename: %s - id: %d\n", filename.c_str(), index);
#endif

        char *dst = (char *)arena_alloc(arena, filename.string().size() + 1);
        int32_t len = filename.string().size();
        std::string str = filename.string();
        memcpy(dst, str.c_str(), len + 1);
        asset[index]->filename = dst;

        hash_table_insert(hash_table, dst, index);
        index++;
    }
    if(asset[HASH_TABLE_SIZE - 1]) {
        LOG_WARN("Maximum amount of textures reached\n");
    }

    LOG_INFO("Initialized textures for %s\n", texture_path.c_str());
    return 0;
}

texture_asset_t *assets_get_texture(const char *name)
{
    asset_manager_t *asset_manager = get_assetmanager();
    u16 id = -1;
    if(hash_table_find(asset_manager->texture_hash_table, name, &id) == 0) {
        return asset_manager->texture_asset[id];
    }
    LOG_ERROR("Could not find texture: %s\n", name);
    return nullptr;
}

/**
 * Get SDL_FRect (one digit) for the stats (mine, magic, dungeon)
 */
SDL_FRect assets_get_stats_number(u8 number)
{
    // 220x17
    f32 tx_w = 22.0F;
    f32 tx_h = 17.0F;
    f32 start_x = 0;
    f32 start_y = 0;
    SDL_FRect Result = { .x = start_x + number * tx_w, .y = start_y, .w = tx_w, .h = tx_h };

    return Result;
}

/**
 * SDL_FRect of a pickaxe (mine), ... dragon (dungeon)
 */
SDL_FRect assets_get_res_box(u8 type)
{
    // 130x10
    f32 w = 78;
    f32 h = 72;
    const f32 pad = type == 2 ? 0.50F : 0.0F;
    f32 start_x = 765;
    f32 start_y = 0;
    SDL_FRect Result = { .x = start_x, .y = start_y + type * h, .w = w, .h = h - pad };

    return Result;
}

/**
 * bricks, gems, recruits
 */
SDL_FRect assets_get_res_number(u8 number, u8 type)
{
    // 130x10

    const f32 w = 13.0F;
    const f32 h = 9.50F;
    const i32 pad = 0;
    const f32 start_x = 254;
    const f32 start_y = 128.5;
    SDL_FRect Result = { .x = start_x + w * number, .y = start_y + type * 10 + pad, .w = w, .h = h };

    return Result;
}

/**
 * Gets the texture for a card with a specific card_id.
 */
SDL_FRect assets_get_card_texture(u16 card_id)
{
    SDL_FRect result = { .x = 0.0F, .y = 0.0F, .w = 96.0F, .h = 128.0F };

    if(card_id < 35) {
        result.x = ((card_id - 1) * 96) % 960;
        result.y = i32((card_id - 1) / 10) * 128 + 220;
    } else if(card_id < 69 && card_id >= 35) {
        result.x = ((card_id - 5) * 96) % 960;
        i32 y_start = 732;
        result.y = (i32((card_id - 35) / 10)) * 128 + y_start;
    } else {
        result.x = ((card_id + 1) * 96) % 960;
        i32 y_start = 1244;
        result.y = (i32((card_id - 69) / 10)) * 128 + y_start;
    }

    return result;
}

asset_manager_t *assets_create_manager(arena_t *arena)
{
    asset_manager_t *manager = (asset_manager_t *)arena_alloc(arena, sizeof(asset_manager_t));

    if(manager) return manager;

    LOG_ERROR("Could not create asset manager.\n");
    return NULL;
}

/**
 * "Cache"
 */
void assets_populate_texture_cache()
{
    asset_manager_t *asset_manager = get_assetmanager();

    asset_manager->texture_cache[TEXTURE_BKG_GAME] = assets_get_texture("green.jpg");
    asset_manager->texture_cache[TEXTURE_BKG_GAME2] = assets_get_texture("bg.webp");
    asset_manager->texture_cache[TEXTURE_BKG_MAIN_MENU] = assets_get_texture("blk_bkg.jpg");
    asset_manager->texture_cache[TEXTURE_BKG_CREDITS] = assets_get_texture("blk_bkg.jpg");
    asset_manager->texture_cache[TEXTURE_BKG_PAUSE] = assets_get_texture("blk_bkg.jpg");
    asset_manager->texture_cache[TEXTURE_UI_BUTTON_START_GAME] = assets_get_texture("bt_newu.bmp");
    asset_manager->texture_cache[TEXTURE_UI_BUTTON_START_GAME_HOVER] = assets_get_texture("bt_newh.bmp");
    asset_manager->texture_cache[TEXTURE_UI_BUTTON_RESUME] = assets_get_texture("bu_rtrnu.bmp");
    asset_manager->texture_cache[TEXTURE_UI_BUTTON_RESUME_HOVER] = assets_get_texture("bu_rtrnh.bmp");
    asset_manager->texture_cache[TEXTURE_UI_BUTTON_EXIT_GAME] = assets_get_texture("bt_quitu.bmp");
    asset_manager->texture_cache[TEXTURE_UI_BUTTON_EXIT_GAME_HOVER] = assets_get_texture("bt_quith.bmp");
    asset_manager->texture_cache[TEXTURE_TOWER] = assets_get_texture("tower.webp");
    asset_manager->texture_cache[TEXTURE_WALL] = assets_get_texture("wall.webp");
    asset_manager->texture_cache[TEXTURE_BLUE_TOWER] = assets_get_texture("tower_blue.webp");
    asset_manager->texture_cache[TEXTURE_RED_TOWER] = assets_get_texture("tower_red.webp");
    asset_manager->texture_cache[TEXTURE_CARD_BACK] = assets_get_texture("cardback.png");
    asset_manager->texture_cache[TEXTURE_NUMBERS_RESOURCE] = assets_get_texture("stats.png");
    asset_manager->texture_cache[TEXTURE_ARCOMAP] = assets_get_texture("arcomage_texturemap.png");
    asset_manager->texture_cache[TEXTURE_DISCARD_OVERLAY] = assets_get_texture("discarded_a.png");
}
