// internal
#include "ai_system.hpp"
#include "world_init.hpp" // ground_tile_size, garden_rows, garden_columns
#include "world_system.hpp"
#include "sound_utils.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <queue>
#include <random>

namespace
{
	/* Toggle debug console messages */

	constexpr bool DEBUG_SCORES = true;

	/* Navigation */

	constexpr float DIAG = 1.41421356f;
	// 8 neighbour offsets used for pathfinding search and checking plant neighbours
	constexpr int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1};
	constexpr int DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
	// Max distance plant eaters can see plants
	constexpr float EATER_MAX_WALKING_COST = 55.f;
	// Max distance obstacle creators will wander
	constexpr float WANDER_MAX_COST = 5.f;

	/* Plant eater tuning */

	// movement
	constexpr float EATER_SPEED = 90.f; // px/s (player is 100)
	constexpr float FLEE_SPEED = 150.f; // faster than the player when fleeing
	constexpr float SHOO_HOP_MS = 600.f;	// how long the hop lasts
	constexpr float SHOO_HOP_HEIGHT = 60.f; // how high it hops
	constexpr float NIGHT_SPEED_MULT = 0.5f;
	constexpr float EAT_TIME_MS = 3000.f;  // time to eat a plant
	constexpr float EVAL_PAUSE_MS = 500.f; // thinking time between each decision
	constexpr float COOLDOWN_MS = 5000.f;  // time off map before respawning
	constexpr float NIGHT_DELAY_MULT = 2.0f;
	const vec2 OFFMAP_POS = {600.f, -1000.f}; // off map spot where eater waits when retreating
	// hunger
	constexpr float START_HUNGER = 0.7f;  // starting hunger level
	constexpr float MEAL_HUNGER = 0.35f;  // hunger removed by one meal
	constexpr float FULL_HUNGER = 0.1f;	  // at or below this it's full and leaves
	constexpr float HUNGER_RATE = 0.015f; // passive hunger increase per second while in garden
	// Drain
	constexpr float DRAIN_PER_SEC = 2.f; // how much the eater takes form element
	// scoring rewards
	constexpr float W_GROWTH = 0.5f;  // weight of growth stage (more mature, higher score)
	constexpr float W_CLUSTER = 0.2f; // weight of how many neighbours (more is better)
	constexpr float W_TYPE = 0.2f;	  // weight of preferred plant (the more it eats that type, the more it likes it)
	// scoring penalties
	constexpr float W_PATH = 0.3f; // weight of distance (longer distance is worse)
	constexpr float W_SHOO = 0.4f; // weight of shoo zone memory (remembers where it got shooed)
	constexpr float W_PROX = 0.2f; // weight of distance to last known player position (avoids the player)
	// growth stage score values
	constexpr float GROWTH_SPROUT = 0.3f;
	constexpr float GROWTH_BUD = 0.6f;
	constexpr float GROWTH_MATURE = 1.0f;
	// selection tuning
	constexpr float MIN_SCORE = 0.0f;		   // plants need to score at least this to be considered
	constexpr int TOP_N = 3;				   // pick among this many best candidates
	constexpr float SELECT_TEMPERATURE = 0.1f; // higher = more random, lower = best plant wins
	// learned memory
	constexpr int ZONE_SIZE = AI_ZONE_SIZE; // tiles per zone side
	constexpr float SHOO_JUMP = 0.8f;		// added to the shoo zone (half to its neighbours)
	constexpr float SHOO_DECAY_S = 30.f;	// decay time constant: after 30s about 37% remains
	constexpr float TYPE_PREF_GAIN = 0.1f;	// how much adds to type preference (capped at 1)
	// fear of player
	constexpr float PROX_RADIUS_TILES = 8.f; // plants farther than this from the player aren't penalized
	constexpr float FEAR_RISE = 0.3f;		 // fear gained per second when player is in detection radius
	constexpr float FEAR_DECAY = 0.05f;		 // fear lost per second otherwise
	constexpr float CONFIDENCE_DECAY = 0.1f; // how fast it forgets player's last position

	/* Obstacle creator tuning */

	constexpr float CREATOR_SPEED = 25.f;		// px/s, slower than the eater
	constexpr float CREATOR_SLEEP_MS = 60000.f; // how long it sleeps when fed
	constexpr float DIG_TIME_MS = 2000.f;		// how long to dig
	constexpr float IDLE_MIN_MS = 1500.f;		// min and max time it randomly idles
	constexpr float IDLE_MAX_MS = 4000.f;
	constexpr float NIGHT_DECISION_DELAY = 2.0f; // multiplier on idle time duration at night
	constexpr float DIG_CHANCE = 0.25f;			 // chance of digging instead of wandering each idle pause
	constexpr int DIG_REACH_TILES = 2;			 // rock lands within this many tiles of the creature
	constexpr size_t MAX_OBSTACLES = 100;		 // stops digging when there are this many obstacles
	constexpr int PLAYER_CLEARANCE_TILES = 1;	 // keep rocks this far from the player
	// Obstacle weights
	constexpr float ROCK_WEIGHT = 0.25f;
	const float SMALL_ROCK_WEIGHT = 0.15f;
	constexpr float MUSHROOM_WEIGHT = 0.1f;
	constexpr float BRANCH_WEIGHT = 0.5f;

	/* Helpers */

	std::mt19937 rng{std::random_device{}()};
	float rand_range(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); }
	bool player_can_hear(vec2 pos)
	{
		constexpr float HEAR_TILES = 8.f;
		if (registry.players.entities.empty())
			return false;
		const vec2 player_pos = registry.motions.get(registry.players.entities.front()).position;
		return glm::distance(player_pos, pos) < HEAR_TILES * ground_tile_size;
	}

	// changes creature states and logs transition
	void set_state(PlantEater &eater, EaterState s)
	{
		static const char *names[] = {"SPAWNING", "EVALUATING", "MOVING", "EATING",
									  "LEAVING", "FLEEING", "RETREATING", "REPELLED"};
		printf("[%s] %s -> %s\n", eater.drains ? "drainer" : "eater", names[(int)eater.state], names[(int)s]);
		eater.state = s;
	}
	void set_state(ObstacleCreator &c, CreatorState s)
	{
		static const char *names[] = {"SPAWNING", "IDLE", "WANDERING", "DIGGING", "SLEEPING"};
		printf("[creator] %s -> %s\n", names[(int)c.state], names[(int)s]);
		c.state = s;
	}

	// checks for overlap with a margin
	bool boxes_overlap(vec2 ca, vec2 sa, vec2 cb, vec2 sb, float margin)
	{
		return std::abs(ca.x - cb.x) < (sa.x + sb.x) * 0.5f + margin &&
			   std::abs(ca.y - cb.y) < (sa.y + sb.y) * 0.5f + margin;
	}

	// check the growth value of a flower
	float growth_value(const Flower &f)
	{
		switch (f.stage)
		{
		case GrowthStage::SPROUT:
			return GROWTH_SPROUT;
		case GrowthStage::BUD:
			return GROWTH_BUD;
		default:
			return GROWTH_MATURE;
		}
	}
}
// ===========================================================================
// Entry points
// ===========================================================================

