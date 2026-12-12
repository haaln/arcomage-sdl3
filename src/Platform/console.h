#ifndef CONSOLE_H
#define CONSOLE_H

#include "Core/types.h"

struct keyboard_t;
struct memory_t;

#define CONSOLE_PROMPT_LENGTH  128
#define CONSOLE_MAX_COMMANDS   128
#define CONSOLE_HISTORY_LENGTH 32
#define CONSOLE_MAX_ARGS       3

typedef bool (*handler_pfn)(struct memory_t *, int argc, char *argv[]);

typedef enum COLOR {
    WHITE,
    RED,
    BLUE,
    GREEN,
} COLOR;

typedef struct console_row_t {
    i32 count;
    char buffer[CONSOLE_PROMPT_LENGTH];
} console_row_t;

typedef struct console_cmd_t {
    const char *name;
    handler_pfn fn;
} console_cmd_t;

typedef struct console_t {
    console_row_t rows[CONSOLE_HISTORY_LENGTH];
    console_cmd_t commands[CONSOLE_MAX_COMMANDS];

    char prompt[CONSOLE_PROMPT_LENGTH]; // Current linefeed.
    struct memory_t *memory;
    i32 current_line; // Line where next text will be printed.
    i32 char_offset;  // x offset for next character
    i32 prompt_line;  // Line for bottom of console.
    i32 command_count;
    bool is_open;
    i8 font_size;
    COLOR color;
} console_t;

void con_register_cmd(const char *name, handler_pfn fn);
void con_handle_input(struct keyboard_t *keyboard);
void con_init(struct memory_t *memory);
void con_push(void);
void con_write(const char *fmt, ...);
void con_clear(void);
bool con_execute(void);

#endif
