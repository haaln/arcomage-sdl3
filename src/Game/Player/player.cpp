#include "Game/Player/player.h"
#include "Core/StdAfx.h"

#include "Game/Animation/animation.h"
#include "Game/Sound/sound.h"
#include "Game/game.h"
#include "Platform/sdl_platform.h"
#include "player_vfx.h"

#include <SDL3/SDL_render.h>

#include "string.h"
#include <assert.h>

static void player_deduct_resources(player_t *player, card_data_t card_data);

#define ZeroIfNegative(ent, attr)                                                                                      \
    if(ent->attr < 0) {                                                                                                \
        ent->attr = 0;                                                                                                 \
    }
#define ResetIfZero(ent, attr)                                                                                         \
    if(ent->attr < 1) {                                                                                                \
        ent->attr = 1;                                                                                                 \
    }

// TODO: IMPLEMENT
i32 player_destroy(arena_t *arena_allocator, player_t *player)
{
    // destroy deck
    // deck_destroy(&Player->Deck);
    // destroy player

    ASSERT(!"NOT IMPLEMENTED");
    return 0;
}

player_t player_create(const char *player_name, start_conditions_t *house, pool_t *pool_allocator)
{
    player_t result{};

    assert(strlen(player_name) < 16 && "Player name can not be longer than 16 characters");
    snprintf(result.name, 16, "%s", player_name);

    result.stats[2] = house->conditions.zoo_level;
    result.stats[1] = house->conditions.magic_level;
    result.stats[0] = house->conditions.quarry_level;
    result.resources[0] = house->conditions.bricks_amount;
    result.resources[1] = house->conditions.gems_amount;
    result.resources[2] = house->conditions.beasts_amount;
    result.hp[0] = house->conditions.tower_height;
    result.hp[1] = house->conditions.wall_height;

    result.seed = *(u32 *)result.name;

#if 1
    cards_init(pool_allocator, result.hand, result.seed);
    result.number_of_cards_in_hand = 6;
#else
    // cards belong to player not, pool.
#endif

    return result;
}

i32 player_init(pool_t *pool_allocator, player_t *player, const char *player_name, start_conditions_t *house)
{
    assert(strlen(player_name) < 16 && "Player name can not be longer than 16 characters");

    snprintf(player->name, 16, "%s", player_name);

    player->stats[2] = house->conditions.zoo_level;
    player->stats[1] = house->conditions.magic_level;
    player->stats[0] = house->conditions.quarry_level;
    player->resources[0] = house->conditions.bricks_amount;
    player->resources[1] = house->conditions.gems_amount;
    player->resources[2] = house->conditions.beasts_amount;
    player->hp[0] = house->conditions.tower_height;
    player->hp[1] = house->conditions.wall_height;

    player->seed = *(u32 *)player->name;

    cards_init(pool_allocator, player->hand, player->seed);
    player->number_of_cards_in_hand = MAX_CARDS_IN_HAND;
    return 0;
}

void player_give_resources_for_round(player_t *player)
{
    player->resources[0] += player->stats[0];
    player->resources[1] += player->stats[1];
    player->resources[2] += player->stats[2];
}

i32 set_player_name(player_t *player, char *name)
{
    return snprintf(player->name, 16, "%s", name);
}

static void apply_damage(player_t *player, i8 damage)
{
    if(damage == 0) return;

    if(((i8)player->hp[1] - damage) < 0) {
        i8 remainder = damage - player->hp[1];
        player->hp[1] = 0;
        player->hp[0] -= remainder;
    } else {
        player->hp[1] -= damage;
    }
}

static void check_and_reset_oob_attributes(player_t *player)
{
    for(i32 i = 0; i < 2; ++i) {
        ZeroIfNegative(player, resources[i]);
        ResetIfZero(player, stats[i]);
    }

    ZeroIfNegative(player, tower);
    ZeroIfNegative(player, wall);
}

