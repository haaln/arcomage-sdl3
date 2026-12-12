#ifndef INPUT_H
#define INPUT_H

#include "Core/types.h"
#ifdef __cplusplus
extern "C" {
#endif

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

void input_update(struct game_t *game, struct platform_context_t *platform_context);

void input_init_default_keybinds(void);

bool action_pressed(INPUT_COMMANDS action);

#ifdef __cplusplus
}
#endif
#endif // INPUT_H
