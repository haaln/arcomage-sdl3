#include "sound.h"
#include "Core/StdAfx.h"

#include "Game/game.h"
#include "Platform/sdl_platform.h"

#include "SDL3/SDL_error.h"
#include "SDL3_mixer/SDL_mixer.h"
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_properties.h>

static void load_audio_files();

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

    load_audio_files();

    return 0;
}

static void load_audio_files()
{
    const char *path = "../assets/sounds/mp3/";
    const std::filesystem::path texture_path{ path };
    platform_context_t *platform_context = get_platform_context();
    auto mixer = platform_context->sound.mixer;

    for(const std::filesystem::directory_entry &dir_entry :
        std::filesystem::recursive_directory_iterator(texture_path)) {

        if(dir_entry.is_directory()) continue;

        auto filename = dir_entry.path().filename();

        auto audio = MIX_LoadAudio(mixer, dir_entry.path().c_str(), false);
        platform_context->sound.audio_map[dir_entry.path().filename()] = audio;
    }
}

void sound_play_audio_file(SOUND_TRACK track, const char *filename)
{
    platform_context_t *platform_context = get_platform_context();
    auto *mix_track = platform_context->sound.tracks[track];
    for(const auto &audio : platform_context->sound.audio_map) {
        if(audio.first == filename) {

            if(!MIX_SetTrackAudio(mix_track, audio.second)) {
                LOG_ERROR("Could not set track audio to '%s'.\n", audio.first.c_str());
                LOG_ERROR("SDL_mixer: %s.\n", SDL_GetError());
                return;
            }

            SDL_PropertiesID options = 0;
            if(!MIX_PlayTrack(mix_track, options)) {
                LOG_ERROR("Could not play '%s'.\n", audio.first.c_str());
                LOG_ERROR("SDL_mixer: %s.\n", SDL_GetError());
            }
        }
    }
}
