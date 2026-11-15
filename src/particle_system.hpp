#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

#include <random>

// Weather particles (rain for now). To add a new effect (snow, leaves, ...):
// give it a component, a create_ function, and an update_ function, then call it from step().
class ParticleSystem
{
public:
    void init(RenderSystem *renderer_arg);

    // spawn, recycle and remove particles, and fade the fog
    void step(float elapsed_ms);

    // back to the start-of-game weather
    void reset();

    // rain on/off
    void set_raining(bool raining);
    void toggle_rain();
    bool is_raining() const { return raining; }

private:
    RenderSystem *renderer = nullptr;

    // ---- Rain ----
    bool raining = true;
    void update_rain();
    void spawn_rain_drop(float y);
    Entity create_rain_drop(vec2 pos, vec2 velocity, vec2 size);
    float random_rain_x();

    // ---- Fog (follows the rain) ----
    void update_fog(float elapsed_ms);

    // ---- Random numbers ----
    std::default_random_engine rng{std::random_device{}()};
    std::uniform_real_distribution<float> uniform_dist{0.f, 1.f}; // number between 0..1
};