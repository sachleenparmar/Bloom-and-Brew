// Header
#include "world_system.hpp"
#include "world_init.hpp"
#include "cutscene_scripts.hpp"

// stlib
#include <algorithm>
#include <cassert>
#include <cmath>
#include <sstream>
#include <map>

#include "physics_system.hpp"
#include "day_night_system.hpp"
#include <iostream>

#include "ui_layout.hpp"
#include <filesystem>
#include <system_error>

#include "ai_system.hpp"

// moved max rain to common
const float RING_RADIUS = 140.f;
const float RING_DEADZONE = 20.f;
const vec2 RING_OFFSET = {0.f, 0.f};
const vec2 RING_ICON_SIZE = {36.f, 42.f};
const int MAX_PIPS = 10;
const int POTION_PREVIEW_DOT_COUNT = 15;
const int MAX_THROW_RANGE_TILES = 3;
const int MAX_OBSTACLE_PLACEMENT_RANGE_TILES = 3;
const int MAX_SEED_PLACEMENT_RANGE_TILES = 2;
const int MAX_PLANT_EATERS = 6;
const int MAX_PLANT_DRAINERS = 6;
const int MAX_OBSTACLE_CREATORS = 5;
const int FLOWERS_PER_DIFFICULTY_STEP = 5;
const float RAIN_SKID_DISTANCE_TILES = 1.f; // how far the player slides after stopping while it rains
// Thrown potions land this many tiles downwind of the aim, picked at random per throw.
// The splash also covers the 4 tiles around where it lands, so a 1-tile push would still
// hit the aimed tile: 1.6-2.9 lands 2 tiles away most of the time and 3 tiles sometimes.
const float WIND_POTION_DRIFT_MIN_TILES = 1.6f;
const float WIND_POTION_DRIFT_MAX_TILES = 2.9f;
const float WIND_WALK_EFFECT = 0.35f; // walking with the wind: +35% speed, against it: -35%
const vec2 ALTAR_SIZE = vec2(13, 13) * ground_tile_size;
const float MUSIC_VOLUME = 0.13f; // background music volume

// always-visible ring in the bottom right corner (screen pixels, y goes down)
// raised a bit so it stays clear of the tutorial goal bar along the bottom
const float RING_HUD_RADIUS = 100.f;
const vec2 RING_HUD_CENTER = {window_width_px - RING_HUD_RADIUS - 50.f, window_height_px - RING_HUD_RADIUS - 160.f};
const vec2 RING_HUD_ICON_SIZE = {30.f, 35.f};

// what each item looks like (placeholder textures, tinted to tell them apart)
struct ItemDef
{
	const char *name;
	TEXTURE_ASSET_ID texture;
	vec3 tint;
};

