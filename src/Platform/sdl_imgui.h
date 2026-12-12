#ifndef _SDL_IMGUI_H
#define _SDL_IMGUI_H
#ifdef __cplusplus
extern "C" {
#endif

#include <SDL3/SDL_events.h>

struct memory_t;
struct ImGuiContext;

/**
 * Initialize platform layer ImGui context for SDL_Renderer. Any configuration of imgui goes here.
 */
struct ImGuiContext *platform_imgui_init(struct memory_t *memory);

/**
 * Renders the ImGui UI. Calls functions from inside the game library (and platform layer)
 * and then renders everything.
 */
void platform_imgui_render(struct memory_t *memory);

/**
 * Request a re-compilation of the dynamic library from within itself, asynchronously.
 *
 * TODO: Should probably move this to platform layer (sdl_platform).
 */
void platform_request_recompile(struct memory_t *memory);

/**
 * Forwards a platform event to the ImGui SDL3 backend.
 */
void platform_imgui_process_event(const SDL_Event *event);

#ifdef __cplusplus
}
#endif
#endif // !SDL_IMGUI_H
