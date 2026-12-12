#include "input.h"
#include "Core/types.h"
#include "Game/game.h"

#include "Platform/sdl_platform.h"

#include <SDL3/SDL_scancode.h>

typedef struct action_state_t {
    bool pressed;
    bool released;
} action_state_t;

// TODO: Move to platform->input (or keybinds.cfg)
static SDL_Scancode g_keybinds[INPUT_COUNT];
static action_state_t g_actions[INPUT_COUNT];

bool action_pressed(INPUT_COMMANDS action)
{
    return g_actions[action].pressed;
}

static void input_map_actions(keyboard_t *keyboard)
{
    for(i32 scan = 0; scan < INPUT_COUNT; scan++) {
        SDL_Scancode key = g_keybinds[scan];
        if(key <= SDL_SCANCODE_UNKNOWN || key >= SDL_SCANCODE_COUNT) {
            g_actions[scan].pressed = false;
            g_actions[scan].released = false;
            continue;
        }

        g_actions[scan].pressed = keyboard->key_pressed[key];
        g_actions[scan].released = keyboard->key_released[key];
    }
}

void input_init_default_keybinds(void)
{
    g_keybinds[INPUT_ESCAPE] = SDL_SCANCODE_ESCAPE;
    g_keybinds[INPUT_FULLSCREEN] = SDL_SCANCODE_F12;
    g_keybinds[INPUT_CONSOLE] = SDL_SCANCODE_GRAVE;
    g_keybinds[INPUT_DEBUG] = SDL_SCANCODE_F1;
    g_keybinds[INPUT_COMPILE] = SDL_SCANCODE_F2;
}

/**
 * Updates all input for the frame and updates mapped actions.
 */
void input_update(game_t *game, platform_context_t *platform_context)
{
    (void)game;

    keyboard_t *keyboard = &platform_context->keyboard;
    input_map_actions(keyboard);
}