static ItemDef get_item_def(ItemType type)
{
	switch (type)
	{
	case ItemType::SEED_1:
		return {"Seed 1", TEXTURE_ASSET_ID::SEED_BAG_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::SEED_2:
		return {"Seed 2", TEXTURE_ASSET_ID::SEED_BAG_RED, {1.f, 1.f, 1.f}};
	case ItemType::SEED_3:
		return {"Seed 3", TEXTURE_ASSET_ID::SEED_BAG_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::SEED_4:
		return {"Seed 4", TEXTURE_ASSET_ID::SEED_BAG_WHITE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_1:
		return {"Potion 1", TEXTURE_ASSET_ID::POTION_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_2:
		return {"Potion 2", TEXTURE_ASSET_ID::POTION_RED, {1.f, 1.f, 1.f}};
	case ItemType::POTION_3:
		return {"Potion 3", TEXTURE_ASSET_ID::POTION_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::POTION_4:
		return {"Potion 4", TEXTURE_ASSET_ID::POTION_WHITE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_5:
		return {"Potion 5", TEXTURE_ASSET_ID::POTION_BLACK, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_FIRE:
		return {"Fire Torch", TEXTURE_ASSET_ID::TORCH_RED, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_ICE:
		return {"Ice Torch", TEXTURE_ASSET_ID::TORCH_WHITE, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_WATER:
		return {"Water Torch", TEXTURE_ASSET_ID::TORCH_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::TORCH_LIGHTNING:
		return {"Lightning Torch", TEXTURE_ASSET_ID::TORCH_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::FENCE:
		return {"Fence", TEXTURE_ASSET_ID::WOOD_FENCE, {1.f, 1.f, 1.f}};
	case ItemType::WOOD_PATH:
		return {"Wood Path", TEXTURE_ASSET_ID::WOOD_PATH, {1.f, 1.f, 1.f}};
	}
	return {"Unknown", TEXTURE_ASSET_ID::SEED_BAG_BLUE, {1.f, 1.f, 1.f}};
}

static ItemType item_type_for_decoration(DecorationType type)
{
	switch (type)
	{
	case DecorationType::FENCE:
		return ItemType::FENCE;
	case DecorationType::WOOD_PATH:
		return ItemType::WOOD_PATH;
	}
}

static ivec2 decorationFrameForConnections(std::uint8_t connections)
{
	const bool north = (connections & Fence::NORTH) != 0;
	const bool east = (connections & Fence::EAST) != 0;
	const bool south = (connections & Fence::SOUTH) != 0;
	const bool west = (connections & Fence::WEST) != 0;

	const int row = north ? (south ? 1 : 2) : (south ? 0 : 3);
	const int column = west ? (east ? 2 : 3) : (east ? 1 : 0);
	return {column, row};
}

static ivec2 pathFrameForConnections(std::uint8_t connections)
{
	const std::uint8_t north_east =
		static_cast<std::uint8_t>(DecoPath::NORTH | DecoPath::EAST);
	const std::uint8_t east_south =
		static_cast<std::uint8_t>(DecoPath::EAST | DecoPath::SOUTH);
	const std::uint8_t south_west =
		static_cast<std::uint8_t>(DecoPath::SOUTH | DecoPath::WEST);
	const std::uint8_t west_north =
		static_cast<std::uint8_t>(DecoPath::WEST | DecoPath::NORTH);

	switch (connections)
	{
	case DecoPath::NORTH:
		return {0, 2};
	case DecoPath::EAST:
		return {1, 3};
	case DecoPath::SOUTH:
		return {0, 0};
	case DecoPath::WEST:
		return {3, 3};
	case DecoPath::NORTH | DecoPath::SOUTH:
		return {0, 1};
	case DecoPath::EAST | DecoPath::WEST:
		return {2, 3};
	default:
		break;
	}

	if (connections == north_east)
		return {1, 2};
	if (connections == east_south)
		return {1, 1};
	if (connections == south_west)
		return {2, 1};
	if (connections == west_north)
		return {2, 2};

	return {0, 1};
}

static std::uint8_t limitPathConnections(std::uint8_t connections)
{
	const std::uint8_t horizontal =
		static_cast<std::uint8_t>(DecoPath::EAST | DecoPath::WEST);
	const std::uint8_t vertical =
		static_cast<std::uint8_t>(DecoPath::NORTH | DecoPath::SOUTH);
	// Prefer a straight run at junctions; horizontal wins four-way ties.
	if ((connections & horizontal) == horizontal)
		return horizontal;
	if ((connections & vertical) == vertical)
		return vertical;

	return connections;
}

static bool is_torch_item(ItemType type)
{
	return type >= ItemType::TORCH_FIRE && type <= ItemType::TORCH_LIGHTNING;
}

static Element get_torch_element(ItemType type)
{
	switch (type)
	{
	case ItemType::TORCH_FIRE:
		return Element::FIRE;
	case ItemType::TORCH_ICE:
		return Element::ICE;
	case ItemType::TORCH_WATER:
		return Element::WATER;
	case ItemType::TORCH_LIGHTNING:
		return Element::LIGHTNING;
	default:
		return Element::NEUTRAL;
	}
}

static Element get_seed_element(ItemType type)
{
	switch (type)
	{
	case ItemType::SEED_1:
		return Element::WATER; // blue
	case ItemType::SEED_2:
		return Element::FIRE; // red
	case ItemType::SEED_3:
		return Element::LIGHTNING; // yellow
	case ItemType::SEED_4:
		return Element::ICE; // white
	default:
		return Element::NEUTRAL;
	}
}

static bool is_potion_item(ItemType type)
{
	return type >= ItemType::POTION_1 && type <= ItemType::POTION_5;
}

static std::string crafting_item_description(TEXTURE_ASSET_ID texture)
{
	switch (texture)
	{
	case TEXTURE_ASSET_ID::POTION_BLUE:
		return "Water potion: Converts the ground to water, which water plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_RED:
		return "Fire Potion: Turns the ground to fire, which fire plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_YELLOW:
		return "Lightning Potion: Turns the ground to lightning, which lightning plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_WHITE:
		return "Ice Potion: Turns the ground to ice, which ice plants absorb to grow.";
	case TEXTURE_ASSET_ID::POTION_GREEN:
		return "Repellant Potion: Coats the ground so enemies can't walk on or through it.";
	case TEXTURE_ASSET_ID::POTION_BLACK:
		return "Clearing 'Potion': Destroys rocks, branches, and mushrooms in an area, leaving behind materials to collect.";
	case TEXTURE_ASSET_ID::TORCH_RED:
		return "Fire torch: A decorative torch that burns a firey red.";
	case TEXTURE_ASSET_ID::TORCH_WHITE:
		return "Ice torch: A decorative torch that glows with a frosty light.";
	case TEXTURE_ASSET_ID::TORCH_BLUE:
		return "Water Torch: A decorative torch that burns a cool blue.";
	case TEXTURE_ASSET_ID::TORCH_YELLOW:
		return "Lightning torch: A decorative torch that glows with sparks of electricity.";
	case TEXTURE_ASSET_ID::WOOD_FENCE:
		return "Fence: A solid, wood fence guaranteed to keep out pests.";
	case TEXTURE_ASSET_ID::WOOD_PATH:
		return "Wood Path: A simple wood path to mark your routes.";
	default:
		return {};
	}
}

static std::pair<Entity, Entity> create_torch(RenderSystem *renderer, vec2 position, Element element, bool follows_player)
{
	TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::TORCH_RED;

	switch (element)
	{
	case Element::FIRE:
		texture = TEXTURE_ASSET_ID::TORCH_RED;
		break;
	case Element::ICE:
		texture = TEXTURE_ASSET_ID::TORCH_WHITE;
		break;
	case Element::WATER:
		texture = TEXTURE_ASSET_ID::TORCH_BLUE;
		break;
	case Element::LIGHTNING:
		texture = TEXTURE_ASSET_ID::TORCH_YELLOW;
		break;
	default:
		break;
	}
	const RENDER_LAYER visual_layer = RENDER_LAYER::WORLD;
	vec2 torch_position = position + (follows_player ? vec2(20.f, -8.f) : vec2(0.f));
	Entity torch = createSprite(renderer, torch_position, {24.f, 34.f}, texture, visual_layer);

	Animation &anim = registry.animations.emplace(torch);
	anim.columns = 1;
	anim.rows = 8;

	anim.segments.push_back({{0, 1, 2, 3, 4, 5, 6, 7},
							 100.f,
							 true});
	anim.play = true;

	Entity glow = createSprite(renderer, torch_position,
							   {420.f, 420.f},
							   TEXTURE_ASSET_ID::GRASS,
							   RENDER_LAYER::LIGHT);

	registry.renderRequests.get(glow).used_effect = EFFECT_ASSET_ID::TORCH;

	registry.torches.emplace(torch, Torch{element, !follows_player}); // can change
	registry.torches.emplace(glow, Torch{element, !follows_player});
	return {torch, glow};
}

// a small white square that follows the player (ring outline and counter pips)
static void spawn_ring_dot(vec2 center, vec2 offset, float size)
{
	Entity dot = Entity();
	Motion &m = registry.motions.emplace(dot);
	m.position = center + offset;
	m.scale = {size, size};
	registry.colors.insert(dot, {1.f, 1.f, 1.f});
	registry.renderRequests.insert(dot, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
										 EFFECT_ASSET_ID::EGG,
										 GEOMETRY_BUFFER_ID::RAIN_DROP,
										 RENDER_LAYER::OVERLAY});
	registry.ringDots.emplace(dot, RingDot{offset});
}

// create the world
WorldSystem::WorldSystem()
{
}

WorldSystem::~WorldSystem()
{
	// destroy music components
	if (background_music != nullptr)
		Mix_FreeMusic(background_music);

	if (salmon_dead_sound != nullptr)
		Mix_FreeChunk(salmon_dead_sound);
	if (salmon_eat_sound != nullptr)
		Mix_FreeChunk(salmon_eat_sound);
	for (Mix_Chunk *chunk : crow_short_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : crow_end_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (crow_caw_sound != nullptr)
		Mix_FreeChunk(crow_caw_sound);
	for (Mix_Chunk *chunk : item_pickup_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : intro_layers)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (intro_lead_in != nullptr)
		Mix_FreeChunk(intro_lead_in);
	if (rain_sound != nullptr)
		Mix_FreeChunk(rain_sound);
	if (wind_sound != nullptr)
		Mix_FreeChunk(wind_sound);
	if (slime_scream_sound != nullptr)
		Mix_FreeChunk(slime_scream_sound);
	for (Mix_Chunk *chunk : build_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	if (bomb_sound != nullptr)
		Mix_FreeChunk(bomb_sound);
	for (Mix_Chunk *chunk : slime_chew_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);
	for (Mix_Chunk *chunk : drainer_slurp_sounds)
		if (chunk != nullptr)
			Mix_FreeChunk(chunk);

	Mix_CloseAudio();

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
}

// Debugging
namespace
{
	void glfw_err_cb(int error, const char *desc)
	{
		fprintf(stderr, "%d: %s", error, desc);
	}
}

// World initialization
// Note, this has a lot of OpenGL specific things, could be moved to the renderer
GLFWwindow *WorldSystem::create_window()
{
	///////////////////////////////////////
	// Initialize GLFW
	glfwSetErrorCallback(glfw_err_cb);
	if (!glfwInit())
	{
		fprintf(stderr, "Failed to initialize GLFW");
		return nullptr;
	}

	//-------------------------------------------------------------------------
	// If you are on Linux or Windows, you can change these 2 numbers to 4 and 3 and
	// enable the glDebugMessageCallback to have OpenGL catch your mistakes for you.
	// GLFW / OGL Initialization
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	glfwWindowHint(GLFW_RESIZABLE, 0);

	// Create the main window (for rendering, keyboard, and mouse input)
	window = glfwCreateWindow(window_width_px, window_height_px, "Bloom & Brew", nullptr, nullptr);
	if (window == nullptr)
	{
		fprintf(stderr, "Failed to glfwCreateWindow");
		return nullptr;
	}

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow *wnd, int _0, int _1, int _2, int _3)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
	auto cursor_pos_redirect = [](GLFWwindow *wnd, double _0, double _1)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_mouse_move({_0, _1}); };
	auto mouse_button_redirect = [](GLFWwindow *wnd, int _0, int _1, int _2)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_mouse_button(_0, _1, _2); };
	auto scroll_redirect = [](GLFWwindow *wnd, double _0, double _1)
	{ ((WorldSystem *)glfwGetWindowUserPointer(wnd))->on_scroll(_0, _1); };
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_redirect);
	glfwSetScrollCallback(window, scroll_redirect);

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0)
	{
		fprintf(stderr, "Failed to initialize SDL Audio");
		return nullptr;
	}
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1)
	{
		fprintf(stderr, "Failed to open audio device");
		return nullptr;
	}

	background_music = Mix_LoadMUS(audio_path("music.wav").c_str());
	salmon_dead_sound = Mix_LoadWAV(audio_path("death_sound.wav").c_str());
	salmon_eat_sound = Mix_LoadWAV(audio_path("eat_sound.wav").c_str());
	rain_sound = Mix_LoadWAV(audio_path("rain_sound.wav").c_str());
	wind_sound = Mix_LoadWAV(audio_path("wind_sound.wav").c_str());
	slime_scream_sound = Mix_LoadWAV(audio_path("slime_scream.wav").c_str());

	if (background_music == nullptr || salmon_dead_sound == nullptr || salmon_eat_sound == nullptr ||
		rain_sound == nullptr || wind_sound == nullptr || slime_scream_sound == nullptr)
	{
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n %s\n %s\n %s\n make sure the data directory is present",
				audio_path("music.wav").c_str(),
				audio_path("death_sound.wav").c_str(),
				audio_path("eat_sound.wav").c_str(),
				audio_path("rain_sound.wav").c_str(),
				audio_path("wind_sound.wav").c_str(),
				audio_path("slime_scream.wav").c_str());
		return nullptr;
	}

	const int INTRO_LAYER_COUNT = 3;
	Mix_AllocateChannels(16);									  // default is only 8 lol
	Mix_ReserveChannels(INTRO_FIRST_CHANNEL + INTRO_LAYER_COUNT); // crow, cutscene sfx, then the layers
	Mix_Volume(CROW_CHANNEL, CROW_VOICE_VOLUME);
	rain_sound = Mix_LoadWAV(audio_path("rain_sound.wav").c_str());
	if (rain_sound == nullptr)
		fprintf(stderr, "Failed to load rain sound: %s\n", Mix_GetError());

	wind_sound = Mix_LoadWAV(audio_path("wind_sound.wav").c_str());
	if (wind_sound == nullptr)
		fprintf(stderr, "Failed to load wind sound: %s\n", Mix_GetError());

	// const std::string CROW_VOICE = "Birdy";
	const std::string CROW_VOICE = "Chicky";
	for (int i = 1; i <= 40; i++)
	{
		std::string num = std::to_string(i);
		crow_short_sounds.push_back(Mix_LoadWAV(audio_path("crow/Dialogue_" + CROW_VOICE + "_Short_" + num + ".wav").c_str()));
		if (i <= 10)
			crow_end_sounds.push_back(Mix_LoadWAV(audio_path("crow/Dialogue_" + CROW_VOICE + "_End_" + num + ".wav").c_str()));
	}

	for (Mix_Chunk *chunk : crow_short_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a crow voice sound: %s\n", Mix_GetError());
	for (Mix_Chunk *chunk : crow_end_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a crow voice sound: %s\n", Mix_GetError());

	for (int i = 1; i <= 10; i++)
		item_pickup_sounds.push_back(Mix_LoadWAV(audio_path("pop/pop_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : item_pickup_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load an item pickup sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * 0.15);

	for (int i = 1; i <= 5; i++)
		build_sounds.push_back(Mix_LoadWAV(audio_path("building/build_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : build_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a build sound: %s\n", Mix_GetError());

	bomb_sound = Mix_LoadWAV(audio_path("bomb_explosion.wav").c_str());
	if (bomb_sound == nullptr)
		fprintf(stderr, "Failed to load bomb sound: %s\n", Mix_GetError());
	else
		Mix_VolumeChunk(bomb_sound, MIX_MAX_VOLUME * 0.5);

	for (int i = 1; i <= 6; i++)
		slime_chew_sounds.push_back(Mix_LoadWAV(audio_path("slime_chew/chew_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : slime_chew_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a slime chew sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * 0.20);

	for (int i = 1; i <= 4; i++)
		drainer_slurp_sounds.push_back(Mix_LoadWAV(audio_path("drainer_slurp/slurp_" + std::to_string(i) + ".wav").c_str()));
	for (Mix_Chunk *chunk : drainer_slurp_sounds)
		if (chunk == nullptr)
			fprintf(stderr, "Failed to load a drainer slurp sound: %s\n", Mix_GetError());
		else
			Mix_VolumeChunk(chunk, MIX_MAX_VOLUME * 0.3);

	Mix_VolumeChunk(slime_scream_sound, MIX_MAX_VOLUME * 0.6);

	crow_caw_sound = Mix_LoadWAV(audio_path("crow/caw.wav").c_str());
	if (crow_caw_sound == nullptr)
		fprintf(stderr, "Failed to load crow caw: %s\n", Mix_GetError());

	for (int i = 1; i <= INTRO_LAYER_COUNT; i++)
	{
		Mix_Chunk *layer = Mix_LoadWAV(audio_path("music/intro_layer_" + std::to_string(i) + ".wav").c_str());
		if (layer == nullptr)
			fprintf(stderr, "Failed to load intro layer %d: %s\n", i, Mix_GetError());
		intro_layers.push_back(layer); // keep nullptrs so layer numbers still match channels
		intro_layer_volumes.push_back(0.f);
	}

	intro_lead_in = Mix_LoadWAV(audio_path("music/intro_lead_in.wav").c_str());
	if (intro_lead_in == nullptr)
		fprintf(stderr, "Failed to load intro lead-in: %s\n", Mix_GetError());

	return window;
}

void WorldSystem::init(RenderSystem *renderer_arg, PotionSystem *potion_arg, PhysicsSystem *physics_arg,
					   DayNightSystem *day_night_arg, AISystem *ai_arg, ScoreSystem *score_arg, ParticleSystem *particle_arg)
{
	this->renderer = renderer_arg;
	cutscene.init(renderer_arg);
	this->potion_system = potion_arg;
	potion_system->bomb_sound = bomb_sound;
	this->physics_system = physics_arg;
	this->day_night_system = day_night_arg;
	this->ai_system = ai_arg;
	this->score_system = score_arg;
	this->particle_system = particle_arg;

	// Playing background music indefinitely
	Mix_VolumeMusic((int)(MIX_MAX_VOLUME * MUSIC_VOLUME));
	Mix_PlayMusic(background_music, -1);
	fprintf(stderr, "Loaded music\n");

	// Create the world only after Start New Game or a successful load
	setMenuOpen(true);
	renderer->home_open = true;
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update)
{
	/* USE FOR ENTITY COUNTS.
	static float log_timer_ms = 0.f;
	log_timer_ms += elapsed_ms_since_last_update;
	if (log_timer_ms > 5000.f) {
		log_timer_ms = 0.f;
		printf("[mem] entities=%zu renderRequests=%zu rain=%zu\n",
			registry.motions.entities.size(),
			registry.renderRequests.entities.size(),
			registry.rainDrops.size());
	}
	*/
	if (renderer->evaluation_letter_open) return true;

	cutscene.step(elapsed_ms_since_last_update);

	if (!renderer->evaluation_letter_open){
		bezier_system.update_bezier_animations(elapsed_ms_since_last_update);
		update_letter_delivery_state();
	}

	play_crow_voice(elapsed_ms_since_last_update, cutscene.current_text());
	play_rain_sound();
	play_wind_sound();
	play_slime_eating_sound(elapsed_ms_since_last_update);
	renderer->dialogue_text = cutscene.current_text();
	update_music_duck(elapsed_ms_since_last_update);
	update_intro_music(elapsed_ms_since_last_update);

	// Cutscene.step might open the letter
	if (renderer->evaluation_letter_open) return true;

	update_drips(elapsed_ms_since_last_update);

	renderer->dialogue_text = cutscene.current_text();

	// Queue mail
	queue_weekly_crow_visit_if_due();
	dispatch_crow_visits(); // Combine weather information queue to this function

	// // first weathers: crow explains (waits until nothing else is open)
	// if (world_mode == WorldMode::GAME && !cutscene.is_playing() && !crafting_open)
	// {
	// 	if (!has_flag(ProgressFlag::RAIN_TUTORIAL) && particle_system->is_raining())
	// 	{
	// 		set_flag(ProgressFlag::RAIN_TUTORIAL);
	// 		play_crow_visit(crow_lines(ProgressFlag::RAIN_TUTORIAL));

	// 	}else if (!has_flag(ProgressFlag::WIND_TUTORIAL) && particle_system->is_windy())
	// 	{
	// 		set_flag(ProgressFlag::WIND_TUTORIAL);
	// 		play_crow_visit(crow_lines(ProgressFlag::WIND_TUTORIAL));

	// 	}else if (!has_flag(ProgressFlag::WEATHER_3_TUTORIAL) && particle_system->is_sunny())
	// 	{
	// 		set_flag(ProgressFlag::WEATHER_3_TUTORIAL);
	// 		play_crow_visit(crow_lines(ProgressFlag::WEATHER_3_TUTORIAL));
	// 	}
		
	// }

	const glm::vec2 &world_mouse_pos = renderer->screenToWorld(mouse_pos);
	snap_to_soil_tile(world_mouse_pos);

	// if (world_mode == WorldMode::GAME && !results_open && !session_over && !cutscene.input_locked())
	// {
	// 	time_left_ms -= elapsed_ms_since_last_update;
	// 	if (time_left_ms <= 0.f)
	// 	{
	// 		time_left_ms = 0.f;
	// 		open_results();
	// 	}
	// }

	update_game_hud();

	// set velocity from keys currently held down
	if (registry.motions.has(player))
	{
		const float PLAYER_SPEED = 200.f;
		vec2 dir = {0.f, 0.f};
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
			dir.y -= 1.f;
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
			dir.y += 1.f;
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
			dir.x -= 1.f;
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
			dir.x += 1.f;

		vec2 move = (dir != vec2(0.f)) ? glm::normalize(dir) : dir;

		Motion &player_motion = registry.motions.get(player);
		is_skidding = false;

		if (crafting_open || cutscene.input_locked())
		{
			// can't move if crafting table is open
			player_motion.velocity = vec2(0.f);
		}
		else if (move != vec2(0.f))
		{
			// wind: faster walking with it, slower against it, no change walking across it
			const float wind_factor = 1.f + WIND_WALK_EFFECT * glm::dot(move, particle_system->get_wind_direction());
			player_motion.velocity = move * PLAYER_SPEED * wind_factor;
		}
		else if (particle_system->is_raining() && player_motion.velocity != vec2(0.f))
		{
			// wet ground: slow down evenly so a full-speed stop slides RAIN_SKID_DISTANCE_TILES
			const float skid_distance = RAIN_SKID_DISTANCE_TILES * ground_tile_size;
			const float skid_decel = (PLAYER_SPEED * PLAYER_SPEED) / (2.f * skid_distance); // px/s^2
			const float speed = glm::length(player_motion.velocity);
			const float new_speed = std::max(0.f, speed - skid_decel * elapsed_ms_since_last_update / 1000.f);

			player_motion.velocity = (new_speed > 0.f) ? player_motion.velocity / speed * new_speed : vec2(0.f);
			is_skidding = new_speed > 0.f;
		}
		else
		{
			player_motion.velocity = vec2(0.f);
		}

		// face walk directoin
		static const int DIR_TO_FACING[9] = {
			7, 0, 1,  // NW, N, NE
			6, -1, 2, // W, (none), E
			5, 4, 3	  // SW, S, SE
		};
		if (!is_aiming)
		{
			int f = DIR_TO_FACING[((int)dir.y + 1) * 3 + ((int)dir.x + 1)];
			if (f >= 0)
				registry.players.get(player).facing = f;
		}
	}

	for (Entity e : registry.animations.entities)
	{
		if (registry.players.has(e))
			continue;

		Motion &motion = registry.motions.get(e);
		Animation &anim = registry.animations.get(e);

		vec2 dir = motion.velocity;

		if (dir != vec2(0.f, 0.f))
		{
			float ax = abs(dir.x);
			float ay = abs(dir.y);
			bool horizontal = (anim.direction == 1 || anim.direction == 3);
			const float SWITCH = 1.25f; // only letting other axis switch direction if more than 25% dominant from current
			if (horizontal ? (ay > ax * SWITCH) : (ax > ay * SWITCH))
				horizontal = !horizontal;
			anim.direction = horizontal ? (dir.x > 0.f ? 1 : 3) : (dir.y > 0.f ? 2 : 0);
		}
	}

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
		registry.remove_all_components_of(registry.debugComponents.entities.back());

	draw_bezier_preview();

	// Draw collider outlines while T is held
	if (debugging.in_debug_mode)
	{
		const vec2 debug_cam = renderer->getCameraPosition();
		const vec2 debug_half_screen = vec2(window_width_px, window_height_px) / 2.f + vec2(200.f);
		// Mesh colliders: draw only outline edges (edges used by a single triangle), not the inner fan spokes
		for (Entity e : registry.collisionMeshes.entities)
		{
			const Motion &m = registry.motions.get(e);

			vec2 distance = abs(m.position - debug_cam); // same culling as draw
			vec2 half_size = abs(m.scale) / 2.f;
			if (distance.x > debug_half_screen.x + half_size.x || distance.y > debug_half_screen.y + half_size.y)
				continue;

			const CollisionMesh &cm = registry.collisionMeshes.get(e);
			std::map<std::pair<uint16_t, uint16_t>, int> edge_count;
			for (size_t i = 0; i + 2 < cm.indices.size(); i += 3)
				for (int k = 0; k < 3; k++)
				{
					uint16_t a = cm.indices[i + k], b = cm.indices[i + (k + 1) % 3];
					edge_count[{std::min(a, b), std::max(a, b)}]++;
				}
			for (auto &[edge, count] : edge_count)
			{
				if (count != 1)
					continue;
				glm::vec2 p0 = m.position + cm.vertices[edge.first] * m.scale;
				glm::vec2 p1 = m.position + cm.vertices[edge.second] * m.scale;
				glm::vec2 d = p1 - p0;
				Entity line = createLine((p0 + p1) / 2.f, {glm::length(d), 3.f});
				registry.motions.get(line).angle = atan2(d.y, d.x);
			}
		}

		for (Entity e : registry.colliders.entities)
		{
			if (registry.collisionMeshes.has(e))
				continue; // drawn as a mesh outline above
			const Motion &m = registry.motions.get(e);
			const Collider &c = registry.colliders.get(e);
			glm::vec2 ctr = m.position + c.offset;

			vec2 distance = abs(ctr - debug_cam); // culling
			vec2 half_size = c.size / 2.f;
			if (distance.x > debug_half_screen.x + half_size.x || distance.y > debug_half_screen.y + half_size.y)
				continue;

			float t = 3.f;													  // line thickness
			createLine(ctr + glm::vec2(0.f, -c.size.y / 2.f), {c.size.x, t}); // top
			createLine(ctr + glm::vec2(0.f, c.size.y / 2.f), {c.size.x, t});  // bottom
			createLine(ctr + glm::vec2(-c.size.x / 2.f, 0.f), {t, c.size.y}); // left
			createLine(ctr + glm::vec2(c.size.x / 2.f, 0.f), {t, c.size.y});  // right
		}
	}

	// Removing out of screen entities
	auto &motions_registry = registry.motions;

	// Remove entities that leave the screen on the left side
	// Iterate backwards to be able to remove without unterfering with the next object to visit
	// (the containers exchange the last element with the current)
	for (int i = (int)motions_registry.components.size() - 1; i >= 0; --i)
	{
		Motion &motion = motions_registry.components[i];
		if (motion.position.x + abs(motion.scale.x) < 0.f)
		{
			Entity e = motions_registry.entities[i];
			// don't remove the player or the crafting menu ui
			if (!registry.players.has(e) && !registry.craftingMenus.has(e))
				registry.remove_all_components_of(e);
		}
	}

	// Processing the Player state
	assert(registry.screenStates.components.size() <= 1);
	ScreenState &screen = registry.screenStates.components[0];

	float min_counter_ms = 3000.f;
	for (Entity entity : registry.deathTimers.entities)
	{
		// progress timer
		DeathTimer &counter = registry.deathTimers.get(entity);
		counter.counter_ms -= elapsed_ms_since_last_update;
		if (counter.counter_ms < min_counter_ms)
		{
			min_counter_ms = counter.counter_ms;
		}

		// restart the game once the death timer expired
		if (counter.counter_ms < 0)
		{
			registry.deathTimers.remove(entity);
			screen.darken_screen_factor = 0;
			restart_game();
			return true;
		}
	}

	// int flower_before = registry.flowers.entities.size();

	return true;
}

void WorldSystem::post_physics_step(float elapsed_ms_since_last_update)
{
	// keep the player inside the fog circle
	if (renderer->fog_wall_locked && registry.motions.has(player))
	{
		Motion &pm = registry.motions.get(player);
		const float wall_radius = renderer->fog_radius - 0.1f * ground_tile_size;
		const vec2 from_centre = pm.position - renderer->fog_centre;
		const float dist = glm::length(from_centre);
		if (dist > wall_radius)
			pm.position = renderer->fog_centre + from_centre / dist * wall_radius;
	}

	if (altar && registry.motions.has(player)) // same but reverse for altar
	{
		Motion &pm = registry.motions.get(player);
		const vec2 from_altar = pm.position - altar_pos;
		const float dist = glm::length(from_altar);
		if (dist < ALTAR_RADIUS && dist > 0.001f)
			pm.position = altar_pos + from_altar / dist * ALTAR_RADIUS;
	}

	/* M1: Held object follows player */
	update_Holding_Object_Position();
	update_occlusion_fade(elapsed_ms_since_last_update);
	update_torches();
	collectSeed(elapsed_ms_since_last_update);
	collectMaterial(elapsed_ms_since_last_update);
	renderer->material_counts = material_counts;

	update_day_night(elapsed_ms_since_last_update);

	Entity target;
	bool has_target = find_click_target(target);

	for (Entity e : registry.pulses.entities)
	{
		Pulse &p = registry.pulses.get(e);
		Motion &m = registry.motions.get(e);

		if (has_target && e == target)
			p.active = true;

		if (p.active)
		{
			p.counter_ms += elapsed_ms_since_last_update;
			if (p.counter_ms >= p.duration_ms)
			{
				p.counter_ms = 0;
			}
			float half = p.duration_ms / 2;
			float t = (p.counter_ms < half) ? p.counter_ms / half : (p.duration_ms - p.counter_ms) / half;
			m.scale = p.default_scale * mix(1.f, 1.f + p.intensity, t);
		}
		else
		{
			p.counter_ms = 0.f;
			m.scale = p.default_scale;
		}
		p.active = false;
	}

	/* Put Down Previews Update */
	bool show_preview = is_holding_object && is_in_garden &&
						(registry.objects.has(held_object) ||
						 (registry.seeds.has(held_object) && holding_usable(true)));
	show_preview = show_preview || (held_torch.has_value() && is_in_garden);

	// If mouse is on the feedable creature, disable planting preview
	if (show_preview && registry.seeds.has(held_object))
	{
		Entity feed_target;

		if (findFeedTarget(feed_target))
		{
			show_preview = false;
		}
	}

	// Range preview: ring around the player showinig how far they can reach
	{
		const Motion &player_motion = registry.motions.get(player);
		vec2 range_origin = player_motion.position;
		// same feet pos as calcualting seed placement
		vec2 player_feet_pos = player_motion.position + vec2(0.f, glm::abs(player_motion.scale.y) / 2.f);

		int range_tiles = -1;

		if (show_preview)
		{
			range_tiles = registry.seeds.has(held_object) ? MAX_SEED_PLACEMENT_RANGE_TILES : MAX_OBSTACLE_PLACEMENT_RANGE_TILES;
			range_origin = player_feet_pos;
		}
		else if (is_in_garden && is_holding_object && registry.potions.has(held_object))
		{
			range_tiles = MAX_THROW_RANGE_TILES;
			range_origin = player_feet_pos;
		}
		else if (is_in_garden && getSelectedDecorationType().has_value())
		{
			range_tiles = MAX_OBSTACLE_PLACEMENT_RANGE_TILES;
			range_origin = player_feet_pos;
		}

		draw_range_ring(range_tiles, range_origin);
	}

	if (ring.open)
	{
		vec2 player_pos = registry.motions.get(player).position + RING_OFFSET;
		ring.hovered = get_ring_sector(last_mouse_pos);

		for (Entity dot : registry.ringDots.entities)
			registry.motions.get(dot).position = player_pos + registry.ringDots.get(dot).offset;

		for (Entity e : registry.radialSlots.entities)
		{
			RadialSlot &slot = registry.radialSlots.get(e);
			Motion &m = registry.motions.get(e);
			m.position = player_pos + slot.offset;
			m.scale = (slot.index == ring.hovered) ? RING_ICON_SIZE * 1.35f : RING_ICON_SIZE;
			Pulse &p = registry.pulses.get(e);
			bool is_hovered = (slot.index == ring.hovered);
			p.default_scale = is_hovered ? RING_ICON_SIZE * 1.2f : RING_ICON_SIZE;
			p.active = is_hovered;
		}
	}

	sync_ring_hud();

	if (show_preview)
	{
		bool can_place = false;
		vec2 position = mouse_aiming_pos;

		if (registry.objects.has(held_object))
		{
			calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
			can_place = canPlaceObstacle(
				position,
				registry.colliders.get(held_object).size,
				held_object);
		}

		if (registry.seeds.has(held_object))
		{
			calculatePlacementPosition(position, MAX_SEED_PLACEMENT_RANGE_TILES);
			can_place = canPlantAt(position);
		}
		else if (held_torch.has_value())
		{
			calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
			can_place = has_valid_throwing_target && canPlaceTorch(position);
		}

		// Create if there's no preview
		if (!placement_preview.has_value())
		{
			const Entity preview_source = held_torch.has_value() ? held_torch.value() : held_object;
			placement_preview = createPreviewEntity(preview_source, position);
		}

		Entity preview = placement_preview.value();

		// If preview entity already exist, update the values only
		registry.motions.get(preview).position = position;
		registry.previewPlacement.get(preview).can_place = can_place;

		if (held_torch.has_value())
		{
			if (!registry.animations.has(preview))
				registry.animations.emplace(preview);
			Animation &preview_animation = registry.animations.get(preview);
			preview_animation.columns = 1;
			preview_animation.rows = 8;
			preview_animation.row = 0;
			preview_animation.play = false;

			registry.motions.get(preview).scale = registry.motions.get(held_torch.value()).scale;
			registry.renderRequests.get(preview).used_texture =
				registry.renderRequests.get(held_torch.value()).used_texture;
		}
		else
		{
			if (registry.animations.has(preview))
				registry.animations.remove(preview);

			// Update the seed texture when held seed changed
			const auto seed_texture = registry.renderRequests.get(held_object).used_texture;
			registry.renderRequests.get(preview).used_texture = getSproutTexture(seed_texture);
		}
	}
	else if (placement_preview.has_value())
	{
		registry.remove_all_components_of(placement_preview.value());
		placement_preview.reset();
	}

	updateDecorationPlacementPreview();

	/* Pick Up Previews Update */
	registry.previewPickup.clear();

	if (!is_holding_object && !held_torch.has_value() && is_in_garden)
	{
		Entity target;

		if (findPickupTarget(target))
		{
			auto &preview = registry.previewPickup.emplace(target);
			preview.can_pick_up = physics_system->isWithinInteractionRange(player, target);
		}
	}

	/* Feed Preview Update */
	registry.previewFeed.clear();

	if (is_holding_object && registry.seeds.has(held_object))
	{
		Entity target;

		if (findFeedTarget(target))
		{
			FeedPreview &preview = registry.previewFeed.emplace(target);

			preview.can_feed =
				holding_usable(true) &&
				physics_system->isWithinInteractionRange(player, target);
		}
	}

	/* Aim Automatically while a usable potion is selected */
	Potion &potion = registry.potions.get(throwing_potion);

	if (!is_holding_object && !ring.open &&
		ring.held != NO_ITEM_EQUIPPED && is_potion_item(ring.slots[ring.held].type) &&
		holding_usable(false) && !potion.is_flying)
	{
		holdObject(throwing_potion);
	}

	is_aiming = holding_usable(false) && !ring.open && is_holding_object && registry.potions.has(held_object);
	potion.is_visible = potion.is_flying || (is_holding_object && registry.potions.has(held_object));

	if (is_aiming && !potion.is_flying)
	{
		const InventorySlot &slot = ring.slots[ring.held];
		ItemDef def = get_item_def(slot.type);

		registry.renderRequests.get(throwing_potion).used_texture = def.texture;

		if (registry.colors.has(throwing_potion))
			registry.colors.get(throwing_potion) = def.tint;
		else
			registry.colors.insert(throwing_potion, def.tint);

		registry.potions.get(throwing_potion).target_element = get_potion_element(slot.type);
		registry.potions.get(throwing_potion).destroys_obstacles = slot.type == ItemType::POTION_5;
	}

	// Remove Previous Preview Entities when player is not aiming
	registry.previewThrowing.clear();
	registry.breakablePreviews.clear();

	for (Entity e : registry.previewDots.entities)
	{
		registry.motions.get(e).scale = vec2(0.f);
	}

	if (is_aiming)
	{
		int facing = get_facing_direction(last_mouse_pos);
		if (facing >= 0)
			registry.players.get(player).facing = facing;

		resolve_throw_target();

		// KNX : Potion Throwing Preview Drawing
		if (has_valid_throwing_target)
		{
			vec2 &target_pos = registry.motions.get(throwing_target_soil).position;
			vec2 &start_pos = registry.motions.get(player).position;
			vec2 initial_velocity = (target_pos - start_pos) / PotionSystem::FLIGHT_DURATION_SECONDS;

			for (Entity e : registry.previewDots.entities)
			{
				ThrowingDotPreview &preview_dot = registry.previewDots.get(e);
				Motion &motion = registry.motions.get(e);
				motion.scale = vec2(5.f, 5.f);
				float sample_time = preview_dot.time_fraction * PotionSystem::FLIGHT_DURATION_SECONDS;
				PotionSystem::TrajectoryPoint point = potion_system->calculate_trajectory_point(start_pos, initial_velocity, sample_time);
				motion.position = point.position - vec2(0.f, point.height);
				preview_dot.ground_y = point.position.y;
			}

			std::vector<Entity> targets = PotionSystem::find_target_soils(registry.grassTiles.get(throwing_target_soil));

			Potion &potion = registry.potions.get(held_object);
			if (potion.destroys_obstacles)
			{
				for (Entity obstacle : PotionSystem::find_breakable_targets(targets))
					registry.breakablePreviews.emplace(obstacle);
			}
			else
			{
				for (Entity e : targets)
				{
					ThrowingElementPreview &preview = registry.previewThrowing.emplace(e);
					preview.element = potion.target_element;
				}
			}
		}
	}

	Animation &anim = registry.animations.get(player);

	// skidding on wet ground uses the idle pose, not the walk cycle
	bool moving = registry.motions.get(player).velocity != vec2(0, 0) && !is_skidding;

	if (moving)
	{
		anim.play = true;
	}
	else
	{
		anim.play = false;
		anim.row = 1;		  // row of idle pose
		anim.frame_index = 0; // reset animation index
		anim.timer_ms = 0.f;
	}

	/* Tutorial Practice Check */
	if (tutorial.is_practicing() && !tutorial.is_done())
	{
		switch (tutorial.current_step_index())
		{
		case 0:
		{
			// Check moving distance of player
			float distance = glm::distance(tutorial_practice_start_position, registry.motions.get(player).position);

			if (distance > 2 * ground_tile_size)
			{
				tutorial.mark_done();
			}

			break;
		}

		case 1:
		{
			if (tutorial.rock_placed)
			{
				std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Rock pick up and put down complete" << std::endl;
				tutorial.mark_done();
			}
			break;
		}

		case 2:
		{
			// Check player pick up seed
			if (tutorial.hidden_seed_collected)
			{
				std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Pick up seed complete" << std::endl;
				tutorial.mark_done();
			}
			break;
		}

		case 3:
		{
			// Check player open inventory and select blue seed
			if (tutorial.open_inventory && !ring.open &&
				is_holding_object && registry.seeds.has(held_object))
			{
				RenderRequest seed = registry.renderRequests.get(held_object);
				if (seed.used_texture == TEXTURE_ASSET_ID::SEED_BAG_BLUE)
				{
					std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Select seed from inventory complete " << std::endl;
					tutorial.mark_done();
				}
			}
			break;
		}

		case 4:
		{
			// Check player plant a seed
			if (tutorial.seed_plant)
			{
				std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Plant a seed complete " << std::endl;
				tutorial.mark_done();
			}
			break;
		}

		case 6:
		{
			if (registry.flowers.has(tutorial.planted_seed))
			{
				Flower &flower = registry.flowers.get(tutorial.planted_seed);
				if (flower.stage == GrowthStage::BUD || flower.stage == GrowthStage::MATURE)
				{
					std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Growing a flower with potion complete" << std::endl;
					tutorial.mark_done();
				}
			}
			break;
		}

		case 7:
		{
			if (registry.flowers.has(tutorial.planted_seed))
			{
				Flower &flower = registry.flowers.get(tutorial.planted_seed);
				if (flower.stage == GrowthStage::MATURE)
				{
					std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Growing a flower to mature complete" << std::endl;
					tutorial.mark_done();
				}
			}

			break;
		}

		case 8:
		{
			if (tutorial.harvested)
			{
				std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Harvested seed from mature plant complete" << std::endl;
				tutorial.mark_done();
			}

			break;
		}

		case 9:
		{
			if (tutorial.crafted && !crafting_open)
			{
				std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Crafted a potion complete " << std::endl;
				tutorial.mark_done();
			}
			break;
		}

		case 10:
		{
			if (tutorial.shoo_eater && tutorial.sleep_digger)
			{
				std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Enemy interaction complete " << std::endl;
				tutorial.mark_done();
			}
			break;
		}

		default:
			break;
		}
	}
	show_tutorial_tick();
	if (tutorial.ready_to_advance(elapsed_ms_since_last_update))
	{
		complete_tutorial_step();
	}
}

void WorldSystem::complete_tutorial_step()
{
	hide_tutorial_ui();
	tutorial.next();

	if (tutorial.is_active())
	{
		begin_tutorial_step();

		std::cout << "[Tutorial] Step " << tutorial.current_step_index() + 1 << " Start" << std::endl;

		if (tutorial.current_step_index() == 9 && registry.craftingTables.entities.empty())
		{
			spawn_tutorial_crafting_table();
		}

		if (tutorial.current_step_index() == 10)
		{
			const vec2 player_pos = registry.motions.get(player).position;

			if (registry.plantEaters.entities.empty())
			{
				createPlantEater(renderer, player_pos + vec2(-2.f, -4.f) * ground_tile_size);
			}
			if (registry.obstacleCreators.entities.empty())
			{
				createObstacleCreator(renderer, player_pos + vec2(2.f, -4.f) * ground_tile_size);
			}
		}
	}
	else
	{
		world_mode = WorldMode::GAME;
		restart_game();
		return;
	}
}

void WorldSystem::skip_tutorial()
{
	tutorial.skip();
	world_mode = WorldMode::GAME;
	set_flag(ProgressFlag::TUTORIAL_DONE);
	cutscene.stop();
	tutorial_plots.clear();
	while (registry.dripDrops.entities.size() > 0)
		registry.remove_all_components_of(registry.dripDrops.entities.back());
	restart_game();
}

void WorldSystem::spawn_tutorial_crafting_table()
{
	const vec2 player_pos = registry.motions.get(player).position;
	const vec2 preferred_pos = player_pos + vec2(-5.f * ground_tile_size, 0.f);
	const vec2 table_half_size = vec2(100.f, 96.f) * 0.5f;

	auto can_place = [&](vec2 position)
	{
		// Keep the entire table inside the map.
		if (position.x - table_half_size.x < world_bounds.min.x ||
			position.y - table_half_size.y < world_bounds.min.y ||
			position.x + table_half_size.x > world_bounds.max.x ||
			position.y + table_half_size.y > world_bounds.max.y)
		{
			return false;
		}

		auto overlaps = [&](Entity entity)
		{
			const Motion &motion = registry.motions.get(entity);
			const vec2 distance = glm::abs(position - motion.position);
			const vec2 min_distance = table_half_size + glm::abs(motion.scale) * 0.5f + vec2(4.f);

			return distance.x < min_distance.x &&
				   distance.y < min_distance.y;
		};

		if (overlaps(player))
			return false;

		for (Entity rock : registry.rocks.entities)
		{
			if (overlaps(rock))
				return false;
		}
		for (Entity flower : registry.flowers.entities)
		{
			if (overlaps(flower))
				return false;
		}
		for (Entity seed : registry.seeds.entities)
		{
			if (overlaps(seed))
				return false;
		}
		for (Entity table : registry.craftingTables.entities)
		{
			if (overlaps(table))
				return false;
		}

		return true;
	};

	bool found = false;
	vec2 best_position = preferred_pos;
	float best_distance = 0.f;

	for (int row = 0; row < garden_rows; ++row)
	{
		for (int col = 0; col < garden_columns; ++col)
		{
			const vec2 candidate = world_bounds.min + vec2(col + 0.5f, row + 0.5f) * ground_tile_size;

			if (!can_place(candidate))
				continue;

			const float distance = glm::distance(candidate, preferred_pos);
			if (!found || distance < best_distance)
			{
				found = true;
				best_distance = distance;
				best_position = candidate;
			}
		}
	}

	if (found)
	{
		createCraftingTable(renderer, best_position);
	}
	else
	{
		std::cout << "[Tutorial] No space for crafting table" << std::endl;
	}
}

// Reset the world state to its initial state
void WorldSystem::restart_game()
{
	test_letter.reset();
	stop_cutscene();
	renderer->dream_ground = false;
	close_crafting();
	renderer->save_dialog = SaveDialogState::None;
	renderer->save_dialog_hovered = -1;
	save_dialog_pressed = -1;
	save_dialog_from_home = false;
	setMenuOpen(false);
	first_visible_recipe = 0;
	crafting_scrollbar_dragging = false;
	crafting_scrollbar_drag_offset = 0.f;

	if (world_mode == WorldMode::GAME)
	{
		const GameSaveData initial = make_initial_game_state();
		std::string setup_error;
		bool game_restart_success = restore_game_state(WorldSetupMode::NEW_GAME, initial, setup_error);

		if (game_restart_success)
		{
			std::cout << "[INFO] Initial Game World Setup Success" << std::endl;
		}
		else
		{
			std::cerr << "[ERROR] Initial Game World Setup Error : " << setup_error << std::endl;
		}

		return;
	}

	// weather back to the start-of-game state
	particle_system->reset();

	/* Reset the registry */
	// Debugging for memory/component leaks
	registry.list_all_components();
	printf("Restarting\n");

	// Remove all entities that we created
	// All that have a motion, we could also iterate over all fish, eels, ... but that would be more cumbersome
	while (registry.motions.entities.size() > 0)
		registry.remove_all_components_of(registry.motions.entities.back());

	// Debugging for memory/component leaks
	registry.list_all_components();

	/* Reset the flags & Inventory */
	is_holding_object = false;
	held_object = Entity{0};
	throwing_target_soil = Entity{0};
	placement_preview.reset();
	panel.reset();
	decoration_placement_previews.clear();
	held_decoration_preview.reset();
	decoration_placement_dragging = false;
	crafting_open = false; // don't automatically open the crafting ui
	flags.fill(false);//for tutorial flags
	// time_left_ms = SESSION_LENGTH_MS;
	// results_open = false;
	// session_over = false;
	days_passed = 0;
	day_night_system->reset();
	renderer->fog_amount = 0.f;
	renderer->overhead_colour = vec3(1.);
	renderer->overhead_strength = 0.f;
	renderer->day_time = 0.5f;
	renderer->is_night = false;
	renderer->night_darkness = 0.f;
	score_system->reset();
	// renderer->results_lines.clear();
	renderer->fog_radius = 100000.f;
	renderer->fog_wall_locked = false;
	bezier_system.cancel_bezier_animations();

	// Potion Flags
	is_aiming = false;
	is_in_garden = false;
	has_valid_throwing_target = false;
	initialize_inventory(); // reset the ring and inventory counts to their starting values

	tutorial.reset_checks();

	createGarden();
	/*Put each soil tile into the lookup map*/
	grass_tile_lookup.clear();
	grass_tile_lookup.reserve(registry.grassTiles.components.size());

	for (int i = static_cast<int>(registry.grassTiles.components.size()) - 1;
		 i >= 0; --i)
	{
		const GrassTile &tile = registry.grassTiles.components[i];
		const int key = tile.row * garden_columns + tile.column;

		grass_tile_lookup.emplace(key, registry.grassTiles.entities[i]);
	}

	if (world_mode == WorldMode::TUTORIAL)
	{
		setup_tutorial_world();
		start_tutorial();
	}

	/* M1 : Create a potion for testing potion trajectory calculation */
	throwing_potion = createPotion(renderer, registry.motions.get(player).position, TEXTURE_ASSET_ID::POTION_BLUE);

    for (int i = 0; i < POTION_PREVIEW_DOT_COUNT; i++)
    {
        float time_fraction = static_cast<float>(i) / (POTION_PREVIEW_DOT_COUNT - 1);
        createPreviewDot(vec2(5, 5), time_fraction);
    }
    ai_system->restore_memory(AISaveData{});
    // update_timer_text();
	update_game_hud();
}

void WorldSystem::setup_game_world(WorldSetupMode mode, const GameSaveData &data)
{
	// Remaining session time
	// time_left_ms = data.time_left_ms;
	// update_timer_text();
	update_game_hud();

	// Day and Night
	days_passed = data.day_night.days_passed;
	day_night_system->is_night = data.day_night.is_night;
	day_night_system->timer_ms = data.day_night.timer_ms;

	reset_weekly_crow_schedule();

	renderer->day_time = day_night_system->timer_ms / DAY_NIGHT_SWITCH_MS;
	renderer->is_night = day_night_system->is_night;

	// Restore weather so future harvests use the same bonus as before saving.
	particle_system->set_weather(data.weather == "RAIN" ? WeatherType::RAIN : data.weather == "WIND" ? WeatherType::WIND
																									 : WeatherType::SUNNY);

	// Grass Garden
	createGarden();

	/* Put each soil tile into the lookup map */
	grass_tile_lookup.clear();
	grass_tile_lookup.reserve(registry.grassTiles.components.size());

	for (int i = static_cast<int>(registry.grassTiles.components.size()) - 1; i >= 0; --i)
	{
		const GrassTile &tile = registry.grassTiles.components[i];
		const int key = tile.row * garden_columns + tile.column;

		grass_tile_lookup.emplace(key, registry.grassTiles.entities[i]);
	}

	// Restore garden tile elements
	for (const GrassTileSaveData &saved_tile : data.grass_tiles)
	{
		const int key = saved_tile.row * garden_columns + saved_tile.col;

		const Entity tile_entity = grass_tile_lookup.at(key);
		registry.grassTiles.get(tile_entity).element = saved_tile.element;
		registry.grassTiles.get(tile_entity).charge = saved_tile.charge;
	}

	// Player
	player = createPlayer(renderer, data.player.position);
	registry.players.get(player).facing = data.player.facing;

	// Inventory
	ring = RingState();
	ring.slots.clear();

	// Owned materials
	material_counts = data.material_counts;
	renderer->material_counts = material_counts;

	for (const InventorySlotSaveData &slot : data.inventory.slots)
	{
		ring.slots.push_back({slot.type, slot.count});
	}

	if (data.inventory.loadout.size() == RING_ITEM_SLOTS)
		std::copy(data.inventory.loadout.begin(), data.inventory.loadout.end(), ring.loadout.begin());

	ring.held = NO_ITEM_EQUIPPED;

	int row = 20;
	int column = 22;
	vec2 position = vec2(column, row) * ground_tile_size;

	createCraftingTable(renderer, position + vec2(-3.f, 0.5f) * ground_tile_size);

	if (mode == WorldSetupMode::NEW_GAME)
	{
		// ONLY USE FOR DEBUGGING/TESTING!
		// DON'T PUSH THIS UNCOMMENTED!!!
		/*
		createPlantEater(renderer, {10.f, 10.f});
		createPlantEater(renderer, {9.f, 10.f});
		createPlantEater(renderer, {8.f, 10.f});
		createPlantEater(renderer, {7.f, 10.f});
		createPlantDrainer(renderer, {6.f, 10.f});
		createPlantDrainer(renderer, {5.f, 10.f});
		createPlantDrainer(renderer, {4.f, 10.f});
		createObstacleCreator(renderer, {1000.f, 900.f});
		createObstacleCreator(renderer, {100.f, 500.f});
		createObstacleCreator(renderer, {400.f, 100.f});
		createObstacleCreator(renderer, {2000.f, 100.f});
		createObstacleCreator(renderer, {700.f, 2000.f});
		createObstacleCreator(renderer, {800.f, 1500.f});
		createObstacleCreator(renderer, {1500.f, 850.f});
		createObstacleCreator(renderer, {1500.f, 1500.f});
		createObstacleCreator(renderer, {2000.f, 1800.f});
		*/

		createObstacleCreator(renderer, {1000.f, 900.f});
		createObstacleCreator(renderer, {100.f, 500.f});

		/* Initaite map with random rock position */
		int rock_num = 16;
		const int max_spawn_attempts = rock_num * 10;
		int i = 0;

		std::vector<ivec2> spawned_tiles;

		struct TileRect
		{
			int col_min, col_max, row_min, row_max;
		};
		const TileRect clear_zones[] = {
			{16, 26, 19, 26}, // AREA WERE NOTHING CAN SPAWN FROM BEGINNING
			{50, 0, 50, 0}};

		auto spaced = [&](int row, int col, int spacing)
		{
			for (const TileRect &z : clear_zones) // CHECKS TO PREVENT SPAWNING IN UNWANTED AREAS
				if (col >= z.col_min && col <= z.col_max && row >= z.row_min && row <= z.row_max)
					return false;

			for (ivec2 t : spawned_tiles)
				if (abs(t.x - col) <= spacing && abs(t.y - row) <= spacing)
					return false;
			return true;
		};

		for (int attempt = 0; attempt < max_spawn_attempts && i < rock_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(ROCK_BB_WIDTH, ROCK_BB_HEIGHT)))
			{
				continue;
			}

			createRock(renderer, pos, rand() % 3 == 0);
			spawned_tiles.push_back({column, row});
			i++;
		}

		/* Initiate map with random mushroom positions*/
		int mushroom_num = 10;
		for (int attempt = 0, placed = 0; attempt < mushroom_num * 10 && placed < mushroom_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(MUSHROOM_BB_WIDTH, MUSHROOM_BB_HEIGHT)))
				continue;
			createMushroom(renderer, pos);
			spawned_tiles.push_back({column, row});
			placed++;
		}

		/* Initiate map with random tree positions*/
		int tree_num = 20;
		for (int attempt = 0, placed = 0; attempt < tree_num * 10 && placed < tree_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(TREE_BB_WIDTH, TREE_BB_HEIGHT))) // trees spaced 2 away
				continue;
			createTree(renderer, pos);
			spawned_tiles.push_back({column, row});
			placed++;
		}

		/* Initiate map with random branch positions*/
		int branch_num = 8;
		for (int attempt = 0, placed = 0; attempt < branch_num * 10 && placed < branch_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			if (!spaced(row, column, 3) || !canPlaceObstacle(pos, vec2(BRANCH_BB_WIDTH, BRANCH_BB_HEIGHT)))
				continue;
			createBranch(renderer, pos);
			spawned_tiles.push_back({column, row});
			placed++;
		}

		int seed_num = 12;
		for (int attempt = 0, placed = 0; attempt < seed_num * 10 && placed < seed_num; attempt++)
		{
			int row = 1 + rand() % (garden_rows - 2);
			int column = 1 + rand() % (garden_columns - 2);
			vec2 pos = vec2(column + 0.5f, row + 0.5f) * ground_tile_size;

			// not in the starting area, and a free spot away from other objects
			if (!spaced(row, column, 0) || !canPlaceSeed(pos))
				continue;

			Entity seed = createSeed(renderer, pos);
			RenderRequest &request = registry.renderRequests.get(seed);
			request.layer = RENDER_LAYER::WORLD;

			if (placed < 3)
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
			}
			else if (placed < 6)
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_RED;
			}
			else if (placed < 9)
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_YELLOW;
			}
			else
			{
				request.used_texture = TEXTURE_ASSET_ID::SEED_BAG_WHITE;
			}
			placed++;
		}
	}
	else
	{
		/* Restore Saved Data */
		// Rocks
		for (const RockSaveData &rock : data.world_objects.rocks)
		{
			createRock(renderer, rock.position, rock.small);
		}

		// Seed bags
		for (const SeedBagSaveData &bag : data.world_objects.seed_bags)
		{
			Entity seed = createSeed(renderer, bag.position);
			const ItemDef def = get_item_def(bag.seed_type);

			RenderRequest &request = registry.renderRequests.get(seed);
			request.used_texture = def.texture;
			request.layer = RENDER_LAYER::WORLD;

			registry.colors.insert(seed, def.tint);
			registry.seeds.get(seed).amount = bag.amount;
		}

		// Mushrooms
		for (const glm::vec2 &position : data.world_objects.mushrooms)
		{
			createMushroom(renderer, position);
		}

		// Trees
		for (const glm::vec2 &position : data.world_objects.trees)
		{
			createTree(renderer, position);
		}

		// Branches
		for (const glm::vec2 &position : data.world_objects.branches)
		{
			createBranch(renderer, position);
		}

		for (const glm::vec2 &position : data.world_objects.fences)
		{
			createDecoration(renderer, DecorationType::FENCE, position);
		}
		for (const glm::vec2 &position : data.world_objects.paths)
		{
			createDecoration(renderer, DecorationType::WOOD_PATH, position);
		}
		refreshDecorationConnections();

		// Save-file flower ID -> newly created flower Entity
		std::unordered_map<int, Entity> restored_flowers;

		// Flowers
		for (const FlowerSaveData &saved : data.flowers)
		{
			Entity entity = createFlower(renderer, saved.position, saved.mature_texture, saved.stage);

			registry.motions.get(entity).position = saved.position;

			Flower &flower = registry.flowers.get(entity);

			flower.growth_timer_ms = saved.growth_timer_ms;
			flower.seed_spawn_timer_ms = saved.seed_spawn_timer_ms;
			flower.growth_paused = saved.growth_paused;

			restored_flowers.emplace(saved.id, entity);
		}

		// Harvested seeds
		for (const HarvestedSeedSaveData &saved : data.harvested_seeds)
		{
			Entity entity = createSeed(renderer, saved.position);

			registry.motions.get(entity).position = saved.position;

			Seed &seed = registry.seeds.get(entity);
			seed.is_harvested = true;
			seed.amount = saved.amount;
			seed.pickup_delay_ms = saved.pickup_delay_ms;
			seed.collecting = saved.collecting;

			seed.source_flower = Entity{0};

			if (saved.source_flower_id != 0)
			{
				seed.source_flower = restored_flowers.at(saved.source_flower_id);
			}

			const ItemDef def = get_item_def(saved.seed_type);

			RenderRequest &request = registry.renderRequests.get(entity);
			request.used_texture = def.texture;
			request.layer = saved.collecting ? RENDER_LAYER::OVERLAY : RENDER_LAYER::WORLD;
		}

		// Plant eaters and drainers
		for (const PlantEaterSaveData &saved : data.ai.plant_eaters)
		{
			Entity entity = saved.drains
								? createPlantDrainer(renderer, saved.position)
								: createPlantEater(renderer, saved.position);

			Motion &motion = registry.motions.get(entity);
			motion.position = saved.position;
			motion.velocity = {0.f, 0.f};

			PlantEater &eater = registry.plantEaters.get(entity);

			eater.state = saved.state;
			eater.timer_ms = saved.timer_ms;
			eater.spawn_offscreen = saved.spawn_offscreen;
			eater.drains = saved.drains;

			eater.hunger = saved.hunger;
			eater.fear = saved.fear;

			eater.target_tile = saved.target_tile;
			eater.plant_id = 0;
			if (saved.target_flower_id != 0)
			{
				Entity target = restored_flowers.at(saved.target_flower_id);

				eater.plant_id = static_cast<unsigned int>(target);

				PlantClaim &claim = registry.plantClaims.emplace(target);
				claim.claimed_by = static_cast<unsigned int>(entity);
			}

			eater.last_known_player_tile = saved.last_known_player_tile;
			eater.confidence = saved.confidence;

			Path &path = registry.paths.get(entity);
			path.tiles = saved.path.tiles;
			path.index = static_cast<std::size_t>(saved.path.index);

			registry.shooables.get(entity).shooed = saved.shooed;

			// Show the appropriate animation even while paused.
			Animation &animation = registry.animations.get(entity);
			animation.current_segment = eater.state == EaterState::FLEEING ? 1 : 0;

			animation.play =
				eater.state == EaterState::MOVING ||
				eater.state == EaterState::EATING ||
				eater.state == EaterState::LEAVING ||
				eater.state == EaterState::FLEEING;
		}

		// Obstacle creators
		for (const ObstacleCreatorSaveData &saved : data.ai.obstacle_creators)
		{
			const Entity entity = createObstacleCreator(renderer, saved.position);

			Motion &motion = registry.motions.get(entity);
			motion.position = saved.position;
			motion.velocity = {0.f, 0.f};

			ObstacleCreator &creator = registry.obstacleCreators.get(entity);
			creator.state = saved.state;
			creator.timer_ms = saved.timer_ms;
			creator.spawn_offscreen = saved.spawn_offscreen;

			Path &path = registry.paths.get(entity);
			path.tiles = saved.path.tiles;
			path.index = static_cast<std::size_t>(saved.path.index);

			registry.feedables.get(entity).fed = saved.fed;

			Animation &animation = registry.animations.get(entity);
			animation.current_segment = creator.state == CreatorState::SLEEPING ? 1 : 0;

			animation.play =
				creator.state == CreatorState::WANDERING ||
				creator.state == CreatorState::SLEEPING;
		}

		// Placed torches
		for (const TorchSaveData &saved : data.torches)
		{
			create_torch(renderer, saved.position, saved.element, false);
		}

		// Dropped materials
		for (const MaterialSaveData &saved : data.materials)
		{
			Entity entity = createMaterial(renderer, saved.position, saved.type);

			registry.motions.get(entity).position = saved.position;

			Material &material = registry.materials.get(entity);
			material.amount = saved.amount;
			material.pickup_delay_ms = saved.pickup_delay_ms;
			material.collecting = saved.collecting;
		}
	}

	// Recreate the runtime potion entity
	throwing_potion = createPotion(renderer, registry.motions.get(player).position, TEXTURE_ASSET_ID::POTION_BLUE);

	// Recreate trajectory preview dots
	for (int i = 0; i < POTION_PREVIEW_DOT_COUNT; i++)
	{
		float time_fraction = static_cast<float>(i) / (POTION_PREVIEW_DOT_COUNT - 1);

		createPreviewDot(vec2(5, 5), time_fraction);
	}

	// Recreate held object
	std::optional<Entity> restored_object;
	const vec2 player_position = registry.motions.get(player).position;

	switch (data.held_object.kind)
	{
	case HeldObjectKind::Rock:
		restored_object = createRock(renderer, player_position, data.held_object.small);
		break;
	case HeldObjectKind::Mushroom:
		restored_object = createMushroom(renderer, player_position);
		break;
	case HeldObjectKind::Branch:
		restored_object = createBranch(renderer, player_position);
		break;

	case HeldObjectKind::None:
	case HeldObjectKind::Seed:
	case HeldObjectKind::Potion:
		// Empty hand or restored in inventory
		break;
	}

	if (restored_object.has_value())
	{
		if (!registry.objects.get(restored_object.value()).can_pickup)
		{
			registry.remove_all_components_of(restored_object.value());
		}
		else
		{
			holdObject(restored_object.value());
			update_Holding_Object_Position();
		}
	}

	const int selected = data.inventory.selected_slot;

	if (selected >= 0 && ring_position_of(selected) != NO_ITEM_EQUIPPED)
	{
		const InventorySlot &slot = ring.slots[selected];

		if ((slot.type == ItemType::FENCE || slot.type == ItemType::WOOD_PATH) &&
			slot.count > 0 && !is_holding_object)
			ring.held = selected;

		if (is_torch_item(slot.type) && slot.count > 0 && !is_holding_object)
		{
			ring.held = selected;

			const std::pair<Entity, Entity> torch =
				create_torch(renderer, registry.motions.get(player).position, get_torch_element(slot.type), true);

			held_torch = torch.first;
			held_torch_light = torch.second;

			update_torches();
		}
	}
}

void WorldSystem::setup_tutorial_world()
{
	const vec2 position = vec2(25.5f, 25.5f) * ground_tile_size;
	player = createPlayer(renderer, position);
}

// switch between day and night cycle
void WorldSystem::update_day_night(float elapsed_ms)
{
	if (world_mode != WorldMode::GAME)
	{
		day_night_system->reset();
		renderer->day_time = 0.5f; // always bright during tutorial
	}
	else
	{
		const bool was_night = day_night_system->is_night;
		day_night_system->step(elapsed_ms);
		if (was_night && !day_night_system->is_night)
		{
			++days_passed;
			spawn_enemies_for_new_day();

			// a full day/night cycle finished: pick the weather for the new day
			particle_system->choose_random_weather();
		}
		renderer->day_time = day_night_system->timer_ms / DAY_NIGHT_SWITCH_MS;
	}
	renderer->is_night = day_night_system->is_night;
	renderer->current_day = days_passed + 1;
}

void WorldSystem::spawn_enemies_for_new_day()
{
	const int flower_count = static_cast<int>(registry.flowers.entities.size());
	const int difficulty_steps = std::min(days_passed / 2, flower_count / FLOWERS_PER_DIFFICULTY_STEP);
	const int desired_eaters = std::min(MAX_PLANT_EATERS, difficulty_steps);
	const int desired_drainers = std::min(MAX_PLANT_DRAINERS, difficulty_steps - 1);
	const int desired_creators = std::min(MAX_OBSTACLE_CREATORS, difficulty_steps);
	const vec2 spawn_position = renderer->getCameraPosition();
	int eaters = 0;
	int drainers = 0;
	for (Entity e : registry.plantEaters.entities)
		(registry.plantEaters.get(e).drains ? drainers : eaters)++;
	while (eaters < desired_eaters)
	{
		Entity eater = createPlantEater(renderer, spawn_position);
		registry.plantEaters.get(eater).spawn_offscreen = true;
		eaters++;
	}
	while (drainers < desired_drainers)
	{
		Entity drainer = createPlantDrainer(renderer, spawn_position);
		registry.plantEaters.get(drainer).spawn_offscreen = true;
		drainers++;
	}
	while (static_cast<int>(registry.obstacleCreators.entities.size()) < desired_creators)
	{
		Entity creator = createObstacleCreator(renderer, spawn_position);
		registry.obstacleCreators.get(creator).spawn_offscreen = true;
	}
}

// Compute collisions between entities
void WorldSystem::handle_collisions()
{
	// 	// Loop over all collisions detected by the physics system
	auto &collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++)
	{
		// The entity and its collider
		// Entity entity = collisionsRegistry.entities[i];
		// Entity entity_other = collisionsRegistry.components[i].other;
	}

	// Remove all collisions from this simulation step
	registry.collisions.clear();
}

// Should the game be over ?
bool WorldSystem::is_over() const
{
	return bool(glfwWindowShouldClose(window));
}

// On key callback
void WorldSystem::on_key(int key, int, int action, int mod)
{	
	if (renderer->home_open && !renderer->manual_open && !renderer->score_history_open && renderer->save_dialog == SaveDialogState::None) return;

	if (renderer->evaluation_letter_open){
		if (action == GLFW_RELEASE){
			if (key == GLFW_KEY_ESCAPE || key == GLFW_KEY_ENTER){
				close_evaluation_letter();
			} else if (key == GLFW_KEY_J){
				stop_cutscene();
			}
		}

		return;
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_J && cutscene.is_playing()){
		stop_cutscene();
		return;
	}

	// ESC key to pause the game
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
	{
		if (renderer->save_dialog != SaveDialogState::None)
			close_save_dialog();
		else if (renderer->score_history_open)
		{
			setMenuOpen(true);
			renderer->home_open = true;
		}
		else if (renderer->manual_open)
		{
			const bool return_home = renderer->home_open;
			setMenuOpen(true);
			renderer->home_open = return_home;
		}
		else if (renderer->menu_open) setMenuOpen(false);
		else if (crafting_open) close_crafting();
		else setMenuOpen(true);
		return;
	}

	if (renderer->menu_open)
		return;

	if (crafting_open)
		return;

	if (renderer->inventory_open)
	{
		if (action == GLFW_PRESS && key == GLFW_KEY_9)
			close_inventory();
		return;
	}

	// temp: cutscene test (works rn :3)
	// if (action == GLFW_RELEASE && key == GLFW_KEY_K && !cutscene.is_playing())
	//	play_crow_visit({"CAW! this is a developer test message", "You weren't supposed to see this...","so...","ya like jazz? o-o","okok, in all seriousness I have been struggling these days", "no one to annoy...","no one to bitch about","until you came along, fuckface","you suck :) and that gives me purpose","thank you for existing", "later dumbass, CAW!"});

	if (action == GLFW_RELEASE && key == GLFW_KEY_K && !cutscene.is_playing())
	{
		stop_cutscene();
		const vec2 start = registry.motions.get(player).position;
		const vec3 fog = FOG_WALL_COLOUR;
		const float side = (start.x < world_bounds.max.x / 2.f) ? 1.f : -1.f;
		const vec2 perch = start + vec2(100.f * side, 0.f);
		Entity crow = createCrow(renderer, perch + vec2(500.f * side, 0.f));
		active_visit_crow = crow;
		registry.heights.get(crow).h = 500.f;

		Cutscene s;
		s.lock_input(true)
			.fade(fog, 1.f, 0.f)
			.with()
			.zoom_to(6.f, 0.f)
			.fade(fog, 0.f, 2500.f)
			.with()
			.zoom_to(3.f, 2500.f)
			.zoom_to(1.f, 0.f) // snap out
			.camera_to((start + perch) * 0.5f, 1200.f)
			.with();
		crow_arrive(s, crow, perch, 0);
		s.call([this]
			   { show_panel(TEXTURE_ASSET_ID::TUTORIAL_POTION_THROWING); }) // test
			.say("Rain makes potions SPLATTER everywhere.")
			.say("Good luck aiming, CAW!")
			.call([this]
				  { hide_panel(); })
			.say("walk away from me")
			.camera_to_player(600.f)
			.lock_input(false)
			.wait_until([this, start]
						{ return glm::distance(registry.motions.get(player).position, start) > 150.f; })
			.lock_input(true)
			.say("rude");
		crow_leave(s, crow, perch + vec2(500.f * side, 0.f));
		s.call([this]
			   { cleanup_visit_crow(); })
			.lock_input(false);
		cutscene.play(s);
	}

	// Temp : Bezier Preview Toggle
	if (action == GLFW_RELEASE && key == GLFW_KEY_B)
	{
		show_bezier_preview = !show_bezier_preview;
		printf("Bezier preview %s\n", show_bezier_preview ? "on" : "off");
		return;
	}

	if (cutscene.input_locked() && !(key == GLFW_KEY_LEFT_SHIFT && action == GLFW_RELEASE))
		return;
		
	// Temporary: Letter Animation Test
	if (action == GLFW_RELEASE && key == GLFW_KEY_L) {
		if (world_mode == WorldMode::GAME && !cutscene.is_playing()){
			play_crow_visit(
				{
					"CAW! That was your first evaluation letter.",
       				"Next time, I'll have real ratings for you."
				},
				true);
		}

		return;
	}

	// Temp : Finish current night
	if (action == GLFW_RELEASE && key == GLFW_KEY_N && world_mode == WorldMode::GAME){
		day_night_system->is_night = true;
		day_night_system->timer_ms = DAY_NIGHT_SWITCH_MS;
		return;
	}

	// crafting menu: Esc closes it
	// if (crafting_open)
	// {
	// 	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
	// 	{
	// 		close_crafting();
	// 	}
	// 	return; // ignore every other key while the menu is open
	// }

	// commented out all of this code to change player movement as the current method causes the restart movement bug

	// Motion &player_motion = registry.motions.get(player);
	/*
	// Move salmon with WASD keys
	// W and S move forward and backward, A and D turn left and right
	if (key == GLFW_KEY_W || key == GLFW_KEY_UP)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.y -= 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.y += 100.f;
	}
	else if (key == GLFW_KEY_S || key == GLFW_KEY_DOWN)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.y += 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.y -= 100.f;
	}
	else if (key == GLFW_KEY_A || key == GLFW_KEY_LEFT)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.x -= 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.x += 100.f;
	}
	else if (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT)
	{
		if (action == GLFW_PRESS)
			player_motion.velocity.x += 100.f;
		else if (action == GLFW_RELEASE)
			player_motion.velocity.x -= 100.f;
	}
	*/

	// Resetting game
	if (action == GLFW_RELEASE && key == GLFW_KEY_R)
	{
		int w, h;
		glfwGetWindowSize(window, &w, &h);

		stop_cutscene();

		restart_game();
	}

	// f for fps
	if (action == GLFW_RELEASE && key == GLFW_KEY_F)
	{
		renderer->show_fps = !renderer->show_fps;
		printf("FPS counter %s\n", renderer->show_fps ? "on" : "off");
	}

	// Debugging (now press)
	if (action == GLFW_RELEASE && key == GLFW_KEY_T)
	{
		debugging.in_debug_mode = !debugging.in_debug_mode;
		printf("Debug mode %s\n", debugging.in_debug_mode ? "on" : "off");
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_Z)
		renderer->camera_zoom = (renderer->camera_zoom >= 3.f) ? 1.f : renderer->camera_zoom + 1.f;
	if (action == GLFW_RELEASE && key == GLFW_KEY_C)
	{
		renderer->camera_override = !renderer->camera_override;
		renderer->camera_override_focus = registry.motions.get(player).position;
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_Y)
	{
		particle_system->toggle_rain();
	}

	// debug: switch between sunny and wind
	if (action == GLFW_RELEASE && key == GLFW_KEY_U)
	{
		particle_system->toggle_wind();
	}

	// debug: switch between day and night, starting at the beginning of it
	if (action == GLFW_RELEASE && key == GLFW_KEY_P && world_mode == WorldMode::GAME)
	{
		day_night_system->is_night = !day_night_system->is_night;
		day_night_system->timer_ms = 0.f;
		printf("Switched to %s\n", day_night_system->is_night ? "night" : "day");
	}

	// Debugging for testing: give 10 each item type and 60 minutes.
	if (action == GLFW_PRESS && key == GLFW_KEY_0)
	{
		for (InventorySlot &slot : ring.slots)
		{
			slot.count = 10;
		}
		material_counts.fill(10);
		// time_left_ms = 60.f * 60.f * 1000.f;
	}

	// 1-8 equip ring items, 9 opens the inventory
	if (action == GLFW_PRESS && key >= GLFW_KEY_1 && key <= GLFW_KEY_9)
	{
		const int position = key - GLFW_KEY_1;
		if (position < RING_ITEM_SLOTS)
		{
			if (ring.loadout[position] != NO_ITEM_EQUIPPED)
				equip_slot(ring.loadout[position]);
		}
		else if (position == RING_INVENTORY_SLOT)
		{
			open_inventory();
		}
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_LEFT_SHIFT)
	{
		close_ring();
	}

	if (action == GLFW_PRESS && key == GLFW_KEY_Q && !ring.open)
	{
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	}
}

void WorldSystem::on_scroll(double, double yoffset)
{
	if (renderer->home_open) return;
	if (!crafting_open || renderer->menu_open || crafting_scrollbar_dragging || yoffset == 0.0)
		return;

	const int max_first_recipe = NUM_RECIPES - CRAFTING_VISIBLE_RECIPES;
	const int wheel_steps = static_cast<int>(std::round(yoffset));
	if (wheel_steps == 0)
		return;

	const int next_first_recipe = std::max(0, std::min(max_first_recipe, first_visible_recipe - wheel_steps));
	if (next_first_recipe != first_visible_recipe)
	{
		first_visible_recipe = next_first_recipe;
		rebuild_crafting_menu();
		on_mouse_move(mouse_pos);
	}
}

void WorldSystem::on_mouse_move(vec2 mouse_position)
{
	mouse_pos = mouse_position;
	if (renderer->home_open && renderer->save_dialog == SaveDialogState::None)
		return;
	if (renderer->manual_open)
	{
		renderer->menu_button_hovered = false;
		renderer->menu_item_hovered = -1;
		return;
	}
	if (renderer->inventory_open)
	{
		renderer->menu_button_hovered = false;
		renderer->inventory_hovered_item = -1;
		renderer->inventory_hovered_button = -1;
		for (int i = 0; i < (int)ring.slots.size(); i++)
			if (getInventoryCellRect(i).contains(mouse_position))
				renderer->inventory_hovered_item = i;
		for (int b = 0; b < 3; b++)
		{
			const UIRect r = (b == 2) ? getInventoryCloseRect() : getInventoryButtonRect(b);
			if (r.contains(mouse_position))
				renderer->inventory_hovered_button = b;
		}
		return;
	}

	if (!renderer->home_open && crafting_open && crafting_scrollbar_dragging)
	{
		const vec2 center = renderer->getCameraPosition();
		const vec2 mouse_world = renderer->screenToWorldFlat(mouse_position);
		const float thumb_height = CRAFTING_SCROLLBAR_HEIGHT * CRAFTING_VISIBLE_RECIPES / NUM_RECIPES;
		const float thumb_travel = CRAFTING_SCROLLBAR_HEIGHT - thumb_height;
		const float min_thumb_center = center.y - CRAFTING_SCROLLBAR_HEIGHT / 2.f + thumb_height / 2.f;
		const float max_thumb_center = min_thumb_center + thumb_travel;
		const float thumb_center = glm::clamp(mouse_world.y - crafting_scrollbar_drag_offset,
											  min_thumb_center, max_thumb_center);
		const float progress = (thumb_center - min_thumb_center) / thumb_travel;
		const int max_first_recipe = NUM_RECIPES - CRAFTING_VISIBLE_RECIPES;
		const int next_first_recipe = static_cast<int>(std::round(progress * max_first_recipe));
		if (next_first_recipe != first_visible_recipe)
		{
			first_visible_recipe = next_first_recipe;
			rebuild_crafting_menu();
		}
		return;
	}

	// vec2 mouse_world_pos = renderer->screenToWorld(mouse_pos);

	/* UI */
	// Save dialog hover check
	if (renderer->save_dialog != SaveDialogState::None)
	{
		renderer->menu_button_hovered = false;
		renderer->menu_item_hovered = -1;
		renderer->save_dialog_hovered = -1;

		const bool confirmation =
			renderer->save_dialog == SaveDialogState::ConfirmLoad ||
			renderer->save_dialog == SaveDialogState::ConfirmOverwrite ||
			renderer->save_dialog == SaveDialogState::ConfirmSaveAndReturnHome ||
			renderer->save_dialog == SaveDialogState::ConfirmReturnHomeWithoutSave;

		const int button_count = confirmation ? 2 : 1;

		for (int index = 0; index < button_count; ++index)
		{
			if (getSaveDialogButtonRect(index, confirmation).contains(mouse_pos))
			{
				renderer->save_dialog_hovered = index;
				break;
			}
		}

		return;
	}

	// Menu button hover check
	renderer->menu_button_hovered = getMenuButtonRect().contains(mouse_position);

	// Find menu item that is hovered
	if (renderer->menu_open)
	{
		renderer->menu_button_hovered = false;
		renderer->menu_item_hovered = -1;

		for (int index = 0; index < 5; ++index)
		{
			if (getMenuItemRect(index).contains(mouse_pos))
			{
				renderer->menu_item_hovered = index;
				break;
			}
		}

		return;
	}

	if (crafting_open)
	{
		renderer->crafting_hover_description = "Hover over a recipe for more information.";
		const vec2 hover = renderer->screenToWorldFlat(mouse_position);
		const vec2 center = renderer->getCameraPosition();
		const float first_row_y = center.y -
								  (CRAFTING_VISIBLE_RECIPES - 1) * CRAFTING_ROW_SPACING / 2.f;
		for (int row = 0; row < CRAFTING_VISIBLE_RECIPES; ++row)
		{
			const float row_y = first_row_y + row * CRAFTING_ROW_SPACING;
			if (hover.x >= center.x - 340.f && hover.x <= center.x + 350.f &&
				glm::abs(hover.y - row_y) <= CRAFTING_ROW_SPACING / 2.f)
			{
				const int recipe_index = first_visible_recipe + row;
				renderer->crafting_hover_description =
					crafting_item_description(RECIPES[recipe_index].potion_texture);
				break;
			}
		}
		return;
	}

	// ring stuff
	last_mouse_pos = mouse_position;
	if (ring.open)
	{
		ring.hovered = get_ring_sector(mouse_position);
	}
}

// Garden tile under a world position. Positions past the garden's edge use the closest edge tile.
bool WorldSystem::find_garden_tile_near(vec2 world_pos, Entity &out_tile) const
{
	const vec2 local = world_pos - world_bounds.min;
	const int col = glm::clamp(static_cast<int>(std::floor(local.x / ground_tile_size)), 0, garden_columns - 1);
	const int row = glm::clamp(static_cast<int>(std::floor(local.y / ground_tile_size)), 0, garden_rows - 1);

	const auto it = grass_tile_lookup.find(row * garden_columns + col);
	if (it == grass_tile_lookup.end())
		return false;

	out_tile = it->second;
	return true;
}

void WorldSystem::snap_to_soil_tile(const glm::vec2 &mouse_world_pos)
{
	/* Snap the target position to the center of the selected garden tile */
	has_valid_throwing_target = false;
	float garden_w = garden_columns * ground_tile_size;
	float garden_h = garden_rows * ground_tile_size;
	vec2 soil_origin = world_bounds.min;

	float local_x = mouse_world_pos.x - soil_origin.x;
	float local_y = mouse_world_pos.y - soil_origin.y;
	if (local_x >= 0 && local_x < garden_w && local_y >= 0 && local_y < garden_h)
	{
		is_in_garden = true;
		int col = static_cast<int>(local_x / ground_tile_size);
		int row = static_cast<int>(local_y / ground_tile_size);

		const int key = row * garden_columns + col;
		const auto it = grass_tile_lookup.find(key);

		if (it != grass_tile_lookup.end())
		{
			throwing_target_soil = it->second;
			has_valid_throwing_target = true;
			mouse_aiming_pos = registry.motions.get(throwing_target_soil).position;
		}

		// for (int i = (int)registry.grassTiles.components.size() - 1; i >= 0; --i)
		// {
		// 	GrassTile &tile = registry.grassTiles.components[i];
		// 	if (tile.column == col && tile.row == row)
		// 	{
		// 		throwing_target_soil = registry.grassTiles.entities[i];
		// 		has_valid_throwing_target = true;
		// 		mouse_aiming_pos = registry.motions.get(throwing_target_soil).position;
		// 		break;
		// 	}
		// }

		// mouse_aiming_pos.x = soil_origin.x + (col + 0.5f) * ground_tile_size;
		// mouse_aiming_pos.y = soil_origin.y + (row + 0.5f) * ground_tile_size;
	}
	else
	{
		is_in_garden = false;
	}
}

static float range_ring_radius(int range_tiles)
{
	return (range_tiles + 0.5f) * ground_tile_size;
}

bool WorldSystem::is_within_throw_range()
{
	if (!has_valid_throwing_target)
		return false;

	const Motion &player_motion = registry.motions.get(player);
	const vec2 player_feet_pos = player_motion.position + vec2(0.f, glm::abs(player_motion.scale.y) / 2.f);
	const glm::vec2 &tile_pos = registry.motions.get(throwing_target_soil).position;

	float distance = glm::distance(player_feet_pos, tile_pos);

	if (distance <= range_ring_radius(MAX_THROW_RANGE_TILES))
	{
		return true;
	}

	return false;
}

vec2 WorldSystem::clampTargetToTileRange(vec2 origin, vec2 target, int range_tiles)
{
	const float radius = range_ring_radius(range_tiles) - 1.f;
	const vec2 offset = target - origin;
	if (glm::length(offset) > radius)
		target = origin + glm::normalize(offset) * radius;

	const vec2 target_tile = glm::floor((target - world_bounds.min) / ground_tile_size);
	return world_bounds.min + (target_tile + vec2(0.5f)) * ground_tile_size;
}

void WorldSystem::resolve_throw_target()
{
	if (!has_valid_throwing_target)
		return;
	if (is_within_throw_range())
		return;

	const Motion &player_motion = registry.motions.get(player);
	const vec2 player_feet_pos = player_motion.position + vec2(0.f, glm::abs(player_motion.scale.y) / 2.f);
	const vec2 tile_pos =
		registry.motions.get(throwing_target_soil).position;

	vec2 clamped_pos = clampTargetToTileRange(player_feet_pos, tile_pos, MAX_THROW_RANGE_TILES);

	snap_to_soil_tile(clamped_pos);
}

void WorldSystem::on_mouse_button(int button, int action, int mod)
{
	if (renderer->evaluation_letter_open){
		if (button == GLFW_MOUSE_BUTTON_LEFT){
			const bool inside = getEvaluationLetterCloseRect().contains(mouse_pos);

			if (action == GLFW_PRESS) {
				letter_close_pressed = inside;
			} else if (action == GLFW_RELEASE) {
				const bool activate = letter_close_pressed && inside;
				letter_close_pressed = false;

				if (activate) close_evaluation_letter();
			}
		}

		return;
	}

	if (renderer->score_history_open) {
		if (button == GLFW_MOUSE_BUTTON_LEFT) {
			const bool inside = getScoreHistoryBackRect().contains(mouse_pos);
			if (action == GLFW_PRESS)
			{
				score_history_back_pressed = inside;
			}
			else if (action == GLFW_RELEASE)
			{
				const bool activate = score_history_back_pressed && inside;
				score_history_back_pressed = false;
				if (activate)
				{
					setMenuOpen(true);
					renderer->home_open = true;
				}
			}
		}
		return;
	}

	// Manual
	if (renderer->manual_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			int hit_item = -1;
			for (int index = 0; index <= MANUAL_BACK_INDEX; ++index)
			{
				if (getManualButtonRect(index).contains(mouse_pos))
				{
					hit_item = index;
					break;
				}
			}

			if (action == GLFW_PRESS)
			{
				manual_item_pressed = hit_item;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_item = manual_item_pressed;
				manual_item_pressed = -1;
				if (pressed_item >= 0 && pressed_item == hit_item)
				{
					if (hit_item == MANUAL_BACK_INDEX)
					{
						const bool return_home = renderer->home_open;
						setMenuOpen(true);
						renderer->home_open = return_home;
					}
					else
						renderer->manual_page = static_cast<ManualPage>(hit_item);
				}
			}
		}
		return;
	}

	// inventory popup: handle its own clicks, nothing reaches the world or the MENU button
	if (renderer->inventory_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		{
			for (int i = 0; i < (int)ring.slots.size(); i++)
			{
				if (getInventoryCellRect(i).contains(mouse_pos))
				{
					renderer->inventory_selected = i;
					renderer->inventory_message = "";
					return;
				}
			}

			if (getInventoryCloseRect().contains(mouse_pos))
				close_inventory();
			else if (getInventoryButtonRect(0).contains(mouse_pos))
				add_selected_to_ring();
			else if (getInventoryButtonRect(1).contains(mouse_pos))
				remove_selected_from_ring();
		}
		return;
	}

	// Crafting Menu
	if (!renderer->home_open && crafting_open && button == GLFW_MOUSE_BUTTON_LEFT)
	{
		if (action == GLFW_RELEASE && crafting_scrollbar_dragging)
		{
			crafting_scrollbar_dragging = false;
			return;
		}

		if (action == GLFW_PRESS)
		{
			const vec2 center = renderer->getCameraPosition();
			const vec2 click = renderer->screenToWorldFlat(mouse_pos);
			const float track_x = center.x + CRAFTING_SCROLLBAR_X_OFFSET;
			const float track_top = center.y - CRAFTING_SCROLLBAR_HEIGHT / 2.f;
			const float track_bottom = center.y + CRAFTING_SCROLLBAR_HEIGHT / 2.f;
			if (std::abs(click.x - track_x) <= CRAFTING_SCROLLBAR_WIDTH / 2.f &&
				click.y >= track_top && click.y <= track_bottom)
			{
				const float thumb_height = CRAFTING_SCROLLBAR_HEIGHT * CRAFTING_VISIBLE_RECIPES / NUM_RECIPES;
				const float thumb_travel = CRAFTING_SCROLLBAR_HEIGHT - thumb_height;
				const int max_first_recipe = NUM_RECIPES - CRAFTING_VISIBLE_RECIPES;
				const float scroll_progress = max_first_recipe > 0
												  ? static_cast<float>(first_visible_recipe) / max_first_recipe
												  : 0.f;
				const float thumb_center = track_top + thumb_height / 2.f + scroll_progress * thumb_travel;
				if (std::abs(click.y - thumb_center) <= thumb_height / 2.f)
				{
					crafting_scrollbar_drag_offset = click.y - thumb_center;
				}
				else
				{
					const float min_thumb_center = track_top + thumb_height / 2.f;
					const float target_center = glm::clamp(click.y, min_thumb_center, min_thumb_center + thumb_travel);
					const float progress = (target_center - min_thumb_center) / thumb_travel;
					first_visible_recipe = static_cast<int>(std::round(progress * max_first_recipe));
					crafting_scrollbar_drag_offset = 0.f;
					rebuild_crafting_menu();
				}
				crafting_scrollbar_dragging = true;
				return;
			}
		}
	}

	/* UI */
	// Handle the dialog before the menu underneath
	if (renderer->save_dialog != SaveDialogState::None)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			const bool confirmation =
				renderer->save_dialog == SaveDialogState::ConfirmLoad ||
				renderer->save_dialog == SaveDialogState::ConfirmOverwrite ||
				renderer->save_dialog == SaveDialogState::ConfirmSaveAndReturnHome ||
				renderer->save_dialog == SaveDialogState::ConfirmReturnHomeWithoutSave;

			const int button_count = confirmation ? 2 : 1;
			int hit_button = -1;

			for (int index = 0; index < button_count; ++index)
			{
				if (getSaveDialogButtonRect(index, confirmation).contains(mouse_pos))
				{
					hit_button = index;
					break;
				}
			}

			if (action == GLFW_PRESS)
			{
				save_dialog_pressed = hit_button;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_button = save_dialog_pressed;
				save_dialog_pressed = -1;

				// Only activate when pressed and released on the same button
				if (pressed_button >= 0 && pressed_button == hit_button)
				{
					handle_save_dialog_button(pressed_button);
				}
			}
		}

		// Block every mouse button from reaching the menu or game
		return;
	}

	// Home Buttons
	if (renderer->home_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			int hit_item = -1;
			for (int index = 0; index < 5; ++index)
			{
				if (getHomeButtonRect(index).contains(mouse_pos))
				{
					hit_item = index;
					break;
				}
			}
			if (action == GLFW_PRESS)
			{
				home_item_pressed = hit_item;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_item = home_item_pressed;
				home_item_pressed = -1;

				if (pressed_item >= 0 && pressed_item == hit_item)
				{
					if (hit_item == 0)
					{
						// Start New Game
						world_mode = WorldMode::TUTORIAL;

						stop_cutscene();

						restart_game();
					}
					else if (hit_item == 1)
					{
						// Load
						open_save_dialog(SaveDialogState::ConfirmLoad);
					}
					else if (hit_item == 2)
					{
						// Score History
						std::vector<ScoreSaveData> scores;
						std::string error;

						if (!SaveSystem::loadScore(scores, SCORE_PATH, error))
						{
							renderer->score_history_text = "Could not load scores";
							std::cerr << "[ERROR] Score load: " << error << '\n';
						}
						else if (scores.empty())
						{
							renderer->score_history_text = "No scores yet";
						}
						else
						{
							int maximum = scores.front().total_score;
							for (const ScoreSaveData &score : scores)
								maximum = std::max(maximum, score.total_score);
							renderer->score_history_text = "Highest Score: " + std::to_string(maximum);
						}

						renderer->score_history_open = true;
						score_history_back_pressed = false;
					}
					else if (hit_item == 3)
					{
						// Manual overlays Home and returns here when closed.
						renderer->manual_page = ManualPage::GettingStarted;
						renderer->manual_open = true;
						manual_item_pressed = -1;
					}
					else if (hit_item == 4)
					{
						// Quit
						glfwSetWindowShouldClose(window, GLFW_TRUE);
					}
				}
			}
		}
		return;
	}

	// Menu Panel Click
	if (renderer->menu_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT)
		{
			int hit_item = -1;

			// Find clicked menu panel button
			for (int index = 0; index < 5; ++index)
			{
				if (getMenuItemRect(index).contains(mouse_pos))
				{
					hit_item = index;
					break;
				}
			}

			if (action == GLFW_PRESS)
			{
				menu_item_pressed = hit_item;
			}
			else if (action == GLFW_RELEASE)
			{
				const int pressed_item = menu_item_pressed;
				menu_item_pressed = -1;

				// Only clicked when relased at the same item
				if (pressed_item >= 0 && pressed_item == hit_item)
				{
					if (hit_item == 0)
					{
						// Resume
						setMenuOpen(false);
					}

					if (hit_item == 1)
					{
						renderer->manual_page = ManualPage::GettingStarted;
						renderer->manual_open = true;
						manual_item_pressed = -1;
						renderer->menu_item_hovered = -1;
					}

					if (hit_item == 2)
					{
						if (tutorial.is_active())
						{
							open_save_dialog(SaveDialogState::LoadUnavailableInTutorial);
							return;
						}

						// Ask before replacing the current game
						open_save_dialog(SaveDialogState::ConfirmLoad);
					}

					if (hit_item == 3)
					{
						if (tutorial.is_active())
						{
							open_save_dialog(SaveDialogState::SaveUnavailableInTutorial);
							return;
						}

						std::error_code error;
						const bool save_exists = std::filesystem::exists(SAVE_PATH, error);

						if (error)
						{
							std::cerr << "[ERROR] Could not check save file: " << error.message() << '\n';
							open_save_dialog(SaveDialogState::SaveFailed);
						}
						else if (save_exists)
						{
							open_save_dialog(SaveDialogState::ConfirmOverwrite);
						}
						else
						{
							save_game_from_menu();
						}
					}

					if (hit_item == 4)
					{
						open_save_dialog(tutorial.is_active()
											 ? SaveDialogState::ConfirmReturnHomeWithoutSave
											 : SaveDialogState::ConfirmSaveAndReturnHome);
					}
				}
			}
		}

		return;
	}

	// Menu Click
	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		const bool inside = getMenuButtonRect().contains(mouse_pos);

		if (action == GLFW_PRESS && inside)
		{
			menu_button_pressed = true;
			return;
		}

		if (action == GLFW_RELEASE && menu_button_pressed)
		{
			menu_button_pressed = false;

			if (inside)
			{
				std::cout << "[UI] Menu clicked\n";
				setMenuOpen(true);
			}

			return;
		}
	}

	if (world_mode == WorldMode::TUTORIAL && button == GLFW_MOUSE_BUTTON_LEFT &&
		getTutorialSkipRect().contains(mouse_pos))
	{
		if (action == GLFW_RELEASE)
			skip_tutorial();
		return;
	}

	if (cutscene.input_locked())
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
			cutscene.click(); // advances say() text
		return;
	}

	// /* Tutorial */
	// if (tutorial.is_active() && button == GLFW_MOUSE_BUTTON_LEFT)
	// {
	// 	if (getTutorialSkipRect().contains(mouse_pos))
	// 	{
	// 		if (action == GLFW_RELEASE)
	// 		{
	// 			tutorial.skip();
	// 			world_mode = WorldMode::GAME;

	// 			stop_cutscene();

	// 			restart_game();
	// 		}
	// 		return;
	// 	}

	// 	if (registry.renderRequests.has(tutorial_goal) && getTutorialGoalRect().contains(mouse_pos))
	// 	{
	// 		return;
	// 	}

	// 	const bool over_ui = getTutorialInstructionRect().contains(mouse_pos);
	// 	if (action == GLFW_RELEASE && over_ui)
	// 	{
	// 		if (getTutorialBackRect().contains(mouse_pos) && tutorial.current_step_index() > 0)
	// 		{
	// 			tutorial.back();
	// 			begin_tutorial_step();
	// 		}
	// 		else
	// 		{
	// 			if (getTutorialNextRect().contains(mouse_pos))
	// 			{
	// 				complete_tutorial_step();
	// 			}
	// 		}
	// 		return;
	// 	}
	// 	if (over_ui)
	// 	{
	// 		return;
	// 	}
	// }

	// if (results_open)
	// {
	// 	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	// 	{
	// 		vec2 click = renderer->screenToWorldFlat(mouse_pos);
	// 		for (Entity b : registry.craftingButtons.entities)
	// 		{
	// 			const Motion &m = registry.motions.get(b);
	// 			vec2 half = m.scale / 2.f;
	// 			if (abs(click.x - m.position.x) <= half.x && abs(click.y - m.position.y) <= half.y)
	// 			{
	// 				// continue playing
	// 				while (registry.craftingMenus.entities.size() > 0)
	// 					registry.remove_all_components_of(registry.craftingMenus.entities.back());
	// 				renderer->results_lines.clear();
	// 				results_open = false;
	// 				return;
	// 			}
	// 		}
	// 	}
	// 	return;
	// }

	// while the crafting menu is open, clicks only go to its buttons
	if (crafting_open)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
		{
			vec2 click = renderer->screenToWorldFlat(mouse_pos);
			int clicked = -1;
			for (Entity b : registry.craftingButtons.entities)
			{
				const Motion &m = registry.motions.get(b);
				vec2 half = m.scale / 2.f;
				if (abs(click.x - m.position.x) <= half.x && abs(click.y - m.position.y) <= half.y)
				{
					clicked = registry.craftingButtons.get(b).recipe;
					break;
				}
			}
			// craft after the loop, since crafting rebuilds the buttons
			if (clicked != -1)
				craft(clicked);
		}
		return;
	}

	if (ring.open)
	{
		return;
	}

	if (altar && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		const bool clicked_centre = glm::distance(renderer->screenToWorld(mouse_pos), altar_pos) <= ALTAR_RADIUS;
		const bool player_close = glm::distance(registry.motions.get(player).position, altar_pos) <= ALTAR_RADIUS + 1.5f * ground_tile_size;
		if (clicked_centre && player_close)
		{
			open_crafting();
			return; // this click is used up
		}
	}

	if (getSelectedDecorationType().has_value())
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE &&
			decoration_placement_dragging)
		{
			if (is_in_garden && ring.slots[ring.held].count > 0)
			{
				placeDecorationLine(getDecorationLinePositions(renderer->screenToWorld(mouse_pos)));
			}
			decoration_placement_dragging = false;
			clearDecorationPlacementPreview();
			return;
		}

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && is_in_garden)
		{
			if (pickUpObject())
				return;

			if (ring.slots[ring.held].count <= 0)
				return;

			vec2 player_feet = registry.motions.get(player).position;
			player_feet.y += glm::abs(registry.motions.get(player).scale.y) / 2.f;
			const vec2 start_position = clampTargetToTileRange(
				player_feet, mouse_aiming_pos, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
			decoration_drag_start_tile = ivec2(glm::floor(
				(start_position - world_bounds.min) / ground_tile_size));
			decoration_placement_dragging = true;
			updateDecorationPlacementPreview();
		}
		return;
	}

	if (held_torch.has_value() && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		place_held_torch(mouse_aiming_pos);
		return;
	}

	if (!is_holding_object && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		// open the crafting menu if the player is close to a crafting table
		for (Entity table : registry.craftingTables.entities)
		{
			Motion &table_motion = registry.motions.get(table);
			vec2 distance = glm::abs(renderer->screenToWorld(mouse_pos) - (table_motion.position + table_motion.sprite_offset));
			vec2 half_size = glm::abs(table_motion.scale) / 2.f;
			if (physics_system->isWithinInteractionRange(player, table) && distance.x <= half_size.x && distance.y <= half_size.y)
			{
				open_crafting();
				return; // this click is used up, don't also shoo or pick something up
			}
		}

		if (shooCreature())
		{
			return;
		}
		if (pickUpObject())
		{
			return;
		}
	}

	// Put down the held rock.
	if (is_holding_object && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && registry.objects.has(held_object))
	{
		placeHoldingObject(mouse_aiming_pos);
		return;
	}

	/* seed planting -> sprouts */
	if (is_holding_object && registry.seeds.has(held_object))
	{
		if (feedCreature(button, action))
		{
			return;
		}

		/* Testing: number of flowers before: */
		// int flowers_before = registry.flowers.entities.size();

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && is_in_garden)
		{
			placeHoldingObject(mouse_aiming_pos);
		}
		return;
	}

	if (is_holding_object && !registry.potions.has(held_object))
	{
		return;
	}

	/* Potion Throwing */
	if (button != GLFW_MOUSE_BUTTON_LEFT)
		return;

	Potion &potion = registry.potions.get(throwing_potion);

	if (potion.is_flying || ring.open || !holding_usable(false))
		return;

	if (is_aiming && action == GLFW_PRESS && is_in_garden && has_valid_throwing_target)
	{
		const InventorySlot &slot = ring.slots[ring.held];

		potion.target_element = get_potion_element(slot.type);
		potion.destroys_obstacles = slot.type == ItemType::POTION_5;

		// wind blows the potion downwind of where it was aimed: it lands (and splashes) on another tile
		Entity landing_soil = throwing_target_soil;
		vec2 wind_offset = {0.f, 0.f};
		if (particle_system->is_windy())
		{
			const float drift_tiles = WIND_POTION_DRIFT_MIN_TILES + uniform_dist(rng) * (WIND_POTION_DRIFT_MAX_TILES - WIND_POTION_DRIFT_MIN_TILES);
			const vec2 blown_pos = mouse_aiming_pos + particle_system->get_wind_direction() * drift_tiles * ground_tile_size;
			if (find_garden_tile_near(blown_pos, landing_soil))
			{
				wind_offset = registry.motions.get(landing_soil).position - mouse_aiming_pos;
			}
			printf("[Wind] potion blown %.0f tile(s) %s\n", std::abs(wind_offset.x) / ground_tile_size,
				   particle_system->get_wind_direction().x > 0.f ? "right" : "left");
		}

		// rain makes the potion splatter: the tiles around the centre are random (see PotionSystem::find_splatter_soils)
		potion.splatters = particle_system->is_raining();

		potion.target_soil = landing_soil;
		potion_system->launchPotion(throwing_potion, mouse_aiming_pos, wind_offset);
		is_holding_object = false;
		registry.sortFollows.remove(held_object);

		// Potion& potion = registry.potions.get(throwing_potion);

		use_held_item();
	}
}

