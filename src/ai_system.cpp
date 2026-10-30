// internal
#include "ai_system.hpp"
#include "world_init.hpp" // ground_tile_size, garden_rows, garden_columns

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <queue>
#include <random>

namespace
{
	/* Navigation */

	constexpr float DIAG = 1.41421356f;
	constexpr int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1};
	constexpr int DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};

	// Plant eater tuning
	constexpr float EATER_SPEED = 60.f; // px/s (player is 100)
	constexpr float FLEE_SPEED = 120.f; // faster than the player
	constexpr float EAT_TIME_MS = 3000.f;
	constexpr float EVAL_PAUSE_MS = 500.f;
	constexpr float COOLDOWN_MS = 5000.f;
	constexpr float FLOOD_MAX_COST = 25.f;
	constexpr float MEAL_SATIATION = 0.34f; // 3 meals and it's full
	const vec2 OFFMAP_POS = {600.f, -1000.f};

	// Obstacle creator tuning
	constexpr float CREATOR_SPEED = 25.f; // px/s, slower than the eater
	constexpr float CREATOR_SLEEP_MS = 60000.f;
	constexpr float DIG_TIME_MS = 2000.f;
	constexpr float IDLE_MIN_MS = 1500.f;
	constexpr float IDLE_MAX_MS = 4000.f;
	constexpr float DIG_CHANCE = 0.25f; // rolled each time an idle pause ends
	constexpr int DIG_REACH_TILES = 2;	// rock lands within this many tiles of the creature
	constexpr float WANDER_MAX_COST = 5.f;
	constexpr size_t MAX_ROCKS = 60;
	constexpr int PLAYER_CLEARANCE_TILES = 1; // keep rocks this far from the player
	// constexpr float FLOOD_UNBOUNDED = 1e9f;

	std::mt19937 rng{std::random_device{}()};
	float rand_range(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); }

	void set_state(PlantEater &eater, EaterState s)
	{
		static const char *names[] = {"SPAWNING", "EVALUATING", "MOVING", "EATING",
									  "LEAVING", "FLEEING", "RETREATING", "REPELLED"};
		// printf("[eater] %s -> %s\n", names[(int)eater.state], names[(int)s]);
		eater.state = s;
	}

	void set_state(ObstacleCreator &c, CreatorState s)
	{
		static const char *names[] = {"SPAWNING", "IDLE", "WANDERING", "DIGGING", "SLEEPING"};
		// printf("[creator] %s -> %s\n", names[(int)c.state], names[(int)s]);
		c.state = s;
	}

	bool boxes_overlap(vec2 ca, vec2 sa, vec2 cb, vec2 sb, float margin)
	{
		return std::abs(ca.x - cb.x) < (sa.x + sb.x) * 0.5f + margin &&
			   std::abs(ca.y - cb.y) < (sa.y + sb.y) * 0.5f + margin;
	}
}

void AISystem::init(RenderSystem *renderer_arg)
{
	this->renderer = renderer_arg;
}

/*
	Navigation
*/

ivec2 AISystem::world_to_tile(vec2 p) const
{
	return ivec2((int)std::floor((p.x - nav_origin_.x) / ground_tile_size),
				 (int)std::floor((p.y - nav_origin_.y) / ground_tile_size));
}

vec2 AISystem::tile_center(ivec2 t) const
{
	return nav_origin_ + vec2(t.x + 0.5f, t.y + 0.5f) * ground_tile_size;
}

// Checks if rocks have changed using a hash
size_t AISystem::compute_nav_signature() const
{
	size_t h = 1469598103934665603ull;
	for (Entity e : registry.rocks.entities)
	{
		if (!registry.solids.has(e) || !registry.motions.has(e))
			continue; // a held rock has no Solid and doesn't block
		vec2 p = registry.motions.get(e).position;
		h = (h ^ std::hash<float>()(p.x)) * 1099511628211ull;
		h = (h ^ std::hash<float>()(p.y)) * 1099511628211ull;
	}
	return h;
}

