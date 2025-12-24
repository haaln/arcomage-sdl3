#include "sdl_renderer.h"
#include "Core/StdAfx.h"

#include "Game/game.h"
#include "Platform/global_memory.h"
#include "Platform/sdl_platform.h"

#include "SDL3/SDL_error.h"
#include "SDL3/SDL_render.h"
#include "SDL3_ttf/SDL_ttf.h"

#include "Utils/cvar.h"

/**
 * Meant as a way to decouple platform rendering API to the Game specific rendering. For an immediate-style renderer
 * like SDL_Renderer this is wholly unecessary and does not (funcitonally) provide any benefit other than a platform
 * separation between Game and Application layer. Perhaps the only benefit would be easier hot-reloading and easier
 * porting to other rendering APIs.
 */

/**
 * Console command.
 */
bool render_set_vsync(memory_t *memory, int argc, char **argv)
{
    if(argc != 2) {
        memory->console.write_console("usage: vsync [1/0]");
        return false;
    }
    int input = atoi(argv[1]);

    memory->platform_context->display_settings.flags.vsync_enabled =
        input ? SDL_RENDERER_VSYNC_ADAPTIVE : SDL_RENDERER_VSYNC_DISABLED;
    memory->console.write_console(
        "vsync %s", memory->platform_context->display_settings.flags.vsync_enabled ? "on" : "off");
    LOG_DEBUG("vsync set to %s", memory->platform_context->display_settings.flags.vsync_enabled ? "true" : "false");
    SDL_SetRenderVSync(memory->renderer->Renderer, input);

    return true;
}

/**
 *
 */
int render_init(renderer_t *renderer, platform_context_t *platform_context)
{
    int err = 0;
    SDL_Renderer *sdl_renderer = SDL_CreateRenderer(platform_context->window, NULL);

    if(sdl_renderer) {
        renderer->Renderer = sdl_renderer;
        SDL_SetRenderVSync(sdl_renderer, platform_context->display_settings.flags.vsync_enabled);
    } else {
        LOG_CRITICAL("Could not initialize SDL Renderer\n");
        LOG_CRITICAL("%s: %s\n", __PRETTY_FUNCTION__, SDL_GetError());
        err = 1;
        return err;
    }

    cvar_t *cvar = cvar_find("vsync");
    if(cvar) {
        cvar_t cvar = {
            .name = (char *)"vsync",
            .cvar_bool = true,
            .type = CVAR_BOOL,
            .should_save = true,
        };
        cvar_register(cvar);
    }

    SDL_SetRenderDrawColor(renderer->Renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer->Renderer);
    SDL_RenderPresent(renderer->Renderer);

    return err;
}

/**
 *
 */
void render_begin_frame(renderer_t *renderer)
{
    SDL_RenderClear(renderer->Renderer);
    renderer->cmd_count = 0;
}

/**
 * Push a render command to the buffer to submit later.
 */
void render_push_command(renderer_t *renderer, render_cmd_t cmd)
{
    // NOTE: In a more complex game we'd submit commands on other threads (hence the futex) and process them later,
    // however it's largely unecessary and redundant for simple things (i.e. this game).

    // renderer->futex.value = futex_lock(&renderer->futex);

    if(renderer->cmd_count > MAX_COMMAND_COUNT) {
        LOG_ERROR("Command buffer is full! Ignoring render command\n");
        // TODO: return an error to the caller.
        return;
    }

    renderer->command_buffer[renderer->cmd_count++] = cmd;

    // futex_unlock(&renderer->futex);
}

/**
 *
 */
void render_end_frame(renderer_t *renderer)
{
    // Sorting the commands and processing them would occur here, if applicable.
}

#ifndef NDEBUG
extern void platform_imgui_render(memory_t *memory);
static void show_debug_text(renderer_t *renderer)
{
    display_settings_t *display_settings = &get_platform_context()->display_settings;

    f32 x, y;
    SDL_GetMouseState(&x, &y);
    f32 xr = x / display_settings->width;
    f32 yr = y / display_settings->height;
    SDL_RenderDebugTextFormat(
        renderer->Renderer,
        0,
        display_settings->height - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE,
        "X: %.2f (%.2f) | Y: %.2f (%.2f)",
        x,
        xr,
        y,
        yr);
}
#endif

/**
 * Call This function whenever you want to issue or 'submit' commands (in the buffer) to SDL_Renderer API.
 */
void render_dispatch_frame(renderer_t *renderer)
{
    for(i32 i = 0; i < renderer->cmd_count; i++) {
        const render_cmd_t &cmd = renderer->command_buffer[i];
        ASSERT(cmd.type != render_cmd_t::NONE);

        switch(cmd.type) {
        case render_cmd_t::TEX:
            SDL_SetTextureAlphaMod(cmd.texture, cmd.alpha);
            SDL_SetTextureBlendMode(cmd.texture, cmd.blend_mode);
            SDL_RenderTexture(
                renderer->Renderer, cmd.texture, cmd._src_null ? NULL : &cmd.src, cmd._dst_null ? NULL : &cmd.dst);
            break;
        case render_cmd_t::TEX_ROTATED:
            SDL_SetTextureAlphaMod(cmd.texture, cmd.alpha);
            SDL_SetTextureBlendMode(cmd.texture, cmd.blend_mode);
            SDL_RenderTextureRotated(
                renderer->Renderer,
                cmd.texture,
                cmd._src_null ? NULL : &cmd.src,
                &cmd.dst_rot,
                cmd.angle,
                &cmd.point,
                SDL_FLIP_NONE);
            break;
        case render_cmd_t::DRAW_RECT:
            SDL_SetRenderDrawBlendMode(renderer->Renderer, cmd.blend_mode);
            SDL_SetRenderDrawColor(renderer->Renderer, cmd.color.r, cmd.color.g, cmd.color.b, cmd.color.a);
            SDL_RenderRect(renderer->Renderer, &cmd.rect);
            break;
        case render_cmd_t::DRAW_RECT_FILL:
            SDL_SetRenderDrawBlendMode(renderer->Renderer, cmd.blend_mode);
            SDL_SetRenderDrawColor(renderer->Renderer, cmd.color.r, cmd.color.g, cmd.color.b, cmd.color.a);
            SDL_RenderFillRect(renderer->Renderer, &cmd.rect);
            break;
        case render_cmd_t::FONT: TTF_DrawRendererText((TTF_Text *)cmd.texture, cmd.point.x, cmd.point.y); break;

        default: break;
        }
    }

#ifndef NDEBUG
    SDL_SetRenderDrawColor(renderer->Renderer, 255, 255, 255, 255);
    SDL_SetRenderDrawBlendMode(renderer->Renderer, SDL_BLENDMODE_NONE);
    show_debug_text(renderer);
    platform_imgui_render(get_memory());
#endif

    SDL_RenderPresent(renderer->Renderer);
}
