#include "cvar.h"

#include "Core/StdAfx.h"
#include "Platform/global.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// TODO: OOP Allocator
// TODO: Strings not allocated on cvar value

static cvar_t *g_cvars;
static cvar_t *g_cvar_last;
static i32 g_cvar_count;
static arena_t *g_allocator = NULL;
static char *g_filename = NULL;
// static char *cvar_null_string;

// Forward declarations
static bool strtobool(const char *str);
static const char *eat_space_and_equals(const char *s);
static void trim_trailing(char *s);
static bool parse_value(const char *input, char *out_value, size_t out_size);
static cvar_t *cvar_find_last_chain();

static char *cvar_string_dup(const char *value)
{
    if(!value) value = "";
    size_t len = strlen(value) + 1;
    char *copy = (char *)arena_alloc(g_allocator, len);
    if(!copy) return NULL;
    memcpy(copy, value, len);
    return copy;
}
//

static cvar_t *cvar_find_last_chain()
{
    if(!g_cvars) {
        cvar_t *cvar = (cvar_t *)arena_alloc(g_allocator, sizeof(cvar_t));
        g_cvars = cvar;
        return g_cvars;
    }

    cvar_t *cvar = g_cvars;
    cvar_t *last = cvar;

    assert(cvar && "Called cvar_find_last_chain() when g_cvar is NULL. You need to initialize CVARS with cvar_init()");

    while((cvar = cvar->next))
        last = cvar;
    // ;

    return last;
}

bool cvar_register(cvar_t var)
{
    if(!g_allocator) {
        LOG_ERROR("cvar_register() called before cvar_init()\n");
        return false;
    }

    if(cvar_find(var.name)) {
        return false;
    }

    cvar_t *cvar = (cvar_t *)arena_alloc(g_allocator, sizeof(cvar_t));
    if(!cvar) return false;

    cvar->type = var.type;
    cvar->should_save = var.should_save;
    cvar->name = cvar_string_dup(var.name);

    switch(var.type) {
    case CVAR_INT: cvar->cvar_i64 = var.cvar_i64; break;
    case CVAR_FLOAT: cvar->cvar_f64 = var.cvar_f64; break;
    case CVAR_BOOL: cvar->cvar_bool = var.cvar_bool; break;
    case CVAR_STRING: cvar->cvar_string = cvar_string_dup(var.cvar_string); break;
    default: LOG_ERROR("Invalid cvar type %d\n", (i32)var.type); return false;
    }

    if(!g_cvars) {
        g_cvars = cvar;
    } else {
        cvar_find_last_chain()->next = cvar;
    }

    g_cvar_count++;
    g_cvar_last = cvar;

    return true;
}

bool cvar_set(const char *name, void *value)
{
    cvar_t *cvar = cvar_find(name);

    if(!cvar) {
        LOG_WARN("Attempted to set value on non-existent cvar, ignoring\n");
        return false;
    }

    if(!cvar->name) {
        cvar->name = cvar_string_dup(name);
    }

    switch(cvar->type) {
    case CVAR_INT: memcpy(&cvar->cvar_i64, value, sizeof(cvar->cvar_i64)); break;
    case CVAR_FLOAT: memcpy(&cvar->cvar_f64, value, sizeof(cvar->cvar_f64)); break;
    case CVAR_BOOL: memcpy(&cvar->cvar_bool, value, sizeof(cvar->cvar_bool)); break;
    case CVAR_STRING: cvar->cvar_string = cvar_string_dup(*(const char **)value); break;
    default: LOG_ERROR("Invalid cvar type %d\n", (i32)cvar->type); return false;
    }

    return true;
}

f32 cvar_variable(const char *variable)
{
    cvar_t *cvar = cvar_find(variable);
    if(!cvar) return 0.0F;

    switch(cvar->type) {
    case CVAR_INT: return (f32)cvar->cvar_i64;
    case CVAR_FLOAT: return (f32)cvar->cvar_f64;
    case CVAR_BOOL: return cvar->cvar_bool ? 1.0F : 0.0F;
    case CVAR_STRING: return cvar->cvar_string ? (f32)atof(cvar->cvar_string) : 0.0F;
    default: return 0.0F;
    }
}

char *cvar_variable_string(const char *variable)
{
    cvar_t *cvar = cvar_find(variable);
    return cvar && cvar->type == CVAR_STRING ? cvar->cvar_string : NULL;
}

char *cvar_autocomplete(char *partial)
{
    cvar_t *cvar;
    i32 len;

    len = strlen(partial);

    if(!len) return NULL;

    // exact match
    for(cvar = g_cvars; cvar; cvar = cvar->next)
        if(!strcmp(partial, cvar->name)) return cvar->name;

    // partial match
    for(cvar = g_cvars; cvar; cvar = cvar->next)
        if(!strncmp(partial, cvar->name, len)) return cvar->name;

    return NULL;
}

bool cvar_execute(void)
{
    // this should get a global LUT with functions for the console to execute
    // NOTE: should we associate methods with cvars? (i.e. OOP)
    return true;
}

