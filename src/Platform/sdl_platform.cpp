#include "Utils/log.h"
#define SDL_PLATFORM_IMPL
#include "sdl_platform.h"

#include "Core/StdAfx.h"

#include "Platform/global_memory.h"
#include "Platform/reload.h"

#include "SDL3/SDL_init.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_timer.h>

#ifdef DEBUG_IMGUI
    #include "dear-imgui/imgui_impl_sdl3.h"
#endif

#ifdef __AVX2__
    #include "immintrin.h"
#endif

#define REF_WIDTH  800.0f
#define REF_HEIGHT 600.0f

extern memory_t memory;
static SDL_Event event;
static double last_frame;
static library_api_t *game_api;

void platform_start_text_input()
{
    SDL_StartTextInput(memory.platform_context->window);
}

void platform_end_text_input()
{
    SDL_StopTextInput(memory.platform_context->window);
}

static void handle_input_events(const SDL_Event &Event)
{
    // Reset input count from previous input.
    memory.platform_context->keyboard.text_input_count = 0;
    memset(memory.platform_context->keyboard.text_input, 0, memory.platform_context->keyboard.text_input_count);

    if(Event.key.scancode == SDL_SCANCODE_GRAVE) return;

    keyboard_t *keyboard = &memory.platform_context->keyboard;
    const char *text = Event.text.text;
    size_t len = strlen(text);
    if(keyboard->text_input_count + len < INPUT_BUFFER) {
        memcpy(keyboard->text_input, text, len);
        keyboard->text_input_count += len;
    }
}

static void handle_keyboard_events(const SDL_Event &Event)
{
#ifndef ARCOMAGE_RELEASE
    if(Event.key.scancode == SDL_SCANCODE_F5) {
        LOG_INFO("Manually reloading game library\n");
        memory.is_initialized = false;
        load_library(game_api, game_api->filename);
    }
#endif

    if(Event.key.scancode == SDL_SCANCODE_F12) {
    }

    keyboard_t *keyboard = &memory.platform_context->keyboard;
    if(Event.key.scancode == SDL_SCANCODE_BACKSPACE)
        keyboard->hit_backspace = true;
    else if(Event.key.scancode == SDL_SCANCODE_RETURN)
        keyboard->hit_return = true;
}

static void handle_mouse_events(platform_context_t *ctx, const SDL_Event &Event)
{
    switch(Event.type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        SDL_MouseButtonFlags flags = SDL_GetMouseState(&ctx->mouse.mouse_x, &ctx->mouse.mouse_y);
        ctx->mouse.mouse_left_pressed = flags & SDL_BUTTON_LMASK;
        ctx->mouse.mouse_middle_pressed = flags & SDL_BUTTON_MMASK;
        ctx->mouse.mouse_right_pressed = flags & SDL_BUTTON_RMASK;
        break;
    }
    case SDL_EVENT_MOUSE_BUTTON_UP:
        ctx->mouse.mouse_left_pressed = false;
        ctx->mouse.mouse_middle_pressed = false;
        ctx->mouse.mouse_right_pressed = false;
        break;
    default: break;
    }
}

static void handle_window_events(platform_context_t *ctx)
{
    // Resize window
    SDL_GetWindowSize(ctx->window, &ctx->display_settings.width, &ctx->display_settings.height);
    // current dimsensions from event:
    ctx->display_settings.stale_resolution = true;
    ctx->display_settings.width = event.window.data1;
    ctx->display_settings.height = event.window.data2;
    ctx->display_settings.scale_x = ctx->display_settings.width / REF_WIDTH;
    ctx->display_settings.scale_y = ctx->display_settings.height / REF_HEIGHT;
    SDL_UpdateWindowSurface(ctx->window);
}

static void handle_all_events(platform_context_t *ctx)
{
    while(SDL_PollEvent(&event)) {
#ifndef NDEBUG
    #if DEBUG_IMGUI
        ImGui_ImplSDL3_ProcessEvent(&event);
    #endif
#endif
        switch(event.type) {
        case SDL_EVENT_QUIT: memory.is_running = false; break;
        case SDL_EVENT_WINDOW_RESIZED: handle_window_events(ctx); break;
        case SDL_EVENT_KEY_UP: break;
        case SDL_EVENT_KEY_DOWN: handle_keyboard_events(event); break;
        case SDL_EVENT_TEXT_INPUT: handle_input_events(event); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: /* FALLTHROUGH */
        case SDL_EVENT_MOUSE_BUTTON_UP: handle_mouse_events(ctx, event); break;
        case SDL_EVENT_MOUSE_MOTION: SDL_GetMouseState(&ctx->mouse.mx, &ctx->mouse.my); break;
        default: break;
        }
    }
}

