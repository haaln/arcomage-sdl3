#include "debug_ui.h"

#include "Core/config.h"
#include "Core/log.h"

#include "Platform/global.h"
#include "Platform/reload.h"
#include "Platform/sdl_imgui.h"
#if DEBUG_IMGUI

    #include "Core/StdAfx.h"
    #include "Game/game.h"
    #include "asset_inspector.h"

    #include "memory_visualizer.cpp"

    #include "Platform/Renderer/sdl_renderer.h"

    #include "Game/Card/card_data.c"
card_data_t card_get_data(u8 id)
{
    return cards[id];
}

    #include <algorithm>
    #include <cmath>

// TODO: Implement functionality; basically toggling config.h from within the game and then re-compiling.
struct DebugFlags {
    bool debug_imgui = DEBUG_IMGUI;
    bool log_enabled = LOG_ENABLED;
    bool discard_only = DISCARD_ONLY;
    bool debug_text = DEBUG_TEXT;
    bool texture_map = TEXTURE_MAP;
    bool autoplay = AUTOPLAY;
    bool speed_animation = SPEED_ANIMATION;
    bool vfx_lookup = VFX_LOOKUP;
    bool input_lut = INPUT_LUT;
    bool no_menu = NO_MENU;
    bool platform_delay = PLATFORM_DELAY;
};
// constexpr int g_debugflags_len = sizeof(DebugFlags);
DebugFlags g_debug_flags;
extern "C" {
bool g_debug_flags_changed = false;
}

static bool can_play_card_int(player_t *player, card_data_t card);
static void debug_render_menu_bar(memory_t *memory);
static void debug_render_player_stats(memory_t *memory);
static void debug_render_card_stats(memory_t *memory);
static void debug_render_stats(memory_t *memory);
static void debug_render_needs_recompilation_popup();
static void debug_render_dropdown_menu();
// extern void StartRecompile(memory_t *memory);

extern "C" void game_render_debug_ui(memory_t *memory)
{
    if(memory->game->debugflags.debug_mode) {
        debug_render_menu_bar(memory);
    }

    if(g_debug_flags_changed) {
        // FIXME: This doesn't show the pop-up for some reason.
        debug_render_needs_recompilation_popup();
    }

    if(memory->game->debugflags.show_imgui_ex) {
        ImGui::ShowDemoWindow();
    }

    if(memory->game->debugflags.display_player_stats) {
        debug_render_player_stats(memory);
        debug_render_card_stats(memory);
    }

    if(memory->game->debugflags.memory_allocator_stats) {
        show_memory_stats(memory);
    }

    #if DEBUG_IMGUI
    if(memory->game->debugflags.asset_inspector_stats) {
        memory->Inspector->Render(memory->asset_manager, memory->game->debugflags.asset_inspector_stats);
    }
    #endif

    if(memory->game->debugflags.show_render_stats) {
        debug_render_stats(memory);
    }
}

    #if DEBUG_IMGUI
// ImGuiContext *init_imgui(memory_t *memory)
// {
//     IMGUI_CHECKVERSION();
//
//     ImGuiContext *ctx = ImGui::CreateContext();
//
//     memory->game->Inspector = new AssetInspector;
//
//     if(!ctx) return NULL;
//
//     ImGuiIO &io = ImGui::GetIO();
//     (void)io;
//     io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
//     io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Enable Gamepad Controls
//     io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;     // Enable Docking
//     io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
//
//     ImGui::StyleColorsDark();
//
//     float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
//     ImGuiStyle &style = ImGui::GetStyle();
//     style.ScaleAllSizes(main_scale);
//     style.FontScaleDpi = main_scale;
//
//     // TODO: render/platform specific code
//     ImGui_ImplSDL3_InitForSDLRenderer(memory->platform_context->window, memory->render_state->Renderer);
//     ImGui_ImplSDLRenderer3_Init(memory->render_state->Renderer);
//     return ctx;
// }