void AISystem::rebuild_nav()
{
	const float ts = ground_tile_size;

	nav_origin_ = world_bounds.min;

	int w = (int)std::floor((world_bounds.max.x - nav_origin_.x) / ts);
	int h = (int)std::floor((world_bounds.max.y - nav_origin_.y) / ts);

	if (nav_.width != w || nav_.height != h)
	{
		nav_.width = w;
		nav_.height = h;
		stamp_.assign(w * h, 0);
		g_.assign(w * h, 0.f);
		parent_.assign(w * h, -1);
		search_id_ = 0;
	}

	nav_.cost.assign(w * h, 1.f); // TODO: unwalkable terrain later

	// Block every tile overlapped by a solid rock and crafting table collider box.
	auto block_tiles_under = [&](Entity e)
	{
		if (!registry.solids.has(e) || !registry.motions.has(e) || !registry.colliders.has(e))
			return; // a held rock has no Solid and doesn't block
		const Motion &m = registry.motions.get(e);
		const Collider &c = registry.colliders.get(e);

		vec2 center = m.position + c.offset;
		vec2 half = c.size * 0.5f;
		ivec2 lo = world_to_tile(center - half);
		ivec2 hi = world_to_tile(center + half - vec2(0.001f));

		for (int ty = std::max(lo.y, 0); ty <= std::min(hi.y, h - 1); ty++)
			for (int tx = std::max(lo.x, 0); tx <= std::min(hi.x, w - 1); tx++)
				nav_.cost[ty * w + tx] = 0.f;
	};

	for (Entity e : registry.rocks.entities)
		block_tiles_under(e);
	for (Entity e : registry.craftingTables.entities)
		block_tiles_under(e);

	nav_dirty_ = false;
}

void AISystem::begin_search()
{
	search_id_++;
	if (search_id_ == 0) // Reset if search id wraps around
	{
		std::fill(stamp_.begin(), stamp_.end(), 0);
		search_id_ = 1;
	}
	visited_.clear();
}

// Returns the cost of stepping from (x,y) by (dx,dy), or -1 if not allowed.
float AISystem::step_cost(int x, int y, int dx, int dy) const
{
	int nx = x + dx, ny = y + dy;
	if (!nav_.walkable(nx, ny))
		return -1.f;

	bool diagonal = (dx != 0 && dy != 0);
	if (diagonal && (!nav_.walkable(x + dx, y) || !nav_.walkable(x, y + dy)))
		return -1.f; // no corner cutting

	return (diagonal ? DIAG : 1.f) * nav_.cost[ny * nav_.width + nx];
}

// Bounded Dijkstra. Fills visited_ with every tile whose cost is <= max_cost.
void AISystem::flood(ivec2 start, float max_cost)
{
	begin_search();
	if (!nav_.walkable(start.x, start.y))
		return;

	using Item = std::pair<float, int>; // (cost, tile index)
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;

	int s = start.y * nav_.width + start.x;
	stamp_[s] = search_id_;
	g_[s] = 0.f;
	parent_[s] = -1;
	open.push({0.f, s});

	while (!open.empty())
	{
		auto [d, i] = open.top();
		open.pop();
		if (d > g_[i])
			continue; // stale queue entry, a cheaper route was already found

		int x = i % nav_.width, y = i / nav_.width;
		visited_.push_back(ivec2(x, y));

		for (int k = 0; k < 8; k++)
		{
			float c = step_cost(x, y, DX[k], DY[k]);
			if (c < 0.f)
				continue;
			float nd = d + c;
			if (nd > max_cost)
				continue;

			int ni = (y + DY[k]) * nav_.width + (x + DX[k]);
			if (stamp_[ni] != search_id_ || nd < g_[ni])
			{
				stamp_[ni] = search_id_;
				g_[ni] = nd;
				parent_[ni] = i;
				open.push({nd, ni});
			}
		}
	}
}

