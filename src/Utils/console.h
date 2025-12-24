#ifndef CONSOLE_H
#define CONSOLE_H

#include "Core/types.h"

struct keyboard_t;
struct memory_t;

#define CONSOLE_PROMPT_LENGTH  128
#define CONSOLE_MAX_COMMANDS   128
#define CONSOLE_HISTORY_LENGTH 32
#define CONSOLE_MAX_ARGS       3

struct console_t {
    struct rows {
        i32 count;
        char buffer[CONSOLE_PROMPT_LENGTH];
        void clear();
    } rows[CONSOLE_HISTORY_LENGTH];

    typedef bool (*handler_pfn)(memory_t *, int argc, char *argv[]);
    struct console_cmd {
        const char *name;
        handler_pfn fn;
    } commands[CONSOLE_MAX_COMMANDS];

    char prompt[CONSOLE_PROMPT_LENGTH]; // Current linefeed.
    memory_t *m_memory;
    i32 current_line;  // Line where next text will be printed.
    i32 m_char_offset; // x offset for next character
    i32 prompt_line;   // Line for bottom of console.
    i32 command_count;
    bool is_open;
    i8 font_size = 8;
    enum COLOR : u8 { WHITE, RED, BLUE, GREEN } COLOR;

    void register_cmd(const char *name, handler_pfn fn);

    // Uses SDL defined scancodes. TODO: make platform agnostic.
    void handle_input(keyboard_t *keyboard);
    void init(memory_t *memory);
    // Push current line to history.
    void push();
    void write_console(const char *fmt, ...);
    void clear();
    bool execute();

    void reset_console();
};

#endif // !CONSOLE_H