// TODO: refactor
static void apply_change_in_stats_on_opponent(player_t *opponent, card_data_t card_data)
{
    opponent->resources[0] += card_data.enemy_brick_mod;
    opponent->resources[1] += card_data.enemy_gem_mod;
    opponent->resources[2] += card_data.enemy_recruit_mod;

    opponent->stats[0] += card_data.enemy_mine_mod;
    opponent->stats[1] += card_data.enemy_magic_mod;
    opponent->stats[2] += card_data.enemy_dungeon_mod;

    opponent->hp[1] += card_data.enemy_wall;
    opponent->hp[0] += card_data.enemy_tower;
}

static void apply_change_in_stats_on_self(player_t *player, card_data_t card_data)
{
    player->resources[0] += card_data.brick_mod;
    player->resources[1] += card_data.gem_mod;
    player->resources[2] += card_data.recruit_mod;

    player->stats[0] += card_data.self_mod[3];
    player->stats[1] += card_data.self_mod[4];
    player->stats[2] += card_data.self_mod[5];

    player->hp[1] += card_data.wall;
    player->hp[0] += card_data.tower;
}

// TODO: Refactor.
static void play_sound(card_data_t card_data)
{
    if(card_data.damage[0] > 0 || card_data.enemy_hp[0] < 0) sound_play_audio_file(TRACK_DMG, "damage.mp3");

    // resource up
    if(card_data.brick_mod > 0) sound_play_audio_file(TRACK_STATS, "bricks_up.mp3");
    if(card_data.gem_mod > 0) sound_play_audio_file(TRACK_STATS, "magic_up.mp3");
    if(card_data.recruit_mod > 0) sound_play_audio_file(TRACK_STATS, "recruit_up.mp3");
    // resource down
    if(card_data.brick_mod < 0) sound_play_audio_file(TRACK_RES, "bricks_down.mp3");
    if(card_data.gem_mod < 0) sound_play_audio_file(TRACK_RES, "magic_down.mp3");
    if(card_data.recruit_mod < 0) sound_play_audio_file(TRACK_RES, "recruit_down.mp3");

    // stat up
    if(card_data.mine_mod > 0) sound_play_audio_file(TRACK_RES, "bricks_up.mp3");
    if(card_data.magic_mod > 0) sound_play_audio_file(TRACK_RES, "magic_up.mp3");
    if(card_data.dungeon_mod > 0) sound_play_audio_file(TRACK_RES, "recruit_up.mp3");
    // stat down
    if(card_data.mine_mod < 0) sound_play_audio_file(TRACK_STATS, "bricks_down.mp3");
    if(card_data.magic_mod < 0) sound_play_audio_file(TRACK_STATS, "magic_down.mp3");
    if(card_data.dungeon_mod < 0) sound_play_audio_file(TRACK_STATS, "recruit_down.mp3");

    // enemy mod down
    if(card_data.enemy_mine_mod < 0) sound_play_audio_file(TRACK_STATS, "bricks_down.mp3");
    if(card_data.enemy_magic_mod < 0) sound_play_audio_file(TRACK_STATS, "magic_down.mp3");
    if(card_data.enemy_dungeon_mod < 0) sound_play_audio_file(TRACK_STATS, "recruit_down.mp3");

    // self up
    if(card_data.self_hp[0] > 0) sound_play_audio_file(TRACK_HP, "tower_up.mp3");
    if(card_data.self_hp[1] > 0) sound_play_audio_file(TRACK_HP, "wall_up.mp3");

    // self down
    if(card_data.self_damage < 0 || card_data.self_hp[0] < 0 || card_data.self_hp[1] < 0)
        sound_play_audio_file(TRACK_DMG, "damage.mp3");
}

void vfx_apply_card_effects(player_t *player, player_t *opponent, card_data_t card_data)
{
    apply_card_vfx_tbl(player, opponent, card_data);

    if(auto fn = card_get_function(player, opponent, card_data.card_id)) {
        fn(player, opponent);
    } else {
        play_sound(card_data);
    }
}

