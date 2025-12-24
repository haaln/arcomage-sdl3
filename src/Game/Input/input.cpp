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

#if INPUT_LUT
typedef void (*input_handler_pfn)(game_t *);
static void input_esc(game_t *game);
static void input_fullscreen(game_t *game);
static void input_console(game_t *game);
static void input_debug(game_t *game);

// Remove?
static input_handler_pfn input_handlers[] = {
    [INPUT_NONE] = nullptr,     //
    [INPUT_ESCAPE] = input_esc, //
    [INPUT_FULLSCREEN] = input_fullscreen,
    [INPUT_CONSOLE] = input_console,
    [INPUT_DEBUG] = input_debug,
};

input_handler_pfn get_handler(INPUT_ACTION action)
{
    assert(action < INPUT_COUNT);
    return input_handlers[action];
}
#endif

bool action_pressed(INPUT_ACTION action)
{
    return g_actions[action].pressed;
}

void input_map_actions(keyboard_t *keyboard)
{
    for(i32 scan = 0; scan < INPUT_COUNT; scan++) {
        SDL_Scancode key = g_keybinds[scan];

        g_actions[scan].pressed = keyboard->key_pressed[key];
        g_actions[scan].released = keyboard->key_released[key];
    }
}

void input_init_default_keybinds()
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
    keyboard_t *keyboard = &platform_context->keyboard;

#if !INPUT_LUT
    input_map_actions(keyboard);
#else
    input_map_actions(input);
    for(i32 action = 1; action < INPUT_COUNT; action++) {
        input_handler_pfn handler = get_handler((INPUT_ACTION)action);
        if(g_actions[action].pressed && handler) {
            handler(game);
        }
    }
#endif
}

#if INPUT_LUT
static void input_esc(game_t *game)
{
    if(game->state == STATE::STATE_PLAY) {
        // send ui event PAUSE
        game->state = STATE::STATE_MENU;
        game->mode = GAMEMODE::GAMEMODE_PAUSE_MENU;
    } else if(game->mode == GAMEMODE::GAMEMODE_CREDITS) {
        // send ui event MAIN_MENU
        game->state = STATE::STATE_MENU;
        game->mode = GAMEMODE::GAMEMODE_MAIN_MENU;
    }
}

static void input_fullscreen(game_t *game)
{
    auto platform_context = get_platform_context();
    platform_context->display_settings.flags.fullscreen_enabled =
        !platform_context->display_settings.flags.fullscreen_enabled;
}

static void input_console(game_t *game)
{
    game->console = !game->console;
}

static void input_debug(game_t *game)
{
    game->debug_mode = !game->debug_mode;
}
#endif
