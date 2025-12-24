#include "animation.h"
#include "Core/ASSERT.h"
#include "Core/StdAfx.h"
#include "Core/vec.h"
#include "Game/Event/event_queue.h"
#include "Game/game.h"

#include <SDL3/SDL_rect.h>
#include <math.h>

#if SPEED_ANIMATION
constexpr f32 divisor = 25.0F;
#endif

static float ease(ANIM_EASING type, float dt);
static void animation_next_phase(card_t *card);
static void animation_add_phase(card_t *card, anim_phase_t phase);
static void animation_apply_channel(card_t *card, u8 channel, animation_t *animation, f32 dt);
static vec2_t card_get_aabb_deck();
// static vec2_t card_get_slot_aabb_played(i32 cards_played);
static vec2_t card_get_slot_aabb_dest(i32 card_slot);

void animation_add(card_t *card, animation_t animation)
{
    // ASSERT(card->card_render.queue_size < MAX_ANIMATIONS_IN_QUEUE);
    //
    // card->card_render.queue_size++;
    //
    // card->card_render.queue[card->card_render.current_idx] = animation;
}

void animation_start(card_t *card)
{
    // u8 index = card->card_render.current_idx;
    // card->card_render.queue[index].active = true;
}

void animation_stop(card_t *card)
{
    // u8 index = card->card_render.current_idx;
    // card->card_render.queue[index].active = false;
}

void animation_reset(card_t *card)
{
    for(i32 i = 0; i < MAX_ANIM_CHANNELS; ++i) {
        card->card_render.phase->animation.channel[i].elapsed = 0.0F;
    }
}

void animation_remove(card_t *card)
{
}

void animation_phase_remove(card_t *card)
{
    memset(&card->card_render.phase[MAX_ANIMATIONS_PHASES], 0, sizeof(anim_phase_t) * MAX_ANIMATIONS_PHASES);

    if(card->card_render.queue_size > 1) {
        card->card_render.current_idx++;
    }

    card->card_render.queue_size--;

    ASSERT(card->card_render.queue_size >= 0 && "Animation queue cannot be negative.");
}

static void animation_next_phase(card_t *card)
{
    u8 i = card->card_render.current_idx;
    anim_phase_t *phase = &card->card_render.phase[i];

    memset(phase, 0, sizeof(anim_phase_t));

    if(card->card_render.queue_size > 1) {
        card->card_render.current_idx++;
    } else {
        card->card_render.current_idx = 0;
    }

    card->card_render.queue_size--;
    ASSERT(card->card_render.queue_size >= 0 && "Queue size cannot be negative");
}

static f32 clamp01(const f32 value)
{
    if(value >= 1.0F) return 1.0F;

    if(value <= 0.0F) return 0.0F;

    return value;
}

bool animation_is_active(card_t *card)
{
    return (card->card_render.queue_size > 0);
}

static void animation_apply_channel(card_t *card, u8 channel, animation_t *animation, f32 dt)
{
    switch(channel) {
    case ANIM_CHANNEL_POSITION: {
        f32 t = animation->elapsed / animation->duration;
        t = clamp01(t);
        float time = ease(animation->type, t);
        auto *bkg = &card->card_render.pos;
        bkg->x = animation->vec2_start.x + (animation->vec2_end.x - animation->vec2_start.x) * time;
        bkg->y = animation->vec2_start.y + (animation->vec2_end.y - animation->vec2_start.y) * time;
        break;
    }
    default: ASSERT(!"UNREACHABLE"); break;
    }
}

void animation_update(card_t *card, float dt)
{
    if(card->card_render.queue_size == 0) return;

    u8 i = card->card_render.current_idx;
    anim_phase_t *phase = &card->card_render.phase[i];
    ANIM_PHASE_TYPE phase_type = phase->type;

    switch(phase_type) {
    case ANIM_PHASE_ANIMATION: {
        bool done = true;
        for(u32 i = 0; i < MAX_ANIM_CHANNELS; ++i) {

            if(!(phase->animation.mask & (1 << i))) continue;

            animation_t *animation = &phase->animation.channel[i];

            animation->elapsed += dt;

            animation_apply_channel(card, (ANIM_CHANNEL_FLAGS)(1 << i), animation, dt);

            if(animation->elapsed <= animation->lifetime) {
                done = false;
            }
        }

        if(done) {
            animation_next_phase(card);
        }

        break;
    } // !ANIM_PHASE
    case ANIM_PHASE_LOGIC: {
        event_t logic_event = {
                .type = phase->logic.type,
                .CARD = {
                         .id = phase->logic.card_id,
                         .slot = phase->logic.card_slot,
                         }
        };
        event_push(logic_event);

        animation_next_phase(card);

        break;
    } // !LOGIC_PHASE
    case ANIM_PHASE_EVENT: {
        event_t event_event = {
                .type = phase->logic.type,
                .CARD = {
                         .id = phase->logic.card_id,
                         .slot = phase->logic.card_slot,
                         },
        };
        event_push(event_event);

        animation_next_phase(card);

        break;
    }
    default: ASSERT(!"UNREACHABLE"); break;
    }
}

