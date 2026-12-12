#ifndef PLAYER_VFX_H
#define PLAYER_VFX_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/vec.h"
#include "Game/Card/cards.h"
#include "player.h"

typedef enum SIDE { SIDE_PLAYER, SIDE_OPPONENT } SIDE;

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
#ifdef __cplusplus
}
#endif
#endif
