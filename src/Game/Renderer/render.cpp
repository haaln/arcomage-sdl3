#include "render.h"
#include "Core/StdAfx.h"

#include "Game/Animation/animation.h"
#include "Game/Assets/assets.h"
#include "Game/Event/event_queue.h"
#include "Game/Particle/particle.h"
#include "Game/Player/player.h"
#include "Game/game.h"

#include "Platform/Renderer/sdl_renderer.h"
#include "Platform/sdl_platform.h"
#include "SDL3_ttf/SDL_ttf.h"

#include <SDL3/SDL_blendmode.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>

typedef struct {
    f32 x, y, width, height;
    f32 hp_factor;
    bool is_valid;
} tower_render_data_t;

// Forward declaration
static void render_game_intro(frame_context_t *frame_context);
static bool render_card_discard_overlay(frame_context_t *frame_context, SDL_FRect rect);
static void render_console(frame_context_t *ctx);
static vec2_t render_get_scale(display_settings_t *display_settings);
static void render_stats_and_resources(frame_context_t *frame_context);
static bool render_last_played_cards(frame_context_t *frame_context);
static void render_card(renderer_t *Renderer, rendercard_t *render_card, frame_context_t *frame_context, u8 index);
static void render_player_names(frame_context_t *frame_context);
static bool render_card_outline(renderer_t *renderer, SDL_FRect *rectangle, bool can_play, bool is_hovered);
static void render_background(frame_context_t *frame_context);
static bool render_title_menu(frame_context_t *frame_context);
static bool render_credits(frame_context_t *frame_context);
static void render_player_gameplay(frame_context_t *frame_context);
static bool render_pause_menu(frame_context_t *frame_context);
static bool render_settings_menu(frame_context_t *frame_context);
static bool render_tower(frame_context_t *frame_context);
static void render_deck(frame_context_t *frame_context);
static bool render_tower_hat(
    renderer_t *renderer,
    texture_asset_t *hat_texture,
    texture_asset_t *tower_texture,
    const tower_render_data_t *tower_data,
    f32 base_x,
    f32 scale_x,
    f32 scale_y);
static bool render_hp_box(renderer_t *renderer, texture_asset_t *texture, f32 x, f32 y, f32 scale_x, f32 scale_y);
static bool render_tower_component(renderer_t *renderer, texture_asset_t *texture, const tower_render_data_t *data);
static SDL_FRect create_source_rect(texture_asset_t *texture, f32 hp_factor);
static tower_render_data_t
prepare_tower_data(texture_asset_t *texture, f32 base_x, f32 hp_factor, f32 scale_x, f32 scale_y, f32 hp_box_y);
static f32 calculate_hp_factor(i32 current_hp, f32 max_hp);
static void render_resource_boxes(frame_context_t *frame_context);
//

#define CARD_HAND_Y_RATIO 0.69F
#define PADDING           20.0F

#define REF_WIDTH  800.0f
#define REF_HEIGHT 600.0f

#define BASE_SCALE                 0.28f
#define TOWER_HAT_OFFSET_Y         376
#define TOWER_HAT_SCALE_MULTIPLIER 1.5f

#define HP_BOX_SCALE  1.00f
#define HP_BOX_HEIGHT 25.0f
#define HP_BOX_WIDTH  50.0F
#define HP_BOX_Y      382.0f

#define PLAYER_TOWER_X     135.0f
#define ENEMY_TOWER_X      625.0f
#define TOWER_HAT_OFFSET_X 15.0f
#define WALL_TOWER_PADDING 105.0f

#define PLAYER_TOWER_HP_BOX_X PLAYER_TOWER_X
#define PLAYER_WALL_HP_BOX_X  PLAYER_TOWER_X + WALL_TOWER_PADDING - 10
#define ENEMY_TOWER_HP_BOX_X  ENEMY_TOWER_X
#define ENEMY_WALL_HP_BOX_X   482.0f + WALL_TOWER_PADDING / 2

#define ARRLEN(ARR) (sizeof(ARR) / sizeof((ARR)[0]))

void card_init_render_data(card_t *cards[], i32 card_slot)
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;

    f32 scale_x = display_settings->width / REF_WIDTH;
    f32 scale_y = display_settings->height / REF_HEIGHT;
    const int cardback = 136;

    cards[card_slot]->card_render.state = CARD_POS_DECK;
    cards[card_slot]->card_render.has_played = false;
    cards[card_slot]->card_render.is_dimmed = false;
    cards[card_slot]->card_render.is_discarded = false;
    cards[card_slot]->card_render.is_hidden = false;
    cards[card_slot]->card_render.card_slot = card_slot;

    // TODO: get card size at runtime
    constexpr f32 mult = 0.75F;
    constexpr f32 bkg_w = 150.0F * mult;
    constexpr f32 bkg_h = 240.0F * mult;

    cards[card_slot]->card_render.pos = {
        .x = ((f32)(card_slot * (PADDING + cardback) + PADDING) - 6.5F) * scale_x,
        .y = (f32)display_settings->height * 0.675F,
        .w = bkg_w * scale_x,
        .h = bkg_h * scale_y,
    };
    f32 space_per_c = (f32)(display_settings->width) / 6;
    card_render_t *card_render = &cards[card_slot]->card_render;
    f32 xcoord_mid = (f32)space_per_c * (f32)card_slot;
    card_render->pos.x = xcoord_mid - (bkg_w + PADDING / 2);
}

// FIXME: Holy shit...
void deck_reposition(player_t *player)
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;

    if(!player) return;

    bool is_animating = false;
    for(i32 i = 0; i < MAX_CARDS_IN_HAND; i++) {
        if(!player->hand[i]) continue;
        is_animating |= player->hand[i]->card_render.state == CARD_POS_TOP;
        is_animating |= animation_is_active(player->hand[i]);
    }

    float space_per_c{};
    if(is_animating)
        space_per_c = (f32)(display_settings->width) / ((f32)MAX_CARDS_IN_HAND - 1);
    else
        space_per_c = (f32)(display_settings->width) / (f32)MAX_CARDS_IN_HAND;

    constexpr f32 mult = 0.75F;
    const f32 bkg_h = 240.0F * mult;
    constexpr f32 bkg_w = 150.0F * mult;
    vec2_t scale = render_get_scale(display_settings);

    i32 skipped = 0;
    for(i32 index = 0; index < MAX_CARDS_IN_HAND; index++) {
        card_render_t *card_render = &player->hand[index]->card_render;
        if(!card_render || animation_is_active(player->hand[index]) ||
           player->hand[index]->card_render.state == CARD_POS_TOP) {
            skipped++;
            continue;
        }

        f32 xcoord_mid = (f32)space_per_c * (f32)(index - skipped);
        card_render->pos.x = xcoord_mid - (f32)(bkg_w / 2) + bkg_w / 2 + PADDING / 2;
        card_render->pos.y = display_settings->height * CARD_HAND_Y_RATIO;
        card_render->pos.w = bkg_w * scale.width;
        card_render->pos.h = bkg_h * scale.height;
    }
}

