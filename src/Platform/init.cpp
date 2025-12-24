#include "init.h"

#include "Core/StdAfx.h"

// TODO: Move.
#include "Game/Assets/assets.h"
#include "Game/game.h"

#include "Platform/Renderer/sdl_renderer.h"
#include "Platform/global_memory.h"
#include "Platform/sdl_imgui.h"
#include "Platform/sdl_platform.h"

#include "Utils/cvar.h"
#include "reload.h"
#include <SDL3_image/SDL_image.h>

extern library_api_t game_api;
extern memory_t memory;
extern platform_context_t platform_context;
extern thread_worker_t high_priority_workers[THREAD_HIGH_PRIORITY_COUNT];
extern thread_worker_t low_priority_workers[THREAD_LOW_PRIORITY_COUNT];

char mem_perm[MiB(16)];
arena_t perm_arena{};

char mem_frame[MiB(2)];
arena_t frame_arena{};

static void init_cvars();
extern void enable_coredump();

/**
 * Initializes threads, allocators, and other systems that have to be started on the application side. Memory has to
 * originate from the application/platform layer in order to survive ASLR across dynamic reloading
 */
void platform_init()
{
    i32 err = 0;

    thread_create_task_queue(&memory.thread_pool_high, THREAD_HIGH_PRIORITY_COUNT, high_priority_workers);
    thread_create_task_queue(&memory.thread_pool_low, THREAD_LOW_PRIORITY_COUNT, low_priority_workers);

    memory.permanent_arena = arena_init(MiB(16), &perm_arena, mem_perm);
    memory.frame_arena = arena_init(MiB(2), &frame_arena, mem_frame);

#if 1
    memory.asset_manager = (asset_manager_t *)arena_alloc(memory.permanent_arena, sizeof(asset_manager_t));
#else
    arena_t *asset_arena_ = (arena_t *)arena_alloc(memory.permanent_arena, sizeof(arena_t));
    char *asset_arena_mem = (char *)arena_alloc(memory.permanent_arena, MiB(60));
    arena_t *asset_arena = arena_init(MiB(60), asset_arena_, asset_arena_mem);
    memory.asset_manager = (asset_manager_t *)arena_alloc(memory.permanent_arena, sizeof(asset_manager_t));
    memory.asset_manager->arena_allocator = asset_arena;
#endif

    memory.platform_context = &platform_context;
    memory.game_api = &game_api;

    init_cvars();

#if HOT_RELOAD
    game_api.auto_reload_enabled = true;
    game_api.filename = GAMEDLL;
    if(load_library(&game_api, game_api.filename)) {
        raise(SIGTRAP);
        exit(1);
    }
#endif

    memory.console.init(&memory);

    err |= platform_create_window(&platform_context);
    SDL_Surface *icon = IMG_Load("../assets/textures/icon.png");
    err |= platform_set_app_icon(&platform_context, icon);
    err |= platform_init_keyboard(&platform_context);

    memory.renderer = (renderer_t *)arena_alloc(memory.permanent_arena, sizeof(renderer_t));
    err |= render_init(memory.renderer, &platform_context);
    memory.console.register_cmd("vsync", render_set_vsync);

    // TODO:  Handle errors properly
    if(err) {
        LOG_CRITICAL("Could not initialize systems\n");
        exit(1);
    }

#ifndef NDEBUG
    memory.ImGuiContext = platform_imgui_init(&memory);
#endif
}

static void init_cvars()
{
    // TODO: Cleanup.
    cvar_init(memory.permanent_arena);
    memory.cvars = (cvar_t *)cvar_get();

#ifndef NDEBUG
    if(cvar_t *cvar = cvar_find("coredump"))
        if(cvar->cvar_bool) enable_coredump();
#endif

    // TODO: Should make a init_default_cvars() function.
    cvar_t *width = cvar_find("width");
    cvar_t *height = cvar_find("height");
    if(height && width) {
        platform_context.display_settings.width = width->cvar_f64;
        platform_context.display_settings.height = height->cvar_f64;
    }
}

// TODO: Move somewhere else.
// It is also a better idea to just re-work this into a more friendlier interface, at this point it's grown enough to
// warrant making a pseudo-engine (if only for peripheral utility).
extern "C" {
struct asset_mangager_t;
// Exported functions to be called inside game library.
asset_manager_t *get_assetmanager()
{
    return memory.asset_manager;
}
particle_system_t *get_particle_system()
{
    return &memory.game->particle_system;
}
platform_context_t *get_platform_context()
{
    return memory.platform_context;
}
renderer_t *get_renderer()
{
    return memory.renderer;
}
memory_t *get_memory()
{
    return &memory;
}

} // extern "C"
