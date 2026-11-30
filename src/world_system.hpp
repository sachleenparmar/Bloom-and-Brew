#pragma once

// internal
#include "common.hpp"
#include "progress_flags.hpp"

// stlib
#include <array>
#include <vector>
#include <random>

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_mixer.h>

#include <unordered_map>

#include "render_system.hpp"
#include "potion_system.hpp"
#include "physics_system.hpp"
#include "day_night_system.hpp"
#include "score_system.hpp"
#include "tutorial_system.hpp"
#include "world_init.hpp"
#include "save_data.hpp"
#include "save_system.hpp"
#include "particle_system.hpp"
#include "cutscene_system.hpp"
#include "bezier_system.hpp"
#include "decoration_system.hpp"

#include <optional>

const int NO_ITEM_EQUIPPED = -1;
const int RING_ITEM_SLOTS = InventorySaveData::LOADOUT_SIZE;
const int RING_INVENTORY_SLOT = 8;
const int RING_HUD_SLOTS = 9;
const float RING_HUD_AWAKE_TIME_MS = 2000.f; // how long the ring stays bright after it's used

// Container for all our entities and game logic. Individual rendering / update is
// deferred to the relative update() methods
class AISystem;

/* Seperate tutorial world and game world */
enum class WorldMode
{
	TUTORIAL,
	GAME
};

class WorldSystem
{
public:
	WorldSystem();
	const std::unordered_map<int, Entity> &getGrassTileLookup() const { return grass_tile_lookup; }
	BezierSystem &getBezierSystem() { return bezier_system; }

	// Creates a window
	GLFWwindow *create_window();

	// starts the game
	void init(RenderSystem *renderer_arg, PotionSystem *potion_arg, PhysicsSystem *physics_arg,
			  DayNightSystem *day_night_arg, AISystem *ai_arg, ScoreSystem *score_arg, ParticleSystem *particle_arg);

	// Releases all associated resources
	~WorldSystem();

	// Steps the game ahead by ms milliseconds
	bool step(float elapsed_ms);
	void post_physics_step(float elapsed_ms); // might have to refactor stuff later but solves some lagging behind

	void complete_tutorial_step();

	void skip_tutorial();

	void update_occlusion_fade(float elapsed_ms);

	// Check for collisions
	void handle_collisions();

	// Should the game be over ?
	bool is_over() const;

	// pause the background music
	void update_pause_music();

	bool is_mouse_over(Entity e);

	bool find_click_target(Entity &out);

	// Check the tutorial's active state
	bool is_tutorial_active();

	// Check tutorial's phase
	bool is_tutorial_instruction_showing();

	bool is_cutscene_locked() const
	{
		return cutscene.input_locked();
	}
	bool is_crow_visit_paused() const
	{
		return world_mode == WorldMode::GAME && active_visit_crow.has_value() && cutscene.is_playing();
	}
	std::optional<Entity> get_active_visit_crow() const { return active_visit_crow; }

	void start_tutorial();
	void enter_game_from_tutorial();

	GrassTile *tile_at(vec2 pos);

private:
	// Input callback functions
	void on_key(int key, int, int action, int mod);
	void on_mouse_move(vec2 pos);
	void on_scroll(double xoffset, double yoffset);
	void snap_to_soil_tile(const glm::vec2 &mouse_world_pos);
	bool find_garden_tile_near(vec2 world_pos, Entity &out_tile) const; // clamps to the garden's edge
	bool is_within_throw_range();
	vec2 clampTargetToTileRange(vec2 origin, vec2 target, int range_tiles);
	void resolve_throw_target();
	void on_mouse_button(int button, int action, int mod);

	// Keep Mouse Position
	vec2 mouse_pos;
	vec2 mouse_aiming_pos;

	// Holding state
	PhysicsSystem *physics_system;
	bool is_holding_object = false;
	Entity held_object;
	float held_item_base_h = 0.f;

