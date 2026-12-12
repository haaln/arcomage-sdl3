#ifndef RENDER_H
#define RENDER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"

struct card_t;
struct frame_context_t;
struct player_t;

/**
 * Renders everything
 */
void game_render(struct frame_context_t *frame_context);

/**
 * Repositions the cards in the hand and makes them "react" to a card being played/discarded by increasing/decreasing
 * the spacing around the cards
 *
 * TODO: Refactor. Cleanup
 */
void deck_reposition(struct player_t *player);

/**
 *
 */
void card_init_render_data(struct card_t *cards[], i32 card_slot);

#ifdef __cplusplus
}
#endif
#endif
