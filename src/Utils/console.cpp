#include "console.h"
#include "Core/StdAfx.h"

#include "Platform/global_memory.h"
#include "Platform/sdl_platform.h"

static i32 tokenize(char *input, char **argv_out);

void console_t::rows::clear()
{
    memset(buffer, 0, CONSOLE_PROMPT_LENGTH);
    count = 0;
}

void console_t::write_console(const char *fmt, ...)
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

    rows[current_line].count = copy_len;
    memcpy(rows[current_line].buffer, temp, copy_len);
    rows[current_line].buffer[copy_len] = '\0';

    memset(prompt, 0, CONSOLE_PROMPT_LENGTH);
    current_line = (current_line + 1) % CONSOLE_HISTORY_LENGTH;
    m_char_offset = 0;
}

void console_t::push()
{
    rows[current_line].count = strlen(prompt);
    memcpy(rows[current_line].buffer, prompt, rows[current_line].count);
    memset(prompt, 0, CONSOLE_PROMPT_LENGTH);
    current_line = (current_line + 1) % CONSOLE_HISTORY_LENGTH;
    m_char_offset = 0;
}

void console_t::clear()
{
    memset(prompt, 0, CONSOLE_PROMPT_LENGTH);
    m_char_offset = 0;
}

bool cmd_set_color(memory_t *, int, char **)
{
    // make console contain params?
    return true;
}

bool cls(memory_t *memory, int, char **)
{
    auto *console = &memory->console;
    for(i32 i = 0; i < CONSOLE_HISTORY_LENGTH; i++) {
        console->rows[i].clear();
    }
    console->clear();
    console->current_line = 0;
    return true;
}

bool print_cmd(memory_t *memory, int, char **)
{
    auto *console = &memory->console;
    for(i32 i = 0; i < console->command_count; i++) {
        // draw_debug_text(...)
    }
    return true;
}

bool cmd_quit(memory_t *memory, int, char **)
{
    memory->is_running = false;
    return true;
}

extern bool cmd_load_file(memory_t *, int, char **);
extern bool cvar_print_all(memory_t *, int, char **);

bool console_print_help(memory_t *memory, int, char **)
{
    for(i32 i = 0; i < memory->console.command_count; ++i) {
        memcpy(memory->console.prompt, memory->console.commands[i].name, strlen(memory->console.commands[i].name) + 1);
        memory->console.push();
    }
    return true;
}

void console_t::init(memory_t *memory)
{
    command_count = 0;
    this->m_memory = memory;

    font_size = 16;

    register_cmd("clear", cls);
    register_cmd("quit", cmd_quit);
    register_cmd("exec", cmd_load_file);
    register_cmd("cvar", cvar_print_all);
    register_cmd("help", console_print_help);
}

void console_t::register_cmd(const char *name, handler_pfn fn)
{
    if(command_count >= CONSOLE_MAX_COMMANDS) {
        // cant register more commands
        return;
    }

    for(int i = 0; i < command_count; i++) {
        if(strcmp(commands[i].name, name) == 0) {
            LOG_WARN("Console command '%s' already exists, ignoring.\n", name);
            return;
        }
    }

    commands[command_count] = { name, fn };
    command_count += 1;
}

bool console_t::execute()
{
    char *argv[CONSOLE_MAX_ARGS];
    char temp[CONSOLE_PROMPT_LENGTH];
    memcpy(temp, prompt, m_char_offset);
    temp[m_char_offset] = '\0';
    i32 argc = tokenize(temp, argv);

    const char *cmd_name = argv[0];

    for(int i = 0; i < command_count; i++) {
        if(strncmp(commands[i].name, cmd_name, m_char_offset) == 0) {
            return commands[i].fn(m_memory, argc, argv);
        }
    }

    char buf[CONSOLE_PROMPT_LENGTH] = {};
    memcpy(buf, prompt, CONSOLE_PROMPT_LENGTH);
    snprintf(prompt, CONSOLE_PROMPT_LENGTH, "Unrecognized command '%s'.", buf);
    m_char_offset = strlen(prompt);
    ASSERT(m_char_offset <= CONSOLE_PROMPT_LENGTH);
    return false;
}

void console_t::handle_input(keyboard_t *keyboard)
{
    for(i32 i = 0; i < keyboard->text_input_count; i++) {
        char ch = keyboard->text_input[i];

        if(m_char_offset < CONSOLE_PROMPT_LENGTH) {
            prompt[m_char_offset++] = ch;
        }
    }

    if(keyboard->hit_backspace && m_char_offset > 0) {
        prompt[--m_char_offset] = '\0';
    }
    if(keyboard->hit_return && m_char_offset > 0) {
        execute();
        push();
        clear();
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