	void holdObject(Entity object);
	void placeHoldingObject(vec2 position);
	bool canPlantAt(glm::vec2 &position);
	bool canPlaceSeed(vec2 position);
	bool canPlaceObstacle(glm::vec2 &position, vec2 obstacle_size,
						  std::optional<Entity> ignored_obstacle = std::nullopt, int tile_margin = 1, std::optional<DecorationType> deco_type = std::nullopt);
	bool isHoveringOverPicnicPair(DecorationType type);
	void calculatePlacementPosition(glm::vec2 &position, int range_tiles);
	std::optional<DecorationType> getSelectedDecorationType() const;
	void update_Holding_Object_Position();
	void plantSeed(vec2 position);
	void consumeHeldSeed(vec2 position);
	bool shooCreature();
	bool feedCreature(int button, int action);
	bool findFeedTarget(Entity &target);
	bool pickUpObject();
	bool findPickupTarget(Entity &out);
	void collectSeed(float elapsed_ms);
	void collectMaterial(float elapsed_ms);

	// restart level
	void restart_game();

	/* World Setup */
	enum class WorldSetupMode
	{
		NEW_GAME,
		LOAD_GAME
	};

	// Game World Setup
	void setup_game_world(WorldSetupMode mode, const GameSaveData &data);

	// weather particles (rain)
	ParticleSystem *particle_system;
	bool is_skidding = false; // player let go of the keys and is sliding on wet ground

	// day night cycle
	DayNightSystem *day_night_system;
	void update_day_night(float elapsed_ms);
	void spawn_enemies_for_new_day();
	void spawn_seeds_for_new_day();
	int days_passed = 0;

	// score system
	ScoreSystem *score_system;

	// OpenGL window handle
	GLFWwindow *window;

	// Number of fish eaten by the salmon, displayed in the window title
	// unsigned int points;

	// Game state
	RenderSystem *renderer = nullptr;
	// Entity player_salmon;
	// float current_speed;
	Entity player;

	// Potion State
	PotionSystem *potion_system;
	Entity throwing_potion;
	std::optional<Entity> held_torch;
	std::optional<Entity> held_torch_light;
	bool is_aiming = false;
	bool is_in_garden = false;
	Entity throwing_target_soil;
	bool has_valid_throwing_target = false;
	Element get_potion_element(ItemType type);

	// Preview State
	std::optional<Entity> placement_preview;

	// Tutorial
	TutorialSystem tutorial;
	WorldMode world_mode = WorldMode::TUTORIAL;

	std::optional<Entity> panel;
	void show_panel(TEXTURE_ASSET_ID texture);
	void hide_panel();
	void update_biome_creators(float elapsed_ms);
	void spawn_biome_decor();
	void spawn_biome_objects(); // new game: a few breakable objects in each biome to start with
	std::array<bool, (int)Biome::COUNT> biome_unlocked = {true, false, false, false, false};
	bool is_biome_locked(Biome biome) const { return !biome_unlocked[(int)biome]; }
	bool is_biome_locked_at(vec2 pos) const { return is_biome_locked(biome_at(pos)); }
	void try_unlock_biome(Biome biome);
	static constexpr float BIOME_LOCK_OPEN_MS = 1400.f;
	std::array<float, (int)Biome::COUNT> biome_lock_open_ms = {};
	std::array<float, (int)Biome::COUNT> biome_lock_error_ms = {};
	std::array<float, (int)Biome::COUNT> biome_fog_fade = {0.f, 1.f, 1.f, 1.f, 1.f};
	std::array<float, (int)Biome::COUNT> biome_lock_closing = {-1.f, -1.f, -1.f, -1.f, -1.f};

	void initialize_inventory();

	BezierSystem bezier_system;
	DecorationSystem decoration_system;

	CutsceneSystem cutscene;
	std::array<bool, (int)ProgressFlag::COUNT> flags{};
	bool has_flag(ProgressFlag f) const
	{
		return flags[(int)f];
	}
	void set_flag(ProgressFlag f)
	{
		flags[(int)f] = true;
	}

