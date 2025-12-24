#ifndef GAME_H
#define GAME_H

#include "Animation/animation.h"
#include "Card/cards.h"
#include "Core/config.h"
#include "Core/pool.h"
#include "Core/types.h"
#include "Event/event_queue.h"
#include "Particle/particle.h"
#include "Platform/sdl_platform.h"
#include "Player/player.h"
#include "Utils/console.h"

extern "C" {

struct particle_system_t;
struct renderer_t;
struct memory_t;
class ArenaAllocator;
struct StackAllocator;
struct eventlist_t;
struct player_t;
struct SDL_Renderer;
struct asset_manager_t;

/**
 * NOTE: This should probably be more aptly named 'application state',
 * and should only reflect the state of the platform layer.
 * Should this be in platform layer?
 */
typedef enum STATE {
    STATE_PLAY,
    STATE_MENU,
    STATE_EDITOR,
    STATE_COUNT,
} STATE;

/**
 * State machine reflecting the internal state of the game library
 *
 * TODO: Refactor.
 */
typedef enum GAMEMODE {
    GAMEMODE_MAIN_MENU,
    GAMEMODE_CREDITS,
    GAMEMODE_PAUSE_MENU,
    GAMEMODE_TURN_END,
    GAMEMODE_PLAY,
    GAMEMODE_INTRO,
    GAMEMODE_SETTINGS,
    GAMEMODE_LOAD,
    GAMEMODE_COUNT,
} GAMEMODE;

typedef enum CARD_POSITION : u8 {
    CARD_POS_NONE,
    CARD_POS_ANIM, //
    CARD_POS_DECK, // Location where cards are spawned.
    CARD_POS_HAND, // In the players hand.
    CARD_POS_MID,  // Center of the screen where the card applies it's effects.
    CARD_POS_TOP,  // Beside the deck, after it has been played/discarded.
} CARD_POSITION;

#define MAX_ANIMATIONS_PHASES 5
typedef struct card_render_t {
    anim_phase_t phase[MAX_ANIMATIONS_PHASES];
    SDL_FRect pos;
    u8 queue_size;
    u8 current_idx;
    u8 card_slot;

    CARD_POSITION state;

    // TODO: Refactor.
    bool has_played : 1;
    bool is_dimmed : 1; // opaque or not
    bool is_discarded : 1;
    bool is_hidden : 1;
} card_render_t;

typedef struct card_t {
    card_render_t card_render;
    u8 card_id;
    u32 card_instance_id;
} card_t;

typedef struct rendercard_t {
    card_render_t card_render;

    // TODO: Refactor, half of these don't need to exist.
    bool is_hovered;
    bool can_play;
    bool discarded;
    bool played;
    bool hidden; // Flipped (back side) or not
    bool dimmed; // If opaque or not.
    u8 card_id;
} rendercard_t;

/**
 * All the data that the renderer needsto draw one frame.
 */
typedef struct frame_context_t {
    card_t last_played_cards[MAX_CARDS_IN_HAND];
    display_settings_t display_settings;

    asset_manager_t *asset_manager;

    renderer_t *renderer;
    player_t player;
    player_t enemy;

    bool console_enabled;
    console_t *console;

#ifdef DEBUG_IMGUI
    memory_t *memory;
#endif

    u16 tower_max;
    bool played_this_round;
    bool player_turn;
    f32 mouse_x, mouse_y;
    bool mouse_pressed;
    bool mouse_released;
    bool mouse_left_pressed;
    bool mouse_right_pressed;
    eventlist_t *events;
    rendercard_t render_cards[MAX_CARDS_IN_HAND];
    STATE state;
    GAMEMODE mode;
} frame_context_t;

/**
 *
 */
typedef struct game_instance_t {
    player_t player;
    player_t enemy;
    start_conditions_t house;
    card_t *last_played_cards[MAX_CARDS_IN_HAND];
    ArenaAllocator *instance_arena; // Belongs to game_stack_allocator.
    pool_t *card_pool;              // Belongs to game_stack_allocator.
    i32 cards_played;               // TODO: rename to cards_in_pile;
    bool player_turn;
    bool initialized;
} game_instance_t;

/**
 * ImGui uses these (for &p_open) so we can't use bit fields.
 */
typedef struct debugflags_t {
    bool console_open;
    bool debug_mode;
    bool editor;
    bool show_imgui_ex;
    bool display_player_stats;
    bool memory_allocator_stats;
    bool asset_inspector_stats;
    bool show_render_stats;
} debugflags_t;

/**
 * Has everything that the game needs to run.
 *
 * TODO: Currently some things exist in memory_t, which should be here.
 */
typedef struct game_t {
    particle_system_t particle_system; //
    eventlist_t events;                // Global events for game.

    ArenaAllocator *game_arena;           // Belongs to permanent_arena. Used for resources related to the game.
    StackAllocator *game_stack_allocator; // Belongs to permanent_arena. Used to push game instances (for now).
    game_instance_t *instance;            // Initialized whenever a 'new game' is started.

    // A more 'traditional' would have a more flexible architecture using layers/scene hierarchy, but it's fine for this
    // game. It's already over-engineered as it is and extending it doesn't provide much time-investment return.
    GAMEMODE mode;
    STATE state;

    debugflags_t debugflags;
#ifndef NDEBUG
    f32 target_fps = 60.0F;
#endif
} game_t;

extern "C" {
/**
 * These functions are imported from the application layer and functionally serves as singletons. This is
 * to avoid passing in the Managers in any function that needs it (i.e. for laziness/brevity). It's implemented in
 * the application layer obviously.
 */
asset_manager_t *get_assetmanager();
particle_system_t *get_particle_system();
platform_context_t *get_platform_context();
renderer_t *get_renderer();
memory_t *get_memory();
}

EXPORT(game_update_and_render) void game_update_and_render(memory_t *memory);
EXPORT(game_shutdown) void game_shutdown(memory_t *memory);
EXPORT(game_init) i32 game_init(memory_t *memory);
EXPORT(game_reload) i32 load_callback(memory_t *memory);
EXPORT(game_unload) i32 unload_callback();

void game_render_debug_ui(memory_t *memory);

} // extern "C"

#endif // GAME_H
