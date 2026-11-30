#pragma once

#include <vector>
#include <cstdint>

#include "tiny_ecs_registry.hpp"
#include "common.hpp"
#include "render_system.hpp"
#include "day_night_system.hpp"
#include "world_system.hpp"
#include "save_data.hpp"
#include "score_system.hpp"

class AISystem
{
public:
	void init(RenderSystem *renderer, DayNightSystem *day_night_system, WorldSystem *world, ScoreSystem *score_system);
	void step(float elapsed_ms);
	void mark_nav_dirty() { nav_dirty_ = true; } // escape hatch; rock changes are auto-detected
	float speed_multiplier = 1.f; // set by the weather each frame (heatwave slows the AI)

	// For save and load
	void capture_memory(AISaveData& out) const;
	void restore_memory(const AISaveData& data);
	std::vector<Mix_Chunk *> slime_slide_sounds;
	std::vector<Mix_Chunk *> mushroom_rock_sounds;
	std::vector<Mix_Chunk *> mushroom_nom_sounds;
	Mix_Chunk *mushroom_snore_sound = nullptr;

private:
	RenderSystem *renderer = nullptr;
	DayNightSystem *day_night_system = nullptr;
	WorldSystem *world = nullptr;
	ScoreSystem *score_system = nullptr;
	// ---- Navigation (only rebuild_nav and compute_nav_signature read the registry) ----
	struct NavGrid
	{
		int width = 0, height = 0;
		std::vector<float> cost; // 0 = blocked, else terrain multiplier (must be >= 1)
		bool in_bounds(int x, int y) const { return x >= 0 && y >= 0 && x < width && y < height; }
		bool walkable(int x, int y) const { return in_bounds(x, y) && cost[y * width + x] > 0.f; }
	};
	NavGrid nav_;
	bool nav_dirty_ = true;
	vec2 nav_origin_ = {0.f, 0.f}; // world position of tile (0,0)'s top-left corner
	size_t nav_signature_ = 0;

	// stamped search state (an entry is valid only if stamp_[i] == search_id_)
	std::vector<uint32_t> stamp_;
	std::vector<float> g_;
	std::vector<int> parent_;
	std::vector<ivec2> visited_;
	uint32_t search_id_ = 0;

	size_t compute_nav_signature() const;
	void rebuild_nav();
	ivec2 world_to_tile(vec2 p) const;
	vec2 tile_center(ivec2 t) const;

	void begin_search();
	float step_cost(int x, int y, int dx, int dy) const; // <0 if the move is not allowed
	std::vector<ivec2> find_path(ivec2 start, ivec2 goal); // A*
	void flood(ivec2 start, float max_cost);               // bounded Dijkstra
	bool reached(ivec2 t) const;
	float cost_to(ivec2 t) const;
	std::vector<ivec2> path_to(ivec2 t) const;

	// ---- Plant eater ----

	struct Candidate
	{
		unsigned int id;
		ivec2 tile;
		float score;
		float growth; // reward (0..1)
		float cluster;// reward (0..1)
		float type;   // reward (0..1y)
		float path;   // penalty (0..1)
		float shoo;   // penalty (0..1)
		float prox;   // penalty (0..1)
	};
	std::vector<Candidate> candidates_;
	std::vector<float> type_pref_; // learned preference per flower type, indexed by texture id

	std::vector<float> zone_shoo_; // shoo memory per ZONE_SIZE x ZONE_SIZE block of tiles
	int zones_w_ = 0, zones_h_ = 0;
	int zone_index(ivec2 t) const;
	float zone_shoo_at(ivec2 t) const;
	void add_shoo_memory(ivec2 t);
	
	void update_eater(Entity e, float dt_ms, std::vector<Entity> &to_destroy);
	vec2 plant_anchor(Entity plant) const;         // tile-center position, corrected for the collider offset
	bool is_planted(vec2 p) const;                 // sits on a tile center (so not held)
	bool plant_valid(unsigned int plant_id) const; // exists, is a flower, is planted
	bool path_clear(const Path &path) const;       // remaining tiles still walkable
	bool follow_path(Motion &motion, Path &path, float speed, float dt_ms); // true on arrival
	bool choose_target(Entity self, Motion &motion, PlantEater &eater, Path &path);
	void release_target(PlantEater &eater);
	void start_leaving(Motion &motion, PlantEater &eater, Path &path);
	void begin_retreat(Motion &motion, PlantEater &eater);
	void start_fleeing(Motion &motion, PlantEater &eater, Path &path);
	void update_perception(PlantEater &eater, const Motion &motion, float dt_ms);
	bool player_tile_pos(vec2 &out) const; // player position in fractional tile coordinates
	ivec2 random_edge_tile() const;               // random walkable tile on the map border (spawn point)
	ivec2 random_spawn_tile() const;              // random walkable tile outside the camera view when possible
	ivec2 nearest_edge_tile(ivec2 from) const;    // closest walkable border tile (exit point)

	// ---- Obstacle creator ----
	void update_creator(Entity e, float dt_ms);
	void enter_idle(Motion &motion, ObstacleCreator &creator);
	bool start_wandering(const Motion &motion, Path &path);	// false if boxed in
	bool try_dig(vec2 creature_pos);                   // true if an obstacle was spawned
	void box_tiles(vec2 center, vec2 size, ivec2 &lo, ivec2 &hi) const;
	vec2 obstacle_center_for(ivec2 anchor, vec2 size) const;
	bool obstacle_spot_free(vec2 center, vec2 size, ivec2 lo, ivec2 hi) const;
	
	// ---- Plant Drainer ----
	GrassTile *tile_under(Entity plant) const;
	void mark_flowers_under_attack();
};