#ifndef _SDL_IMGUI_H
#define _SDL_IMGUI_H

struct memory_t;
struct ImGuiContext;

/**
 * Initialize platform layer ImGui context for SDL_Renderer. Any configuration of imgui goes here.
 */
ImGuiContext *platform_imgui_init(memory_t *memory);

/**
 * Renders the ImGui UI. Calls functions from inside the game library (and platform layer)
 * and then renders everything.
 */
void platform_imgui_render(memory_t *memory);

/**
 * Request a re-compilation of the dynamic library from within itself, asynchronously.
 *
 * TODO: Should probably move this to platform layer (sdl_platform).
 */
void platform_request_recompile(memory_t *memory);

#endif // !SDL_IMGUI_H
