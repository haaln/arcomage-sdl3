#define SDL_PLATFORM_IMPL
#include "sdl_platform.h"

#include "SDL3/SDL_init.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_timer.h>
#include <SDL3_image/SDL_image.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Core/ASSERT.h"
#include "Core/config.h"
#include "Core/log.h"

#if DEBUG_IMGUI
    #include "Platform/sdl_imgui.h"
#endif

#ifdef __AVX2__
    #include "immintrin.h"
#endif

#include <execinfo.h>

static void install_crash_handler();

#define REF_WIDTH  800.0f
#define REF_HEIGHT 600.0f

typedef struct crash_info_t {
    volatile __sig_atomic_t sig_nr;
    void *callstack[32];
    int stack_size;
} crash_info_t;
static crash_info_t crash_info;

static platform_context_t *s_platform;
static SDL_Event event;
static double last_frame;
// static library_api_t *game_api;

void platform_start_text_input()
{
    SDL_StartTextInput(s_platform->window);
}

void platform_end_text_input()
{
    SDL_StopTextInput(s_platform->window);
}

int platform_init(platform_context_t *ctx)
{
    ASSERT(ctx);
    s_platform = ctx;
    s_platform->keyboard.key = SDL_GetKeyboardState(NULL);

    s_platform->sound.channel_count = MAX_TRACKS;

    ctx->metadata.identifier = GAME_IDENTIFIER;
    ctx->metadata.version = GAME_VERSION;
    ctx->metadata.title = GAME_TITLE;

    return 0;
}

static void handle_input_events(const SDL_Event *Event)
{
    keyboard_t *keyboard = &s_platform->keyboard;
    const char *text = Event->text.text;
    size_t len = strlen(text);

    // Text input is reset once per frame in platform_update(); append all events received this frame.
    size_t available = INPUT_BUFFER - 1 - (size_t)keyboard->text_input_count;
    if(len > available) len = available;

    memcpy(keyboard->text_input + keyboard->text_input_count, text, len);
    keyboard->text_input_count += (int32_t)len;
    keyboard->text_input[keyboard->text_input_count] = '\0';
}

static void handle_keyboard_events(const SDL_Event *Event)
{
    keyboard_t *keyboard = &s_platform->keyboard;
    if(Event->key.scancode == SDL_SCANCODE_BACKSPACE)
        keyboard->hit_backspace = true;
    else if(Event->key.scancode == SDL_SCANCODE_RETURN)
        keyboard->hit_return = true;
}

static void handle_mouse_events(platform_context_t *ctx, const SDL_Event *Event)
{
    switch(Event->type) {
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
        platform_imgui_process_event(&event);
    #endif
#endif
        switch(event.type) {
        case SDL_EVENT_QUIT: s_platform->want_quit = true; break;
        case SDL_EVENT_WINDOW_RESIZED: handle_window_events(ctx); break;
        case SDL_EVENT_KEY_UP: break;
        case SDL_EVENT_KEY_DOWN: handle_keyboard_events(&event); break;
        case SDL_EVENT_TEXT_INPUT: handle_input_events(&event); break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: /* FALLTHROUGH */
        case SDL_EVENT_MOUSE_BUTTON_UP: handle_mouse_events(ctx, &event); break;
        case SDL_EVENT_MOUSE_MOTION: SDL_GetMouseState(&ctx->mouse.mx, &ctx->mouse.my); break;
        default: break;
        }
    }
}

int platform_set_app_icon(platform_context_t *context, const char *filepath)
{
    SDL_Surface *icon = IMG_Load(filepath);
    ASSERT(icon);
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
        ctx->display_settings.scale_x = ctx->display_settings.width / REF_WIDTH;
        ctx->display_settings.scale_y = ctx->display_settings.height / REF_HEIGHT;
        return 0;
    }

    LOG_ERROR("Could not intialize SDL Window: %s\n", SDL_GetError());

    return -1;
}

