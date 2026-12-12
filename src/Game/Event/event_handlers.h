#ifndef EVENT_HANDLERS_H
#define EVENT_HANDLERS_H
#ifdef __cplusplus
extern "C" {
#endif

struct event_t;
struct memory_t;
#include "Game/Event/event_queue.h"

typedef void (*event_handler_pfn)(struct memory_t *, struct event_t *);

void handle_game_discard_complete(struct memory_t *memory, struct event_t *event);
void handle_card_play_complete(struct memory_t *memory, struct event_t *event);
void handle_game_card_draw_complete(struct memory_t *memory, struct event_t *event);
void handle_card_discard(struct memory_t *memory, struct event_t *event);
void handle_card_play(struct memory_t *memory, struct event_t *event);
void handle_card_apply(struct memory_t *memory, struct event_t *event);
void handle_game_win(struct memory_t *memory, struct event_t *event);
void handle_game_lose(struct memory_t *memory, struct event_t *event);
void handle_game_turn_end(struct memory_t *memory, struct event_t *event);
void handle_card_shuffle(struct memory_t *memory, struct event_t *event);
void handle_ui_resume(struct memory_t *memory, struct event_t *event);
void handle_ui_pause(struct memory_t *memory, struct event_t *event);
void handle_ui_newgame(struct memory_t *memory, struct event_t *event);
void handle_ui_quit(struct memory_t *memory, struct event_t *event);
void handle_ui_leavegame(struct memory_t *memory, struct event_t *event);
void handle_ui_credits(struct memory_t *memory, struct event_t *event);
void handle_ui_settings(struct memory_t *memory, struct event_t *event);
void handle_ui_mainmenu(struct memory_t *memory, struct event_t *event);

#ifdef __cplusplus
}
#endif
extern const event_handler_pfn event_handlers[EVENT_COUNT];

#endif // !EVENT_HANDLERS_H