// Stores the renderer. The obstacle creator needs it to spawn rocks.
void AISystem::init(RenderSystem *renderer_arg, DayNightSystem *day_night_system_arg, WorldSystem *world_arg, ScoreSystem *score_system_arg)
{
	this->renderer = renderer_arg;
	this->day_night_system = day_night_system_arg;
	this->world = world_arg;
	this->score_system = score_system_arg;
}

// Called once per frame, after world.step and before physics.step.
// Rebuilds the nav grid if rocks changed, fades the shoo memory, then updates every creature.
void AISystem::step(float elapsed_ms)
{
	static bool once = false;
	if (!once)
	{
		printf("[ai] step running, eaters: %d\n", (int)registry.plantEaters.size());
		once = true;
	}

	float dt = std::min(elapsed_ms, 100.f); // a lag spike shouldn't teleport creatures

	size_t sig = compute_nav_signature();
	if (nav_dirty_ || sig != nav_signature_)
	{
		rebuild_nav();
		nav_signature_ = sig;
	}

	// Shoo memory fades exponentially
	float decay = std::exp(-(dt / 1000.f) / SHOO_DECAY_S);
	for (float &z : zone_shoo_)
		z *= decay;

	if (type_pref_.empty())
		type_pref_.assign(texture_count, 0.f);

	// Destroying a plant swap-and-pops the containers, so queue and apply after the loop
	std::vector<Entity> to_destroy;
	for (Entity e : registry.plantEaters.entities)
		update_eater(e, dt, to_destroy);
	for (Entity p : to_destroy)
		registry.remove_all_components_of(p);
	for (Entity e : registry.obstacleCreators.entities)
		update_creator(e, dt);
}

void AISystem::capture_memory(AISaveData &out) const
{
	out.type_preferences = type_pref_;
	out.zone_shoo_memory = zone_shoo_;
}

void AISystem::restore_memory(const AISaveData &data)
{
	// Build navigation and initialize zone dimensions first
	rebuild_nav();
	nav_signature_ = compute_nav_signature();

	// Restore learned flower preferences
	if (data.type_preferences.empty())
	{
		type_pref_.assign(texture_count, 0.f);
	}
	else
	{
		type_pref_ = data.type_preferences;
	}

	// Restore remembered shoo locations
	if (data.zone_shoo_memory.empty())
	{
		const std::size_t zone_count = static_cast<std::size_t>(zones_w_) * static_cast<std::size_t>(zones_h_);

		zone_shoo_.assign(zone_count, 0.f);
	}
	else
	{
		zone_shoo_ = data.zone_shoo_memory;
	}
}

// ===========================================================================
// Navigation
// ===========================================================================

// ---- Coordinates ----

// World position (pixels) -> tile coordinates
ivec2 AISystem::world_to_tile(vec2 p) const
{
	return ivec2((int)std::floor((p.x - nav_origin_.x) / ground_tile_size),
				 (int)std::floor((p.y - nav_origin_.y) / ground_tile_size));
}

// Tile coordinates -> world position of the tile's center
vec2 AISystem::tile_center(ivec2 t) const
{
	return nav_origin_ + vec2(t.x + 0.5f, t.y + 0.5f) * ground_tile_size;
}

// ---- Nav grid ----

// Hashes solid obstacles so changes to them rebuild the nav grid.
size_t AISystem::compute_nav_signature() const
{
	size_t h = 1469598103934665603ull;
	h = (h ^ biome_map().seed) * 1099511628211ull; // a new game or load has different biome shapes
	for (Entity e : registry.objects.entities)
	{
		if (!registry.solids.has(e) || !registry.motions.has(e))
			continue; // a held obstacle has no Solid and doesn't block
		vec2 p = registry.motions.get(e).position;
		h = (h ^ std::hash<float>()(p.x)) * 1099511628211ull;
		h = (h ^ std::hash<float>()(p.y)) * 1099511628211ull;
	}
	return h;
}

// Rebuilds the flat walkability grid from the world: every tile is walkable (cost 1)
// except tiles covered by a solid obstacle (cost 0). Also (re)sizes the search
// arrays and shoo zones, but only when the grid dimensions change.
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

		zones_w_ = (w + ZONE_SIZE - 1) / ZONE_SIZE;
		zones_h_ = (h + ZONE_SIZE - 1) / ZONE_SIZE;
		zone_shoo_.assign(zones_w_ * zones_h_, 0.f);
	}

	nav_.cost.assign(w * h, 1.f); // TODO: unwalkable terrain later

	// Block every tile overlapped by a solid obstacle and crafting table collider box.
	auto block_tiles_under = [&](Entity e)
	{
		if (!registry.solids.has(e) || !registry.motions.has(e) || !registry.colliders.has(e))
			return; // a held obstacle has no Solid and doesn't block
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

	for (Entity e : registry.objects.entities)
		block_tiles_under(e);
	for (Entity e : registry.craftingTables.entities)
		block_tiles_under(e);

	// biomes have their own creator, so the garden's creatures (obstacle creators, plant eaters) stay out:
	// they can't spawn, wander or path into a biome
	for (int ty = 0; ty < h; ty++)
		for (int tx = 0; tx < w; tx++)
			if (biome_at(nav_origin_ + (vec2(tx, ty) + 0.5f) * ts) != Biome::GARDEN)
				nav_.cost[ty * w + tx] = 0.f;
	/*for (Entity e : registry.grassTiles.entities) WHAT WAS THIS FOR AGAIN? it makes all grass tiles not accessible
	{
		if (!registry.motions.has(e))
			continue;
		ivec2 tile = world_to_tile(registry.motions.get(e).position);
		if (nav_.in_bounds(tile.x, tile.y))
			nav_.cost[tile.y * w + tile.x] = 0.f;
	}*/

	nav_dirty_ = false;
}

