#include "flower_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"
#include <vector>

void FlowerSystem::init(RenderSystem *renderer_arg, WorldSystem *world_arg)
{
	this->renderer = renderer_arg;
	this->world = world_arg;
	grow_sounds = load_sounds("flower/flower_grow", 3, 0.4f);
	bloom_sound = load_sound("flower/flower_bloom.wav", 0.4f);
}

void FlowerSystem::step(float elapsed_ms)
{
	seed_spots_built = false; // seeds may have moved or been collected since last frame
	std::vector<Entity> flowers_to_remove;
	const auto &grass_tile_lookup = world->getGrassTileLookup();

	const vec3 glow = vec3(1.25f, 1.15f, 0.95f);
	const vec3 normal = vec3(1.f);

	bool grow_played = false;  // only one grow / bloom sound per frame,
	bool bloom_played = false;

	// Advance flower to next stage
	// by index: the flower and its entity come straight from the arrays (no hash lookup per flower)
	for (size_t i = 0; i < registry.flowers.size(); i++)
	{
		const Entity flower = registry.flowers.entities[i];
		Flower &current_flower = registry.flowers.components[i];

		if (current_flower.growth_paused)
		{
			continue;
		}

		// a copy, not a reference: produceSeed creates new motions, which can move the motions array
		const vec2 flower_pos = registry.motions.get(flower).position;
		const bool torch_lit = is_night && isNearTorch(flower_pos); // worked out once, reused below
		const bool can_work = !is_night || torch_lit;

		if (can_work && registry.pulses.has(flower))
			registry.pulses.get(flower).active = true;

		if (torch_lit)
		{
			if (registry.colors.has(flower))
				registry.colors.get(flower) = glow;
			else
				registry.colors.emplace(flower, glow);
		}
		else if (registry.colors.has(flower))
		{
			registry.colors.get(flower) = normal;
		}

		vec2 local = flower_pos - world_bounds.min;
		if (local.x < 0.f || local.y < 0.f || local.x >= garden_columns * ground_tile_size || local.y >= garden_rows * ground_tile_size)
		{
			continue;
		}

		int column = (int)(local.x / ground_tile_size);
		int row = (int)(local.y / ground_tile_size);
		auto it = grass_tile_lookup.find(row * garden_columns + column);
		if (it == grass_tile_lookup.end())
		{
			continue;
		}

		GrassTile &tile = registry.grassTiles.get(it->second);

		// check sprouts and buds have the right element and advance
		if (current_flower.stage != GrowthStage::MATURE)
		{
			if (tile.element != current_flower.required_element)
			{
				current_flower.growth_timer_ms = FLOWER_GROWTH_TIME_MS;
				continue;
			}

			// plants don't grow at night: hold the timer where it is
			if (is_night && !torch_lit)
				continue;

			current_flower.growth_timer_ms -= elapsed_ms;
			if (current_flower.growth_timer_ms <= 0.f)
			{
				if (current_flower.stage == GrowthStage::SPROUT)
				{
					tile.element = Element::NEUTRAL;
					tile.charge = 0.f; // potion fully used
					setFlowerStage(flower, GrowthStage::BUD);
					if (!grow_played)
						play_random(grow_sounds);
					grow_played = true;
				}
				else
				{
					tile.charge = TILE_CHARGE_MAX; // potion half used
					setFlowerStage(flower, GrowthStage::MATURE);
					if (!bloom_played)
						play_sound(bloom_sound);
					bloom_played = true;
				}
			}
		}
		else // MATURE
		{
			if (tile.element != current_flower.required_element || tile.charge <= 0.f)
				continue;

			// no seed production at night if not near torch
			if (is_night && !torch_lit)
				continue;

			current_flower.seed_spawn_timer_ms -= elapsed_ms;
			if (current_flower.seed_spawn_timer_ms <= 0.f && produceSeed(flower))
			{
				tile.charge -= 1.f;
				if (tile.charge <= 0.f)
				{
					tile.charge = 0.f;
					tile.element = Element::NEUTRAL;
				}
			}
		}
	}

	// Remove flowers after finishing the iteration.
	for (Entity flower : flowers_to_remove)
	{
		registry.remove_all_components_of(flower);
	}
}

