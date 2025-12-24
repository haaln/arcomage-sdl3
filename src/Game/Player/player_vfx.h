#ifndef PLAYER_VFX_H
#define PLAYER_VFX_H

#include "Core/vec.h"
#include "player.h"

enum SIDE { PLAYER, OPPONENT };

// TODO: use opaque?
typedef struct ui_pos_t {
    vec2_t resource[3]; // mine, magic, dungeon
    vec2_t hp[2];       // tower, wall
} ui_pos_t;

// TODO: use opaque?
typedef struct ui_map_t {
    ui_pos_t sides[2];
} ui_map_t;

void apply_card_vfx_tbl(player_t *player, player_t *opponent, const card_data_t card_data);
#endif