// A*. Returns tiles from start to goal inclusive, or empty if unreachable.
// NOTE: reuses the same stamp/g/parent arrays as flood(), so it invalidates any previous flood().
std::vector<ivec2> AISystem::find_path(ivec2 start, ivec2 goal)
{
	begin_search();
	if (!nav_.walkable(start.x, start.y) || !nav_.walkable(goal.x, goal.y))
		return {};
	if (start == goal)
		return {start};

	auto h = [&](int x, int y)
	{
		float dx = (float)std::abs(x - goal.x), dy = (float)std::abs(y - goal.y);
		return (dx + dy) + (DIAG - 2.f) * std::min(dx, dy);
	};

	using Item = std::pair<float, int>; // (f = g + h, tile index)
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;

	int s = start.y * nav_.width + start.x;
	int t = goal.y * nav_.width + goal.x;
	stamp_[s] = search_id_;
	g_[s] = 0.f;
	parent_[s] = -1;
	open.push({h(start.x, start.y), s});

	bool found = false;
	while (!open.empty())
	{
		auto [f, i] = open.top();
		open.pop();
		int x = i % nav_.width, y = i / nav_.width;
		if (f > g_[i] + h(x, y) + 1e-4f)
			continue; // stale entry
		if (i == t)
		{
			found = true;
			break;
		}
		visited_.push_back(ivec2(x, y)); // for debug drawing

		for (int k = 0; k < 8; k++)
		{
			float c = step_cost(x, y, DX[k], DY[k]);
			if (c < 0.f)
				continue;
			int nx = x + DX[k], ny = y + DY[k];
			int ni = ny * nav_.width + nx;
			float ng = g_[i] + c;
			if (stamp_[ni] != search_id_ || ng < g_[ni])
			{
				stamp_[ni] = search_id_;
				g_[ni] = ng;
				parent_[ni] = i;
				open.push({ng + h(nx, ny), ni});
			}
		}
	}

	return found ? path_to(goal) : std::vector<ivec2>{};
}

bool AISystem::reached(ivec2 t) const
{
	return nav_.in_bounds(t.x, t.y) && stamp_[t.y * nav_.width + t.x] == search_id_;
}

float AISystem::cost_to(ivec2 t) const
{
	return reached(t) ? g_[t.y * nav_.width + t.x] : std::numeric_limits<float>::infinity();
}

// Follows parent pointers back to the search's start, then reverses.
std::vector<ivec2> AISystem::path_to(ivec2 t) const
{
	std::vector<ivec2> path;
	if (!reached(t))
		return path;
	for (int i = t.y * nav_.width + t.x; i != -1; i = parent_[i])
		path.push_back(ivec2(i % nav_.width, i / nav_.width));
	std::reverse(path.begin(), path.end());
	return path;
}

// ---------------------------------------------------------------------------
// Step
// ---------------------------------------------------------------------------

void AISystem::step(float elapsed_ms)
{
	static bool once = false;
	if (!once)
	{
		printf("[ai] step running, eaters: %d\n", (int)registry.plantEaters.size());
		once = true;
	}

	float dt = std::min(elapsed_ms, 100.f);

	size_t sig = compute_nav_signature();
	if (nav_dirty_ || sig != nav_signature_)
	{
		rebuild_nav();
		nav_signature_ = sig;
	}

	// Destroying a plant swap-and-pops the containers, so queue and apply after the loop
	std::vector<Entity> to_destroy;
	for (Entity e : registry.plantEaters.entities)
		update_eater(e, dt, to_destroy);
	for (Entity p : to_destroy)
		registry.remove_all_components_of(p);
	for (Entity e : registry.obstacleCreators.entities)
		update_creator(e, dt);
}

// ---------------------------------------------------------------------------
// Plant eater FSM
// ---------------------------------------------------------------------------

