#include "font.h"
#include "Core/StdAfx.h"

#include "Game/Assets/assets.h"
#include "Game/game.h"
#include "Platform/Renderer/sdl_renderer.h"

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <map>

// #define STB_RECT_PACK_IMPLEMENTATION
// #include "stb/stb_rect_pack.h"

/**
 * Load a TTF file using TTF_OpenFont and put it into the asset manager.
 */
i32 font_load(const char *file, float font_size)
{
    asset_manager_t *asset_manager = get_assetmanager();

    asset_manager->ttf = TTF_OpenFont(file, font_size);

    if(!asset_manager->ttf) {
        LOG_ERROR("Could not load font file! SDL_ttf error: %s\n", SDL_GetError());
        return -1;
    }

    return 0;
}

i32 font_create_engine(renderer_t *renderer)
{
    TTF_TextEngine *result = nullptr;

    asset_manager_t *asset_manager = get_assetmanager();

    if(TTF_Init() == false) {
        LOG_ERROR("Could not initialize SDL_ttf! SDL_ttf error: %s\n", SDL_GetError());
        return -1;
    }

    result = TTF_CreateRendererTextEngine(renderer->Renderer);
    if(!result) {
        LOG_ERROR("Could not initialize TTF_Engine! SDL_ttf error: %s\n", SDL_GetError());
        return -1;
    }

    asset_manager->ttf_engine = result;

    return 0;
}

// proposed atlas.
typedef struct font_t {
    SDL_Texture *font_atlas;
    hash_map_t glyph_table;
} font_t;

/**
 * Meant as a replacement for SDL_ttf's internal caching system. EXPERIMENTAL.
 * NOTE: Should probably delete this.
 */
SDL_Texture *font_create_atlas(renderer_t *renderer, const char *ttf_file, f32 font_size, const char *characters)
{
    i32 atlas_witdh = 512;
    i32 atlas_height = 512;
    int x_offset = 0;
    int y_offset = 0;
    int row_height = 0;
    SDL_Texture *atlasTexture = nullptr;
    SDL_Rect destRect = {};
    std::string str_characters(characters);
    std::map<char, SDL_Rect> glyph_locations;
    SDL_Surface *glyph_surface = nullptr;
    SDL_Surface *surf = nullptr;
    TTF_Font *font = TTF_OpenFont(ttf_file, font_size);

    if(!font) {
        LOG_ERROR("Could not load font file! SDL_ttf error: %s\n", SDL_GetError());
        goto exit;
    }

    surf = SDL_CreateSurface(atlas_witdh, atlas_height, SDL_PIXELFORMAT_RGBA32);
    if(!surf) {
        LOG_ERROR("SDL_CreateRGBSurface Error: %s", SDL_GetError());
        goto clean_surf;
    }

    SDL_SetSurfaceBlendMode(surf, SDL_BLENDMODE_BLEND);

    for(char c : str_characters) {
#if 0
        glyph_surface = TTF_RenderGlyph_Solid(font, c, { 255, 255, 255, 255 });
#else
        glyph_surface = TTF_RenderGlyph_Blended(font, c, { 255, 255, 255, 255 });
#endif
        if(!glyph_surface) {
            LOG_ERROR("TTF_RenderGlyph Error: %s", SDL_GetError());
            goto clean_glyph;
        }

        // Should use stbrp instead of this.
        if(x_offset + glyph_surface->w > atlas_witdh) {
            x_offset = 0;
            y_offset += row_height;
            row_height = 0;
        }

        destRect = { x_offset, y_offset, glyph_surface->w, glyph_surface->h };
        SDL_BlitSurface(glyph_surface, nullptr, surf, &destRect);

        glyph_locations[c] = destRect;

        x_offset += glyph_surface->w;
        row_height = std::max(row_height, glyph_surface->h);

        SDL_DestroySurface(surf);
    }

    atlasTexture = SDL_CreateTextureFromSurface(renderer->Renderer, surf);
    if(!atlasTexture) {
        LOG_ERROR("SDL_CreateTextureFromSurface Error: %s", SDL_GetError());
        goto clean_glyph;
    }

    return atlasTexture;

clean_glyph:
    SDL_DestroySurface(glyph_surface);
    goto cleanup;
cleanup:
    SDL_DestroySurface(surf);
    goto clean_surf;
clean_surf:
    TTF_CloseFont(font);
    goto exit;
exit:
    return nullptr;
}