void player_play_card(player_t *player, player_t *opponent, const card_t card)
{
    card_data_t card_data = card_get_data(card.card_id);

    apply_damage(opponent, card_data.enemy_damage);
    apply_change_in_stats_on_self(player, card_data);
    apply_change_in_stats_on_opponent(opponent, card_data);

    player_deduct_resources(player, card_data);
    check_and_reset_oob_attributes(player);
    check_and_reset_oob_attributes(opponent);
#ifndef NDEBUG
    player->cards_played++;
#endif
}

void player_play_card(player_t *player, player_t *opponent, i32 card_slot)
{
    card_data_t card_data = card_get_data(player->hand[card_slot]->card_id);

    player_deduct_resources(player, card_data);
    check_and_reset_oob_attributes(player);
    check_and_reset_oob_attributes(opponent);
#ifndef NDEBUG
    player->cards_played++;
#endif
    LOG_DEBUG("%s applied card %s\n", player->name, card_data.card_name);
}

/**
 * Gets a new card and fills CardRenderData with values. The initial position of the card is on top of the deck,
 * not visible and not dimmed by default. also sets it to animating. Depending on the player (enemy or not) it sets
 * it to hidden
 */
void player_remove_and_draw_card(
    player_t *player,
    i32 card_slot,
    display_settings_t *display_settings,
    pool_t *pool_allocator)
{
    // card should be covered if enemy
    bool should_be_covered = strncmp(player->name, "Enemy", 5) == 0 ? true : false;

    player->hand[card_slot] = card_create(pool_allocator);
    LOG_DEBUG("%s has drawn the card %s\n", player->name, card_get_data(player->hand[card_slot]->card_id).card_name);

    f32 scale_x = f32(display_settings->width) / display_settings->logical_width;
    f32 scale_y = f32(display_settings->height) / display_settings->logical_height;
    // size set
    const f32 mult = 0.75F;
    const f32 bkg_w = 150.0F * mult;
    const f32 bkg_h = 240.0F * mult;
    const SDL_FRect bkg = {
        .x = 0.19F * display_settings->width,
        .y = 0.05F * display_settings->height,
        .w = bkg_w * scale_x,
        .h = bkg_h * scale_y,
    };

    player->hand[card_slot]->card_render = {
        .pos = bkg,
        .has_played = false,
        .is_dimmed = false,
        .is_discarded = false,
        .is_hidden = should_be_covered,
    };
}

bool player_can_afford_card(player_t *player, card_data_t card_data)
{
    CARD_TYPE type = card_get_type(card_data.card_id);
    switch(type) {
    case CARD_RED: return ((player->bricks - card_data.cost >= 0));
    case CARD_BLUE: return ((player->gems - card_data.cost >= 0));
    case CARD_GREEN: return ((player->recruits - card_data.cost >= 0));
    default: assert(!"Unreachable, CARD_TYPE cannot be CARD_NONE");
    }
    return false;
}

void player_seed(player_t *Player)
{
    Player->seed = time(NULL);
}

static void player_deduct_resources(player_t *player, card_data_t card_data)
{
    switch(card_get_type(card_data.card_id)) {
    case CARD_RED:
        if(card_data.cost < player->resources[0] && (player->resources[0] - card_data.cost >= 0)) {
            player->resources[0] -= card_data.cost;
        }
        break;
    case CARD_BLUE:
        if(card_data.cost < player->resources[1] && (player->resources[1] - card_data.cost >= 0)) {
            player->resources[1] -= card_data.cost;
        }
        break;
    case CARD_GREEN:
        if(card_data.cost < player->resources[2] && (player->resources[2] - card_data.cost >= 0)) {
            player->resources[2] -= card_data.cost;
        }
        break;
    default: raise(SIGTRAP);
    }
}

