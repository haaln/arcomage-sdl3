#ifndef UTIL_RELOAD
#define UTIL_RELOAD

/**
 * Utility for hot reloading. You need to manually add functions in library_api_t,
 * like in the provided example. Furthermore you should also create an 'unload_callback' and 'load_callback' function
 * inside the library if you want to preserve any temporary state.
 */

#include <time.h>

struct memory_t;

// Delay checking mtime by this amount
#define TIME_BUFFER 1

#define DECLARE_LIBRARY_FUNCTIONS(X)                                                                                   \
    X(int, load_callback, (memory_t *))                                                                                \
    X(int, unload_callback, ())                                                                                        \
    X(int, game_init, (memory_t * memory))                                                                             \
    X(void, game_update_and_render, (memory_t * memory))                                                               \
    X(void, game_render_debug_ui, (memory_t * memory))                                                                 \
    X(void, game_shutdown, (memory_t * memory))                                                                        \
    X(void, game_render, (memory_t *))

#define TYPEDEF_FUNC(ret, name, args) typedef ret(*name##_t) args;
DECLARE_LIBRARY_FUNCTIONS(TYPEDEF_FUNC)
#undef TYPEDEF_FUNC

typedef struct library_api_t {
    const char *filename;
    time_t last_modified;
    bool auto_reload_enabled;

    void *lib_handle;

#define STRUCT_MEMBER(ret, name, args) name##_t name;
    DECLARE_LIBRARY_FUNCTIONS(STRUCT_MEMBER)
#undef STRUCT_MEMBER
} library_api_t;

extern "C" {

#define LOAD_LIBRARY(name) int name(library_api_t *library, const char *file)
/**
 * The function expects you to add function signatures in library_api_t.
 * You must also add any functions to be added inside the load_library function
 * TODO: Add macro to automatically do this.
 */
LOAD_LIBRARY(load_library);

#define UNLOAD_LIBRARY(name) int name(library_api_t *library)
UNLOAD_LIBRARY(unload_library);

#define AUTO_RELOAD(name) int name(library_api_t *library, bool *is_initialized)
AUTO_RELOAD(check_and_reload_if_needed);
}
#endif // UTIL_RELOAD
