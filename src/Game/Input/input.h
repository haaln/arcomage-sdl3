#ifndef INPUT_H
#define INPUT_H

struct platform_context_t;
struct game_t;

typedef enum INPUT_ACTION {
    INPUT_NONE,       // NONE
    INPUT_ESCAPE,     // Escape/Quit/Exit/Pause
    INPUT_FULLSCREEN, //
    INPUT_CONSOLE,    //
    INPUT_DEBUG,      //
    INPUT_COMPILE,

    INPUT_COUNT,
} INPUT_COMMANDS;

void input_update(game_t *game, platform_context_t *platform_context);

void input_init_default_keybinds();

bool action_pressed(INPUT_ACTION action);

#endif // INPUT_H
