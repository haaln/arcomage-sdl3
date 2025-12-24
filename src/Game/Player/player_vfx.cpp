#include "player_vfx.h"

#include "Core/StdAfx.h"
#include "Game/Particle/particle.h"
#include "Game/game.h"
#include "Platform/sdl_platform.h"
#include <SDL3/SDL_pixels.h>

// Forward declare

// static void special_vfx_tower_compare(
//     particle_system_t *ps,
//     const ui_map_t &ui,
//     SIDE player_side,
//     const player_t *player,
//     const player_t *opponent,
//     const card_data_t card);
// static void special_vfx_resource_cmp(
//     particle_system_t *ps,
//     const ui_map_t &ui,
//     SIDE player_side,
//     const player_t *player,
//     const player_t *opponent,
//     const card_data_t card);
static void special_vfx_resource_cmp_copy(
    particle_system_t *ps,
    const ui_map_t &ui,
    i32 stat,
    SIDE player_side,
    const player_t *player,
    const player_t *opponent,
    const card_data_t card);
static void special_vfx_tower_vs_wall_compare_wall_or_tower_dmg(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dmg_side,
    const player_t *player,
    const player_t *opponent,
    const card_data_t card);
typedef void (*special_vfx_pfn)(
    particle_system_t *,
    const ui_map_t &,
    SIDE,
    const player_t *,
    const player_t *,
    const card_data_t *);
static inline void spawn_change_vfx(particle_system_t *ps, PARTICLE_TYPE type, vec2_t pos, int change);
// static inline void
// spawn_damage_vfx(particle_system_t *ps, PARTICLE_TYPE type, vec2_t tower_pos, vec2_t wall_pos, int damage, int
// wall_hp); static inline SIDE side_from_player(const player_t *player, const player_t *enemy_perspective);
static ui_map_t compute_ui_map(const display_settings_t &display);
static void apply_resource_vfx(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dealer_side,
    SIDE enemy_side,
    const card_data_t card);
static void apply_tower_wall_vfx(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dealer_side,
    SIDE enemy_side,
    const card_data_t card);
static void apply_damage_vfx(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dealer_side,
    SIDE enemy_side,
    const player_t *dealer,
    const player_t *enemy,
    const card_data_t card);
static void special_vfx_wall_compare(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE player_side,
    const player_t *player,
    const player_t *opponent,
    const card_data_t card);
// !Forward declare

// #include "player_vfx_gen.cpp"

// static constexpr int DEALER = 0;
// static constexpr int ENEMY = 1;

static inline void spawn_change_vfx(particle_system_t *ps, PARTICLE_TYPE type, vec2_t pos, int change)
{
    if(change == 0) return;

    SDL_Color col = {};
    change > 0 ? col = { 0, 255, 0, 255 } : col = { 255, 0, 0, 255 };

    particle_t p{ .type = type, .position = pos, .lifespan = 1.0f, .color = col };

    particle_spawn_explosion(ps, p);
}

// static inline void
// spawn_damage_vfx(particle_system_t *ps, PARTICLE_TYPE type, vec2_t tower_pos, vec2_t wall_pos, int damage, int
// wall_hp)
// {
//     if(damage == 0) return;
//
//     const bool wall_breaks = (wall_hp - damage) < 0;
//
//     // Hit wall and tower
//     if(wall_breaks) {
//         spawn_change_vfx(ps, type, wall_pos, -1);
//         spawn_change_vfx(ps, type, tower_pos, -1);
//     }
//     // Only wall
//     else {
//         spawn_change_vfx(ps, type, wall_pos, -1);
//     }
// }

// static inline SIDE side_from_player(const player_t *player, const player_t *enemy_perspective)
// {
//     return (player == enemy_perspective ? SIDE::OPPONENT : SIDE::PLAYER);
// }

