#ifndef SDL_PLATFORM_H
#define SDL_PLATFORM_H

#include "SDL3_mixer/SDL_mixer.h"
#include <SDL3/SDL_audio.h>

// TODO: Remove this.
#include <string>
#include <unordered_map>

#include "SDL3/SDL_scancode.h"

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
    bool key_released[SDL_SCANCODE_COUNT];
    char text_input[INPUT_BUFFER];
    int32_t text_input_count;
    bool capture; // Whether to capture text input.

    // TODO: Use SDL scancodes instead of this.
    bool hit_return;
    bool hit_backspace;
} keyboard_t;

#include "sdl_config.h"
typedef struct metadata_t {
    const char *identifier = GAME_IDENTIFIER;
    const char *version = GAME_VERSION;
    const char *title = GAME_TITLE;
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
    int32_t width = 800;
    int32_t height = 600;

    // The resolution you put in your settings.
    int32_t logical_width = 800;
    int32_t logical_height = 600;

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

struct Mix_Music;
struct Mix_Chunk;
struct MIX_Mixer;
struct MIX_Track;
#define MAX_TRACKS      8
#define MAX_SOUND_FILES 32

typedef struct sound_t {
    int channel_count = MAX_TRACKS;
    Mix_Music *Music{ nullptr };
    Mix_Chunk *SFX{ nullptr };
    SDL_AudioDeviceID AudioDevice{ 0 };
    MIX_Mixer *mixer;
    MIX_Track *tracks[MAX_TRACKS];
    MIX_Audio *audio_files[MAX_SOUND_FILES];
    std::unordered_map<std::string, MIX_Audio *> audio_map; // TODO: Move to assets.
} sound_t;

typedef struct platform_context_t {
    SDL_Window *window;
    sound_t sound;
    mouse_t mouse;
    keyboard_t keyboard;
    metadata_t metadata;
    display_settings_t display_settings;
    frame_metrics_t frame_metrics;
} platform_context_t;

/**
 * wrapper for SDL_StartTextInput.
 */
void platform_start_text_input();

/**
 * wrapper for SDL_StopTextInput.
 */
void platform_end_text_input();

/**
 *
 */
int platform_create_window(platform_context_t *ctx);

/**
 *
 */
int platform_init_renderer(platform_context_t *ctx);

/**
 * Updates platform context, including frame timing. Handles input for frame, capturing into a text buffer, and all SDL
 * events.
 */
void platform_update(platform_context_t *ctx);

/**
 * Wrapper for SDL_Delay
 */
void platform_delay(int ms);

/**
 * Get a handle to an IO stream from read-only memory (obtained for instance by reading an assets.bin file).
 */
SDL_IOStream *platform_open_iostream_from_memory(const void *mem, size_t size);

/**
 *
 */
int platform_set_app_icon(platform_context_t *context, SDL_Surface *icon);

/**
 *
 */
int platform_init_keyboard(platform_context_t *ctx);

#endif // SDL_PLATFORM_H
