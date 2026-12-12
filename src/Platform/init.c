#include "init.h"

#include "Core/StdAfx.h"

// TODO: Move.
#include "Game/Assets/assets.h"
#include "Game/game.h"

#include "Platform/Renderer/sdl_renderer.h"
#include "Platform/cvar.h"
#include "Platform/global.h"
#include "Platform/reload.h"
#include "Platform/sdl_imgui.h"
#include "Platform/sdl_platform.h"

#include <stdlib.h>

static memory_t *s_memory;

/**
 * Initializes allocators, and other systems that have to be started on the application side. Memory has to
 * originate from the application/platform layer in order to survive ASLR across dynamic reloading
 */
void init(memory_t *memory, int argc, char **argv)
{
    ASSERT(memory);
    s_memory = memory;

    memory->permanent_arena = arena_init(MiB(16), NULL, 16);
    memory->frame_arena = arena_init(MiB(2), NULL, 16);

#if 1
    memory->asset_manager = (asset_manager_t *)arena_alloc(memory->permanent_arena, sizeof(asset_manager_t));
#else
    arena_t *asset_arena_ = (arena_t *)arena_alloc(memory.permanent_arena, sizeof(arena_t));
    char *asset_arena_mem = (char *)arena_alloc(memory.permanent_arena, MiB(60));
    arena_t *asset_arena = arena_init(MiB(60), asset_arena_, asset_arena_mem);
    memory.asset_manager = (asset_manager_t *)arena_alloc(memory.permanent_arena, sizeof(asset_manager_t));
    memory.asset_manager->arena_allocator = asset_arena;
#endif
    memory->platform_context = (platform_context_t *)arena_alloc(memory->permanent_arena, sizeof(platform_context_t));
    memory->game_api = (library_api_t *)arena_alloc(memory->permanent_arena, sizeof(library_api_t));
    memory->console = (console_t *)arena_alloc(memory->permanent_arena, sizeof(console_t));
    memory->cvars = (cvar_t *)arena_alloc(memory->permanent_arena, sizeof(cvar_t));
    memory->renderer = (renderer_t *)arena_alloc(memory->permanent_arena, sizeof(renderer_t));

    cvar_init(memory->cvars, memory->permanent_arena, CVAR_DEFAULT_FILE);
    con_init(memory);

#if HOT_RELOAD
    s_memory->game_api->auto_reload_enabled = true;
    s_memory->game_api->filename = GAMEDLL;
    if(load_library(s_memory->game_api, s_memory->game_api->filename)) {
        LOG_CRITICAL("Failed to reload game library.\n");
        exit(1);
    }
#endif

    platform_init(memory->platform_context);
    if(platform_create_window(memory->platform_context) != 0) {
        exit(1);
    }

    if(platform_set_app_icon(memory->platform_context, ASSET_PATH "/textures/icon.png") != 0) {
        LOG_WARN("Failed to set application icon.\n");
    }

    if(render_init(memory->renderer, memory->platform_context) != 0) {
        exit(1);
    }

#ifndef NDEBUG
    memory->ImGuiContext = platform_imgui_init(memory);
#endif

#if HOT_RELOAD
    memory->game_api->game_init(memory);
#else
    game_init(memory);
#endif
}

void begin_frame(memory_t *memory)
{
    platform_update(memory->platform_context);
}

void end_frame(memory_t *app)
{
    arena_clear(app->frame_arena);

#if HOT_RELOAD
    check_and_reload_if_needed(app->game_api, &app->is_initialized);

    if(app->platform_context->keyboard.key_pressed[SDL_SCANCODE_F5]) {
        LOG_INFO("Manually reloading game library\n");
        load_library(app->game_api, app->game_api->filename);
    }
#endif

    if(app->platform_context->want_quit) {
        app->is_running = false;
    }
}

void shutdown(memory_t *memory)
{
#if HOT_RELOAD
    memory->game_api->game_shutdown(memory);
#else
    game_shutdown(memory);
#endif
    cvar_write_to_file(CVAR_DEFAULT_FILE);
}

void update_and_render(memory_t *memory)
{
#if HOT_RELOAD
    memory->game_api->game_update_and_render(memory);
#else
    game_update_and_render(memory);
#endif
}

// TODO: Bad.
// clang-format off
asset_manager_t *get_assetmanager(void) { return s_memory->asset_manager; }
particle_system_t *get_particle_system(void) { return &s_memory->game->particle_system; }
platform_context_t *get_platform_context(void) { return s_memory->platform_context; }
renderer_t *get_renderer(void) { return s_memory->renderer; }
memory_t *get_memory(void) { return s_memory; }
// clang-format on
