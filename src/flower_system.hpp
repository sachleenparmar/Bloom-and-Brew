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

private:
	RenderSystem *renderer;
	
};