static void debug_render_stats(memory_t *memory)
{
    ImGui::Begin("Render Stats", &memory->game->debugflags.show_render_stats);

    if(!memory->game) {
        ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f), "Memory->GameState not available");
        ImGui::End();
        return;
    }

    // Helper function for drawing status indicators
    auto draw_status_indicator =
        [](const char *label, bool status, ImVec4 active_color = ImVec4(0.2f, 0.8f, 0.2f, 1.0f)) {
            ImVec4 color = status ? active_color : ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
            ImGui::TextColored(color, "●");
            ImGui::SameLine();
            ImGui::Text("%s: %s", label, status ? "ON" : "OFF");
        };

    // Helper function for drawing performance bars
    auto draw_performance_bar = [](const char *label,
                                   float value,
                                   float max_value,
                                   ImVec4 good_color,
                                   ImVec4 warning_color,
                                   ImVec4 critical_color) {
        float ratio = max_value > 0.0f ? value / max_value : 0.0f;
        ratio = std::clamp(ratio, 0.0f, 1.0f);

        ImVec4 bar_color = good_color;
        if(ratio > 0.8f)
            bar_color = critical_color;
        else if(ratio > 0.6f)
            bar_color = warning_color;

        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        ImVec2 canvas_size = ImVec2(200, 20);
        ImDrawList *draw_list = ImGui::GetWindowDrawList();

        // Background
        draw_list->AddRectFilled(
            canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), IM_COL32(25, 25, 25, 255));

        // Fill bar
        if(ratio > 0.0f) {
            float fill_width = canvas_size.x * ratio;
            draw_list->AddRectFilled(
                canvas_pos,
                ImVec2(canvas_pos.x + fill_width, canvas_pos.y + canvas_size.y),
                ImGui::ColorConvertFloat4ToU32(bar_color));
        }

        // Border
        draw_list->AddRect(
            canvas_pos,
            ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
            IM_COL32(100, 100, 100, 255));

        // Value text
        char value_text[64];
        snprintf(value_text, sizeof(value_text), "%.2f", value);
        ImVec2 text_size = ImGui::CalcTextSize(value_text);
        draw_list->AddText(
            ImVec2(
                canvas_pos.x + (canvas_size.x - text_size.x) * 0.5f,
                canvas_pos.y + (canvas_size.y - text_size.y) * 0.5f),
            IM_COL32(255, 255, 255, 255),
            value_text);

        ImGui::InvisibleButton((std::string("##") + label).c_str(), canvas_size);

        if(ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("%s: %.3f / %.3f", label, value, max_value);
            ImGui::Text("Ratio: %.1f%%", ratio * 100.0f);
            ImGui::EndTooltip();
        }
    };

    // ===========================================
    // FRAME PERFORMANCE SECTION
    // ===========================================
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.2f, 1.0f));
    ImGui::Text("📊 Frame Performance");
    ImGui::PopStyleColor();
    ImGui::Separator();

    if(ImGui::BeginTable("FrameMetrics", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Metric", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Current FPS:");
        ImGui::TableSetColumnIndex(1);
        ImVec4 fps_color = memory->platform_context->frame_metrics.fps >= 60.0   ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f)
                           : memory->platform_context->frame_metrics.fps >= 30.0 ? ImVec4(0.8f, 0.6f, 0.2f, 1.0f)
                                                                                 : ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
        ImGui::TextColored(fps_color, "%.1f", (double)(1.0F / memory->platform_context->frame_metrics.frame_time));

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Frame Time:");
        ImGui::TableSetColumnIndex(1);
        ImGui::Text("%.3f ms", memory->platform_context->frame_metrics.frame_time * 1000.0);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Avg Frame Time:");
        ImGui::TableSetColumnIndex(1);
        ImGui::Text("%.3f ms", memory->platform_context->frame_metrics.average_frame_time * 1000.0);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Frame Count:");
        ImGui::TableSetColumnIndex(1);
        ImGui::Text("%u", memory->platform_context->frame_metrics.frame_count);

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Frame time visualization
    ImGui::Text("Frame Time (ms):");
    draw_performance_bar(
        "FrameTime",
        memory->platform_context->frame_metrics.frame_time * 1000.0f,
        33.33f,
        ImVec4(0.2f, 0.8f, 0.2f, 1.0f),
        ImVec4(0.8f, 0.6f, 0.2f, 1.0f),
        ImVec4(0.8f, 0.2f, 0.2f, 1.0f));

    ImGui::Spacing();
    ImGui::Separator();

    // ===========================================
    // DISPLAY SETTINGS SECTION
    // ===========================================
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 0.8f, 0.9f, 1.0f));
    ImGui::Text("🖥️  Display Configuration");
    ImGui::PopStyleColor();
    ImGui::Separator();

    // Resolution and refresh rate
    if(ImGui::BeginTable("DisplayConfig", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Setting", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Resolution:");
        ImGui::TableSetColumnIndex(1);
        ImGui::Text(
            "%d x %d",
            memory->platform_context->display_settings.width,
            memory->platform_context->display_settings.height);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Refresh Rate:");
        ImGui::TableSetColumnIndex(1);
        ImGui::Text("%d Hz", memory->platform_context->display_settings.refresh_rate);

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Display flags with visual indicators
    ImGui::Text("Display Options:");
    ImGui::Indent();
    draw_status_indicator(
        "V-Sync", memory->platform_context->display_settings.flags.vsync_enabled, ImVec4(0.2f, 0.8f, 0.2f, 1.0f));
    draw_status_indicator(
        "Fullscreen",
        memory->platform_context->display_settings.flags.fullscreen_enabled,
        ImVec4(0.8f, 0.6f, 0.2f, 1.0f));
    draw_status_indicator(
        "Windowed Fullscreen",
        memory->platform_context->display_settings.flags.windowed_fullscreen_enabled,
        ImVec4(0.6f, 0.2f, 0.8f, 1.0f));
    draw_status_indicator(
        "Borderless",
        memory->platform_context->display_settings.flags.borderless_enabled,
        ImVec4(0.2f, 0.6f, 0.8f, 1.0f));
    draw_status_indicator(
        "Window Resizable",
        memory->platform_context->display_settings.flags.window_resizable_enabled,
        ImVec4(0.8f, 0.2f, 0.6f, 1.0f));
    ImGui::Unindent();

    ImGui::Spacing();
    ImGui::Separator();

    // ===========================================
    // SYSTEM INFORMATION SECTION
    // ===========================================
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.2f, 0.8f, 1.0f));
    ImGui::Text("⚙️  System Information");
    ImGui::PopStyleColor();
    ImGui::Separator();

    if(ImGui::BeginTable("SystemInfo", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Component", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("SDL Window:");
        ImGui::TableSetColumnIndex(1);
        ImVec4 window_color =
            memory->platform_context->window ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
        ImGui::TextColored(
            window_color,
            "%s (0x%p)",
            memory->platform_context->window ? "Active" : "Null",
            memory->platform_context->window);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("SDL Renderer:");
        ImGui::TableSetColumnIndex(1);
        ImVec4 renderer_color =
            memory->renderer->Renderer ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
        ImGui::TextColored(
            renderer_color, "%s (0x%p)", memory->renderer->Renderer ? "Active" : "Null", memory->renderer->Renderer);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("ImGui Context:");
        ImGui::TableSetColumnIndex(1);
        ImVec4 imgui_color = memory->ImGuiContext ? ImVec4(0.2f, 0.8f, 0.2f, 1.0f) : ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
        ImGui::TextColored(imgui_color, "%s (0x%p)", memory->ImGuiContext ? "Active" : "Null", memory->ImGuiContext);

        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();

    // ===========================================
    // DEBUG SECTION
    // ===========================================
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.2f, 0.2f, 1.0f));
    ImGui::Text("🐛 Debug Information");
    ImGui::PopStyleColor();
    ImGui::Separator();

    if(ImGui::BeginTable("DebugInfo", 2, ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Debug Feature", ImGuiTableColumnFlags_WidthFixed, 150.0f);
        ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthStretch);

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Debug Mode:");
        ImGui::TableSetColumnIndex(1);
        draw_status_indicator("", memory->game->debugflags.debug_mode, ImVec4(0.9f, 0.2f, 0.2f, 1.0f));

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Editor:");
        ImGui::TableSetColumnIndex(1);
        draw_status_indicator("", memory->game->debugflags.editor, ImVec4(0.2f, 0.9f, 0.2f, 1.0f));

        #if DEBUG_IMGUI
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("ImGui Example:");
        ImGui::TableSetColumnIndex(1);
        draw_status_indicator("", memory->game->debugflags.show_imgui_ex, ImVec4(0.9f, 0.6f, 0.2f, 1.0f));

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Player Stats:");
        ImGui::TableSetColumnIndex(1);
        draw_status_indicator("", memory->game->debugflags.display_player_stats, ImVec4(0.2f, 0.6f, 0.9f, 1.0f));

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Memory Stats:");
        ImGui::TableSetColumnIndex(1);
        draw_status_indicator("", memory->game->debugflags.memory_allocator_stats, ImVec4(0.9f, 0.2f, 0.9f, 1.0f));

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Asset Inspector:");
        ImGui::TableSetColumnIndex(1);
        draw_status_indicator("", memory->game->debugflags.asset_inspector_stats, ImVec4(0.6f, 0.9f, 0.2f, 1.0f));
        #endif

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Debug Controls
    ImGui::Text("Debug Controls:");
    ImGui::Indent();
    if(ImGui::Button("Toggle Debug Mode")) {
        memory->game->debugflags.debug_mode = !memory->game->debugflags.debug_mode;
    }
    ImGui::SameLine();
    if(ImGui::Button("Toggle Editor")) {
        memory->game->debugflags.editor = !memory->game->debugflags.editor;
    }
    ImGui::Unindent();

    ImGui::Spacing();
    ImGui::Separator();

    // ===========================================
    // ADDITIONAL METRICS SECTION
    // ===========================================
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.2f, 0.9f, 0.6f, 1.0f));
    ImGui::Text("📈 Additional Metrics");
    ImGui::PopStyleColor();
    ImGui::Separator();

    // Legacy frame time (TODO: REFACTOR REMOVE)
    ImGui::Text("Frame Time: %.3f ms", memory->platform_context->frame_metrics.frame_time * 1000.0);
    // if(ImGui::IsItemHovered()) {
    // ImGui::BeginTooltip();
    // ImGui::Text("This field is marked for removal");
    // ImGui::Text("Use FrameMetrics.frame_time instead");
    // ImGui::EndTooltip();
    // }

    // Performance summary
    ImGui::Spacing();
    ImGui::Text("Performance Summary:");
    ImGui::Indent();

    float avg_fps = 1 / memory->platform_context->frame_metrics.frame_time;
    const char *performance_rating;
    ImVec4 rating_color;

    if(avg_fps >= 50.0f) {
        performance_rating = "Excellent";
        rating_color = ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
    } else if(avg_fps >= 35.0f) {
        performance_rating = "Good";
        rating_color = ImVec4(0.6f, 0.8f, 0.2f, 1.0f);
    } else if(avg_fps >= 20.0f) {
        performance_rating = "Fair";
        rating_color = ImVec4(0.8f, 0.6f, 0.2f, 1.0f);
    } else {
        performance_rating = "Poor";
        rating_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
    }

    ImGui::Text("Overall Rating: ");
    ImGui::SameLine();
    ImGui::TextColored(rating_color, "%s", performance_rating);

    ImGui::Unindent();

    ImGui::End();
}

