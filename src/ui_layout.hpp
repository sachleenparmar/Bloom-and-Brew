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