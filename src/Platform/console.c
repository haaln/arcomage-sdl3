#include "console.h"
#include "Core/StdAfx.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "Platform/global.h"
#include "Platform/sdl_platform.h"

static console_t *s_console;

static i32 tokenize(char *input, char **argv_out);

static void console_row_clear(console_row_t *row)
{
    memset(row->buffer, 0, CONSOLE_PROMPT_LENGTH);
    row->count = 0;
}

void con_write(const char *fmt, ...)
{
    char temp[CONSOLE_PROMPT_LENGTH];

    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(temp, sizeof(temp), fmt, args);
    va_end(args);

    if(len < 0) return;

    // Clamp length to buffer size
    i32 copy_len = len;
    if(copy_len >= CONSOLE_PROMPT_LENGTH) {
        copy_len = CONSOLE_PROMPT_LENGTH - 1;
    }

    s_console->rows[s_console->current_line].count = copy_len;
    memcpy(s_console->rows[s_console->current_line].buffer, temp, copy_len);
    s_console->rows[s_console->current_line].buffer[copy_len] = '\0';

    memset(s_console->prompt, 0, CONSOLE_PROMPT_LENGTH);
    s_console->current_line = (s_console->current_line + 1) % CONSOLE_HISTORY_LENGTH;
    s_console->char_offset = 0;
}

void con_push()
{
    s_console->rows[s_console->current_line].count = strlen(s_console->prompt);
    memcpy(
        s_console->rows[s_console->current_line].buffer,
        s_console->prompt,
        s_console->rows[s_console->current_line].count);
    memset(s_console->prompt, 0, CONSOLE_PROMPT_LENGTH);
    s_console->current_line = (s_console->current_line + 1) % CONSOLE_HISTORY_LENGTH;
    s_console->char_offset = 0;
}

void con_clear()
{
    memset(s_console->prompt, 0, CONSOLE_PROMPT_LENGTH);
    s_console->char_offset = 0;
}

bool cmd_set_color(memory_t *memory, int argc, char **argv)
{
    // make console contain params?
    return true;
}

bool cls(memory_t *memory, int argc, char **argv)
{
    for(i32 i = 0; i < CONSOLE_HISTORY_LENGTH; i++) {
        console_row_clear(&s_console->rows[i]);
    }

    con_clear();
    s_console->current_line = 0;

    return true;
}

bool print_cmd(memory_t *memory, int argc, char **argv)
{
    for(i32 i = 0; i < s_console->command_count; i++) {
        // draw_debug_text(...)
    }
    return true;
}

bool cmd_quit(memory_t *memory, int argc, char **argv)
{
    memory->is_running = false;
    return true;
}

extern bool cmd_load_file(memory_t *, int, char **);
extern bool cvar_print_all(memory_t *, int, char **);

bool console_print_help(memory_t *memory, int argc, char **argv)
{
    for(i32 i = 0; i < s_console->command_count; ++i) {
        memcpy(s_console->prompt, s_console->commands[i].name, strlen(s_console->commands[i].name) + 1);
        con_push();
    }

    return true;
}

void con_init(memory_t *memory)
{
    s_console = memory->console;
    s_console->memory = memory;

    s_console->command_count = 0;
    s_console->font_size = 16;

    con_register_cmd("clear", cls);
    con_register_cmd("quit", cmd_quit);
    con_register_cmd("exec", cmd_load_file);
    con_register_cmd("cvar", cvar_print_all);
    con_register_cmd("help", console_print_help);
}

void con_register_cmd(const char *name, handler_pfn fn)
{
    if(s_console->command_count >= CONSOLE_MAX_COMMANDS) {
        // cant register more commands
        return;
    }

    for(int i = 0; i < s_console->command_count; i++) {
        if(strcmp(s_console->commands[i].name, name) == 0) {
            LOG_WARN("Console command '%s' already exists, ignoring.\n", name);
            return;
        }
    }

    s_console->commands[s_console->command_count] = (console_cmd_t){ name, fn };
    s_console->command_count += 1;
}

bool con_execute(void)
{
    char *argv[CONSOLE_MAX_ARGS] = {0};
    char temp[CONSOLE_PROMPT_LENGTH + 1];
    i32 offset = s_console->char_offset;
    if(offset > CONSOLE_PROMPT_LENGTH) offset = CONSOLE_PROMPT_LENGTH;

    memcpy(temp, s_console->prompt, (size_t)offset);
    temp[offset] = '\0';
    i32 argc = tokenize(temp, argv);

    if(argc == 0 || !argv[0]) return false;

    const char *cmd_name = argv[0];

    for(int i = 0; i < s_console->command_count; i++) {
        if(strcmp(s_console->commands[i].name, cmd_name) == 0) {
            return s_console->commands[i].fn(s_console->memory, argc, argv);
        }
    }

    char buf[81] = {0};
    snprintf(buf, sizeof(buf), "%.80s", s_console->prompt);
    snprintf(s_console->prompt, CONSOLE_PROMPT_LENGTH, "Unrecognized command '%s'.", buf);
    s_console->char_offset = (i32)strlen(s_console->prompt);
    ASSERT(s_console->char_offset < CONSOLE_PROMPT_LENGTH);
    return false;
}

void con_handle_input(keyboard_t *keyboard)
{
    for(i32 i = 0; i < keyboard->text_input_count; i++) {
        char ch = keyboard->text_input[i];

        if(s_console->char_offset < CONSOLE_PROMPT_LENGTH - 1) {
            s_console->prompt[s_console->char_offset++] = ch;
            s_console->prompt[s_console->char_offset] = '\0';
        }
    }

    if(keyboard->hit_backspace && s_console->char_offset > 0) {
        s_console->prompt[--s_console->char_offset] = '\0';
    }
    if(keyboard->hit_return && s_console->char_offset > 0) {
        con_execute();
        con_push();
        con_clear();
    }
}

static i32 tokenize(char *input, char **argv_out)
{
    int argc = 0;

    while(*input && argc < CONSOLE_MAX_ARGS) {
        // skip spaces
        while(*input == ' ')
            input++;

        if(*input == 0) break;

        argv_out[argc++] = input;

        // find next space or end
        while(*input && *input != ' ')
            input++;

        if(*input == 0) break;

        // null terminate word
        *((char *)input) = 0;
        input++;
    }

    return argc;
}