// Picks a random walkable tile on the outer ring of the map. Used as the spawn point.
// Falls back to the middle of the left edge if every border tile is blocked.
ivec2 AISystem::random_edge_tile() const
{
	const int w = nav_.width, h = nav_.height;
	std::vector<ivec2> edge;
	for (int x = 0; x < w; x++)
	{
		if (nav_.walkable(x, 0))
			edge.push_back(ivec2(x, 0));
		if (nav_.walkable(x, h - 1))
			edge.push_back(ivec2(x, h - 1));
	}
	for (int y = 1; y < h - 1; y++) // corners already covered above
	{
		if (nav_.walkable(0, y))
			edge.push_back(ivec2(0, y));
		if (nav_.walkable(w - 1, y))
			edge.push_back(ivec2(w - 1, y));
	}
	if (edge.empty())
		return ivec2(0, h / 2);
	return edge[rng() % edge.size()];
}

// Picks a random walkable tile across the garden, preferring tiles outside the camera view.
ivec2 AISystem::random_spawn_tile() const
{
	std::vector<ivec2> walkable_tiles;
	std::vector<ivec2> offscreen_tiles;
	const vec2 camera = renderer ? renderer->getCameraPosition() : vec2(0.f);
	const vec2 half_view = vec2(window_width_px, window_height_px) * 0.5f + vec2(60.f);

	for (int y = 0; y < nav_.height; ++y)
	{
		for (int x = 0; x < nav_.width; ++x)
		{
			if (!nav_.walkable(x, y))
				continue;

			ivec2 tile(x, y);
			walkable_tiles.push_back(tile);
			const vec2 position = tile_center(tile);
			const vec2 distance = glm::abs(position - camera);
			if (distance.x > half_view.x || distance.y > half_view.y)
				offscreen_tiles.push_back(tile);
		}
	}

	const std::vector<ivec2> &candidates = offscreen_tiles.empty() ? walkable_tiles : offscreen_tiles;
	if (candidates.empty())
		return random_edge_tile();
	return candidates[rng() % candidates.size()];
}

// Closest walkable tile on the outer ring of the map to a given tile. Used as the exit point
// when leaving or fleeing, so the eater heads for the nearest edge instead of crossing the map.
ivec2 AISystem::nearest_edge_tile(ivec2 from) const
{
	const int w = nav_.width, h = nav_.height;
	ivec2 best(0, h / 2);
	int best_d2 = std::numeric_limits<int>::max();
	auto consider = [&](int x, int y)
	{
		if (!nav_.walkable(x, y))
			return;
		int dx = x - from.x, dy = y - from.y;
		int d2 = dx * dx + dy * dy;
		if (d2 < best_d2)
		{
			best_d2 = d2;
			best = ivec2(x, y);
		}
	};
	for (int x = 0; x < w; x++)
	{
		consider(x, 0);
		consider(x, h - 1);
	}
	for (int y = 1; y < h - 1; y++)
	{
		consider(0, y);
		consider(w - 1, y);
	}
	return best;
}

// ---- Searches ----

// Starts a new search by bumping the search id. Old data is ignored instead of cleared,
// because an entry only counts if its stamp matches the current id.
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

// Cost of stepping from (x,y) by (dx,dy), or -1 if the move isn't allowed.
// Diagonals cost more and can't cut the corner of a blocked tile.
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

// Bounded Dijkstra. Spreads outward from start and records the true walking cost to every
// tile within max_cost. Results are read with reached(), cost_to() and path_to().
// Fills visited_ with every tile it reached.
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

