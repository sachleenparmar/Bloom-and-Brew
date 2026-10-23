#pragma once

// internal
#include "common.hpp"

// stlib
#include <vector>
#include <random>

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_mixer.h>

#include "render_system.hpp"
#include "potion_system.hpp"
#include "physics_system.hpp"

// Container for all our entities and game logic. Individual rendering / update is
// deferred to the relative update() methods
class WorldSystem
{
public:
	WorldSystem();

	// Creates a window
	GLFWwindow *create_window();

	// starts the game
	void init(RenderSystem *renderer_arg, PotionSystem *potion_arg, PhysicsSystem *physics_arg);

	// Releases all associated resources
	~WorldSystem();

	// Steps the game ahead by ms milliseconds
	bool step(float elapsed_ms);

	// Check for collisions
	void handle_collisions();

	// Should the game be over ?
	bool is_over() const;

private:
	// Input callback functions
	void on_key(int key, int, int action, int mod);
	void on_mouse_move(vec2 pos);
	void on_mouse_button(int button, int action, int mod);

	// Keep Mouse Position
	vec2 mouse_pos;
	vec2 mouse_aiming_pos;

	// Holding state
	PhysicsSystem *physics_system;
	bool is_holding_object = false;
	Entity held_object;

	void holdObject(Entity object);
	void placeHoldingObject(vec2 position);
	void update_Holding_Object_Position();

	// restart level
	void restart_game();

	// rain stuff
	void update_rain();
	void spawn_rain_drop(float y);
	bool is_raining = true;

	// OpenGL window handle
	GLFWwindow *window;

	// Number of fish eaten by the salmon, displayed in the window title
	// unsigned int points;

	// Game state
	RenderSystem *renderer;
	// Entity player_salmon;
	// float current_speed;
	Entity player;

	// Potion State
	PotionSystem *potion_system;
	Entity test_potion;
	bool is_aiming = false;
	bool is_in_garden = false;

	// music references
	Mix_Music *background_music = nullptr;
	Mix_Chunk *salmon_dead_sound;
	Mix_Chunk *salmon_eat_sound;

	// C++ random number generator
	std::default_random_engine rng;
	std::uniform_real_distribution<float> uniform_dist; // number between 0..1

	// Debug helper flower size:
	void printFlowersNumber(std::string action, int flowers_before);

	// Ring hotbar stuff, for now on world system but can be moved to inventory component once made
	struct RingState
	{
		bool open = false;
		vec2 center = {0.f, 0.f};
		int hovered = -1;
		int held = 0;
		std::vector<ItemType> items = {
			ItemType::SEED_BASIC, ItemType::POTION_1,
			ItemType::POTION_2, ItemType::POTION_3};
	} ring;

	vec2 last_mouse_pos = {0.f, 0.f};

	void open_ring();
	void close_ring();
	int get_ring_sector(vec2 mouse);
};
