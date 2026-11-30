#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"
#include "sound_utils.hpp"

#include <random>
#include <string>

// The weather for one whole day. To add a new one: add it above COUNT, give it a
// chance in WEATHER_CHANCES (particle_system.cpp), and make step() draw it.
enum class WeatherType
{
    SUNNY, // no particles
    RAIN,
    WIND,
    HEATWAVE,     // orange haze
    SNOWSTORM,    // falling snow
    THUNDERSTORM, // rain + lightning flashes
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
    bool is_snowy() const { return weather == WeatherType::SNOWSTORM; }
    bool is_lightning() const { return weather == WeatherType::THUNDERSTORM; }
    bool is_heat() const { return weather == WeatherType::HEATWAVE; }
    // rain drops fall in rain and thunderstorms (but only RAIN makes potions splatter)
    bool has_rain_particles() const { return weather == WeatherType::RAIN || weather == WeatherType::THUNDERSTORM; }

    // gameplay effects of the weather (1 = normal speed)
    float ai_speed_multiplier() const;    // heatwave: AI moves slower
    float world_speed_multiplier() const; // snowstorm: everything moves slower
    // lightning only breaks things during normal gameplay (not in the tutorial or while paused)
    void set_lightning_can_break(bool can_break) { lightning_can_break = can_break; }

    // name used in the UI and in save files, e.g. "SNOWSTORM"
    static const char *weather_name(WeatherType type);
    // reverse of weather_name; returns false if the name is unknown
    static bool weather_from_name(const std::string &name, WeatherType &out);
    std::vector<Mix_Chunk *> thunder_sounds;


    // which way the wind blows: (1, 0) or (-1, 0) on windy days, (0, 0) otherwise
    vec2 get_wind_direction() const { return is_windy() ? wind_direction : vec2(0.f); }

    // debug: Y switches between sunny and rain, U between sunny and wind
    void toggle_rain();
    void toggle_wind();
    // debug: I cycles sunny -> rain -> wind -> heatwave -> snowstorm -> thunderstorm
    void cycle_extra_weather();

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

    // ---- Snow ----
    void update_snow();
    void spawn_snowflake(float y);
    Entity create_snowflake(vec2 pos, vec2 velocity, vec2 size);
    float random_snow_x();

    // ---- Lightning (thunderstorm screen flashes) ----
    void update_lightning(float elapsed_ms);
    float lightning_timer_ms = 0.f; // time until the next flash
    float lightning_flash = 0.f;    // 1 right after a flash, fades to 0
    bool lightning_can_break = false;
    void spawn_lightning_bolt();    // zig-zag bolt from the sky to a spot near the player
    void create_bolt_segment(vec2 a, vec2 b, float width);
    Entity pick_lightning_target(vec2 player_pos); // a breakable item near the player, or Entity(0) for none
    void break_item(Entity item);                  // turns it into its material, with sparks

    // ---- Fog and tint (follow the weather) ----
    void update_fog(float elapsed_ms);
    // tint without the lightning flash added on top
    vec3 base_overhead_colour = vec3(1.f);
    float base_overhead_strength = 0.f;

    // ---- Random numbers ----
    std::default_random_engine rng{std::random_device{}()};
    std::uniform_real_distribution<float> uniform_dist{0.f, 1.f}; // number between 0..1
};