/* Shoo a creature the mouse is on, if the player is close enough */
bool WorldSystem::shooCreature()
{
	if (is_holding_object || !is_in_garden)
	{
		return false;
	}

	for (Entity creature : registry.shooables.entities)
	{
		if (is_mouse_over(creature))
		{
			if (physics_system->isWithinInteractionRange(player, creature))
			{
				registry.shooables.get(creature).shooed = true;
				is_aiming = false;

				EaterState state = registry.plantEaters.get(creature).state;
				if (state == EaterState::EVALUATING || state == EaterState::MOVING || state == EaterState::EATING)
					Mix_PlayChannel(-1, slime_scream_sound, 0);

				if (tutorial.is_active())
				{
					tutorial.shoo_eater = true;
				}
			}
			return true;
		}
	}
	return false;
}

bool WorldSystem::feedCreature(int button, int action)
{
	Entity target;
	if (!findFeedTarget(target))
		return false;

	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS &&
		physics_system->isWithinInteractionRange(player, target) && holding_usable(true))
	{
		registry.feedables.get(target).fed = true;
		use_held_item();

		if (!holding_usable(true))
		{
			empty_hands();
		}

		if (tutorial.is_active())
		{
			tutorial.sleep_digger = true;
		}
	}
	return false;
}

bool WorldSystem::findFeedTarget(Entity &target)
{
	for (Entity creature : registry.feedables.entities)
	{
		Motion &creature_motion = registry.motions.get(creature);
		vec2 distance = glm::abs(renderer->screenToWorld(mouse_pos) - creature_motion.position);
		vec2 half_size = glm::abs(creature_motion.scale) / 2.f;
		if (distance.x <= half_size.x && distance.y <= half_size.y)
		{
			target = creature;
			return true;
		}
	}
	return false;
}

