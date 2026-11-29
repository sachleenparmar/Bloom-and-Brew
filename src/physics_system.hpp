#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"
#include "tiny_ecs_registry.hpp"

struct AABB
{
	vec2 min, max;
};

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem
{
public:
	void step(float elapsed_ms);
	void step_weather(float elapsed_ms);
	float speed_multiplier = 1.f; // set by the weather each frame (snowstorm slows everything)

	bool isWithinInteractionRange(Entity player_entity, Entity object_entity);
	bool hitsMesh(const AABB &box);
	void move_player_against_meshes(Motion &motion, Entity player, float step_seconds);

	PhysicsSystem()
	{
	}
};