void AISystem::update_eater(Entity e, float dt, std::vector<Entity> &to_destroy)
{
	PlantEater &eater = registry.plantEaters.get(e);
	Motion &motion = registry.motions.get(e);
	Path &path = registry.paths.get(e);

	// Consume a shoo request. Only reacts when the eater is out in the garden.
	if (registry.shooables.has(e) && registry.shooables.get(e).shooed)
	{
		registry.shooables.get(e).shooed = false;
		switch (eater.state)
		{
		case EaterState::EVALUATING:
		case EaterState::MOVING:
		case EaterState::EATING:
			// release_target frees the claim, and the plant survives because it is only
			// destroyed when the eating timer finishes
			release_target(eater);
			eater.fear = 1.f;
			start_fleeing(motion, eater, path);
			break;
		default: // SPAWNING, LEAVING, FLEEING, RETREATING: nothing to do
			break;
		}
	}

	switch (eater.state)
	{
	case EaterState::SPAWNING:
		motion.position = tile_center(find_exit_tile());
		motion.velocity = {0.f, 0.f};
		eater.hunger = 0.5f;
		eater.satiation = 0.f;
		eater.fear = 0.f;
		eater.timer_ms = EVAL_PAUSE_MS;
		set_state(eater, EaterState::EVALUATING);
		break;

	case EaterState::EVALUATING:
		motion.velocity = {0.f, 0.f};
		eater.timer_ms -= dt;
		if (eater.timer_ms > 0.f)
			break;
		release_target(eater);
		if (eater.satiation >= 1.f || !choose_target_placeholder(e, motion, eater, path))
			start_leaving(motion, eater, path);
		else
			set_state(eater, EaterState::MOVING);
		break;

	case EaterState::MOVING:
		if (!plant_valid(eater.plant_id) || !path_clear(path))
		{
			motion.velocity = {0.f, 0.f};
			release_target(eater);
			eater.timer_ms = 0.f;
			set_state(eater, EaterState::EVALUATING);
			break;
		}
		if (follow_path(motion, path, EATER_SPEED, dt))
		{
			eater.timer_ms = EAT_TIME_MS;
			set_state(eater, EaterState::EATING);
		}
		break;

	case EaterState::EATING:
		motion.velocity = {0.f, 0.f};
		if (!plant_valid(eater.plant_id))
		{
			release_target(eater);
			eater.timer_ms = 0.f;
			set_state(eater, EaterState::EVALUATING);
			break;
		}
		eater.timer_ms -= dt;
		if (eater.timer_ms <= 0.f)
		{
			to_destroy.push_back(Entity(eater.plant_id)); // the claim goes with the plant
			eater.plant_id = 0;
			eater.target_tile = {-1, -1};
			eater.hunger = std::max(0.f, eater.hunger - MEAL_SATIATION);
			eater.satiation = std::min(1.f, eater.satiation + MEAL_SATIATION);
			eater.timer_ms = EVAL_PAUSE_MS;
			set_state(eater, EaterState::EVALUATING);
		}
		break;

	case EaterState::LEAVING:
		if (!path_clear(path))
		{
			start_leaving(motion, eater, path); // re-route; falls back to retreat if cut off
			break;
		}
		if (follow_path(motion, path, EATER_SPEED, dt))
			begin_retreat(motion, eater);
		break;

	case EaterState::RETREATING:
		eater.timer_ms -= dt;
		if (eater.timer_ms <= 0.f)
			set_state(eater, EaterState::SPAWNING);
		break;

	case EaterState::FLEEING:
		if (!path_clear(path))
		{
			start_fleeing(motion, eater, path); // a rock got in the way: re-route
			break;
		}
		if (follow_path(motion, path, FLEE_SPEED, dt))
			begin_retreat(motion, eater);
		break;
	}
}

// ---------------------------------------------------------------------------
// Obstacle creator FSM
// ---------------------------------------------------------------------------