	std::optional<Entity> active_visit_crow;
	std::optional<Entity> test_letter;
	std::optional<CrowEvaluationResult> crow_evaluation_result;
	// uint64_t crow_flight_id = 0;
	// bool is_crow_flight_complete();
	void cleanup_visit_crow();
	void stop_cutscene();
	bool seen_rain_tip = false;
	void play_crow_visit(const std::vector<std::string> &lines, bool deliver_letter = false, const std::vector<std::string> &before_letter = {});
	void play_enemy_tip(ProgressFlag which, std::optional<vec2> look_at);
	bool check_enemy_tips();
	std::vector<std::string> take_weather_tip();        
	void add_weather_tip(std::vector<std::string> &lines);

	/* Letter */
	std::optional<Entity> active_visit_letter;
	uint64_t letter_fall_id = 0;
	bool letter_landed = false;

	bool start_letter_delivery(Entity crow, vec2 landing_ground);
	void update_letter_delivery_state();
	void cleanup_visit_letter();

	bool letter_closed = false;
	bool letter_close_pressed = false;
	bool dialogue_click_started = false;

	void open_evaluation_letter();
	void close_evaluation_letter();

	/* Bezier */
	bool show_bezier_preview = false;
	void draw_bezier_preview();

	/* UI */
	bool menu_button_pressed = false;
	int menu_item_pressed = -1;
	int manual_item_pressed = -1;
	int home_item_pressed = -1;
	bool score_history_back_pressed = false;
	bool save_dialog_from_home = false;
	void setMenuOpen(bool open);

	// Tile Lookup
	std::unordered_map<int, Entity> grass_tile_lookup;

	// music references
	Mix_Music *background_music = nullptr;
	Mix_Chunk *salmon_dead_sound;
	Mix_Chunk *salmon_eat_sound;

	// C++ random number generator
	std::default_random_engine rng;
	std::uniform_real_distribution<float> uniform_dist; // number between 0..1

	// Debug helper flower size:
	void printFlowersNumber(std::string action, int flowers_before);

	// crafting menu
	bool crafting_open = false;
	int first_visible_recipe = 0;
	std::vector<int> crafting_recipe_ids;
	bool crafting_scrollbar_dragging = false;
	float crafting_scrollbar_drag_offset = 0.f;

	// float time_left_ms = SESSION_LENGTH_MS;
	// bool results_open = false;
	// bool session_over = false;

	// void open_results();
	// void update_timer_text();

	void update_game_hud();
	void update_guide();

	void open_crafting();
	void close_crafting();

	void craft(int recipe);
	void rebuild_crafting_menu();
	bool can_craft_recipe(int recipe);
	void refresh_crafting_view();

	bool  inventory_scrollbar_dragging = false;
	float inventory_scrollbar_drag_offset = 0.f;

	// one slot in the players inventory
	struct InventorySlot
	{
		ItemType type;
		int count;
	};

	InventorySlot *find_slot(ItemType type);

