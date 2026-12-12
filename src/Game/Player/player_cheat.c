#include "player_cheat.h"
#include "Core/StdAfx.h"
#include "Game/game.h"
#include "Platform/global.h"

#include <stdlib.h>

bool cheat_set_tower(memory_t *memory, int argc, char **argv)
{
    if(!memory->game->instance) {
        con_write("Error: no current running instance.");
        return false;
    }

    player_t *player = &memory->game->instance->player;
    player->tower = atoi(argv[1]);

    return true;
}

bool cheat_give_dragon(memory_t *memory, int argc, char **argv)
{
    if(!memory->game->instance) {
        con_write("Error: no current running instance.");
        return false;
    }

    (void)argc;
    (void)argv;
    // Implement
    return true;
}

bool cheat_give_res_and_tower(memory_t *memory, int argc, char **argv)
{
    (void)argc;
    (void)argv;
    // Error msg here
    if(!memory->game->instance) {
        con_write("Error: no current running instance.");
        return false;
    }

    player_t *player = &memory->game->instance->player;
    for(i32 i = 0; i < 3; i++) {
        player->resources[i] = 30;
        player->stats[i] = 6;
    }
    player->hp[0] = 30;
    player->hp[1] = 30;

    return true;
}
