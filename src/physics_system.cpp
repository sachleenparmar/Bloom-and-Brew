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

// CITATION: the four functions below are made with the help of this codebase: https://github.com/winstxnhdw/2d-separating-axis-theorem
/**
 * Calculates the normalised projection axis (edge normal) of an edge.
 * :param current_point: the start point of the edge
 * :param next_point: the end point of the edge
 * :return: the unit length normal of the edge
 */
static vec2 calculate_normalised_projection_axis(const vec2 &current_point, const vec2 &next_point)
{
	vec2 edge = next_point - current_point;
	vec2 axis = vec2(-edge.y, edge.x);
	float len = length(axis);
	return len > 0.f ? axis / len : vec2(0.f); // guard against duplicate points
}

/**
 * Projects every vertex of a polygon onto an axis.
 * :param bounds: the vertices of the polygon
 * :param axis: the normalised projection axis
 * :param projections: output, one projection per vertex
 */
static void compute_projections(const std::vector<vec2> &bounds, const vec2 &axis, std::vector<float> &projections)
{
	projections.clear();
	for (const vec2 &v : bounds)
		projections.push_back(dot(v, axis));
}

/**
 * Checks whether two sets of projections overlap on the axis.
 * :param projections_a: projections of polygon a
 * :param projections_b: projections of polygon b
 * :return: true if the ranges overlap
 */
static bool is_overlapping(const std::vector<float> &projections_a, const std::vector<float> &projections_b)
{
	float max_a = *std::max_element(projections_a.begin(), projections_a.end());
	float min_a = *std::min_element(projections_a.begin(), projections_a.end());
	float max_b = *std::max_element(projections_b.begin(), projections_b.end());
	float min_b = *std::min_element(projections_b.begin(), projections_b.end());

	return !(max_a <= min_b || max_b <= min_a);
}

/**
 * Separating Axis Theorem: two convex polygons intersect if no edge normal
 * of either polygon separates their projections.
 * :param bounds_a: vertices of polygon a (e.g. one triangle of the rock mesh)
 * :param bounds_b: vertices of polygon b (e.g. the player's feet box)
 * :return: true if the polygons intersect
 */
static bool separating_axis_intersect(const std::vector<vec2> &bounds_a, const std::vector<vec2> &bounds_b)
{
	std::vector<float> projections_a, projections_b;
	const std::vector<vec2> *polygons[2] = {&bounds_a, &bounds_b};

	for (const std::vector<vec2> *polygon : polygons)
	{
		for (size_t i = 0; i < polygon->size(); i++)
		{
			const vec2 &current_point = (*polygon)[i];
			const vec2 &next_point = (*polygon)[(i + 1) % polygon->size()];
			vec2 axis = calculate_normalised_projection_axis(current_point, next_point);

			compute_projections(bounds_a, axis, projections_a);
			compute_projections(bounds_b, axis, projections_b);

			if (!is_overlapping(projections_a, projections_b))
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
	std::vector<vec2> box_bounds = {box.min, {box.max.x, box.min.y}, box.max, {box.min.x, box.max.y}};

	for (Entity e : registry.collisionMeshes.entities)
	{
		// held rocks have no Solid and shouldn't block
		if (!registry.solids.has(e) || !registry.motions.has(e) || !overlaps(get_aabb(e), box))
			continue; // cheap box check first

		const Motion &m = registry.motions.get(e);
		const CollisionMesh &cm = registry.collisionMeshes.get(e);

		for (size_t i = 0; i + 2 < cm.indices.size(); i += 3)
		{
			std::vector<vec2> triangle = {
				m.position + cm.vertices[cm.indices[i]] * m.scale,
				m.position + cm.vertices[cm.indices[i + 1]] * m.scale,
				m.position + cm.vertices[cm.indices[i + 2]] * m.scale};

			if (separating_axis_intersect(triangle, box_bounds))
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

void PhysicsSystem::step(float elapsed_ms)
{
	// Move fish based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto &motion_registry = registry.motions;
	for (uint i = 0; i < motion_registry.size(); i++)
	{
		Motion &motion = motion_registry.components[i];
		Entity entity = motion_registry.entities[i];

		if (registry.players.has(entity))
		{
			move_player_against_meshes(motion, entity, elapsed_ms / 1000.f);
			continue;
		}

		if (registry.potions.has(entity))
		{
			if (registry.potions.get(entity).is_flying)
				continue;
		}

		float step_seconds = elapsed_ms / 1000.f;
		motion.position += motion.velocity * step_seconds;
	}

	// Block the player with solids (rocks, potions) and keep it on screen
	resolve_player_vs_solids();
	clamp_player_to_world();

	// Check for collisions between all moving entities
	ComponentContainer<Motion> &motion_container = registry.motions;

	// Pass 1: only keep the items you can collide with (no rainDrops and grassTiles)
	static std::vector<uint> collidable;
	collidable.clear();
	for (uint i = 0; i < motion_container.components.size(); i++)
	{
		Entity e = motion_container.entities[i];
		if (!registry.rainDrops.has(e) && !registry.grassTiles.has(e))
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
