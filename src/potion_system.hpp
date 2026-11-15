#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"
#include "score_system.hpp"

class PotionSystem{
public:
    void init(RenderSystem *renderer, ScoreSystem *score_system);
    /* Update flying potions' positions and handle landing */
    bool step(float elapsed_ms_since_last_update); // true if landing changed repellent coverage

    static std::vector<Entity> find_target_soils(const GrassTile &target);
    static std::vector<Entity> find_breakable_targets(const std::vector<Entity> &tiles);

    struct TrajectoryPoint{
        vec2 position;
        float height;
    };

    PotionSystem::TrajectoryPoint calculate_trajectory_point(glm::vec2 start_pos, glm::vec2 initial_velocity, float elapsed_seconds);

    /* Initialize the potion's launch state and begin flight toward the target */
    void launchPotion(Entity potion_entity, vec2 target_pos);

    static constexpr float FLIGHT_DURATION_SECONDS = 0.8f;
private:
    RenderSystem *renderer = nullptr;
    ScoreSystem *score_system = nullptr;
    const float GRAVITY = 900.f;
};