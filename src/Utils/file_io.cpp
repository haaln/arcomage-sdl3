#include "file_io.h"
#include "Core/StdAfx.h"

/**
 * Remember to free the string you get.
 */
string_t *read_file(const char *filename, StackAllocator *stack_allocator)
{
    string_t *result = nullptr;
    FILE *handle = fopen(filename, "r");

    if(handle) {
        fseek(handle, 0, SEEK_END);
        short len;

        len = ftell(handle);
        fseek(handle, 0, SEEK_SET);

        // memory: ... | result | result->data | ....
        void *mem = (void *)stack_allocator->allocate(len + sizeof(string_t));
        result = (string_t *)mem;
        result->data = (char *)result + 1;

        fread(result->data, len, (size_t)len, handle);

        fclose(handle);
    }

    return result;
}

/**
 * Remember to free the string you get.
 */
string_t *read_file(const char *filename, ArenaAllocator *arena_allocator)
{
    string_t *result = nullptr;
    FILE *handle = fopen(filename, "r");

    if(handle) {
        fseek(handle, 0, SEEK_END);
        short len;

        len = ftell(handle);
        fseek(handle, 0, SEEK_SET);

        // memory: ... | result | result->data | ....
        void *mem = (void *)arena_allocator->allocate(len + sizeof(string_t));
        result = (string_t *)mem;
        result->data = (char *)result + 1;

        fread(result->data, len, (size_t)len, handle);

        fclose(handle);
    }

    return result;
}

/**
 * Remember to free the string you get.
 */
string_t *read_file(const char *filename, arena_t *arena_allocator)
{
    string_t *result = nullptr;
    FILE *handle = fopen(filename, "r");

    if(handle) {
        fseek(handle, 0, SEEK_END);
        i64 len = 0;

        len = ftell(handle);
        fseek(handle, 0, SEEK_SET);

        // memory: ... | result | result->data | ....
        void *mem = (void *)arena_alloc(arena_allocator, len + sizeof(string_t));
        result = (string_t *)mem;
        result->data = (char *)result + 1;
        result->length = len;

        fread(result->data, len, (size_t)len, handle);

        fclose(handle);
    }

    return result;
}

// test code

#define STB_RECT_PACK_IMPLEMENTATION
#include "stb/stb_rect_pack.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

char *platform_get_next_file(const char *path);
const u8 *read_file(const char *filename, i32 file_size, arena_t *allocator);

