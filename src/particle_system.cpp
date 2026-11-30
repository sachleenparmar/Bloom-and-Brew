#include "particle_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

// ---- Weather tuning ----
// Chance of each weather being picked for the next day, in WeatherType order.
// They don't need to add up to 1: {3, 1} means sunny is 3 times as likely as rain.
const float WEATHER_CHANCES[(int)WeatherType::COUNT] = {
    0.35f, // SUNNY
    0.2f,  // RAIN
    0.15f, // WIND
    0.1f,  // HEATWAVE
    0.1f,  // SNOWSTORM
    0.1f,  // THUNDERSTORM
};
const WeatherType START_WEATHER = WeatherType::SUNNY; // weather on the first day of a new game

const char *ParticleSystem::weather_name(WeatherType type)
{
    switch (type)
    {
    case WeatherType::SUNNY:        return "SUNNY";
    case WeatherType::RAIN:         return "RAIN";
    case WeatherType::WIND:         return "WIND";
    case WeatherType::HEATWAVE:     return "HEATWAVE";
    case WeatherType::SNOWSTORM:    return "SNOWSTORM";
    case WeatherType::THUNDERSTORM: return "THUNDERSTORM";
    default:                        return "UNKNOWN";
    }
}

bool ParticleSystem::weather_from_name(const std::string &name, WeatherType &out)
{
    for (int i = 0; i < (int)WeatherType::COUNT; i++)
    {
        if (name == weather_name((WeatherType)i))
        {
            out = (WeatherType)i;
            return true;
        }
    }
    return false;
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

// ---- Snow tuning ----
// (MAX_SNOWFLAKES is in common.hpp next to MAX_RAIN_DROPS)
const float SNOW_MARGIN = 300.f;     // spawn this far past the map edges
const int SNOW_SPAWN_PER_FRAME = 10; // ramp up slowly
const float SNOW_MIN_SPEED = 160.f;  // px per second, slower than rain
const float SNOW_SPEED_RANGE = 140.f; // + up to this much extra
const float SNOW_DRIFT = 60.f;       // max sideways px per second
const float SNOW_MIN_SIZE = 3.f;     // px
const float SNOW_SIZE_RANGE = 3.f;   // + up to this much extra
const vec3 SNOW_COLOR = {1.f, 1.f, 1.f};

// ---- Lightning tuning ----
const float LIGHTNING_MIN_GAP_MS = 3000.f;   // shortest time between flashes
const float LIGHTNING_GAP_RANGE_MS = 6000.f; // + up to this much extra
const float LIGHTNING_FADE_SPEED = 4.f;      // higher = flash disappears faster
const float LIGHTNING_STRENGTH = 1.5f;       // how white the screen goes at the peak
const float BOLT_LIFETIME_MS = 250.f;        // how long a bolt stays on screen
const int BOLT_SEGMENTS = 10;                // zig-zag pieces per bolt
const float BOLT_HEIGHT = 700.f;             // px from the top of the bolt to where it lands
const float BOLT_JAGGEDNESS = 40.f;          // max sideways px each piece can wander
const float BOLT_WIDTH = 5.f;                // px
const float BOLT_BRANCH_CHANCE = 0.3f;       // chance each piece sprouts a small side branch
const vec2 BOLT_STRIKE_RANGE = {600.f, 350.f}; // lands this far from the player at most
const vec3 BOLT_COLOR = {1.f, 0.9f, 0.2f};     // yellow
const float LIGHTNING_HIT_CHANCE = 0.5f;       // chance a strike aims at an item instead of empty ground
const int SPARK_COUNT = 8;                     // little lines that burst out when an item breaks
const float SPARK_LENGTH = 35.f;               // px

// ---- Weather gameplay tuning ----
const float HEATWAVE_AI_SPEED = 0.5f;   // AI moves at half speed in a heatwave
const float SNOWSTORM_WORLD_SPEED = 0.6f; // everything moves at 60% speed in a snowstorm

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
    update_snow();
    update_lightning(elapsed_ms);
    update_fog(elapsed_ms);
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
    case WeatherType::SUNNY: return {"SUNNY", "No seed bonus"};
    case WeatherType::RAIN:  return {"RAIN", "Blue seeds give double", "Potions splatter around"};
    case WeatherType::WIND:  return {"WIND", "No seed bonus", "Potions get blown sideways"};
    case WeatherType::HEATWAVE:     return {"HEATWAVE", "Red seeds give double", "Creatures move slower"};
    case WeatherType::SNOWSTORM:    return {"SNOWSTORM", "White seeds give double", "Everything moves slower"};
    case WeatherType::THUNDERSTORM: return {"THUNDERSTORM", "Yellow seeds give double", "Lightning breaks things"};
    default:                 return {};
    }
}