static void render_back_faces(frame_context_t *frame_context, i32 index)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *deck = asset_manager->texture_cache[TEXTURE_CARD_BACK];

    SDL_FRect bkg_pos = frame_context->enemy.hand[index]->card_render.pos;
    bkg_pos.h *= 0.88;

    render_cmd_t cmd = {
        .texture = deck->texture,
        .src = 0,
        .dst = bkg_pos,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);
}

static void render_deck(frame_context_t *frame_context)
{

    display_settings_t display_settings = frame_context->display_settings;
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *deck = asset_manager->texture_cache[TEXTURE_CARD_BACK];
    f32 scale_x = display_settings.scale_x;
    f32 scale_y = display_settings.scale_y;

    constexpr f32 mult = 0.75F;
    constexpr f32 bkg_w = 150.0F * mult;
    constexpr f32 bkg_h = 157.5F;

    SDL_FRect dst = {
        .x = 0.19F * display_settings.width,
        .y = 0.05F * display_settings.height,
        .w = bkg_w * scale_x,
        .h = bkg_h * scale_y,
    };
    SDL_FRect border = {
        .x = 0.19F * display_settings.width - 1,
        .y = 0.05F * display_settings.height - 1,
        .w = bkg_w * scale_x + 1,
        .h = bkg_h * scale_y + 1,
    };

    render_cmd_t tex_cmd = {
        .texture = deck->texture,
        .src = 0,
        .dst = dst,
        .alpha = 122,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, tex_cmd);

    render_cmd_t cmd = {
        .texture = NULL,
        .color = { 0, 0, 0, 90 },
        .rect = border,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::DRAW_RECT,
    };
    render_push_command(frame_context->renderer, cmd);
}

static void render_player_names(frame_context_t *frame_context)
{
#if 0
    display_settings_t *display_settings = &get_platform_context()->display_settings;
    f32 w = display_settings->width;
    f32 h = display_settings->height;
    const f32 coords[2][2] = {
        { 0.012F * w, 0.025F * h },
        { 0.86F * w,  0.025F * h },
    };
    player_t players[2] = { frame_context->player, frame_context->enemy };

    const vec2_t scale = render_get_scale(display_settings);
    SDL_FRect dst;
    for(i32 i = 0; i < 2; i++) {
        int len = strlen(players[i].name);

        // box
        dst = { .x = coords[i][0], .y = coords[i][1], .w = 94.0F * scale.width, .h = 24.0F * scale.height };
        SDL_SetRenderDrawColor(frame_context->renderer, 0, 0, 0, 255);
        SDL_RenderFillRect(frame_context->renderer, &dst);
        SDL_FRect border = { .x = coords[i][0] - 2.0F, .y = coords[i][1] - 2.0F, .w = dst.w + 4.0F, .h = dst.h + 4.0F };

        // name
        SDL_RenderRect(frame_context->renderer, &border);
        SDL_SetRenderDrawColor(frame_context->renderer, 255, 255, 255, 255);
        const f32 x_name = coords[i][0] + dst.w / 2 - len * 4;
        const f32 y_name = coords[i][1] + dst.h / 2.5;
        SDL_RenderDebugTextFormat(frame_context->renderer, x_name, y_name, "%s", players[i].name);
        SDL_SetRenderDrawColor(frame_context->renderer, 255, 255, 255, 255);
    }

    // FIXME: Fix asterisk with scaling.
    // asterisk for current player turn
    if(frame_context->player_turn) {
        const int len = strlen(players[0].name);
        const f32 x_name = coords[0][0] + dst.w / 2.2 + len * scale.width * 4.2;
        const f32 y_name = coords[0][1] + dst.h / 2.5;
        SDL_RenderDebugTextFormat(frame_context->renderer, x_name, y_name, "*");
    } else {
        const int len = strlen(players[1].name);
        const f32 x_name = coords[1][0] + dst.w / 2.2 + len * scale.width * 4;
        const f32 y_name = coords[1][1] + dst.h / 2.5;
        SDL_RenderDebugTextFormat(frame_context->renderer, x_name, y_name, "*");
    }
#endif
}

static void render_resource_boxes(frame_context_t *frame_context)
{
    display_settings_t *display_settings = &frame_context->display_settings;

    texture_asset_t *asset = frame_context->asset_manager->texture_cache[TEXTURE_ARCOMAP];

    // TODO: Bad; make a function that returns a struct with this instead. Duplicated code since this is used more
    // than once across the file.

    // UI map.
    i32 w = display_settings->width;
    i32 h = display_settings->height;
    f32 player_x = 0.015;
    f32 enemy_x = 0.865;
    f32 player_y_mine = 0.127;
    f32 player_y_mag = 0.269;
    f32 player_y_dung = 0.411;
    f32 enemy_y_mine = player_y_mine;
    f32 enemy_y_mag = player_y_mag;
    f32 enemy_y_dung = player_y_dung;
    f32 coords[6][2] = {
        // Player
        { player_x * w, player_y_mine * h },
        { player_x * w, player_y_mag * h  },
        { player_x * w, player_y_dung * h },
        // Enemy
        { enemy_x * w,  enemy_y_mine * h  },
        { enemy_x * w,  enemy_y_mag * h   },
        { enemy_x * w,  enemy_y_dung * h  },
    };

    // TODO: Bad.
    enum { RED, BLUE, GREEN };
    SDL_FRect mine = assets_get_res_box(RED);
    SDL_FRect mag = assets_get_res_box(BLUE);
    SDL_FRect dungeon = assets_get_res_box(GREEN);

    vec2_t scale = render_get_scale(display_settings);
    // TODO: What is this? magic number
    f32 width = mine.w * 1.15 * scale.width;
    f32 height = mine.h * 1.18 * scale.height;

    for(i32 i = 0; i < 2; i++) {
        int j = i * 3;
        SDL_FRect dst_mine = { .x = coords[0 + j][0], .y = coords[0 + j][1], .w = width, .h = height };
        SDL_FRect dst_mag = { .x = coords[1 + j][0], .y = coords[1 + j][1], .w = width, .h = height };
        SDL_FRect dst_dun = { .x = coords[2 + j][0], .y = coords[2 + j][1], .w = width, .h = height };
        render_cmd_t mine_cmd = {
            .texture = asset->texture,
            .src = mine,
            .dst = dst_mine,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_NONE,
            .type = render_cmd_t::TEX,
        };
        render_cmd_t magic_cmd = {
            .texture = asset->texture,
            .src = mag,
            .dst = dst_mag,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_NONE,
            .type = render_cmd_t::TEX,
        };
        render_cmd_t dungeon_cmd = {
            .texture = asset->texture,
            .src = dungeon,
            .dst = dst_dun,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_NONE,
            .type = render_cmd_t::TEX,
        };
        render_push_command(frame_context->renderer, mine_cmd);
        render_push_command(frame_context->renderer, magic_cmd);
        render_push_command(frame_context->renderer, dungeon_cmd);
    }
}

