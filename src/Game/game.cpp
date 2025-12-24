#include "game.h"
#include "Core/StdAfx.h"

#include "Animation/animation.h"
#include "Assets/assets.h"
#include "Card/cards.h"
#include "Core/arena.h"
#include "Core/stack.h"
#include "Event/event_queue.h"
#include "Input/input.h"
#include "Particle/particle.h"
#include "Platform/Renderer/sdl_renderer.h"
#include "Platform/global_memory.h"
#include "Platform/sdl_imgui.h"
#include "Platform/sdl_platform.h"
#include "Player/player.h"
#include "Player/player_cheat.h"
#include "Renderer/render.h"
#include "Sound/sound.h"
#include "UI/ui_.h"

#include "Event/event_handlers.h"
#include "Event/event_pfn_tbl_generated.cpp"

#include "Utils/console.h"
#include "Utils/cvar.h"
#include "Utils/font.h"

#define VFX_CHUNK_SIZE  sizeof(particle_t)
#define VFX_CHUNK_COUNT MAX_ACTIVE_PARTICLES

// Forward declaration
static void game_update_systems(memory_t *memory);
static void game_input_process(memory_t *memory);
static i32 game_ai_update(player_t *enemy);
static void game_destroy_instance(game_t *game);
static i32 game_create_instance(game_t *game, StackAllocator *StackAllocator);
static void check_win(game_t *game);
static frame_context_t *create_frame_context(memory_t *memory, arena_t *allocator);
static void game_process_events(memory_t *memory);
static void build_render_card(const i32 index, rendercard_t *render_card, memory_t *memory);

/**
 * Main game loop function.
 */
EXPORT(game_update_and_render) void game_update_and_render(memory_t *memory)
{
    DebugTimedBlock;

    if(!memory->is_initialized) {
        load_callback(memory);
    }

    {
        DebugTimedBlockN("Game Input Update");
        input_update(memory->game, memory->platform_context);
    }

    {
        DebugTimedBlockN("Game Process Events");
        game_process_events(memory);
    }

    {
        DebugTimedBlockN("Game Update Systems");
        game_update_systems(memory);
    }

    {
        DebugTimedBlockN("Game Render");
        frame_context_t *frame_ctx = create_frame_context(memory, memory->frame_arena);
        game_render(frame_ctx);
    }

#if PLATFORM_DELAY
    platform_delay(16);
#endif
}

/**
 * Updates game systems and the state of the game.
 * NOTE: At this point it's maybe worthwhile implementing a scene hierarchy.
 */
static void game_update_systems(memory_t *memory)
{
    switch(memory->game->state) {
    case STATE_PLAY: {
#if AUTOPLAY
        player_t player = memory->game->instance->player;
        if(memory->game->instance->player_turn && !player.played_this_round &&
           memory->game->mode != GAMEMODE_TURN_END) {
            game_ai_update(&player);
        }
#endif
        player_t *current_player = player_get_current_player(memory->game);
        f32 dt = memory->platform_context->frame_metrics.frame_time;
        bool ai_can_play = !memory->game->instance->player_turn && !memory->game->instance->enemy.played_this_round &&
                           memory->game->mode != GAMEMODE_TURN_END;

        game_input_process(memory);

        if(memory->game->mode != GAMEMODE_TURN_END) {
            for(i32 i = 0; i < MAX_CARDS_IN_HAND; i++) {
                animation_update(current_player->hand[i], dt);
            }
        } else {
            for(i32 i = 0; i < MAX_CARDS_IN_HAND; i++) {
                if(!memory->game->instance->last_played_cards[i]) continue;
                animation_update(memory->game->instance->last_played_cards[i], dt);
            }
        }

        deck_reposition(current_player);

        if(ai_can_play) game_ai_update(current_player);

        particle_update(&memory->game->particle_system, dt);

        break;
    }
    case STATE_MENU: game_input_process(memory); break;
    default: break;
    }
    ui_update(memory);

#if AUTOPLAY
    if(memory->game->state == STATE_MENU) {
        event_t e = { .type = UI_NEW_GAME };
        event_push(e);
    }
#endif
}

/**
 * Initializes everything for the game, uses allocators.
 * Loads assets. Initializes systems, game allocators, and other things.
 *
 * TODO: Assign low priority tasks to thread pool.
 */