void ParticleSystem::set_weather(WeatherType new_weather)
{
    weather = new_weather;
    renderer->current_weather = weather_name(weather);
    renderer->current_weather_effects = weather_effects(weather);

    // slow snowflakes would keep falling into the next weather for a while, so clear them now
    if (weather != WeatherType::SNOWSTORM)
        while (!registry.snowflakes.entities.empty())
            registry.remove_all_components_of(registry.snowflakes.entities.back());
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

float ParticleSystem::ai_speed_multiplier() const
{
    return weather == WeatherType::HEATWAVE ? HEATWAVE_AI_SPEED : 1.f;
}

float ParticleSystem::world_speed_multiplier() const
{
    return weather == WeatherType::SNOWSTORM ? SNOWSTORM_WORLD_SPEED : 1.f;
}

void ParticleSystem::cycle_extra_weather()
{
    // goes through every weather in WeatherType order, then back to sunny
    set_weather((WeatherType)(((int)weather + 1) % (int)WeatherType::COUNT));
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
            if (has_rain_particles())
                m.position = {random_rain_x(), -uniform_dist(rng) * 50.f};
            else
                registry.remove_all_components_of(e);
        }
    }

    if (has_rain_particles())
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

// ---- Snow ----

// Like rain, but slow and drifting a little sideways. Flakes that fall off the bottom go back to the top.
// When the snow stops, the flakes already falling finish their fall and are removed.
void ParticleSystem::update_snow()
{
    const bool snowing = weather == WeatherType::SNOWSTORM;
    for (int i = (int)registry.snowflakes.entities.size() - 1; i >= 0; --i)
    {
        Entity e = registry.snowflakes.entities[i];
        Motion &m = registry.motions.get(e);
        if (m.position.y - m.scale.y / 2.f > world_bounds.max.y)
        {
            if (snowing)
                m.position = {random_snow_x(), -uniform_dist(rng) * 50.f};
            else
                registry.remove_all_components_of(e);
        }
    }

    if (snowing)
    {
        int spawned = 0;
        while (registry.snowflakes.size() < MAX_SNOWFLAKES && spawned < SNOW_SPAWN_PER_FRAME)
        {
            // spread new flakes over the whole map height so the snow shows up right away
            spawn_snowflake(world_bounds.min.y + uniform_dist(rng) * (world_bounds.max.y - world_bounds.min.y));
            ++spawned;
        }
    }
}

void ParticleSystem::spawn_snowflake(float y)
{
    float speed = SNOW_MIN_SPEED + uniform_dist(rng) * SNOW_SPEED_RANGE;
    float drift = (uniform_dist(rng) * 2.f - 1.f) * SNOW_DRIFT;
    float size = SNOW_MIN_SIZE + uniform_dist(rng) * SNOW_SIZE_RANGE;
    create_snowflake({random_snow_x(), y}, {drift, speed}, {size, size});
}

// Drawn in white by the renderer's rain instanced draw (see RenderSystem::RainInstancedDraw)
Entity ParticleSystem::create_snowflake(vec2 pos, vec2 velocity, vec2 size)
{
    Entity e = Entity();

    Motion &m = registry.motions.emplace(e);
    m.position = pos;
    m.velocity = velocity;
    m.scale = size;

    registry.snowflakes.emplace(e);
    registry.colors.insert(e, SNOW_COLOR);
    registry.renderRequests.insert(e, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
                                       EFFECT_ASSET_ID::EGG,
                                       GEOMETRY_BUFFER_ID::RAIN_DROP,
                                       RENDER_LAYER::RAIN});
    return e;
}

