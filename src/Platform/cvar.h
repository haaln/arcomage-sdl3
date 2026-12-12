#ifndef CVAR_H
#define CVAR_H

#include "Core/types.h"

// TODO: Later on, its probably worth moving to using a hash-table for cvar lookups instead of a
// linked list (at around ~200+ cvars)

// TODO: add this to meta programming and automatically register cvars from within the source code.
// Might help later for automatically registering stuff

#define CVAR

struct arena_t;
struct memory_t;

typedef enum CVAR_TYPE {
    CVAR_INT,
    CVAR_BOOL,
    CVAR_FLOAT,
    CVAR_STRING,

    CVAR_TYPE_COUNT,
} CVAR_TYPE;

typedef struct cvar_t {
    char *name;

    union {
        char *cvar_string;
        double cvar_f64;
        long cvar_i64;
        bool cvar_bool;
    };

    CVAR_TYPE type;

    bool should_save;
    bool _reserved[3];

    struct cvar_t *next;
} cvar_t;

#define CVAR_DEFAULT_FILE "config.cfg"

bool cvar_register(cvar_t var);
bool cvar_set(const char *variable, void *value);

void cvar_set_save(const char *cvar_name, bool should_save);

void cvar_init(cvar_t *cvar, struct arena_t *allocator, const char *filename);

float cvar_variable(const char *variable);
char *cvar_variable_string(const char *variable);
char *cvar_autocomplete(char *partial);
bool cvar_execute(void);
cvar_t *cvar_find(const char *name);
bool cvar_print_all(struct memory_t *memory, int argc, char **argv);
cvar_t *cvar_get(void);
bool cmd_load_file(struct memory_t *memory, int argc, char **argv);

void cvar_inspect(const char *name);

bool cvar_write_to_file(const char *filename);
bool cvar_load_from_file(const char *filename);

#endif // !CVAR_H
