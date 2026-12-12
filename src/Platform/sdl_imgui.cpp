#include "sdl_imgui.h"

// #include "ImGui/asset_inspector.h"
#include "Core/StdAfx.h"
#include "Game/ImGui/asset_inspector.h"
#include "Game/game.h"
#include "Platform/Renderer/sdl_renderer.h"
#include "Platform/global.h"
#include "Platform/sdl_platform.h"

#include "dear-imgui/imgui.h"
#include "dear-imgui/imgui_impl_sdl3.h"
#include "dear-imgui/imgui_impl_sdlrenderer3.h"

#include <SDL3/SDL_render.h>
#include <cctype>
#include <new>
#include <pthread.h>

// Forward declare
void *mt_self_recompile(void *);
static void debug_render_recompile_popup(memory_t *memory);
extern "C" void self_recompile(void);

#if DEBUG_IMGUI
ImGuiContext *platform_imgui_init(memory_t *memory)
{
    IMGUI_CHECKVERSION();

    ImGuiContext *ctx = ImGui::CreateContext();

    // TODO: should probably move to the game_t struct or at least initialize it inside the library.
    // This should not belong to platform.
    // memory->game->Inspector = new AssetInspector;

    if(!ctx) return NULL;

    ImGuiIO &io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;     // Enable Docking
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();

    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    ImGuiStyle &style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);
    style.FontScaleDpi = main_scale;

    void *mem_inspector = (AssetInspector *)arena_alloc(memory->permanent_arena, sizeof(AssetInspector));
    memory->Inspector = new(mem_inspector) AssetInspector();

    ImGui_ImplSDL3_InitForSDLRenderer(memory->platform_context->window, memory->renderer->Renderer);
    ImGui_ImplSDLRenderer3_Init(memory->renderer->Renderer);
    return ctx;
}

extern "C" void game_render_debug_ui(memory_t *memory);

extern "C" void platform_imgui_process_event(const SDL_Event *event)
{
    ImGui_ImplSDL3_ProcessEvent(event);
}

void platform_imgui_render(memory_t *memory)
{

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    // Call exported meta-function from game_library
    // memory->game_api->game_render_debug_ui(memory);

    // For now we link with the game debug ui to be able to keep hot-reloading.
    game_render_debug_ui(memory);

    debug_render_recompile_popup(memory);

    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), memory->renderer->Renderer);
}

struct RecompileModalState {
    bool active;
    bool in_progress;
    volatile bool finished;
    bool requested;
};
static RecompileModalState g_recompile;

    #ifndef NDEBUG
void platform_request_recompile(memory_t *memory)
{
    if(g_recompile.active || g_recompile.in_progress) return;

    g_recompile.active = true;
    g_recompile.in_progress = true;
    g_recompile.finished = false;
    g_recompile.requested = true;

        #if (__linux__)
    pthread_t thread = {};
    pthread_create(&thread, nullptr, mt_self_recompile, nullptr);
    pthread_detach(thread);
        #else
        #endif
}
    #endif

struct DebugFlags {
    bool debug_imgui = DEBUG_IMGUI;
    bool log_debug = LOG_ENABLED;
    bool discard_only = DISCARD_ONLY;
    bool debug_text = DEBUG_TEXT;
    bool texture_map = TEXTURE_MAP;
    bool autoplay = AUTOPLAY;
    bool speed_animation = SPEED_ANIMATION;
    bool vfx_lookup = VFX_LOOKUP;
    bool input_lut = INPUT_LUT;
    bool no_menu = NO_MENU;
    bool platform_delay = PLATFORM_DELAY;
};

// static char *tocaps(const char *string)
// {
//     char buf[32];
//     int i = 0;
//     while(char c = *string++)
//         buf[i++] = toupper(c);
//
//     return strdup(buf);
// }

extern "C" bool g_debug_flags_changed;
    #define STRINGIFY(x) #x
void *mt_self_recompile(void *)
{
    self_recompile();
    g_recompile.finished = true;
    if(g_debug_flags_changed) {
        // FILE *file = fopen("../src/Core/config.h", "w");
        // if(file) {
        //     for(int i = 0; i < g_debugflags_len; ++i) {
        //     }
        // }
        g_debug_flags_changed = false;
    }
    return nullptr;
}

static void debug_render_recompile_popup(memory_t *memory)
{
    if(!g_recompile.active) return;

    if(g_recompile.requested) {
        g_recompile.requested = false;
        g_recompile.active = true;
        ImGui::OpenPopup("RecompilePopup");
    }

    bool is_open =
        ImGui::BeginPopupModal("RecompilePopup", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

    if(!is_open) {
        g_recompile.active = false;
    }

    ImGui::Text("Compiling...");
    ImGui::Separator();
    ImGui::Text("Please wait.");

    ImGuiIO &io = ImGui::GetIO();
    ImVec2 size = ImGui::GetWindowSize();
    ImGui::SetWindowPos({ (io.DisplaySize.x - size.x) * 0.5f, (io.DisplaySize.y - size.y) * 0.5f });

    // Worker thread sets this to true when its done compiling.
    if(g_recompile.finished) {
        ImGui::CloseCurrentPopup();
        g_recompile.active = false;
        g_recompile.in_progress = false;
        g_recompile.finished = false;
    }

    ImGui::EndPopup();
}
#endif