void WorldSystem::collectSeed(float elapsed_ms)
{

	Motion &player_motion = registry.motions.get(player);
	vec2 player_position = player_motion.position;

	std::vector<Entity> collected_seeds;

	for (Entity seed : registry.seeds.entities)
	{
		if (is_holding_object && held_object == seed)
		{
			continue;
		}

		Seed &cur_seed = registry.seeds.get(seed);
		if (!cur_seed.is_harvested)
		{
			continue;
		}

		if (cur_seed.pickup_delay_ms > 0.f)
		{
			cur_seed.pickup_delay_ms -= elapsed_ms;
			continue;
		}

		Motion &seed_motion = registry.motions.get(seed);
		vec2 direction = player_position - seed_motion.position;
		float distance = glm::length(direction);

		// trigger distance
		if (!cur_seed.collecting)
		{
			if (distance > 1.5f * ground_tile_size)
			{
				continue;
			}

			// Check if any rock is covering the seed
			bool covered_by_rock = false;
			for (Entity rock : registry.rocks.entities)
			{
				if (!registry.solids.has(rock))
				{
					continue;
				}

				if (registry.motions.get(rock).position == seed_motion.position)
				{
					covered_by_rock = true;
					break;
				}
			}
			if (covered_by_rock)
			{
				continue;
			}

			cur_seed.collecting = true;
			registry.renderRequests.get(seed).layer = RENDER_LAYER::OVERLAY;
		}

		// collecting seed movement speed
		float movement = 300.f * elapsed_ms / 1000.f;
		if (distance > movement)
		{
			seed_motion.position += direction / distance * movement;
			continue;
		}

		for (InventorySlot &slot : ring.slots)
		{
			if (get_item_def(slot.type).texture == registry.renderRequests.get(seed).used_texture)
			{
				slot.count += cur_seed.amount;
				play_item_pickup_sound();

				// Check the player harvesting successfully in tutorial
				if (tutorial.is_active() && cur_seed.source_flower == tutorial.planted_seed)
				{
					tutorial.harvested = true;
				}
				collected_seeds.push_back(seed);
				break;
			}
		}
	}

	for (Entity seed : collected_seeds)
	{
		registry.remove_all_components_of(seed);
	}
}