// A*. Shortest path from start to goal, inclusive, or empty if unreachable.
// NOTE: shares its arrays with flood(), so it invalidates any previous flood() results.
std::vector<ivec2> AISystem::find_path(ivec2 start, ivec2 goal)
{
	begin_search();
	if (!nav_.walkable(start.x, start.y) || !nav_.walkable(goal.x, goal.y))
		return {};
	if (start == goal)
		return {start};

	// Octile distance: the exact cost on an empty grid with 8-way movement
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

// True if the last search reached this tile.
bool AISystem::reached(ivec2 t) const
{
	return nav_.in_bounds(t.x, t.y) && stamp_[t.y * nav_.width + t.x] == search_id_;
}

// Walking cost from the last search's start to this tile, or infinity if it wasn't reached.
float AISystem::cost_to(ivec2 t) const
{
	return reached(t) ? g_[t.y * nav_.width + t.x] : std::numeric_limits<float>::infinity();
}

// Rebuilds the route from the last search's start to t by following parent pointers
// backwards, then reversing. Empty if t wasn't reached.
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

// ---- Following paths ----

// True if every remaining tile of the path is still walkable (e.g. no rock dropped on it).
bool AISystem::path_clear(const Path &path) const
{
	for (size_t i = path.index; i < path.tiles.size(); i++)
		if (!nav_.walkable(path.tiles[i].x, path.tiles[i].y))
			return false;
	return true;
}

// Moves toward the next waypoint by setting velocity (physics integrates it).
// Snaps to the waypoint when a full step would reach it. Returns true on arrival at the end.
bool AISystem::follow_path(Motion &motion, Path &path, float speed, float dt_ms)
{
	speed *= speed_multiplier;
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

// ===========================================================================
// Plant helpers
// ===========================================================================

// World position used to place a plant on the grid. Flowers sit exactly on their tile center,
// so this is just their Motion position.
vec2 AISystem::plant_anchor(Entity plant) const
{
	return registry.motions.get(plant).position;
}

// True if a position sits on a tile center. Planted flowers do, held flowers (which
// follow the player) practically never do, so this separates the two.
bool AISystem::is_planted(vec2 p) const
{
	ivec2 t = world_to_tile(p);
	return nav_.in_bounds(t.x, t.y) && length(p - tile_center(t)) < 1.f;
}

// True if the id refers to a flower that still exists and is planted (not held).
bool AISystem::plant_valid(unsigned int plant_id) const
{
	if (plant_id == 0)
		return false;
	Entity plant(plant_id);
	if (!registry.flowers.has(plant) || !registry.motions.has(plant))
		return false;
	return is_planted(plant_anchor(plant));
}

// ===========================================================================
// Plant eater
// ===========================================================================

// ---- State machine ----

// Runs one frame of a plant eater: updates hunger and perception, handles a shoo request,
// then runs the current state. States: SPAWNING -> EVALUATING -> MOVING -> EATING -> EVALUATING
// (repeat), then LEAVING -> RETREATING -> SPAWNING. A shoo sends it FLEEING -> RETREATING.
// Plants it finishes eating are added to to_destroy and removed after the loop.
void AISystem::update_eater(Entity e, float dt, std::vector<Entity> &to_destroy)
{
	Animation &anim = registry.animations.get(e);
	PlantEater &eater = registry.plantEaters.get(e);
	Motion &motion = registry.motions.get(e);
	Path &path = registry.paths.get(e);
	const float night_speed_multiplier = day_night_system->is_night ? NIGHT_SPEED_MULT : 1.f;
	const float night_decision_multiplier = day_night_system->is_night ? NIGHT_DELAY_MULT : 1.f;

	// Hunger builds while the eater is out in the garden
	if (eater.state == EaterState::EVALUATING || eater.state == EaterState::MOVING ||
		eater.state == EaterState::EATING)
		eater.hunger = std::min(1.f, eater.hunger + HUNGER_RATE * dt / 1000.f);

	update_perception(eater, motion, dt);

	// Consume a shoo request. Only reacts when the eater is out in the garden.
	if (registry.shooables.has(e) && registry.shooables.get(e).shooed)
	{
		registry.shooables.get(e).shooed = false;
		switch (eater.state)
		{
		case EaterState::EVALUATING:
		case EaterState::MOVING:
		case EaterState::EATING:
		{
			// Remember the plant it was going for, or where it stood if it had no target
			ivec2 where = eater.plant_id != 0 ? eater.target_tile : world_to_tile(motion.position);
			add_shoo_memory(where); // must come before release_target, which clears target_tile
			release_target(eater);
			eater.fear = 1.f;

			// A shoo always reveals where the player is
			vec2 player_tile;
			if (player_tile_pos(player_tile))
			{
				eater.last_known_player_tile = player_tile;
				eater.confidence = 1.f;
			}
			start_fleeing(motion, eater, path);
			eater.hop_ms = SHOO_HOP_MS; // initialize hop countdown
			score_system->eaters_shooed++;
			break;
		}
		default: // SPAWNING, LEAVING, FLEEING, RETREATING: nothing to do
			break;
		}
	}

	// At night: stop eating and leave
	if (day_night_system->is_night &&
		(eater.state == EaterState::EVALUATING || eater.state == EaterState::MOVING ||
		 eater.state == EaterState::EATING))
	{
		release_target(eater);
		start_leaving(motion, eater, path);
	}

	switch (eater.state)
	{
	// Appears at the exit tile with fresh hunger and no memory of the player (fear carries over)
	case EaterState::SPAWNING:
		motion.position = tile_center(eater.spawn_offscreen ? random_spawn_tile() : random_edge_tile());
		motion.velocity = {0.f, 0.f};
		eater.hunger = START_HUNGER;
		eater.confidence = 0.f;
		eater.timer_ms = EVAL_PAUSE_MS * night_decision_multiplier;
		set_state(eater, EaterState::EVALUATING);
		break;

	// Short pause, then picks a plant by score. Leaves if it is full or nothing is worth eating.
	case EaterState::EVALUATING:
		anim.play = false;
		motion.velocity = {0.f, 0.f};
		eater.timer_ms -= dt;
		if (eater.timer_ms > 0.f)
			break;
		release_target(eater);
		if (eater.hunger <= FULL_HUNGER || !choose_target(e, motion, eater, path))
			start_leaving(motion, eater, path);
		else
			set_state(eater, EaterState::MOVING);
		break;

	// Walks the path to the target. Re-evaluates if the plant disappears or a rock blocks the path.
	case EaterState::MOVING:
		anim.current_segment = 0;
		anim.play = true;
		if (!plant_valid(eater.plant_id) || !path_clear(path))
		{
			motion.velocity = {0.f, 0.f};
			release_target(eater);
			eater.timer_ms = 0.f;
			set_state(eater, EaterState::EVALUATING);
			break;
		}
		if (follow_path(motion, path, EATER_SPEED * night_speed_multiplier, dt))
		{
			eater.timer_ms = EAT_TIME_MS;
			motion.position.y++;
			set_state(eater, EaterState::EATING);
		}
		break;

	// Eats for EAT_TIME_MS. When finished the plant is destroyed, hunger drops, and the eater
	// learns to like that flower type more. Shooing before the timer ends saves the plant.
	case EaterState::EATING:
		motion.velocity = {0.f, 0.f};
		if (!plant_valid(eater.plant_id))
		{
			release_target(eater);
			eater.timer_ms = 0.f;
			set_state(eater, EaterState::EVALUATING);
			break;
		}
		// EATER BEHAVIOR
		if (eater.drains)
		{
			GrassTile *t = tile_under(Entity(eater.plant_id));
			if (t)
				t->charge = std::max(0.f, t->charge - DRAIN_PER_SEC * dt / 1000.f);
			if (!t || t->charge <= 0.f)
			{
				if (t)
					t->element = Element::NEUTRAL;
				release_target(eater); // plant stays, no to_destroy
				eater.hunger = std::max(0.f, eater.hunger - MEAL_HUNGER);
				eater.timer_ms = EVAL_PAUSE_MS * night_decision_multiplier;
				set_state(eater, EaterState::EVALUATING);
			}
			break;
		}
		eater.timer_ms -= dt;
		if (eater.timer_ms <= 0.f)
		{
			int type_idx = (int)registry.flowers.get(Entity(eater.plant_id)).mature_texture;
			if (type_idx >= 0 && type_idx < (int)type_pref_.size())
			{
				type_pref_[type_idx] = std::min(1.f, type_pref_[type_idx] + TYPE_PREF_GAIN);
				printf("[eater] learned: type %d preference now %.2f\n", type_idx, type_pref_[type_idx]);
			}
			to_destroy.push_back(Entity(eater.plant_id)); // the claim goes with the plant
			score_system->flowers_lost++;
			eater.plant_id = 0;
			eater.target_tile = {-1, -1};
			eater.hunger = std::max(0.f, eater.hunger - MEAL_HUNGER);
			eater.timer_ms = EVAL_PAUSE_MS * night_decision_multiplier;
			set_state(eater, EaterState::EVALUATING);
		}
		break;

	// Calmly walks to the exit, then retreats. Re-routes if a rock blocks the way.
	case EaterState::LEAVING:
		anim.current_segment = 0;
		anim.play = true;
		if (!path_clear(path))
		{
			start_leaving(motion, eater, path); // re-route; falls back to retreat if cut off
			break;
		}
		if (follow_path(motion, path, EATER_SPEED * night_speed_multiplier, dt))
			begin_retreat(motion, eater);
		break;

	// Waits off-map for COOLDOWN_MS, then spawns again.
	case EaterState::RETREATING:
		if (day_night_system->is_night)
			break;
		eater.timer_ms -= dt;
		if (eater.timer_ms <= 0.f)
			set_state(eater, EaterState::SPAWNING);
		break;

	// Runs to the exit at FLEE_SPEED after being shooed. Re-routes if a rock blocks the way.
	case EaterState::FLEEING:
		// stop and hop
		if (eater.hop_ms > 0.f)
		{
			anim.play = false;
			motion.velocity = {0.f, 0.f};
			eater.hop_ms = std::max(0.f, eater.hop_ms - dt);
			float t = 1.f - eater.hop_ms / SHOO_HOP_MS;							  
			registry.heights.get(e).h = 4.f * SHOO_HOP_HEIGHT * t * (1.f - t); // up and back down
			break;
		}
		anim.current_segment = 1;
		anim.play = true;
		if (!path_clear(path))
		{
			start_fleeing(motion, eater, path);
			break;
		}
		if (follow_path(motion, path, FLEE_SPEED * night_speed_multiplier, dt))
			begin_retreat(motion, eater);
		break;
	}
	const bool sliding = anim.play && (eater.state == EaterState::MOVING ||
									   eater.state == EaterState::LEAVING ||
									   eater.state == EaterState::FLEEING);
	if (sliding && anim.frame_index == 0 && eater.last_slide_frame != 0 && player_can_hear(motion.position))
		play_random(slime_slide_sounds);
	eater.last_slide_frame = sliding ? anim.frame_index : -1;
}

// ---- Perception ----

// The player's position in fractional tile coordinates (integer values at tile centers).
// Returns false if there is no player.
bool AISystem::player_tile_pos(vec2 &out) const
{
	if (registry.players.entities.empty())
		return false;
	vec2 p = registry.motions.get(registry.players.entities.front()).position;
	out = (p - nav_origin_) / ground_tile_size - vec2(0.5f);
	return true;
}

// Updates what the eater knows about the player. Inside the detection radius it sees the exact
// position (confidence 1) and fear rises. Outside, confidence and fear fade. While retreating
// off-map it can only calm down.
void AISystem::update_perception(PlantEater &eater, const Motion &motion, float dt_ms)
{
	float dt_s = dt_ms / 1000.f;

	if (eater.state == EaterState::SPAWNING)
		return;
	if (eater.state == EaterState::RETREATING)
	{
		eater.fear = std::max(0.f, eater.fear - FEAR_DECAY * dt_s);
		return;
	}

	vec2 player_tile;
	if (!player_tile_pos(player_tile))
		return;
	vec2 my_tile = (motion.position - nav_origin_) / ground_tile_size - vec2(0.5f);

	if (length(player_tile - my_tile) <= eater.detection_radius)
	{
		eater.last_known_player_tile = player_tile; // exact position while in range
		eater.confidence = 1.f;
		eater.fear = std::min(1.f, eater.fear + FEAR_RISE * dt_s);
	}
	else
	{
		eater.confidence = std::max(0.f, eater.confidence - CONFIDENCE_DECAY * dt_s);
		eater.fear = std::max(0.f, eater.fear - FEAR_DECAY * dt_s);
	}
}

// ---- Decision making ----

// Scores every reachable, unclaimed plant and picks one. Floods outward from the eater to get
// real walking costs, computes each plant's score from the factors described above the
// namespace's scoring section, ranks them, then picks randomly among the best few that clear
// MIN_SCORE. On success it claims the plant, stores the path and returns true. Returns false
// if nothing qualifies, which makes the eater leave.
bool AISystem::choose_target(Entity self, Motion &motion, PlantEater &eater, Path &path)
{
	flood(world_to_tile(motion.position), EATER_MAX_WALKING_COST); // true walking cost to every tile in range

	const float reward_scale = 0.5f + eater.hunger; // hungry: food is worth more
	const float dist_scale = 1.5f - eater.hunger;	// hungry: distance matters less
	const float risk_scale = 0.5f + eater.fear;		// scared: risks matter more

	// Which tiles hold a valid plant (for the cluster bonus)
	std::vector<char> has_plant(nav_.width * nav_.height, 0);
	for (Entity f : registry.flowers.entities)
	{
		if (!plant_valid((unsigned int)f))
			continue;
		ivec2 pt = world_to_tile(plant_anchor(f));
		has_plant[pt.y * nav_.width + pt.x] = 1;
	}

	// Score every candidate plant
	candidates_.clear();
	for (Entity f : registry.flowers.entities)
	{
		if (eater.drains)
		{
			GrassTile *t = tile_under(f);
			if (!t || t->charge <= 0.f)
				continue;
		}
		if (!plant_valid((unsigned int)f) || registry.plantClaims.has(f))
			continue; // hard filters: invalid, held, or claimed
		ivec2 t = world_to_tile(plant_anchor(f));
		float cost = cost_to(t);
		if (cost == std::numeric_limits<float>::infinity())
			continue; // unreachable or out of range

		Candidate c;
		c.id = (unsigned int)f;
		c.tile = t;

		// rewards
		c.growth = growth_value(registry.flowers.get(f));
		int neighbours = 0;
		for (int k = 0; k < 8; k++)
		{
			int nx = t.x + DX[k], ny = t.y + DY[k];
			if (nav_.in_bounds(nx, ny) && has_plant[ny * nav_.width + nx])
				neighbours++;
		}
		c.cluster = neighbours / 8.f;
		int type_idx = (int)registry.flowers.get(f).mature_texture;
		c.type = (type_idx >= 0 && type_idx < (int)type_pref_.size()) ? type_pref_[type_idx] : 0.f;

		// penalties
		c.path = std::clamp(cost / EATER_MAX_WALKING_COST, 0.f, 1.f);
		c.shoo = zone_shoo_at(t);
		c.prox = 0.f;
		if (eater.confidence > 0.f)
		{
			float d = length(vec2(t) - eater.last_known_player_tile);
			c.prox = std::clamp(1.f - d / PROX_RADIUS_TILES, 0.f, 1.f) * eater.confidence;
		}

		c.score = reward_scale * (W_GROWTH * c.growth + W_CLUSTER * c.cluster + W_TYPE * c.type) - dist_scale * W_PATH * c.path - risk_scale * (W_PROX * c.prox + W_SHOO * c.shoo);
		candidates_.push_back(c);
	}

	if (candidates_.empty())
		return false;
	std::sort(candidates_.begin(), candidates_.end(),
			  [](const Candidate &a, const Candidate &b)
			  { return a.score > b.score; });

	if (DEBUG_SCORES)
	{
		printf("[score] hunger %.2f fear %.2f conf %.2f | %d candidates\n",
			   eater.hunger, eater.fear, eater.confidence, (int)candidates_.size());
		for (size_t i = 0; i < std::min<size_t>(5, candidates_.size()); i++)
		{
			const Candidate &c = candidates_[i];
			printf("  #%d plant %u tile(%d,%d) score %+.2f | growth %.2f cluster %.2f type %.2f path %.2f shoo %.2f prox %.2f\n",
				   (int)i + 1, c.id, c.tile.x, c.tile.y, c.score, c.growth, c.cluster, c.type, c.path, c.shoo, c.prox);
		}
	}

	// Only candidates at or above the threshold are eligible; if none are, the eater gives up
	size_t pool = 0;
	while (pool < candidates_.size() && candidates_[pool].score >= MIN_SCORE)
		pool++;
	if (pool == 0)
		return false; // nothing worth the trip

	// Weighted random among the top N eligible candidates (softmax on the gap to the best)
	size_t n = std::min<size_t>(pool, TOP_N);
	float weights[TOP_N];
	float sum = 0.f;
	for (size_t i = 0; i < n; i++)
	{
		weights[i] = std::exp((candidates_[i].score - candidates_[0].score) / SELECT_TEMPERATURE);
		sum += weights[i];
	}
	float r = std::uniform_real_distribution<float>(0.f, sum)(rng);
	size_t pick = n - 1;
	for (size_t i = 0; i < n; i++)
	{
		if (r <= weights[i])
		{
			pick = i;
			break;
		}
		r -= weights[i];
	}
	const Candidate &best = candidates_[pick];

	if (DEBUG_SCORES)
		printf("[score] picked #%d of %d eligible (top %d considered)\n", (int)pick + 1, (int)pool, (int)n);

	// Nothing has searched since flood(), so the parent pointers are still valid
	path.tiles = path_to(best.tile);
	path.index = path.tiles.size() > 1 ? 1 : 0;
	eater.plant_id = best.id;
	eater.target_tile = best.tile;
	registry.plantClaims.emplace(Entity(best.id)).claimed_by = (unsigned int)self;
	return true;
}

// Drops the eater's current target and removes the claim so other eaters can take the plant.
void AISystem::release_target(PlantEater &eater)
{
	if (eater.plant_id != 0)
	{
		registry.plantClaims.remove(Entity(eater.plant_id)); // no-op if already gone
		eater.plant_id = 0;
		eater.target_tile = {-1, -1};
	}
}

// ---- State transitions ----

// Starts the calm walk to the exit. Vanishes immediately if the exit can't be reached.
void AISystem::start_leaving(Motion &motion, PlantEater &eater, Path &path)
{
	path.tiles = find_path(world_to_tile(motion.position), nearest_edge_tile(world_to_tile(motion.position)));
	path.index = path.tiles.size() > 1 ? 1 : 0;
	if (path.tiles.empty())
		begin_retreat(motion, eater); // cut off or standing in a rock: just vanish
	else
		set_state(eater, EaterState::LEAVING);
}

// Starts the fast run to the exit after a shoo. Also used to re-route while already fleeing.
void AISystem::start_fleeing(Motion &motion, PlantEater &eater, Path &path)
{
	path.tiles = find_path(world_to_tile(motion.position), nearest_edge_tile(world_to_tile(motion.position)));
	path.index = path.tiles.size() > 1 ? 1 : 0;
	if (path.tiles.empty())
		begin_retreat(motion, eater); // cut off: just vanish
	else if (eater.state != EaterState::FLEEING)
		set_state(eater, EaterState::FLEEING);
}

// Parks the eater off-map and starts the respawn cooldown.
void AISystem::begin_retreat(Motion &motion, PlantEater &eater)
{
	release_target(eater);
	motion.velocity = {0.f, 0.f};
	motion.position = OFFMAP_POS;
	eater.timer_ms = COOLDOWN_MS;
	set_state(eater, EaterState::RETREATING);
}

// ---- Shoo memory ----

// Index of the shoo zone (a ZONE_SIZE x ZONE_SIZE block of tiles) that contains a tile.
int AISystem::zone_index(ivec2 t) const
{
	int zx = std::clamp(t.x / ZONE_SIZE, 0, zones_w_ - 1);
	int zy = std::clamp(t.y / ZONE_SIZE, 0, zones_h_ - 1);
	return zy * zones_w_ + zx;
}

// The remembered shoo penalty (0..1) for the zone containing a tile.
float AISystem::zone_shoo_at(ivec2 t) const
{
	return zone_shoo_.empty() ? 0.f : zone_shoo_[zone_index(t)];
}

// Records a shoo: full penalty in the zone containing the tile, half in the 8 neighbouring zones.
void AISystem::add_shoo_memory(ivec2 t)
{
	if (zone_shoo_.empty())
		return;
	int cx = std::clamp(t.x / ZONE_SIZE, 0, zones_w_ - 1);
	int cy = std::clamp(t.y / ZONE_SIZE, 0, zones_h_ - 1);
	for (int dy = -1; dy <= 1; dy++)
		for (int dx = -1; dx <= 1; dx++)
		{
			int zx = cx + dx, zy = cy + dy;
			if (zx < 0 || zy < 0 || zx >= zones_w_ || zy >= zones_h_)
				continue;
			float jump = (dx == 0 && dy == 0) ? SHOO_JUMP : SHOO_JUMP * 0.5f;
			float &z = zone_shoo_[zy * zones_w_ + zx];
			z = std::min(1.f, z + jump);
		}
}

// ===========================================================================
// Obstacle creator
// ===========================================================================

// ---- State machine ----

// Runs one frame of an obstacle creator. States: SPAWNING -> IDLE -> (WANDERING or DIGGING)
// -> IDLE (repeat). Being fed sends it to SLEEPING for CREATOR_SLEEP_MS, after which it wanders again.
void AISystem::update_creator(Entity e, float dt)
{
	Animation &anim = registry.animations.get(e);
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
			score_system->creators_slept++;
		}
	}

	if (day_night_system->is_night &&
		(creator.state == CreatorState::IDLE || creator.state == CreatorState::WANDERING ||
		 creator.state == CreatorState::DIGGING))
	{
		motion.velocity = {0.f, 0.f};
		creator.timer_ms = 0.f;
		set_state(creator, CreatorState::SLEEPING);
			score_system->creators_slept++;
			play_random(mushroom_nom_sounds); 
	}

	switch (creator.state)
	{
	// Snaps to the nearest tile center, then starts idling
	case CreatorState::SPAWNING:
		motion.position = tile_center(creator.spawn_offscreen
										  ? random_spawn_tile()
										  : world_to_tile(motion.position));
		enter_idle(motion, creator);
		break;

	// Stands still. When the pause ends it either digs (DIG_CHANCE) or wanders somewhere close.
	case CreatorState::IDLE:
		anim.play = false;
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

	// Walks to a random nearby tile, then idles. Gives up and idles if a rock blocks the path.
	case CreatorState::WANDERING:
		anim.current_segment = 0; // Wandering anim
		anim.play = true;
		if (!path_clear(path))
		{
			enter_idle(motion, creator); // a rock got in the way, pick again later
			break;
		}
		if (follow_path(motion, path, CREATOR_SPEED, dt))
			enter_idle(motion, creator);
		break;

	// Digs for DIG_TIME_MS, then spawns an obstacle nearby (if a valid spot exists) and idles.
	case CreatorState::DIGGING:
		motion.velocity = {0.f, 0.f};
		creator.timer_ms -= dt;
		if (creator.timer_ms > 0.f)
			break;
		// Creating an obstacle can invalidate `motion`, so pass its position by value
		// and re-fetch the Motion afterwards.
		const vec2 dig_pos = motion.position; // copy before try_dig can invalidate motion
		if (try_dig(dig_pos) && player_can_hear(dig_pos))
			play_random(mushroom_rock_sounds);
		enter_idle(registry.motions.get(e), creator);
		break;

	// Sleeps after being fed, then wakes up and wanders.
	case CreatorState::SLEEPING:
		anim.current_segment = 1; // Wandering anim
		anim.play = true;
		motion.velocity = {0.f, 0.f};
		creator.snore_ms -= dt;
		if (creator.snore_ms <= 0.f)
		{
			creator.snore_ms = 3000.f; // the snore file is one 3 s breath
			if (player_can_hear(motion.position))
				play_sound(mushroom_snore_sound);
		}
		if (day_night_system->is_night)
			break;
		creator.timer_ms -= dt;
		if (creator.timer_ms > 0.f)
			break;
		if (start_wandering(motion, path))
			set_state(creator, CreatorState::WANDERING);
		else
			enter_idle(motion, creator);
		break;
	}
}