	// Ring hotbar stuff, for now on world system but can be moved to inventory component once made
	struct RingState
	{
		bool open = false;
		int hovered = NO_ITEM_EQUIPPED;
		int held = NO_ITEM_EQUIPPED;
		// which inventory slot sits in each ring item position (NO_ITEM_EQUIPPED = empty)
		std::array<int, RING_ITEM_SLOTS> loadout = {0, 1, 2, 3, 4, 5, 6, 7};
		// slots 0-3 seeds, 4-9 potions, 10-13 torches, 14+ decorations
		std::vector<InventorySlot> slots = {
			{ItemType::SEED_1, 0},
			{ItemType::SEED_2, 0},
			{ItemType::SEED_3, 0},
			{ItemType::SEED_4, 0},
			{ItemType::POTION_1, 2},
			{ItemType::POTION_2, 2},
			{ItemType::POTION_3, 2},
			{ItemType::POTION_4, 2},
			{ItemType::POTION_5, 0},
			{ItemType::POTION_6, 0},
			{ItemType::TORCH_FIRE, 0},
			{ItemType::TORCH_ICE, 0},
			{ItemType::TORCH_WATER, 0},
			{ItemType::TORCH_LIGHTNING, 0},
			{ItemType::FENCE, 0},
			{ItemType::WOOD_PATH, 0},
			{ItemType::BED, 0},
			{ItemType::STONE_POT, 0},
			{ItemType::CHRISTMAS_TREE, 0},
			{ItemType::WOOD_BENCH, 0},
			{ItemType::PICNIC_BASKET, 0},
			{ItemType::PICNIC_BLANKET, 0},
			{ItemType::STONE_BENCH, 0},
			{ItemType::PRAYER_STATUE, 0},
			{ItemType::POND, 0},
			{ItemType::BIRDHOUSE, 0},
			{ItemType::FLOATING_CRYSTAL, 0},
			{ItemType::FROG_STATUE, 0},
			{ItemType::ORB_MAN_STATUE, 0},
			{ItemType::FENCE_GATE, 0},
			{ItemType::BANNER_CROW, 0},
			{ItemType::BANNER_CRYSTAL, 0},
			{ItemType::BANNER_HEART, 0},
			{ItemType::BANNER_MUSHROOM, 0},
			{ItemType::BANNER_SPACE, 0},
			{ItemType::BANNER_SQUID, 0},
			{ItemType::CRYSTAL_BALL, 0},
			{ItemType::CRYSTAL_SHELF, 0},
			{ItemType::RUNE_STONE, 0},
			{ItemType::THRONE, 0},
			{ItemType::WELL, 0},
			{ItemType::SILVER_FIRE_TROPHY, 0},
			{ItemType::SILVER_ICE_TROPHY, 0},
			{ItemType::SILVER_LIGHTNING_TROPHY, 0},
			{ItemType::SILVER_WATER_TROPHY, 0},
			{ItemType::GOLD_FIRE_TROPHY, 0},
			{ItemType::GOLD_ICE_TROPHY, 0},
			{ItemType::GOLD_LIGHTNING_TROPHY, 0},
			{ItemType::GOLD_WATER_TROPHY, 0},
			{ItemType::FINAL_TROPHY, 0}};
	} ring;
	std::array<int, MATERIAL_TYPE_COUNT> material_counts = {};
	vec2 last_mouse_pos = {0.f, 0.f};
	vec2 last_player_pos = {0.f, 0.f};

	void open_ring();
	// more ring stuff
	void sync_ring_hud();
	void open_inventory();
	void close_inventory();
	int ring_position_of(int item) const;
	void refresh_inventory_view();
	void add_selected_to_ring();
	void remove_selected_from_ring();
	void build_ring_hud();
	void clear_ring_hud();
	int get_hud_slot(vec2 mouse_screen);
	void equip_slot(int index);
	// what loadout the ring HUD was last built with, so it rebuilds when it changes
	std::array<int, RING_ITEM_SLOTS> built_loadout = {};

	int inventory_key() const { return GLFW_KEY_E; }

	bool hud_hotbar = false;
	vec2 hud_center() const;
	vec2 hud_icon_size() const;
	vec2 hud_cell_size() const; // paper cell behind each icon
	void unequip_if_empty();     // empty the hands when the held item's count hits 0
	void wake_ring_hud() { ring_awake_ms = RING_HUD_AWAKE_TIME_MS; } // brighten the ring after the player uses it
	void update_ring_hud_dim(float elapsed_ms);
	float ring_awake_ms = 0.f; // counts down; the ring is bright while this is above 0
	float ring_dim = 1.f;      // 0 = bright, 1 = fully greyed out
	vec2 hud_slot_offset(int i) const;

