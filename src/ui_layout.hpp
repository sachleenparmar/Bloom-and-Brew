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