static ui_map_t compute_ui_map(const display_settings_t &display)
{
    ui_map_t map{};

    const float w = (float)display.width;
    const float h = (float)display.height;

    const float hp_y = 0.653f * h;

    // hp positions (tower, wall)
    map.sides[(int)SIDE::PLAYER].hp[0] = { 0.19f * w, hp_y };
    map.sides[(int)SIDE::PLAYER].hp[1] = { 0.305f * w, hp_y };
    map.sides[(int)SIDE::OPPONENT].hp[0] = { 0.80f * w, hp_y };
    map.sides[(int)SIDE::OPPONENT].hp[1] = { 0.69f * w, hp_y };

    // resource positions
    const float px = 0.015f * w;
    const float ex = 0.865f * w;
    const float mine_y = (0.127f + 0.1f) * h;
    const float mag_y = (0.272f + 0.1f) * h;
    const float dung_y = (0.415f + 0.1f) * h;

    map.sides[(int)SIDE::PLAYER].resource[0] = { px, mine_y };
    map.sides[(int)SIDE::PLAYER].resource[1] = { px, mag_y };
    map.sides[(int)SIDE::PLAYER].resource[2] = { px, dung_y };

    map.sides[(int)SIDE::OPPONENT].resource[0] = { ex, mine_y };
    map.sides[(int)SIDE::OPPONENT].resource[1] = { ex, mag_y };
    map.sides[(int)SIDE::OPPONENT].resource[2] = { ex, dung_y };

    return map;
}

static void
apply_resource_vfx(particle_system_t *ps, const ui_map_t &ui, SIDE dealer_side, SIDE enemy_side, const card_data_t card)
{
    const int resource_change[3][2] = {
        { card.brick_mod,   card.enemy_brick_mod   },
        { card.gem_mod,     card.enemy_gem_mod     },
        { card.recruit_mod, card.enemy_recruit_mod },
    };

    const int stats_change[3][2] = {
        { card.mine_mod,    card.enemy_mine_mod    },
        { card.magic_mod,   card.enemy_magic_mod   },
        { card.dungeon_mod, card.enemy_dungeon_mod },
    };

    SIDE perspective[2] = { dealer_side, enemy_side };

    for(int r = 0; r < 3; r++) {
        for(int t = 0; t < 2; t++) {
            SIDE s = perspective[t];

            spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, ui.sides[(int)s].resource[r], resource_change[r][t]);
            spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, ui.sides[(int)s].resource[r], stats_change[r][t]);
        }
    }
}

static void apply_tower_wall_vfx(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dealer_side,
    SIDE enemy_side,
    const card_data_t card)
{

    const int tower_wall_changes[2][2] = {
        { card.tower,       card.wall       },
        { card.enemy_tower, card.enemy_wall },
    };

    SIDE perspective[2] = { dealer_side, enemy_side };

    for(int t = 0; t < 2; t++) {
        for(int pl = 0; pl < 2; pl++) {
            SIDE side = perspective[pl];
            spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, ui.sides[(int)side].hp[t], tower_wall_changes[pl][t]);
        }
    }
}

static void apply_damage_vfx(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dealer_side,
    SIDE enemy_side,
    const player_t *dealer,
    const player_t *enemy,
    const card_data_t card)
{
    struct damage_entry_t {
        i8 damage;
        const player_t *target;
        SIDE side;
    };

    damage_entry_t damage_entries[2] = {
        { card.enemy_damage, enemy,  enemy_side  },
        { card.self_damage,  dealer, dealer_side },
    };

    for(const damage_entry_t &e : damage_entries) {
        if(e.damage == 0) continue;

        const vec2_t tower_pos = ui.sides[(int)e.side].hp[0];
        const vec2_t wall_pos = ui.sides[(int)e.side].hp[1];

        const bool wall_breaks = (e.target->wall - e.damage) < 0;

        spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, wall_pos, -1);

        if(wall_breaks) spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, tower_pos, -1);
    }
}

// Tower Switch
static void special_vfx_wall_compare(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE player_side,
    const player_t *player,
    const player_t *opponent,
    const card_data_t card)
{
    int change = 0;
    if(player->wall > opponent->wall)
        change = 1;
    else if(player->wall == opponent->wall)
        return;
    else if(player->wall < opponent->wall)
        change = -1;

    spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, ui.sides[(int)player_side].hp[1], change);
}