int platform_set_app_icon(platform_context_t *context, SDL_Surface *icon)
{
    if(!SDL_SetWindowIcon(context->window, icon)) {
        LOG_ERROR("%s.\n", SDL_GetError());
        return 1;
    }
    return 0;
}

SDL_IOStream *platform_open_iostream_from_memory(const void *mem, size_t size)
{
    return SDL_IOFromConstMem(mem, size);
}

int platform_create_window(platform_context_t *ctx)
{
    SDL_SetAppMetadata(ctx->metadata.title, ctx->metadata.version, ctx->metadata.identifier);
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

    SDL_Window *window = SDL_CreateWindow(
        ctx->metadata.title, ctx->display_settings.width, ctx->display_settings.height, SDL_WINDOW_RESIZABLE);

    if(window) {
        ctx->window = window;
        game_api = memory.game_api;
        ctx->display_settings.scale_x = ctx->display_settings.width / REF_WIDTH;
        ctx->display_settings.scale_y = ctx->display_settings.height / REF_HEIGHT;
        return 0;
    }
    printf("Could not intialize SDL Window\n");
    return -1;
}

int platform_init_keyboard(platform_context_t *ctx)
{
    ctx->keyboard.key = SDL_GetKeyboardState(NULL);

    if(ctx->keyboard.key) return 0;

    return -1;
}

#if (__AVX2__)
// NOTE: We should probably not be doing this unless we plan to support most CPU architectures...
static inline void update_input_simd256(keyboard_t *keyboard)
{
    constexpr size_t chunks = SDL_SCANCODE_COUNT / 32;
    static_assert(SDL_SCANCODE_COUNT % 32 == 0);

    const bool *current = keyboard->key;
    bool *prev = keyboard->prev_key_state;
    bool *pressed = keyboard->key_pressed;
    bool *released = keyboard->key_released;

    #if (__GNUC__)
        #pragma GCC unroll chunks
    #elif (__clang__)
        #pragma unroll
    #endif
    for(size_t i = 0; i < chunks; ++i) {
        __m256i cur = _mm256_loadu_si256((__m256i *)(current + i * 32));
        __m256i prv = _mm256_loadu_si256((__m256i *)(prev + i * 32));

        __m256i prs = _mm256_andnot_si256(prv, cur);
        __m256i rel = _mm256_andnot_si256(cur, prv);

        _mm256_storeu_si256((__m256i *)(pressed + i * 32), prs);
        _mm256_storeu_si256((__m256i *)(released + i * 32), rel);

        _mm256_storeu_si256((__m256i *)(prev + i * 32), cur);
    }
}
#else
static void update_input(Keyboard *keyboard)
{
    const bool *current = keyboard->key;
    bool *pressed = keyboard->key_state;
    bool *previous = keyboard->prev_key_state;
    bool *released = keyboard->key_released;

    #pragma unroll
    for(int i = 0; i < SDL_SCANCODE_COUNT; ++i) {
        pressed[i] = current[i];
        released[i] = !pressed[i] && previous[i];
        previous[i] = pressed[i];
    }

    return;
}

#endif

static double get_frame_time()
{
    double current_frame = (double)SDL_GetTicks() / 1000;
    double result = current_frame - last_frame;
    last_frame = current_frame;

    // FIXME: Hack; If debugging or large frame spike.
    // TODO: Instead, keep 60 frames worth of frame_time and average them.
    if(result >= 1.00F) {
        result = 1.0F / 30.0F;
    }

    return result;
}

// Grab inputs for the current frame.
static void process_input(keyboard_t *keyboard)
{
#if (__AVX2__) && (__x86_64__)
    update_input_simd256(keyboard);
    return;
#else
    update_input(keyboard);
    return;
#endif
}

void platform_delay(int ms)
{
    SDL_Delay(ms);
}

void platform_update(platform_context_t *ctx)
{
    ctx->frame_metrics.frame_time = get_frame_time();
#ifndef NDEBUG
    ctx->frame_metrics.frame_count++;
#endif

    ctx->keyboard.text_input_count = 0;
    static bool capturing_keyboard;
    ctx->keyboard.hit_backspace = false;
    ctx->keyboard.hit_return = false;
    if(ctx->keyboard.capture && !capturing_keyboard) {
        // Reset input count from previous input.
        memory.platform_context->keyboard.text_input_count = 0;
        memset(memory.platform_context->keyboard.text_input, 0, sizeof(memory.platform_context->keyboard.text_input));
        SDL_StartTextInput(ctx->window);
        capturing_keyboard = true;
    } else if(!ctx->keyboard.capture && capturing_keyboard) {
        SDL_StopTextInput(ctx->window);
        capturing_keyboard = false;
    }

    process_input(&ctx->keyboard);
    handle_all_events(ctx);
}