/*
 * Render the number for (Bricks, Gems, Recruits).
 */
static void render_res_number(frame_context_t *frame_context, i32 number, f32 x, f32 y, u8 type)
{
    ASSERT(number < 1000 && "Number must be less than 1000");

    const i32 arr_len = 3;
    int digits[arr_len] = { 0, 0, 0 };
    i32 number_len = 0;
    extract_digits(digits, arr_len, number, &number_len);

    texture_asset_t *asset = frame_context->asset_manager->texture_cache[TEXTURE_ARCOMAP];

    vec2_t scale = render_get_scale(&frame_context->display_settings);
    SDL_FRect src = assets_get_res_number(digits[0], 0);
    f32 widgth = src.w * scale.width;
    f32 height = src.h * scale.height;

    for(i32 j = 0; j < number_len; j++) {
        SDL_FRect src = assets_get_res_number(digits[j], type);
        SDL_FRect dst = { .x = x, .y = y, .w = widgth, .h = height };
        render_cmd_t cmd = {
            .texture = asset->texture,
            .src = src,
            .dst = dst,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_NONE,
            .type = render_cmd_t::TEX,
        };
        render_push_command(frame_context->renderer, cmd);
        x += dst.w * 0.99F;
    }
}

/*
 * Render the number for (Mine, Magic, Dungeon). Scales textures according to display_settings.
 */
static void render_round_res_number(frame_context_t *frame_context, i32 number, f32 x, f32 y)
{
    ASSERT(number < 100 && "Number must be less than 100");

    const i32 arr_len = 2;
    int digits[2] = { 0, 0 };
    i32 number_len = 0;
    extract_digits(digits, arr_len, number, &number_len);

    texture_asset_t *asset = frame_context->asset_manager->texture_cache[TEXTURE_NUMBERS_RESOURCE];

    vec2_t scale = render_get_scale(&frame_context->display_settings);
    f32 widgth = 22.0F * scale.width;
    f32 height = 17.0F * scale.height;

    for(i32 j = 0; j < number_len; j++) {
        SDL_FRect src = assets_get_stats_number(digits[j]);
        SDL_FRect dst = { .x = x, .y = y, .w = widgth, .h = height };
        render_cmd_t cmd = {
            .texture = asset->texture,
            .src = src,
            .dst = dst,
            .alpha = 122,
            .blend_mode = SDL_BLENDMODE_BLEND,
            .type = render_cmd_t::TEX,
        };
        render_push_command(frame_context->renderer, cmd);
        x += dst.w;
    }
}

static void render_stats_and_resources(frame_context_t *frame_context)
{
    display_settings_t *display_settings = &frame_context->display_settings;

    const i32 w = display_settings->width;
    const i32 h = display_settings->height;
    const f32 pxstat = 0.020;
    const f32 exstat = 0.87;
    const f32 hp_box_height = HP_BOX_HEIGHT / h;
    const f32 font_height = 8.0F / h;
    const f32 hp_box_text_y = 0.650F - hp_box_height / 2 + font_height;

    // Location for bricks, gems, recruits.
    const f32 resources[6][2] = {
        // Player
        { pxstat * w, (f32)0.245 * h },
        { pxstat * w, (f32)0.390 * h },
        { pxstat * w, (f32)0.530 * h },
        // Enemy
        { exstat * w, (f32)0.245 * h },
        { exstat * w, (f32)0.390 * h },
        { exstat * w, (f32)0.530 * h },
    };
    const f32 hp[4][2]{
        // Player (tower, wall)
        { (f32)0.19 * w,  hp_box_text_y * h },
        { (f32)0.311 * w, hp_box_text_y * h },
        // Enemy
        { (f32)0.805 * w, hp_box_text_y * h },
        { (f32)0.695 * w, hp_box_text_y * h },
    };
    const player_t player[2] = { frame_context->player, frame_context->enemy };

    const vec2_t scale = render_get_scale(display_settings);
    for(i32 i = 0; i < 2; i++) {
        int j = i * 3;
        int k = i * 2;

        // bricks, gems, recruits
        SDL_FRect brick = assets_get_res_number(player[i].stats[0], 0);
        SDL_FRect gem = assets_get_res_number(player[i].stats[1], 1);
        SDL_FRect recruit = assets_get_res_number(player[i].stats[2], 2);
        SDL_FRect dst_brick = { .x = resources[0 + j][0], .y = resources[0 + j][1], .w = brick.w, .h = brick.h };
        SDL_FRect dst_gem = { .x = resources[1 + j][0], .y = resources[1 + j][1], .w = gem.w, .h = gem.h };
        SDL_FRect dst_recruit = { .x = resources[2 + j][0], .y = resources[2 + j][1], .w = recruit.w, .h = recruit.h };
        render_res_number(frame_context, player[i].resources[0], dst_brick.x, dst_brick.y, 0);
        render_res_number(frame_context, player[i].resources[1], dst_gem.x, dst_gem.y, 1);
        render_res_number(frame_context, player[i].resources[2], dst_recruit.x, dst_recruit.y, 2);

        // mine, magic, dungeon
        SDL_FRect min = assets_get_stats_number(player[i].stats[0]);
        SDL_FRect mag = assets_get_stats_number(player[i].stats[1]);
        SDL_FRect dun = assets_get_stats_number(player[i].stats[2]);
        SDL_FRect dst_mine = { .x = resources[0 + j][0], .y = resources[0 + j][1] + 0.01F * h, .w = min.w, .h = min.h };
        SDL_FRect dst_mag = { .x = resources[1 + j][0], .y = resources[1 + j][1] + 0.01F * h, .w = mag.w, .h = mag.h };
        SDL_FRect dst_dun = { .x = resources[2 + j][0], .y = resources[2 + j][1] + 0.01F * h, .w = dun.w, .h = dun.h };
        render_round_res_number(frame_context, player[i].stats[0], dst_mine.x, dst_mine.y - 30 * scale.height);
        render_round_res_number(frame_context, player[i].stats[1], dst_mag.x, dst_mag.y - 30 * scale.height);
        render_round_res_number(frame_context, player[i].stats[2], dst_dun.x, dst_dun.y - 30 * scale.height);

        asset_manager_t *am = frame_context->asset_manager;

        // Fonts.
        // tower
        char buf[16] = {};
        snprintf(buf, sizeof(buf), "%d", player[i].hp[0]);
        TTF_Text *tower_font_tex_number = TTF_CreateText(am->ttf_engine, am->ttf, buf, strlen(buf));
        render_cmd_t cmd1 = {
            .texture = (SDL_Texture *)tower_font_tex_number,
            .dst_rot = {},
            .point = { .x = (f32)(hp[0 + k][0]), .y = hp_box_text_y * h },
            .angle = 0,
            .type = render_cmd_t::FONT,
        };
        render_push_command(frame_context->renderer, cmd1);

        // wall
        char buf2[16] = {};
        snprintf(buf2, sizeof(buf2), "%d", player[i].hp[1]);
        TTF_Text *wall_font_tex_number = TTF_CreateText(am->ttf_engine, am->ttf, buf2, strlen(buf2));
        render_cmd_t cmd2 = {
            .texture = (SDL_Texture *)wall_font_tex_number,
            .dst_rot = {},
            .point = { .x = (f32)(hp[1 + k][0]), .y = hp_box_text_y * h },
            .angle = 0,
            .type = render_cmd_t::FONT,
        };
        render_push_command(frame_context->renderer, cmd2);
    }
}