void FlowerSystem::setFlowerStage(Entity entity, GrowthStage stage)
{
	Flower &flower = registry.flowers.get(entity);
	Motion &flower_motion = registry.motions.get(entity);
	RenderRequest &render_request = registry.renderRequests.get(entity);
	flower.stage = stage;

	if (stage == GrowthStage::MATURE)
	{
		flower.growth_timer_ms = 0.f;
		flower.seed_spawn_timer_ms = SEED_SPAWN_TIME_MS;
	}
	else
	{
		flower.growth_timer_ms = FLOWER_GROWTH_TIME_MS;
	}

	if (stage == GrowthStage::SPROUT)
	{
		render_request.layer = RENDER_LAYER::GROUND;
		render_request.used_texture = flower.sprout_texture;
		flower_motion.scale = {42.f, 42.f};
		flower.sprite_offset_y = 0.f;
	}
	else if (stage == GrowthStage::BUD)
	{
		render_request.layer = RENDER_LAYER::WORLD;
		render_request.used_texture = flower.bud_texture;
		flower_motion.scale = {39.f, 54.f};
		flower.sprite_offset_y = FLOWER_DRAW_OFFSET_Y;
	}
	else
	{
		render_request.layer = RENDER_LAYER::WORLD;
		render_request.used_texture = flower.mature_texture;
		flower_motion.scale = {FLOWER_BB_WIDTH, FLOWER_BB_HEIGHT};
		flower.sprite_offset_y = FLOWER_DRAW_OFFSET_Y;
	}
	if (!registry.pulses.has(entity))
		registry.pulses.emplace(entity);
	Pulse &p = registry.pulses.get(entity);
	p.default_scale = flower_motion.scale;
	p.intensity = 0.08f;    
	p.duration_ms = 800.f;   
}

// ---- Weather seed yield boost ----

void FlowerSystem::set_boost(WeatherType weather)
{
	// sunny and windy days give no bonus
	if (weather == WeatherType::RAIN)
		boosted_element = Element::WATER;
	else if (weather == WeatherType::HEATWAVE)
		boosted_element = Element::FIRE;
	else if (weather == WeatherType::SNOWSTORM)
		boosted_element = Element::ICE;
	else if (weather == WeatherType::THUNDERSTORM)
		boosted_element = Element::LIGHTNING;
	else
		boosted_element = Element::NEUTRAL;
}

static const vec2 SEED_SLOTS[MAX_UNCOLLECTED_SEEDS] = {
	{-0.30f, 0.05f}, {0.30f, 0.05f}, {0.f, 0.30f}}; // for seed spawn places

void FlowerSystem::build_seed_spots()
{
	seed_spots.clear();
	for (size_t i = 0; i < registry.seeds.size(); i++)
	{
		const Seed &seed = registry.seeds.components[i]; // straight from the array, no hash lookup
		const Entity s = registry.seeds.entities[i];

		vec2 spot = registry.motions.get(s).position;
		// still flying out of the flower: use where it WILL land (pickup delay = flight time)
		if (!seed.collecting && seed.pickup_delay_ms > 0.f)
			if (const auto endpoint = world->getBezierSystem().get_active_endpoint(s))
				spot = vec2(endpoint->x, endpoint->y);

		seed_spots[(unsigned int)seed.source_flower].push_back(spot);
	}
	seed_spots_built = true;
}

