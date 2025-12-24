#ifndef CVAR_H
#define CVAR_H

// TODO: Later on, its probably worth moving to using a hash-table for cvar lookups instead of a
// linked list (at around ~200+ cvars)
// static cvar_t *cvar_bucket[MAX_INDEX];
// i32 hash_index = cvar_get_hash(cvar->name);
// cvar_t *cvar = hashTable[hash_index]
// for cvar ; cvar ; cvar->next
//  if strcmp cvar->name, name
//    return cvar

// TODO: add this to meta programming and automatically register cvars from within the source code.
// Might help later for automatically registering stuff

// NOTE: I wonder if its worth making the codegen edit the
// .cpp file where this macro is used (after being put into a table/hash)
#define CVAR

struct arena_t;

#ifdef CXX_CLASS_IMPL
struct cvar_t {
    char *name;

    union {
        char *cvar_string;
        double cvar_f64;
        long cvar_i64;
        bool cvar_bool;
    } value;

    enum class TYPE {
        CVAR_INT,
        CVAR_BOOL,
        CVAR_FLOAT,
        CVAR_STRING,

        CVAR_TYPE_COUNT,
    } type;

    bool should_save;

    struct cvar_t *next;

    void set_value();
    void reg(cvar_t *var);
    // allocator

    // void init(/*allocator_t*/ *allocator, const char *filename = "config.cfg");
    cvar_t *find(const char *name);
    char *autocomplete(char *partial);
    bool execute(void);
    bool write_to_file(const char *filename = "config.cfg");
    bool load_from_file(const char *filename = "config.cfg");

    void set_save(const char *cvar_name, bool should_save);
    void print_all(void);
};

#else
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

bool cvar_register(cvar_t var);
bool cvar_set(const char *variable, void *value);

// bool cvar_set_value(const char *name, void *value); // or uintptr_t ?
void cvar_set_value(const char *cvar_name, char *cvar_string);
void cvar_set_value(const char *cvar_name, double cvar_f64);
void cvar_set_value(const char *cvar_name, long cvar_i64);

void cvar_set_save(const char *cvar_name, bool should_save);

void cvar_init(arena_t *allocator, const char *filename = "config.cfg");

float cvar_variable(const char *variable);
char *cvar_variable_string(const char *variable);
char *cvar_autocomplete(char *partial);
bool cvar_execute(void);
cvar_t *cvar_find(const char *name);
void cvar_print_all(void);
const cvar_t *cvar_get(void);

void cvar_inspect(const char *name);

bool cvar_write_to_file(const char *filename = "config.cfg");
bool cvar_load_from_file(const char *filename = "config.cfg");

#endif
#endif // !CVAR_H
