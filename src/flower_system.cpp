#include "flower_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"

void FlowerSystem::step(float elapsed_ms)
{
	// Advance flower to next stage
	for (Entity flower: registry.flowers.entities)
	{
		Flower& current_flower = registry.flowers.get(flower);
		if (current_flower.stage == GrowthStage::MATURE || current_flower.growth_paused) {
			continue;
		}

		for (Entity grass: registry.grassTiles.entities) {
			if (registry.motions.get(grass).position != registry.motions.get(flower).position) {
				continue;
			}

			GrassTile& tile = registry.grassTiles.get(grass);
			if (tile.element != current_flower.required_element) {
				current_flower.growth_timer_ms = FLOWER_GROWTH_TIME_MS;
				break;
			}

			current_flower.growth_timer_ms -= elapsed_ms;
			if (current_flower.growth_timer_ms <= 0.f) {
				tile.element = Element::NEUTRAL;
				if (current_flower.stage == GrowthStage::SPROUT){
					setFlowerStage(flower, GrowthStage::BUD);
				}
				else {
					setFlowerStage(flower, GrowthStage::MATURE);
				}
			}
			break;
		}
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
	} else {
		flower.growth_timer_ms = FLOWER_GROWTH_TIME_MS;
	}

	if (stage == GrowthStage::SPROUT)
	{
		render_request.used_texture = TEXTURE_ASSET_ID::FLOWER_BLUE_SPROUTS;
		flower_motion.scale = {42.f, 42.f};
		flower.sprite_offset_y = 0.f;
	}
	else if (stage == GrowthStage::BUD)
	{
		render_request.used_texture = TEXTURE_ASSET_ID::FLOWER_BLUE_BUD;
		flower_motion.scale = {39.f, 54.f};
		flower.sprite_offset_y = FLOWER_DRAW_OFFSET_Y;
	}
	else
	{
		render_request.used_texture = flower.mature_texture;
		flower_motion.scale = {FLOWER_BB_WIDTH, FLOWER_BB_HEIGHT};
		flower.sprite_offset_y = FLOWER_DRAW_OFFSET_Y;
		if (!registry.pulses.has(entity)) {
			registry.pulses.emplace(entity);
		}
		registry.pulses.get(entity).default_scale = flower_motion.scale;
	}
}

