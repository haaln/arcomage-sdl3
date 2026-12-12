#include "font.h"

#include "Core/StdAfx.h"

#include "Game/Assets/assets.h"
#include "Game/game.h"
#include "Platform/Renderer/sdl_renderer.h"
#include "Platform/global.h"

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_ttf/SDL_ttf.h>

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
    TTF_TextEngine *result = NULL;

    asset_manager_t *asset_manager = get_assetmanager();

    if(!TTF_Init()) {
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