static vec2_t render_get_scale(display_settings_t *display_settings)
{
    return {
        .x = (f32)display_settings->width / 800,
        .y = (f32)display_settings->height / 600,
    };
}

bool button(const frame_context_t *ctx, const vec2_t pos, SDL_Texture *texture, SDL_Texture *hover_texture = NULL)
{
    display_settings_t display_settings = ctx->display_settings;
    vec2_t scale = render_get_scale(&display_settings);

    SDL_FRect dst = {
        .x = scale.x * pos.x / 1.35F, // FIXME: hack
        .y = scale.y * pos.y / 1.35F, // FIXME: hack
        .w = (f32)texture->w * scale.x,
        .h = (f32)texture->h * scale.y,
    };

    i32 x = ctx->mouse_x;
    i32 y = ctx->mouse_y;
    vec2_t point = { .x = (f32)x, .y = (f32)y };

    if(is_point_inside_rect(dst, point) && hover_texture) {
        render_cmd_t cmd = {
            .texture = hover_texture,
            .src = 0,
            .dst = dst,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_BLEND,
            .type = render_cmd_t::TEX,
        };
        render_push_command(ctx->renderer, cmd);
        return ctx->mouse_left_pressed;
    } else {
        render_cmd_t cmd = {
            .texture = texture,
            .src = 0,
            .dst = dst,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_BLEND,
            .type = render_cmd_t::TEX,
        };
        render_push_command(ctx->renderer, cmd);
    }

    return false;
}

// TODO: Magic.
static void render_background(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;

    f32 h = (f32)frame_context->display_settings.height;
    f32 w = (f32)frame_context->display_settings.width;

    // bkg picture
    f32 hb = 0.67F * h;
    SDL_FRect bkg_dst = { .x = 0, .y = 0, .w = w, .h = hb };
    texture_asset_t *game_bkg = asset_manager->texture_cache[TEXTURE_BKG_GAME2];

    render_cmd_t cmd = {
        .texture = game_bkg->texture,
        .src = 0,
        .dst = bkg_dst,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);

    //  greem card table thing
    f32 yg = 0.67F * h;
    f32 hg = 0.33F * h;
    SDL_FRect src = {};
    SDL_FRect dst = { .x = 0, .y = yg, .w = w, .h = hg };
    texture_asset_t *green = asset_manager->texture_cache[TEXTURE_BKG_GAME];

    render_cmd_t cmd2 = {
        .texture = green->texture,
        .src = src,
        .dst = dst,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd2);
}

static void render_player_gameplay(frame_context_t *frame_context)
{
    // TODO: Just skip the iteration when card is animating and defer it.
    i32 re_render_index = -1;
    for(i32 card_index = 0; card_index < MAX_CARDS_IN_HAND; card_index++) {
        render_card(frame_context->renderer, &frame_context->render_cards[card_index], frame_context, card_index);
        if(frame_context->render_cards[card_index].card_render.state == CARD_POS_ANIM) {
            re_render_index = card_index;
        }
    }

    // FIXME: Hack to make the animating card render on top of other cards.
    if(re_render_index != -1)
        render_card(
            frame_context->renderer, &frame_context->render_cards[re_render_index], frame_context, re_render_index);

    return;
}

static f32 calculate_hp_factor(i32 current_hp, f32 max_hp)
{
    if(max_hp <= 0.0f) return 0.0f;
    f32 factor = (f32)current_hp / max_hp;
    return fmaxf(0.0f, fminf(1.0f, factor));
}

static tower_render_data_t
prepare_tower_data(texture_asset_t *texture, f32 base_x, f32 hp_factor, f32 scale_x, f32 scale_y, f32 hp_box_y)
{
    tower_render_data_t data = {};

    if(!texture || !texture->texture) {
        data.is_valid = false;
        return data;
    }

    data.hp_factor = hp_factor;
    data.width = (f32)texture->texture->w * BASE_SCALE * scale_x;

    f32 full_height = (f32)texture->texture->h * BASE_SCALE * scale_y;
    data.height = full_height * hp_factor;

    data.x = base_x * scale_x;
    data.y = hp_box_y - data.height; // Start from HP box and grow upward
    data.is_valid = true;

    return data;
}