float ParticleSystem::random_snow_x()
{
    return -SNOW_MARGIN + uniform_dist(rng) * (world_bounds.max.x + 2.f * SNOW_MARGIN);
}

// ---- Lightning ----

// During thunderstorms the screen flashes white every few seconds; each flash fades out quickly
void ParticleSystem::update_lightning(float elapsed_ms)
{
    lightning_flash = std::max(0.f, lightning_flash - elapsed_ms / 1000.f * LIGHTNING_FADE_SPEED);

    // old bolts disappear after a moment
    for (int i = (int)registry.lightningBolts.entities.size() - 1; i >= 0; --i)
    {
        Entity e = registry.lightningBolts.entities[i];
        LightningBolt &bolt = registry.lightningBolts.components[i];
        bolt.timer_ms -= elapsed_ms;
        if (bolt.timer_ms <= 0.f)
            registry.remove_all_components_of(e);
    }

    if (weather != WeatherType::THUNDERSTORM)
        return;

    lightning_timer_ms -= elapsed_ms;
    if (lightning_timer_ms <= 0.f)
    {
        lightning_flash = 1.f;
        spawn_lightning_bolt();
        lightning_timer_ms = LIGHTNING_MIN_GAP_MS + uniform_dist(rng) * LIGHTNING_GAP_RANGE_MS;
    }
}

void ParticleSystem::spawn_lightning_bolt()
{
    if (registry.players.entities.empty())
        return;

    play_random(thunder_sounds);
    
    // aim at an item near the player some of the time, otherwise a random spot near the player
    vec2 player_pos = registry.motions.get(registry.players.entities[0]).position;
    Entity target = pick_lightning_target(player_pos);
    vec2 ground = player_pos + vec2((uniform_dist(rng) * 2.f - 1.f) * BOLT_STRIKE_RANGE.x,
                                    (uniform_dist(rng) * 2.f - 1.f) * BOLT_STRIKE_RANGE.y);
    if (target)
        ground = registry.motions.get(target).position;

    // walk down from the sky, wandering left and right a bit each step
    vec2 prev = ground - vec2(0.f, BOLT_HEIGHT);
    for (int i = 1; i <= BOLT_SEGMENTS; i++)
    {
        vec2 next = {ground.x, prev.y + BOLT_HEIGHT / BOLT_SEGMENTS};
        if (i < BOLT_SEGMENTS) // last point lands exactly on the target
            next.x = prev.x + (uniform_dist(rng) * 2.f - 1.f) * BOLT_JAGGEDNESS;
        create_bolt_segment(prev, next, BOLT_WIDTH);

        // small side branch going down and away
        if (i < BOLT_SEGMENTS - 1 && uniform_dist(rng) < BOLT_BRANCH_CHANCE)
        {
            float side = (uniform_dist(rng) < 0.5f) ? -1.f : 1.f;
            vec2 branch_end = next + vec2(side * (30.f + uniform_dist(rng) * 50.f), 40.f + uniform_dist(rng) * 40.f);
            create_bolt_segment(next, branch_end, BOLT_WIDTH * 0.5f);
        }
        prev = next;
    }

    if (target)
        break_item(target);
}

Entity ParticleSystem::pick_lightning_target(vec2 player_pos)
{
    if (!lightning_can_break || uniform_dist(rng) >= LIGHTNING_HIT_CHANCE)
        return Entity(0u);

    // rocks, small rocks, mushrooms and branches, close enough to be on screen
    std::vector<Entity> candidates;
    for (Entity e : registry.breakables.entities)
    {
        if (!registry.motions.has(e) || !registry.solids.has(e))
            continue; // not placed in the world
        vec2 d = registry.motions.get(e).position - player_pos;
        if (std::abs(d.x) <= BOLT_STRIKE_RANGE.x && std::abs(d.y) <= BOLT_STRIKE_RANGE.y)
            candidates.push_back(e);
    }
    if (candidates.empty())
        return Entity(0u);
    return candidates[(size_t)(uniform_dist(rng) * candidates.size()) % candidates.size()];
}

