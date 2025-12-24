EXPORT(5) static void card_motherlode(player_t *player, player_t *opponent)
{
    if(player->mine < opponent->stats[0])
        player->mine += 2;
    else {
        player->mine += 1;
    }
    sound_play_audio_file(TRACK_RES, "bricks_up.mp3");
}

EXPORT(8) static void card_copy_mine(player_t *player, player_t *opponent)
{
    if(player->mine < opponent->mine) {
        player->mine = opponent->mine;
        sound_play_audio_file(TRACK_RES, "bricks_up.mp3");
    }
}

EXPORT(12) static void card_foundations(player_t *player, player_t *opponent)
{
    if(player->wall == 0)
        player->wall += 6;
    else
        player->wall += 3;
    sound_play_audio_file(TRACK_HP, "wall_up.mp3");
}

EXPORT(31) static void card_flood_water(player_t *player, player_t *opponent)
{
    if(player->wall > opponent->wall) {
        opponent->tower -= 2;
        opponent->dungeon -= 1;
        sound_play_audio_file(TRACK_DMG, "damage.mp3");
    } else if(player->wall == opponent->wall) {
        return;
    } else {
        player->wall -= 1;
        player->stats[2] -= 1;
        player->tower -= 2;
        sound_play_audio_file(TRACK_DMG, "damage.mp3");
    }
}

EXPORT(32) static void card_barracks(player_t *player, player_t *opponent)
{
    if(player->stats[2] > opponent->stats[2]) player->stats[2] += 1;
    sound_play_audio_file(TRACK_RES, "recruit_up.mp3");
}

EXPORT(34) static void card_switch_walls(player_t *player, player_t *opponent)
{
    i16 temp = -1;
    temp = player->wall;
    player->wall = opponent->wall;
    opponent->wall = temp;
    sound_play_audio_file(TRACK_DMG, "damage.mp3");
}

EXPORT(47) static void card_copy_magic(player_t *player, player_t *opponent)
{
    if(opponent->magic > player->magic)
        player->magic = opponent->magic;
    else
        opponent->magic = player->magic;
    sound_play_audio_file(TRACK_RES, "magic_up.mp3");
}

EXPORT(64) static void card_baubles(player_t *player, player_t *opponent)
{
    if(player->tower < opponent->tower)
        player->tower += 2;
    else
        player->tower += 1;
    sound_play_audio_file(TRACK_HP, "tower_up.mp3");
}

EXPORT(67) static void card_lightning_shard(player_t *player, player_t *opponent)
{
    i16 dmg = 8;
    i16 remainder = opponent->wall - dmg;

    if(player->tower > opponent->wall)
        opponent->tower -= dmg;
    else {
        if(remainder >= 0) {
            // wall still up after dmg
            opponent->wall -= dmg;
        } else {
            // wall destroyed -> remainder dmg on tower
            opponent->wall = 0;
            opponent->tower -= remainder;
        }
    }
    sound_play_audio_file(TRACK_DMG, "damage.mp3");
}

// FIXME: wrong calculations.
EXPORT(87) static void card_spizzer(player_t *player, player_t *opponent)
{
    i16 dmg = opponent->wall == 0 ? 10 : 6;
    i16 remainder = opponent->wall - dmg;

    if(remainder >= 0) {
        // wall still up after dmg
        opponent->wall -= dmg;
    } else {
        // wall destroyed -> remainder dmg on tower
        opponent->wall = 0;
        opponent->tower += remainder;
    }
    sound_play_audio_file(TRACK_DMG, "damage.mp3");
}

EXPORT(89) static void card_corrosion_cloud(player_t *player, player_t *opponent)
{
    i16 dmg = opponent->wall > 0 ? 10 : 7;
    i16 remainder = opponent->wall - dmg;

    if(remainder >= 0) {
        // wall still up after dmg
        opponent->wall -= dmg;
    } else {
        // wall destroyed -> remainder dmg on tower
        opponent->wall = 0;
        opponent->tower -= remainder;
    }
    sound_play_audio_file(TRACK_DMG, "damage.mp3");
}

EXPORT(90) static void card_unicorn(player_t *player, player_t *opponent)
{
    i16 dmg = 8;
    if(player->stats[0] > opponent->stats[0]) {
        dmg = 12;
    }

    i16 remainder = opponent->wall - dmg;
    if(remainder >= 0) {
        // wall still up after dmg
        opponent->wall -= dmg;
    } else {
        // wall destroyed -> remainder dmg on tower
        opponent->wall = 0;
        opponent->tower -= remainder;
    }
    sound_play_audio_file(TRACK_DMG, "damage.mp3");
}

EXPORT(91) static void card_elven_archers(player_t *player, player_t *opponent)
{
    i16 dmg = 6;

    if(player->wall > opponent->wall) {
        opponent->tower -= dmg;
    } else {
        opponent->wall -= dmg;
        if(opponent->wall < 0) {
            opponent->tower += opponent->wall;
            opponent->wall = 0;
        } else {
            opponent->wall -= dmg;
        }
    }
    sound_play_audio_file(TRACK_DMG, "damage.mp3");
}
