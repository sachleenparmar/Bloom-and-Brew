#pragma once

#include "components.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

#include "world_system.hpp"

class FlowerSystem
{
public:
	void init(RenderSystem *renderer_arg, WorldSystem *world_arg);
	void step(float elapsed_ms);
	static void setFlowerStage(Entity entity, GrowthStage stage);
	bool produceSeed(Entity entity);
	void set_night(bool night) { is_night = night; }
	bool isNearTorch(vec2 flower_pos) const;

	// Update which plants produce twice as many seeds per bag in the current weather.
	void set_boost(WeatherType weather);
	void clear_boost() { boosted_element = Element::NEUTRAL; }

private:
	RenderSystem *renderer;
	WorldSystem *world;
	std::unordered_map<unsigned int, std::vector<vec2>> seed_spots;
	bool seed_spots_built = false;
	void build_seed_spots();
	bool is_night = false;
	Element boosted_element = Element::NEUTRAL;
};
