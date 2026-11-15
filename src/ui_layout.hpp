#pragma once

#include "common.hpp"

struct UIRect
{
    glm::vec2 position;
    glm::vec2 size;  
    
    // Check hover or click
    bool contains(glm::vec2 point) const {
        return point.x >= position.x &&
               point.x < position.x + size.x &&
               point.y >= position.y &&
               point.y < position.y + size.y;
    }
};

inline UIRect getMenuButtonRect()
{
    const float width = 150.f;
    const float height = 60.f;
    const float margin = 20.f;

    return UIRect{
        glm::vec2(window_width_px - width - margin, margin),
        glm::vec2(width, height)
    };
}

inline constexpr float MENU_SCALE = 2.f / 3.f;

inline UIRect getMenuPanelRect()
{
    const glm::vec2 panel_size = glm::vec2(620.f, 540.f) * MENU_SCALE;

    const glm::vec2 screen_size(
        static_cast<float>(window_width_px),
        static_cast<float>(window_height_px)
    );

    return UIRect{(screen_size - panel_size) * 0.5f, panel_size};
}

inline UIRect getMenuItemRect(int index)
{
    /*  0 → Resume
        1 → Manual
        2 → Load Game
        3 → Save
        4 → Save & Return to Home    */
    if (index < 0 || index >= 5){
        return UIRect{glm::vec2(0.f), glm::vec2(0.f)};
    };

    const UIRect panel = getMenuPanelRect();

    const float padding = 48.f * MENU_SCALE;
    const float button_height = 76.f * MENU_SCALE;
    const float button_gap = 16.f * MENU_SCALE;

    return UIRect{
        glm::vec2(panel.position.x + padding,
            panel.position.y + padding + index * (button_height + button_gap)),
        glm::vec2(panel.size.x - padding * 2.f, button_height)
    };
}

inline UIRect getTutorialInstructionRect()
{
    const float tutorial_ratio = 2.5f;
    return {{20.f, 20.f}, {1128.f / tutorial_ratio, 780.f / tutorial_ratio}};
}

inline UIRect getTutorialBackRect()
{
    return {{52.f, 263.f}, {190.f, 38.f}};
}

inline UIRect getTutorialNextRect()
{
    return {{249.f, 263.f}, {190.f, 38.f}};
}

inline UIRect getTutorialSkipRect()
{
    return {{window_width_px - 170.f, 96.f}, {150.f, 40.f}};
}

inline UIRect getTutorialGoalRect()
{
    return {{(window_width_px - 790.f) / 2.f, window_height_px - 104.f}, {790.f, 64.f}};
}

inline UIRect getTutorialTickRect()
{
    const UIRect goal = getTutorialGoalRect();
    return {goal.position + vec2(goal.size.x - 47.f, 17.f), {30.f, 30.f}};
}

inline UIRect getSaveDialogPanelRect()
{
    const glm::vec2 size(640.f, 300.f);
    const glm::vec2 screen(static_cast<float>(window_width_px),static_cast<float>(window_height_px));

    return {(screen - size) * 0.5f, size};
}

inline UIRect getSaveDialogButtonRect(int index, bool confirmation)
{
    const int button_count = confirmation ? 2 : 1;

    if (index < 0 || index >= button_count) return {glm::vec2(0.f), glm::vec2(0.f)};

    const UIRect panel = getSaveDialogPanelRect();
    const glm::vec2 button_size(240.f, 56.f);
    const float gap = 32.f;

    const float total_width = confirmation ? button_size.x * 2.f + gap : button_size.x;

    return {
        glm::vec2(
            panel.position.x + (panel.size.x - total_width) * 0.5f
                + index * (button_size.x + gap),
            panel.position.y + panel.size.y - 48.f - button_size.y
        ),
        button_size
    };
}
