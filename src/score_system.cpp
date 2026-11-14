#include "score_system.hpp"
#include "tiny_ecs_registry.hpp"

void ScoreSystem::calculate(bool is_holding_object, Entity held_object)
{
	blue = 0, red = 0, yellow = 0, white = 0;
	for (Entity f : registry.flowers.entities)
	{
		const Flower &fl = registry.flowers.get(f);
		if (fl.stage != GrowthStage::MATURE)
			continue; // only fully grown flowers score
		if (is_holding_object && f == held_object)
			continue; // held 
		switch (fl.required_element)
		{
		case Element::WATER:blue++;break;
		case Element::FIRE:red++;break;
		case Element::LIGHTNING:yellow++;break;
		case Element::ICE:white++;break;
		default: break;
		}
	}
	flowers = blue + red + yellow + white;
	elements = (blue > 0) + (red > 0) + (yellow > 0) + (white > 0);
	debris = (int)registry.rocks.size();
	score = flowers * elements;
}
