#include "particle_system.hpp"
#include "tiny_ecs_registry.hpp"

#include <algorithm>
#include <cstdio>

// ---- Weather tuning ----
// Chance of each weather being picked for the next day, in WeatherType order.
// They don't need to add up to 1: {3, 1} means sunny is 3 times as likely as rain.
const float WEATHER_CHANCES[(int)WeatherType::COUNT] = {
    0.5f, // SUNNY
    0.3f, // RAIN
    0.2f, // WIND
};
const WeatherType START_WEATHER = WeatherType::SUNNY; // weather on the first day of a new game

static const char *weather_name(WeatherType type)
{
    switch (type)
    {
    case WeatherType::SUNNY: return "SUNNY";
    case WeatherType::RAIN:  return "RAIN";
    case WeatherType::WIND:  return "WIND";
    default:                 return "UNKNOWN";
    }
}

// ---- Rain tuning ----
// (MAX_RAIN_DROPS stays in common.hpp because the renderer sizes its buffer with it)
const float RAIN_MARGIN = 300.f;      // spawn this far past the map edges so the sides aren't empty
const int RAIN_SPAWN_PER_FRAME = 5;   // ramp up slowly instead of all drops at once
const float RAIN_MIN_SPEED = 500.f;   // px per second
const float RAIN_SPEED_RANGE = 300.f; // + up to this much extra
const float RAIN_WIDTH = 2.f;         // px
const float RAIN_MIN_LENGTH = 12.f;   // px
const float RAIN_LENGTH_RANGE = 12.f; // + up to this much extra
const vec3 RAIN_COLOR = {0.6f, 0.75f, 1.f};

// ---- Wind tuning ----
// (MAX_WIND_STREAKS is in common.hpp next to MAX_RAIN_DROPS)
const float WIND_MARGIN = 300.f;      // streaks start and end this far past the map's sides
const int WIND_SPAWN_PER_FRAME = 3;   // ramp up slowly instead of all streaks at once
const float WIND_MIN_SPEED = 700.f;   // px per second
const float WIND_SPEED_RANGE = 400.f; // + up to this much extra
const float WIND_THICKNESS = 2.f;     // px
const float WIND_MIN_LENGTH = 40.f;   // px
const float WIND_LENGTH_RANGE = 50.f; // + up to this much extra
const vec3 WIND_COLOR = {0.78f, 0.78f, 0.8f}; // light grey

// ---- Fog tuning ----
const float FOG_FADE_SPEED = 0.7f; // higher = fog reacts to rain on/off faster

void ParticleSystem::init(RenderSystem *renderer_arg)
{
    this->renderer = renderer_arg;
}

void ParticleSystem::step(float elapsed_ms)
{
    update_rain();
    update_wind();
    update_fog(elapsed_ms);

    // new weather effects go here, e.g. update_snow();
}

void ParticleSystem::reset()
{
    set_weather(START_WEATHER);
}

// ---- Weather ----

// Called when a full day/night cycle ends (night -> day) to pick the next day's weather
void ParticleSystem::choose_random_weather()
{
    std::discrete_distribution<int> pick(std::begin(WEATHER_CHANCES), std::end(WEATHER_CHANCES));
    set_weather(static_cast<WeatherType>(pick(rng)));
}

// weather effect for weather icon
static std::vector<std::string> weather_effects(WeatherType type)
{
    switch (type)
    {
    case WeatherType::SUNNY: return {"Yellow seeds give double"};
    case WeatherType::RAIN:  return {"Blue seeds give double", "Ground is slippery", "Potions splatter around"};
    case WeatherType::WIND:  return {"White seeds give double", "Potions get blown sideways", "Walk faster with the wind"};
    default:                 return {};
    }
}

