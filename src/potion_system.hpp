#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"

class PotionSystem{
public:
    /* Update flying potions' positions and handle landing */
    void step(float elapsed_ms_since_last_update);

    /* Initialize the potion's launch state and begin flight toward the target */
    void launchPotion(Entity potion_entity, vec2 target_pos);
private:
    const float FLIGHT_DURATION_SECONDS = 1.5f;
    const float GRAVITY = 300.f;
};