void WorldSystem::collectMaterial(float elapsed_ms)
{
	Motion &player_motion = registry.motions.get(player);
	const vec2 player_position = player_motion.position;
	std::vector<Entity> collected_materials;

	for (Entity material : registry.materials.entities)
	{
		Material &cur_material = registry.materials.get(material);
		if (cur_material.pickup_delay_ms > 0.f)
		{
			cur_material.pickup_delay_ms -= elapsed_ms;
			continue;
		}

		Motion &material_motion = registry.motions.get(material);
		const vec2 direction = player_position - material_motion.position;
		const float distance = glm::length(direction);

		if (!cur_material.collecting)
		{
			if (distance > 1.5f * ground_tile_size)
				continue;

			cur_material.collecting = true;
		}

		const float movement = 300.f * elapsed_ms / 1000.f;
		if (distance > movement)
		{
			material_motion.position += direction / distance * movement;
			continue;
		}

		material_counts[static_cast<size_t>(cur_material.type)] += cur_material.amount;
		play_item_pickup_sound();
		collected_materials.push_back(material);
	}

	for (Entity material : collected_materials)
		registry.remove_all_components_of(material);
}

/*Pick up an obstacle/decoration*/
bool WorldSystem::pickUpObject()
{
	if (is_holding_object || !is_in_garden)
	{
		return false;
	}

	for (Entity decoration : registry.placedDecorations.entities)
	{
		if (!is_mouse_over(decoration))
			continue;

		if (physics_system->isWithinInteractionRange(player, decoration))
		{
			const ItemType item_type =
				item_type_for_decoration(registry.placedDecorations.get(decoration).type);
			for (InventorySlot &slot : ring.slots)
			{
				if (slot.type == item_type)
				{
					++slot.count;
					play_item_pickup_sound();
					registry.remove_all_components_of(decoration);
					refreshDecorationConnections();
					is_aiming = false;
					return true;
				}
			}
		}
		return true;
	}

	for (Entity obstacle : registry.objects.entities)
	{
		if (is_in_garden && is_mouse_over(obstacle) && registry.objects.get(obstacle).can_pickup)
		{
			if (physics_system->isWithinInteractionRange(player, obstacle))
			{
				holdObject(obstacle);
				is_aiming = false;
			}
			return true;
		}
	}

	for (Entity seed : registry.seeds.entities)
	{
		if (registry.seeds.get(seed).is_harvested)
		{
			continue;
		}

		if (is_mouse_over(seed))
		{
			if (physics_system->isWithinInteractionRange(player, seed))
			{
				// Add the seed to its matching inventory slot.
				for (InventorySlot &slot : ring.slots)
				{
					if (get_item_def(slot.type).texture == registry.renderRequests.get(seed).used_texture)
					{
						slot.count += registry.seeds.get(seed).amount;
						play_item_pickup_sound();
						if (tutorial.is_active())
						{
							tutorial.hidden_seed_collected = true;
						}
						registry.remove_all_components_of(seed);
						is_aiming = false;
						return true;
					}
				}
			}
			return true;
		}
	}

	for (Entity torch : registry.torches.entities)
	{
		// Torch light entities have a large hitbox, but are not inventory items.
		if (registry.renderRequests.get(torch).used_effect == EFFECT_ASSET_ID::TORCH)
			continue;

		if (is_mouse_over(torch))
		{
			if (physics_system->isWithinInteractionRange(player, torch))
			{
				// Add the torch to its matching inventory slot.
				for (InventorySlot &slot : ring.slots)
				{
					if (get_item_def(slot.type).texture == registry.renderRequests.get(torch).used_texture)
					{
						const vec2 torch_position = registry.motions.get(torch).position;
						const Element element = registry.torches.get(torch).element;
						std::optional<Entity> torch_glow;
						for (Entity candidate : registry.torches.entities)
						{
							if (registry.renderRequests.get(candidate).used_effect == EFFECT_ASSET_ID::TORCH &&
								registry.torches.get(candidate).element == element &&
								glm::distance(registry.motions.get(candidate).position, torch_position) <= 1.f)
							{
								torch_glow = candidate;
								break;
							}
						}

						slot.count++;
						play_item_pickup_sound();
						registry.remove_all_components_of(torch);
						if (torch_glow.has_value())
							registry.remove_all_components_of(torch_glow.value());
						is_aiming = false;
						return true;
					}
				}
			}
			return true;
		}
	}

	// for (Entity flower : registry.flowers.entities)
	// {
	// 	if (is_mouse_over(flower) && physics_system->isWithinInteractionRange(player, flower))
	// 	{
	// 		holdObject(flower);
	// 		is_aiming = false;
	// 		return true;
	// 	}
	// }

	return false;
}

bool WorldSystem::findPickupTarget(Entity &out)
{
	for (Entity obstacle : registry.objects.entities)
	{
		if (is_mouse_over(obstacle) && registry.objects.get(obstacle).can_pickup)
		{
			out = obstacle;
			return true;
		}
	}

	for (Entity seed : registry.seeds.entities)
	{
		if (is_mouse_over(seed))
		{
			out = seed;
			return true;
		}
	}

	for (Entity torch : registry.torches.entities)
	{
		const RenderRequest &render_request = registry.renderRequests.get(torch);
		if (render_request.used_effect == EFFECT_ASSET_ID::TORCH ||
			render_request.layer != RENDER_LAYER::WORLD ||
			(held_torch.has_value() && torch == held_torch.value()))
		{
			continue;
		}

		if (is_mouse_over(torch))
		{
			out = torch;
			return true;
		}
	}

	return false;
}

/* */
void WorldSystem::holdObject(Entity object)
{
	if (is_holding_object || !registry.motions.has(object))
	{
		return;
	}

	held_object = object;
	is_holding_object = true;
	registry.solids.remove(object);
	registry.heights.get(held_object).h = HELD_ITEM_HEIGHT;
	registry.sortFollows.remove(object);
	registry.sortFollows.emplace(object, SortFollow{player, 0.1f});

	// // Stop growing the flower
	// if (registry.flowers.has(object))
	// {
	// 	registry.flowers.get(object).growth_paused = true;
	// }

	// std::cout << "Holding objec? " << is_holding_object << std::endl;
}

/* Check and place the held rock, flower, or seeds. */
void WorldSystem::placeHoldingObject(vec2 position)
{
	if (!is_holding_object || !is_in_garden)
	{
		return;
	}

	if (registry.objects.has(held_object))
	{
		calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);

		if (!canPlaceObstacle(
				position,
				registry.colliders.get(held_object).size,
				held_object))
		{
			return;
		}

		if (registry.objects.get(held_object).solid)
			registry.solids.emplace(held_object);
	}
	else if (registry.seeds.has(held_object))
	{
		calculatePlacementPosition(position, MAX_SEED_PLACEMENT_RANGE_TILES);

		if (!canPlantAt(position))
		{
			return;
		}

		plantSeed(position);
		return;
	}
	else
	{
		return;
	}

	registry.motions.get(held_object).position = position;
	registry.heights.get(held_object).h = 0;
	registry.sortFollows.remove(held_object);
	registry.renderRequests.get(held_object).layer = RENDER_LAYER::WORLD;

	// Resume growing the flower
	// if (registry.flowers.has(held_object))
	// {
	// 	registry.flowers.get(held_object).growth_paused = false;
	// }
	if (tutorial.is_active() && registry.rocks.has(held_object))
	{
		tutorial.rock_placed = true;
	}

	is_holding_object = false;
}

bool WorldSystem::canPlantAt(glm::vec2 &position)
{
	// Flowers and seeds need an empty, plantable tile near the player.
	const vec2 local = position - world_bounds.min;

	if (!(local.x >= 0 &&
		  local.x < garden_columns * ground_tile_size &&
		  local.y >= 0 &&
		  local.y < garden_rows * ground_tile_size))
	{
		return false;
	}

	const int col = static_cast<int>(local.x / ground_tile_size);
	const int row = static_cast<int>(local.y / ground_tile_size);

	const auto it = grass_tile_lookup.find(row * garden_columns + col);
	if (it == grass_tile_lookup.end())
	{
		return false;
	}

	// Plantable Check
	const Entity grass = it->second;

	if (!registry.grassTiles.get(grass).plantable)
	{
		return false;
	}

	for (const TutorialPlot &plot : tutorial_plots)
	{
		const bool same_tile = glm::distance(plot.position, position) < 0.5f * ground_tile_size;
		if (same_tile && ring.held != NO_ITEM_EQUIPPED &&
			get_seed_element(ring.slots[ring.held].type) != plot.element)
			return false;
	}

	// If flower already exists
	for (Entity flower : registry.flowers.entities)
	{
		if (flower != held_object && registry.motions.get(flower).position == position)
		{
			return false;
		}
	}

	// Colliders check
	const vec2 seed_half_size = vec2(ground_tile_size / 2.f);

	auto overlaps_seed_tile = [&](Entity obstacle) -> bool
	{
		const Motion &motion = registry.motions.get(obstacle);
		const auto &collider = registry.colliders.get(obstacle);

		const vec2 obstacle_center = motion.position + collider.offset;
		const vec2 distance = glm::abs(position - obstacle_center);
		const vec2 combined_half_size = seed_half_size + collider.size / 2.f;

		return distance.x < combined_half_size.x &&
			   distance.y < combined_half_size.y;
	};

	for (Entity rock : registry.rocks.entities)
	{
		if (overlaps_seed_tile(rock))
		{
			return false;
		}
	}

	for (Entity table : registry.craftingTables.entities)
	{
		if (overlaps_seed_tile(table))
		{
			return false;
		}
	}

	return true;
}

bool WorldSystem::canPlaceSeed(vec2 position)
{
	const ivec2 tile = ivec2(glm::floor(position / ground_tile_size));

	// 2 tiles away from every object
	for (Entity object : registry.objects.entities)
	{
		const ivec2 object_tile = ivec2(glm::floor(registry.motions.get(object).position / ground_tile_size));
		if (abs(object_tile.x - tile.x) <= 1 && abs(object_tile.y - tile.y) <= 1)
			return false;
	}

	return canPlaceObstacle(position, vec2(ground_tile_size * 0.5f), std::nullopt, 0);
}