static void debug_render_card_stats(memory_t *memory)
{
    ImGui::Begin("Card Stats", &memory->game->debugflags.display_player_stats);

    player_t *p = &memory->game->instance->player;

    // Main deck information
    ImGui::Text("Deck Overview");
    ImGui::Separator();
    ImGui::Text("Total Cards: %d", MAX_CARDS_IN_HAND);
    ImGui::Spacing();

    // Card slot information in a table format
    ImGui::Text("Card Slots Status");
    ImGui::Separator();

    if(ImGui::BeginTable(
           "CardSlots", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
        // Table headers
        ImGui::TableSetupColumn("Slot");
        ImGui::TableSetupColumn("Played");
        ImGui::TableSetupColumn("Animating");
        ImGui::TableSetupColumn("Position X");
        ImGui::TableSetupColumn("Position Y");
        ImGui::TableHeadersRow();

        // Display data for each card slot
        for(int i = 0; i < 6; ++i) {
            ImGui::TableNextRow();

            // Slot number
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%d", i);

            // Playable status with color coding
            ImGui::TableSetColumnIndex(1);
            if(p->hand[i]->card_render.has_played) {
                ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Yes");
            } else {
                ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "No");
            }

            // Animation status with color coding
            ImGui::TableSetColumnIndex(2);
            // if(p->hand[i]->card_render.is_animating) {
            //     ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Active");
            // } else {
            //     ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Idle");
            // }

            // Card position
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%.2f", p->hand[i]->card_render.pos.x);

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%.2f", p->hand[i]->card_render.pos.y);
        }
        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Card position visualization (optional mini-map style display)
    ImGui::Text("Card Position Visualization");
    ImGui::Separator();

    // Find bounds for normalization
    float min_x = FLT_MAX, max_x = -FLT_MAX;
    float min_y = FLT_MAX, max_y = -FLT_MAX;

    for(int i = 0; i < 6; ++i) {
        min_x = fminf(min_x, p->hand[i]->card_render.pos.x);
        max_x = fmaxf(max_x, p->hand[i]->card_render.pos.x);
        min_y = fminf(min_y, p->hand[i]->card_render.pos.y);
        max_y = fmaxf(max_y, p->hand[i]->card_render.pos.y);
    }

    // Draw position visualization
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImVec2(300, 200);
    ImDrawList *draw_list = ImGui::GetWindowDrawList();

    // Background
    draw_list->AddRectFilled(
        canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), IM_COL32(50, 50, 50, 255));

    // Draw card positions
    float range_x = max_x - min_x;
    float range_y = max_y - min_y;

    for(int i = 0; i < 6; ++i) {
        // Normalize positions to canvas
        float norm_x = range_x > 0 ? (p->hand[i]->card_render.pos.x - min_x) / range_x : 0.5f;
        float norm_y = range_y > 0 ? (p->hand[i]->card_render.pos.y - min_y) / range_y : 0.5f;

        ImVec2 pos = ImVec2(canvas_pos.x + norm_x * canvas_size.x, canvas_pos.y + norm_y * canvas_size.y);

        // Color based on status
        ImU32 color = 0;
        // if(p->hand[i]->card_render.is_animating) {
        //     color = IM_COL32(255, 255, 0, 255); // Yellow for animating
        // } else if(can_play_card_int(&memory->game->instance->player, card_get_data(p->hand[i]->card_id))) {
        //     color = IM_COL32(0, 255, 0, 255); // Green for not played
        // } else {
        //     color = IM_COL32(255, 0, 0, 255); // Red for not playable
        // }

        // Draw card as circle
        draw_list->AddCircleFilled(pos, 8.0f, color);

        // Add slot number
        char slot_text[4];
        snprintf(slot_text, sizeof(slot_text), "%d", i);
        draw_list->AddText(ImVec2(pos.x - 4, pos.y - 6), IM_COL32(255, 255, 255, 255), slot_text);
    }

    // Legend
    ImGui::Dummy(ImVec2(0, canvas_size.y + 10));
    ImGui::Text("Legend:");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Green = Playable");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Red = Not Playable");
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Yellow = Animating");

    ImGui::Spacing();

    // Card History
    // ImGui::Text("Card History");
    // ImGui::Separator();

    // Count non-zero entries in history
    // int history_count = 0;
    // for(int i = 0; i < 50; ++i) {
    //     if(deck->Stats->card_history[i] != 0) {
    //         history_count++;
    //     }
    // }

    // ImGui::Text("History Entries: %d / 50", history_count);

    // Display recent history (last 10 non-zero entries)
    // ImGui::Text("Recent History:");
    // if(ImGui::BeginChild("HistoryScroll", ImVec2(0, 150), true)) {
    //     // Find the most recent entries
    //     std::vector<int> recent_history;
    //     for(int i = 49; i >= 0; --i) { // Start from end
    //         if(deck->Stats->card_history[i] != 0) {
    //             recent_history.push_back(deck->Stats->card_history[i]);
    //             if(recent_history.size() >= 10) break; // Show last 10
    //         }
    //     }
    //
    //     // Display in reverse order (most recent first)
    //     for(size_t i = 0; i < recent_history.size(); ++i) {
    //         ImGui::Text("[%zu] Card ID: %d", i + 1, recent_history[i]);
    //     }
    //
    //     if(recent_history.empty()) {
    //         ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No history available");
    //     }
    // }
    // ImGui::EndChild();

    // History statistics
    // if(history_count > 0) {
    //     ImGui::Spacing();
    //     ImGui::Text("History Statistics:");
    //
    //     // Count frequency of each card ID
    //     std::map<int, int> card_frequency;
    //     for(int i = 0; i < 50; ++i) {
    //         if(deck->Stats->card_history[i] != 0) {
    //             card_frequency[deck->Stats->card_history[i]]++;
    //         }
    //     }
    //
    //     ImGui::Text("Unique Cards Used: %zu", card_frequency.size());
    //
    //     // Show most used cards
    //     if(ImGui::TreeNode("Card Usage Frequency")) {
    //         for(const auto &pair : card_frequency) {
    //             float percentage = (float)pair.second / history_count * 100.0f;
    //             ImGui::Text("Card %d: %d times (%.1f%%)", pair.first, pair.second, percentage);
    //         }
    //         ImGui::TreePop();
    //     }
    // }

    // Additional deck metrics
    ImGui::Spacing();
    ImGui::Text("Deck Metrics");
    ImGui::Separator();

    // Count playable and animating cards
    int playable_count = 0;
    int animating_count = 0;

    for(int i = 0; i < 6; ++i) {
        if(can_play_card_int(&memory->game->instance->player, card_get_data(p->hand[i]->card_id))) playable_count++;
        // if(p->hand[i]->card_render.is_animating) animating_count++;
    }

    ImGui::Text("Playable Cards: %d / 6 (%.1f%%)", playable_count, (playable_count / 6.0f) * 100.0f);
    ImGui::Text("Animating Cards: %d / 6 (%.1f%%)", animating_count, (animating_count / 6.0f) * 100.0f);

    // Progress bars for visual representation
    ImGui::ProgressBar(playable_count / 6.0f, ImVec2(-1.0f, 0.0f), "Playable");
    ImGui::ProgressBar(animating_count / 6.0f, ImVec2(-1.0f, 0.0f), "Animating");

    ImGui::End();
}

