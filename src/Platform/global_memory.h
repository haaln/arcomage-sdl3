#ifndef PLATFORM_MEMORY_H
#define PLATFORM_MEMORY_H

#include "Core/thread.h"
#include "Utils/console.h"

struct arena_t;
struct pool_t;
struct library_api_t;
struct game_t;
struct eventlist_t;
struct renderer_t;
struct platform_context_t;
struct asset_manager_t;
struct animation_queue_t;
struct particle_system_t;
struct cvar_t;
struct ImGuiContext;
class AssetInspector;

typedef struct memory_t {
    arena_t *permanent_arena; // Permanent memory arena. Never clear this.
    arena_t *frame_arena;     // Allocator for a single frame.

    task_queue_t thread_pool_high = {};
    task_queue_t thread_pool_low = {};

    library_api_t *game_api; // For hot-reloading and exporting functions to application layer
    game_t *game;            // All Game related data.
    renderer_t *renderer;
    platform_context_t *platform_context; // Platform/OS layer data (windowing, frame stats, Input, etc...)
    asset_manager_t *asset_manager;
    cvar_t *cvars;
    console_t console;

#ifndef NDEBUG
    struct ImGuiContext *ImGuiContext;
    AssetInspector *Inspector;
    i32 memory_allocated;
    i32 peak_memory_usage;
#endif

    bool is_running;
    bool is_initialized; // For hot-reloading, in case some systems need to re-initialize fields after a reload.

} memory_t;

#endif // !PLATFORM_MEMORY_H