bool WorldSystem::canPlaceObstacle(
	glm::vec2 &position,
	vec2 obstacle_size,
	std::optional<Entity> ignored_obstacle,
	int tile_margin)
{
	vec2 half_size = obstacle_size / 2.f;

	// Should be within the world
	if (position.x - half_size.x < world_bounds.min.x ||
		position.x + half_size.x > world_bounds.max.x ||
		position.y - half_size.y < world_bounds.min.y ||
		position.y + half_size.y > world_bounds.max.y)
	{
		return false;
	}

	// Should not be placed where player is at
	const Motion &player_motion = registry.motions.get(player);
	const vec2 player_half_size = glm::abs(player_motion.scale) / 2.f;
	const vec2 player_distance = glm::abs(player_motion.position - position);
	const vec2 combined_half_size = half_size + player_half_size;

	if (player_distance.x < combined_half_size.x && player_distance.y < combined_half_size.y)
	{
		return false;
	}

	const vec2 local = position;
	const int center_column = static_cast<int>(local.x / ground_tile_size);
	const int center_row = static_cast<int>(local.y / ground_tile_size);

	for (int i = -tile_margin; i <= tile_margin; i++)
	{
		for (int j = -tile_margin; j <= tile_margin; j++)
		{
			vec2 check_position = position + vec2(i, j) * ground_tile_size;

			const int column = center_column + i;
			const int row = center_row + j;
			if (column < 0 || column >= garden_columns || row < 0 || row >= garden_rows)
			{
				return false;
			}

			const auto tile = grass_tile_lookup.find(row * garden_columns + column);
			if (tile == grass_tile_lookup.end() || !registry.grassTiles.get(tile->second).plantable)
			{
				return false;
			}

			for (Entity flower : registry.flowers.entities)
			{
				if (registry.motions.get(flower).position == check_position)
				{
					return false;
				}
			}

			for (Entity seed : registry.seeds.entities)
			{
				if (registry.motions.get(seed).position == check_position)
				{
					return false;
				}
			}
		}
	}
	for (Entity obstacle : registry.objects.entities)
	{
		if (ignored_obstacle && obstacle == *ignored_obstacle)
		{
			continue;
		}
		const Collider &collider = registry.colliders.get(obstacle);
		vec2 distance = glm::abs(registry.motions.get(obstacle).position + collider.offset - position); // from its collision box
		vec2 combined_half_size = half_size + collider.size / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	for (Entity ai : registry.plantEaters.entities)
	{
		Motion &ai_motion = registry.motions.get(ai);
		vec2 distance = glm::abs(ai_motion.position - position);
		vec2 combined_half_size = half_size + glm::abs(ai_motion.scale) / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	for (Entity ai : registry.obstacleCreators.entities)
	{
		Motion &ai_motion = registry.motions.get(ai);
		vec2 distance = glm::abs(ai_motion.position - position);
		vec2 combined_half_size = half_size + glm::abs(ai_motion.scale) / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	for (Entity table : registry.craftingTables.entities)
	{
		Motion &table_motion = registry.motions.get(table);
		vec2 distance = glm::abs(table_motion.position - position);
		vec2 combined_half_size = half_size + glm::abs(table_motion.scale) / 2.f;
		if (distance.x < combined_half_size.x && distance.y < combined_half_size.y)
		{
			return false;
		}
	}

	return true;
}

void WorldSystem::calculatePlacementPosition(glm::vec2 &position, int range_tiles)
{
	const Motion &player_motion = registry.motions.get(player);

	vec2 player_feet_pos = player_motion.position;
	player_feet_pos.y += glm::abs(player_motion.scale.y) / 2.f;

	const vec2 mouse_world_pos = renderer->screenToWorld(mouse_pos);

	position = clampTargetToTileRange(player_feet_pos, mouse_world_pos, range_tiles);
}

std::optional<DecorationType> WorldSystem::getSelectedDecorationType() const
{
	if (is_holding_object || held_torch.has_value() || ring.held < 0 ||
		static_cast<std::size_t>(ring.held) >= ring.slots.size())
	{
		return std::nullopt;
	}

	switch (ring.slots[ring.held].type)
	{
	case ItemType::FENCE:
		return DecorationType::FENCE;
	case ItemType::WOOD_PATH:
		return DecorationType::WOOD_PATH;
	default:
		return std::nullopt;
	}
}

std::vector<vec2> WorldSystem::getDecorationLinePositions(vec2 target_position)
{
	std::vector<vec2> positions;
	if (!getSelectedDecorationType().has_value() || ring.slots[ring.held].count <= 0)
		return positions;

	const Motion &player_motion = registry.motions.get(player);
	vec2 player_feet = player_motion.position;
	player_feet.y += glm::abs(player_motion.scale.y) / 2.f;

	const vec2 clamped_target = clampTargetToTileRange(
		player_feet, target_position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
	const ivec2 clamped_target_tile = ivec2(glm::floor(
		(clamped_target - world_bounds.min) / ground_tile_size));

	ivec2 target_tile = ivec2(glm::floor(
		(target_position - world_bounds.min) / ground_tile_size));
	target_tile.x = glm::clamp(target_tile.x, 0, garden_columns - 1);
	target_tile.y = glm::clamp(target_tile.y, 0, garden_rows - 1);

	const ivec2 start_tile = decoration_placement_dragging
								 ? decoration_drag_start_tile
								 : clamped_target_tile;
	const ivec2 delta = target_tile - start_tile;
	const bool horizontal = std::abs(delta.x) >= std::abs(delta.y);

	ivec2 end_tile = start_tile;
	if (horizontal)
		end_tile.x = clamped_target_tile.x;
	else
		end_tile.y = clamped_target_tile.y;

	const int start_axis = horizontal ? start_tile.x : start_tile.y;
	const int end_axis = horizontal ? end_tile.x : end_tile.y;
	const int direction = end_axis >= start_axis ? 1 : -1;
	const int tile_count = std::min(
		std::abs(end_axis - start_axis) + 1,
		ring.slots[ring.held].count);

	positions.reserve(static_cast<std::size_t>(tile_count));
	for (int i = 0; i < tile_count; ++i)
	{
		ivec2 tile = start_tile;
		if (horizontal)
			tile.x += direction * i;
		else
			tile.y += direction * i;

		positions.push_back(world_bounds.min +
							(vec2(tile) + vec2(0.5f)) * ground_tile_size);
	}

	return positions;
}

void WorldSystem::clearDecorationPlacementPreview()
{
	for (Entity preview : decoration_placement_previews)
		registry.remove_all_components_of(preview);
	decoration_placement_previews.clear();
}

void WorldSystem::clearHeldDecorationPreview()
{
	if (held_decoration_preview.has_value() &&
		registry.motions.has(held_decoration_preview.value()))
	{
		registry.remove_all_components_of(held_decoration_preview.value());
	}
	held_decoration_preview.reset();
}

void WorldSystem::updateDecorationPlacementPreview()
{
	const std::optional<DecorationType> decoration_type = getSelectedDecorationType();
	if (ring.open || !decoration_type.has_value() ||
		ring.slots[ring.held].count <= 0 || !is_in_garden)
	{
		clearDecorationPlacementPreview();
		clearHeldDecorationPreview();
		return;
	}

	const TEXTURE_ASSET_ID texture =
		*decoration_type == DecorationType::FENCE
			? TEXTURE_ASSET_ID::WOOD_FENCE
			: TEXTURE_ASSET_ID::WOOD_PATH;
	if (!held_decoration_preview.has_value() ||
		!registry.motions.has(held_decoration_preview.value()))
	{
		held_decoration_preview = createSprite(
			renderer, {0.f, 0.f}, {24.f, 24.f}, texture, RENDER_LAYER::PLAYER);
		Animation &animation = registry.animations.emplace(held_decoration_preview.value());
		animation.columns = 4;
		animation.rows = 4;
		animation.row = *decoration_type == DecorationType::FENCE ? 3 : 1;
	}
	const Motion &player_motion = registry.motions.get(player);
	Motion &held_motion = registry.motions.get(held_decoration_preview.value());
	held_motion.position = player_motion.position +
						   vec2(0.f, -glm::abs(player_motion.scale.y) / 2.f - 12.f);
	registry.renderRequests.get(held_decoration_preview.value()).used_texture = texture;
	Animation &held_animation = registry.animations.get(held_decoration_preview.value());
	held_animation.direction = 0;
	held_animation.row = *decoration_type == DecorationType::FENCE ? 3 : 1;

	const std::vector<vec2> positions = getDecorationLinePositions(
		decoration_placement_dragging ? renderer->screenToWorld(mouse_pos) : mouse_aiming_pos);

	while (decoration_placement_previews.size() > positions.size())
	{
		registry.remove_all_components_of(decoration_placement_previews.back());
		decoration_placement_previews.pop_back();
	}

	while (decoration_placement_previews.size() < positions.size())
	{
		Entity preview = createSprite(
			renderer, {0.f, 0.f}, {ground_tile_size, ground_tile_size},
			texture, RENDER_LAYER::WORLD);
		Animation &animation = registry.animations.emplace(preview);
		animation.columns = 4;
		animation.rows = 4;
		animation.row = 3;
		registry.previewPlacement.emplace(preview);
		decoration_placement_previews.push_back(preview);
	}

	const bool can_place_line = canPlaceDecorationLine(positions);
	for (std::size_t i = 0; i < positions.size(); ++i)
	{
		const Entity preview = decoration_placement_previews[i];
		Motion &motion = registry.motions.get(preview);
		motion.position = positions[i];
		registry.renderRequests.get(preview).used_texture = texture;
		Animation &animation = registry.animations.get(preview);
		animation.direction = 0;
		animation.row = *decoration_type == DecorationType::FENCE ? 3 : 1;
		registry.previewPlacement.get(preview).can_place = can_place_line;
	}
}

bool WorldSystem::canPlaceDecorationLine(const std::vector<vec2> &positions)
{
	if (positions.empty() || !getSelectedDecorationType().has_value() ||
		ring.slots[ring.held].count < static_cast<int>(positions.size()))
	{
		return false;
	}

	for (vec2 position : positions)
	{
		if (!canPlaceObstacle(position, {ground_tile_size, ground_tile_size}, std::nullopt, 0))
			return false;
	}

	return true;
}

void WorldSystem::placeDecorationLine(const std::vector<vec2> &positions)
{
	const std::optional<DecorationType> decoration_type = getSelectedDecorationType();
	if (!decoration_type.has_value() || !canPlaceDecorationLine(positions))
		return;

	InventorySlot &slot = ring.slots[ring.held];
	for (vec2 position : positions)
	{
		createDecoration(renderer, *decoration_type, position);
		--slot.count;
	}
	refreshDecorationConnections();

	play_build_sound();

	if (slot.count == 0)
		ring.held = NO_ITEM_EQUIPPED;
}

void WorldSystem::refreshDecorationConnections()
{
	std::unordered_map<int, Entity> fences_by_tile;
	std::unordered_map<int, Entity> paths_by_tile;
	const auto tile_for_position = [](vec2 position)
	{
		return ivec2(glm::floor((position - world_bounds.min) / ground_tile_size));
	};
	const auto tile_key = [](ivec2 tile)
	{
		return tile.y * garden_columns + tile.x;
	};

	for (Entity decoration : registry.placedDecorations.entities)
	{
		if (!registry.motions.has(decoration))
			continue;

		const ivec2 tile = tile_for_position(registry.motions.get(decoration).position);
		if (tile.x >= 0 && tile.x < garden_columns &&
			tile.y >= 0 && tile.y < garden_rows)
		{
			const int key = tile_key(tile);
			if (registry.placedDecorations.get(decoration).type == DecorationType::FENCE)
				fences_by_tile.emplace(key, decoration);
			else
				paths_by_tile.emplace(key, decoration);
		}
	}

	const std::array<ivec2, 4> directions = {
		ivec2(0, -1), ivec2(1, 0), ivec2(0, 1), ivec2(-1, 0)};
	const std::array<std::uint8_t, 4> connection_bits = {
		DecoPath::NORTH, DecoPath::EAST, DecoPath::SOUTH, DecoPath::WEST};
	const std::array<std::uint8_t, 4> opposite_bits = {
		DecoPath::SOUTH, DecoPath::WEST, DecoPath::NORTH, DecoPath::EAST};
	std::unordered_map<int, std::uint8_t> path_connections_by_tile;

	for (const auto &entry : paths_by_tile)
	{
		std::uint8_t connections = 0;
		const ivec2 tile(entry.first % garden_columns, entry.first / garden_columns);
		for (std::size_t i = 0; i < directions.size(); ++i)
		{
			const ivec2 neighbor = tile + directions[i];
			if (neighbor.x >= 0 && neighbor.x < garden_columns &&
				neighbor.y >= 0 && neighbor.y < garden_rows &&
				paths_by_tile.find(tile_key(neighbor)) != paths_by_tile.end())
			{
				connections = static_cast<std::uint8_t>(connections | connection_bits[i]);
			}
		}

		path_connections_by_tile.emplace(entry.first, limitPathConnections(connections));
	}

	for (const auto &entry : fences_by_tile)
	{
		const ivec2 tile(entry.first % garden_columns, entry.first / garden_columns);
		std::uint8_t connections = 0;
		for (std::size_t i = 0; i < directions.size(); ++i)
		{
			const ivec2 neighbor = tile + directions[i];
			if (neighbor.x >= 0 && neighbor.x < garden_columns &&
				neighbor.y >= 0 && neighbor.y < garden_rows &&
				fences_by_tile.find(tile_key(neighbor)) != fences_by_tile.end())
			{
				connections = static_cast<std::uint8_t>(connections | connection_bits[i]);
			}
		}

		const Entity fence = entry.second;
		registry.fences.get(fence).connections = connections;
		const ivec2 frame = decorationFrameForConnections(connections);
		Animation &animation = registry.animations.get(fence);
		animation.direction = frame.x;
		animation.row = frame.y;
	}

	for (const auto &entry : paths_by_tile)
	{
		const ivec2 tile(entry.first % garden_columns, entry.first / garden_columns);
		const std::uint8_t preferred_connections = path_connections_by_tile.at(entry.first);
		std::uint8_t connections = 0;
		for (std::size_t i = 0; i < directions.size(); ++i)
		{
			if ((preferred_connections & connection_bits[i]) == 0)
				continue;

			const ivec2 neighbor = tile + directions[i];
			if (neighbor.x < 0 || neighbor.x >= garden_columns ||
				neighbor.y < 0 || neighbor.y >= garden_rows)
			{
				continue;
			}

			const auto neighbor_connections =
				path_connections_by_tile.find(tile_key(neighbor));
			if (neighbor_connections != path_connections_by_tile.end() &&
				(neighbor_connections->second & opposite_bits[i]) != 0)
			{
				connections = static_cast<std::uint8_t>(connections | connection_bits[i]);
			}
		}

		const Entity path = entry.second;
		registry.decoPaths.get(path).connections = connections;
		const ivec2 frame = pathFrameForConnections(connections);
		Animation &animation = registry.animations.get(path);
		animation.direction = frame.x;
		animation.row = frame.y;
	}
}

// Plant seed after the planting position has been checked.
void WorldSystem::plantSeed(vec2 position)
{
	if (!holding_usable(true))
	{
		return;
	}

	consumeHeldSeed(position);

	if (tutorial.is_active())
	{
		tutorial.seed_plant = true;
	}
}

void WorldSystem::consumeHeldSeed(vec2 position)
{
	registry.remove_all_components_of(held_object);
	is_holding_object = false;
	is_aiming = false;

	TEXTURE_ASSET_ID flower_texture = TEXTURE_ASSET_ID::FLOWER_BLUE;

	InventorySlot &slot = ring.slots[ring.held];
	switch (slot.type)
	{
	case ItemType::SEED_2:
		flower_texture = TEXTURE_ASSET_ID::FLOWER_RED;
		break;
	case ItemType::SEED_3:
		flower_texture = TEXTURE_ASSET_ID::FLOWER_YELLOW;
		break;
	case ItemType::SEED_4:
		flower_texture = TEXTURE_ASSET_ID::FLOWER_WHITE;
		break;
	default:
		break;
	}

	use_held_item();

	Entity flower = createFlower(renderer, position, flower_texture, GrowthStage::SPROUT);
	if (tutorial.is_active() && !tutorial.seed_plant)
	{
		tutorial.planted_seed = flower;
	}

	if (holding_usable(true))
	{
		ItemDef def = get_item_def(ring.slots[ring.held].type);
		Entity seed_bag = createSeed(renderer, registry.motions.get(player).position);
		registry.renderRequests.get(seed_bag).used_texture = def.texture;
		registry.colors.insert(seed_bag, def.tint);
		holdObject(seed_bag);
	}
}

/* Held object will follow players position */
void WorldSystem::update_Holding_Object_Position()
{
	if (is_holding_object)
	{
		registry.motions.get(held_object).position = registry.motions.get(player).position;
	}
}

/* Debug: Check flowers numbers match with expected. */
void WorldSystem::printFlowersNumber(std::string action, int flowers_before)
{
	std::cout << action << " Flowers before: " << flowers_before
			  << ", after: " << registry.flowers.entities.size()
			  << std::endl;
}

void WorldSystem::update_game_hud()
{
	renderer->show_game_hud = world_mode == WorldMode::GAME;
}

// show the crafting menu centred on the screen (the camera follows the player)
void WorldSystem::open_crafting()
{
	if (crafting_open)
		return;
	crafting_open = true;
	first_visible_recipe = 0;
	crafting_scrollbar_dragging = false;
	renderer->crafting_hover_description = "Hover over a recipe for more information.";
	rebuild_crafting_menu();
}

// redraw the menu so the buttons match the current seed counts
void WorldSystem::rebuild_crafting_menu()
{
	while (registry.craftingMenus.entities.size() > 0)
		registry.remove_all_components_of(registry.craftingMenus.entities.back());

	bool can_craft[NUM_RECIPES];
	for (int i = 0; i < 4; ++i)
		renderer->crafting_seed_counts[i] = ring.slots[i].count;
	renderer->material_counts = material_counts;
	for (int i = 0; i < NUM_RECIPES; i++)
	{
		can_craft[i] = true;
		for (const Recipe::Ingredient &ingredient : RECIPES[i].ingredients)
		{
			const int available = ingredient.type == Recipe::Ingredient::Type::SEED
									  ? ring.slots[ingredient.index].count
									  : material_counts[ingredient.index];
			if (available < ingredient.count)
			{
				can_craft[i] = false;
				break;
			}
		}
	}

	createCraftingMenu(renderer, renderer->getCameraPosition(), can_craft, first_visible_recipe);
}

// Consume recipe ingredients and add the resulting potion to inventory.
void WorldSystem::craft(int recipe)
{
	const Recipe &selected_recipe = RECIPES[recipe];
	for (const Recipe::Ingredient &ingredient : selected_recipe.ingredients)
	{
		const int available = ingredient.type == Recipe::Ingredient::Type::SEED
								  ? ring.slots[ingredient.index].count
								  : material_counts[ingredient.index];
		if (available < ingredient.count)
		{
			printf("Not enough ingredients for recipe %d\n", recipe);
			return;
		}
	}

	for (const Recipe::Ingredient &ingredient : selected_recipe.ingredients)
	{
		if (ingredient.type == Recipe::Ingredient::Type::SEED)
			ring.slots[ingredient.index].count -= ingredient.count;
		else
			material_counts[ingredient.index] -= ingredient.count;
	}

	InventorySlot &crafted_item = ring.slots[recipe + 4];
	crafted_item.count += 1;
	renderer->material_counts = material_counts;
	printf("Crafted %s. Inventory: %d\n", get_item_def(crafted_item.type).name, crafted_item.count);

	if (tutorial.is_active())
	{
		tutorial.crafted = true;
	}

	rebuild_crafting_menu();
}

// void WorldSystem::open_results()
// {
// 	if (results_open || session_over) return;
// 	close_crafting(); 
// 	if (ring.open)
// 		close_ring();

// 	score_system->count_flowers(is_holding_object, held_object);

// 	results_open = true;
// 	session_over = true;
// 	createResultsMenu(renderer->getCameraPosition());
// 	renderer->results_lines = {
// 		"Flowers: " + std::to_string(score_system->flower_score()) +
// 			"  (Sprout " + std::to_string(score_system->sprouts) +
// 			"  Bud " + std::to_string(score_system->buds) +
// 			"  Mature " + std::to_string(score_system->matures) + ")",
// 		"Debris Broken: " + std::to_string(score_system->debris_score()),
// 		"Plant Eaters Shooed: " + std::to_string(score_system->shoo_score()),
// 		"Obstacle Creators Slept: " + std::to_string(score_system->sleep_score()),
// 		"Flowers Lost: " + std::to_string(score_system->flower_lost_score()),
// 		"All Colours Bonus: " + std::to_string(score_system->colour_bonus()), 
// 		"Total Score: " + std::to_string(score_system->total_score()),
// 	};

// 	// Save Score
// 	ScoreSaveData score;
// 	score.total_score = score_system->total_score();
// 	std::string error;
// 	if (SaveSystem::saveScore(score, SCORE_PATH, error)) {
// 		SaveSystem::printScoreData(score);
// 	} else {
// 		std::cerr << "[ERROR] Score save: " << error << '\n';
// 		renderer->results_lines.back() += " (history not saved)";
// 	}
// }

// void WorldSystem::update_timer_text()
// {
// 	if (world_mode != WorldMode::GAME)
// 	{
// 		renderer->timer_text.clear();
// 		return;
// 	}

// 	const int seconds = static_cast<int>(std::ceil(static_cast<double>(time_left_ms) / 1000.0));

// 	renderer->timer_text =
// 		std::to_string(seconds / 60) + ":" +
// 		(seconds % 60 < 10 ? "0" : "") +
// 		std::to_string(seconds % 60);
// }

void WorldSystem::close_crafting()
{
	if (!crafting_open)
		return;
	while (registry.craftingMenus.entities.size() > 0)
		registry.remove_all_components_of(registry.craftingMenus.entities.back());
	crafting_open = false;
	first_visible_recipe = 0;
	crafting_scrollbar_dragging = false;
	printf("Crafting menu closed\n");
}
// finding the sector of the hotbar ring being used
int WorldSystem::get_ring_sector(vec2 mouse)
{
	vec2 player_pos = registry.motions.get(player).position + RING_OFFSET;
	vec2 d = renderer->screenToWorld(mouse) - player_pos;
	if (length(d) < RING_DEADZONE)
		return -1;

	int n = (int)ring.slots.size();
	float slice = 2.f * M_PI / n;
	float angle = atan2(d.y, d.x);	   // -pi..pi, y points down
	angle += M_PI / 2.f + slice / 2.f; // slot 0 centred at the top
	angle = fmod(angle + 2.f * M_PI, 2.f * M_PI);
	return (int)(angle / slice);
}

int WorldSystem::get_facing_direction(vec2 mouse) // adapted from get ring sector
{
	const float FACING_DEADZONE = 10.f;
	vec2 d = renderer->screenToWorld(mouse) - registry.motions.get(player).position;
	if (length(d) < FACING_DEADZONE)
		return -1;

	const float slice = 2.f * M_PI / 8.f;
	float angle = atan2(d.y, d.x);	   // -pi..pi, y points down
	angle += M_PI / 2.f + slice / 2.f; // direction 0 (north) centred at the top, going clockwise
	angle = fmod(angle + 2.f * M_PI, 2.f * M_PI);
	return (int)(angle / slice) % 8;
}

// what happens when the player opens the ring
void WorldSystem::open_ring()
{
	if (ring.open)
		return; // never build a second ring
	decoration_placement_dragging = false;
	clearDecorationPlacementPreview();
	clearHeldDecorationPreview();
	ring.open = true;
	ring.hovered = NO_ITEM_EQUIPPED;
	// cancel_throw();  // hook in once the potion throw state exists

	vec2 player_pos = registry.motions.get(player).position;

	// white ring outline
	const int RING_DOTS = 64;
	for (int i = 0; i < RING_DOTS; i++)
	{
		float a = i * 2.f * M_PI / RING_DOTS;
		spawn_ring_dot(player_pos, RING_RADIUS * vec2(cos(a), sin(a)), 6.f);
	}

	// item icons, slot 0 at the top, going clockwise
	int n = (int)ring.slots.size();
	float slice = 2.f * M_PI / n;
	for (int i = 0; i < n; i++)
	{
		float a = -M_PI / 2.f + i * slice; // same layout as the sector math
		vec2 offset = RING_RADIUS * vec2(cos(a), sin(a));
		InventorySlot &slot = ring.slots[i];
		ItemDef def = get_item_def(slot.type);

		Entity e = createSprite(renderer, player_pos + offset, RING_ICON_SIZE, def.texture, RENDER_LAYER::OVERLAY);
		if (is_torch_item(slot.type))
		{
			registry.torches.emplace(e, Torch{get_torch_element(slot.type)});
			Animation &anim = registry.animations.emplace(e);
			anim.columns = 1;
			anim.rows = 8;
			anim.row = 0;
		}
		else if (slot.type == ItemType::FENCE || slot.type == ItemType::WOOD_PATH)
		{
			Animation &anim = registry.animations.emplace(e);
			anim.columns = 4;
			anim.rows = 4;
			anim.row = slot.type == ItemType::FENCE ? 3 : 1;
		}
		// dim the icon when the player has none left
		registry.colors.insert(e, slot.count > 0 ? def.tint : def.tint * 0.35f);
		registry.radialSlots.emplace(e, RadialSlot{i, offset, slot.count});
		registry.pulses.emplace(e);
		registry.pulses.get(e).default_scale = RING_ICON_SIZE;
		registry.pulses.get(e).intensity = 0.12f;

		// counter: one pip per item, rows of 5 under the icon
	}

	if (tutorial.is_active())
	{
		tutorial.open_inventory = true;
	}
}

// helper to make player be able to hold nothing in their hands
void WorldSystem::empty_hands()
{
	if (is_holding_object && registry.seeds.has(held_object))
	{
		registry.remove_all_components_of(held_object);
		is_holding_object = false;
	}
	else if (is_holding_object && registry.potions.has(held_object))
	{
		registry.potions.get(held_object).is_visible = false;
		is_holding_object = false;
		registry.sortFollows.remove(held_object);
	}

	if (held_torch_light.has_value())
		registry.remove_all_components_of(held_torch_light.value());
	if (held_torch.has_value())
		registry.remove_all_components_of(held_torch.value());
	held_torch.reset();
	held_torch_light.reset();
}

void WorldSystem::update_torches()
{
	if (!held_torch.has_value() || !held_torch_light.has_value() ||
		!registry.motions.has(player))
		return;

	if (!registry.sortFollows.has(held_torch.value()))
		registry.sortFollows.emplace(held_torch.value(), SortFollow{player, 0.1f});

	const vec2 player_position = registry.motions.get(player).position;
	registry.motions.get(held_torch.value()).position = player_position + vec2(20.f, -8.f);
	registry.motions.get(held_torch_light.value()).position = player_position;
}

void WorldSystem::place_held_torch(vec2 position)
{
	if (!held_torch.has_value() || !is_in_garden || !has_valid_throwing_target)
		return;

	InventorySlot &slot = ring.slots[ring.held];
	if (slot.count <= 0)
		return;

	calculatePlacementPosition(position, MAX_OBSTACLE_PLACEMENT_RANGE_TILES);
	if (!canPlaceTorch(position))
		return;

	const Element element = registry.torches.get(held_torch.value()).element;
	create_torch(renderer, position, element, false);
	--slot.count;

	if (slot.count == 0)
	{
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	}
}

bool WorldSystem::canPlaceTorch(vec2 position)
{
	if (!canPlaceObstacle(position, {24.f, 34.f}, std::nullopt, 0))
		return false;

	for (Entity torch_entity : registry.torches.entities)
	{
		if (torch_entity != held_torch.value() &&
			registry.renderRequests.get(torch_entity).used_effect != EFFECT_ASSET_ID::TORCH &&
			glm::distance(registry.motions.get(torch_entity).position, position) < ground_tile_size)
		{
			return false;
		}
	}

	return true;
}

// what happens when you close the ring
void WorldSystem::close_ring()
{
	if (!ring.open)
		return;

	if (ring.hovered != NO_ITEM_EQUIPPED)
	{
		ring.held = ring.hovered;
		InventorySlot &slot = ring.slots[ring.held];

		empty_hands();

		if (!is_holding_object && is_torch_item(slot.type) && slot.count > 0)
		{
			const std::pair<Entity, Entity> torch = create_torch(
				renderer, registry.motions.get(player).position,
				get_torch_element(slot.type), true);
			held_torch = torch.first;
			held_torch_light = torch.second;
		}
		// Equip the selected seed bag if hands are free and have seeds remain.
		else if (!is_holding_object && holding_usable(true))
		{
			ItemDef def = get_item_def(slot.type);
			Entity seed_bag = createSeed(renderer, registry.motions.get(player).position);

			// match the selected seed bag
			registry.renderRequests.get(seed_bag).used_texture = def.texture;
			registry.colors.insert(seed_bag, def.tint);
			holdObject(seed_bag);
		}
		else if (!is_holding_object && is_potion_item(slot.type) &&
				 holding_usable(false) && !registry.potions.get(throwing_potion).is_flying)
		{
			holdObject(throwing_potion);
		}

		printf("Holding %s (x%d)\n", get_item_def(slot.type).name, slot.count);
	}

	// remove the ring outline and counter pips
	while (registry.ringDots.entities.size() > 0)
		registry.remove_all_components_of(registry.ringDots.entities.back());

	// remove the item icons
	while (registry.radialSlots.entities.size() > 0)
		registry.remove_all_components_of(registry.radialSlots.entities.back());

	ring.open = false;
}

void WorldSystem::build_ring_hud()
{
	// faint outline
	const int RING_DOTS = 64;
	for (int i = 0; i < RING_DOTS; i++)
	{
		float a = i * 2.f * M_PI / RING_DOTS;
		vec2 offset = RING_HUD_RADIUS * vec2(cos(a), sin(a));
		Entity dot = Entity();
		Motion &m = registry.motions.emplace(dot);
		m.position = RING_HUD_CENTER + offset;
		m.scale = {4.f, 4.f};
		registry.colors.insert(dot, {1.f, 1.f, 1.f});
		registry.renderRequests.insert(dot, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
											 EFFECT_ASSET_ID::EGG,
											 GEOMETRY_BUFFER_ID::RAIN_DROP,
											 RENDER_LAYER::HUD});
		registry.ringDots.emplace(dot, RingDot{offset});
	}

	// 9 positions, slot 0 at the top, going clockwise
	const float slice = 2.f * M_PI / RING_HUD_SLOTS;
	for (int i = 0; i < RING_HUD_SLOTS; i++)
	{
		float a = -M_PI / 2.f + i * slice;
		vec2 offset = RING_HUD_RADIUS * vec2(cos(a), sin(a));
		vec2 pos = RING_HUD_CENTER + offset;
		RadialSlot rs{i, offset, -1};
		Entity e;

		if (i == RING_INVENTORY_SLOT)
		{
			// placeholder art: small wood button with INV
			e = createSprite(renderer, pos, RING_HUD_ICON_SIZE, TEXTURE_ASSET_ID::UI_BTN_WOOD, RENDER_LAYER::HUD);
			registry.colors.insert(e, {1.f, 1.f, 1.f});
			rs.label = "INV";
		}
		else if (ring.loadout[i] == NO_ITEM_EQUIPPED)
		{
			// empty ring position: grey dot
			e = createSprite(renderer, pos, vec2(20.f), TEXTURE_ASSET_ID::UI_BADGE, RENDER_LAYER::HUD);
			registry.colors.insert(e, vec3(0.35f));
		}
		else
		{
			const InventorySlot &slot = ring.slots[ring.loadout[i]];
			ItemDef def = get_item_def(slot.type);
			e = createSprite(renderer, pos, RING_HUD_ICON_SIZE, def.texture, RENDER_LAYER::HUD);
			if (is_torch_item(slot.type))
			{
				registry.torches.emplace(e, Torch{get_torch_element(slot.type)});
				Animation &anim = registry.animations.emplace(e);
				anim.columns = 1;
				anim.rows = 8;
				anim.row = 0;
			}
			registry.colors.insert(e, slot.count > 0 ? def.tint : def.tint * 0.35f);
			rs.count = slot.count;
		}

		registry.radialSlots.emplace(e, rs);
		registry.pulses.emplace(e);
		registry.pulses.get(e).default_scale = registry.motions.get(e).scale;
		registry.pulses.get(e).intensity = 0.12f;
	}

	built_loadout = ring.loadout;
}

// called every frame: makes sure the ring exists and matches the inventory
void WorldSystem::sync_ring_hud()
{
	const bool show = !cutscene.is_playing();
	if (!show)
	{
		if (registry.radialSlots.entities.size() > 0)
			clear_ring_hud();
		return;
	}

	// rebuild if missing (e.g. after a restart) or if what's in the ring changed
	if (registry.radialSlots.entities.size() != RING_HUD_SLOTS || built_loadout != ring.loadout)
	{
		clear_ring_hud();
		build_ring_hud();
	}

	for (Entity e : registry.radialSlots.entities)
	{
		RadialSlot &rs = registry.radialSlots.get(e);
		vec2 size = RING_HUD_ICON_SIZE;

		if (rs.index < RING_ITEM_SLOTS)
		{
			const int item = ring.loadout[rs.index];
			if (item == NO_ITEM_EQUIPPED)
				size = vec2(20.f);
			else
			{
				const InventorySlot &slot = ring.slots[item];
				ItemDef def = get_item_def(slot.type);
				rs.count = slot.count;
				registry.colors.get(e) = slot.count > 0 ? def.tint : def.tint * 0.35f;
				if (item == ring.held)
					size *= 1.3f; // equipped item is drawn bigger
			}
		}

		// the pulse system sets the icon's size from default_scale every frame
		Pulse &p = registry.pulses.get(e);
		p.default_scale = size;
		p.active = false;
	}
}

void WorldSystem::clear_ring_hud()
{
	while (registry.ringDots.entities.size() > 0)
		registry.remove_all_components_of(registry.ringDots.entities.back());
	while (registry.radialSlots.entities.size() > 0)
		registry.remove_all_components_of(registry.radialSlots.entities.back());
}

// which ring icon the mouse (screen pixels) is over, or NO_ITEM_EQUIPPED
int WorldSystem::get_hud_slot(vec2 mouse)
{
	for (Entity e : registry.radialSlots.entities)
	{
		const RadialSlot &rs = registry.radialSlots.get(e);
		vec2 c = RING_HUD_CENTER + rs.offset;
		vec2 half = RING_HUD_ICON_SIZE * 0.65f;
		if (abs(mouse.x - c.x) <= half.x && abs(mouse.y - c.y) <= half.y)
			return rs.index;
	}
	return NO_ITEM_EQUIPPED;
}

// put the item in this slot into the player's hands (same logic close_ring used)
void WorldSystem::equip_slot(int index)
{
	if (index < 0 || index >= (int)ring.slots.size())
		return;

	decoration_placement_dragging = false;
	clearDecorationPlacementPreview();

	ring.held = index;
	InventorySlot &slot = ring.slots[ring.held];

	empty_hands();

	if (!is_holding_object && is_torch_item(slot.type) && slot.count > 0)
	{
		const std::pair<Entity, Entity> torch = create_torch(
			renderer, registry.motions.get(player).position,
			get_torch_element(slot.type), true);
		held_torch = torch.first;
		held_torch_light = torch.second;
	}
	else if (!is_holding_object && holding_usable(true))
	{
		ItemDef def = get_item_def(slot.type);
		Entity seed_bag = createSeed(renderer, registry.motions.get(player).position);
		registry.renderRequests.get(seed_bag).used_texture = def.texture;
		registry.colors.insert(seed_bag, def.tint);
		holdObject(seed_bag);
	}
	else if (!is_holding_object && is_potion_item(slot.type) &&
			 holding_usable(false) && !registry.potions.get(throwing_potion).is_flying)
	{
		holdObject(throwing_potion);
	}

	printf("Holding %s (x%d)\n", get_item_def(slot.type).name, slot.count);

	if (tutorial.is_active())
		tutorial.open_inventory = true; // keeps the "select a seed" tutorial step working
}

void WorldSystem::open_inventory()
{
	if (renderer->inventory_open || crafting_open || renderer->menu_open)
		return;
	renderer->inventory_open = true;
	renderer->menu_button_hovered = false;
	renderer->inventory_selected = -1;
	renderer->inventory_message = "";
	renderer->inventory_hovered_item = -1;
	renderer->inventory_hovered_button = -1;
	refresh_inventory_view();
}

void WorldSystem::close_inventory()
{
	renderer->inventory_open = false;
	renderer->inventory_selected = -1;
	renderer->inventory_message = "";
	renderer->inventory_hovered_item = -1;
	renderer->inventory_hovered_button = -1;
}

int WorldSystem::ring_position_of(int item) const
{
	for (int p = 0; p < RING_ITEM_SLOTS; p++)
		if (ring.loadout[p] == item)
			return p;
	return NO_ITEM_EQUIPPED;
}

void WorldSystem::refresh_inventory_view()
{
	renderer->inventory_items.clear();
	for (int i = 0; i < (int)ring.slots.size(); i++)
	{
		const InventorySlot &slot = ring.slots[i];
		ItemDef def = get_item_def(slot.type);
		renderer->inventory_items.push_back({def.texture, def.tint, slot.count, ring_position_of(i),
											 is_torch_item(slot.type), def.name});
	}
}

void WorldSystem::add_selected_to_ring()
{
	const int item = renderer->inventory_selected;
	if (item < 0 || item >= (int)ring.slots.size())
		return;

	if (ring_position_of(item) != NO_ITEM_EQUIPPED)
	{
		renderer->inventory_message = "Already in the ring";
		return;
	}

	// first empty ring position
	for (int p = 0; p < RING_ITEM_SLOTS; p++)
	{
		if (ring.loadout[p] == NO_ITEM_EQUIPPED)
		{
			ring.loadout[p] = item; // sync_ring_hud sees the change and rebuilds the ring
			renderer->inventory_message = "Added to the ring on key " + std::to_string(p + 1);
			refresh_inventory_view();
			return;
		}
	}
	renderer->inventory_message = "Ring is full - remove something first";
}

void WorldSystem::remove_selected_from_ring()
{
	const int item = renderer->inventory_selected;
	if (item < 0 || item >= (int)ring.slots.size())
		return;

	const int p = ring_position_of(item);
	if (p == NO_ITEM_EQUIPPED)
	{
		renderer->inventory_message = "Not in the ring";
		return;
	}

	ring.loadout[p] = NO_ITEM_EQUIPPED;

	// don't keep holding something that's no longer in the ring
	if (ring.held == item)
	{
		empty_hands();
		ring.held = NO_ITEM_EQUIPPED;
	}

	renderer->inventory_message = "Removed from key " + std::to_string(p + 1);
	refresh_inventory_view();
}

// use one of the held item; seed planting / potion throwing will hook in here later
void WorldSystem::use_held_item()
{
	if (ring.held == NO_ITEM_EQUIPPED)
	{
		return;
	}
	InventorySlot &slot = ring.slots[ring.held];
	if (is_torch_item(slot.type))
		return;
	const char *name = get_item_def(slot.type).name;
	if (slot.count <= 0)
	{
		printf("No %s left\n", name);
		return;
	}
	slot.count--;

	// tutorial: avoid soft lock, always have at least 1
	// if (tutorial.is_active() && slot.type <= ItemType::SEED_4 && slot.count == 0)
	//	slot.count = 1;

	printf("Used %s, %d left\n", name, slot.count);
}

// true if the ring's held item is the right kind (seed or potion) and has some left
bool WorldSystem::holding_usable(bool want_seed)
{
	if (ring.held == NO_ITEM_EQUIPPED)
	{
		return false;
	}
	InventorySlot &slot = ring.slots[ring.held];
	if (want_seed)
		return slot.type <= ItemType::SEED_4 && slot.count > 0;
	return is_potion_item(slot.type) && slot.count > 0;
}

Element WorldSystem::get_potion_element(ItemType type)
{
	switch (type)
	{
	case ItemType::POTION_1:
		return Element::WATER;
	case ItemType::POTION_2:
		return Element::FIRE;
	case ItemType::POTION_3:
		return Element::LIGHTNING;
	case ItemType::POTION_4:
		return Element::ICE;
	default:
		break;
	}
	return Element::NEUTRAL;
}

/* Tutorial Helper Functions */
void WorldSystem::hide_tutorial_ui()
{
	registry.renderRequests.remove(tutorial_panel);
	registry.renderRequests.remove(tutorial_next_btn);
	registry.renderRequests.remove(tutorial_back_btn);
	registry.renderRequests.remove(tutorial_skip_btn);
	registry.renderRequests.remove(tutorial_goal);
	registry.renderRequests.remove(tutorial_tick);
}

void WorldSystem::show_tutorial_ui()
{
	hide_tutorial_ui();
	registry.renderRequests.insert(tutorial_panel, {tutorial.current_texture(),
													EFFECT_ASSET_ID::TEXTURED,
													GEOMETRY_BUFFER_ID::SPRITE,
													RENDER_LAYER::TUTORIAL_PANEL});

	// no Back btn on the first step
	if (tutorial.current_step_index() != 0)
	{
		registry.renderRequests.insert(tutorial_back_btn, {TEXTURE_ASSET_ID::TUTORIAL_BACK,
														   EFFECT_ASSET_ID::TEXTURED,
														   GEOMETRY_BUFFER_ID::SPRITE,
														   RENDER_LAYER::TUTORIAL_BUTTON});
	}

	// the last step shows Final btn instead of Next
	registry.renderRequests.insert(tutorial_next_btn, {tutorial.current_step_index() == 11 ? TEXTURE_ASSET_ID::TUTORIAL_END_BTN : TEXTURE_ASSET_ID::TUTORIAL_NEXT,
													   EFFECT_ASSET_ID::TEXTURED,
													   GEOMETRY_BUFFER_ID::SPRITE,
													   RENDER_LAYER::TUTORIAL_BUTTON});

	registry.renderRequests.insert(tutorial_skip_btn, {TEXTURE_ASSET_ID::TUTORIAL_SKIP,
													   EFFECT_ASSET_ID::TEXTURED,
													   GEOMETRY_BUFFER_ID::SPRITE,
													   RENDER_LAYER::TUTORIAL_BUTTON});

	if (tutorial.current_step_index() != 5 && tutorial.current_step_index() != 11)
	{
		registry.renderRequests.insert(tutorial_goal, {tutorial.current_goal_texture(),
													   EFFECT_ASSET_ID::TEXTURED,
													   GEOMETRY_BUFFER_ID::SPRITE,
													   RENDER_LAYER::TUTORIAL_PANEL});
		show_tutorial_tick();
	}
}

void WorldSystem::show_tutorial_tick()
{
	if (tutorial.is_active() && tutorial.is_done() && registry.renderRequests.has(tutorial_goal) && !registry.renderRequests.has(tutorial_tick))
	{
		registry.renderRequests.insert(tutorial_tick, {TEXTURE_ASSET_ID::TUTORIAL_GOAL_TICK,
													   EFFECT_ASSET_ID::TEXTURED,
													   GEOMETRY_BUFFER_ID::SPRITE,
													   RENDER_LAYER::TUTORIAL_BUTTON});
	}
}

void WorldSystem::begin_tutorial_step()
{
	show_tutorial_ui();

	tutorial_practice_start_position = registry.motions.get(player).position;
	switch (tutorial.current_step_index())
	{
	case 1:
	{
		// rocks can't be picked up any more
		tutorial.show_instruction();
		return;
	}
	case 3:
		tutorial.open_inventory = false;
		break;
	case 4:
		// std::cout << "[Tutorial] STEP 5: Planting: tutorial.seed_plant=" << (tutorial.seed_plant ? "true" : "false")
		// 	<< ", done=" << (tutorial.is_done() ? "true" : "false") << std::endl;
		break;
	case 5:
	{
		tutorial.show_instruction();
		return;
	}
	case 9:
		tutorial.crafted = false;
		break;
	case 11:
	{
		tutorial.show_instruction();
		return;
	}
	default:
		break;
	}
	tutorial.begin_practice();
}

void WorldSystem::initialize_inventory()
{
	ring = RingState();
	held_torch.reset();
	held_torch_light.reset();
	material_counts.fill(0);
	renderer->material_counts = material_counts;

	if (world_mode != WorldMode::TUTORIAL)
	{
		return;
	}

	for (InventorySlot &slot : ring.slots)
		slot.count = 0;
}

bool WorldSystem::is_tutorial_active()
{
	return tutorial.is_active();
}

bool WorldSystem::is_tutorial_instruction_showing()
{
	return tutorial.is_showing_instruction();
}

bool WorldSystem::is_mouse_over(Entity e)
{
	const Motion &m = registry.motions.get(e);

	if (registry.objects.has(e))
	{
		const Collider &c = registry.colliders.get(e);
		vec2 d = glm::abs(renderer->screenToWorld(mouse_pos) - (m.position + c.offset)); // the collision box
		vec2 o = c.size;
		return d.x <= o.x / 2.f && d.y <= o.y / 2.f;
	}

	if (registry.flowers.has(e))
		return is_in_garden && m.position == mouse_aiming_pos;

	vec2 distance = glm::abs(renderer->screenToWorld(mouse_pos) - m.position);
	vec2 half_size = glm::abs(m.scale) / 2.f;
	return distance.x <= half_size.x && distance.y <= half_size.y;
}

bool WorldSystem::find_click_target(Entity &out)
{
	// same order as the click handlers: creatures, rocks, seeds, flowers
	for (Entity e : registry.shooables.entities)
		if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e))
		{
			out = e;
			return true;
		}
	for (Entity e : registry.rocks.entities)
		if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e))
		{
			out = e;
			return true;
		}
	for (Entity e : registry.seeds.entities)
		if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e))
		{
			out = e;
			return true;
		}
	// for (Entity e : registry.flowers.entities)
	//     if (is_mouse_over(e) && physics_system->isWithinInteractionRange(player, e)) { out = e; return true; }
	return false;
}