// Same result as a bomb potion: the item becomes the material it drops (rock -> stone)
void ParticleSystem::break_item(Entity item)
{
    vec2 pos = registry.motions.get(item).position;
    createMaterial(renderer, pos, registry.breakables.get(item).drop);
    registry.remove_all_components_of(item); // the AI notices the rock is gone and re-routes

    // burst of yellow sparks
    for (int i = 0; i < SPARK_COUNT; i++)
    {
        float angle = (i + uniform_dist(rng) * 0.5f) * 2.f * M_PI / SPARK_COUNT;
        vec2 dir = {std::cos(angle), std::sin(angle)};
        create_bolt_segment(pos + dir * 10.f, pos + dir * (10.f + SPARK_LENGTH), BOLT_WIDTH * 0.6f);
    }
}

// one rotated yellow rectangle from a to b
void ParticleSystem::create_bolt_segment(vec2 a, vec2 b, float width)
{
    vec2 d = b - a;
    float length = glm::length(d);
    if (length <= 0.f)
        return;

    Entity e = Entity();
    Motion &m = registry.motions.emplace(e);
    m.position = (a + b) * 0.5f;
    m.angle = std::atan2(d.y, d.x);
    m.velocity = {0.f, 0.f};
    m.scale = {length, width};

    registry.lightningBolts.insert(e, {BOLT_LIFETIME_MS});
    registry.colors.insert(e, BOLT_COLOR);
    registry.renderRequests.insert(e, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
                                       EFFECT_ASSET_ID::EGG,
                                       GEOMETRY_BUFFER_ID::RAIN_DROP, // white quad, so BOLT_COLOR shows as-is (DEBUG_LINE is red)
                                       RENDER_LAYER::OVERLAY}); // RAIN layer only draws instanced particles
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
        radius_target = 10.f * ground_tile_size;
    } else if (weather == WeatherType::HEATWAVE){
        overhead_colour_t = vec3(0.980, 0.420, 0.098); // orange
        overhead_strength_t = 0.35f;
        fog_target = 0.6f;
    } else if (weather == WeatherType::SNOWSTORM){
        overhead_colour_t = vec3(0.850, 0.920, 1.000); // pale icy blue
        overhead_strength_t = 0.4f;
        fog_target = 1.f;
    } else if (weather == WeatherType::THUNDERSTORM){
        overhead_colour_t = vec3(0.180, 0.180, 0.300); // dark stormy purple
        overhead_strength_t = 0.6f;
        fog_target = 1.6f;
        radius_target = 9.f * ground_tile_size;
    }

    float t = std::min(1.f, elapsed_ms / 1000.f * FOG_FADE_SPEED);
    renderer->fog_amount += (fog_target - renderer->fog_amount) * t;

    // heatwave mirage fades in and out with the weather (see distort() in water.fs.glsl)
    float heat_target = (weather == WeatherType::HEATWAVE) ? 1.f : 0.f;
    renderer->heat_amount += (heat_target - renderer->heat_amount) * t;
    base_overhead_colour += (overhead_colour_t - base_overhead_colour) * t;
    base_overhead_strength += (overhead_strength_t - base_overhead_strength) * t;

    // lightning flash: push the tint towards white for a moment
    renderer->overhead_colour = glm::mix(base_overhead_colour, vec3(1.f), lightning_flash);
    renderer->overhead_strength = glm::mix(base_overhead_strength, LIGHTNING_STRENGTH, lightning_flash);
     if (!renderer->fog_wall_locked && !registry.players.entities.empty())
    {
        renderer->fog_centre = renderer->getCameraFocus();
        renderer->fog_radius += (radius_target - renderer->fog_radius) * t;
    }
}