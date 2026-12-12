#include "cards.h"
#include "Game/Player/player.h"
#include "Game/Sound/sound.h"
#include "Game/game.h"

#include "Core/StdAfx.h"
#include "Platform/sdl_platform.h"

#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>

#include <assert.h>
#include <stdlib.h>
#include <time.h>


// TODO: load this from JSON?
const static start_conditions_t start_conditions[HOUSE_TAVERN_COUNT] = {
    { HOUSE_TAVERN_HARMONDALE,      { { { 30, 100 } }, { { 15, 5 } }, { { 2, 2, 2 } }, { { 10, 10, 10 } }, 0 }   },
    { HOUSE_TAVERN_ERATHIA,         { { { 50, 150 } }, { { 20, 5 } }, { { 2, 2, 2 } }, { { 5, 5, 5 } }, 1 }      },
    { HOUSE_TAVERN_TULAREAN_FOREST, { { { 50, 150 } }, { { 20, 5 } }, { { 2, 2, 2 } }, { { 5, 5, 5 } }, 2 }      },
    { HOUSE_TAVERN_DEYJA,           { { { 75, 200 } }, { { 25, 10 } }, { { 3, 3, 3 } }, { { 5, 5, 5 } }, 2 }     },
    { HOUSE_TAVERN_BRACADA_DESERT,  { { { 75, 200 } }, { { 20, 10 } }, { { 3, 3, 3 } }, { { 5, 5, 5 } }, 1 }     },
    { HOUSE_TAVERN_CELESTE,         { { { 100, 300 } }, { { 30, 15 } }, { { 4, 4, 4 } }, { { 10, 10, 10 } }, 1 } },
    { HOUSE_TAVERN_PIT,             { { { 100, 300 } }, { { 30, 15 } }, { { 4, 4, 4 } }, { { 10, 10, 10 } }, 2 } },
    { HOUSE_TAVERN_EVENMORN_ISLAND, { { { 150, 400 } }, { { 20, 10 } }, { { 5, 5, 5 } }, { { 25, 25, 25 } }, 0 } },
    { HOUSE_TAVERN_MOUNT_NIGHON,    { { { 200, 500 } }, { { 20, 10 } }, { { 1, 1, 1 } }, { { 15, 15, 15 } }, 2 } },
    { HOUSE_TAVERN_BARROW_DOWNS,    { { { 100, 300 } }, { { 20, 50 } }, { { 1, 1, 5 } }, { { 5, 5, 25 } }, 0 }   },
    { HOUSE_TAVERN_TATALIA,         { { { 125, 350 } }, { { 10, 20 } }, { { 3, 1, 2 } }, { { 15, 5, 10 } }, 2 }  },
    { HOUSE_TAVERN_AVLEE,           { { { 125, 350 } }, { { 10, 20 } }, { { 3, 1, 2 } }, { { 15, 5, 10 } }, 1 }  },
    { HOUSE_TAVERN_STONE_CITY,      { { { 100, 300 } }, { { 50, 50 } }, { { 5, 3, 5 } }, { { 20, 10, 20 } }, 0 } }
};

start_conditions_t card_get_random_conditions(void)
{
    i32 house_number = rand() % HOUSE_TAVERN_COUNT;

    LOG_DEBUG("Getting random start conditions\n");
#ifndef NDEBUG
    start_conditions_t Result = start_conditions[house_number];
    assert(Result.conditions.beasts_amount < 1000 && "Invalid start_condition input");
    assert(Result.conditions.bricks_amount < 1000 && "Invalid start_condition input");
    assert(Result.conditions.gems_amount < 1000 && "Invalid start_condition input");
    assert(Result.conditions.zoo_level < 1000 && "Invalid start_condition input");
    assert(Result.conditions.magic_level < 1000 && "Invalid start_condition input");
    assert(Result.conditions.quarry_level < 1000 && "Invalid start_condition input");
    return Result;
#else
    return start_conditions[house_number];
#endif
}

card_effect_pfn card_get_function(player_t *player, player_t *opponent, u8 card_id)
{
    return card_function_table[card_id];
}

void card_destroy(pool_t *Pool, card_t *Card)
{
    Card->card_render = (card_render_t){0};
    pool_free(Pool, Card);
}

void card_destroy_and_dec_total(pool_t *pool_allocator, player_t *player, i32 index)
{
    pool_free(pool_allocator, player->hand[index]);
    player->number_of_cards_in_hand--;
}

// TODO: move somewher else or #include "render.h"
extern void card_init_render_data(card_t *cards[], i32 card_slot);
void cards_init(pool_t *pool_allocator, card_t *cards[], i64 seed)
{
    srand((unsigned)seed);

    for(u16 card_slot = 0; card_slot < MAX_CARDS_IN_HAND; card_slot++) {
        cards[card_slot] = card_create(pool_allocator);
        card_init_render_data(cards, card_slot);
    }
}