bool cvar_load_from_file(const char *filename)
{
    FILE *file = fopen(filename, "r");
    if(!file) return false;

    char line[1024];
    int line_number = 0;
    bool success = true;

    while(fgets(line, sizeof(line), file)) {
        line_number++;
        trim_trailing(line);

        char *comment = strpbrk(line, "#//");
        if(comment) *comment = '\0'; // strip comments

        char *p = line;
        p = (char *)eat_space_and_equals(p);
        if(*p == '\0') continue; // empty line

        // Extract cvar name
        char cvar_name[128] = { 0 };
        char *name_end = cvar_name;
        while(*p && !isspace((unsigned char)*p) && name_end < cvar_name + sizeof(cvar_name) - 1) {
            *name_end++ = *p++;
        }
        *name_end = '\0';

        p = (char *)eat_space_and_equals(p);
        if(*p == '\0') {
            LOG_WARN("Missing value for cvar '%s' on line %d\n", cvar_name, line_number);
            continue;
            continue;
        }

        // Parse value (supports quoted strings)
        char value_str[512] = { 0 };
        if(!parse_value(p, value_str, sizeof(value_str))) {
            LOG_WARN("Failed to parse value on line %d\n", line_number);
            continue;
        }

        // Now try to find existing cvar
        cvar_t *cvar = cvar_find(cvar_name);

        if(cvar) {
            // Update existing cvar based on its type
            switch(cvar->type) {
            case CVAR_INT: {
                char *endptr;
                long val = strtol(value_str, &endptr, 10);
                if(*endptr == '\0' || isspace(*endptr)) {
                    cvar->cvar_i64 = val;
                } else {
                    LOG_WARN("Expected integer for '%s', got '%s' (line %d)\n", cvar_name, value_str, line_number);
                }
            } break;

            case CVAR_FLOAT: {
                char *endptr;
                double val = strtod(value_str, &endptr);
                if(*endptr == '\0' || isspace(*endptr)) {
                    cvar->cvar_f64 = val;
                } else {
                    LOG_WARN("Expected float for '%s', got '%s' (line %d)\n", cvar_name, value_str, line_number);
                }
            } break;

            case CVAR_STRING: cvar->cvar_string = cvar_string_dup(value_str); break;

            case CVAR_BOOL: cvar->cvar_bool = strtobool(value_str); break;

            default: assert(!"Invalid cvar type");
            }
        } else {

            cvar_t var = {0};
            i32 len = (i32)strlen(value_str);

            if(len > 0 && value_str[len - 1] == 'F') {
                // float
                char *endptr;
                var = (cvar_t){
                    .name = cvar_name, .cvar_f64 = strtod(value_str, &endptr), .type = CVAR_FLOAT, .should_save = true
                };
            } else if(*p == '"') {
                // string
                var = (cvar_t){ .name = cvar_name, .cvar_string = value_str, .type = CVAR_STRING, .should_save = true };
            } else if(strncmp(value_str, "true", 6) == 0 || strncmp(value_str, "false", 7) == 0) {
                // bool
                var = (cvar_t){ .name = cvar_name, .cvar_bool = strtobool(value_str), .type = CVAR_BOOL, .should_save = true };
            } else {
                // int
                char *endptr;
                var = (cvar_t){
                    .name = cvar_name, .cvar_i64 = strtol(value_str, &endptr, 10), .type = CVAR_INT, .should_save = true
                };
            }

            cvar_register(var);
        }
    }

    fclose(file);
    return success;
}

bool cvar_write_to_file(const char *filename)
{
    FILE *file = fopen(filename, "w");
    if(!file) return false;

    cvar_t *cvar;
    i32 result = 0;
    for(cvar = g_cvars; cvar; cvar = cvar->next) {
        if(cvar->should_save) {
            switch(cvar->type) {
            case CVAR_INT: result |= fprintf(file, "%s = %ld\n", cvar->name, cvar->cvar_i64); break;
            case CVAR_FLOAT: result |= fprintf(file, "%s = %.1fF\n", cvar->name, cvar->cvar_f64); break;
            case CVAR_STRING: result |= fprintf(file, "%s = \"%s\"\n", cvar->name, cvar->cvar_string ? cvar->cvar_string : ""); break;
            case CVAR_BOOL: result |= fprintf(file, "%s = %s\n", cvar->name, cvar->cvar_bool ? "true" : "false"); break;
            default: assert(!"Unknown CVAR type"); break;
            }
        }
    }
    fclose(file);
    return result == 0 ? true : false;
}

/**
 * TODO: This should look for a cvar and return it, and if it doesn't exist it should create it.
 */
cvar_t *cvar_find(const char *name)
{
    cvar_t *cvar = NULL;

    for(cvar = g_cvars; cvar; cvar = cvar->next)
        if(cvar->name && !strcmp(cvar->name, name)) return cvar;

    return cvar;
}

