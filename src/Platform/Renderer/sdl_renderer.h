#ifndef SDL3_RENDERER_H__
#define SDL3_RENDERER_H__

#include "Core/futex.h"
#include "Core/types.h"

#include <SDL3/SDL_blendmode.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>

struct SDL_Renderer;
struct platform_context_t;
struct SDL_Texture;
struct memory_t;

/**
 * TODO: Add types for render_cmd_t.

typedef struct render_texture_data_t {
    SDL_Texture *texture; // Should use texture handles really.
    SDL_FRect src;   // Optional, can be NULL
    SDL_FRect dst;   // Required
    u8 alpha;
    SDL_BlendMode blend_mode;
}render_texture_data_t;

typedef struct render_cmd_t{
    CMD_TYPE type; // (enum)
    union {
      render_texture_data_t texture;
      ...
      ...
    };
    bool _src_null;
    bool _dst_null;
}render_cmd_t;
 */

/**
 *
 */
typedef struct render_cmd_t {
    SDL_Texture *texture;
    union {
        struct {
            SDL_FRect src, dst;
        }; // TEX

        struct {
            SDL_FRect dst_rot;
            SDL_FPoint point;
            f64 angle;
        }; // TEX_ROTATED

        struct {
            SDL_Color color;
            SDL_FRect rect;
        }; // DRAW*
    };
    u8 alpha = 255;
    SDL_BlendMode blend_mode = SDL_BLENDMODE_BLEND;
    enum { NONE, DRAW_RECT, DRAW_RECT_FILL, TEX, TEX_ROTATED, FONT } type = NONE;
    bool _src_null = (src.y + src.x + src.w + src.h == 0) ? true : false; // No need to actually fill this in.
    bool _dst_null = (dst.y + dst.x + dst.w + dst.h == 0) ? true : false; // No need to actually fill this in.
} render_cmd_t;

#define MAX_COMMAND_COUNT 2048

typedef struct renderer_t {
    SDL_Renderer *Renderer;
    futex_t futex;
    render_cmd_t command_buffer[MAX_COMMAND_COUNT];
    i32 cmd_count;
} renderer_t;

i32 render_init(renderer_t *renderer, platform_context_t *platform_context);

void render_begin_frame(renderer_t *renderer);
void render_push_command(renderer_t *renderer, render_cmd_t cmd);
void render_end_frame(renderer_t *renderer);
void render_dispatch_frame(renderer_t *renderer);

bool render_set_vsync(memory_t *memory, int argc, char **argv);

#endif