static u32 card_instance_id = 1;

void cards_reset(void)
{
    card_instance_id = 1;
}

card_t *card_create(pool_t *pool_allocator)
{
    i16 lower_bound = 1;
    i16 upper_bound = MAX_CARDS;

    i16 card_number = rand() % (upper_bound - lower_bound + 1) + lower_bound;

    card_t *result = (card_t *)pool_alloc(pool_allocator);

    if(!result) {
        LOG_CRITICAL("%s(%d): Could not allocate memory for card!\n ", __FILE__, __LINE__);
        assert(0);
        return NULL;
    }

    result->card_render.state = CARD_POS_DECK;
    result->card_render = (card_render_t){0};
    // result->card_data = cards[card_number];
    result->card_id = card_number;
    result->card_instance_id = card_instance_id++;

    return result;
}

card_t *card_create_id(pool_t *pool_allocator, u8 card_id)
{
    card_t *mem = (card_t *)pool_alloc(pool_allocator);

    if(!mem) {
        LOG_CRITICAL("%s(%d): Could not allocate memory for card!\n ", __FILE__, __LINE__);
        assert(0);
        return NULL;
    }

    mem->card_render = (card_render_t){0};
    // mem->card_data = cards[card_id];
    mem->card_id = card_id;
    return mem;
}

/**
 * NOTE: the cards must be ordered and sorted by type for this function to work properly
 */
card_t *card_create_type(pool_t *pool_allocator, CARD_TYPE type)
{
    i16 lower_bound = 1;
    i16 upper_bound = MAX_CARDS;
    i16 card_number = rand() % (upper_bound - lower_bound + 1) + lower_bound;
    switch(type) {
    case CARD_RED:
        upper_bound = 35;
        card_number = rand() % (upper_bound - lower_bound + 1) + lower_bound;
        break;
    case CARD_BLUE:
        lower_bound = 35;
        upper_bound = 69;
        card_number = rand() % (upper_bound - lower_bound + 1) + lower_bound;
        break;
    case CARD_GREEN:
        lower_bound = 69;
        upper_bound = 102;
        card_number = rand() % (upper_bound - lower_bound + 1) + lower_bound;
        break;
    default: assert(0 && "UNHANDLED CARD TYPE");
    }

    card_t *mem = (card_t *)pool_alloc(pool_allocator);

    if(!mem) {
        LOG_CRITICAL("%s(%d): Could not allocate memory for card!\n ", __FILE__, __LINE__);
        assert(0);
        return NULL;
    }

    mem->card_render = (card_render_t){0};
    // mem->card_data = cards[card_number];
    mem->card_id = card_number;
    return mem;
}

card_data_t card_get_data_by_id(u8 id)
{
    return cards[id];
}

card_data_t card_get_data(u8 card_id)
{
    return cards[card_id];
}

/**
 * Largely obsolete and redundant.
 * TODO: Needs cleaning up.
 */
void card_get_new(card_t *cards[], i32 card_slot, display_settings_t *display_settings, pool_t *pool_allocator)
{
    bool should_be_covered = true; // card should be covered if enemy
    card_t *card = card_create(pool_allocator);
    cards[card_slot] = card;

    // SDL_Texture *cardback = assets_get_texture("cardback.webp")->texture;

    card->card_render.state = CARD_POS_DECK;
    // size set
    const f32 mult = 0.75F;
    const f32 bkg_w = 150.0F * mult;
    const f32 bkg_h = 240.0F * mult;
    f32 scale_x = (f32)display_settings->width / display_settings->logical_width;
    f32 scale_y = (f32)display_settings->height / display_settings->logical_height;

    // place the card at the deck position
    cards[card_slot]->card_render = (card_render_t){
        .pos = {
            .x = 0.19F * display_settings->width,
            .y = 0.05F * display_settings->height,
            .w = bkg_w * scale_x,
            .h = bkg_h * scale_y,
        },
        // .bkg_tex = bkg_tex,
        // .cardback = cardback,
        .card_slot = (u8)card_slot,
        .has_played = false,
        .is_dimmed = false,
        .is_discarded = false,
        .is_hidden = should_be_covered,
    };
}

start_conditions_t card_get_start_conditions(tavern_name_t name)
{
    return start_conditions[name];
}

CARD_TYPE card_get_type(u8 card_id)
{
    CARD_TYPE result = CARD_NONE;

    // NOTE: Hardcoded
    if(card_id < 35) {
        result = CARD_RED;
    } else if(card_id < 69 && card_id >= 35) {
        result = CARD_BLUE;
    } else {
        result = CARD_GREEN;
    }
    assert(result != 0 && "Card can not be CARD_NONE");
    return result;
}
