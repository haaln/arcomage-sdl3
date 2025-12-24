#ifndef UI_H
#define UI_H

#include "Core/types.h"
#include "utils/vec.h"
#include <SDL3/SDL_pixels.h>
#include <cstddef>

// EXPERIMENTAL
class UI
{
    struct Layout {
        enum class Type { HORIZONTAL, VERTICAL };
        Type type;
        vec2_t position;
        vec2_t size;
        f32 padding;

        vec2_t space_available();
        void push_ui_element(vec2_t element_size);
    };

    const static size_t MAX_LAYOUT = 256;

    // NOTE: The hot and active variables are there to be able to defer the action until after all the UI elements have
    // been rendered. it generally makes things easier to reason about the UI state. Defer the actions until later
    // as well.
    u32 m_hot_id;
    u32 m_tool_bar_button_id;
    Layout m_layouts[MAX_LAYOUT];
    u32 m_layout_count;

    f32 m_button_scale;
    f32 m_text_scale;
    f32 m_tooltip_scale;

    void *m_renderer;

    bool m_mouse_pressed;

    enum class State {
        INACTIVE,
        HOVER,
        ACTIVE,
        CLICKED,
    };

    Layout pop_layout();
    Layout *top_layout();

    void push_layout(Layout layout);

  public:
    UI(void *renderer);

    State update_state(u32 id, aabb_t rect);

    void begin(vec2_t position, f32 padding);
    void begin_layout(Layout::Type kind, f32 padding);

    void begin_toolbar(u32 tool_current, f32 padding);
    void toolbar_button(vec2_t size, u32 id);
    void end_toolbar();

    bool button(const char *id, void *texture, void *hover_texture = NULL, void *clicked_texture = NULL);
    void text(const char *text, f32 scale);
    void tooltip(const char *text);

    void end_layout();
    void end();
};

#endif // UI_H
