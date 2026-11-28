#pragma once
#include "tiny_ecs.hpp"
#include <optional>

class AnimationSystem
{
public:
    void step(float elapsed_ms, std::optional<Entity> only_entity = std::nullopt);
};
