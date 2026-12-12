#ifndef SOUND_H
#define SOUND_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum SOUNDTYPE {
    SOUND_NONE,
    SOUND_DAMAGE,
    SOUND_BOON,
    SOUND_MINE,
    SOUND_MAGIC,
    SOUND_DUNGEON,
    SOUND_PAYOUT,
    SOUND_COUNT,
} SOUNDTYPE;

typedef enum SOUND_TRACK {
    TRACK_ONE, // generic (ui, unsorted)
    TRACK_RES, // boon
    TRACK_HP,
    TRACK_DMG,
    TRACK_STATS,
    TRACK_MUSIC, // music
} SOUND_TRACK;

struct platform_context_t;

/**
 * Initializes the sound system, creates the audiodevice and tracks and then puts them into the platform context. Also
 * loads all the sound files (should probably not do that though)
 *
 * TODO: Cleanup.
 */
int sound_init(struct platform_context_t *platform_context);

/**
 * TODO: Throw-away code. Refactor the API; use hashmap, SOUNDTYPE enum or something else.
 */
void sound_play_audio_file(SOUND_TRACK track, const char *filename);

#ifdef __cplusplus
}
#endif
#endif // SOUND_H
