#ifndef PLAYER_CHEAT_H
#define PLAYER_CHEAT_H

struct memory_t;

bool cheat_set_tower(memory_t *memory, int argc, char **argv);
bool cheat_give_dragon(memory_t *memory, int, char **);
bool cheat_give_res_and_tower(memory_t *memory, int, char **);

#endif //! PLAYER_CHEAT_H
