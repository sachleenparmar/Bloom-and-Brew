// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <algorithm>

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

// CITATION: the SAT approach for the 4 functions below was learned from this codebase: https://github.com/winstxnhdw/2d-separating-axis-theorem

// Projects n points onto an axis and returns the [min, max] range.
static void project(const vec2 *pts, int n, const vec2 &axis, float &min_out, float &max_out)
{
	min_out = max_out = dot(pts[0], axis);
	for (int i = 1; i < n; i++)
	{
		float p = dot(pts[i], axis);
		min_out = std::min(min_out, p);
		max_out = std::max(max_out, p);
	}
}

/**
 * Separating Axis Theorem: two convex polygons intersect if no edge normal
 * of either polygon separates their projections.
 * Uses plain arrays so nothing is allocated per call.
 */
static bool separating_axis_intersect(const vec2 *a, int na, const vec2 *b, int nb)
{
	const vec2 *polys[2] = {a, b};
	const int counts[2] = {na, nb};

	for (int p = 0; p < 2; p++)
	{
		for (int i = 0; i < counts[p]; i++)
		{
			vec2 edge = polys[p][(i + 1) % counts[p]] - polys[p][i];
			vec2 axis = vec2(-edge.y, edge.x); // no need to normalise for a yes/no overlap test
			if (axis.x == 0.f && axis.y == 0.f)
				continue; // duplicate points, not a real edge

			float min_a, max_a, min_b, max_b;
			project(a, na, axis, min_a, max_a);
			project(b, nb, axis, min_b, max_b);
			if (max_a <= min_b || max_b <= min_a)
				return false; // found a separating axis
		}
	}
	return true;
}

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

// checks whether a box hits any triangle of any collision mesh
bool PhysicsSystem::hitsMesh(const AABB &box)
{
	const vec2 box_bounds[4] = {box.min, {box.max.x, box.min.y}, box.max, {box.min.x, box.max.y}};

	for (Entity e : registry.collisionMeshes.entities)
	{
		// held rocks have no Solid and shouldn't block
		if (!registry.solids.has(e) || !registry.motions.has(e) || !overlaps(get_aabb(e), box))
			continue; // cheap box check first

		const Motion &m = registry.motions.get(e);
		const CollisionMesh &cm = registry.collisionMeshes.get(e);

		for (size_t i = 0; i + 2 < cm.indices.size(); i += 3)
		{
			const vec2 tri[3] = {
				m.position + cm.vertices[cm.indices[i]] * m.scale,
				m.position + cm.vertices[cm.indices[i + 1]] * m.scale,
				m.position + cm.vertices[cm.indices[i + 2]] * m.scale};

			// cheap per-triangle box check before the full SAT test
			AABB tri_box = {min(min(tri[0], tri[1]), tri[2]), max(max(tri[0], tri[1]), tri[2])};
			if (!overlaps(tri_box, box))
				continue;

			if (separating_axis_intersect(tri, 3, box_bounds, 4))
				return true;
		}
	}
	return false;
}

void resolve_player_vs_solids()
{
	for (Entity p : registry.players.entities)
	{
		Motion &pm = registry.motions.get(p);
		for (Entity s : registry.solids.entities)
		{
			if (registry.collisionMeshes.has(s))
				continue; // mesh solids are handled by hitsMesh in step()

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

bool PhysicsSystem::isWithinInteractionRange(Entity player_entity, Entity object_entity)
{
	AABB p = get_aabb(player_entity);
	AABB obj = get_aabb(object_entity);
	obj.min -= 24;
	obj.max += 24;

	if (registry.plantEaters.has(object_entity))
	{
		obj.min -= 48;
		obj.max += 48;
	}

	return overlaps(p, obj);
}

// Moves the player one axis at a time so it slides along mesh edges instead of sticking.
// If the player already overlaps a mesh (e.g. a rock was dropped on it), the move is allowed so it can walk out.
void PhysicsSystem::move_player_against_meshes(Motion &motion, Entity player, float step_seconds)
{
	vec2 delta = motion.velocity * step_seconds;
	bool stuck = hitsMesh(get_aabb(player));

	motion.position.x += delta.x;
	if (!stuck && hitsMesh(get_aabb(player)))
		motion.position.x -= delta.x;

	motion.position.y += delta.y;
	if (!stuck && hitsMesh(get_aabb(player)))
		motion.position.y -= delta.y;
}

void PhysicsSystem::step_weather(float elapsed_ms)
{
	const float step_seconds = elapsed_ms / 1000.f;
	for (Entity entity : registry.rainDrops.entities) {
		Motion &motion = registry.motions.get(entity);
		motion.position += motion.velocity * step_seconds;
	}
	for (Entity entity : registry.windStreaks.entities) {
		Motion &motion = registry.motions.get(entity);
		motion.position += motion.velocity * step_seconds;
	}
	for (Entity entity : registry.snowflakes.entities) {
		Motion &motion = registry.motions.get(entity);
		motion.position += motion.velocity * step_seconds;
	}
}

// weather particles move at their own speed and never collide with anything
static bool is_weather_particle(Entity e)
{
	return registry.rainDrops.has(e) || registry.windStreaks.has(e) ||
		   registry.snowflakes.has(e) || registry.lightningBolts.has(e);
}

void PhysicsSystem::step(float elapsed_ms)
{
	// Move fish based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto &motion_registry = registry.motions;
	for (uint i = 0; i < motion_registry.size(); i++)
	{
		Motion &motion = motion_registry.components[i];
		Entity entity = motion_registry.entities[i];

		// the weather can slow everything down, but not the weather particles themselves
		const float step_seconds = elapsed_ms / 1000.f * (is_weather_particle(entity) ? 1.f : speed_multiplier);

		if (registry.players.has(entity))
		{
			move_player_against_meshes(motion, entity, step_seconds);
			continue;
		}

		if (registry.potions.has(entity))
		{
			if (registry.potions.get(entity).is_flying)
				continue;
		}

		motion.position += motion.velocity * step_seconds;
	}

	// Block the player with solids (rocks, potions) and keep it on screen
	resolve_player_vs_solids();
	clamp_player_to_world();

	// Check for collisions between all moving entities
	ComponentContainer<Motion> &motion_container = registry.motions;

	// Pass 1: only keep the items you can collide with (no rainDrops, windStreaks and grassTiles)
	static std::vector<uint> collidable;
	collidable.clear();
	for (uint i = 0; i < motion_container.components.size(); i++)
	{
		Entity e = motion_container.entities[i];
		if (!is_weather_particle(e) && !registry.grassTiles.has(e))
			collidable.push_back(i);
	}

	// Pass 2: check over the items remaining
	for (uint a = 0; a < collidable.size(); a++)
	{
		uint i = collidable[a];
		Motion &motion_i = motion_container.components[i];
		Entity entity_i = motion_container.entities[i];

		for (uint b = a + 1; b < collidable.size(); b++)
		{
			uint j = collidable[b];
			Motion &motion_j = motion_container.components[j];

			if (collides(motion_i, motion_j))
			{
				Entity entity_j = motion_container.entities[j];
				registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				registry.collisions.emplace_with_duplicates(entity_j, entity_i);
			}
		}
	}
}