/* Menu UI Function */
void WorldSystem::setMenuOpen(bool open)
{
	close_inventory();
	if (open && ring.open)
		close_ring();

	renderer->menu_open = open;
	renderer->home_open = false;
	renderer->score_history_open = false;
	renderer->manual_open = false;
	renderer->manual_page = ManualPage::GettingStarted;

	menu_button_pressed = false;
	menu_item_pressed = -1;
	manual_item_pressed = -1;
	home_item_pressed = -1;
	score_history_back_pressed = false;
	renderer->menu_item_hovered = -1;

	renderer->menu_button_hovered = !open && getMenuButtonRect().contains(mouse_pos);
}

/* Save and Load */
GameSaveData WorldSystem::capture_game_state()
{
	GameSaveData data;

	// data.time_left_ms = time_left_ms;

	// Player
	data.player.position = registry.motions.get(player).position;
	data.player.facing = registry.players.get(player).facing;

	// Inventory
	data.inventory.selected_slot =
		(held_torch.has_value() ||
		 (getSelectedDecorationType().has_value() &&
		  ring.slots[ring.held].count > 0))
			? ring.held
			: NO_ITEM_EQUIPPED;

	for (const InventorySlot &slot : ring.slots)
	{
		data.inventory.slots.push_back(InventorySlotSaveData{slot.type, slot.count});
	}
	data.inventory.loadout.assign(ring.loadout.begin(), ring.loadout.end());

	// Held Object
	if (is_holding_object)
	{
		if (registry.rocks.has(held_object))
		{
			// Rock
			data.held_object.kind = HeldObjectKind::Rock;
			data.held_object.small = (registry.renderRequests.get(held_object).used_texture == TEXTURE_ASSET_ID::ROCK_SMALL);
		}
		else if (registry.mushrooms.has(held_object))
		{
			// Mushroom
			data.held_object.kind = HeldObjectKind::Mushroom;
		}
		else if (registry.branches.has(held_object))
		{
			// Branch
			data.held_object.kind = HeldObjectKind::Branch;
		}
	}

	// World rocks
	for (Entity entity : registry.rocks.entities)
	{
		// Held objects are saved separately
		if (is_holding_object && entity == held_object)
			continue;

		RockSaveData rock;
		rock.position = registry.motions.get(entity).position;
		rock.small = registry.rocks.get(entity).small;

		data.world_objects.rocks.push_back(rock);
	}

	// Runtime flower Entity ID -> save-file flower ID
	std::unordered_map<unsigned int, int> flower_save_ids;
	int next_flower_id = 1;

	// Flowers
	for (Entity entity : registry.flowers.entities)
	{
		const Flower &flower = registry.flowers.get(entity);

		FlowerSaveData saved;
		saved.id = next_flower_id++;
		saved.position = registry.motions.get(entity).position;
		saved.mature_texture = flower.mature_texture;
		saved.stage = flower.stage;
		saved.growth_timer_ms = flower.growth_timer_ms;
		saved.seed_spawn_timer_ms = flower.seed_spawn_timer_ms;
		saved.growth_paused = flower.growth_paused;

		flower_save_ids.emplace(static_cast<unsigned int>(entity), saved.id);

		data.flowers.push_back(saved);
	}

	// Ordinary seed bags and harvested seeds
	for (Entity entity : registry.seeds.entities)
	{
		if (is_holding_object && entity == held_object)
			continue;

		Seed &seed = registry.seeds.get(entity);
		const glm::vec2 position = registry.motions.get(entity).position;
		const TEXTURE_ASSET_ID texture = registry.renderRequests.get(entity).used_texture;

		ItemType seed_type = ItemType::SEED_1;

		switch (texture)
		{
		case TEXTURE_ASSET_ID::SEED_BAG_BLUE:
			seed_type = ItemType::SEED_1;
			break;
		case TEXTURE_ASSET_ID::SEED_BAG_RED:
			seed_type = ItemType::SEED_2;
			break;
		case TEXTURE_ASSET_ID::SEED_BAG_YELLOW:
			seed_type = ItemType::SEED_3;
			break;
		case TEXTURE_ASSET_ID::SEED_BAG_WHITE:
			seed_type = ItemType::SEED_4;
			break;

		default:
			std::cerr << "[ERROR] Unsupported seed bag texture\n";
			continue;
		}

		if (seed.is_harvested)
		{
			HarvestedSeedSaveData saved;
			saved.position = position;
			saved.seed_type = seed_type;
			saved.amount = seed.amount;
			saved.pickup_delay_ms = seed.pickup_delay_ms;
			saved.collecting = seed.collecting;

			const auto source = flower_save_ids.find(static_cast<unsigned int>(seed.source_flower));

			if (source != flower_save_ids.end())
			{
				saved.source_flower_id = source->second;
			}
			// Otherwise keep 0: the source flower no longer exists

			data.harvested_seeds.push_back(saved);
		}
		else
		{
			SeedBagSaveData saved;
			saved.position = position;
			saved.seed_type = seed_type;
			saved.amount = seed.amount;

			data.world_objects.seed_bags.push_back(saved);
		}
	}
	// World mushrooms
	for (Entity entity : registry.mushrooms.entities)
	{
		if (is_holding_object && entity == held_object)
			continue;

		data.world_objects.mushrooms.push_back(registry.motions.get(entity).position);
	}

	// World trees
	for (Entity entity : registry.trees.entities)
	{
		data.world_objects.trees.push_back(registry.motions.get(entity).position);
	}

	// World branches
	for (Entity entity : registry.branches.entities)
	{
		if (is_holding_object && entity == held_object)
			continue;

		data.world_objects.branches.push_back(registry.motions.get(entity).position);
	}

	for (Entity entity : registry.placedDecorations.entities)
	{
		const DecorationType type = registry.placedDecorations.get(entity).type;
		if (type == DecorationType::FENCE)
			data.world_objects.fences.push_back(registry.motions.get(entity).position);
		else if (type == DecorationType::WOOD_PATH)
			data.world_objects.paths.push_back(registry.motions.get(entity).position);
	}

	// Garden tile elements
	for (const GrassTile &tile : registry.grassTiles.components)
	{
		if (tile.element == Element::NEUTRAL)
			continue;

		data.grass_tiles.push_back({tile.row, tile.column, tile.element, tile.charge});
	}

	// Day and Night
	data.day_night = {
		days_passed,
		day_night_system->is_night,
		day_night_system->timer_ms};
	const WeatherType weather = particle_system->get_weather();
	data.weather =
		(weather == WeatherType::RAIN ? "RAIN" : weather == WeatherType::WIND ? "WIND"
																			  : "SUNNY");

	// AI
	// Plant eaters and drainers
	for (Entity entity : registry.plantEaters.entities)
	{
		const PlantEater &eater = registry.plantEaters.get(entity);
		const Motion &motion = registry.motions.get(entity);
		const Path &path = registry.paths.get(entity);

		PlantEaterSaveData saved;
		saved.position = motion.position;

		// State
		saved.state = eater.state;
		saved.timer_ms = eater.timer_ms;
		saved.spawn_offscreen = eater.spawn_offscreen;
		saved.drains = eater.drains;

		// Drives
		saved.hunger = eater.hunger;
		saved.fear = eater.fear;

		// Target
		saved.target_tile = eater.target_tile;
		const auto target = flower_save_ids.find(eater.plant_id);

		if (target != flower_save_ids.end())
		{
			saved.target_flower_id = target->second;
		}
		// Otherwise keep 0: no target or the target no longer exists

		// Awareness
		saved.last_known_player_tile = eater.last_known_player_tile;
		saved.confidence = eater.confidence;

		// Movement
		saved.path.tiles = path.tiles;
		saved.path.index = static_cast<int>(path.index);

		// Pending interaction
		saved.shooed = registry.shooables.has(entity) && registry.shooables.get(entity).shooed;

		data.ai.plant_eaters.push_back(saved);
	}

	// Obstacle creators
	for (Entity entity : registry.obstacleCreators.entities)
	{
		const ObstacleCreator &creator = registry.obstacleCreators.get(entity);
		const Motion &motion = registry.motions.get(entity);
		const Path &path = registry.paths.get(entity);

		ObstacleCreatorSaveData saved;
		saved.position = motion.position;

		// State
		saved.state = creator.state;
		saved.timer_ms = creator.timer_ms;
		saved.spawn_offscreen = creator.spawn_offscreen;

		// Movement
		saved.path.tiles = path.tiles;
		saved.path.index = static_cast<int>(path.index);

		// Pending interaction
		saved.fed = registry.feedables.has(entity) && registry.feedables.get(entity).fed;

		data.ai.obstacle_creators.push_back(saved);
	}

	// Placed torches
	for (Entity entity : registry.torches.entities)
	{
		const RenderRequest &request = registry.renderRequests.get(entity);

		// Exclude glow entities, UI icons, and the equipped torch
		if (request.used_effect == EFFECT_ASSET_ID::TORCH ||
			request.layer != RENDER_LAYER::WORLD ||
			(held_torch.has_value() && entity == held_torch.value()))
		{
			continue;
		}

		TorchSaveData saved;
		saved.position = registry.motions.get(entity).position;
		saved.element = registry.torches.get(entity).element;

		data.torches.push_back(saved);
	}

	// Shared AI memory
	ai_system->capture_memory(data.ai);

	// Owned materials
	data.material_counts = material_counts;

	// Dropped materials
	for (Entity entity : registry.materials.entities)
	{
		const Material &material = registry.materials.get(entity);

		MaterialSaveData saved;
		saved.position = registry.motions.get(entity).position;
		saved.type = material.type;
		saved.amount = material.amount;
		saved.pickup_delay_ms = material.pickup_delay_ms;
		saved.collecting = material.collecting;

		data.materials.push_back(saved);
	}
	return data;
}

bool WorldSystem::load_game(const std::filesystem::path &path, std::string &error)
{
	GameSaveData load_data;
	std::string load_error;

	bool load_success = SaveSystem::loadGame(load_data, path, load_error);
	if (!load_success)
	{
		error = load_error;
		return false;
	}

	std::string restore_error;
	bool restore_success = restore_game_state(WorldSetupMode::LOAD_GAME, load_data, restore_error);

	if (!restore_success)
	{
		error = restore_error;
		return false;
	}

	stop_cutscene();

	// Keep the game paused after loading
	setMenuOpen(true);

	SaveSystem::printSaveData(load_data);
	return true;
}

bool WorldSystem::restore_game_state(WorldSetupMode mode, const GameSaveData &data, std::string &error)
{
	error.clear();

	if (!SaveSystem::validateSaveData(data, error))
		return false;

	registry.list_all_components();
	printf("Restoring Saved Game\n");

	while (registry.motions.entities.size() > 0)
		registry.remove_all_components_of(registry.motions.entities.back());

	registry.list_all_components();

	// Load currently restores the main game
	tutorial.skip();
	world_mode = WorldMode::GAME;
	cleanup_tutorial();

	// Reset transient gameplay state
	is_holding_object = false;
	held_object = Entity{0};
	renderer->fog_radius = 100000.f;
	renderer->fog_wall_locked = false;
	bezier_system.cancel_bezier_animations();

	crafting_open = false;
	// results_open = false;
	// session_over = false;
	score_system->reset();
	// renderer->results_lines.clear();

	is_aiming = false;
	is_in_garden = false;
	has_valid_throwing_target = false;
	throwing_target_soil = Entity{0};

	placement_preview.reset();
	panel.reset();
	decoration_placement_previews.clear();
	held_decoration_preview.reset();
	decoration_placement_dragging = false;

	tutorial.reset_checks();

	initialize_inventory();

	// Construct the new world and apply saved data
	setup_game_world(mode, data);

	// Rebuild navigation now, then restore shared AI memory
	ai_system->restore_memory(data.ai);

	return true;
}

GameSaveData WorldSystem::make_initial_game_state()
{
	GameSaveData data;

	data.version = SaveSystem::CURRENT_SAVE_VERSION;
	// data.time_left_ms = SESSION_LENGTH_MS;

	// Player
	data.player.position = {world_bounds.max.x / 2, world_bounds.max.y / 2};
	data.player.facing = 4;

	// Inventory
	const RingState defaults;
	data.inventory.selected_slot = NO_ITEM_EQUIPPED;

	for (const InventorySlot &slot : defaults.slots)
	{
		data.inventory.slots.push_back({slot.type, slot.count});
	}
	data.inventory.loadout.assign(defaults.loadout.begin(), defaults.loadout.end());

	// Held Object
	data.held_object.kind = HeldObjectKind::None;

	// Day and Night
	data.day_night.timer_ms = DAY_START_TIME * DAY_NIGHT_SWITCH_MS;

	return data;
}

void WorldSystem::open_save_dialog(SaveDialogState state)
{
	const bool from_home = renderer->home_open ||
						   (renderer->save_dialog != SaveDialogState::None && save_dialog_from_home);
	// Keep the game paused behind the dialog
	setMenuOpen(true);
	renderer->home_open = from_home;
	save_dialog_from_home = from_home;

	renderer->save_dialog = state;
	renderer->save_dialog_hovered = -1;
	save_dialog_pressed = -1;
}

void WorldSystem::close_save_dialog()
{
	const bool return_home = save_dialog_from_home;
	save_dialog_from_home = false;
	renderer->save_dialog = SaveDialogState::None;
	renderer->save_dialog_hovered = -1;
	save_dialog_pressed = -1;

	// Return to the screen that opened the dialog.
	setMenuOpen(true);
	renderer->home_open = return_home;
}

void WorldSystem::save_game_from_menu(bool return_home_on_success)
{
	if (tutorial.is_active())
	{
		open_save_dialog(SaveDialogState::SaveUnavailableInTutorial);
		return;
	}

	const GameSaveData data = capture_game_state();
	std::string error;

	if (SaveSystem::saveGame(data, SAVE_PATH, error))
	{
		SaveSystem::printSaveData(data);
		std::cout << "[INFO] Data save successful\n";

		if (return_home_on_success)
		{
			close_save_dialog();
			renderer->home_open = true;
		}
		else
		{
			open_save_dialog(SaveDialogState::SaveSucceeded);
		}
	}
	else
	{
		std::cerr << "[ERROR] Data save error: "
				  << error << '\n';

		open_save_dialog(SaveDialogState::SaveFailed);
	}
}

void WorldSystem::handle_save_dialog_button(int index)
{
	const SaveDialogState state = renderer->save_dialog;

	if (state == SaveDialogState::None)
		return;

	// Cancel or OK
	if (index == 0)
	{
		close_save_dialog();
		return;
	}

	if (index != 1)
		return;

	switch (state)
	{
	case SaveDialogState::ConfirmSaveAndReturnHome:
		save_game_from_menu(true);
		break;

	case SaveDialogState::ConfirmReturnHomeWithoutSave:
		close_save_dialog();
		renderer->home_open = true;
		break;

	case SaveDialogState::ConfirmOverwrite:
		save_game_from_menu();
		break;

	case SaveDialogState::ConfirmLoad:
	{
		const bool from_home = save_dialog_from_home;
		if (tutorial.is_active() && !from_home)
		{
			open_save_dialog(SaveDialogState::LoadUnavailableInTutorial);
			return;
		}

		std::string error;

		if (load_game(SAVE_PATH, error))
		{
			std::cout << "[INFO] Data load successful\n";
			close_save_dialog();
			if (from_home)
				setMenuOpen(false);
		}
		else
		{
			std::cerr << "[ERROR] Data load error: "
					  << error << '\n';

			open_save_dialog(SaveDialogState::LoadFailed);
		}

		break;
	}

	default:
		// One-button dialogs only accept index 0
		break;
	}
}

void WorldSystem::update_occlusion_fade(float elapsed_ms)
{
	Motion &pm = registry.motions.get(player);
	vec2 p = pm.position;
	float player_key = p.y + pm.scale.y / 2.f;
	float k = std::min(1.f, elapsed_ms / 100.f);

	for (size_t i = 0; i < registry.occlusionFades.size(); i++)
	{
		OcclusionFade &f = registry.occlusionFades.components[i];
		Motion &m = registry.motions.get(registry.occlusionFades.entities[i]);
		vec2 draw_pos = m.position + m.sprite_offset; // where the sprite is drawn

		bool in_front = draw_pos.y + m.scale.y / 2.f > player_key; // drawn after the player
		bool inside = std::abs(p.x - draw_pos.x) < f.zone_half_width * m.scale.x && p.y > draw_pos.y + f.zone_top * m.scale.y && p.y < draw_pos.y + f.zone_bottom * m.scale.y;

		f.alpha += ((in_front && inside ? f.min_alpha : 1.f) - f.alpha) * k;
	}
}

// bool WorldSystem::is_crow_flight_complete()
// {
//     const auto status = cutscene.get_bezier_animation_status(crow_flight_id);

//     if (!status || *status == BezierAnimationStatus::CANCELLED) {
//         stop_cutscene();
//         return false;
//     }

//     return *status == BezierAnimationStatus::COMPLETED;
// }

void WorldSystem::cleanup_visit_crow()
{
	// crow_flight_id = 0;

	if (!active_visit_crow)
		return;

	registry.remove_all_components_of(*active_visit_crow);
	active_visit_crow.reset();
}

void WorldSystem::stop_cutscene()
{
	if (active_weekly_crow_day){
        const int interrupted_day = *active_weekly_crow_day;

        pending_weekly_crow_day = interrupted_day;
        active_weekly_crow_day.reset();

        // Retry from the next game day
        weekly_crow_retry_day = days_passed + 1;

        printf(
            "Weekly Crow interrupted: scheduled DAY %d, retry from DAY %d\n",
            interrupted_day + 1,
            weekly_crow_retry_day + 1);
    }
	cutscene.stop();
	hide_panel();
	cleanup_visit_letter();
    cleanup_visit_crow();
	Mix_HaltChannel(CUTSCENE_SFX_CHANNEL);
	cleanup_tutorial();
	stop_intro_music();
}

void WorldSystem::play_crow_visit(const std::vector<std::string> &lines, bool deliver_letter)
{
	stop_cutscene();

	// Count flower when crow visits with letter
	if (deliver_letter){
        score_system->count_flowers(is_holding_object, held_object);
		score_system->count_decorations(is_holding_object, held_object);
    }

	const vec2 player_pos = registry.motions.get(player).position;
	vec2 perch;
	float perch_h;
	if (!findCrowTreeSpot(player_pos, CROW_TREE_SEARCH_DIST, perch, perch_h) || deliver_letter)
	{
		perch = player_pos + vec2(0.f, 0.f);
		;
		if (is_holding_object)
		{
			perch += vec2(80.f, 0.f); // no tree nearby, land next to the player
			perch_h = 0.f;
		}
		else
		{
			perch_h = 100.f;
		}
	}
	Entity crow = createCrowOffscreen(renderer, perch, {600.f, -300.f});
	active_visit_crow = crow;

	std::function<void()> release_letter;
	std::function<bool()> is_letter_landed;
	std::function<void()> open_letter;
	std::function<bool()> is_letter_closed;

	if (deliver_letter){
		const vec2 landing_ground = perch + vec2(0.f, 80.f);

		release_letter = [this, crow, landing_ground] {
			if (!start_letter_delivery(crow, landing_ground)){
				stop_cutscene();
			}
		};

		is_letter_landed = [this] {
			return letter_landed;
		};

		open_letter = [this] {
			open_evaluation_letter();
		};

		is_letter_closed = [this] {
			return letter_closed;
		};
	}


	Cutscene s = crow_visit_script(crow, player_pos, perch, perch_h, lines,
		release_letter, is_letter_landed, open_letter, is_letter_closed);
	s.call([this] {
		cleanup_visit_letter(); 
		active_visit_crow.reset();
		complete_weekly_crow_visit();
	});
	cutscene.play(s);
}

