/**
 * Generates static arrays by reading implementation files (.cpp) files and parses functions with a predefined macro
 * that expands into nothing (where the argument for the macro is the card id or something). The array is then filled
 * with function pointers implemented in the impl.cpp file.
 *
 * NO SECURITY GUARANTEES!!!
 *
 * FIXME: Will segfault if you try to export more event_handlers than defined in enum.
 *
 * This is supposed to be run every time the project is compiled (which probably means running it from CMake or through
 * crt0 constructor with self-recompilation).
 *
 * Do _NOT_ use this as is, this is bad even as an example.
 *
 */

#include <cassert>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <variant>
#include <vector>

#include "Game/Event/event_queue.h"

// TODO: use stb tokenizer instead
#include "tokenizer.cpp"

#define ARRLEN(arr) (sizeof(arr) / sizeof((arr)[0]))

#include "Core/types.h"

// NOTE: Maybe use <filesystem>???
#define ASSETS_FOLDER "../src/Game/Assets/"
#define CARD_FOLDER   "../src/Game/Card/"
#define PLAYER_FOLDER "../src/Game/Player/"
#define EVENT_FOLDER  "../src/Game/Event/"
/**
 * Add entries to process here, in the following format:
 * { "dest_file", "file_to_parse", "array_name" }
 */
static const char *options[3][3] = {
    {},
    {
     CARD_FOLDER "card_pfn_tbl_generated.cpp",
     CARD_FOLDER "card_pfn.cpp",
     "static card_effect_pfn card_function_table[256] = {\n", },
    { EVENT_FOLDER "event_pfn_tbl_generated.cpp",
     EVENT_FOLDER "event_pfn.cpp",
     "static const event_handler_pfn event_handlers[EVENT_COUNT] = {\n" }
};
static constexpr int opt_len = ARRLEN(options);

struct function_t {
    std::variant<int, std::string> id = -1;
    std::string name = "nullptr";
};

static function_t card_function_table[MAX_CARDS];
static function_t event_function_table[EVENT_COUNT];

static std::vector<function_t> get_exported_functions_for_cards(tokenizer *tokenizer)
{
    std::vector<function_t> Result;

    token tok = tokenizer->next();
    while(tok.type != TOKEN_TYPE::EndOfFile) {

        // Detect EXPORT
        if(tok.type == TOKEN_TYPE::Identifier && tok.text == "EXPORT") {
            token lp = tokenizer->next();
            if(lp.type != TOKEN_TYPE::LParen) {
                tok = tokenizer->next();
                // assert(!"Wrongly formatted .cpp file. Format: EXPORT(X).");
                continue;
            }

            std::variant<int, std::string> num_or_string;

            token thing_inside_export;
            thing_inside_export = tokenizer->next();

            if(thing_inside_export.type == TOKEN_TYPE::Number) {
                num_or_string = std::stoi(thing_inside_export.text);

                token right_paren = tokenizer->next();
                if(right_paren.type != TOKEN_TYPE::RParen) {
                    tok = tokenizer->next();
                    continue;
                }

                // Parse until we find "void".
                token t2 = tokenizer->next();
                while(!(t2.type == TOKEN_TYPE::Identifier && t2.text == "void") && t2.type != TOKEN_TYPE::EndOfFile) {
                    t2 = tokenizer->next();
                }

                if(t2.type == TOKEN_TYPE::EndOfFile) break;

                token fname = tokenizer->next();
                if(fname.type == TOKEN_TYPE::Identifier) {
                    // NOTE: The variable.
                    int the_int = get<int>(num_or_string);
                    card_function_table[the_int] = { .id = the_int, .name = fname.text };
                }
            }
        }
        tok = tokenizer->next();
    }
    return Result;
}

static std::vector<function_t> get_exported_functions_for_events(tokenizer *tokenizer)
{
    std::vector<function_t> Result;

    token tok = tokenizer->next();
    while(tok.type != TOKEN_TYPE::EndOfFile) {

        // Detect EXPORT
        if(tok.type == TOKEN_TYPE::Identifier && tok.text == "EXPORT") {
            token lp = tokenizer->next();
            if(lp.type != TOKEN_TYPE::LParen) {
                tok = tokenizer->next();
                // assert(!"Wrongly formatted .cpp file. Format: EXPORT(X).");
                continue;
            }

            std::variant<int, std::string> num_or_string;

            token thing_inside_export;
            thing_inside_export = tokenizer->next();

            if(thing_inside_export.type == TOKEN_TYPE::Identifier) { // Probably an enum inside.
                num_or_string = std::string(thing_inside_export.text);
                if(get<std::string>(num_or_string) == "__event") continue;

                token right_paren = tokenizer->next();
                if(right_paren.type != TOKEN_TYPE::RParen) {
                    tok = tokenizer->next();
                    continue;
                }

                // Parse until "void".
                token t2 = tokenizer->next();
                while(!(t2.type == TOKEN_TYPE::Identifier && t2.text == "void") && t2.type != TOKEN_TYPE::EndOfFile) {
                    t2 = tokenizer->next();
                }

                if(t2.type == TOKEN_TYPE::EndOfFile) break;

                // Next identifier is the function name
                token fname = tokenizer->next();
                if(fname.type == TOKEN_TYPE::Identifier) {
                    // NOTE: The other variable.
                    std::string the_other_variable = get<std::string>(num_or_string);
                    // NOTE: The enum.
                    EVENT the_final_enum_really_promise_maybe;
                    bool this_is_a_bool =
                        event_id_from_string(the_other_variable.c_str(), &the_final_enum_really_promise_maybe);
                    assert(this_is_a_bool);
                    event_function_table[the_final_enum_really_promise_maybe] = {
                        .id = the_other_variable.c_str(),
                        .name = fname.text,
                    };
                }
            }
        }

        tok = tokenizer->next();
    }

    return Result;
}