static SDL_FRect create_source_rect(texture_asset_t *texture, f32 hp_factor)
{
    SDL_FRect src = {};

    if(!texture || !texture->texture) {
        return src;
    }

    i32 tex_width = texture->texture->w;
    i32 tex_height = texture->texture->h;

    // Calculate source rectangle to show bottom portion of texture
    src.x = 0;
    src.y = (f32)tex_height * (1.0f - hp_factor);
    src.w = (f32)tex_width;
    src.h = (f32)tex_height * hp_factor;

    return src;
}

static bool render_tower_component(renderer_t *renderer, texture_asset_t *texture, const tower_render_data_t *data)
{
    if(!data || !data->is_valid) {
        return false;
    }

    if(data->hp_factor <= 0.0f) {
        return true; // Tower is gone.
    }

    SDL_FRect src = create_source_rect(texture, data->hp_factor);
    SDL_FRect dst = { data->x, data->y, data->width, data->height };

    render_cmd_t cmd = {
        .texture = texture->texture,
        .src = src,
        .dst = dst,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(renderer, cmd);

    return true;
}

static bool render_hp_box(renderer_t *renderer, texture_asset_t *texture, f32 x, f32 y, f32 scale_x, f32 scale_y)
{
    SDL_FRect dst = { x * scale_x, y * scale_y, HP_BOX_WIDTH * HP_BOX_SCALE * scale_x, HP_BOX_HEIGHT * scale_y };

    render_cmd_t cmd = {
        .texture = NULL,
        .color = { 0, 0, 0, 255 },
        .rect = dst,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_NONE,
        .type = render_cmd_t::DRAW_RECT_FILL,
    };
    render_push_command(renderer, cmd);

    return true;
}

static bool render_tower_hat(
    renderer_t *renderer,
    texture_asset_t *hat_texture,
    texture_asset_t *tower_texture,
    const tower_render_data_t *tower_data,
    f32 base_x,
    f32 scale_x,
    f32 scale_y)
{
    if(!tower_data || !tower_data->is_valid) {
        return false;
    }

    f32 hat_width = (f32)tower_texture->texture->w * BASE_SCALE * TOWER_HAT_SCALE_MULTIPLIER * scale_x;
    f32 hat_height = (f32)(tower_texture->texture->h - TOWER_HAT_OFFSET_Y) * BASE_SCALE * scale_y;

    SDL_FRect dst = { (base_x - TOWER_HAT_OFFSET_X) * scale_x,
                      tower_data->y - hat_height, // Position above tower
                      hat_width,
                      hat_height };

    render_cmd_t cmd = {
        .texture = hat_texture->texture,
        .src = 0,
        .dst = dst,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(renderer, cmd);
    return true;
}

static bool render_tower(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;

    texture_asset_t *tower_texture = asset_manager->texture_cache[TEXTURE_TOWER];
    texture_asset_t *wall_texture = asset_manager->texture_cache[TEXTURE_WALL];
    texture_asset_t *tower_hat_texture = asset_manager->texture_cache[TEXTURE_BLUE_TOWER];
    texture_asset_t *enemy_tower_hat_texture = asset_manager->texture_cache[TEXTURE_RED_TOWER];
    texture_asset_t *hp_box_texture = asset_manager->texture_cache[TEXTURE_BOX_PLAYER_TOWER];

    f32 scale_x = frame_context->display_settings.scale_x;
    f32 scale_y = frame_context->display_settings.scale_y;
    f32 hp_box_y = HP_BOX_Y * scale_y;

    bool success = true;
    const u16 max_tower_hp = frame_context->tower_max;

    // player tower
    {
        f32 tower_hp_factor = calculate_hp_factor(frame_context->player.hp[0], max_tower_hp);
        f32 wall_hp_factor = calculate_hp_factor(frame_context->player.hp[1], max_tower_hp);

        tower_render_data_t tower_data =
            prepare_tower_data(tower_texture, PLAYER_TOWER_X, tower_hp_factor, scale_x, scale_y, hp_box_y);
        tower_render_data_t wall_data = prepare_tower_data(
            wall_texture, PLAYER_TOWER_X + WALL_TOWER_PADDING, wall_hp_factor, scale_x, scale_y, hp_box_y);

        success &= render_tower_component(frame_context->renderer, tower_texture, &tower_data);
        success &= render_tower_component(frame_context->renderer, wall_texture, &wall_data);
        success &= render_tower_hat(
            frame_context->renderer, tower_hat_texture, tower_texture, &tower_data, PLAYER_TOWER_X, scale_x, scale_y);
        success &=
            render_hp_box(frame_context->renderer, hp_box_texture, PLAYER_TOWER_HP_BOX_X, HP_BOX_Y, scale_x, scale_y);
        success &=
            render_hp_box(frame_context->renderer, hp_box_texture, PLAYER_WALL_HP_BOX_X, HP_BOX_Y, scale_x, scale_y);
    }

    // opponent tower
    {
        f32 tower_hp_factor = calculate_hp_factor(frame_context->enemy.hp[0], max_tower_hp);
        f32 wall_hp_factor = calculate_hp_factor(frame_context->enemy.hp[1], max_tower_hp);

        tower_render_data_t tower_data =
            prepare_tower_data(tower_texture, ENEMY_TOWER_X, tower_hp_factor, scale_x, scale_y, hp_box_y);
        tower_render_data_t wall_data = prepare_tower_data(
            wall_texture, ENEMY_TOWER_X - WALL_TOWER_PADDING + 28, wall_hp_factor, scale_x, scale_y, hp_box_y);

        success &= render_tower_component(frame_context->renderer, wall_texture, &wall_data);
        success &= render_tower_component(frame_context->renderer, tower_texture, &tower_data);
        success &= render_tower_hat(
            frame_context->renderer,
            enemy_tower_hat_texture,
            tower_texture,
            &tower_data,
            ENEMY_TOWER_X,
            scale_x,
            scale_y);
        success &=
            render_hp_box(frame_context->renderer, hp_box_texture, ENEMY_TOWER_HP_BOX_X, HP_BOX_Y, scale_x, scale_y);
        success &=
            render_hp_box(frame_context->renderer, hp_box_texture, ENEMY_WALL_HP_BOX_X, HP_BOX_Y, scale_x, scale_y);
    }

    return success;
}

static bool render_credits(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *credits_bkg = asset_manager->texture_cache[TEXTURE_BKG_CREDITS];

    render_cmd_t cmd = {
        .texture = credits_bkg->texture,
        .src = 0,
        .dst = 0,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);

    return true;
}

static bool render_pause_menu(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *pause_bkg = asset_manager->texture_cache[TEXTURE_BKG_PAUSE];
    texture_asset_t *new_game_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_START_GAME];
    texture_asset_t *new_game_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_START_GAME_HOVER];
    texture_asset_t *exit_game_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_EXIT_GAME];
    texture_asset_t *exit_game_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_EXIT_GAME_HOVER];
    texture_asset_t *return_u = asset_manager->texture_cache[TEXTURE_UI_BUTTON_RESUME];
    texture_asset_t *return_h = asset_manager->texture_cache[TEXTURE_UI_BUTTON_RESUME_HOVER];
    // texture_asset_t *main_menu_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_MAIN_MENU];
    // texture_asset_t *main_menu_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_MAIN_MENU_HOVER];
    // texture_asset_t *options_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_CREDITS];
    // texture_asset_t *options_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_CREDITS_HOVER];

    render_cmd_t cmd = {
        .texture = pause_bkg->texture,
        .src = 0,
        .dst = 0,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);

    // NOTE: Refactor button() API to include option to resize button
    const f32 button_h = return_h->texture->h;
    auto scale_y = frame_context->display_settings.scale_y;
    const f32 button_pad = 25.0F * scale_y;
    f32 button_y = 320.0F;

    // TODO: Fefactor; Use deferred decision making on the ui and event_push. Also need to improve API.
    if(button(frame_context, { .x = 410.0F, .y = button_y }, return_u->texture, return_h->texture))
        event_push({ .type = UI_RESUME });
    button_y += button_h + button_pad;

    if(button(frame_context, { .x = 410.0F, .y = button_y }, new_game_n->texture, new_game_o->texture)) {
        event_push({ .type = UI_LEAVE_GAME });
        event_push({ .type = UI_NEW_GAME });
    }
    button_y += button_h + button_pad;

    // if(button(frame_context, { .x = 410.0F, .y = button_y }, main_menu_n->texture, main_menu_o->texture))
    //     event_push({ .type = UI_LEAVE_GAME });
    // button_y += button_h + button_pad;

    // if(button(frame_context, { .x = 410.0F, .y =530.0F }, options_n->texture, options_o->texture))
    //     event_push( { .type = UI_SETTINGS });

    if(button(frame_context, { .x = 410.0F, .y = button_y }, exit_game_n->texture, exit_game_o->texture))
        event_push({ .type = UI_LEAVE_GAME });
    button_y += button_h + button_pad;

    return true;
}