EXPORT(game_init) i32 game_init(memory_t *memory)
{
    i32 err = 0;

    // TODO: Move me.
    memory->console.register_cmd("set_tower", cheat_set_tower);
    memory->console.register_cmd("starter", cheat_give_res_and_tower);

    // Game
    memory->game = (game_t *)arena_alloc(memory->permanent_arena, sizeof(game_t));

    void *vfx_buffer = arena_alloc(memory->permanent_arena, KiB(64));
    pool_t *vfx_pool = pool_init(VFX_CHUNK_SIZE, VFX_CHUNK_COUNT, vfx_buffer, KiB(64));
    particle_init_system(&memory->game->particle_system, vfx_pool);

    // Allocators
    {
        // Game Arena
        void *game_arena_buffer = arena_alloc(memory->permanent_arena, MiB(2) + sizeof(ArenaAllocator));
        memory->game->game_arena = ArenaAllocator::create_in_buffer(game_arena_buffer, MiB(2) + sizeof(ArenaAllocator));

        // Game Stack Arena
        void *game_stack_buffer = arena_alloc(memory->permanent_arena, MiB(2) + sizeof(StackAllocator));
        memory->game->game_stack_allocator =
            StackAllocator::create_in_buffer(game_stack_buffer, MiB(2) + sizeof(StackAllocator));
    }

#if 0
    assets_load_blob(memory->asset_manager, "assets.bin");
#else
    if(load_textures_manager(memory->renderer, "../assets/textures", memory->permanent_arena, memory->asset_manager)) {
        LOG_ERROR("Failed to load texture manager.\n");
        err = 1;
    }
    assets_populate_texture_cache();
#endif

    if(font_create_engine(memory->renderer)) {
        LOG_ERROR("Failed to initialize font engine.\n");
        err = 1;
    }
    if(font_load("../assets/font/Kingthings_Exeter.ttf", 24) != 0) {
        LOG_ERROR("Could not load font.\n");
        err = 1;
    }

    if(sound_init(memory->platform_context) != 0) {
        LOG_ERROR("Failed to initialize sound.\n");
        err = 1;
    }

    input_init_default_keybinds();

    events_init(&memory->game->events);

    memory->is_initialized = true;
    memory->is_running = true;
#if NO_MENU
    game_create_instance(memory->game, memory->game->game_stack_allocator);
    memory->game->state = STATE_PLAY;
    memory->game->mode = GAMEMODE::GAMEMODE_MAIN_MENU;
#else
    memory->game->state = STATE_MENU;
    memory->game->mode = GAMEMODE::GAMEMODE_MAIN_MENU;
#endif

#ifndef NDEBUG
    memory->game->debugflags.debug_mode = true;
#endif

    LOG_INFO("Initialized game\n");

    return err;
}

/**
 * Allocates resources for game and changes the state of the game
 */
static i32 game_create_instance(game_t *game, StackAllocator *stack_allocator)
{
    ASSERT_MESSAGE(!game->instance, "Cannot initialize new game instance when it already exists.\n");

    game->instance = (game_instance_t *)stack_allocator->allocate(sizeof(game_instance_t));
    game_instance_t *instance = game->instance;

    LOG_INFO("Initializing new game\n");

    // Instance Arena
    void *instance_arena = stack_allocator->allocate(KiB(80) + sizeof(ArenaAllocator));
    instance->instance_arena = ArenaAllocator::create_in_buffer(instance_arena, KiB(80) + sizeof(ArenaAllocator));

    // Pool
    constexpr i32 card_count = 2 * MAX_CARDS_IN_HAND * 3;
    void *pool_buffer = instance->instance_arena->allocate(KiB(50));
    instance->card_pool = pool_init(sizeof(card_t), card_count, pool_buffer, KiB(50));

    instance->house = card_get_random_conditions();
    instance->player = player_create("Player", &instance->house, instance->card_pool);
    instance->enemy = player_create("Enemy", &instance->house, instance->card_pool);

    for(i32 i = 0; i < MAX_CARDS_IN_HAND; i++) {
        instance->enemy.hand[i]->card_render.is_hidden = true;
        instance->player.hand[i]->card_render.state = CARD_POS_HAND;
        instance->enemy.hand[i]->card_render.state = CARD_POS_HAND;
    }

    instance->player_turn = true;
    instance->initialized = true;

    return 0;
}

/**
 * Deallocates resources for the game. 'Destroys' the game instance.
 *
 * It ain't pretty, but it gets the job done.
 */
static void game_destroy_instance(game_t *game)
{
    game_instance_t *instance = game->instance;
    StackAllocator *stack_allocator = game->game_stack_allocator;
#ifndef NDEBUG
    instance->player = {};
    instance->enemy = {};
    instance->house = {};
#endif
    instance->initialized = false;

    pool_free_all(instance->card_pool);
    pool_destroy(instance->card_pool);

    instance->instance_arena->clear();

    stack_allocator->deallocate(instance->instance_arena);
    stack_allocator->deallocate(instance);

    game->instance = nullptr;

    LOG_DEBUG("Destroyed game instance\n");
}

/**
 *
 */