	void use_held_item();
	bool holding_usable(bool want_seed);
	void empty_hands();
	void update_torches();
	void close_ring();
	int get_ring_sector(vec2 mouse);
	int get_facing_direction(vec2 mouse);

	/* AI */
	AISystem *ai_system = nullptr;

	/* Save and Load */
	std::string run_id;

	GameSaveData capture_game_state();
	std::string SAVE_PATH = std::string(PROJECT_SOURCE_DIR) + "saves/save_game.json";
	std::string SCORE_PATH = std::string(PROJECT_SOURCE_DIR) + "saves/save_score.json";

	bool load_game(const std::filesystem::path &path, std::string &error);
	bool restore_game_state(WorldSetupMode mode, const GameSaveData &data, std::string &error);

	GameSaveData make_initial_game_state();

	int save_dialog_pressed = -1;

	void open_save_dialog(SaveDialogState state);
	void close_save_dialog();
	void save_game_from_menu(bool return_home_on_success = false);
	void handle_save_dialog_button(int index);

	// Weekly Crow schedule
	static constexpr int WEEKLY_CROW_INTERVAL_DAYS = 7;
	bool crow_intro_mail_pending = false;

	int next_weekly_crow_day = -1;
	// void reset_weekly_crow_schedule();

	bool first_visit = false;
	bool robbed = false;

	std::optional<int> pending_weekly_crow_day;
	void queue_weekly_crow_visit_if_due();

	std::optional<int> active_weekly_crow_day;
	void dispatch_crow_visits(float elapsed_ms);

	void complete_weekly_crow_visit();

	int weekly_crow_retry_day = 0;
	std::optional<int> last_completed_weekly_crow_day;

	bool crow_intro_completed = false;
	bool active_crow_intro = false;

	bool prepare_weekly_crow_evaluation(int scheduled_day);

	// range ring
	void draw_range_ring(int range_tiles, vec2 origin);
	int drawn_ring_range = -1; // current range. -1 = no dots

	// Sound Effects:
	// crow voice:
	std::vector<Mix_Chunk *> crow_short_sounds;
	std::vector<Mix_Chunk *> crow_end_sounds;
	Mix_Chunk *crow_steal_sound = nullptr;
	Mix_Chunk *shake_sound = nullptr;
	Mix_Chunk *rating_announcement_sound = nullptr; // plays before the crow brings the letter
	float letter_announce_ms = -1.f;				// timer before crow visit start
	int number_sounds_to_play = 0;
	float crow_sound_timer_ms = 0.f;
	void play_crow_voice(float elapsed_ms, const std::string &line);

	// Slime shoo sounds:
	std::vector<Mix_Chunk *> slime_shoo_sounds;
	std::vector<Mix_Chunk *> drainer_shoo_sounds;

	// Letter:
	Mix_Chunk *letter_fall_sound = nullptr;

	Mix_Chunk *rain_sound = nullptr;
	Mix_Chunk *wind_sound = nullptr;
	Mix_Chunk *heatwave_sound = nullptr;
	Mix_Chunk *snow_sound = nullptr;
	Mix_Chunk *weather_sound_playing = nullptr; // which loop is on right now
	void update_weather_sound();

	// UI / world sounds:
	std::vector<Mix_Chunk *> ring_select_sounds; // one per ring key, low to high
	Mix_Chunk *lock_denied_sound = nullptr;
	Mix_Chunk *morning_chime_sound = nullptr;
	Mix_Chunk *dusk_chime_sound = nullptr;
	Mix_Chunk *torch_light_sound = nullptr;
	Mix_Chunk *plant_seed_sound = nullptr;

	// Potion sounds:
	Mix_Chunk *bomb_sound = nullptr;
	std::vector<Mix_Chunk *> potion_splash_sounds;
	std::vector<Mix_Chunk *> throw_sounds;
	void play_throw_sound();

	// AI sounds:
	Mix_Chunk *slime_scream_sound = nullptr;
	std::vector<Mix_Chunk *> slime_chew_sounds;
	std::vector<Mix_Chunk *> drainer_slurp_sounds;
	void play_slime_eating_sound(float elapsed_ms);

