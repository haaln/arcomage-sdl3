
#include "Core/StdAfx.h"

#include "Game/game.h"
#include "Platform/global_memory.h"
#include "dear-imgui/imgui.h"

static void show_memory_stats(memory_t *Memory)
{
    ImGui::Begin("Memory", &Memory->game->debugflags.memory_allocator_stats);

    // Helper function to format bytes
    auto format_bytes = [](size_t bytes) -> std::string {
        const char *units[] = { "B", "KB", "MB", "GB" };
        double size = static_cast<double>(bytes);
        int unit_index = 0;

        while(size >= 1024.0 && unit_index < 3) {
            size /= 1024.0;
            unit_index++;
        }

        char buffer[64];
        if(unit_index == 0) {
            snprintf(buffer, sizeof(buffer), "%.0f %s", size, units[unit_index]);
        } else {
            snprintf(buffer, sizeof(buffer), "%.2f %s", size, units[unit_index]);
        }
        return std::string(buffer);
    };

    // Helper function to draw memory bar visualization

    auto draw_memory_bar_stack = [&](const char *label,
                                     StackAllocator *stack,
                                     ImVec4 used_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f)) {
        if(!stack || !stack->m_buffer) {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s: Not initialized", label);
            return;
        }

        float usage_ratio = stack->m_bufferLength > 0
                                ? static_cast<float>(stack->m_offset) / static_cast<float>(stack->m_bufferLength)
                                : 0.0f;

        // Memory bar dimensions
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        // TODO: make it resize with window (ImGui NextWindowSize)
        ImVec2 canvas_size = ImVec2(300, 30);
        ImDrawList *draw_list = ImGui::GetWindowDrawList();

        // Background
        draw_list->AddRectFilled(
            canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), IM_COL32(40, 40, 40, 255));

        // Used memory
        if(usage_ratio > 0.0f) {
            float used_width = canvas_size.x * usage_ratio;
            draw_list->AddRectFilled(
                canvas_pos,
                ImVec2(canvas_pos.x + used_width, canvas_pos.y + canvas_size.y),
                ImGui::ColorConvertFloat4ToU32(used_color));
        }

        // Border
        draw_list->AddRect(
            canvas_pos,
            ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
            IM_COL32(128, 128, 128, 255));

        // Usage percentage text
        char percentage_text[32];
        snprintf(percentage_text, sizeof(percentage_text), "%.1f%%", usage_ratio * 100.0f);
        ImVec2 text_size = ImGui::CalcTextSize(percentage_text);
        draw_list->AddText(
            ImVec2(
                canvas_pos.x + (canvas_size.x - text_size.x) * 0.5f,
                canvas_pos.y + (canvas_size.y - text_size.y) * 0.5f),
            IM_COL32(255, 255, 255, 255),
            percentage_text);

        // Invisible button for tooltip
        ImGui::InvisibleButton((std::string("##") + label).c_str(), canvas_size);

        if(ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("%s Details", label);
            ImGui::Separator();
            ImGui::Text("Address: 0x%p", stack->m_buffer);
            ImGui::Text("Used: %s", format_bytes(stack->m_offset).c_str());
            ImGui::Text("Capacity: %s", format_bytes(stack->m_bufferLength).c_str());
            ImGui::Text("Free: %s", format_bytes(stack->m_bufferLength - stack->m_offset).c_str());
            ImGui::Text("Usage: %.2f%%", usage_ratio * 100.0f);

            if(usage_ratio > 0.0f) {
                // ImGui::Text("Usage: %s", usage_ratio > 0.9f ? "High" : usage_ratio > 0.7f ? "Medium" :
                // "Low");
                ImVec4 text = {};
                if(usage_ratio < 0.5f) {
                    text = ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
                } else if(usage_ratio < 0.8f) {
                    text = ImVec4(0.8f, 0.6f, 0.2f, 1.0f);
                } else {
                    text = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
                }
                ImGui::TextColored(
                    text,
                    "USAGE: %s",
                    usage_ratio > 0.9f   ? "HIGH"
                    : usage_ratio > 0.7f ? "MEDIUM"
                                         : "LOW");
            }
            ImGui::EndTooltip();
        }

        ImGui::NewLine();
    };

    auto draw_memory_bar_arena = [&](const char *label,
                                     ArenaAllocator *arena,
                                     ImVec4 used_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f)) {
        if(!arena || !arena->m_buffer) {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s: Not initialized", label);
            return;
        }

        float usage_ratio =
            arena->m_capacity > 0 ? static_cast<float>(arena->m_offset) / static_cast<float>(arena->m_capacity) : 0.0f;

        // Memory bar dimensions
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        ImVec2 canvas_size = ImVec2(300, 30);
        ImDrawList *draw_list = ImGui::GetWindowDrawList();

        // Background
        draw_list->AddRectFilled(
            canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), IM_COL32(40, 40, 40, 255));

        // Used memory
        if(usage_ratio > 0.0f) {
            float used_width = canvas_size.x * usage_ratio;
            draw_list->AddRectFilled(
                canvas_pos,
                ImVec2(canvas_pos.x + used_width, canvas_pos.y + canvas_size.y),
                ImGui::ColorConvertFloat4ToU32(used_color));
        }

        // Border
        draw_list->AddRect(
            canvas_pos,
            ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
            IM_COL32(128, 128, 128, 255));

        // Usage percentage text
        char percentage_text[32];
        snprintf(percentage_text, sizeof(percentage_text), "%.1f%%", usage_ratio * 100.0f);
        ImVec2 text_size = ImGui::CalcTextSize(percentage_text);
        draw_list->AddText(
            ImVec2(
                canvas_pos.x + (canvas_size.x - text_size.x) * 0.5f,
                canvas_pos.y + (canvas_size.y - text_size.y) * 0.5f),
            IM_COL32(255, 255, 255, 255),
            percentage_text);

        // Invisible button for tooltip
        ImGui::InvisibleButton((std::string("##") + label).c_str(), canvas_size);

        if(ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("%s Details", label);
            ImGui::Separator();
            ImGui::Text("Address: 0x%p", arena->m_buffer);
            ImGui::Text("Used: %s", format_bytes(arena->m_offset).c_str());
            ImGui::Text("Capacity: %s", format_bytes(arena->m_capacity).c_str());
            ImGui::Text("Free: %s", format_bytes(arena->m_capacity - arena->m_offset).c_str());
            ImGui::Text("Usage: %.2f%%", usage_ratio * 100.0f);

            if(usage_ratio > 0.0f) {
                ImGui::Text("Usage: %s", usage_ratio > 0.9f ? "High" : usage_ratio > 0.7f ? "Medium" : "Low");
            }
            ImGui::EndTooltip();
        }

        ImGui::NewLine();
    };

    // FOR POD ALLOCATOR
    auto draw_memory_bar_pool_pod = [&](const char *label,
                                        const pool_t *pool,
                                        ImVec4 used_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f)) {
        if(!pool || !pool->buffer) {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s: Not initialized", label);
            return;
        }

        size_t usage = pool->chunk_size * pool->chunks_in_use;
        float usage_ratio = pool->capacity > 0 ? static_cast<float>(usage) / static_cast<float>(pool->capacity) : 0.0f;

        // Memory bar dimensions
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        ImVec2 canvas_size = ImVec2(300, 30);
        ImDrawList *draw_list = ImGui::GetWindowDrawList();

        // Background
        draw_list->AddRectFilled(
            canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), IM_COL32(40, 40, 40, 255));

        // Used memory
        if(usage_ratio > 0.0f) {
            float used_width = canvas_size.x * usage_ratio;
            draw_list->AddRectFilled(
                canvas_pos,
                ImVec2(canvas_pos.x + used_width, canvas_pos.y + canvas_size.y),
                ImGui::ColorConvertFloat4ToU32(used_color));
        }

        // Border
        draw_list->AddRect(
            canvas_pos,
            ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
            IM_COL32(128, 128, 128, 255));

        // Usage percentage text
        char percentage_text[32];
        snprintf(percentage_text, sizeof(percentage_text), "%.1f%%", usage_ratio * 100.0f);
        ImVec2 text_size = ImGui::CalcTextSize(percentage_text);
        draw_list->AddText(
            ImVec2(
                canvas_pos.x + (canvas_size.x - text_size.x) * 0.5f,
                canvas_pos.y + (canvas_size.y - text_size.y) * 0.5f),
            IM_COL32(255, 255, 255, 255),
            percentage_text);

        // Invisible button for tooltip
        ImGui::InvisibleButton((std::string("##") + label).c_str(), canvas_size);

        if(ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("%s Details", label);
            ImGui::Separator();
            ImGui::Text("Address: 0x%p", pool->buffer);
            ImGui::Text("Used: %s", format_bytes(usage).c_str());
            ImGui::Text("Capacity: %s", format_bytes(pool->capacity).c_str());
            ImGui::Text("Free: %s", format_bytes(pool->capacity - usage).c_str());
            ImGui::Text("Usage: %.2f%%", usage_ratio * 100.0f);

            if(usage_ratio > 0.0f) {
                ImGui::Text("Usage: %s", usage_ratio > 0.9f ? "High" : usage_ratio > 0.7f ? "Medium" : "Low");
            }
            ImGui::EndTooltip();
        }

        ImGui::NewLine();
    };

    // FOR POD ALLOCATOR
    auto draw_memory_bar = [&](const char *label,
                               const arena_t *arena,
                               ImVec4 used_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f)) {
        if(!arena || !arena->buffer) {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "%s: Not initialized", label);
            return;
        }

        float usage_ratio =
            arena->capacity > 0 ? static_cast<float>(arena->offset) / static_cast<float>(arena->capacity) : 0.0f;

        // Memory bar dimensions
        ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
        ImVec2 canvas_size = ImVec2(300, 30);
        ImDrawList *draw_list = ImGui::GetWindowDrawList();

        // Background
        draw_list->AddRectFilled(
            canvas_pos, ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y), IM_COL32(40, 40, 40, 255));

        // Used memory
        if(usage_ratio > 0.0f) {
            float used_width = canvas_size.x * usage_ratio;
            draw_list->AddRectFilled(
                canvas_pos,
                ImVec2(canvas_pos.x + used_width, canvas_pos.y + canvas_size.y),
                ImGui::ColorConvertFloat4ToU32(used_color));
        }

        // Border
        draw_list->AddRect(
            canvas_pos,
            ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
            IM_COL32(128, 128, 128, 255));

        // Usage percentage text
        char percentage_text[32];
        snprintf(percentage_text, sizeof(percentage_text), "%.1f%%", usage_ratio * 100.0f);
        ImVec2 text_size = ImGui::CalcTextSize(percentage_text);
        draw_list->AddText(
            ImVec2(
                canvas_pos.x + (canvas_size.x - text_size.x) * 0.5f,
                canvas_pos.y + (canvas_size.y - text_size.y) * 0.5f),
            IM_COL32(255, 255, 255, 255),
            percentage_text);

        // Invisible button for tooltip
        ImGui::InvisibleButton((std::string("##") + label).c_str(), canvas_size);

        if(ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("%s Details", label);
            ImGui::Separator();
            ImGui::Text("Address: 0x%p", arena->buffer);
            ImGui::Text("Used: %s", format_bytes(arena->offset).c_str());
            ImGui::Text("Capacity: %s", format_bytes(arena->capacity).c_str());
            ImGui::Text("Free: %s", format_bytes(arena->capacity - arena->offset).c_str());
            ImGui::Text("Usage: %.2f%%", usage_ratio * 100.0f);

            if(usage_ratio > 0.0f) {
                ImGui::Text("Usage: %s", usage_ratio > 0.9f ? "High" : usage_ratio > 0.7f ? "Medium" : "Low");
            }
            ImGui::EndTooltip();
        }

        ImGui::NewLine();
    };

    // Main memory statistics
    if(Memory) {
        ImGui::Text("Game Memory Overview");
        ImGui::Separator();

        // Assuming GameMemory_t has common arena fields - adjust as needed
        // You'll need to replace these with actual fields from your GameMemory_t structure

        ImVec4 bar_size(0.8f, 0.6f, 0.2f, 1.0f);
        draw_memory_bar("Permanent Arena", Memory->permanent_arena, bar_size);
        draw_memory_bar("Frame Arena", Memory->frame_arena, bar_size);
        draw_memory_bar_arena("Game Arena", Memory->game->game_arena, bar_size);
        draw_memory_bar_stack("Game Stack Allocator", Memory->game->game_stack_allocator, bar_size);
        if(Memory->game->instance) {
            draw_memory_bar_arena("Instance Arena", Memory->game->instance->instance_arena, bar_size);
            draw_memory_bar_pool_pod("Instance Pool Allocator", Memory->game->instance->card_pool, bar_size);
        }
        ImGui::Spacing();
        ImGui::Text("Memory Layout Visualization");
        ImGui::Separator();

        // const char *segment_names[] = {
        //     "Permanent Arena",
        //     "Frame Arena",
        //     "Assets",
        //     "Game Arena",
        //     "Game Stack Allocator",
        //     "Instance Arena",
        //     "Instance Card Pool Allocator",
        // };

        ImGui::NewLine();
        ImGui::Spacing();

        // Runtime statistics
        ImGui::Text("Runtime Statistics");
        ImGui::Separator();

        // General stats
        // ImGui::Text("Total Allocations: %d", Memory->memory_allocated);
        // ImGui::Text("Peak Memory Usage: %d", Memory->peak_memory_usage);
        ImGui::Text("Current Frame: %d", Memory->platform_context->frame_metrics.frame_count);

        // Memory pressure indicator
        ImGui::Spacing();
        ImGui::Text("Memory Pressure:");
        ImGui::SameLine();

        // This would be calculated based on your actual memory usage
        float pressure = 0.3f; // Replace with actual calculation
        ImVec4 pressure_color;
        const char *pressure_text;

        if(pressure < 0.5f) {
            pressure_color = ImVec4(0.2f, 0.8f, 0.2f, 1.0f);
            pressure_text = "LOW";
        } else if(pressure < 0.8f) {
            pressure_color = ImVec4(0.8f, 0.6f, 0.2f, 1.0f);
            pressure_text = "MEDIUM";
        } else {
            pressure_color = ImVec4(0.8f, 0.2f, 0.2f, 1.0f);
            pressure_text = "HIGH";
        }

        ImGui::TextColored(pressure_color, "%s", pressure_text);

        if(ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            ImGui::Text("Memory Pressure Levels:");
            ImGui::Text("LOW: < 50%% of total capacity");
            ImGui::Text("MEDIUM: 50%% - 80%% of capacity");
            ImGui::Text("HIGH: > 80%% of capacity");
            ImGui::EndTooltip();
        }
    } else {
        ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f), "Memory structure not available");
    }

    ImGui::End();
}