void cvar_init(cvar_t *cvar, arena_t *allocator, const char *filename)
{
    g_cvars = cvar;
    g_allocator = allocator;
    g_filename = (char *)filename;

    cvar_load_from_file(filename);

    cvar_t *width = cvar_find("width");
    cvar_t *height = cvar_find("height");
    if(!height || !width) {
        cvar_t width = {
            .name = (char *)"width",
            .cvar_f64 = 800.0F,
            .type = CVAR_FLOAT,
            .should_save = true,
        };
        cvar_register(width);
        cvar_t height = {
            .name = (char *)"height",
            .cvar_f64 = 600.0F,
            .type = CVAR_FLOAT,
            .should_save = true,
        };
        cvar_register(height);
    }

#ifndef NDEBUG
    cvar_t *coredump = cvar_find("coredump");
    if(!coredump) {
        cvar_register((cvar_t){
            .name = (char *)"coredump",
            .cvar_bool = true,
            .type = CVAR_BOOL,
            .should_save = true,
        });
    }
#endif
}

/**
 * Prints all current CVARS.
 * TODO: This should print to console (currently prints to stdout).
 */
bool cvar_print_all(memory_t *memory, int argc, char **argv)
{
    (void)memory;
    (void)argc;
    (void)argv;

    cvar_t *cvar;

    LOG_INFO("CVARS: (total: %d)\n", g_cvar_count);

    for(cvar = g_cvars; cvar; cvar = cvar->next) {
        switch(cvar->type) {
        case CVAR_INT: LOG_INFO("%s = %d\n", cvar->name, cvar->cvar_i64); break;
        case CVAR_FLOAT: LOG_INFO("%s = %.1f\n", cvar->name, cvar->cvar_f64); break;
        case CVAR_STRING: LOG_INFO("%s = %s\n", cvar->name, cvar->cvar_string ? cvar->cvar_string : ""); break;
        case CVAR_BOOL: LOG_INFO("%s = %s\n", cvar->name, cvar->cvar_bool ? "true" : "false"); break;
        default: assert(!"Unknown CVAR type"); break;
        }
    }
    return true;
}

// TODO: This should print to console (currently prints to stdout).
void cvar_inspect(const char *name)
{
    cvar_t *cvar = cvar_find(name);
    LOG_INFO("name = %s\n", cvar->name);
    char buf[8] = {0};
    switch(cvar->type) {
    case CVAR_INT: {
        sprintf(buf, "%s", "i64");
        LOG_INFO("value (%s) = %d\n", buf, cvar->cvar_i64);
        break;
    }
    case CVAR_FLOAT: {
        sprintf(buf, "%s", "f64");
        LOG_INFO("value (%s) = %f\n", buf, cvar->cvar_f64);
        break;
    }
    case CVAR_STRING: {
        sprintf(buf, "%s", "char *");
        LOG_INFO("value (%s) = %s\n", buf, cvar->cvar_string);
        break;
    }
    default: assert(!"Unknown CVAR type"); break;
    }

    LOG_INFO("should_save = %s\n", cvar->should_save ? "true" : "false");
}

cvar_t *cvar_get(void)
{
    return g_cvars;
}

static const char *eat_space_and_equals(const char *s)
{
    while((*s && isspace((unsigned char)*s)) || *s == '=')
        s++;
    return s;
}

static void trim_trailing(char *s)
{
    char *end = s + strlen(s);
    while(end > s && isspace((unsigned char)*(end - 1)))
        end--;
    *end = '\0';
}

static bool parse_value(const char *input, char *out_value, size_t out_size)
{
    input = eat_space_and_equals(input);

    if(*input == '"') {
        // Quoted string
        input++;
        char *dst = out_value;
        const char *src = input;
        while(*src && *src != '"') {
            if(*src == '\\' && src[1]) {
                src++;
                if(*src == 'n')
                    *dst++ = '\n';
                else if(*src == 't')
                    *dst++ = '\t';
                else if(*src == '"')
                    *dst++ = '"';
                else if(*src == '\\')
                    *dst++ = '\\';
                else
                    *dst++ = *src; // pass through
            } else {
                *dst++ = *src;
            }
            src++;
            if((size_t)(dst - out_value) >= out_size - 1) break;
        }
        *dst = '\0';
        if(*src == '"') src++; // skip closing quote
        return true;
    } else {
        // Unquoted (until space or end of line)
        const char *end = input;
        while(*end && !isspace((unsigned char)*end))
            end++;
        size_t len = end - input;
        if(len >= out_size) len = out_size - 1;
        memcpy(out_value, input, len);
        out_value[len] = '\0';
        return true;
    }
}

static bool strtobool(const char *str)
{
    return strcmp(str, "true") == 0;
}

void cvar_set_save(const char *cvar_name, bool should_save)
{
    cvar_t *cvar = cvar_find(cvar_name);
    if(!cvar) {
        LOG_WARN("CVAR '%s' does not exist, ignoring.\n", cvar_name);
        return;
    }

    cvar->should_save = should_save;
}

bool cmd_load_file(memory_t *memory, int argc, char **argv)
{
    if(argc == 1) {
        // print usage
        return false;
    }

    return cvar_load_from_file(argv[1]);
}