static float ease(ANIM_EASING type, float dt)
{
    switch(type) {
    case ANIM_EASING_LINEAR: return dt;
    case ANIM_EASING_QUAD: return dt * dt;
    case ANIM_EASING_SMOOTH: return dt < 0.5 ? 2 * dt * dt : 1 - pow(-2 * dt + 2, 2) / 2;
    case ANIM_EASING_ACC: return dt * dt;
    case ANIM_EASING_DEC: return 1 - (1 - dt) * (1 - dt);
    default: ASSERT(!"UNREACHABLE");
    }
    return 1.0F;
}

// Helpers
#define CARD_HAND_Y_RATIO 0.69F
#define TARGET_X_RATIO    0.19
#define TARGET_Y_RATIO    0.05F
#define PADDING           20.0F
#define REF_WIDTH         800.0F
#define REF_HEIGHT        600.0F

vec2_t animation_get_center_position_dest(card_render_t *card_render)
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;

    f32 padding = 0.10F * display_settings->height;
    float x_coord_target = (display_settings->width - card_render->pos.w) / 2; //  middle
    f32 y_coord_target = 0.60F * display_settings->height - f32((card_render->pos.h) - padding);

    vec2_t result = {
        .x = x_coord_target,
        .y = y_coord_target,
    };

    return result;
}

vec2_t animation_get_top_position_dest(card_render_t *card_render, i32 number_of_cards_played_this_round)
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;
    float card_w = card_render->pos.w;
    float card_h = card_render->pos.h;

    vec2_t result{};

    // loop back card placement on next row if chaining cards
    if(number_of_cards_played_this_round < 3) {
        result.x =
            (TARGET_X_RATIO * display_settings->width) + (PADDING + card_w) * (number_of_cards_played_this_round + 1);
        result.y = TARGET_Y_RATIO * display_settings->height;
    } else {
        result.x =
            (TARGET_X_RATIO * display_settings->width) + (PADDING + card_w) * (number_of_cards_played_this_round - 2);
        result.y = (TARGET_Y_RATIO * display_settings->height) + (PADDING + card_h);
    }

    return result;
}

static void animation_add_phase(card_t *card, anim_phase_t phase)
{
    card->card_render.phase[card->card_render.queue_size] = phase;
    card->card_render.queue_size += 1;
}