void AISystem::update_creator(Entity e, float dt)
{
	ObstacleCreator &creator = registry.obstacleCreators.get(e);
	Motion &motion = registry.motions.get(e);
	Path &path = registry.paths.get(e);

	// Consume a feed request. Feeding a sleeper doesn't extend the nap.
	if (registry.feedables.has(e) && registry.feedables.get(e).fed)
	{
		registry.feedables.get(e).fed = false;
		if (creator.state != CreatorState::SPAWNING && creator.state != CreatorState::SLEEPING)
		{
			motion.velocity = {0.f, 0.f};
			creator.timer_ms = CREATOR_SLEEP_MS;
			set_state(creator, CreatorState::SLEEPING);
		}
	}

	switch (creator.state)
	{
	case CreatorState::SPAWNING:
		motion.position = tile_center(world_to_tile(motion.position));
		enter_idle(motion, creator);
		break;

	case CreatorState::IDLE:
		motion.velocity = {0.f, 0.f};
		creator.timer_ms -= dt;
		if (creator.timer_ms > 0.f)
			break;
		if (rand_range(0.f, 1.f) < DIG_CHANCE)
		{
			creator.timer_ms = DIG_TIME_MS;
			set_state(creator, CreatorState::DIGGING);
		}
		else if (start_wandering(motion, path))
			set_state(creator, CreatorState::WANDERING);
		else
			enter_idle(motion, creator); // boxed in, wait and retry
		break;

	case CreatorState::WANDERING:
		if (!path_clear(path))
		{
			enter_idle(motion, creator); // a rock got in the way, pick again later
			break;
		}
		if (follow_path(motion, path, CREATOR_SPEED, dt))
			enter_idle(motion, creator);
		break;

	case CreatorState::DIGGING:
		motion.velocity = {0.f, 0.f};
		creator.timer_ms -= dt;
		if (creator.timer_ms > 0.f)
			break;
		// createRock pushes into the motions container, which can invalidate `motion`,
		// so pass the position by value and re-fetch the Motion afterwards.
		try_dig_rock(motion.position);
		enter_idle(registry.motions.get(e), creator);
		break;

	case CreatorState::SLEEPING:
		motion.velocity = {0.f, 0.f};
		creator.timer_ms -= dt;
		if (creator.timer_ms > 0.f)
			break;
		// Wake up and start wandering immediately
		if (start_wandering(motion, path))
			set_state(creator, CreatorState::WANDERING);
		else
			enter_idle(motion, creator);
		break;
	}
}

void AISystem::enter_idle(Motion &motion, ObstacleCreator &creator)
{
	motion.velocity = {0.f, 0.f};
	creator.timer_ms = rand_range(IDLE_MIN_MS, IDLE_MAX_MS);
	set_state(creator, CreatorState::IDLE);
}

// Picks a random tile within a short walk and builds the path from the flood's parent pointers.
bool AISystem::start_wandering(const Motion &motion, Path &path)
{
	ivec2 here = world_to_tile(motion.position);
	flood(here, WANDER_MAX_COST);

	std::vector<ivec2> options;
	for (ivec2 t : visited_)
		if (t != here)
			options.push_back(t);
	if (options.empty())
		return false;

	ivec2 dest = options[rng() % options.size()];
	path.tiles = path_to(dest);
	path.index = path.tiles.size() > 1 ? 1 : 0;
	return !path.tiles.empty();
}

// Tiles overlapped by a box, using the same math as rebuild_nav so the two always agree.
void AISystem::box_tiles(vec2 center, vec2 size, ivec2 &lo, ivec2 &hi) const
{
	vec2 half = size * 0.5f;
	lo = world_to_tile(center - half);
	hi = world_to_tile(center + half - vec2(0.001f));
}

// Even tile counts put the center on a tile corner (footprint is exactly N tiles); odd counts use a tile center.
vec2 AISystem::rock_center_for(ivec2 anchor) const
{
	int tw = std::max(1, (int)std::round(ROCK_BB_WIDTH / ground_tile_size));
	int th = std::max(1, (int)std::round(ROCK_BB_HEIGHT / ground_tile_size));
	vec2 c = tile_center(anchor);
	if (tw % 2 == 0)
		c.x -= ground_tile_size * 0.5f;
	if (th % 2 == 0)
		c.y -= ground_tile_size * 0.5f;
	return c;
}

