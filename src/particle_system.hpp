#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

#include <random>

// Weather particles (rain and wind).
class ParticleSystem
{
public:
    void init(RenderSystem *renderer_arg);

    // spawn, recycle and remove particles, and fade the fog
    void step(float elapsed_ms);

    void reset();

    void choose_random_weather();
    void set_weather(WeatherType new_weather);
    WeatherType get_weather() const { return weather; }
    bool is_raining() const { return weather == WeatherType::RAIN; }
    bool is_windy() const { return weather == WeatherType::WIND; }

    // which way the wind blows: (1, 0) or (-1, 0) on windy days, (0, 0) otherwise
    // TODO add back and forth
    vec2 get_wind_direction() const { return is_windy() ? wind_direction : vec2(0.f); }

    // debug: Y switches between sunny and rain, U between sunny and wind
    void toggle_rain();
    void toggle_wind();

    void restore_weather(WeatherType saved_weather, bool wind_blows_right);

private:
    RenderSystem *renderer = nullptr;

    WeatherType weather = WeatherType::SUNNY;
    vec2 wind_direction = {1.f, 0.f}; // picked at random each time the wind starts

    // ---- Wind ----
    void update_wind();
    void spawn_wind_streak(float x);
    Entity create_wind_streak(vec2 pos, vec2 velocity, vec2 size);
    float upwind_edge_x() const; // x just past the side of the map the wind blows from

    // ---- Rain ----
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