#ifndef PLATFORM_MEMORY_H
#define PLATFORM_MEMORY_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

struct console_t;
struct arena_t;
struct library_api_t;
struct game_t;
struct renderer_t;
struct platform_context_t;
struct asset_manager_t;
struct cvar_t;
struct ImGuiContext;
struct AssetInspector;

typedef struct memory_t {
    struct arena_t *permanent_arena;
    struct arena_t *frame_arena;

    struct library_api_t *game_api;
    struct game_t *game;
    struct renderer_t *renderer;
    struct platform_context_t *platform_context;
    struct asset_manager_t *asset_manager;
    struct cvar_t *cvars;
    struct console_t *console;

#ifndef NDEBUG
    struct ImGuiContext *ImGuiContext;
    struct AssetInspector *Inspector;
    i32 memory_allocated;
    i32 peak_memory_usage;
#endif

    bool is_running;
    bool is_initialized;

} memory_t;

struct asset_manager_t *get_assetmanager(void);
struct platform_context_t *get_platform_context(void);
struct renderer_t *get_renderer(void);
memory_t *get_memory(void);

#ifdef __cplusplus
}
#endif
#endif
