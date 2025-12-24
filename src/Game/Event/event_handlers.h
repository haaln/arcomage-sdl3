#ifndef EVENT_HANDLERS_H
#define EVENT_HANDLERS_H

struct event_t;
struct memory_t;
typedef void (*event_handler_pfn)(memory_t *, event_t *);

extern "C" {
static void handle_game_discard_complete(memory_t *memory, event_t *event);
static void handle_card_play_complete(memory_t *memory, event_t *event);
static void handle_game_card_draw_complete(memory_t *memory, event_t *event);
static void handle_card_discard(memory_t *memory, event_t *event);
static void handle_card_play(memory_t *memory, event_t *event);
static void handle_card_apply(memory_t *memory, event_t *event);
static void handle_game_win(memory_t *memory, event_t *event);
static void handle_game_lose(memory_t *memory, event_t *event);
static void handle_game_turn_end(memory_t *memory, event_t *event);
static void handle_card_shuffle(memory_t *memory, event_t *event);
static void handle_ui_resume(memory_t *memory, event_t *event);
static void handle_ui_pause(memory_t *memory, event_t *event);
static void handle_ui_newgame(memory_t *memory, event_t *event);
static void handle_ui_quit(memory_t *memory, event_t *event);
static void handle_ui_leavegame(memory_t *memory, event_t *event);
static void handle_ui_credits(memory_t *memory, event_t *event);
static void handle_ui_settings(memory_t *memory, event_t *event);
static void handle_ui_mainmenu(memory_t *memory, event_t *event);
// static void handle_game_effects(memory_t *memory, event_t *event);
// static void handle_game_turn_start(memory_t *memory, event_t *event);
}

#endif // !EVENT_HANDLERS_H
