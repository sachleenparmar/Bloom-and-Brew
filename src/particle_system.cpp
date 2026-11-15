#include "particle_system.hpp"
#include "tiny_ecs_registry.hpp"

#include <algorithm>
#include <cstdio>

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

// ---- Fog tuning ----
const float FOG_FADE_SPEED = 0.9f; // higher = fog reacts to rain on/off faster

void ParticleSystem::init(RenderSystem *renderer_arg)
{
    this->renderer = renderer_arg;
}

void ParticleSystem::step(float elapsed_ms)
{
    update_rain();
    update_fog(elapsed_ms);

    // new weather effects go here, e.g. update_snow();
}

void ParticleSystem::reset()
{
    raining = true;
}

void ParticleSystem::set_raining(bool is_on)
{
    raining = is_on;
}

void ParticleSystem::toggle_rain()
{
    raining = !raining;
    printf("Rain %s\n", raining ? "on" : "off");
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
            if (raining)
                m.position = {random_rain_x(), -uniform_dist(rng) * 50.f};
            else
                registry.remove_all_components_of(e);
        }
    }

    if (raining)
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

// ---- Fog ----

// fade the fog in while it rains and out when it stops
void ParticleSystem::update_fog(float elapsed_ms)
{
    float fog_target = raining ? 1.f : 0.f;
    float t = std::min(1.f, elapsed_ms / 1000.f * FOG_FADE_SPEED);
    renderer->fog_amount += (fog_target - renderer->fog_amount) * t;
}