// Switches to IDLE for a random time between IDLE_MIN_MS and IDLE_MAX_MS.
void AISystem::enter_idle(Motion &motion, ObstacleCreator &creator)
{
	motion.velocity = {0.f, 0.f};
	const float decision_delay = day_night_system->is_night ? NIGHT_DECISION_DELAY : 1.f;
	creator.timer_ms = rand_range(IDLE_MIN_MS, IDLE_MAX_MS) * decision_delay;
	set_state(creator, CreatorState::IDLE);
}

// ---- Wandering ----

// Picks a random tile within WANDER_MAX_COST and builds the path to it from the flood's
// parent pointers. Returns false if there is nowhere to go.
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

// ---- Digging ----

// The range of tiles (lo to hi, inclusive) overlapped by a box. Uses the same math as
// rebuild_nav so the two always agree.
void AISystem::box_tiles(vec2 center, vec2 size, ivec2 &lo, ivec2 &hi) const
{
	vec2 half = size * 0.5f;
	lo = world_to_tile(center - half);
	hi = world_to_tile(center + half - vec2(0.001f));
}

// Align an obstacle's center to its tile footprint; even tile counts are offset by half a tile.
vec2 AISystem::obstacle_center_for(ivec2 anchor, vec2 size) const
{
	int tw = std::max(1, (int)std::round(size.x / ground_tile_size));
	int th = std::max(1, (int)std::round(size.y / ground_tile_size));
	vec2 c = tile_center(anchor);
	if (tw % 2 == 0)
		c.x -= ground_tile_size * 0.5f;
	if (th % 2 == 0)
		c.y -= ground_tile_size * 0.5f;
	return c;
}

