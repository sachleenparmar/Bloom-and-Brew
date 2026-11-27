#pragma once
#include "common.hpp"
#include "tiny_ecs_registry.hpp"

// small effects that only change how things look: fades, glows, scrolling textures
class VfxSystem
{
public:
	void step(float elapsed_ms);
};

// helpers anyone can call; they only touch the registry, so they don't need to be in a class
void fade_in(Entity e, float ms);
void fade_out(Entity e, float ms);
void glow_to(Entity e, float amount, float ms, vec3 colour = vec3(1.f));
void glow_pulse(Entity e, vec3 colour = vec3(1.f));