bool AISystem::rock_spot_free(vec2 center, vec2 size, ivec2 lo, ivec2 hi) const
{
	for (int ty = lo.y; ty <= hi.y; ty++)
		for (int tx = lo.x; tx <= hi.x; tx++)
			if (!nav_.walkable(tx, ty)) // out of bounds or already a rock
				return false;

	// Real box overlap, using the collider if there is one, else the sprite scale
	auto hits = [&](Entity o, float margin)
	{
		if (!registry.motions.has(o))
			return false;
		const Motion &m = registry.motions.get(o);
		vec2 c = m.position, s = m.scale;
		if (registry.colliders.has(o))
		{
			c += registry.colliders.get(o).offset;
			s = registry.colliders.get(o).size;
		}
		return boxes_overlap(center, size, c, s, margin);
	};

	for (Entity o : registry.players.entities)
		if (hits(o, PLAYER_CLEARANCE_TILES * ground_tile_size))
			return false;
	for (Entity o : registry.plantEaters.entities) // off-map eaters never overlap
		if (hits(o, 0.f))
			return false;
	for (Entity o : registry.obstacleCreators.entities) // includes the digger itself
		if (hits(o, 0.f))
			return false;

	// Plants live on tiles, so check by tile
	for (Entity f : registry.flowers.entities)
	{
		if (!registry.motions.has(f))
			continue;
		ivec2 t = world_to_tile(plant_anchor(f));
		if (t.x >= lo.x && t.x <= hi.x && t.y >= lo.y && t.y <= hi.y)
			return false;
	}
	return true;
}

bool AISystem::try_dig_rock(vec2 creature_pos)
{
	if (!renderer || registry.rocks.size() >= MAX_ROCKS)
		return false;

	ivec2 here = world_to_tile(creature_pos);
	std::vector<ivec2> candidates;
	for (int dy = -DIG_REACH_TILES; dy <= DIG_REACH_TILES; dy++)
		for (int dx = -DIG_REACH_TILES; dx <= DIG_REACH_TILES; dx++)
			if (dx != 0 || dy != 0)
				candidates.push_back(here + ivec2(dx, dy));
	std::shuffle(candidates.begin(), candidates.end(), rng);

	const vec2 size = {ROCK_BB_WIDTH, ROCK_BB_HEIGHT};
	for (ivec2 anchor : candidates)
	{
		vec2 center = rock_center_for(anchor);
		ivec2 lo, hi;
		box_tiles(center, size, lo, hi);
		if (!rock_spot_free(center, size, lo, hi))
			continue;

		createRock(renderer, center);
		rebuild_nav(); // so a second creature this frame sees the new rock
		nav_signature_ = compute_nav_signature();
		// printf("[creator] dug a rock at tile (%d,%d)\n", anchor.x, anchor.y);
		return true;
	}
	// printf("[creator] dig found no valid spot\n");
	return false;
}

// A flower's sprite is drawn offset from its tile; the collider offset undoes that.
vec2 AISystem::plant_anchor(Entity plant) const
{
	vec2 p = registry.motions.get(plant).position;
	if (registry.colliders.has(plant))
		p += registry.colliders.get(plant).offset;
	return p;
}

bool AISystem::is_planted(vec2 p) const
{
	ivec2 t = world_to_tile(p);
	return nav_.in_bounds(t.x, t.y) && length(p - tile_center(t)) < 1.f;
}

bool AISystem::plant_valid(unsigned int plant_id) const
{
	if (plant_id == 0)
		return false;
	Entity plant(plant_id);
	if (!registry.flowers.has(plant) || !registry.motions.has(plant))
		return false;
	return is_planted(plant_anchor(plant));
}

bool AISystem::path_clear(const Path &path) const
{
	for (size_t i = path.index; i < path.tiles.size(); i++)
		if (!nav_.walkable(path.tiles[i].x, path.tiles[i].y))
			return false;
	return true;
}