const std::string read_file(const char *file)
{
    std::string Result;
    FILE *FileHandle = fopen(file, "r");
    if(FileHandle) {
        fseek(FileHandle, 0, SEEK_END);
        short len;

        len = ftell(FileHandle);
        Result.reserve(ftell(FileHandle));
        fseek(FileHandle, 0, SEEK_SET);

        char *str = (char *)malloc(len);
        fread(str, len, (size_t)len, FileHandle);
        Result = str;
        free(str);

        fclose(FileHandle);
    }

    return Result;
}

void backup_file(const char *file_to_backup)
{
    // TODO: install signal handler, a goto or exceptions instead of this.
    std::string backup = read_file(file_to_backup);
    std::string new_filename = std::string(file_to_backup) + std::string(".bak");
    const char *backup_name = new_filename.c_str();
    FILE *bak_handle = fopen(backup_name, "w");
    fprintf(bak_handle, "%s", backup.c_str());
}

void generate_card_tbl(const char *options[])
{
    enum { DEST_FILE, FILE_TO_PARSE, ARR_NAME };
    const char *array_name = options[ARR_NAME];
    const char *destination_filename = options[DEST_FILE];
    const char *input_file = options[FILE_TO_PARSE];

    backup_file(input_file);

    FILE *file = fopen(destination_filename, "w+");
    std::string file_content = read_file(input_file);
    tokenizer tokenizer{ file_content };
    auto functions = get_exported_functions_for_cards(&tokenizer);

    if(file) {
        fprintf(file, "/**\n * THIS FILE IS AUTOMATICALLY GENERATED AT COMPILATION\n */\n\n");
        fprintf(file, "%s", array_name);
        for(int i = 0; i < MAX_CARDS; i++) {
            if(get<int>(card_function_table[i].id) != -1)
                fprintf(file, "    [%d] = %s,\n", i, card_function_table[i].name.c_str());
            else
                fprintf(file, "    [%d] = nullptr,\n", i);
        }
        fprintf(file, "};\n");
        fclose(file);
    } else {
        fprintf(stderr, "Could not open '%s'\n", destination_filename);
    }
}

void generate_event_tbl(const char *options[])
{
    enum { DEST_FILE, FILE_TO_PARSE, ARR_NAME };
    const char *array_name = options[ARR_NAME];
    const char *destination_filename = options[DEST_FILE];
    const char *input_file = options[FILE_TO_PARSE];

    backup_file(input_file);

    FILE *file = fopen(destination_filename, "w+");
    std::string file_content = read_file(input_file);
    tokenizer tokenizer{ file_content };
    auto functions = get_exported_functions_for_events(&tokenizer);

    if(file) {
        fprintf(file, "/**\n * THIS FILE IS AUTOMATICALLY GENERATED AT COMPILATION\n */\n\n");
        fprintf(file, "%s", array_name);
        for(int i = 0; i < EVENT_COUNT; i++) {
            auto res = std::get_if<std::string>(&event_function_table[i].id);
            if(res) {
                fprintf(
                    file,
                    "    [%s] = %s,\n",
                    get<std::string>(event_function_table[i].id).c_str(),
                    event_function_table[i].name.c_str());
            } else {
                fprintf(file, "    [%s] = nullptr,\n", enum_to_str((EVENT)i)); // unnecessary function.
            }
        }
        fprintf(file, "};\n");
        fclose(file);
    } else {
        fprintf(stderr, "Could not open '%s'\n", destination_filename);
    }
}

typedef void (*table_generator_pfn)(const char **);
static table_generator_pfn table_generators[opt_len] = {
    nullptr,
    generate_card_tbl,
    generate_event_tbl,
};

int main(int argc, char *argv[])
{
    int opt = argc > 1 ? atoi(argv[1]) : 99;

    if(argc > opt_len) {
        goto print_help_and_exit;
    }

    if(opt > 0 && opt <= opt_len) {
        switch(opt) {
        case 1: generate_card_tbl(options[opt]); break;
        case 2: generate_event_tbl(options[opt]); break;
        }
    } else if(opt == 0) {
        for(int i = 1; i < opt_len; i++) {
            table_generator_pfn generator = table_generators[i];
            generator(options[i]);
        }
    } else {
        goto print_help_and_exit;
    }

    return 0;

print_help_and_exit:
    printf("usage: <code_gen> [options]\n");
    printf("                  0: generate all\n");
    printf("                  1: generate card pfn table\n");
    printf("                  2: generate event pfn table\n");
    return 1;
}
