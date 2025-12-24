#include "Platform/global_memory.h"
#include "Platform/init.h"
#include "Platform/reload.h"
#include "Platform/sdl_platform.h"

#include "Core/thread.h"

#ifndef NDEBUG
    #include "Platform/crt0.cpp"
#endif

library_api_t game_api = {};
memory_t memory = {};
platform_context_t platform_context = {};
thread_worker_t high_priority_workers[THREAD_HIGH_PRIORITY_COUNT] = {};
thread_worker_t low_priority_workers[THREAD_LOW_PRIORITY_COUNT] = {};

#if HOT_RELOAD
int main(void)
{
    DebugTimedBlock;

    platform_init();

    game_api.game_init(&memory);

    while(memory.is_running) {

        {
            DebugTimedBlockN("Platform Update");
            platform_update(&platform_context);
        }

        game_api.game_update_and_render(&memory);

        arena_clear(memory.frame_arena);

        check_and_reload_if_needed(&game_api, &memory.is_initialized);
    }

    game_api.game_shutdown(&memory);

    return 0;
}
#else

    #include "Game/game.h"

int main(void)
{
    DebugTimedBlock;

    platform_init();

    game_init(&memory);

    while(memory.is_running) {

        {
            DebugTimedBlockN("Platform Update");
            platform_update(&platform_context);
        }

        game_update_and_render(&memory);

        arena_clear(memory.frame_arena);
    }

    game_shutdown(&memory);

    return 0;
}
#endif
