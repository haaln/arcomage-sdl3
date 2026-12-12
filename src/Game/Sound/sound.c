#include "sound.h"
#include "Core/StdAfx.h"

#include "Game/game.h"
#include "Platform/sdl_platform.h"
#include "Platform/global.h"

#include "SDL3/SDL_error.h"
#include "SDL3_mixer/SDL_mixer.h"
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_properties.h>
#include <stdio.h>
#include <string.h>

static void load_audio_files(void);

i32 sound_init(platform_context_t *platform_context)
{
    if(!MIX_Init()) {
        LOG_ERROR("Failed to initialize SDL_mixer.\n");
        LOG_ERROR("SDL_mixer: %s.\n", SDL_GetError());
        return 1;
    }
    platform_context->sound.mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    platform_context->sound.tracks[TRACK_ONE] = MIX_CreateTrack(platform_context->sound.mixer);
    platform_context->sound.tracks[TRACK_HP] = MIX_CreateTrack(platform_context->sound.mixer);
    platform_context->sound.tracks[TRACK_RES] = MIX_CreateTrack(platform_context->sound.mixer);
    platform_context->sound.tracks[TRACK_STATS] = MIX_CreateTrack(platform_context->sound.mixer);
    platform_context->sound.tracks[TRACK_DMG] = MIX_CreateTrack(platform_context->sound.mixer);
    platform_context->sound.tracks[TRACK_MUSIC] = MIX_CreateTrack(platform_context->sound.mixer);
    platform_context->sound.audio_count = 0;

    load_audio_files();

    return 0;
}

typedef struct audio_load_ctx_t {
    platform_context_t *platform_context;
    i32 count;
} audio_load_ctx_t;

static SDL_EnumerationResult SDLCALL load_audio_directory_cb(void *userdata, const char *dirname, const char *fname)
{
    audio_load_ctx_t *ctx = (audio_load_ctx_t *)userdata;
    sound_t *sound = &ctx->platform_context->sound;

    if(ctx->count >= MAX_SOUND_FILES) {
        LOG_WARN("Maximum amount of sound files reached\n");
        return SDL_ENUM_SUCCESS;
    }

    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dirname, fname);

    SDL_PathInfo info;
    if(!SDL_GetPathInfo(path, &info)) {
        return SDL_ENUM_CONTINUE;
    }

    if(info.type == SDL_PATHTYPE_DIRECTORY) {
        return SDL_ENUM_CONTINUE;
    }

    MIX_Audio *audio = MIX_LoadAudio(sound->mixer, path, false);
    if(!audio) {
        LOG_WARN("Could not load audio file '%s': %s\n", path, SDL_GetError());
        return SDL_ENUM_CONTINUE;
    }

    sound->audio_files[ctx->count] = audio;
    sound->audio_names[ctx->count] = SDL_strdup(fname);
    ctx->count++;
    sound->audio_count = (u16)ctx->count;

    return SDL_ENUM_CONTINUE;
}

static void load_audio_files(void)
{
    const char *path = ASSET_PATH "/sounds/mp3/";
    platform_context_t *platform_context = get_platform_context();

    audio_load_ctx_t load_ctx = {
        .platform_context = platform_context,
        .count = 0,
    };

    if(!SDL_EnumerateDirectory(path, load_audio_directory_cb, &load_ctx)) {
        LOG_ERROR("Could not enumerate audio directory '%s': %s\n", path, SDL_GetError());
    }
}

void sound_play_audio_file(SOUND_TRACK track, const char *filename)
{
    (void)track;
    platform_context_t *platform_context = get_platform_context();

    for(u16 i = 0; i < platform_context->sound.audio_count; i++) {
        const char *audio_name = platform_context->sound.audio_names[i];
        if(audio_name && strcmp(audio_name, filename) == 0) {
            MIX_Audio *audio = platform_context->sound.audio_files[i];

            // One-shot playback gets its own internal track, so multiple sounds can overlap instead of cutting
            // each other off on the category track.
            if(!MIX_PlayAudio(platform_context->sound.mixer, audio)) {
                LOG_ERROR("Could not play '%s'.\n", audio_name);
                LOG_ERROR("SDL_mixer: %s.\n", SDL_GetError());
            }
            return;
        }
    }
}
