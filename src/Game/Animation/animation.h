#ifndef ANIMATIONS_H
#define ANIMATIONS_H

#include "Core/types.h"
#include "Core/vec.h"
#include "Game/Event/event_queue.h"
#include <SDL3/SDL_rect.h>

struct player_t;
struct card_render_t;
struct card_t;

#define MAX_ANIMATIONS 32

#define MAX_ANIM_CHANNELS 1
typedef enum ANIM_CHANNEL_FLAGS : u8 {
    ANIM_CHANNEL_POSITION = 0x1,
    ANIM_CHANNEL_SCALE = 0x2,
    ANIM_CHANNEL_ROTATION = 0x4,
    ANIM_CHANNEL_ALPHA = 0x8,
    ANIM_CHANNEL_COLOR = 0x10,
    ANIM_CHANNEL_BRIGHTNESS = 0x20,
    ANIM_CHANNEL_UNUSED = 0x40,
    ANIM_CHANNEL_UNUSED2 = 0x80,
} ANIM_CHANNEL_FLAGS;

// typedef enum ANIM_CHANNEL_INDEX {
//     CHANNEL_POSITION = 0,
//     CHANNEL_SCALE,
//     CHANNEL_ROTATION,
//     CHANNEL_ALPHA,
//     CHANNEL_COLOR,
//     CHANNEL_BRIGHTNESS,
//     CHANNEL_UNUSED,
//     CHANNEL_UNUSED2,
//     CHANNEL_COUNT
// } ANIM_CHANNEL_INDEX;
// using ANIM_CHANNEL_MASK = u8;

typedef enum ANIM_EASING : u8 {
    ANIM_EASING_LINEAR,
    ANIM_EASING_QUAD,
    ANIM_EASING_SMOOTH,
    ANIM_EASING_ACC,
    ANIM_EASING_DEC,
    ANIM_EASING_COUNT,
} ANIM_EASING;

typedef struct animation_t {
    union {
        struct {
            u32 rgba32_start;
            u32 rgba32_end;
        };

        struct {
            f32 f_start;
            f32 f_end;
        };

        struct {
            vec2_t vec2_start;
            vec2_t vec2_end;
        };
    };

    f32 elapsed = 0.0F;
    f32 duration = 1.0F;
    f32 lifetime = 0.5F;
    ANIM_EASING type = ANIM_EASING_LINEAR;
} animation_t;

typedef enum ANIM_PHASE_TYPE : u8 {
    ANIM_PHASE_NONE,
    ANIM_PHASE_ANIMATION,
    ANIM_PHASE_LOGIC,
    ANIM_PHASE_EVENT,
} ANIM_PHASE_TYPE;

/**
 * NOTE: These values could be parsed from a JSON file if you want to extend this. But it's probably not recommended
 * to, because the system is inherently limited. For now, every animations is just hand-coded.
 */
typedef struct anim_phase_t {
    union {
        struct {
            animation_t channel[MAX_ANIM_CHANNELS];
            b8 mask;
        } animation;

        struct {
            EVENT type;
            u8 card_slot;
            u8 card_id;
        } logic;

        struct {
            EVENT type;
            u8 card_slot;
            u8 card_id;
        } event;
    };
    ANIM_PHASE_TYPE type;
    bool animation_done;
    bool logic_done;
    bool event_done;
} anim_phase_t;

// TODO: Cleanup.
// void animation_add(card_t *card, animation_t animation);
// void animation_reset(card_t *card);
// void animation_start(card_t *card);
// void animation_stop(card_t *card);
// void animation_remove(card_t *card);

bool animation_is_active(card_t *card);
void animation_update(card_t *card, f32 dt);

/**
 * Helpers
 */
vec2_t animation_get_center_position_dest(card_render_t *card_render);
vec2_t animation_get_top_position_dest(card_render_t *card_render, i32 number_of_cards_played_this_round);
void animation_build_play_card_sequence(player_t *player, card_t *card);
void animation_build_discard_card_sequence(player_t *player, card_t *card);
void animation_build_shuffle_cards_into_deck_sequence(card_t *card[]);
void animation_build_draw_card_sequence(card_t *card, u8 slot);

#endif // !ANIMATIONS_H
