#pragma once

#include <optional>
#include <vector>

#include "common.hpp"
#include "components.hpp"
#include <SDL_mixer.h>
#include "sound_utils.hpp"

class RenderSystem;
class WorldSystem;

class TutorialSystem
{
public:
	void init(RenderSystem *renderer_arg, WorldSystem *world_arg);
	void start();
	void skip();
	bool is_active() const;
	void update_drips(float elapsed_ms);
	void begin_world_reveal();
	void cleanup();

	struct TutorialPlot
	{
		vec2 position;
		Element element;
		bool drips;
		float drip_timer_ms = 0.f;
		bool revealed = false;
		bool strip = false;
		bool altar_strip = false;
		bool gifted = false;
	};
	std::vector<TutorialPlot> tutorial_plots;
	std::vector<Entity> blockers;
	std::optional<Entity> altar;
	vec2 altar_pos = {0.f, 0.f};
	const float ALTAR_RADIUS = 3.f * ground_tile_size;
	std::vector<Entity> altar_parts;
	std::vector<Entity> rune_strips;
    
	bool seed_plant = false;
	Entity planted_seed{0};
	bool harvested = false;
	bool crafted = false;
	bool drips_on = false;
	void reset_checks();
	Entity spawn_rune_strip(vec2 from, vec2 to, Element element);

	enum class Guide { NONE, CRAFT, EQUIP, USE };
	Guide guide = Guide::NONE;
	int guide_item = -1;  
	int guide_remove = -1;
	vec2 guide_world = {0.f, 0.f};
	std::vector<Mix_Chunk *> splash_sounds;
	Mix_Chunk *rune_strip_sound = nullptr;
	Mix_Chunk *sky_potion_sound = nullptr;
	static constexpr int RECIPE_ORDER[5] = {1, 2, 4, 0, 3}; // red, yellow, bomb, blue, white
	int recipes_shown = 0;

private:
	RenderSystem *renderer = nullptr;
	WorldSystem *world = nullptr;
	bool active = false;

	void spawn_sky_potion(vec2 pos, Element element);
};