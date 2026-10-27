#pragma once

#include "components.hpp"
#include "tiny_ecs.hpp"

class FlowerSystem
{
public:
	void step(float elapsed_ms);
	static void setFlowerStage(Entity entity, GrowthStage stage);
};
