#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"
#include "score_system.hpp"

#include <random>
#include <SDL_mixer.h>

class PotionSystem{
public:
    void init(RenderSystem *renderer, ScoreSystem *score_system);
    /* Update flying potions' positions and handle landing */
    bool step(float elapsed_ms_since_last_update); // Always false after removing repellant. 

    static std::vector<Entity> find_target_soils(const GrassTile &target);
    static std::vector<Entity> find_flowers_on_tile(const GrassTile &target);

    // rain version of find_target_soils: the centre tile plus tiles scattered at random nearby
    std::vector<Entity> find_splatter_soils(const GrassTile &target);
    static std::vector<Entity> find_breakable_targets(const std::vector<Entity> &tiles);

    struct TrajectoryPoint{
        vec2 position;
        float height;
    };

    PotionSystem::TrajectoryPoint calculate_trajectory_point(glm::vec2 start_pos, glm::vec2 initial_velocity, float elapsed_seconds);

    /* Initialize the potion's launch state and begin flight toward the target */
    // wind_offset: extra push the potion picks up during the flight (it lands at target_pos + wind_offset)
    void launchPotion(Entity potion_entity, vec2 target_pos, vec2 wind_offset = {0.f, 0.f});

    static constexpr float FLIGHT_DURATION_SECONDS = 0.8f;

    Mix_Chunk *bomb_sound = nullptr;
    std::vector<Mix_Chunk *> potion_splash_sounds;
private:
    RenderSystem *renderer = nullptr;
    ScoreSystem *score_system = nullptr;
    const float GRAVITY = 900.f;
    std::default_random_engine rng{std::random_device{}()};
};