void WorldSystem::start_tutorial()
{
	stop_cutscene();

	auto tile_pos = [](int column, int row)
	{ return (vec2(column, row) + 0.5f) * ground_tile_size; };
	const int ALTAR_COL = garden_columns / 2;
	const int ALTAR_ROW = garden_rows / 2;

	altar_pos = tile_pos(ALTAR_COL, ALTAR_ROW);
	altar = createSprite(renderer, altar_pos, vec2(13.f) * ground_tile_size, TEXTURE_ASSET_ID::ALTAR, RENDER_LAYER::GROUND);

	const vec2 player_spawn = tile_pos(ALTAR_COL, ALTAR_ROW + 2);
	registry.motions.get(player).position = player_spawn;

	renderer->fog_radius = 14.f * ground_tile_size;
	renderer->fog_centre = altar_pos;
	renderer->fog_wall_locked = true;

	int d = 9;
	tutorial_plots.clear();

	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW - d), Element::ICE, true}); // NW
	altar = createSprite(renderer, tile_pos(ALTAR_COL - d, ALTAR_ROW - d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND);
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW - d), Element::FIRE, true}); // NE
	altar = createSprite(renderer, tile_pos(ALTAR_COL + d, ALTAR_ROW - d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND);
	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW + d), Element::WATER, true}); // SW
	altar = createSprite(renderer, tile_pos(ALTAR_COL - d, ALTAR_ROW + d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND);
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW + d), Element::LIGHTNING, true}); // SE
	altar = createSprite(renderer, tile_pos(ALTAR_COL + d, ALTAR_ROW + d), vec2(3.f) * ground_tile_size, TEXTURE_ASSET_ID::SMOL_ALTAR, RENDER_LAYER::GROUND);

	d -= 2;
	// primed plots: ground starts charged once, so a seed planted here grows one stage for free
	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW - d), Element::ICE, false});	   // NW
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW - d), Element::FIRE, false});	   // NE
	tutorial_plots.push_back({tile_pos(ALTAR_COL - d, ALTAR_ROW + d), Element::WATER, false});	   // SW
	tutorial_plots.push_back({tile_pos(ALTAR_COL + d, ALTAR_ROW + d), Element::LIGHTNING, false}); // SE

	// restrict planting
	for (GrassTile &tile : registry.grassTiles.components)
		tile.plantable = false;
	for (const TutorialPlot &plot : tutorial_plots)
	{
		if (!plot.drips)
			continue;
		if (GrassTile *tile = tile_at(plot.position))
			tile->plantable = true;
	}

	renderer->dream_ground = true;

	/* Tutorial UI Setup */
	TutorialUI tuto_ui = createTutorialUI(renderer);
	tutorial_panel = tuto_ui.panel;
	tutorial_next_btn = tuto_ui.next_btn;
	tutorial_back_btn = tuto_ui.back_btn;
	tutorial_skip_btn = tuto_ui.skip_btn;
	tutorial_goal = tuto_ui.goal;
	tutorial_tick = tuto_ui.tick;

	registry.renderRequests.remove(tutorial_panel);
	registry.renderRequests.remove(tutorial_next_btn);
	registry.renderRequests.remove(tutorial_back_btn);
	registry.renderRequests.remove(tutorial_goal);

	const vec2 perch = altar_pos;
	const float perch_h = 40.f;
	Entity crow = createCrowOffscreen(renderer, perch, {900.f, 0.f});
	active_visit_crow = crow;

	start_intro_music();
	auto set_layers = [this](int n)
	{ set_intro_layers(n); };

	Cutscene s = tutorial_intro_script(crow, player_spawn, perch, perch_h, crow_caw_sound);
	s.call([this]
		   {
		tutorial.start();
		ring.slots[0].count = 1; });
	tutorial_main_script(s, crow, tutorial, [this]
						 {
		for (int i = 1; i < 4; i++)
			ring.slots[i].count = 1; }, set_layers);
	tutorial_finale_script(s, crow, perch, [this]
						   {
							   empty_hands();
							   ring.held = NO_ITEM_EQUIPPED;
							   for (int i = 0; i < 4; i++)
								   ring.slots[i].count = 0; // crow STEAL<S :0
						   },
						   set_layers, [this]
						   { enter_game_from_tutorial(); });
	cutscene.play(s);
}

void WorldSystem::enter_game_from_tutorial()
{
	const vec2 player_pos = registry.motions.get(player).position;

	tutorial_plots.clear();
	altar.reset();
	active_visit_crow.reset();
	renderer->dream_ground = false;
	stop_intro_music();

	GameSaveData data = make_initial_game_state();
	data.player.position = player_pos;
	std::string error;
	if (!restore_game_state(WorldSetupMode::NEW_GAME, data, error))
		std::cerr << "[ERROR] Tutorial -> game: " << error << std::endl;

	set_flag(ProgressFlag::TUTORIAL_DONE);
}

void WorldSystem::show_panel(TEXTURE_ASSET_ID texture)
{
	hide_panel();
	const UIRect rect = getTutorialInstructionRect();
	panel = createSprite(renderer, rect.position + rect.size / 2.f, rect.size, texture, RENDER_LAYER::TUTORIAL_PANEL);
}

void WorldSystem::hide_panel()
{
	if (panel.has_value())
	{
		registry.remove_all_components_of(panel.value());
		panel.reset();
	}
}

bool WorldSystem::start_letter_delivery(Entity crow, vec2 landing_ground)
{
    cleanup_visit_letter();

    if (!registry.motions.has(crow) || !registry.heights.has(crow)) {
        return false;
    }

    // Read the actual release position when this function runs
    const vec3 start = vec3(registry.motions.get(crow).position, registry.heights.get(crow).h);

    const float dir = landing_ground.x >= start.x ? 1.f : -1.f;

    const float height_scale = start.z / 220.f;
    const vec3 origin = vec3(landing_ground - vec2(10.f * dir, 0.f), 0.f);

    const vec3 right_turn = origin + vec3(100.f * dir, 0.f, 125.f * height_scale);
    const vec3 left_turn = origin + vec3(-50.f * dir, 0.f, 50.f * height_scale);
    const vec3 landing = vec3(landing_ground, 0.f);

    bezier::CubicBezierSegment first;
    first.p0 = start;
    first.p1 = start + vec3(20.f * dir, 0.f, -75.f * height_scale);
    first.p2 = right_turn - vec3(75.f * dir, 0.f, 20.f * height_scale);
    first.p3 = right_turn;

    bezier::CubicBezierSegment second;
    second.p0 = right_turn;
    second.p1 = right_turn + vec3(-20.f * dir, 0.f, -75.f * height_scale);
    second.p2 = left_turn - vec3(-75.f * dir, 0.f, 20.f * height_scale);
    second.p3 = left_turn;

    bezier::CubicBezierSegment third;
    third.p0 = left_turn;
    third.p1 = left_turn + vec3(20.f * dir, 0.f, -50.f * height_scale);
    third.p2 = landing;
    third.p3 = landing;

    Entity letter = createEvaluationLetter(renderer, vec2(start.x, start.y), start.z);

    active_visit_letter = letter;

    BezierAnimationSettings settings;
    settings.ease_in_out = true;
    settings.path.segments = {first, second, third};
    settings.segment_durations_ms = {700.f, 500.f, 400.f};

    letter_fall_id = bezier_system.add_bezier_animation(letter, settings);

    if (letter_fall_id == 0) {
        cleanup_visit_letter();
        return false;
    }

    return true;
}

void WorldSystem::update_letter_delivery_state()
{
	if (letter_fall_id == 0) return;

    const auto status = bezier_system.get_bezier_animation_status(letter_fall_id);

    if (!status || *status == BezierAnimationStatus::CANCELLED){
        // Missing/cancelled animation is not a successful landing
        stop_cutscene();
        return;
    }

    if (*status == BezierAnimationStatus::COMPLETED){
        // Preserve the result independently of runner record lifetime
        letter_landed = true;
        letter_fall_id = 0;
    }
}

void WorldSystem::cleanup_visit_letter()
{
	if (active_visit_letter) {
        registry.remove_all_components_of(*active_visit_letter);
        active_visit_letter.reset();
    }

	renderer->evaluation_letter_open = false;
	renderer->evaluation_letter_lines.clear();
	renderer->evaluation_letter_grade.clear();

	letter_close_pressed = false;
	letter_closed = false;

    letter_fall_id = 0;
    letter_landed = false;
}

void WorldSystem::open_evaluation_letter()
{
	if (!letter_landed || !active_visit_letter || !registry.motions.has(*active_visit_letter)){
        stop_cutscene();
        return;
    }

    letter_closed = false;
    letter_close_pressed = false;

    // Temporary contents. Real evaluation data will be connected later.
    renderer->evaluation_letter_lines = {
        "Flower Count:",
        "Element Diversity:",
        "Decoration:",
		"Decoration Diversity:"
    };

	renderer->evaluation_letter_ratings = {
		score_system->flower_rating(),
		score_system->element_variety_rating(),
		score_system->decoration_rating(),
		score_system->decoration_variety_rating()
	};

	renderer->evaluation_letter_grade = score_system->evaluation_grade();

    renderer->evaluation_letter_open = true;
}

void WorldSystem::close_evaluation_letter()
{
	if (!renderer->evaluation_letter_open)
        return;

    renderer->evaluation_letter_open = false;
    renderer->evaluation_letter_lines.clear();
	renderer->evaluation_letter_grade.clear();
    letter_close_pressed = false;

    // Remove the physical letter when the player closes the UI
    if (active_visit_letter){
        registry.remove_all_components_of(*active_visit_letter);
        active_visit_letter.reset();
    }

    // Resume the waiting scene exactly once
    letter_closed = true;
}

void WorldSystem::draw_bezier_preview()
{
	if (!show_bezier_preview)
        return;

    // Current cutscene curve path
    auto segments = cutscene.get_bezier_preview_segments();

    // Independent animation curve
    const auto animation_segments = bezier_system.get_bezier_preview_segments();
    segments.insert(segments.end(), animation_segments.begin(), animation_segments.end());

    if (segments.empty()) return;

    // Apply height to the screen
    const auto to_draw_position = [](const glm::vec3& p) -> vec2 {
        return {p.x, p.y - p.z};
    };

	// Draw line between two point
	const auto draw_line = [](vec2 a, vec2 b)
	{
		const vec2 delta = b - a;
		const float length = glm::length(delta);

		if (length <= 0.f)
			return;

		Entity line = createLine((a + b) * 0.5f, {length, 3.f});
		registry.motions.get(line).angle = std::atan2(delta.y, delta.x);
	};

    for (const auto& segment : segments) {
		// Approximate curve with 48 lines
		const auto samples = bezier::sample_segment_positions(segment, 48);

		for (size_t i = 1; i < samples.size(); ++i)
		{
			draw_line(
				to_draw_position(samples[i - 1]),
				to_draw_position(samples[i]));
		}

		// p0, p3: start point and end point with square
		createLine(to_draw_position(segment.p0), {12.f, 12.f});
		createLine(to_draw_position(segment.p3), {12.f, 12.f});

		// p1, p2: control point as cross
		const vec2 p1 = to_draw_position(segment.p1);
		const vec2 p2 = to_draw_position(segment.p2);

		createLine(p1, {18.f, 3.f});
		createLine(p1, {3.f, 18.f});

		createLine(p2, {18.f, 3.f});
		createLine(p2, {3.f, 18.f});
	}
}

void WorldSystem::reset_weekly_crow_schedule()
{
	pending_weekly_crow_day.reset();
	active_weekly_crow_day.reset();

	crow_intro_mail_pending = (days_passed == 0);
	weekly_crow_retry_day = 0;

	const int week_index = days_passed / WEEKLY_CROW_INTERVAL_DAYS;

    next_weekly_crow_day = (week_index + 1) * WEEKLY_CROW_INTERVAL_DAYS - 1;

    printf(
		"Weekly Crow schedule: current DAY %d, next visit DAY %d\n",
		days_passed + 1, next_weekly_crow_day + 1);
}

void WorldSystem::queue_weekly_crow_visit_if_due()
{
	if (world_mode != WorldMode::GAME || next_weekly_crow_day < 0 ||
		pending_weekly_crow_day.has_value() || active_weekly_crow_day.has_value()){
        return;
    }

    if (days_passed >= next_weekly_crow_day){
        pending_weekly_crow_day = next_weekly_crow_day;

        printf(
            "Weekly Crow queued: scheduled DAY %d, current DAY %d\n",
            *pending_weekly_crow_day + 1,
            days_passed + 1);
    }
}

void WorldSystem::dispatch_crow_visits()
{
	// Wait until a visit can start safely
    if (world_mode != WorldMode::GAME ||
        renderer->menu_open || renderer->evaluation_letter_open || crafting_open ||
        cutscene.is_playing() || active_visit_crow.has_value() ||
		!registry.motions.has(player)){
        return;
    }

	if (crow_intro_mail_pending){
		play_crow_visit(
			{
				"CAW! That was your first evaluation letter.",
				"Next time, I'll have real ratings for you."
			},
			true);

		crow_intro_mail_pending = false;
		return;
	}

    // Weekly delivery has priority
    if (pending_weekly_crow_day && !active_weekly_crow_day && days_passed >= weekly_crow_retry_day){
        const int due_day = *pending_weekly_crow_day;

        play_crow_visit(
            {
                "CAW! That's this week's report.",
                "Let's see how much this place changes by next week!"
            },
            true);

        active_weekly_crow_day = due_day;
        pending_weekly_crow_day.reset();

		weekly_crow_retry_day = 0;

        printf(
            "Weekly Crow started: scheduled DAY %d, current DAY %d\n",
            due_day + 1, days_passed + 1);

        return;
    }

    // Informational weather visits
    if (!has_flag(ProgressFlag::RAIN_TUTORIAL) && particle_system->is_raining()){
        set_flag(ProgressFlag::RAIN_TUTORIAL);
        play_crow_visit(crow_lines(ProgressFlag::RAIN_TUTORIAL));
        return;
    }

    if (!has_flag(ProgressFlag::WIND_TUTORIAL) && particle_system->is_windy()) {
        set_flag(ProgressFlag::WIND_TUTORIAL);
        play_crow_visit(crow_lines(ProgressFlag::WIND_TUTORIAL));
        return;
    }

    if (!has_flag(ProgressFlag::WEATHER_3_TUTORIAL) && particle_system->is_sunny()) {
        set_flag(ProgressFlag::WEATHER_3_TUTORIAL);
        play_crow_visit(crow_lines(ProgressFlag::WEATHER_3_TUTORIAL));
    }
}

void WorldSystem::complete_weekly_crow_visit()
{
	// Introductory/manual/weather visits do not advance the schedule
    if (!active_weekly_crow_day) return;

    const int completed_day = *active_weekly_crow_day;

    active_weekly_crow_day.reset();
	weekly_crow_retry_day = 0;

    // Advance from the scheduled day, not the actual completion day
    next_weekly_crow_day = completed_day + WEEKLY_CROW_INTERVAL_DAYS;

    // Skip missed dates instead of immediately replaying old visits
    while (next_weekly_crow_day <= days_passed) {
        next_weekly_crow_day += WEEKLY_CROW_INTERVAL_DAYS;
    }

    printf(
        "Weekly Crow completed: scheduled DAY %d, next visit DAY %d\n",
        completed_day + 1, next_weekly_crow_day + 1);
}

// range ring
void WorldSystem::draw_range_ring(int range_tiles, vec2 origin)
{
	const int RANGE_DOTS = 64;
	const vec3 INVALID_COLOUR = {0.85f, 0.85f, 0.7f};
	const vec3 VALID_COLOUR = {1.f, 1.f, 1.f};

	// nothing to show or the range size not equal: remove the old ring
	if (range_tiles < 0 || range_tiles != drawn_ring_range)
	{
		while (registry.rangeDots.entities.size() > 0)
			registry.remove_all_components_of(registry.rangeDots.entities.back());
		drawn_ring_range = -1;
	}

	if (range_tiles < 0)
	{
		return;
	}

	// build the ring
	if (registry.rangeDots.entities.empty())
	{
		const float radius = range_ring_radius(range_tiles) + 0.5f * ground_tile_size;
		for (int i = 0; i < RANGE_DOTS; i++)
		{
			float a = i * 2.f * M_PI / RANGE_DOTS;
			Entity dot = Entity();
			Motion &m = registry.motions.emplace(dot);
			m.scale = {4.f, 4.f};
			registry.colors.insert(dot, INVALID_COLOUR);
			registry.renderRequests.insert(dot, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
												 EFFECT_ASSET_ID::EGG,
												 GEOMETRY_BUFFER_ID::RAIN_DROP,
												 RENDER_LAYER::GROUND}); // underneath the player and anyother object
			registry.rangeDots.emplace(dot, RangeDot{radius * vec2(cos(a), sin(a))});
		}
		drawn_ring_range = range_tiles;
	}

	// out of range: faint, smaller dots
	const bool out_of_range = glm::length(renderer->screenToWorld(mouse_pos) - origin) > range_ring_radius(range_tiles);

	for (Entity dot : registry.rangeDots.entities)
	{
		Motion &m = registry.motions.get(dot);
		m.position = origin + registry.rangeDots.get(dot).offset;
		m.scale = out_of_range ? vec2(4.f) : vec2(6.f);
		registry.colors.get(dot) = out_of_range ? INVALID_COLOUR : VALID_COLOUR;
	}
}

GrassTile *WorldSystem::tile_at(vec2 pos)
{
	const vec2 local = pos - world_bounds.min;
	if (local.x < 0.f || local.y < 0.f || local.x >= garden_columns * ground_tile_size || local.y >= garden_rows * ground_tile_size)
		return nullptr;
	const int column = (int)(local.x / ground_tile_size);
	const int row = (int)(local.y / ground_tile_size);
	auto it = grass_tile_lookup.find(row * garden_columns + column);
	if (it == grass_tile_lookup.end())
		return nullptr;
	return &registry.grassTiles.get(it->second);
}

static bool flower_on(vec2 pos)
{
	for (Entity flower : registry.flowers.entities)
		if (glm::distance(registry.motions.get(flower).position, pos) < 0.5f * ground_tile_size)
			return true;
	return false;
}

void WorldSystem::update_drips(float elapsed_ms)
{
	const float DRIP_INTERVAL_MS = 2000.f;
	const float DRIP_HEIGHT = 900.f;
	const float DRIP_SPEED = 900.f;

	for (TutorialPlot &primed : tutorial_plots)
	{
		if (primed.drips || primed.revealed)
			continue;
		for (const TutorialPlot &drip : tutorial_plots)
		{
			if (!drip.drips || drip.element != primed.element || !flower_on(drip.position))
				continue;
			if (GrassTile *tile = tile_at(primed.position))
			{
				tile->plantable = true;
				tile->element = primed.element; // primed: as if a potion already landed here
				tile->charge = TILE_CHARGE_MAX;
			}
			primed.revealed = true;
		}
	}

	for (TutorialPlot &plot : tutorial_plots)
	{
		if (!plot.drips)
			continue;
		plot.drip_timer_ms -= elapsed_ms;
		if (plot.drip_timer_ms > 0.f)
			continue;
		plot.drip_timer_ms = DRIP_INTERVAL_MS;

		Entity drop = Entity();
		Motion &m = registry.motions.emplace(drop);
		m.position = plot.position;
		m.scale = {3.f, 10.f};
		registry.heights.emplace(drop).h = DRIP_HEIGHT;
		registry.colors.insert(drop, element_colour(plot.element));
		registry.renderRequests.insert(drop, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
											  EFFECT_ASSET_ID::EGG,
											  GEOMETRY_BUFFER_ID::RAIN_DROP,
											  RENDER_LAYER::WORLD});
		registry.dripDrops.emplace(drop, DripDrop{plot.element});
	}

	// does what a potion does to that tile when hits ground
	for (int i = (int)registry.dripDrops.entities.size() - 1; i >= 0; --i)
	{
		Entity drop = registry.dripDrops.entities[i];
		float &h = registry.heights.get(drop).h;
		h -= DRIP_SPEED * elapsed_ms / 1000.f;
		if (h > 0.f)
			continue;

		if (GrassTile *tile = tile_at(registry.motions.get(drop).position))
		{
			tile->element = registry.dripDrops.get(drop).element;
			tile->charge = TILE_CHARGE_MAX; // same as a potion landing
		}
		registry.remove_all_components_of(drop);
	}
}

void WorldSystem::play_crow_voice(float elapsed_ms, const std::string &line)
{
	const float CROW_SOUND_GAP_MS = 150.f;

	if (line != renderer->dialogue_text)
	{
		Mix_HaltChannel(CROW_CHANNEL);
		number_sounds_to_play = 0;

		if (!line.empty())
		{
			std::istringstream words(line);
			std::string word;
			while (words >> word)
				number_sounds_to_play++;
			number_sounds_to_play = std::max(1, number_sounds_to_play * 1 / 2);
			crow_sound_timer_ms = 0.f; // first sound right away
		}
	}

	if (number_sounds_to_play <= 0)
		return;

	crow_sound_timer_ms -= elapsed_ms;
	if (crow_sound_timer_ms > 0.f)
		return;

	// play end sound for last word
	if (number_sounds_to_play == 1)
		Mix_PlayChannel(CROW_CHANNEL, crow_end_sounds[rng() % crow_end_sounds.size()], 0);
	else
		Mix_PlayChannel(CROW_CHANNEL, crow_short_sounds[rng() % crow_short_sounds.size()], 0);
	number_sounds_to_play--;
	crow_sound_timer_ms = CROW_SOUND_GAP_MS;
}

void WorldSystem::start_intro_music()
{
	Mix_HaltChannel(INTRO_LEAD_IN_CHANNEL);
	for (int i = 0; i < (int)intro_layers.size(); i++)
		Mix_HaltChannel(INTRO_FIRST_CHANNEL + i);
	Mix_HaltChannel(CUTSCENE_SFX_CHANNEL);
	Mix_HaltMusic();

	for (float &vol : intro_layer_volumes)
		vol = 0.f;
	intro_layers_on = 0;
	intro_layers_started = false;
	intro_music_playing = true;

	Mix_Volume(INTRO_LEAD_IN_CHANNEL, MIX_MAX_VOLUME);
	if (intro_lead_in)
		Mix_PlayChannel(INTRO_LEAD_IN_CHANNEL, intro_lead_in, 0); // play once
	else
		start_intro_layers(); // no lead means skip to layers
}

void WorldSystem::start_intro_layers()
{
	intro_layers_on = max(intro_layers_on, 1);
	if (!intro_layer_volumes.empty())
		intro_layer_volumes[0] = MIX_MAX_VOLUME;

	for (int i = 0; i < (int)intro_layers.size(); i++)
	{
		Mix_Volume(INTRO_FIRST_CHANNEL + i, (int)intro_layer_volumes[i]);
		if (intro_layers[i])
			Mix_PlayChannel(INTRO_FIRST_CHANNEL + i, intro_layers[i], -1); // loop forever
	}
	intro_layers_started = true;
}

void WorldSystem::set_intro_layers(int count)
{
	intro_layers_on = count;
}

void WorldSystem::update_intro_music(float elapsed_ms)
{
	if (!intro_music_playing)
		return;

	const float duck = music_duck;

	if (!intro_layers_started)
	{
		Mix_Volume(INTRO_LEAD_IN_CHANNEL, (int)(MIX_MAX_VOLUME * duck));
		if (!Mix_Playing(INTRO_LEAD_IN_CHANNEL))
			start_intro_layers();
		return;
	}

	const float FADE_SPEED = MIX_MAX_VOLUME / 2000.f;
	for (int i = 0; i < (int)intro_layers.size(); i++)
	{
		const float target = (i < intro_layers_on) ? MIX_MAX_VOLUME : 0.f;
		float &vol = intro_layer_volumes[i];
		if (vol < target)
			vol = std::min(vol + FADE_SPEED * elapsed_ms, target);
		else
			vol = std::max(vol - FADE_SPEED * elapsed_ms, target);
		Mix_Volume(INTRO_FIRST_CHANNEL + i, (int)(vol * duck));
	}
}

void WorldSystem::stop_intro_music()
{

	if (!intro_music_playing)
		return;
	Mix_HaltChannel(INTRO_LEAD_IN_CHANNEL);
	for (int i = 0; i < (int)intro_layers.size(); i++)
		Mix_HaltChannel(INTRO_FIRST_CHANNEL + i);
	intro_music_playing = false;
	intro_layers_started = false;

	Mix_HaltMusic();
	Mix_FadeInMusic(background_music, -1, 2000); // switches to normal one again (will likely change too)
}

void WorldSystem::update_music_duck(float elapsed_ms)
{
	const float DUCKED = 1.f / 3.f;
	const float DOWN_MS = 300.f;
	const float UP_MS = 1000.f;

	const bool talking = !renderer->dialogue_text.empty();
	if (talking)
		music_duck = std::max(music_duck - (1.f - DUCKED) * elapsed_ms / DOWN_MS, DUCKED);
	else
		music_duck = std::min(music_duck + (1.f - DUCKED) * elapsed_ms / UP_MS, 1.f);

	Mix_VolumeMusic((int)(MIX_MAX_VOLUME * music_duck * MUSIC_VOLUME)); // normal song
}

void WorldSystem::cleanup_tutorial()
{
	if (!altar)
		return;
	registry.remove_all_components_of(*altar);
	altar.reset();
	tutorial_plots.clear();
	while (registry.dripDrops.entities.size() > 0)
		registry.remove_all_components_of(registry.dripDrops.entities.back());
	renderer->fog_wall_locked = false;
}
void WorldSystem::play_rain_sound()
{
	if (particle_system->is_raining() && !rain_sound_playing)
	{
		Mix_FadeInChannel(WEATHER_CHANNEL, rain_sound, -1, WEATHER_SOUND_FADE_MS);
		rain_sound_playing = true;
	}
	else if (!particle_system->is_raining() && rain_sound_playing)
	{
		Mix_FadeOutChannel(WEATHER_CHANNEL, WEATHER_SOUND_FADE_MS);
		rain_sound_playing = false;
	}
}

void WorldSystem::play_wind_sound()
{
	if (particle_system->is_windy() && !wind_sound_playing)
	{
		Mix_FadeInChannel(WEATHER_CHANNEL, wind_sound, -1, WEATHER_SOUND_FADE_MS);
		wind_sound_playing = true;
	}
	else if (!particle_system->is_windy() && wind_sound_playing)
	{
		Mix_FadeOutChannel(WEATHER_CHANNEL, WEATHER_SOUND_FADE_MS);
		wind_sound_playing = false;
	}
}

void WorldSystem::play_item_pickup_sound()
{
	if (item_pickup_sounds.empty())
		return;
	Mix_PlayChannel(-1, item_pickup_sounds[rng() % item_pickup_sounds.size()], 0);
}

void WorldSystem::play_build_sound()
{
	if (build_sounds.empty())
		return;
	Mix_PlayChannel(-1, build_sounds[rng() % build_sounds.size()], 0);
}

void WorldSystem::play_slime_eating_sound(float elapsed_ms)
{
	const float CHEW_GAP_MS = 1000.f;
	const float SLURP_GAP_MS = 1500.f;

	for (PlantEater &eater : registry.plantEaters.components)
	{
		if (eater.state != EaterState::EATING)
		{
			eater.eat_sound_timer_ms = 0.f;
			continue;
		}

		eater.eat_sound_timer_ms -= elapsed_ms;
		if (eater.eat_sound_timer_ms > 0.f)
			continue;

		if (eater.drains)
		{
			Mix_PlayChannel(-1, drainer_slurp_sounds[rng() % drainer_slurp_sounds.size()], 0);
			eater.eat_sound_timer_ms = SLURP_GAP_MS;
		}
		else
		{
			Mix_PlayChannel(-1, slime_chew_sounds[rng() % slime_chew_sounds.size()], 0);
			eater.eat_sound_timer_ms = CHEW_GAP_MS;
		}
	}
}