bool FlowerSystem::produceSeed(Entity entity)
{
	Flower &flower = registry.flowers.get(entity);
	if (flower.growth_paused || flower.stage != GrowthStage::MATURE)
		return false;
	vec2 base = registry.motions.get(entity).position;

	int seed_count = (boosted_element != Element::NEUTRAL && flower.required_element == boosted_element)
    ? 2 : 1;

	int made = 0;  // how many seeds this spawn actually made
	bool slot_used[MAX_UNCOLLECTED_SEEDS] = {};

	if (!seed_spots_built)
		build_seed_spots();
	const auto my_spots = seed_spots.find((unsigned int)entity);

	for (int i = 0; i < seed_count; i++)
	{
		int free_slot = -1;
		for (int k = 0; k < MAX_UNCOLLECTED_SEEDS && free_slot < 0; k++)
		{
			int i = (flower.next_seed_slot + k) % MAX_UNCOLLECTED_SEEDS;  // wraps around
			vec2 p = base + SEED_SLOTS[i] * ground_tile_size;
			bool taken = slot_used[i]; // slot_used covers seeds made earlier in THIS call
			if (my_spots != seed_spots.end())
			{
				for (const vec2 &occupied_position : my_spots->second)
				{
					if (glm::distance(occupied_position, p) < ground_tile_size * 0.2f)
						taken = true;
				}
			}
			if (!taken)
				free_slot = i;
		}
		if (free_slot < 0)
			break;

		slot_used[free_slot] = true;
		flower.next_seed_slot = (free_slot + 1) % MAX_UNCOLLECTED_SEEDS; 

		TEXTURE_ASSET_ID seed_texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
		switch (flower.required_element)
		{
		case Element::FIRE:
			seed_texture = TEXTURE_ASSET_ID::SEED_BAG_RED;
			break;
		case Element::LIGHTNING:
			seed_texture = TEXTURE_ASSET_ID::SEED_BAG_YELLOW;
			break;
		case Element::ICE:
			seed_texture = TEXTURE_ASSET_ID::SEED_BAG_WHITE;
			break;
		default:
			break;
		}

		
		vec2 position = base + SEED_SLOTS[free_slot] * ground_tile_size;

		Entity seed = createSeed(renderer, position);

		Seed &seed_bag = registry.seeds.get(seed);
		seed_bag.is_harvested = true;
		seed_bag.source_flower = entity;
		seed_bag.amount = NUM_SEED_SPAWN;

		Motion &seed_motion = registry.motions.get(seed);
		vec2 half_size = glm::abs(seed_motion.scale) / 2.f;
		seed_motion.position = glm::clamp(seed_motion.position, half_size, world_bounds.max - half_size);

		registry.renderRequests.get(seed).used_texture = seed_texture;
		registry.renderRequests.get(seed).layer = RENDER_LAYER::WORLD;

		const float SEED_FLIGHT_MS = 450.f;
		const vec3 start = vec3(base, FLOWER_BB_HEIGHT * 0.6f); 
		const vec3 end = vec3(seed_motion.position, 0.f);      

		bezier::CubicBezierSegment arc;
		arc.p0 = start;
		arc.p1 = start + vec3(0.f, 0.f, 60.f);
		arc.p2 = end + vec3(0.f, 0.f, 40.f);  
		arc.p3 = end;

		BezierAnimationSettings settings;
		settings.path.segments.push_back(arc);
		settings.segment_durations_ms.push_back(SEED_FLIGHT_MS);
		world->getBezierSystem().add_bezier_animation(seed, settings);

		seed_motion.position = base;                
		registry.heights.get(seed).h = start.z;

		seed_bag.pickup_delay_ms = SEED_FLIGHT_MS;  // can't be collected mid-air (can change by making 0 if want)
		made++;

	}
	if (made == 0)
	{
		flower.seed_spawn_timer_ms = SEED_SPAWN_TIME_MS;
		return false;
	}
	flower.seed_spawn_timer_ms = SEED_SPAWN_TIME_MS;
	return true;
}

bool FlowerSystem::isNearTorch(vec2 flower_pos) const {
    ivec2 f = ivec2(flower_pos / ground_tile_size);
    for (Entity t : registry.torches.entities) {
		if (!registry.torches.get(t).placed) continue;
        if (registry.renderRequests.get(t).used_effect == EFFECT_ASSET_ID::TORCH)
            continue; // skip the glow entity
        ivec2 c = ivec2(registry.motions.get(t).position / ground_tile_size);
        if (abs(f.x - c.x) + abs(f.y - c.y) <= 2) return true;
    }
    return false;
}