	// crafting sounds:
	Mix_Chunk *crafting_success_sound = nullptr;
	Mix_Chunk *crafting_fail_sound = nullptr;

	// UI sounds:
	Mix_Chunk *ui_click_sound = nullptr;
	void play_ui_click();
	Mix_Chunk *menu_open_sound = nullptr;
	Mix_Chunk *menu_close_sound = nullptr;
	Mix_Chunk *inventory_open_sound = nullptr;
	Mix_Chunk *inventory_close_sound = nullptr;

	// collect sounds:
	std::vector<Mix_Chunk *> item_pickup_sounds;
	void play_item_pickup_sound();

	// Building sounds:
	std::vector<Mix_Chunk *> build_sounds;
	void play_build_sound();

	// Footstep sounds:
	Mix_Chunk *step_low_sound = nullptr;
	Mix_Chunk *step_high_sound = nullptr;
	int last_walk_frame = -1; // walk frame we last checked, -1 = not walking
	void play_step_sound(bool low);

	// Sound channels:
	const int CROW_CHANNEL = 0;
	const int CROW_VOICE_VOLUME = 50;
	// channel 1 is CUTSCENE_SFX_CHANNEL
	const int INTRO_LEAD_IN_CHANNEL = 2;
	const int INTRO_FIRST_CHANNEL = 3;

	Mix_Chunk *crow_caw_sound = nullptr;

	std::vector<Mix_Chunk *> intro_layers;
	std::vector<float> intro_layer_volumes; // volume per layer
	int intro_layers_on = 0;				// layers we can hear
	bool intro_music_playing = false;
	void start_intro_music();
	void set_intro_layers(int count);
	void update_intro_music(float elapsed_ms);
	void stop_intro_music();

	Mix_Chunk *intro_lead_in = nullptr;
	bool intro_layers_started = false; // true when intro stops
	void start_intro_layers();

	float music_duck = 1.f;
	void update_music_duck(float elapsed_ms);

	std::optional<Entity> altar;
	vec2 altar_pos = {0.f, 0.f};
	const float ALTAR_RADIUS = 3.f * ground_tile_size;

	std::vector<Entity> altar_parts; // the 4 small element altars
	void play_tutorial_finale();
	void begin_world_reveal();

	void cleanup_tutorial();
	const int WEATHER_CHANNEL = 6;

	const int WEATHER_SOUND_FADE_MS = 2000;
	void spawn_starting_enemies();

	void start_new_game()
	{
		world_mode = WorldMode::GAME;
		stop_cutscene();
		restart_game(); // same fresh world a normal new game gets
		world_mode = WorldMode::TUTORIAL;
		flags.fill(false);
		initialize_inventory(); // TUTORIAL mode = empty pockets
		start_tutorial();
	}

	std::vector<Entity> rune_strips;
	Entity spawn_rune_strip(vec2 from, vec2 to, Element element);
	std::vector<Entity> stolen_seeds;

	Entity wind_landing(vec2 &wind_offset);

	static const int CURSOR_FRAMES = 3;
	GLFWcursor *cursors[CURSOR_FRAMES] = {};
	void load_cursors();

	struct HiddenSpawn
	{
		vec2 position;
		std::function<Entity()> create; // makes it again, returns the new entity
	};
	std::vector<HiddenSpawn> hidden_spawns;
	void hide_tutorial_area();
	void reveal_tutorial_area(float fade_ms);

	void set_fullscreen(bool on);
	vec2 to_game_coords(vec2 window_pos) const; // mouse in window pixels -> game pixels
	int windowed_x = 100, windowed_y = 100; 

	std::array<Mix_Chunk *, 4> fog_in_sounds = {}; // crystal, underwater, space, fairy (tour order)
	Mix_Chunk *fog_clear_sound = nullptr;
};