void animation_build_play_card_sequence(player_t *player, card_t *card)
{
    card_render_t *card_render = &card->card_render;

    // lerp to mid
    {
        u8 anim_mask = ANIM_CHANNEL_POSITION;
        animation_t mid_animation = {
            .vec2_start = { .x = card_render->pos.x, .y = card_render->pos.y },
            .vec2_end = animation_get_center_position_dest(card_render),
#if SPEED_ANIMATION
            .elapsed = 0.0F,
            .duration = 0.3F / divisor,
            .lifetime = 0.4F / divisor,
#else
            .elapsed = 0.0F,
            .duration = 0.3F,
            .lifetime = 0.3F,
#endif
            .type = ANIM_EASING_LINEAR,
        };

        anim_phase_t animation_phase = {
            .animation = {
                .channel = mid_animation,
                .mask = anim_mask,
            },
            .type = ANIM_PHASE_ANIMATION,
        };

        animation_add_phase(card, animation_phase);
    }

    // fire logic
    {
        anim_phase_t logic_phase = {
            .logic = {
                .type = GAME_CARD_APPLY,
                .card_slot = card_render->card_slot,
                .card_id = card->card_id,
            },
            .type = ANIM_PHASE_LOGIC,
        };

        animation_add_phase(card, logic_phase);
    }

    // idle animation
    {
        b8 anim_mask = ANIM_CHANNEL_POSITION;
        animation_t idle_animation = {
            .vec2_start = animation_get_center_position_dest(card_render),
            .vec2_end = animation_get_center_position_dest(card_render),
#if SPEED_ANIMATION
            .elapsed = 0.0F,
            .duration = 0.2F / divisor,
            .lifetime = 0.0F / divisor,
#else
            .elapsed = 1.0F,
            .duration = 0.6F,
            .lifetime = 1.3F,
#endif
            .type = ANIM_EASING_LINEAR,
        };

        anim_phase_t idle_phase = {
            .animation = {
                .channel = idle_animation,
                .mask = anim_mask,
            },
            .type = ANIM_PHASE_ANIMATION,
        };

        animation_add_phase(card, idle_phase);
    }

    // lerp to top
    {
        b8 anim_mask = ANIM_CHANNEL_POSITION;
        animation_t top_animation = {
            .vec2_start = animation_get_center_position_dest(card_render),
            .vec2_end = animation_get_top_position_dest(card_render, player->number_of_cards_played_this_round - 1),
#if SPEED_ANIMATION
            .elapsed = 0.0F,
            .duration = 0.3F / divisor,
            .lifetime = 0.5F / divisor,
#else
            .elapsed = 0.0F,
            .duration = 0.3F,
            .lifetime = 0.5F,
#endif
            .type = ANIM_EASING_LINEAR,
        };

        anim_phase_t animation_phase = {
            .animation = {
                .channel = top_animation,
                .mask = anim_mask,
            },
            .type = ANIM_PHASE_ANIMATION,
        };

        animation_add_phase(card, animation_phase);
    }

    // send event
    {
        anim_phase_t event_phase = {
            .logic = {
                .type = GAME_CARD_PLAY_COMPLETE,
                .card_slot = card_render->card_slot,
                .card_id = card->card_id,
            },
            .type = ANIM_PHASE_EVENT,
        };

        animation_add_phase(card, event_phase);
    }
}

void animation_build_draw_card_sequence(card_t *card, u8 slot)
{
    // card_render_t *card_render = &card->card_render;

    // draw card animation phase
    {
        u8 flags = ANIM_CHANNEL_POSITION;

        animation_t draw_anim = {
            .vec2_start = card_get_aabb_deck(),
            .vec2_end = card_get_slot_aabb_dest(slot),
#if SPEED_ANIMATION
            .elapsed = 0.0F,
            .duration = 0.5F / divisor,
            .lifetime = 0.6F / divisor,
#else
            .elapsed = 0.0F,
            .duration = 0.3F,
            .lifetime = 0.25F,
#endif
            .type = ANIM_EASING_LINEAR,
        };
        anim_phase_t phase
        {
            .animation = {
                .channel = draw_anim,
                .mask = flags,
            },
              .type = ANIM_PHASE_ANIMATION,
        };
        animation_add_phase(card, phase);
    }

    // draw card event phase
    {
        anim_phase_t event_phase
        {
            .event = {
                .type = GAME_CARD_DRAW_COMPLETE,
                .card_slot = slot,
                .card_id = card->card_id,
            },
              .type = ANIM_PHASE_EVENT,
        };
        animation_add_phase(card, event_phase);
    }
}

void animation_build_discard_card_sequence(player_t *player, card_t *card)
{
    // top anim
    {
        u8 flag = ANIM_CHANNEL_POSITION;
        animation_t top_animation = {
            .vec2_start = { .x = card->card_render.pos.x, .y = card->card_render.pos.y },
            .vec2_end =
                animation_get_top_position_dest(&card->card_render, player->number_of_cards_played_this_round - 1),
#if SPEED_ANIMATION
            .elapsed = 0.0F,
            .duration = 0.5F / divisor,
            .lifetime = 0.6F / divisor,
#else
            .elapsed = 0.0F,
            .duration = 0.5F,
            .lifetime = 0.6F,
#endif
            .type = ANIM_EASING_LINEAR,
        };
        anim_phase_t top_phase ={
      .animation = {
        .channel = top_animation,
        .mask = flag,
      },
      .type = ANIM_PHASE_ANIMATION,
    };

        animation_add_phase(card, top_phase);
    }

    // event phase
    {
        anim_phase_t event_phase = {
            .event = { .type = GAME_CARD_DISCARD_COMPLETE,
            .card_slot = card->card_render.card_slot,
            .card_id = card->card_id,
            },
            .type = ANIM_PHASE_EVENT,
        };

        animation_add_phase(card, event_phase);
    }
}

