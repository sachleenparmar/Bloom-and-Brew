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

private:
	RenderSystem *renderer;
	WorldSystem *world;
	bool is_night = false;
};