static bool render_settings_menu(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *settings_bkg = asset_manager->texture_cache[TEXTURE_BKG_SETTINGS];

    render_cmd_t cmd = {
        .texture = settings_bkg->texture,
        .src = 0,
        .dst = 0,
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);

    return true;
}

static bool render_card_discard_overlay(frame_context_t *frame_context, SDL_FRect rect)
{
    texture_asset_t *discarded = frame_context->asset_manager->texture_cache[TEXTURE_DISCARD_OVERLAY];
    vec2_t scale = render_get_scale(&frame_context->display_settings);
    const f32 mult = 1.5F;
    f32 discard_y = rect.y + (rect.h / 2) - discarded->texture->h / 2.0F;
    f32 discard_x = (rect.x * 1.005) + (rect.w / 2) - (discarded->texture->w / 2.0F * scale.x * mult);
    rect.x = discard_x;
    rect.y = discard_y;
    rect.w = rect.w * 0.95;
    rect.h = discarded->texture->h * scale.y * mult;

    render_cmd_t cmd = {
        .texture = discarded->texture,
        .src = 0,
        .dst = rect,
        .alpha = 200,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);

    return true;
}

static void render_card(renderer_t *renderer, rendercard_t *render_card, frame_context_t *frame_context, const u8 index)
{
    ASSERT(index < 6);
    if(!render_card || !frame_context->player.hand[index]) return;
    ASSERT(frame_context->player_turn && "Used render player card when not player turn");

    u8 card_id = render_card->card_id;
    SDL_FRect bkg_pos = render_card->card_render.pos;
    bkg_pos.h *= 0.88; // FIXME: hack

    SDL_FRect src = assets_get_card_texture(card_id);
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *texture_map = asset_manager->texture_cache[TEXTURE_ARCOMAP];
    SDL_Texture *texture = texture_map->texture;

    // render card && apply alpha based on can_play
    if(render_card->can_play) {
        render_cmd_t cmd = {
            .texture = texture,
            .src = src,
            .dst = bkg_pos,
            .alpha = 255,
            .blend_mode = SDL_BLENDMODE_NONE,
            .type = render_cmd_t::TEX,
        };
        render_push_command(renderer, cmd);
    } else {
        // can't play or animating
        render_cmd_t cmd = {
            .texture = texture,
            .src = src,
            .dst = bkg_pos,
            .alpha = (render_card->dimmed || !render_card->played) ? (u8)155 : (u8)254,
            .blend_mode = SDL_BLENDMODE_BLEND,
            .type = render_cmd_t::TEX,
        };
        render_push_command(renderer, cmd);

        if(frame_context->player.hand[index]->card_render.is_discarded)
            render_card_discard_overlay(frame_context, bkg_pos);
    };

    if(render_card->card_render.state == CARD_POS_HAND)
        render_card_outline(renderer, &render_card->card_render.pos, render_card->can_play, render_card->is_hovered);
}

/**
 * Renders the card with colors if hovered (depending if the player can_play it), otherwise draws a black border
 * around it.
 */
static bool render_card_outline(renderer_t *renderer, SDL_FRect *rectangle, bool can_play, bool is_hovered)
{
    bool result = 0;
    rectangle->h *= 0.87; // FIXME: Hack.
    auto rect = *rectangle;
    render_cmd_t cmd = {
        .texture = NULL,
        .rect = rect,
        .type = render_cmd_t::DRAW_RECT,
    };

    if(can_play && is_hovered) {
        cmd.color = { 255, 255, 255, 255 };
        cmd.rect.x -= 1;
        cmd.rect.y -= 1;
        cmd.rect.w += 2;
        cmd.rect.h += 2;
    } else if(!can_play && is_hovered) {
        cmd.color = { 255, 0, 0, 255 };
        cmd.rect.x -= 1;
        cmd.rect.y -= 1;
        cmd.rect.w += 2;
        cmd.rect.h += 2;
    } else {
        cmd.color = { 0, 0, 0, 255 };

        cmd.rect.x -= 1;
        cmd.rect.y -= 1;
        cmd.rect.w += 1;
        cmd.rect.h += 2;
    }

    render_push_command(renderer, cmd);

    return result;
}

