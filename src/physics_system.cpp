// internal
#include "physics_system.hpp"
#include "world_init.hpp"

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const Motion &motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return {abs(motion.scale.x), abs(motion.scale.y)};
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
bool collides(const Motion &motion1, const Motion &motion2)
{
	vec2 dp = motion1.position - motion2.position;
	float dist_squared = dot(dp, dp);
	const vec2 other_bonding_box = get_bounding_box(motion1) / 2.f;
	const float other_r_squared = dot(other_bonding_box, other_bonding_box);
	const vec2 my_bonding_box = get_bounding_box(motion2) / 2.f;
	const float my_r_squared = dot(my_bonding_box, my_bonding_box);
	const float r_squared = max(other_r_squared, my_r_squared);
	if (dist_squared < r_squared)
		return true;
	return false;
}

struct AABB
{
	vec2 min, max;
};

AABB get_aabb(Entity e)
{
	const Motion &m = registry.motions.get(e);
	vec2 size = abs(m.scale);
	vec2 offset = {0.f, 0.f};
	if (registry.colliders.has(e))
	{
		size = registry.colliders.get(e).size;
		offset = registry.colliders.get(e).offset;
	}
	vec2 center = m.position + offset;
	return {center - size / 2.f, center + size / 2.f};
}

bool overlaps(const AABB &a, const AABB &b)
{
	return a.min.x < b.max.x && a.max.x > b.min.x &&
		   a.min.y < b.max.y && a.max.y > b.min.y;
}

void resolve_player_vs_solids()
{
	for (Entity p : registry.players.entities)
	{
		Motion &pm = registry.motions.get(p);
		for (Entity s : registry.solids.entities)
		{
			AABB a = get_aabb(p);
			AABB b = get_aabb(s);
			if (!overlaps(a, b))
				continue;

			float push_left = a.max.x - b.min.x;
			float push_right = b.max.x - a.min.x;
			float push_up = a.max.y - b.min.y;
			float push_down = b.max.y - a.min.y;

			if (min(push_left, push_right) < min(push_up, push_down))
				pm.position.x += (push_left < push_right) ? -push_left : push_right;
			else
				pm.position.y += (push_up < push_down) ? -push_up : push_down;
		}
	}
}

void clamp_player_to_world()
{
	for (Entity p : registry.players.entities)
	{
		Motion &m = registry.motions.get(p);
		AABB a = get_aabb(p);
		if (a.min.x < world_bounds.min.x)
			m.position.x -= a.min.x;
		if (a.max.x > world_bounds.max.x)
			m.position.x -= a.max.x - world_bounds.max.x;
		if (a.min.y < world_bounds.min.y)
			m.position.y -= a.min.y;
		if (a.max.y > world_bounds.max.y)
			m.position.y -= a.max.y - world_bounds.max.y;
	}
}

void PhysicsSystem::step(float elapsed_ms)
{
	// Move fish based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto &motion_registry = registry.motions;
	for (uint i = 0; i < motion_registry.size(); i++)
	{
		// !!! TODO A1: update motion.position based on step_seconds and motion.velocity
		Motion &motion = motion_registry.components[i];
		// Entity entity = motion_registry.entities[i];
		float step_seconds = elapsed_ms / 1000.f;
		motion.position += motion.velocity * step_seconds;
	}

	// Block the player with solids (rocks, potions) and keep it on screen
	resolve_player_vs_solids();
	clamp_player_to_world();

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A2: HANDLE EGG UPDATES HERE
	// DON'T WORRY ABOUT THIS UNTIL ASSIGNMENT 2
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	// Check for collisions between all moving entities
	ComponentContainer<Motion> &motion_container = registry.motions;
	for (uint i = 0; i < motion_container.components.size(); i++)
	{
		Motion &motion_i = motion_container.components[i];
		Entity entity_i = motion_container.entities[i];

		// note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
		for (uint j = i + 1; j < motion_container.components.size(); j++)
		{
			Motion &motion_j = motion_container.components[j];
			if (collides(motion_i, motion_j))
			{
				Entity entity_j = motion_container.entities[j];
				// Create a collisions event
				// We are abusing the ECS system a bit in that we potentially insert muliple collisions for the same entity
				registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				registry.collisions.emplace_with_duplicates(entity_j, entity_i);
			}
		}
	}

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A2: HANDLE EGG collisions HERE
	// DON'T WORRY ABOUT THIS UNTIL ASSIGNMENT 2
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
}