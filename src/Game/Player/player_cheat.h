#ifndef PLAYER_CHEAT_H
#define PLAYER_CHEAT_H

#include "Core/types.h"

struct memory_t;

bool cheat_set_tower(struct memory_t *memory, int argc, char **argv);
bool cheat_give_dragon(struct memory_t *memory, int argc, char **argv);
bool cheat_give_res_and_tower(struct memory_t *memory, int argc, char **argv);

#endif //! PLAYER_CHEAT_H