player_t *player_get_current_player(game_t *game)
{
    player_t *result = game->instance->player_turn ? &game->instance->player : &game->instance->enemy;
    assert(result);
    return result;
}

player_t *player_get_current_opponent(game_t *game)
{
    player_t *result = game->instance->player_turn ? &game->instance->enemy : &game->instance->player;
    assert(result);
    return result;
}
bool player_resolve_discard(player_t *player, card_t *card)
{
    if(!card_get_data(card->card_id).can_be_discarded) return false;

    // TODO: Discard mechanism.
    if(card_get_data(card->card_id).additional_turn) {
        player->play_one_more_time = true;
    } else {
        player->play_one_more_time = false;
    }
#ifndef NDEBUG
    player->cards_played++;
#endif

    card->card_render.is_discarded = true;
    card->card_render.is_dimmed = true;

    player->number_of_cards_played_this_round++;
    player->played_this_round = true;
    card->card_render.has_played = true;

    return true;
}

/**
 * Organizational things relating to playing a card. (e.g. play_again? has_played? cards_played++)
 */
bool player_resolve_play(player_t *player, card_t *card)
{

    if(card_get_data(card->card_id).additional_turn) {
        player->play_one_more_time = true;
    } else {
        player->play_one_more_time = false;
    }

    card->card_render.is_hidden = false;
    card->card_render.is_dimmed = false;

    player->number_of_cards_played_this_round++;
    player->played_this_round = true;
    card->card_render.has_played = true;

    return true;
}

/**
 * Returns false if round is not resolved and player can play again.
 */
bool player_resolve_round(player_t *player)
{
    if(player->play_one_more_time) {
        player->played_this_round = false;
        LOG_DEBUG("%s gets to play again\n", player->name);
        return false;
    }

    player->number_of_cards_played_this_round = 0;
#ifndef NDEBUG
    player->cards_played = 0;
    player->cards_discarded = 0;
#endif
    player->played_this_round = false;
    player->play_one_more_time = false;

    assert(player->number_of_cards_in_hand == MAX_CARDS_IN_HAND);

    return true;
}

#if !VFX_LOOKUP
/**
 * Apply card vfx and sfx.
 * TODO: apply sfx + fix bugs.
 * Debug code,
 * use LUT version instead (apply_card_vfx_and_sfx_tbl)
 */
