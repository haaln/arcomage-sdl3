#include "event_queue.h"

#include "Core/StdAfx.h"

#include <string.h>

#ifdef CXX_CLASS_IMPL
EventQueue::EventQueue();
EventQueue::~EventQueue();
void EventQueue::clear();
void EventQueue::push(Event *event);
Event EventQueue::pop();
Event *EventQueue::poll();
#else

static eventlist_t *g_events = nullptr;
// static eventlist_t *g_events[EVENT_CHANNEL_COUNT] = {};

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
    if(g_events->count < MAX_EVENTS) {
        g_events->events[g_events->count] = event;
        g_events->count++;
    }
}

event_t *event_poll(eventlist_t *events)
{
    if(events->count > events->head) {
        event_t *result = &events->events[events->head];
        events->head++;
        return result;
    }
    event_clear(events);
    return nullptr;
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
//     return nullptr;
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
        events->head = (events->head + 1) % MAX_EVENTS;
        events->count--;
        return event;
    }
    event_t empty = {};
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

#endif // CXX_CLASS_IMPL