/**
 * Reads all files inside a directory recursively and gets their metadata, later use that metadata to pack all the
 * images with stb_rect_pack into one big texture atlas and store the offsets to the sprites to disk using
 * metaprogramming.
 *
 * Current problems:
 *  - not working
 *  - you lose the offset information if you exit the program. it's never saved. and since you delete the other texture
 * files and make the atlas now you've lost everything
 *
void pack_textures()
{
    const char *path = "assets/textures/";
    const int width = 2048;
    const int height = 2048;
    const int num_nodes = width;
    int num_rects = 0;
    static stbrp_node nodes[width];
    static stbrp_rect rects[width];
    // FIXME: add allocator
    arena_t *allocator = NULL;

    // atlas.png
    while(char *filename = platform_get_next_file("../assets/textures")) {
        int file_size = 0;
        const u8 *fileData = read_file(filename, file_size, allocator);
        if(fileData) {
            int height;
            int width;
            int channels;
            stbi_info_from_memory(fileData, file_size, &height, &height, &channels);
            rects[num_rects++] = {
                .id = 0,
                .w = width,
                .h = height,
                .x = 0,
                .y = 0,
            };
            num_rects++;
        }
    }
    stbrp_context ctx = {};
    stbrp_init_target(&ctx, width, height, nodes, num_nodes);
    stbrp_pack_rects(&ctx, rects, num_rects);

    // atlas_gen.h
    FILE *file = fopen("atlas_gen.h", "a");
    if(file) {
        // delete the file
    }

    struct sprite_data {
        vec2_t atlas_offset;
        vec2_t size;
        vec2_t pivot_offset;
        i32 frame_count;
    };
    static struct sprite_data SPRITES[2000];
    i32 index = 0;
    static u8 pixels[width * height * 4];
    while(char *file_name = platform_get_next_file("assets/res/images*")) {
        if(!strstr(file_name, ".png")) {
            continue;
        }
        // filename is something like
        Words words = split_words(file_name);
        strtoupper(words.values[0]);
        char *enum_name = words.values[0];
        int frame_count = atoi(words.values[1]);
        int pivot_offset_x = atoi(words.values[2]);
        int pivot_offset_y = atoi(words.values[3]);

        int fileoffset = 0;
        memcpy(spritesfilebuffer + fileoffset, enumline, strlen(enumline));
        fileoffset += strlen(enumline);

        sprintf("%s,\n", enum_name);
        fprintf(file, "");

        int img_w, img_h, n_channels;
        const char *file_path = format_text("assets/textures/%s", file_name);
        char *sprite_pixels = (char *)stbi_load(file_path, &img_w, &img_h, &n_channels, 4);
        if(sprite_pixels) {
            const stbrp_rect &rect = rects[index++];
            const int col = rect.x * 4;

            for(i32 i = 0; i < img_h; i++) {
                const int atlas_row = (rect.y + i) * 4;
                const int sprite_row = i * 4 * img_w;
                memcpy(pixels + atlas_row + col, sprite_pixels + sprite_row, sizeof(char) * 4 * img_w);
            }
            // allocator->used = 0;
        }
    }
    stbi_write_png("assets/res/textureatlas.png", width, height, 4, pixels, 4);
    write_file("src/sprites.h", spritesfilebuffer, fileoffset);

    return;

cleanup:
    return;
}

// void strtupper(char *str)
// {
//     char *tmp = str;
//     while(*tmp++) {
//         tmp -= 32;
//     }
// }

void strtoupper(char *str)
{
    for(int i = 0; str[i]; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}
*/

// int load_textures(
//     renderer_t *Renderer,
//     const char *path,
//     arena_t *arena,
//     texture_asset_t **asset,
//     hash_map_t **hash_table)
// {
//     const std::filesystem::path texture_path{ path };
//
//     hash_map_t *memory = (hash_map_t *)arena_alloc(arena, sizeof(hash_map_t));
//     *hash_table = (hash_map_t *)memory;
//     hash_table_init(*hash_table, arena);
//
//     int index = 0;
//     for(const std::filesystem::directory_entry &dir_entry :
//         std::filesystem::recursive_directory_iterator(texture_path)) {
//
//         if(dir_entry.is_directory() || dir_entry.path().extension() == ".txt") continue;
//
//         auto filename = dir_entry.path().filename();
//
//         asset[index] = (texture_asset_t *)arena_alloc(arena, sizeof(texture_asset_t));
//         asset[index]->texture = (SDL_Texture *)load_texture(Renderer, dir_entry.path().c_str(), 0);
//         // asset[index]->surface = (SDL_Surface *)load_texture(Renderer, dir_entry.path().c_str(), 1);
//         if(!asset[index]->texture || filename.empty()) {
//             return -1;
//         }
//
//         asset[index]->texture_id = index;
//
// #ifdef NDEBUG
//         log_debug("filename: %s - id: %d\n", filename.c_str(), index);
// #endif
//
//         // memory needs to come from host to avoid reload issues
//         char *dst = (char *)arena_alloc(arena, filename.string().size() + 1);
//         int32_t len = filename.string().size();
//         std::string str = filename.string();
//         memcpy(dst, str.c_str(), len + 1);
//         asset[index]->filename = dst;
//
//         hash_table_insert(*hash_table, dst, index);
//         index++;
//     }
//     if(asset[HASH_TABLE_SIZE - 1]) {
//         log_warn("Maximum amount of textures reached\n");
//     }
//
//     log_info("Initialized textures for %s\n", texture_path.c_str());
//     return 0;
// }