static void apply_card_vfx_and_sfx(player_t *player, player_t *opponent, card_data_t card_data)
{
    particle_system_t *ps = get_particle_system();
    const display_settings_t display_settings = get_platform_context()->display_settings;
    const i32 w = display_settings.width;
    const i32 h = display_settings.height;
    f32 hp_box_text_y = 0.653F;
    const f32 hp[4][2]{
        // Player (tower, wall)
        { (f32)0.19 * w,  hp_box_text_y * h },
        { (f32)0.305 * w, hp_box_text_y * h },
        // Enemy
        { (f32)0.80 * w,  hp_box_text_y * h },
        { (f32)0.69 * w,  hp_box_text_y * h },
    };
    f32 const player_x = 0.015;
    f32 const enemy_x = 0.865;
    f32 const player_y_mine = 0.127 + 0.1;
    f32 const player_y_mag = 0.272 + 0.1;
    f32 const player_y_dung = 0.415 + 0.1;
    f32 const enemy_y_mine = player_y_mine;
    f32 const enemy_y_mag = player_y_mag;
    f32 const enemy_y_dung = player_y_dung;
    f32 const coords[6][2] = {
        // Player
        { player_x * w, player_y_mine * h },
        { player_x * w, player_y_mag * h  },
        { player_x * w, player_y_dung * h },
        // Enemy
        { enemy_x * w,  enemy_y_mine * h  },
        { enemy_x * w,  enemy_y_mag * h   },
        { enemy_x * w,  enemy_y_dung * h  },
    };
    // i16 const change_damage[2] = {
    //     card_data.self_damage,
    //     card_data.enemy_damage,
    // };
    bool const ai_turn = strcmp(player->name, "Enemy") == 0;
    player_t const *enemy = ai_turn ? player : opponent;
    player_t const *dealer = ai_turn ? opponent : player;

    // Resource change (mine, bricks, gems, magic, etc...)
    {
        i16 const change_res_gen[6] = {
            card_data.mine_mod,       card_data.magic_mod,       card_data.dungeon_mod,
            card_data.enemy_mine_mod, card_data.enemy_magic_mod, card_data.enemy_dungeon_mod,
        };
        i16 const change_res[6] = {
            card_data.brick_mod,       card_data.gem_mod,       card_data.recruit_mod,
            card_data.enemy_brick_mod, card_data.enemy_gem_mod, card_data.enemy_recruit_mod,
        };
        i32 offset = ai_turn ? 3 : 0;

        for(i32 i = 0; i < 3; i++) {
            // Dealer vfx
            if(change_res[i] != 0) {
                particle_t particle = {
                    .type = PARTICLE_MEDIUM_EXPLOSION,
                    .position = { .x = coords[offset + i][0], .y = coords[offset + i][1] },
                    .lifespan = 1.0F,
                    .color = change_res[i] > 0 ? true : false,
                };
                particle_spawn_explosion(ps, particle);
            }

            if(change_res_gen[i] != 0) {
                particle_t particle = {
                    .type = PARTICLE_MEDIUM_EXPLOSION,
                    .position = { .x = coords[offset + i][0], .y = coords[offset + i][1] },
                    .lifespan = 1.0F,
                    .color = change_res_gen[i] > 0 ? true : false,
                };
                particle_spawn_explosion(ps, particle);
            }

            // Opponent vfx
            if(change_res[i + 3] != 0) {
                i32 opponent_offset = offset == 3 ? 0 : 3;
                particle_t particle = {
                    .type = PARTICLE_MEDIUM_EXPLOSION,
                    .position = { .x = coords[opponent_offset + i][0], .y = coords[opponent_offset + i][1] },
                    .lifespan = 1.0F,
                    .color = change_res[i + 3] > 0 ? true : false,
                };
                particle_spawn_explosion(ps, particle);
            }

            if(change_res_gen[i + 3] != 0) {
                i32 opponent_offset = offset == 3 ? 0 : 3;
                particle_t particle = {
                    .type = PARTICLE_MEDIUM_EXPLOSION,
                    .position = { .x = coords[opponent_offset + i][0], .y = coords[opponent_offset + i][1] },
                    .lifespan = 1.0F,
                    .color = change_res_gen[i + 3] > 0 ? true : false,
                };
                particle_spawn_explosion(ps, particle);
            }
        }
    }

    // tower/wall up
    // {
    //     static const i8 hp_change[2][2] = {
    //         { card_data.self_hp[0],  card_data.self_hp[1]  },
    //         { card_data.enemy_hp[0], card_data.enemy_hp[0] },
    //     };
    //     for(i32 j = 0; j < 2; j++) {
    //         for(i32 i = 0; i < 2; i++) {
    //             if(hp_change[j][i] > 0) {
    //                 particle_t particle = {
    //                     .type = PARTICLE_MEDIUM_EXPLOSION,
    //                     .position = { .x = coords[opponent_offset + i][0], .y = coords[opponent_offset + i][1] },
    //                     .lifespan = 1.0F,
    //                     .color = change_res_gen[i + 3] > 0 ? true : false,
    //                 };
    //                 particle_spawn_explosion(ps, particle);
    //             }
    //         }
    //     }
    // }

    // card dmg vfx
    if(card_data.enemy_damage != 0 || 0 != card_data.self_damage) {
        i16 damage = card_data.enemy_damage;
        i32 offset = ai_turn ? 0 : 2;

        // damage (on opponent)
        if((enemy->hp[1] - damage) < 0) {
            // tower + wall
            particle_t particle = {
                .type = PARTICLE_MEDIUM_EXPLOSION,
                .position = { .x = hp[offset][0], .y = hp[offset][1] },
                .lifespan = 1.0F,
                .color = 0,
            };
            particle_t particle2 = {
                .type = PARTICLE_MEDIUM_EXPLOSION,
                .position = { .x = hp[offset + 1][0], .y = hp[offset + 1][1] },
                .lifespan = 1.0F,
                .color = 0,
            };
            particle_spawn_explosion(ps, particle);
            particle_spawn_explosion(ps, particle2);
        } else {
            // only wall
            particle_t particle = {
                .type = PARTICLE_MEDIUM_EXPLOSION,
                .position = { .x = hp[offset + 1][0], .y = hp[offset + 1][1] },
                .lifespan = 1.0F,
                .color = 0,
            };
            particle_spawn_explosion(ps, particle);
        }

        // self damage (on dealer)
        if(dealer->hp[1] - card_data.self_damage < 0 && card_data.self_damage != 0) {
            i32 self_offset = ai_turn ? 2 : 0;
            // tower + wall
            particle_t particle = {
                .type = PARTICLE_MEDIUM_EXPLOSION,
                .position = { .x = hp[self_offset][0], .y = hp[self_offset][1] },
                .lifespan = 1.0F,
                .color = 0,
            };
            particle_t particle2 = {
                .type = PARTICLE_MEDIUM_EXPLOSION,
                .position = { .x = hp[self_offset + 1][0], .y = hp[self_offset + 1][1] },
                .lifespan = 1.0F,
                .color = 0,
            };
            particle_spawn_explosion(ps, particle);
            particle_spawn_explosion(ps, particle2);
        } else {
            i32 self_offset = ai_turn ? 2 : 0;
            // only wall
            particle_t particle = {
                .type = PARTICLE_MEDIUM_EXPLOSION,
                .position = { .x = hp[self_offset][0], .y = hp[self_offset][1] },
                .lifespan = 1.0F,
                .color = 0,
            };
            particle_spawn_explosion(ps, particle);
        }
    };

    // TODO:
    // vfx switch walls
    {
        if(card_data.card_id == 34) {
            if(player->hp[1] > opponent->hp[1]) {
                // add red vfx to player
            } else {
                // add green vfx to player
            }
        }
    }

    // tower increase
    {
        i16 const change_hp[2][2] = {
            { card_data.tower,       card_data.wall       },
            { card_data.enemy_tower, card_data.enemy_wall },
        };
        if(card_data.tower != 0 || card_data.enemy_tower != 0 || card_data.wall != 0 || card_data.enemy_wall != 0) {

            // Check the dealers hp_change and then check the opponents's change
            for(i32 i = 0; i < 2; i++) {
                i32 offset;
                if(i == 0 && ai_turn) {
                    offset = 2;
                } else if(i == 1 && !ai_turn) {
                    offset = 2;
                } else {
                    offset = 0;
                }

                // tower
                if(change_hp[i][0] != 0) {
                    particle_t particle = {
                        .type = PARTICLE_MEDIUM_EXPLOSION,
                        .position = { .x = hp[offset][0], .y = hp[offset][1] },
                        .lifespan = 1.0F,
                        .color = change_hp[i][0] > 0 ? true : false,
                    };
                    particle_spawn_explosion(ps, particle);
                }

                // wall
                if(change_hp[i][1] != 0) {
                    particle_t particle = {
                        .type = PARTICLE_MEDIUM_EXPLOSION,
                        .position = { .x = hp[offset + 1][0], .y = hp[offset + 1][1] },
                        .lifespan = 1.0F,
                        .color = change_hp[i][1] > 0 ? true : false,
                    };
                    particle_spawn_explosion(ps, particle);
                }
            }
        }
    }
}
#endif