#if (__AVX2__)
// NOTE: We should probably not be doing this unless we plan to support most CPU architectures...
static inline void update_input_simd256(keyboard_t *keyboard)
{
    enum { chunks = SDL_SCANCODE_COUNT / 32 };
    _Static_assert(SDL_SCANCODE_COUNT % 32 == 0, "SDL_SCANCODE_COUNT must be a multiple of 32");

    const bool *current = keyboard->key;
    bool *prev = keyboard->prev_key_state;
    bool *pressed = keyboard->key_pressed;
    bool *held = keyboard->key_held;
    bool *released = keyboard->key_released;

    #if (__GNUC__)
        #pragma GCC unroll chunks
    #elif (__clang__)
        #pragma unroll
    #endif
    for(size_t i = 0; i < chunks; ++i) {
        __m256i cur = _mm256_loadu_si256((__m256i *)(current + i * 32));
        __m256i prv = _mm256_loadu_si256((__m256i *)(prev + i * 32));

        __m256i prs = _mm256_andnot_si256(prv, cur); // ~prv &  cur
        __m256i rel = _mm256_andnot_si256(cur, prv); //  prv & ~cur
        __m256i hld = _mm256_and_si256(prv, cur);    //  prv &  cur

        _mm256_storeu_si256((__m256i *)(pressed + i * 32), prs);
        _mm256_storeu_si256((__m256i *)(released + i * 32), rel);
        _mm256_storeu_si256((__m256i *)(held + i * 32), hld);
        _mm256_storeu_si256((__m256i *)(prev + i * 32), cur);
    }
}
#else
static void update_input(keyboard_t *keyboard)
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
    ctx->keyboard.text_input[0] = '\0';
    static bool capturing_keyboard;
    ctx->keyboard.hit_backspace = false;
    ctx->keyboard.hit_return = false;
    if(ctx->keyboard.capture && !capturing_keyboard) {
        // Reset input count from previous input.
        s_platform->keyboard.text_input_count = 0;
        memset(s_platform->keyboard.text_input, 0, sizeof(s_platform->keyboard.text_input));
        SDL_StartTextInput(ctx->window);
        capturing_keyboard = true;
    } else if(!ctx->keyboard.capture && capturing_keyboard) {
        SDL_StopTextInput(ctx->window);
        capturing_keyboard = false;
    }

    process_input(&ctx->keyboard);
    handle_all_events(ctx);
}

#if defined(__GNUC__) || (__clang__)
__attribute__((constructor)) static void preprocess()
{
    install_crash_handler();
}

__attribute__((destructor)) static void postprocess()
{
}

/**
 * Recompiles the entire project. Linux version. Uses 'make'.
 *
 * TODO: Check build hash and skip if necessary.
 * TODO: Auto-detect amount of cores.
 */
void self_recompile()
{
    LOG_DEBUG("Starting self-recompilation.\n");
    if(fopen("Makefile", "r")) {
        system("make game");
    } else if(fopen("build.ninja", "r")) {
        system("ninja");
    } else {
        LOG_WARN("Could not self-recompile: Unknown build system.\n");
    }
}

static void symbolicate_crash()
{
    if(crash_info.stack_size <= 0) return;

    char **symbols = backtrace_symbols(crash_info.callstack, crash_info.stack_size);
    if(!symbols) return;

    for(int i = 0; i < crash_info.stack_size; ++i) {
        fprintf(stderr, "%d %s\n", i, symbols[i]);
    }

    free(symbols);
}

    #if defined(__linux__)
        #include <signal.h>
        #include <sys/resource.h>
        #include <unistd.h>
static void crash_signal_handler(int sig, siginfo_t *info, void *ctx);

        #define arrlen(arr) (sizeof arr / sizeof arr[0])

static void install_crash_handler()
{
    LOG_DEBUG("Installing crash handler.\n");
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sa.sa_sigaction = crash_signal_handler;

    int signals[] = {
        SIGSEGV,
        SIGKILL,
        SIGFPE,
        SIGABRT,
    };

    for(int sig = 0; sig < arrlen(signals); ++sig) {
        sigaction(sig, &sa, NULL); // just set to nothing for now.
    }
}

static void crash_signal_handler(int sig, siginfo_t *info, void *ctx)
{
    crash_info.sig_nr = sig;
    crash_info.stack_size = backtrace(crash_info.callstack, 32);
    LOG_CRITICAL("Caught fatal signal. Generating crash dump:\n");
    signal(sig, SIG_DFL);
    symbolicate_crash();
    raise(sig);
}

    #else

static void install_crash_handler()
{
}

    #endif

#endif
