#include "Core/arena.h"
#include "Core/pool.h"
#include "Core/types.h"
#include "Game/Event/event_queue.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_event_queue(void)
{
    eventlist_t list = {0};
    events_init(&list);
    event_clear(&list);

    for (i32 i = 0; i < MAX_EVENTS; i++) {
        event_t event = { .type = GAME_WIN, .DATA = { .param1 = (u32)i } };
        event_push(event);
    }

    assert(!event_empty(&list));

    for (i32 i = 0; i < MAX_EVENTS; i++) {
        event_t *event = event_poll(&list);
        assert(event != NULL);
        assert(event->DATA.param1 == (u32)i);
    }

    assert(event_poll(&list) == NULL);
    assert(event_empty(&list));

    // Exercise head/tail wrapping with push/poll interleaving.
    for (i32 i = 0; i < MAX_EVENTS * 3; i++) {
        event_t event = { .type = GAME_WIN, .DATA = { .param1 = (u32)i } };
        event_push(event);
        event_t *polled = event_poll(&list);
        assert(polled != NULL);
        assert(polled->DATA.param1 == (u32)i);
    }

    printf("event queue: ok\n");
}

static void test_arena(void)
{
    arena_t *arena = arena_init(4096, NULL, 16);
    assert(arena != NULL);

    void *a = arena_alloc(arena, 16);
    void *b = arena_alloc(arena, 3);
    assert(a != NULL);
    assert(b != NULL);
    assert(((uintptr_t)a % 16) == 0);
    assert(((uintptr_t)b % 16) == 0);
    assert(a != b);

    arena_clear(arena);
    void *c = arena_alloc(arena, 16);
    assert(c == a);

    printf("arena: ok\n");
}

static void test_pool(void)
{
    u8 buffer[1024];
    pool_t *pool = pool_init(32, 16, buffer, sizeof(buffer), 8);
    assert(pool != NULL);

    void *a = pool_alloc(pool);
    void *b = pool_alloc(pool);
    assert(a != NULL);
    assert(b != NULL);
    assert(a != b);

    pool_free(pool, a);
    void *c = pool_alloc(pool);
    assert(c == a);

    pool_free_all(pool);
    assert(pool->chunks_in_use == 0);

    printf("pool: ok\n");
}

int main(void)
{
    test_event_queue();
    test_arena();
    test_pool();
    return 0;
}
