#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

#include <random>

// The weather for one whole day. To add a new one: add it above COUNT, give it a
// chance in WEATHER_CHANCES (particle_system.cpp), and make step() draw it.
enum class WeatherType
{
    SUNNY, // no particles
    RAIN,
    WIND,
    COUNT
};

// Weather particles (rain and wind). To add a new effect (snow, leaves, ...):
// give it a component, a create_ function, and an update_ function, then call it from step().
class ParticleSystem
{
public:
    void init(RenderSystem *renderer_arg);

    // spawn, recycle and remove particles, and fade the fog
    void step(float elapsed_ms);

    // back to the start-of-game weather
    void reset();

    // weather for the day: picked at random after each full day/night cycle
    void choose_random_weather();
    void set_weather(WeatherType new_weather);
    WeatherType get_weather() const { return weather; }
    bool is_raining() const { return weather == WeatherType::RAIN; }
    bool is_windy() const { return weather == WeatherType::WIND; }
    bool is_sunny() const { return weather == WeatherType::SUNNY; }
    

    // which way the wind blows: (1, 0) or (-1, 0) on windy days, (0, 0) otherwise
    vec2 get_wind_direction() const { return is_windy() ? wind_direction : vec2(0.f); }

    // debug: Y switches between sunny and rain, U between sunny and wind
    void toggle_rain();
    void toggle_wind();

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