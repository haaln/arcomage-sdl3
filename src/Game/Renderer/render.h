#ifndef RENDER_H
#define RENDER_H

#include "Core/types.h"

struct card_t;
struct frame_context_t;
struct player_t;

/**
 * Renders everything
 */
// void game_render(memory_t *memory);
void game_render(frame_context_t *frame_context);
// void game_render(GameMemory_t *Memory, FrameContext_t *FrameContext);

/**
 * Repositions the cards in the hand and makes them "react" to a card being played/discarded by increasing/decreasing
 * the spacing around the cards
 *
 * TODO: Refactor. Cleanup
 */
void deck_reposition(player_t *player);

/**
 *
 */
void card_init_render_data(card_t *cards[], i32 card_slot);

#endif // RENDER_H