EXPORT(game_shutdown) void game_shutdown(memory_t *memory)
{
    LOG_INFO("Shutting down game\n");

    auto h = (double)memory->platform_context->display_settings.height;
    auto w = (double)memory->platform_context->display_settings.width;
    cvar_set("height", &h);
    cvar_set("width", &w);
    cvar_write_to_file();
}

/**
 * Gets called whenever the hot-reloading has finished. Mainly for re-initializing state.
 */
EXPORT(game_reload) i32 load_callback(memory_t *memory)
{
    events_init(&memory->game->events);
    input_init_default_keybinds();

    memory->console.register_cmd("set_tower", cheat_set_tower);
    memory->console.register_cmd("starter", cheat_give_res_and_tower);
    memory->console.register_cmd("vsync", render_set_vsync);

    memory->is_initialized = true;
    return 0;
}

extern bool g_debug_flags_changed;
/**
 * Gets called in preparation for a requested hot-reload.
 */
EXPORT(game_unload) i32 unload_callback()
{
#ifndef NDEBUG
    #if DEBUG_IMGUI
    g_debug_flags_changed = false;
    #endif
#endif
    return 0;
}

/**
 * Checks if the game should continue or if someone won. Sends an event if a win/lose condition is triggered
 */
static void check_win(game_t *game)
{
    u16 tower_win_cond = game->instance->house.conditions.max_tower;
    u16 resource_win_cond = game->instance->house.conditions.max_resources;

    // tower win
    if(game->instance->enemy.tower <= 0 || game->instance->player.tower >= tower_win_cond) {
        event_t event{ .type = GAME_WIN };
        event_push(event);
    } else if(game->instance->player.tower <= 0 || game->instance->enemy.tower >= tower_win_cond) {
        event_t event{ .type = GAME_LOSE };
        event_push(event);
    }

    // resource win
    if(resource_win_cond <= game->instance->player.resources[0] ||
       game->instance->player.resources[1] >= resource_win_cond ||
       game->instance->player.resources[2] >= resource_win_cond) {
        event_t event{ .type = GAME_WIN };
        event_push(event);
    } else if(
        resource_win_cond <= game->instance->enemy.resources[0] ||
        game->instance->enemy.resources[1] >= resource_win_cond ||
        game->instance->enemy.resources[2] >= resource_win_cond) {
        event_t event{ .type = GAME_LOSE };
        event_push(event);
    }
}

/**
 * Handles the ai behavior and card selection.
 * TODO: Implement proper ai w/ tweakable settings that chooses optimal tactics/strategies.
 */
static i32 game_ai_update(player_t *enemy)
{
    u8 card_slot = rand() % 6;

    // hack/debug code
    {
        bool can_afford = 0;

        for(i32 i = 0; i < MAX_CARDS_IN_HAND; i++) {
            can_afford |= player_can_afford_card(enemy, card_get_data(enemy->hand[i]->card_id));
        }

        if(!can_afford) {
            LOG_DEBUG("Enemy cant play anything, discarding card instead\n");
            u8 card_id = card_get_data(enemy->hand[card_slot]->card_id).card_id;
            event_t event = {
                .type = UI_CARD_DISCARD, .CARD = { .id = card_id, .slot = card_slot }
            };
            event_push(event);
            return 0;
        }
    }

    while(!player_can_afford_card(enemy, card_get_data(enemy->hand[card_slot]->card_id))) {
        card_slot = rand() % 6;
    }

    u8 card_id = enemy->hand[card_slot]->card_id;
    event_t event = {
#if !DISCARD_ONLY
        .type = UI_CARD_PLAY, .CARD = { .id = card_id, .slot = card_slot }
#else
        .type = UI_CARD_DISCARD, .CARD = { .id = card_id, .slot = card_slot }
#endif
    };

    event_push(event);
    return true;
}

/**
 * Dispatcher for event handling functions.
 */
static void game_process_events(memory_t *memory)
{
    while(event_t *event = event_poll(&memory->game->events)) {
        // if(event->type >= 1000) {
        // cast to payload struct
        // send to narnia
        // } else {
        if(auto fn = event_handlers[event->type]) {
            fn(memory, event);
        } else {
            ASSERT(!"Unknown event handled or event does not have handler");
        }
        // }
    }
}

/**
 * Anything that is contextual to rendering for one frame goes in here.
 */
