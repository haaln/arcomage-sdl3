#ifndef CARDS_H
#define CARDS_H
#ifdef __cplusplus
extern "C" {
#endif

#include "Core/types.h"
#include <stddef.h>

typedef struct card_t card_t;
typedef struct pool_t pool_t;
typedef struct player_t player_t;
typedef struct display_settings_t display_settings_t;

typedef struct town_start_conditions_t {
    union {
        struct {
            u16 max_tower;
            u16 max_resources;
        };
        u16 win_conditions[2];
    };

    union {
        struct {
            u16 tower_height;
            u16 wall_height;
        };
        i16 hp[2];
    };

    union {
        struct {
            u16 quarry_level;
            u16 magic_level;
            u16 zoo_level;
        };
        u16 stats[3];
    };

    union {
        struct {
            u16 bricks_amount;
            u16 gems_amount;
            u16 beasts_amount;
        };
        u16 resources[3];
    };

    u16 mastery_lvl;
} town_start_conditions_t;

typedef enum HOUSE_NAME {
    HOUSE_TAVERN_HARMONDALE,
    HOUSE_TAVERN_ERATHIA,
    HOUSE_TAVERN_TULAREAN_FOREST,
    HOUSE_TAVERN_DEYJA,
    HOUSE_TAVERN_BRACADA_DESERT,
    HOUSE_TAVERN_CELESTE,
    HOUSE_TAVERN_PIT,
    HOUSE_TAVERN_EVENMORN_ISLAND,
    HOUSE_TAVERN_MOUNT_NIGHON,
    HOUSE_TAVERN_BARROW_DOWNS,
    HOUSE_TAVERN_TATALIA,
    HOUSE_TAVERN_AVLEE,
    HOUSE_TAVERN_STONE_CITY,
    HOUSE_TAVERN_COUNT,
} tavern_name_t;

typedef struct start_conditions_t {
    tavern_name_t name;
    town_start_conditions_t conditions;
    u8 _pad[6];
} start_conditions_t;

typedef enum { CARD_NONE, CARD_RED, CARD_BLUE, CARD_GREEN, CARD_COUNT } CARD_TYPE;

// TODO: Insert padding.
typedef struct card_data_t {
    const char *card_name;
    u8 card_id;

    union {
        struct {
            i8 brick_mod;
            i8 gem_mod;
            i8 recruit_mod;
            i8 mine_mod;
            i8 magic_mod;
            i8 dungeon_mod;
        };
        i8 self_mod[6]; // [brick, gem, recruit, mine, magic, dungeon]
    };

    union {
        struct {
            i8 enemy_brick_mod;
            i8 enemy_gem_mod;
            i8 enemy_recruit_mod;
            i8 enemy_mine_mod;
            i8 enemy_magic_mod;
            i8 enemy_dungeon_mod;
        };
        i8 enemy_mod[6]; // [brick, gem, recruit, mine, magic, dungeon]
    };

    union {
        struct {
            i8 tower;
            i8 wall;
        };
        i8 self_hp[2]; // [tower, wall]
    };

    union {
        struct {
            i8 enemy_tower;
            i8 enemy_wall;
        };
        i8 enemy_hp[2]; // [enemy_tower, enemy_wall]
    };

    union {
        struct {
            i8 enemy_damage;
            i8 self_damage;
        };
        i8 damage[2]; // [enemy_damage, self_damage]
    };

    // NOTE: Remove this and check based on card_id or put a b8 for inherent properties?
    bool additional_turn;

    u8 cost;

    // NOTE: Remove this and check based on card_id or put a b8 for inherent properties?
    bool cannot_be_discarded;
} card_data_t;

extern const card_data_t cards[];

struct card_t;
CARD_TYPE card_get_type(u8 card_id);

start_conditions_t card_get_start_conditions(tavern_name_t name);

/**
 * Removes the specified card from the deck and decrements the amount of cards the owner has in their hand. Frees
 * the memory associated with the card.
 */
void card_destroy_and_dec_total(pool_t *pool_allocator, struct player_t *player, i32 index);

/**
 * Only remove card without decrementing
 */
void card_destroy(pool_t *pool_allocator, card_t *card);

card_t *card_create(pool_t *pool);
card_t *card_create_id(pool_t *pool, u8 card_id);
card_t *card_create_type(pool_t *pool, CARD_TYPE type);

void card_get_new(card_t *cards[], i32 card_slot, display_settings_t *display_settings, pool_t *pool_allocator);

void cards_init(pool_t *pool_allocator, card_t *cards[], i64 seed);
void cards_reset(void);

card_data_t card_get_data(u8 card_id);

typedef void (*card_effect_pfn)(player_t *player, player_t *opponent);
/**
 * Retrieves the function pointer for the card, if applicable. The functions are implemented in 'card_pfn.cpp' and
 * are put into a static array table on compilation with codegen (card_pfn_table.cpp).
 */
card_effect_pfn card_get_function(player_t *player, player_t *opponent, u8 card_id);

extern card_effect_pfn card_function_table[256];

// Implemented in card_pfn.c and referenced by the generated dispatch table.
void card_motherlode(player_t *player, player_t *opponent);
void card_copy_mine(player_t *player, player_t *opponent);
void card_foundations(player_t *player, player_t *opponent);
void card_flood_water(player_t *player, player_t *opponent);
void card_barracks(player_t *player, player_t *opponent);
void card_switch_walls(player_t *player, player_t *opponent);
void card_copy_magic(player_t *player, player_t *opponent);
void card_baubles(player_t *player, player_t *opponent);
void card_lightning_shard(player_t *player, player_t *opponent);
void card_spizzer(player_t *player, player_t *opponent);
void card_corrosion_cloud(player_t *player, player_t *opponent);
void card_unicorn(player_t *player, player_t *opponent);
void card_elven_archers(player_t *player, player_t *opponent);

start_conditions_t card_get_random_conditions(void);

#ifdef __cplusplus
}
#endif
#endif