// FIXME: hack.
static const player_t *g_dealer;
static const player_t *g_enemy;

void apply_card_vfx_tbl(player_t *player, player_t *opponent, const card_data_t card)
{
    particle_system_t *ps = get_particle_system();
    const auto &display = get_platform_context()->display_settings;
    ui_map_t ui = compute_ui_map(display);

    const bool ai_turn = strcmp(player->name, "Enemy") == 0;

    SIDE dealer_side = ai_turn ? SIDE::OPPONENT : SIDE::PLAYER;
    SIDE enemy_side = ai_turn ? SIDE::PLAYER : SIDE::OPPONENT;

    const player_t *dealer = ai_turn ? opponent : player;
    const player_t *enemy = ai_turn ? player : opponent;

    // hack.
    g_dealer = dealer;
    g_enemy = enemy;

    apply_resource_vfx(ps, ui, dealer_side, enemy_side, card);
    apply_tower_wall_vfx(ps, ui, dealer_side, enemy_side, card);
    apply_damage_vfx(ps, ui, dealer_side, enemy_side, dealer, enemy, card);

#if 0
    if(auto fn = SPECIAL_VFX_TABLE[card->card_id]) {
        fn(ps, ui, SIDE::PLAYER, player, opponent, card);
    }
#else
    // FIXME: Hack. last minute fixes.
    if(card.card_id == 34 || card.card_id == 31) { // shift, floodwater
        special_vfx_wall_compare(ps, ui, dealer_side, player, opponent, card);
    }

    if(card.card_id == 67) {
        special_vfx_tower_vs_wall_compare_wall_or_tower_dmg(ps, ui, enemy_side, player, opponent, card);
    }
    if(card.card_id == 91) {
        special_vfx_tower_vs_wall_compare_wall_or_tower_dmg(ps, ui, enemy_side, player, opponent, card);
    }

    if(card.card_id == 8) {
        special_vfx_resource_cmp_copy(ps, ui, 0, dealer_side, player, opponent, card);
    }
    if(card.card_id == 47) {
        special_vfx_resource_cmp_copy(ps, ui, 1, dealer_side, player, opponent, card);
    }
    if(card.card_id == 12) { // foundations
        ui_map_t map = compute_ui_map(display);
        vec2_t pos = { .x = map.sides[dealer_side].hp[1].x, .y = map.sides[dealer_side].hp[1].y };
        spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, pos, 1);
    }

#endif
}

static void special_vfx_resource_cmp_copy(
    particle_system_t *ps,
    const ui_map_t &ui,
    i32 stat,
    SIDE player_side,
    const player_t *player,
    const player_t *opponent,
    const card_data_t card)
{

    ASSERT(stat < 3);

    int change = 0;
    if(player->stats[stat] > opponent->stats[stat])
        change = 1;
    else if(player->stats[stat] == opponent->stats[stat])
        return;
    else if(player->stats[stat] < opponent->stats[stat])
        change = -1;

    spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, ui.sides[(int)player_side].resource[stat], change);
}

// static void special_vfx_tower_compare(
//     particle_system_t *ps,
//     const ui_map_t &ui,
//     SIDE player_side,
//     const player_t *player,
//     const player_t *opponent,
//     const card_data_t card)
// {
//     const bool higher = (player->wall > opponent->wall);
//     const int change = higher ? +1 : -1;
//
//     spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, ui.sides[(int)player_side].hp[1], change);
// }

// If Tower > wall -> dmg tower , else wall
static void special_vfx_tower_vs_wall_compare_wall_or_tower_dmg(
    particle_system_t *ps,
    const ui_map_t &ui,
    SIDE dmg_side,
    const player_t *player,
    const player_t *opponent,
    const card_data_t card)
{
    const bool higher = (player->tower > opponent->wall);
    const int change = higher ? -1 : -1;
    const vec2_t pos = higher ? ui.sides[(int)dmg_side].hp[0] : ui.sides[(int)dmg_side].hp[1];

    spawn_change_vfx(ps, PARTICLE_MEDIUM_EXPLOSION, pos, change);
}