void ParticleSystem::set_weather(WeatherType new_weather)
{
    weather = new_weather;
    renderer->current_weather = weather_name(weather);
    renderer->current_weather_effects = weather_effects(weather);
    if (weather == WeatherType::WIND)
    {
        // each windy day blows left or right at random
        wind_direction = (uniform_dist(rng) < 0.5f) ? vec2(-1.f, 0.f) : vec2(1.f, 0.f);
        printf("[Weather] %s (blowing %s)\n", weather_name(weather), wind_direction.x > 0.f ? "right" : "left");
    } else{
        printf("[Weather] %s\n", weather_name(weather));
    }
    
}

void ParticleSystem::toggle_rain()
{
    set_weather(is_raining() ? WeatherType::SUNNY : WeatherType::RAIN);
}

void ParticleSystem::toggle_wind()
{
    set_weather(is_windy() ? WeatherType::SUNNY : WeatherType::WIND);
}

// ---- Rain ----

// Recycle drops that fell off the bottom, and top up to MAX_RAIN_DROPS while raining.
// When rain is turned off, the drops already falling finish their fall and are removed.
void ParticleSystem::update_rain()
{
    for (int i = (int)registry.rainDrops.entities.size() - 1; i >= 0; --i)
    {
        Entity e = registry.rainDrops.entities[i];
        Motion &m = registry.motions.get(e);
        if (m.position.y - m.scale.y / 2.f > world_bounds.max.y)
        {
            if (is_raining())
                m.position = {random_rain_x(), -uniform_dist(rng) * 50.f};
            else
                registry.remove_all_components_of(e);
        }
    }

    if (is_raining())
    {
        int spawned = 0;
        while (registry.rainDrops.size() < MAX_RAIN_DROPS && spawned < RAIN_SPAWN_PER_FRAME)
        {
            spawn_rain_drop(-uniform_dist(rng) * window_height_px);
            ++spawned;
        }
    }
}

// One drop at a random x, with random speed and length so the rain looks natural
void ParticleSystem::spawn_rain_drop(float y)
{
    float speed = RAIN_MIN_SPEED + uniform_dist(rng) * RAIN_SPEED_RANGE;
    float length = RAIN_MIN_LENGTH + uniform_dist(rng) * RAIN_LENGTH_RANGE;
    create_rain_drop({random_rain_x(), y}, {0.f, speed}, {RAIN_WIDTH, length});
}

// Physics moves the drop using its velocity; the renderer draws all drops in one instanced call
Entity ParticleSystem::create_rain_drop(vec2 pos, vec2 velocity, vec2 size)
{
    Entity e = Entity();

    Motion &m = registry.motions.emplace(e);
    m.position = pos;
    m.velocity = velocity;
    m.scale = size;

    registry.rainDrops.emplace(e);
    registry.colors.insert(e, RAIN_COLOR);
    registry.renderRequests.insert(e, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
                                       EFFECT_ASSET_ID::EGG,
                                       GEOMETRY_BUFFER_ID::RAIN_DROP,
                                       RENDER_LAYER::RAIN});
    return e;
}

float ParticleSystem::random_rain_x()
{
    return -RAIN_MARGIN + uniform_dist(rng) * (world_bounds.max.x + 2.f * RAIN_MARGIN);
}

// ---- Wind ----

