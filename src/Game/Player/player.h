#ifndef PLAYER_H
#define PLAYER_H

#include "Core/config.h"
#include "Core/types.h"

struct start_conditions_t;
struct arena_t;
struct pool_t;
struct card_t;
struct game_t;
struct display_settings_t;
struct card_data_t;

// TODO: Refactor. Need to align.
typedef struct player_t {
    char name[16]; // use u64 hash later
    // const char *name;

    union {
        struct {
            i16 bricks, gems, recruits;
        };
        i16 resources[3]; // [bricks, gems, recruits]
    };

    union {
        struct {
            i16 mine, magic, dungeon;
        };
        i16 stats[3]; // [mine, magic, dungeon]
    };

    union {
        struct {
            i16 tower, wall;
        };
        i16 hp[2]; // [tower, wall]
    };

    card_t *hand[MAX_CARDS_IN_HAND]; // TODO: Refactor.

    // // NOTE: not needed here.
    // union {
    //     struct {
    //         u8 win_tower, win_resources;
    //     };
    //     u8 win_conditions[2]; // [tower, resources]
    // };

    // card_t *last_played_cards[MAX_CARDS_IN_HAND]; // TODO: Move to game_t.

    u8 number_of_cards_played_this_round;
    u8 number_of_cards_in_hand;

    bool play_one_more_time : 1;
    bool played_this_round : 1;
    bool _reserved : 6;

    u64 seed;
#ifndef NDEBUG
    u8 _pad[3];
    // i8 card_history[50] = {};
    u32 cards_played;
    u32 cards_discarded;
    u32 damage_dealt;
    u32 damage_taken;
#endif
} player_t;

/**
 * Get new seed.
 */
void player_seed(player_t *player);

/**
 * Initializes the player but not the deck.
 */
i32 player_init(pool_t *pool_allocator, player_t *player, const char *player_name, start_conditions_t *house);

player_t player_create(const char *player_name, start_conditions_t *house, pool_t *pool_allocator);

/**
 * Absolutely destroys the player out of existence
 */
i32 player_destroy(player_t *player);

i32 player_set_name(player_t *player, const char *);

void player_remove_and_draw_card(
    player_t *player,
    i32 card_slot,
    display_settings_t *display_settings,
    pool_t *pool_allocator);

/**
 * Plays the card, applies all effects, damage and whatever else. Also deducts how much it costs to play.
 */
void player_play_card(player_t *player, player_t *opponent, const card_t cards);

bool player_can_afford_card(player_t *player, card_data_t card_data);

void player_give_resources_for_round(player_t *player);

// TODO: Move to vfx.cpp or something.
void vfx_apply_card_effects(player_t *player, player_t *opponent, card_data_t card_data);

// We have discovered the worlds' most useless functions.
player_t *player_get_current_player(game_t *game);
player_t *player_get_current_opponent(game_t *game);

bool player_resolve_discard(player_t *player, card_t *card);
bool player_resolve_play(player_t *player, card_t *card);
bool player_resolve_round(player_t *player);

#endif // PLAYER_H