void animation_build_draw_card_sequence(card_t *card)
{
    // SDL_FPoint p1 = card_get_aabb_deck();
    //      SDL_FPoint p2 = card_get_slot_aabb_dest(card_slot);
}

void animation_build_shuffle_cards_into_deck_sequence(card_t *last_played_cards[])
{
    for(i32 slot = 0; slot < MAX_CARDS_IN_HAND; ++slot) {
        card_t *card = last_played_cards[slot];

        if(!card) return; // last_played_cards should not have gaps.

        card_render_t *card_render = &card->card_render;

        // shuffle animation phase
        {
            u8 flags = ANIM_CHANNEL_POSITION;
            animation_t animation = {
                .vec2_start = { .x = card_render->pos.x, .y = card_render->pos.y },
                .vec2_end = card_get_aabb_deck(),
#if SPEED_ANIMATION
                .elapsed = 0.0F,
                .duration = 0.4F / divisor,
                .lifetime = 0.22F / divisor,
#else
                .elapsed = 0.0F,
                .duration = 0.4F,
                .lifetime = 0.22F,
#endif
                .type = ANIM_EASING_LINEAR,
            };
            anim_phase_t shuffle_phase = {
              .animation = {
                .channel = animation,
                .mask = flags,
              },
              .type = ANIM_PHASE_ANIMATION,
            };
            animation_add_phase(card, shuffle_phase);
        }

        //
        {
            anim_phase_t event_phase = {
            .event = {
              .type = GAME_CARD_SHUFFLE,
              .card_slot = (u8)slot,
              .card_id = card->card_id,
            },
            .type = ANIM_PHASE_EVENT,
          };
            animation_add_phase(card, event_phase);
        }
    }
}

/**
 * Gets the aabb of the deck where shuffled cards go
 */
static vec2_t card_get_aabb_deck()
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;
    // constexpr f32 mult = 0.75F;
    // constexpr f32 bkg_w = 150.0F * mult;
    constexpr f32 deck_y_ratio = 0.05;
    vec2_t result{};

#if 0
    constexpr f32 deck_x_ratio = 0.22;
    f32 xcoord_mid = display_settings->width * deck_x_ratio;
    result.x = xcoord_mid - (f32)(bkg_w / 2);
#else
    constexpr f32 deck_x_ratio = 0.19;
    f32 xcoord_topleft = display_settings->width * deck_x_ratio;
    result.x = xcoord_topleft;
#endif

    result.y = display_settings->height * deck_y_ratio;

    return result;
}

/**
 * Gets the aabb of the card meant to be in played cards near the deck
 */
// static vec2_t card_get_slot_aabb_played(i32 cards_played)
// {
//     display_settings_t *display_settings = &get_platform_context()->display_settings;
//     constexpr f32 mult = 0.75F;
//     constexpr f32 bkg_w = 150.0F * mult;
//     constexpr f32 deck_y_ratio = 0.05;
//     vec2_t result{};
//
//     f32 space_per_c = (f32)(display_settings->width) / (f32)MAX_CARDS_IN_HAND;
//     f32 xcoord_mid = space_per_c * ((f32)cards_played + 2);
//     // const f32 PADDING = 20.0F;
//
//     result.x = xcoord_mid - (f32)(bkg_w / 2) + bkg_w / 2 + PADDING / 2;
//     result.y = display_settings->height * deck_y_ratio;
//
//     return result;
// }

/**
 * Gets the aabb of the card meant to be in card_slot (in the hand)
 */
static vec2_t card_get_slot_aabb_dest(i32 card_slot)
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;
    constexpr f32 mult = 0.75F;
    constexpr f32 bkg_w = 150.0F * mult;
    // const f32 PADDING = 20.0F;
    vec2_t result{};
    // const f32 CARD_HAND_Y_RATIO = 0.69F;

    float space_per_c = (f32)(display_settings->width) / (f32)MAX_CARDS_IN_HAND;
    f32 xcoord_mid = (f32)space_per_c * (f32)card_slot;
    result.x = xcoord_mid - (f32)(bkg_w / 2) + bkg_w / 2 + PADDING / 2;
    result.y = display_settings->height * CARD_HAND_Y_RATIO;

    return result;
}