static void debug_render_player_stats(memory_t *memory)
{

    ImGui::Begin("Game Stats", &memory->game->debugflags.display_player_stats);

    char *buf = (char *)arena_alloc(memory->frame_arena, 8);
    buf = memory->game->instance->player_turn ? (char *)"Player" : (char *)"Enemy";

    auto *player = &memory->game->instance->player;
    auto *enemy = &memory->game->instance->enemy;
    player_t *players[2] = { player, enemy };

    ImGui::Text("GameMode: %d", memory->game->state);
    ImGui::Text("Scene: %d", memory->game->mode);
    ImGui::Text("Turn: %s", buf);
    ImGui::NewLine();

    if(ImGui::BeginTable(
           "Stats", 9, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {

        ImGui::TableSetupColumn("Player");
        ImGui::TableSetupColumn("Bricks");
        ImGui::TableSetupColumn("Gems");
        ImGui::TableSetupColumn("Recruits");
        ImGui::TableSetupColumn("Mine");
        ImGui::TableSetupColumn("Magic");
        ImGui::TableSetupColumn("Dungeon");
        ImGui::TableSetupColumn("Tower");
        ImGui::TableSetupColumn("Wall");
        ImGui::TableHeadersRow();
        for(int i = 0; i < 2; i++) {
            player_t *p = players[i];
            // Table headers

            // Display data for each card slot
            ImGui::TableNextRow();

            // Slot number
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%s", p->name);

            // Playable status with color coding
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%d", p->resources[0]);

            // Animation status with color coding
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%d", p->resources[1]);

            // Card position
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%d", p->resources[2]);

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%d", p->stats[0]);

            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%d", p->stats[0]);

            ImGui::TableSetColumnIndex(6);
            ImGui::Text("%d", p->stats[2]);

            ImGui::TableSetColumnIndex(7);
            ImGui::Text("%d", player->hp[0]);

            ImGui::TableSetColumnIndex(8);
            ImGui::Text("%d", player->hp[1]);

            ImGui::NewLine();
        }
        ImGui::EndTable();
    }
    ImGui::NewLine();
    ImGui::Text("Card Stats:");

    for(int i = 0; i < 2; i++) {
        player_t *p = players[i];
        ImGui::Text("%s", p->name);
        if(ImGui::BeginTable(
               "Deck", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Slot");
            ImGui::TableSetupColumn("name");
            ImGui::TableSetupColumn("playable");
            ImGui::TableSetupColumn("is anim");
            ImGui::TableSetupColumn("visible");
            ImGui::TableSetupColumn("anim stage");
            ImGui::TableSetupColumn("pos");
            ImGui::TableHeadersRow();
            for(int i = 0; i < 6; i++) {
                // Table headers

                // Display data for each card slot
                ImGui::TableNextRow();

                // Slot number
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%d", i);

                // Playable status with color coding
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%s", card_get_data(p->hand[i]->card_id).card_name);

                // Animation status with color coding
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%d", can_play_card_int(p, card_get_data(p->hand[i]->card_id)));

                // Card position
                // ImGui::TableSetColumnIndex(3);
                // ImGui::Text("%d", p->hand[i]->card_render.is_animating);

                ImGui::TableSetColumnIndex(6);
                ImGui::Text("X:%.2f  Y:%.2f", p->hand[i]->card_render.pos.x, p->hand[i]->card_render.pos.y);
            }
            ImGui::EndTable();
            ImGui::NewLine();
        }
    }
    ImGui::End();
}

static void debug_render_menu_bar(memory_t *memory)
{
    bool is_gaming = memory->game->state == STATE::STATE_PLAY ? true : false;

    if(ImGui::BeginMainMenuBar()) {

        /**
         *
         */
        if(ImGui::BeginMenu("Menu")) {
            debug_render_dropdown_menu();
            if(ImGui::MenuItem("Auto-reload game", "", &memory->game_api->auto_reload_enabled)) {
                memory->game_api->auto_reload_enabled = !memory->game_api->auto_reload_enabled;
            }
            if(ImGui::MenuItem("Reload game", "F5", nullptr)) {
                LOG_WARN("NOT IMPLEMENTED\n");
                // call reload library here.
            }
            if(ImGui::MenuItem("Re-compile game", "F2", nullptr)) {
                platform_request_recompile(memory);
            }
            if(ImGui::MenuItem("Exit")) {
                memory->is_running = false;
            }
            ImGui::EndMenu();
        }

        /**
         *
         */
        if(ImGui::BeginMenu("Scene")) {
            if(ImGui::MenuItem("Nothing here yet.", NULL)) {
            }
            ImGui::EndMenu();
        }

        /**
         *
         */
        if(ImGui::BeginMenu("View")) {
            if(ImGui::MenuItem("Game Stats", "", memory->game->debugflags.display_player_stats, is_gaming)) {
                memory->game->debugflags.display_player_stats = !memory->game->debugflags.display_player_stats;
            }
            if(ImGui::MenuItem("Allocation Stats", "", memory->game->debugflags.memory_allocator_stats)) {
                memory->game->debugflags.memory_allocator_stats = !memory->game->debugflags.memory_allocator_stats;
            }
            if(ImGui::MenuItem("Asset Inspector", "", memory->game->debugflags.asset_inspector_stats)) {
                memory->game->debugflags.asset_inspector_stats = !memory->game->debugflags.asset_inspector_stats;
            }
            if(ImGui::MenuItem("Render Stats", "", memory->game->debugflags.show_render_stats)) {
                memory->game->debugflags.show_render_stats = !memory->game->debugflags.show_render_stats;
            }
            // if(ImGui::MenuItem("Resizeable", "F6",
            // Memory->GameState->DisplaySettings.flags.window_resizable_enabled)) {
            // }
            // if(ImGui::MenuItem("Vsync Enabled", "F7", Memory->GameState->DisplaySettings.flags.vsync_enabled)) {
            // }
            // if(ImGui::MenuItem("Full Screen", "F12",
            // Memory->GameState->DisplaySettings.flags.fullscreen_enabled)) {
            // }
            // if(ImGui::MenuItem("Profiler", "F9", &Memory->GameState->DebugInfo.show_profiler)) {
            // }

            ImGui::EndMenu();
        }

        /**
         *
         */
        if(ImGui::BeginMenu("ImGui")) {
            // if(ImGui::MenuItem("UI Debugger", "", Memory->GameState->show_imgui_ex)) {
            // }
            if(ImGui::MenuItem("ImGui Example", "", memory->game->debugflags.show_imgui_ex)) {
                memory->game->debugflags.show_imgui_ex = !memory->game->debugflags.show_imgui_ex;
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

static bool can_play_card_int(player_t *player, card_data_t card_data)
{
    i8 card_id = card_data.card_id;

    // Inlined from cards.cpp to avoid linking with the library from application layer
    CARD_TYPE type;
    if(card_id < 35) {
        type = CARD_TYPE::CARD_RED;
    } else if(card_id < 69 && card_id >= 35) {
        type = CARD_TYPE::CARD_BLUE;
    } else {
        type = CARD_TYPE::CARD_RED;
    }

    switch(type) {
    case CARD_RED: return ((player->resources[0] - card_data.cost >= 0));
    case CARD_BLUE: return ((player->resources[1] - card_data.cost >= 0));
    case CARD_GREEN: return ((player->resources[2] - card_data.cost >= 0));
    default: return false;
    }
}

/**
 * Renders an overlay that displays a message that the game needs to recompile (because some settings has changed).
 */
static void debug_render_needs_recompilation_popup()
{
    ImGuiIO &io = ImGui::GetIO();
    f32 offset = (io.DisplaySize.x * 0.025F);
    ImVec2 vec(io.DisplaySize.x - offset, offset);
    ImGui::SetNextWindowPos(vec, ImGuiCond_Always, ImVec2(1.0f, 0.0f)); // what is pivot?

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDecoration |
                             ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    ImGui::Begin("NeedsRecompile", nullptr, flags);

    const ImVec4 RED = { 1.0f, 0.0f, 0.0f, 1.0f };
    ImGui::TextColored(RED, "SOME SETTINGS CHANGED");
    ImGui::Separator();
    ImGui::TextColored(RED, "RECOMPILATION NEEDED");

    ImGui::End();
}

/**
 * Renders a dropdown menu of config options from config.h that the game was compiled with.
 */
static void debug_render_dropdown_menu()
{
    if(ImGui::BeginMenu("Debug Settings")) {

        if(ImGui::MenuItem("DEBUG_IMGUI", "", &g_debug_flags.debug_imgui)) {
            g_debug_flags_changed = true;
        }
        if(ImGui::MenuItem("LOG_DEBUG", "", &g_debug_flags.log_enabled)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }
        if(ImGui::MenuItem("AUTOPLAY", "", &g_debug_flags.autoplay)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }
        if(ImGui::MenuItem("DEBUG_TEXT", "", &g_debug_flags.debug_text)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }
        if(ImGui::MenuItem("TEXTURE_MAP", "", &g_debug_flags.texture_map)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }
        if(ImGui::MenuItem("SPEED_ANIMATION", "", &g_debug_flags.speed_animation)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }
        if(ImGui::MenuItem("VFX_LOOKUP", "", &g_debug_flags.vfx_lookup)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }
        if(ImGui::MenuItem("INPUT_LUT", "", &g_debug_flags.input_lut)) {
            g_debug_flags_changed = true;
            LOG_WARN("NOT IMPLEMENTED\n");
        }

        ImGui::EndMenu();
    }
}

    #endif
#endif