static bool render_title_menu(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;
    texture_asset_t *title_bkg = asset_manager->texture_cache[TEXTURE_BKG_MAIN_MENU];
    texture_asset_t *start_game_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_START_GAME];
    texture_asset_t *start_game_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_START_GAME_HOVER];
    texture_asset_t *exit_game_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_EXIT_GAME];
    texture_asset_t *exit_game_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_EXIT_GAME_HOVER];
    // texture_asset_t *credits_n = asset_manager->texture_cache[TEXTURE_UI_BUTTON_CREDITS];
    // texture_asset_t *credits_o = asset_manager->texture_cache[TEXTURE_UI_BUTTON_CREDITS_HOVER];

    render_cmd_t cmd = {
        .texture = title_bkg->texture,
        .src = 0,
        .dst = 0,
        .type = render_cmd_t::TEX,
    };
    render_push_command(frame_context->renderer, cmd);

    // NOTE: Refactor button() API to include option to resize button
    // const f32 button_w = start_game_n->texture->w;
    const f32 button_h = start_game_n->texture->h;
    auto scale_y = frame_context->display_settings.scale_y;
    const f32 button_pad = 25.0F * scale_y;
    f32 button_y = 340.0F;

    // TODO: Fefactor; Use deferred decision making on the ui and event_push.
    if(button(frame_context, { .x = 600.0F, .y = button_y }, start_game_n->texture, start_game_o->texture))
        event_push({ .type = UI_NEW_GAME });
    button_y += button_h + button_pad;

    // if(button(frame_context, { .x = 600.0F, .y = button_y }, credits_n->texture, credits_o->texture))
    //     event_push({ .type = UI_CREDITS });
    // button_y += button_h + button_pad;

    if(button(frame_context, { .x = 600.0F, .y = button_y }, exit_game_n->texture, exit_game_o->texture))
        event_push({ .type = UI_QUIT });
    button_y += button_h + button_pad;

    return true;
}

static bool
render_enemy_card(renderer_t *renderer, rendercard_t *render_card, frame_context_t *frame_context, const u32 index)
{
    SDL_FRect bkg_pos = render_card->card_render.pos;

    if(!render_card->card_render.is_hidden) {
        bkg_pos.h *= 0.88; // FIXME: hack for resizing back-face to card size
        auto card_id = render_card->card_id;
        SDL_FRect src = assets_get_card_texture(card_id);
        asset_manager_t *asset_manager = frame_context->asset_manager;
        texture_asset_t *texture_map = asset_manager->texture_cache[TEXTURE_ARCOMAP];
        SDL_Texture *texture = texture_map->texture;
        render_cmd_t cmd = {
            .texture = texture,
            .src = src,
            .dst = bkg_pos,
            .alpha = (render_card->dimmed || !render_card->played) ? (u8)155 : (u8)254,
            .blend_mode = SDL_BLENDMODE_BLEND,
            .type = render_cmd_t::TEX,
        };
        render_push_command(renderer, cmd);
    } else {
        render_back_faces(frame_context, index);
    }

    if(render_card->discarded) render_card_discard_overlay(frame_context, bkg_pos);

    return true;
}

static bool render_enemy_gameplay(frame_context_t *frame_context)
{
    i32 re_render_index = -1;
    for(i32 card_index = 0; card_index < frame_context->enemy.number_of_cards_in_hand; card_index++) {
        render_enemy_card(frame_context->renderer, &frame_context->render_cards[card_index], frame_context, card_index);
        if(frame_context->render_cards[card_index].card_render.state == CARD_POS_ANIM) {
            re_render_index = card_index;
        }
    }

    // Hack to make the animating card render on top of other cards.
    if(re_render_index != -1)
        render_enemy_card(
            frame_context->renderer, &frame_context->render_cards[re_render_index], frame_context, re_render_index);

    return true;
}

static void render_menu(frame_context_t *frame_context);
static void render_particles(frame_context_t *frame_context);
static void render_gameplay(frame_context_t *frame_context);

extern void platform_imgui_render(memory_t *memory);

void game_render(frame_context_t *frame_context)
{
    auto mode = frame_context->state;
    auto *renderer = frame_context->renderer;

    render_begin_frame(renderer);

    switch(mode) {
    case STATE_MENU: render_menu(frame_context); break;
    case STATE_PLAY: render_gameplay(frame_context); break;
    default: break;
    }

    if(frame_context->console_enabled) render_console(frame_context);

    render_end_frame(renderer);

    render_dispatch_frame(renderer);

    return;
}

static void render_menu(frame_context_t *frame_context)
{
    switch(frame_context->mode) {
    case GAMEMODE::GAMEMODE_MAIN_MENU: render_title_menu(frame_context); break;
    case GAMEMODE::GAMEMODE_PAUSE_MENU: render_pause_menu(frame_context); break;
    case GAMEMODE::GAMEMODE_CREDITS: render_credits(frame_context); break;
    case GAMEMODE::GAMEMODE_INTRO: render_game_intro(frame_context); break;
    case GAMEMODE::GAMEMODE_SETTINGS: render_settings_menu(frame_context); break;
    case GAMEMODE::GAMEMODE_LOAD: break;
    default: break;
    }
}

static void render_game_intro(frame_context_t *frame_context)
{
    render_cmd_t cmd = {
        .texture = NULL,
        .color = { 0, 0, 0, 255 },
        .rect = {},
        .blend_mode = SDL_BLENDMODE_NONE,
        .type = render_cmd_t::DRAW_RECT_FILL,
    };
    render_push_command(frame_context->renderer, cmd);
}

static void render_gameplay(frame_context_t *frame_context)
{
    render_background(frame_context);
    render_last_played_cards(frame_context);
    render_deck(frame_context);

    render_tower(frame_context);
    render_player_names(frame_context);
    render_resource_boxes(frame_context);
    render_stats_and_resources(frame_context);

    if(frame_context->player_turn) {
        render_player_gameplay(frame_context);
    } else {
        render_enemy_gameplay(frame_context);
    }

    render_particles(frame_context);
}

