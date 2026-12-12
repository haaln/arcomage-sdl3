#include "reload.h"

#include "Core/debug.h"
#include "Core/types.h"

#include <stdio.h>

#ifdef _WIN32
    #include <windows.h>
#elif __linux__
    #include "reload.h"
    #include <dlfcn.h>
    #include <sys/stat.h>
#else
    #error "Unsupported platform"
#endif

#define BOLD "\x1B[1m"
#define RED  BOLD "\x1B[31m"
#define NRM  "\x1B[0m"
#define GRN  "\x1B[32m"
#define YEL  "\x1B[33m"

#ifdef _WIN32
typedef HMODULE lib_handle_t;
    #define LOAD_SYMBOL_IMPL(handle, name) GetProcAddress(handle, name)
#elif __linux__
// static struct timespec mod_time;
typedef void *lib_handle_t;
    #define LOAD_SYMBOL_IMPL(handle, name) dlsym(handle, name)
#else
    #error "Platform not supported"
#endif

#define LoadSymbolRequired(library, name)                                                                              \
    do {                                                                                                               \
        library->name = (name##_t)LOAD_SYMBOL_IMPL(library->lib_handle, #name);                                        \
        if(!library->name) {                                                                                           \
            fprintf(stderr, "[" RED "CRITICAL" NRM "] [%s] Could not find symbol %s\n", __FUNCTION__, dlerror());      \
            breakpoint();                                                                                              \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while(0);

#define LoadSymbolOptional(library, name)                                                                              \
    do {                                                                                                               \
        library->name = (name##_t)LOAD_SYMBOL_IMPL(library->lib_handle, #name);                                        \
        if(!library->name) {                                                                                           \
            fprintf(stderr, "[" YEL "WARN" NRM "] Optional symbol %s not found\n", #name);                             \
        }                                                                                                              \
    } while(0)

/**
 * loads library for all platforms, exits(1) if there are any errors
 * TODO: fix the flags for windows
 */
static int platform_load_dll(library_api_t *library, const char *file, int flags)
{
#ifdef _WIN32
    // TODO: need to convert const char* to LPCSTR
    lib_handle_t handle = LoadLibrary(file);
    if(handle == NULL) {
        fprintf(stderr, "Library dll %s not found\n", file);
        return 1;
    }
    library->lib_handle = handle;
#elif __linux__
    lib_handle_t handle = dlopen(file, flags);
    if(!handle) {
        fprintf(stderr, "[" RED "CRITICAL" NRM "] Could not load from library %s\n", dlerror());
        return 1;
    }
    library->lib_handle = handle;
#else
    #error "Platform not Supported"
#endif
    return 0;
}

static int platform_modify_mtime(library_api_t *library)
{
#ifdef _WIN32
    #error "NOT IMPLEMENTED"
#elif __linux__
    struct stat st;
    if(stat(library->filename, &st) == 0) {
        library->last_modified = st.st_mtim;
        return 0;
    }
    return 1;
#else
    #error "Platform not Supported"
#endif
}

AUTO_RELOAD(check_and_reload_if_needed)
{
    if(!library->auto_reload_enabled) return 0;

#ifdef _WIN32
    #error "NOT IMPLEMENTED"
#elif __linux__
    struct stat st;

    struct timespec ts;
    timespec_get(&ts, TIME_UTC);

    // get file attrs
    if(stat(library->filename, &st) == 0) {

        // has library changed? (nanosecond resolution avoids missing rapid saves)
        bool changed = st.st_mtim.tv_sec > library->last_modified.tv_sec ||
                       (st.st_mtim.tv_sec == library->last_modified.tv_sec &&
                        st.st_mtim.tv_nsec > library->last_modified.tv_nsec);
        if(changed) {

            // prevent spam reload
            if(ts.tv_sec > st.st_mtime + TIME_BUFFER) {
                fprintf(stdout, "[" GRN "INFO" NRM "] Detected game library changes; reloading...\n");
                *is_initialized = false;
                return load_library(library, library->filename);
            }
        }
    }
#else
    #error "Platform not supported"
#endif
    return 1;
}

LOAD_LIBRARY(load_library)
{
    if(library->lib_handle) {
        if(unload_library(library)) {
            fprintf(stderr, "[" RED "CRITICAL" NRM "] [%s] Could not unload library\n", __FUNCTION__);
            return 1;
        }
    }

    if(platform_load_dll(library, file, RTLD_NOW)) {
        return 1;
    }

    // insert LoadSymbolRequired(fn) here
    LoadSymbolOptional(library, unload_callback);
    LoadSymbolOptional(library, load_callback);
    LoadSymbolRequired(library, game_init);
    LoadSymbolRequired(library, game_update_and_render);
    LoadSymbolRequired(library, game_shutdown);
    // LoadSymbolRequired(library, game_render_debug_ui);
    // LoadSymbolRequired(library, game_render);

    platform_modify_mtime(library);

    return 0;
}

UNLOAD_LIBRARY(unload_library)
{
    if(library->lib_handle) {
        if(library->unload_callback && library->unload_callback() != 0) {
            fprintf(
                stderr,
                "[" RED "CRITICAL" NRM "] [%s] Could not call library unload callback function\n",
                __FUNCTION__);
            return 1;
        }
    }
    if(library->lib_handle && dlclose(library->lib_handle)) {
        return 1;
    }
    library->lib_handle = NULL;

    return 0;
}
