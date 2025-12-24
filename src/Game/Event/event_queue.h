#ifndef EVENT_QUEUE_H
#define EVENT_QUEUE_H

// TODO: Refactor events to use channels.
// Unless specified events are pushed onto a mixed/global queue.
// NOTE: N+1 queue and N queue?

#include "Core/types.h"

#define MAX_EVENTS 16

#ifdef __cplusplus
extern "C" {
#endif

struct arena_t;
struct arena_t;

// Events are defined as X-macros because C++ is a very good language :)
typedef enum EVENT {
#define X(event) event,
#include "game_events.def"
#undef X
} EVENT;

// NOTE: We could probably get away with an 8-byte struct but it'd be for its own sake, and not very practical.
typedef struct event_t {
    EVENT type;
    // u32 param0;
    union {
        struct {
            u8 id;
            u8 slot;
            // u8 padding[6];
        } CARD;

        struct {
            u32 param1;
            u32 param2;
        } DATA;

        void *ptr;
    };
} event_t;

typedef struct eventlist_t {
    event_t events[MAX_EVENTS];
    u16 head;
    u16 tail;
    u16 count;
} eventlist_t;

typedef enum EVENT_CHANNEL {
    EVENT_CHANNEL_GAME,
    EVENT_CHANNEL_UI,
    EVENT_CHANNEL_AUDIO,
    EVENT_CHANNEL_COUNT,
} EVENT_CHANNEL;

// Rename this function.
eventlist_t *create_event_list(arena_t *arena_allocator);

/**
 * Polls for events inside the EventList. If every event has been processed then queue is automatically cleared;
 */
event_t *event_poll(eventlist_t *events);

/**
 * UNTESTED FUNCTION. meant to pop events from the top of the stack and give them back (replacing with an empty in its
 * place).
 */
event_t event_pop(eventlist_t *events);

/**
 * Clears the events inside the EventList. Note that event_poll() automatically clears events once they have been
 * processed. This is here should you want to clear it anyway for some reason.
 */
void event_clear(eventlist_t *events);

/**
 * Checks if the queue is empty.
 */
bool event_empty(eventlist_t *events);

/**
 * Pushes an event to the [global] queue
 *
 * Eventually we would need to expand the function to differentiate between types of channels (game,ui,audio). For now,
 * everything is inside one channel.
 */
void event_push(event_t event);

/**
 * Sets internal eventlist to be used without forcing callers to carry the queue.
 */
void events_init(eventlist_t *events);

// TODO: Please move me somewhere else. This is only used *once* (inside code_gen.cpp even).
#include "string.h"
static inline bool event_id_from_string(const char *s, EVENT *out)
{
#define X(name)                                                                                                        \
    if(strcmp(s, #name) == 0) {                                                                                        \
        *out = EVENT::name; /* To scope, or to no-scope? (360) */                                                      \
        return true;                                                                                                   \
    }
#include "../Event/game_events.def"
#undef X
    return false;
}

static inline const char *enum_to_str(EVENT event)
{
#define X(name)                                                                                                        \
    if(name == event) return #name;
#include "../Event/game_events.def"
#undef X
    return "";
}

} // !extern "C"
#endif // EVENT_QUEUE_H