/**
 * Renders all cards that are inside the LastRenderCardData, regardless of whose turn it is. All cards that are
 * inside this data structure should be visible to the player.
 */
static bool render_last_played_cards(frame_context_t *frame_context)
{
    asset_manager_t *asset_manager = frame_context->asset_manager;
    SDL_Texture *map = asset_manager->texture_cache[TEXTURE_ARCOMAP]->texture;

    for(i32 i = 0; i < MAX_CARDS_IN_HAND; i++) {
        card_render_t card_render = frame_context->last_played_cards[i].card_render;

        if(frame_context->last_played_cards[i].card_instance_id == 0)
            continue; // Because we wan't null check, we check if id is zero (invalid card).

        SDL_FRect bkg_pos = card_render.pos;
        bkg_pos.h *= 0.88; // FIXME: hack
        SDL_FRect src = assets_get_card_texture(frame_context->last_played_cards[i].card_id);

        render_cmd_t cmd = {
            .texture = map,
            .src = src,
            .dst = bkg_pos,
            .alpha = 122,
            .blend_mode = SDL_BLENDMODE_BLEND,
            .type = render_cmd_t::TEX,
        };
        render_push_command(frame_context->renderer, cmd);

        if(card_render.is_discarded) {
            render_card_discard_overlay(frame_context, bkg_pos);
        }
    }
    return true;
}

static void render_particles(frame_context_t *frame_context)
{
    particle_system_t *particle_system = get_particle_system();
    vec2_t scale = render_get_scale(&frame_context->display_settings);
    f32 base_w = 5 * scale.x;
    f32 base_h = 5 * scale.y;

    for(i32 i = 0; i < MAX_ACTIVE_PARTICLES; i++) {
        particle_t *particle = particle_system->particles[i];
        if(!particle) continue;
        ASSERT(particle->type != PARTICLE_NONE);
        f32 h = 0;
        f32 w = 0;
        switch(particle->type) {
        case PARTICLE_BIG_EXPLOSION:
            w = base_w;
            h = base_h;
            break;
        case PARTICLE_MEDIUM_EXPLOSION:
            w = base_w * 0.8;
            h = base_h * 0.8;
            break;
        case PARTICLE_SMALL_EXPLOSION:
            w = base_w * 0.5;
            h = base_h * 0.5;
            break;
        case PARTICLE_EMBER:
            w = base_w * 0.1;
            h = base_h * 0.1;
            break;
        default: break;
        }

        SDL_FRect rect = { .x = particle->position.x, .y = particle->position.y, .w = w, .h = h };
        render_cmd_t cmd = {
            .texture = NULL,
            .color = particle->color,
            .rect = rect,
            .alpha = 255,
            .type = render_cmd_t::DRAW_RECT_FILL,
        };
        render_push_command(frame_context->renderer, cmd);
    }
}

static void render_console(frame_context_t *ctx)
{
    asset_manager_t *am = ctx->asset_manager;
    const f32 font_size = ctx->console->font_size;
    // console background
    const SDL_FRect rec = {
        .x = 0,
        .y = 0,
        .w = (f32)ctx->display_settings.width,
        .h = (f32)ctx->display_settings.height / 3,
    };
    const SDL_FRect linefeed = {
        .x = 0,
        .y = rec.h - font_size - 2,
        .w = (f32)ctx->display_settings.width,
        .h = font_size + 2,
    };

    render_cmd_t rec_cmd = {
        .texture = nullptr,
        .color = { 80, 80, 80, 220 },
        .rect = rec,
        .alpha = 20,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::DRAW_RECT_FILL,
    };
    render_push_command(ctx->renderer, rec_cmd);

    render_cmd_t linefeed_cmd = {
        .texture = nullptr,
        .color = { 40, 40, 40, 195 },
        .rect = linefeed,
        .alpha = 20,
        .blend_mode = SDL_BLENDMODE_BLEND,
        .type = render_cmd_t::DRAW_RECT_FILL,
    };
    render_push_command(ctx->renderer, linefeed_cmd);

    const f32 cursor_pos_y = rec.h - font_size;
    const f32 start_x = font_size;

    // FIXME: cursor should increment by glyph width if it's not a monospaced font.
    // cursor
    // const SDL_FRect cursor = {
    //     .x = (f32)(ctx->console->x + 1) * font_size,
    //     .y = linefeed.y + 1,
    //     .w = (f32)font_size,
    //     .h = (f32)font_size,
    // };
    // render_cmd_t cursor_cmd = {
    //     .texture = nullptr,
    //     .color = { 180, 180, 180, 195 },
    //     .rect = cursor,
    //     .alpha = 255,
    //     .blend_mode = SDL_BLENDMODE_NONE,
    //     .type = render_cmd_t::DRAW_RECT_FILL,
    // };
    // render_push_command(ctx->renderer, cursor_cmd);

    char linef[128] = {};
    snprintf(linef, sizeof(linef), "%s", ctx->console->prompt);
    TTF_Text *prompt_font_tex = TTF_CreateText(am->ttf_engine, am->ttf, linef, strlen(linef));
    render_cmd_t textline = {
        .texture = (SDL_Texture *)prompt_font_tex,
        .point = { .x = start_x, .y = cursor_pos_y - 2 },
        .alpha = 255,
        .blend_mode = SDL_BLENDMODE_NONE,
        .type = render_cmd_t::FONT,
    };
    render_push_command(ctx->renderer, textline);

    {
        i32 num_rows = rec.h / (font_size);
        i32 max_it = ctx->console->current_line;
        if(max_it - num_rows >= 0) max_it = max_it - num_rows;

        for(i32 i = 0; i < ctx->console->current_line; i++) {
            char buf[128] = {};
            snprintf(buf, sizeof(buf), "%s", ctx->console->rows[i].buffer);
            TTF_Text *tower_font_tex_number = TTF_CreateText(am->ttf_engine, am->ttf, buf, strlen(buf));
            render_cmd_t textline = {
                .texture = (SDL_Texture *)tower_font_tex_number,
                .point = { .x = font_size, .y = (i)*font_size },
                .alpha = 255,
                .blend_mode = SDL_BLENDMODE_NONE,
                .type = render_cmd_t::FONT,
            };
            render_push_command(ctx->renderer, textline);
        }
    }
}
