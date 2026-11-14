#pragma once

#include "components.hpp"
#include "tiny_ecs.hpp"
#include "render_system.hpp"

class FlowerSystem
{
public:
	void init(RenderSystem *renderer_arg);
	void step(float elapsed_ms);
	static void setFlowerStage(Entity entity, GrowthStage stage);
	void produceSeed(Entity entity, int cycle);
	void set_night(bool night) { is_night = night; }

private:
	RenderSystem *renderer;
	bool is_night = false;
};