// Moves by velocity (physics integrates it). Snaps to a waypoint when a full step would reach it.
bool AISystem::follow_path(Motion &motion, Path &path, float speed, float dt_ms)
{
	if (path.index >= path.tiles.size())
	{
		motion.velocity = {0.f, 0.f};
		return true;
	}

	vec2 wp = tile_center(path.tiles[path.index]);
	vec2 to = wp - motion.position;
	float dist = length(to);

	if (dist <= speed * dt_ms / 1000.f)
	{
		motion.position = wp;
		motion.velocity = {0.f, 0.f}; // stand still this frame so physics can't overshoot
		path.index++;
		return path.index >= path.tiles.size();
	}

	motion.velocity = (to / dist) * speed;
	return false;
}

// PLACEHOLDER: nearest reachable unclaimed plant. The utility evaluator replaces this.
bool AISystem::choose_target_placeholder(Entity self, Motion &motion, PlantEater &eater, Path &path)
{
	flood(world_to_tile(motion.position), FLOOD_MAX_COST);

	unsigned int best_id = 0; // 0 = none (don't default-construct an Entity here)
	ivec2 best_tile = {-1, -1};
	float best_cost = std::numeric_limits<float>::infinity();

	for (Entity f : registry.flowers.entities)
	{
		if (!plant_valid((unsigned int)f) || registry.plantClaims.has(f))
			continue;
		ivec2 t = world_to_tile(plant_anchor(f));
		float c = cost_to(t);
		if (c < best_cost)
		{
			best_cost = c;
			best_id = (unsigned int)f;
			best_tile = t;
		}
	}

	if (best_id == 0)
		return false;

	// Must happen before any other search overwrites the flood data
	path.tiles = path_to(best_tile);
	path.index = path.tiles.size() > 1 ? 1 : 0; // index 0 is the tile we're already on
	eater.plant_id = best_id;
	eater.target_tile = best_tile;
	registry.plantClaims.emplace(Entity(best_id)).claimed_by = (unsigned int)self;
	return true;
}

void AISystem::release_target(PlantEater &eater)
{
	if (eater.plant_id != 0)
	{
		registry.plantClaims.remove(Entity(eater.plant_id)); // no-op if already gone
		eater.plant_id = 0;
		eater.target_tile = {-1, -1};
	}
}

void AISystem::start_leaving(Motion &motion, PlantEater &eater, Path &path)
{
	path.tiles = find_path(world_to_tile(motion.position), find_exit_tile());
	path.index = path.tiles.size() > 1 ? 1 : 0;
	if (path.tiles.empty())
		begin_retreat(motion, eater); // cut off or standing in a rock: just vanish
	else
		set_state(eater, EaterState::LEAVING);
}

void AISystem::begin_retreat(Motion &motion, PlantEater &eater)
{
	release_target(eater);
	motion.velocity = {0.f, 0.f};
	motion.position = OFFMAP_POS;
	eater.timer_ms = COOLDOWN_MS;
	set_state(eater, EaterState::RETREATING);
}

void AISystem::start_fleeing(Motion &motion, PlantEater &eater, Path &path)
{
	path.tiles = find_path(world_to_tile(motion.position), find_exit_tile());
	path.index = path.tiles.size() > 1 ? 1 : 0;
	if (path.tiles.empty())
		begin_retreat(motion, eater); // cut off: just vanish
	else if (eater.state != EaterState::FLEEING)
		set_state(eater, EaterState::FLEEING);
}

// Walkable tile in the leftmost column, nearest the middle (a rock may block some)
ivec2 AISystem::find_exit_tile() const
{
	int mid = nav_.height / 2;
	for (int d = 0; d < nav_.height; d++)
		for (int s : {-1, 1})
			if (nav_.walkable(0, mid + s * d))
				return ivec2(0, mid + s * d);
	return ivec2(0, mid);
}