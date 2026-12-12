#include "event_queue.h"

#include "Core/StdAfx.h"

#include <string.h>

static eventlist_t *g_events = NULL;
static event_t s_polled_event;

eventlist_t *create_event_list(arena_t *arena_allocator)
{
    eventlist_t *list = (eventlist_t *)arena_alloc(arena_allocator, sizeof(eventlist_t));
    events_init(list);
    event_clear(list);
    return list;
}

/**
 * Sets internal eventlist to be used without forcing callers to carry the queue.
 */
void events_init(eventlist_t *events)
{
    g_events = events;
}

void event_push(event_t event)
{
    ASSERT(g_events && "event_push() called before events_init()");

    if(!g_events) return;

    if(g_events->count >= MAX_EVENTS) {
        LOG_ERROR("Event queue is full (%d events); dropping event %d\n", MAX_EVENTS, (i32)event.type);
        ASSERT(!"Event queue overflow");
        return;
    }

    g_events->events[g_events->tail] = event;
    g_events->tail = (u16)((g_events->tail + 1) % MAX_EVENTS);
    g_events->count++;
}

event_t *event_poll(eventlist_t *events)
{
    ASSERT(!g_events || (events == g_events && "Polling a different event queue than the one events are pushed to"));

    if(events->count == 0) return NULL;

    // Copy before handing the event to the caller: handlers are allowed to push new events while processing.
    s_polled_event = events->events[events->head];
    events->head = (u16)((events->head + 1) % MAX_EVENTS);
    events->count--;

    if(events->count == 0) {
        events->head = 0;
        events->tail = 0;
        memset(events->events, 0, sizeof(events->events));
    }

    return &s_polled_event;
}

// NOTE: Alternative with channels instead of global queue.
// event_t *event_poll(EVENT_CHANNEL channel)
// {
//     eventlist_t *events = g_events[channel];
//
//     if(events->count > events->head) {
//         event_t *result = &events->events[events->head];
//         events->head++;
//         return result;
//     }
//     event_clear(events);
//     return NULL;
// }
// void event_push(EVENT_CHANNEL channel, event_t event)
// {
//     eventlist_t *events = g_events[channel];
//
//     if(events->count < MAX_EVENTS) {
//         events->events[events->count] = event;
//         events->count++;
//     }
// }

event_t event_pop(eventlist_t *events)
{
    if(events->count > 0) {
        event_t event = events->events[events->head];
        events->head = (u16)((events->head + 1) % MAX_EVENTS);
        events->count--;
        if(events->count == 0) {
            events->head = 0;
            events->tail = 0;
        }
        return event;
    }
    event_t empty = {0};
    return empty;
}

void event_clear(eventlist_t *events)
{
    memset(events, 0, sizeof(eventlist_t));
}

bool event_empty(eventlist_t *events)
{
    return events->count == 0;
}
