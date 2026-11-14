#include "flower_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"
#include <vector>

void FlowerSystem::init(RenderSystem *renderer_arg, WorldSystem *world_arg)
{
	this->renderer = renderer_arg;
	this->world = world_arg;
}

void FlowerSystem::step(float elapsed_ms)
{
	std::vector<Entity> flowers_to_remove;
	const auto& grass_tile_lookup = world->getGrassTileLookup();

	// Advance flower to next stage
	for (Entity flower: registry.flowers.entities)
	{
		Flower& current_flower = registry.flowers.get(flower);

		if (current_flower.growth_paused) {
			continue;
		}

		if (current_flower.stage == GrowthStage::MATURE && current_flower.seed_cycle == 0) {
			flowers_to_remove.push_back(flower);
			continue;
		}

		vec2 local = registry.motions.get(flower).position - world_bounds.min;
		if (local.x < 0.f || local.y < 0.f
			|| local.x >= garden_columns * ground_tile_size
			|| local.y >= garden_rows * ground_tile_size) {
			continue;
		}

		int column = (int)(local.x / ground_tile_size);
		int row = (int)(local.y / ground_tile_size);
		auto it = grass_tile_lookup.find(row * garden_columns + column);
		if (it == grass_tile_lookup.end()) {
			continue;
		}

		GrassTile& tile = registry.grassTiles.get(it->second);

		// check sprouts and buds have the right element and advance
		if (current_flower.stage != GrowthStage::MATURE) {
			if (tile.element != current_flower.required_element) {
				current_flower.growth_timer_ms = FLOWER_GROWTH_TIME_MS;
				continue;
			}

			current_flower.growth_timer_ms -= elapsed_ms;
			if (current_flower.growth_timer_ms <= 0.f) {
				tile.element = Element::NEUTRAL;
				if (current_flower.stage == GrowthStage::SPROUT) {
					setFlowerStage(flower, GrowthStage::BUD);
				} else {
					setFlowerStage(flower, GrowthStage::MATURE);
				}
			}
		}
		// The first seed batch (no element check)
		else if (current_flower.seed_cycle == 2) {
			current_flower.seed_spawn_timer_ms -= elapsed_ms;
			if (current_flower.seed_spawn_timer_ms <= 0.f) {
				produceSeed(flower, current_flower.seed_cycle);
				tile.element = Element::NEUTRAL;
			}
		}
		// second batch (check element)
		else if (current_flower.seed_cycle == 1) {
			if (tile.element != current_flower.required_element) {
				current_flower.seed_spawn_timer_ms = SEED_SPAWN_TIME_MS;
				continue;
			}

			current_flower.seed_spawn_timer_ms -= elapsed_ms;
			if (current_flower.seed_spawn_timer_ms <= 0.f) {
				produceSeed(flower, current_flower.seed_cycle);
				tile.element = Element::NEUTRAL;
				flowers_to_remove.push_back(flower);
			}
		}
	}

	// Remove flowers after finishing the iteration.
	for (Entity flower: flowers_to_remove) {
		registry.remove_all_components_of(flower);
	}
}

void FlowerSystem::setFlowerStage(Entity entity, GrowthStage stage)
{
	Flower& flower = registry.flowers.get(entity);
	Motion& flower_motion = registry.motions.get(entity);
	RenderRequest& render_request = registry.renderRequests.get(entity);
	flower.stage = stage;

	if(stage == GrowthStage::MATURE) {
		flower.growth_timer_ms = 0.f;
		flower.seed_spawn_timer_ms = SEED_SPAWN_TIME_MS;
		flower.seed_cycle = SEED_CYCLE;
	} else {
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
		if (!registry.pulses.has(entity)) {
			registry.pulses.emplace(entity);
		}
		registry.pulses.get(entity).default_scale = flower_motion.scale;
	}
}

void FlowerSystem::produceSeed(Entity entity, int cycle)
{
	Flower& flower = registry.flowers.get(entity);
	if (flower.seed_cycle <= 0 || flower.growth_paused || flower.stage != GrowthStage::MATURE) {
		return;
	}

	TEXTURE_ASSET_ID seed_texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
	switch (flower.required_element) {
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

	float direction = cycle == 2 ? 1.f : -1.f;
	// Positive x is right; negative y is up.
	vec2 position = registry.motions.get(entity).position + vec2(direction * ground_tile_size / 3.f, -ground_tile_size / 3.f);
	Entity seed = createSeed(renderer, position);

	Seed& seed_bag = registry.seeds.get(seed);
	seed_bag.source_flower = entity;

	Motion& seed_motion = registry.motions.get(seed);
	vec2 half_size = glm::abs(seed_motion.scale) / 2.f;
	seed_motion.position = glm::clamp(seed_motion.position, half_size, world_bounds.max - half_size);

	registry.seeds.get(seed).amount = NUM_SEED_SPAWN;
	registry.renderRequests.get(seed).used_texture = seed_texture;
	registry.renderRequests.get(seed).layer = RENDER_LAYER::WORLD;

	flower.seed_cycle--;
	flower.seed_spawn_timer_ms = SEED_SPAWN_TIME_MS;
}