// True if an obstacle can be placed here without covering blocked tiles or overlapping entities.
bool AISystem::obstacle_spot_free(vec2 center, vec2 size, ivec2 lo, ivec2 hi) const
{
	if (!nav_.in_bounds(lo.x, lo.y) || !nav_.in_bounds(hi.x, hi.y) ||
		lo.x == 0 || lo.y == 0 || hi.x == nav_.width - 1 || hi.y == nav_.height - 1)
		return false;

	// creators can't dig obstacles into a biome
	for (int ty = lo.y; ty <= hi.y; ty++)
		for (int tx = lo.x; tx <= hi.x; tx++)
			if (biome_at_tile(ty, tx) != Biome::GARDEN)
				return false;

	constexpr int OBSTACLE_SPACING_TILES = 1; // keep this many empty tiles between obstacles
	for (int ty = lo.y - OBSTACLE_SPACING_TILES; ty <= hi.y + OBSTACLE_SPACING_TILES; ty++)
		for (int tx = lo.x - OBSTACLE_SPACING_TILES; tx <= hi.x + OBSTACLE_SPACING_TILES; tx++)
			if (nav_.in_bounds(tx, ty) && !nav_.walkable(tx, ty))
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

// Tries to spawn a weighted-random obstacle within DIG_REACH_TILES of the creature.
// Does nothing if MAX_OBSTACLES is reached or no spot is free. Returns true if an obstacle was created.
bool AISystem::try_dig(vec2 creature_pos)
{
	if (!renderer || registry.objects.size() >= MAX_OBSTACLES)
		return false;

	const float total_weight = ROCK_WEIGHT + SMALL_ROCK_WEIGHT + MUSHROOM_WEIGHT + BRANCH_WEIGHT;
	if (total_weight <= 0.f)
		return false;

	const float roll = rand_range(0.f, total_weight);
	vec2 size;
	enum class ObstacleKind
	{
		ROCK,
		SMALL_ROCK,
		MUSHROOM,
		BRANCH
	};
	ObstacleKind kind;
	if (roll < ROCK_WEIGHT)
	{
		kind = ObstacleKind::ROCK;
		size = {ROCK_BB_WIDTH, ROCK_BB_HEIGHT};
	}
	else if (roll < ROCK_WEIGHT + SMALL_ROCK_WEIGHT)
	{
		kind = ObstacleKind::SMALL_ROCK;
		size = rockSize(true);
	}
	else if (roll < ROCK_WEIGHT + MUSHROOM_WEIGHT)
	{
		kind = ObstacleKind::MUSHROOM;
		size = {MUSHROOM_BB_WIDTH, MUSHROOM_BB_HEIGHT};
	}
	else
	{
		kind = ObstacleKind::BRANCH;
		size = {BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT};
	}

	ivec2 here = world_to_tile(creature_pos);
	std::vector<ivec2> candidates;
	for (int dy = -DIG_REACH_TILES; dy <= DIG_REACH_TILES; dy++)
		for (int dx = -DIG_REACH_TILES; dx <= DIG_REACH_TILES; dx++)
			if (dx != 0 || dy != 0)
				candidates.push_back(here + ivec2(dx, dy));
	std::shuffle(candidates.begin(), candidates.end(), rng);

	for (ivec2 anchor : candidates)
	{
		vec2 center = obstacle_center_for(anchor, size);
		ivec2 lo, hi;
		box_tiles(center, size, lo, hi);
		if (!obstacle_spot_free(center, size, lo, hi))
			continue;

		switch (kind)
		{
		case ObstacleKind::ROCK:
			createRock(renderer, center);
			break;
		case ObstacleKind::SMALL_ROCK:
			createRock(renderer, center, true);
			break;
		case ObstacleKind::MUSHROOM:
			createMushroom(renderer, center);
			break;
		case ObstacleKind::BRANCH:
			createBranch(renderer, center);
			break;
		}
		rebuild_nav(); // so a second creature this frame sees the new obstacle
		nav_signature_ = compute_nav_signature();
		// printf("[creator] dug an obstacle at tile (%d,%d)\n", anchor.x, anchor.y);
		return true;
	}
	// printf("[creator] dig found no valid spot for the selected obstacle\n");
	return false;
}

GrassTile *AISystem::tile_under(Entity plant) const
{
	if (!world)
	{
		printf("[ai] tile_under: world is null\n");
		return nullptr;
	}
	vec2 local = plant_anchor(plant) - world_bounds.min;
	if (local.x < 0.f || local.y < 0.f)
		return nullptr;
	int col = (int)(local.x / ground_tile_size), row = (int)(local.y / ground_tile_size);
	auto &lookup = world->getGrassTileLookup();
	auto it = lookup.find(row * garden_columns + col);
	return it == lookup.end() ? nullptr : &registry.grassTiles.get(it->second);
}

void AISystem::mark_flowers_under_attack()
{
	for (Entity f : registry.flowers.entities)
		registry.flowers.get(f).growth_paused = false;

	for (Entity e : registry.plantEaters.entities)
	{
		const PlantEater &eater = registry.plantEaters.get(e);
		if (eater.state != EaterState::EATING || eater.plant_id == 0)
			continue;
		if (!eater.drains) // eater target is a flower
		{
			if (registry.flowers.has(Entity(eater.plant_id)))
				registry.flowers.get(Entity(eater.plant_id)).growth_paused = true;
			continue;
		}
		for (Entity f : registry.flowers.entities) // drainer target is a tile
			if (world_to_tile(plant_anchor(f)) == eater.target_tile)
				registry.flowers.get(f).growth_paused = true;
	}
}