frame_context_t *create_frame_context(memory_t *memory, arena_t *allocator)
{
    frame_context_t *frame_context = (frame_context_t *)arena_alloc(allocator, sizeof(frame_context_t));

#ifdef DEBUG_IMGUI
    frame_context->memory = memory;
#endif

    frame_context->console = &memory->console;
    frame_context->console_enabled = memory->game->debugflags.console_open;
    frame_context->events = &memory->game->events;
    frame_context->mouse_pressed = memory->platform_context->mouse.mouse_left_pressed;
    frame_context->mouse_released = memory->platform_context->mouse.mouse_left_released;
    frame_context->mouse_left_pressed = memory->platform_context->mouse.mouse_left_pressed;
    frame_context->mouse_right_pressed = memory->platform_context->mouse.mouse_right_pressed;
    frame_context->mouse_x = memory->platform_context->mouse.mx;
    frame_context->mouse_y = memory->platform_context->mouse.my;
    frame_context->mode = memory->game->mode;
    frame_context->renderer = memory->renderer;
    frame_context->state = memory->game->state;
    frame_context->display_settings = memory->platform_context->display_settings;
    frame_context->asset_manager = memory->asset_manager;

    if(memory->game->state == STATE_PLAY) {
        frame_context->played_this_round = memory->game->instance->player.played_this_round;
        frame_context->player = memory->game->instance->player;
        frame_context->enemy = memory->game->instance->enemy;
        frame_context->player_turn = memory->game->instance->player_turn;
        frame_context->tower_max = memory->game->instance->house.conditions.max_tower;
    } else {
        return frame_context;
    }

    for(i32 card_idx = 0; card_idx < MAX_CARDS_IN_HAND; card_idx++) {
        rendercard_t *render_card = &frame_context->render_cards[card_idx];
        build_render_card(card_idx, render_card, memory);

        card_t *card = memory->game->instance->last_played_cards[card_idx];
        if(!card) continue;
        frame_context->last_played_cards[card_idx] = *card;
    }

    memory->platform_context->display_settings.stale_resolution = false;

    return frame_context;
}

/**
 * Data that only pertains the visual aspects of the game meant for rendering a card.
 */
static void build_render_card(const i32 index, rendercard_t *render_card, memory_t *memory)
{
    player_t *current_player = player_get_current_player(memory->game);
    card_render_t *card_data = &current_player->hand[index]->card_render;
    if(!current_player || !card_data) return;

    bool discarded = card_data->is_discarded;
    bool hidden = current_player->hand[index]->card_render.is_hidden;
    bool played = card_data->has_played;

    // TODO: Mouse cant be multiple places same time. check once and move on.
    bool hovered = false;
    if(memory->game->instance->player_turn) {
        f32 x, y;
        SDL_GetMouseState(&x, &y);
        vec2_t point = {
            { x, y }
        };
        hovered = is_point_inside_rect(card_data->pos, point);
    }

    u8 card_id = current_player->hand[index]->card_id;

    // FIXME: renderer makes every card dim as long as one card has been played. Make it so that it only does that for
    // the card being played.
    bool has_resources = player_can_afford_card(current_player, card_get_data(current_player->hand[index]->card_id));
    has_resources &= !current_player->hand[index]->card_render.has_played;

    *render_card = {
        .card_render = current_player->hand[index]->card_render,
        .is_hovered = hovered,
        .can_play = has_resources,
        .discarded = discarded,
        .played = played,
        .hidden = hidden,
        .dimmed = current_player->hand[index]->card_render.is_dimmed,
        .card_id = card_id,
    };

    return;
}

static void game_input_process(memory_t *memory)
{
    if((memory->console.is_open || memory->game->debugflags.console_open) &&
       memory->platform_context->keyboard.capture) {
        memory->console.handle_input(&memory->platform_context->keyboard);
    }

    if(action_pressed(INPUT_CONSOLE)) {
        memory->game->debugflags.console_open = !memory->game->debugflags.console_open;
        memory->platform_context->keyboard.capture = !memory->platform_context->keyboard.capture;
    }

#if HOT_RELOAD
    if(action_pressed(INPUT_DEBUG)) {
        memory->game->debugflags.debug_mode = !memory->game->debugflags.debug_mode;
    }

    if(action_pressed(INPUT_COMPILE)) {
        platform_request_recompile(memory);
    }
#endif

    if(action_pressed(INPUT_FULLSCREEN)) {
    }

    // TODO: Send events, not whatever this is.
    if(action_pressed(INPUT_ESCAPE)) {
        auto game = memory->game;
        if(game->state == STATE::STATE_PLAY) {
            // send ui event PAUSE
            game->state = STATE::STATE_MENU;
            game->mode = GAMEMODE::GAMEMODE_PAUSE_MENU;
        } else if(game->mode == GAMEMODE::GAMEMODE_CREDITS) {
            // send ui event MAIN_MENU
            game->state = STATE::STATE_MENU;
            game->mode = GAMEMODE::GAMEMODE_MAIN_MENU;
        }
    }
}

#include "Event/event_pfn.cpp"
