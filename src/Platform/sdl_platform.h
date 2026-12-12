#ifndef SDL_PLATFORM_H
#define SDL_PLATFORM_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3_mixer/SDL_mixer.h>

struct SDL_Window;
struct SDL_Renderer;

typedef struct mouse_t {
    int32_t mouse_action;
    int32_t mouse_button;
    int32_t mouse_mod;

    float mx;
    float my;
    float mouse_x;
    float mouse_y;
    float mouse_delta_x;
    float mouse_delta_y;
    bool mouse_left_pressed;
    bool mouse_left_released;
    bool mouse_right_pressed;
    bool mouse_right_released;
    bool mouse_middle_pressed;
} mouse_t;

#define INPUT_BUFFER 8
typedef struct keyboard_t {
    const bool *key;
    bool key_state[SDL_SCANCODE_COUNT];
    bool prev_key_state[SDL_SCANCODE_COUNT];
    bool key_pressed[SDL_SCANCODE_COUNT];
    bool key_held[SDL_SCANCODE_COUNT];
    bool key_released[SDL_SCANCODE_COUNT];
    char text_input[INPUT_BUFFER];
    int32_t text_input_count;
    bool capture; // Whether to capture text input.

    // TODO: Use SDL scancodes instead of this.
    bool hit_return;
    bool hit_backspace;
} keyboard_t;

typedef struct metadata_t {
    const char *identifier;
    const char *version;
    const char *title;
} metadata_t;

typedef struct display_settings_t {
    struct {
        uint8_t vsync_enabled : 1;
        uint8_t fullscreen_enabled : 1;
        uint8_t windowed_fullscreen_enabled : 1;
        uint8_t borderless_enabled : 1;
        uint8_t window_resizable_enabled : 1;
        uint8_t reserved : 3;
    } flags;

    // The actual value of the window size. Used for integer scaling.
    int32_t width;
    int32_t height;

    // The resolution you put in your settings.
    int32_t logical_width;
    int32_t logical_height;

    uint32_t refresh_rate;
    bool stale_resolution;
    float scale_x;
    float scale_y;
} display_settings_t;

typedef struct frame_metrics_t {
    double frame_time;
    double average_frame_time;
    uint32_t frame_count;
    float fps;
} frame_metrics_t;

#define MAX_TRACKS      8
#define MAX_SOUND_FILES 32

typedef struct sound_t {
    int channel_count;
    SDL_AudioDeviceID AudioDevice;
    MIX_Mixer *mixer;
    MIX_Track *tracks[MAX_TRACKS];
    MIX_Audio *audio_files[MAX_SOUND_FILES];
    char *audio_names[MAX_SOUND_FILES];
    u16 audio_count;
} sound_t;

typedef struct platform_context_t {
    struct SDL_Window *window;
    sound_t sound;
    mouse_t mouse;
    keyboard_t keyboard;
    metadata_t metadata;
    display_settings_t display_settings;
    frame_metrics_t frame_metrics;
    bool want_quit;
} platform_context_t;

void platform_start_text_input(void);
void platform_end_text_input(void);
int platform_init(platform_context_t *ctx);
int platform_create_window(platform_context_t *ctx);
int platform_init_renderer(platform_context_t *ctx);
void platform_update(platform_context_t *ctx);
void platform_delay(int ms);
SDL_IOStream *platform_open_iostream_from_memory(const void *mem, size_t size);
int platform_set_app_icon(platform_context_t *context, const char *filepath);

#ifdef __cplusplus
}
#endif
#endif
