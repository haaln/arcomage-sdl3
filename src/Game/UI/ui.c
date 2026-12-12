#include "ui.h"

#include "Game/Event/event_queue.h"
#include "Game/game.h"
#include "Platform/global.h"

#include "Core/StdAfx.h"

// 3. Input + UI system (runs before rendering, on main thread)
void ui_update(memory_t *memory)
{
    if(memory->game->state == STATE_PLAY) {
        game_instance_t *instance = memory->game->instance;
        mouse_t mouse = memory->platform_context->mouse;
        if(!instance || !instance->player_turn) return;
        player_t *player = &instance->player;
        vec2_t pos = { .x = mouse.mx, .y = mouse.my };

        for(int i = 0; i < 6; ++i) {
            if(!player->hand[i]) continue;
            card_render_t rc = player->hand[i]->card_render;
            if(player->played_this_round) return;

            bool hovered = is_point_inside_rect_f(rc.pos, pos);

            // No need to do work if we're not hovering over stuff.
            if(!hovered) continue;

            bool can_play = player_can_afford_card(player, card_get_data(player->hand[i]->card_id)) &&
                            !player->hand[i]->card_render.is_discarded && !player->hand[i]->card_render.has_played;

            bool can_discard = !card_get_data(player->hand[i]->card_id).cannot_be_discarded;
            if(hovered && mouse.mouse_left_pressed && can_play) {
                event_push((event_t){
                    .type = UI_CARD_PLAY,
                    .CARD = {
                             .id = player->hand[i]->card_id,
                             .slot = (u8)i,
                             }
                });
                return;
            } else if(hovered && mouse.mouse_right_pressed && can_discard) {
                event_push((event_t){
                    .type = UI_CARD_DISCARD,
                    .CARD = {
                             .id = player->hand[i]->card_id,
                             .slot = (u8)i,
                             }
                });
                return;
            }
        }
    } else if(memory->game->state == STATE_MENU) {
        switch(memory->game->mode) {
        case GAMEMODE_PAUSE_MENU: break;
        case GAMEMODE_MAIN_MENU: break;
        case GAMEMODE_PLAY: break;
        case GAMEMODE_CREDITS: break;
        default: ASSERT(!"UNREACHABLE"); break;
        }
    }
}