// Same idea as rain, but sideways: streaks enter on the upwind side and leave on the downwind side.
// When the wind stops (or turns around), the streaks already blowing finish crossing and are removed.
void ParticleSystem::update_wind()
{
    const float left_edge = world_bounds.min.x - WIND_MARGIN;
    const float right_edge = world_bounds.max.x + WIND_MARGIN;

    for (int i = (int)registry.windStreaks.entities.size() - 1; i >= 0; --i)
    {
        Entity e = registry.windStreaks.entities[i];
        Motion &m = registry.motions.get(e);
        const float half_length = m.scale.x / 2.f;
        const bool gone = (m.velocity.x > 0.f) ? (m.position.x - half_length > right_edge)
                                               : (m.position.x + half_length < left_edge);
        if (!gone)
            continue;

        const bool same_direction = (m.velocity.x > 0.f) == (wind_direction.x > 0.f);
        if (is_windy() && same_direction)
            m.position = {upwind_edge_x(), world_bounds.min.y + uniform_dist(rng) * (world_bounds.max.y - world_bounds.min.y)};
        else
            registry.remove_all_components_of(e);
    }

    if (is_windy())
    {
        int spawned = 0;
        while (registry.windStreaks.size() < MAX_WIND_STREAKS && spawned < WIND_SPAWN_PER_FRAME)
        {
            // spread new streaks across the map so the wind shows up right away
            spawn_wind_streak(world_bounds.min.x + uniform_dist(rng) * (world_bounds.max.x - world_bounds.min.x));
            ++spawned;
        }
    }
}

// One streak at a random height, with random speed and length so the wind looks natural
void ParticleSystem::spawn_wind_streak(float x)
{
    float y = world_bounds.min.y + uniform_dist(rng) * (world_bounds.max.y - world_bounds.min.y);
    float speed = WIND_MIN_SPEED + uniform_dist(rng) * WIND_SPEED_RANGE;
    float length = WIND_MIN_LENGTH + uniform_dist(rng) * WIND_LENGTH_RANGE;
    create_wind_streak({x, y}, wind_direction * speed, {length, WIND_THICKNESS});
}

// Drawn by the renderer's rain instanced draw, in grey (see RenderSystem::RainInstancedDraw)
Entity ParticleSystem::create_wind_streak(vec2 pos, vec2 velocity, vec2 size)
{
    Entity e = Entity();

    Motion &m = registry.motions.emplace(e);
    m.position = pos;
    m.velocity = velocity;
    m.scale = size;

    registry.windStreaks.emplace(e);
    registry.colors.insert(e, WIND_COLOR);
    registry.renderRequests.insert(e, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
                                       EFFECT_ASSET_ID::EGG,
                                       GEOMETRY_BUFFER_ID::RAIN_DROP,
                                       RENDER_LAYER::RAIN});
    return e;
}

float ParticleSystem::upwind_edge_x() const
{
    return (wind_direction.x > 0.f) ? world_bounds.min.x - WIND_MARGIN
                                    : world_bounds.max.x + WIND_MARGIN;
}

// ---- Fog ----

// fade the fog in while it rains and out when it stops
void ParticleSystem::update_fog(float elapsed_ms)
{

    vec3 overhead_colour_t = vec3(1.);
    float overhead_strength_t = 0.;
    float fog_target = 0.f;
     float radius_target = 100000.f;
    if (weather == WeatherType::WIND){
        overhead_colour_t = vec3(0.227, 0.290, 0.286);
        overhead_strength_t = 0.4f;
        fog_target = 1.f;
    } else if (weather == WeatherType::SUNNY){
        overhead_colour_t = vec3(0.980, 0.890, 0.098);
        overhead_strength_t = 0.1f;
        fog_target = 0.4f;
    } else if (weather == WeatherType::RAIN){
        overhead_colour_t = vec3(0.098, 0.525, 0.980);
        overhead_strength_t = 0.2f;
        fog_target = 1.2f;
        radius_target = 7.f * ground_tile_size;
    }
    
    float t = std::min(1.f, elapsed_ms / 1000.f * FOG_FADE_SPEED);
    renderer->fog_amount += (fog_target - renderer->fog_amount) * t;
    renderer->overhead_colour += (overhead_colour_t- renderer->overhead_colour)* t;
    renderer->overhead_strength += (overhead_strength_t- renderer->overhead_strength)* t;
     if (!renderer->fog_wall_locked && !registry.players.entities.empty())
    {
        renderer->fog_centre = registry.motions.get(registry.players.entities[0]).position;
        renderer->fog_radius += (radius_target - renderer->fog_radius) * t;
    }
}