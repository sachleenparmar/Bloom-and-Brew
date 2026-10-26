// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <cassert>
#include <sstream>

#include "physics_system.hpp"
#include <iostream>

const size_t MAX_RAIN_DROPS = 250;
const float RING_RADIUS = 70.f;
const float RING_DEADZONE = 20.f;
const vec2 RING_OFFSET = {100.f, 0.f};
const vec2 RING_ICON_SIZE = {36.f, 42.f};
const int MAX_PIPS = 10;
const int POTION_PREVIEW_DOT_COUNT = 15;
const int MAX_THROW_RANGE_TILES = 3;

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
		return {"Seed 1", TEXTURE_ASSET_ID::SEED_BAG, {1.f, 1.f, 1.f}};
	case ItemType::SEED_2:
		return {"Seed 2", TEXTURE_ASSET_ID::SEED_BAG, {1.f, 0.6f, 0.6f}};
	case ItemType::SEED_3:
		return {"Seed 3", TEXTURE_ASSET_ID::SEED_BAG, {0.6f, 1.f, 0.6f}};
	case ItemType::SEED_4:
		return {"Seed 4", TEXTURE_ASSET_ID::SEED_BAG, {1.f, 1.f, 0.5f}};
	case ItemType::POTION_1:
		return {"Potion 1", TEXTURE_ASSET_ID::POTION_BLUE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_2:
		return {"Potion 2", TEXTURE_ASSET_ID::POTION_ORANGE, {1.f, 1.f, 1.f}};
	case ItemType::POTION_3:
		return {"Potion 3", TEXTURE_ASSET_ID::POTION_YELLOW, {1.f, 1.f, 1.f}};
	case ItemType::POTION_4:
		return {"Potion 4", TEXTURE_ASSET_ID::POTION_BLUE, {0.7f, 1.f, 0.7f}};
	}
	return {"Unknown", TEXTURE_ASSET_ID::SEED_BAG, {1.f, 1.f, 1.f}};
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
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_redirect);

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

	if (background_music == nullptr || salmon_dead_sound == nullptr || salmon_eat_sound == nullptr)
	{
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n make sure the data directory is present",
				audio_path("music.wav").c_str(),
				audio_path("death_sound.wav").c_str(),
				audio_path("eat_sound.wav").c_str());
		return nullptr;
	}

	return window;
}

void WorldSystem::init(RenderSystem *renderer_arg, PotionSystem *potion_arg, PhysicsSystem *physics_arg)
{
	this->renderer = renderer_arg;
	this->potion_system = potion_arg;
	this->physics_system = physics_arg;
	// Playing background music indefinitely
	Mix_PlayMusic(background_music, -1);
	fprintf(stderr, "Loaded music\n");

	// Set all states to default
	restart_game();
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update)
{
	// set velocity from keys currently held down
	if (registry.motions.has(player))
	{
		const float PLAYER_SPEED = 100.f;
		vec2 dir = {0.f, 0.f};
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
			dir.y -= 1.f;
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
			dir.y += 1.f;
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
			dir.x -= 1.f;
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
			dir.x += 1.f;

		registry.motions.get(player).velocity = dir * PLAYER_SPEED;
	}

	//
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
		}
	}

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
		registry.remove_all_components_of(registry.debugComponents.entities.back());

	// Draw collider outlines while T is held
	if (debugging.in_debug_mode)
	{
		for (Entity e : registry.colliders.entities)
		{
			const Motion &m = registry.motions.get(e);
			const Collider &c = registry.colliders.get(e);
			glm::vec2 ctr = m.position + c.offset;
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
			if (!registry.players.has(motions_registry.entities[i])) // don't remove the player
				registry.remove_all_components_of(motions_registry.entities[i]);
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

	/* Keep track of all the flowers growth timer, after its growth timer expired, it will advanced to next stage */
	for (Entity &flower : registry.flowers.entities)
	{
		Flower &current_flower = registry.flowers.get(flower);

		if (current_flower.growth_timer_ms <= 0)
		{
			continue;
		}
		else
		{
			current_flower.growth_timer_ms -= elapsed_ms_since_last_update;

			if (current_flower.growth_timer_ms <= 0.f)
			{
				RenderRequest &render_request = registry.renderRequests.get(flower);

				render_request.used_texture = current_flower.mature_texture;

				Motion &flower_motion = registry.motions.get(flower);
				flower_motion.scale = {FLOWER_BB_WIDTH, FLOWER_BB_HEIGHT};

				// printFlowersNumber("Growth completed.", flower_before);
			}
		}
	}

	/* M1: Held object follows player */
	update_Holding_Object_Position();

	update_rain();
	for (Entity e : registry.pulses.entities)
	{
		Pulse &p = registry.pulses.get(e);
		Motion &m = registry.motions.get(e);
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

	/* Aim Automatically while a usable potion is selected */
	Potion& potion = registry.potions.get(throwing_potion);
	is_aiming = holding_usable(false) && !ring.open && !is_holding_object;
	potion.is_visible = is_aiming || potion.is_flying;
	const glm::vec2& world_mouse_pos = renderer->screenToWorld(mouse_pos);
	snap_to_soil_tile(world_mouse_pos);

	if (is_aiming && !potion.is_flying){
		const InventorySlot& slot = ring.slots[ring.held];
		ItemDef def = get_item_def(slot.type);

		registry.renderRequests.get(throwing_potion).used_texture = def.texture;

		if (registry.colors.has(throwing_potion))
			registry.colors.get(throwing_potion) = def.tint;
		else
			registry.colors.insert(throwing_potion, def.tint);

		registry.motions.get(throwing_potion).position =
			registry.motions.get(player).position;
	}

	if (is_aiming){
		resolve_throw_target();

		if (has_valid_throwing_target){
			vec2& target_pos = registry.motions.get(throwing_target_soil).position;
			vec2& start_pos = registry.motions.get(player).position;
			vec2 initial_velocity = (target_pos - start_pos) / PotionSystem::FLIGHT_DURATION_SECONDS;
				
			for (Entity e : registry.previewDots.entities){
				PreviewDot& preview_dot = registry.previewDots.get(e);
				Motion& motion = registry.motions.get(e);
				motion.scale = vec2(5.f, 5.f);
				float sample_time = preview_dot.time_fraction * PotionSystem::FLIGHT_DURATION_SECONDS;
				PotionSystem::TrajectoryPoint point = potion_system->calculate_trajectory_point(start_pos, initial_velocity, sample_time);
				motion.position = point.position - vec2(0.f, point.height);
			}
		}
	} else {
		for (Entity e : registry.previewDots.entities){
			Motion& motion = registry.motions.get(e);
			motion.scale = vec2(0.f);
		}
	}

	return true;
}

// Reset the world state to its initial state
void WorldSystem::restart_game()
{
	// Debugging for memory/component leaks
	registry.list_all_components();
	printf("Restarting\n");

	// Remove all entities that we created
	// All that have a motion, we could also iterate over all fish, eels, ... but that would be more cumbersome
	while (registry.motions.entities.size() > 0)
		registry.remove_all_components_of(registry.motions.entities.back());

	// Debugging for memory/component leaks
	registry.list_all_components();

	createGarden();

	// create a new Player
	player = createPlayer(renderer, {window_width_px / 2, window_height_px - 200});
	is_holding_object = false;
	// reset the ring and inventory counts to their starting values
	ring = RingState();

	vec2 position = {(world_bounds.max.x - garden_columns * ground_tile_size) / 2.f,
					 (world_bounds.max.y - garden_rows * ground_tile_size) / 2.f};

	// createFlower(renderer, {250.f, 550.f}, TEXTURE_ASSET_ID::FLOWER_BLUE);
	// createFlower(renderer, {350.f, 550.f}, TEXTURE_ASSET_ID::FLOWER_ORANGE);
	// createFlower(renderer, {450.f, 550.f}, TEXTURE_ASSET_ID::FLOWER_YELLOW);

	createFlower(renderer, position + vec2(0.5, 0.5) * ground_tile_size, TEXTURE_ASSET_ID::FLOWER_BLUE);
	createFlower(renderer, position + vec2(1.5, 0.5) * ground_tile_size, TEXTURE_ASSET_ID::FLOWER_ORANGE);
	createFlower(renderer, position + vec2(2.5, 0.5) * ground_tile_size, TEXTURE_ASSET_ID::FLOWER_YELLOW);

	/* M1 : Create a potion for testing potion trajectory calculation */
	throwing_potion = createPotion(renderer, registry.motions.get(player).position, TEXTURE_ASSET_ID::POTION_BLUE);
	is_aiming = false;
	is_in_garden = false;
	has_valid_throwing_target = false;

	for (int i = 0; i < POTION_PREVIEW_DOT_COUNT; i++){
		float time_fraction = static_cast<float>(i) / (POTION_PREVIEW_DOT_COUNT - 1);
		createPreviewDot(vec2(5, 5), time_fraction);
	}

	/* M1 : Use only blue potion for m1 */
	// createPotion(renderer, {950.f, 200.f}, TEXTURE_ASSET_ID::POTION_ORANGE);
	// createPotion(renderer, {1050.f, 200.f}, TEXTURE_ASSET_ID::POTION_YELLOW);

	createRock(renderer, {640.f, 400.f});
}

// One drop at a random x, with random speed and length so the rain looks natural
void WorldSystem::spawn_rain_drop(float y)
{
	float x = uniform_dist(rng) * window_width_px;
	float speed = 500.f + uniform_dist(rng) * 300.f; // px per second
	float length = 12.f + uniform_dist(rng) * 12.f;
	createRainDrop({x, y}, {0.f, speed}, {2.f, length});
}

void WorldSystem::update_rain()
{

	for (int i = (int)registry.rainDrops.entities.size() - 1; i >= 0; --i)
	{
		Entity e = registry.rainDrops.entities[i];
		Motion &m = registry.motions.get(e);
		if (m.position.y - m.scale.y / 2.f > world_bounds.max.y)
		{
			if (is_raining)
				m.position = {uniform_dist(rng) * world_bounds.max.x, -uniform_dist(rng) * 50.f};
			else
				registry.remove_all_components_of(e);
		}
	}

	if (is_raining)
	{
		while (registry.rainDrops.size() < MAX_RAIN_DROPS)
			spawn_rain_drop(-uniform_dist(rng) * window_height_px);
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
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// for now, we are only interested in collisions that involve the salmon
		if (registry.players.has(entity))
		{
			// Player& player = registry.players.get(entity);

			if (registry.pulses.has(entity_other))
			{
				registry.pulses.get(entity_other).active = true;
			}

			// // Checking Player - Deadly collisions
			// if (registry.deadlys.has(entity_other))
			// {
			// 	// initiate death unless already dying
			// 	if (!registry.deathTimers.has(entity))
			// 	{
			// 		// Scream, reset timer, and make the player sink
			// 		registry.deathTimers.emplace(entity);
			// 		Mix_PlayChannel(-1, salmon_dead_sound, 0);

			// 			// !!! TODO A1: change the salmon's orientation and color on death
			// 	}
			// }

			// Checking Player - Eatable collisions
			// else if (registry.eatables.has(entity_other)) {
			// 	if (!registry.deathTimers.has(entity)) {
			// 		// chew, count points, and set the LightUp timer
			// 					registry.remove_all_components_of(entity_other);
			// 					Mix_PlayChannel(-1, salmon_eat_sound, 0);
			// 					++points;

			// !!! TODO A1: create a new struct called LightUp in components.hpp and add an instance to the salmon entity by modifying the ECS registry
			// 	}
			// }
		}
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
	// commented out all of this code to change player movement as the current method causes the restart movement bug

	Motion &player_motion = registry.motions.get(player);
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

		restart_game();
	}

	// Pressing Escape to exit the game
	// ESC key to exit
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
	{
		// printf("INFO: ESC key pressed, close window\n");
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}

	// Debugging
	if (key == GLFW_KEY_T)
	{
		if (action == GLFW_RELEASE)
			debugging.in_debug_mode = false;
		else
			debugging.in_debug_mode = true;
	}

	// Pick up & Put down
	if (action == GLFW_PRESS && key == GLFW_KEY_E)
	{
		if (!is_holding_object)
		{
			/* M1: Only able to pick up and put down rocks */
			auto &rocks_registry = registry.rocks;
			for (uint i = 0; i < rocks_registry.components.size(); i++)
			{
				Entity &obj = rocks_registry.entities[i];
				if (physics_system->isWithinInteractionRange(player, obj))
				{
					holdObject(obj);
					break;
				}
			}

			/* Pick up a flower where mouse is pointing at*/
			if (!is_holding_object)
			{
				for (Entity flower : registry.flowers.entities)
				{

					Motion &flower_motion = registry.motions.get(flower);

					if (is_in_garden && flower_motion.position == mouse_aiming_pos && physics_system->isWithinInteractionRange(player, flower))
					{

						holdObject(flower);
						break;
					}
				}
			}
		}
		else if (registry.flowers.has(held_object))
		{
			if (!is_in_garden)
			{
				return;
			}

			for (Entity soil : registry.soilTiles.entities)
			{
				/*Not the selected tile, move on to the next tile*/
				if (registry.motions.get(soil).position != mouse_aiming_pos)
				{
					continue;
				}

				/*If the tile is not plantable, or not within interaction range */
				if (!registry.soilTiles.get(soil).plantable || !physics_system->isWithinInteractionRange(player, soil))
				{
					return;
				}

				/* Check to see if another flower already occupied the aiming tile*/
				for (Entity flower : registry.flowers.entities)
				{
					if (flower != held_object && registry.motions.get(flower).position == mouse_aiming_pos)
					{
						return;
					}
				}

				placeHoldingObject(mouse_aiming_pos);
				break;
			}
		}
		else if (registry.rocks.has(held_object))
		{
			/* M1: Put down held object 100.f next to player*/
			placeHoldingObject(registry.motions.get(player).position + vec2(100.f, 0.f));
		}
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_Y)
	{
		is_raining = !is_raining;
		printf("Rain %s\n", is_raining ? "on" : "off");
	}

	// Pressing Escape to exit the game
	// ESC key to exit
	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
	{
		// printf("INFO: ESC key pressed, close window\n");
		glfwSetWindowShouldClose(window, GLFW_TRUE);
	}

	// Debugging
	// 	if (key == GLFW_KEY_D) {
	// 		if (action == GLFW_RELEASE)
	// 			debugging.in_debug_mode = false;
	// 		else
	// 			debugging.in_debug_mode = true;
	// 	}

	/* Press 1 to hold the seed bag */
	if (action == GLFW_PRESS && key == GLFW_KEY_1)
	{
		if (!is_holding_object && holding_usable(true))
		{
			Entity seed_bag = createSeedBag(renderer, player_motion.position);
			holdObject(seed_bag);
		}
	}

	// ring hotbar stuff
	if (action == GLFW_PRESS && key == GLFW_KEY_Q)
	{
		open_ring();
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_Q)
	{
		close_ring();
	}

	/* KNX : Do we still need this? */
	// Control the current speed with `<` `>`
	// 	if (action == GLFW_RELEASE && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_COMMA) {
	// 		current_speed -= 0.1f;
	// 		printf("Current speed = %f\n", current_speed);
	// 	}
	// 	if (action == GLFW_RELEASE && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_PERIOD) {
	// 		current_speed += 0.1f;
	// 		printf("Current speed = %f\n", current_speed);
	// 	}
	// 	current_speed = fmax(0.f, current_speed);
}

void WorldSystem::on_mouse_move(vec2 mouse_position)
{
	mouse_pos = mouse_position;

	// vec2 mouse_world_pos = renderer->screenToWorld(mouse_pos);

	// ring stuff
	last_mouse_pos = mouse_position;
	if (ring.open)
	{
		ring.hovered = get_ring_sector(mouse_position);
	}
}

void WorldSystem::snap_to_soil_tile(const glm::vec2 &mouse_world_pos)
{
	/* Snap the target position to the center of the selected garden tile */
	has_valid_throwing_target = false;
    float garden_w = garden_columns * ground_tile_size;
    float garden_h = garden_rows * ground_tile_size;
    vec2 soil_origin = {
        (world_bounds.max.x - garden_columns * ground_tile_size) / 2.f,
        (world_bounds.max.y - garden_rows * ground_tile_size) / 2.f};

    float local_x = mouse_world_pos.x - soil_origin.x;
    float local_y = mouse_world_pos.y - soil_origin.y;
    if (local_x >= 0 && local_x < garden_w && local_y >= 0 && local_y < garden_h)
    {
        is_in_garden = true;
        int col = static_cast<int>(local_x / ground_tile_size);
        int row = static_cast<int>(local_y / ground_tile_size);

		for (int i = (int)registry.soilTiles.components.size() - 1; i >= 0; --i){
			SoilTile& tile = registry.soilTiles.components[i];
			if (tile.column == col && tile.row == row){
				throwing_target_soil = registry.soilTiles.entities[i];
				has_valid_throwing_target = true;
				mouse_aiming_pos = registry.motions.get(throwing_target_soil).position;
				break;
			}
		}

        // mouse_aiming_pos.x = soil_origin.x + (col + 0.5f) * ground_tile_size;
        // mouse_aiming_pos.y = soil_origin.y + (row + 0.5f) * ground_tile_size;
    }
    else
    {
        is_in_garden = false;
    }
}

bool WorldSystem::is_within_throw_range()
{
	if (!has_valid_throwing_target) return false;
	const glm::vec2& player_pos = registry.motions.get(player).position;
	const glm::vec2& tile_pos = registry.motions.get(throwing_target_soil).position;
	
	float distance = glm::distance(player_pos, tile_pos);

	if (distance <= MAX_THROW_RANGE_TILES * ground_tile_size){
		return true;
	}

	return false;
}

void WorldSystem::resolve_throw_target()
{
	if (!has_valid_throwing_target) return;
	if (is_within_throw_range()) return;
		
	const glm::vec2& player_pos = registry.motions.get(player).position;
	const glm::vec2& tile_pos = registry.motions.get(throwing_target_soil).position;

	glm::vec2 clamped_world_pos = glm::normalize(tile_pos - player_pos) * // Normalized Direction vector from player to target
		(MAX_THROW_RANGE_TILES * ground_tile_size) +	// Find max distance
		player_pos;

	snap_to_soil_tile(clamped_world_pos);
}

void WorldSystem::on_mouse_button(int button, int action, int mod)
{

	/* seed planting -> sprouts */
	if (is_holding_object && registry.seedBags.has(held_object))
	{

		/* Testing: number of flowers before: */
		// int flowers_before = registry.flowers.entities.size();

		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE && is_in_garden)
		{

			for (Entity soil : registry.soilTiles.entities)
			{
				if (registry.motions.get(soil).position != mouse_aiming_pos)
				{
					continue;
				}

				if (!registry.soilTiles.get(soil).plantable || !physics_system->isWithinInteractionRange(player, soil))
				{
					return;
				}

				/* check and make sure no flowers already exist in the soil tile */
				for (Entity flower : registry.flowers.entities)
				{
					if (registry.motions.get(flower).position == mouse_aiming_pos)
					{

						// printFlowersNumber("Planting blocked.", flowers_before);

						return;
					}
				}

				registry.remove_all_components_of(held_object);
				is_holding_object = false;
				is_aiming = false;
				createSprout(renderer, mouse_aiming_pos, TEXTURE_ASSET_ID::FLOWER_BLUE_SPROUTS, TEXTURE_ASSET_ID::FLOWER_BLUE);
				use_held_item();

				// printFlowersNumber("Planting Completed.", flowers_before);

				break;
			}
		}
		return;
	}

	if (is_holding_object)
	{
		return;
	}

	/* Potion Throwing */
	if (button != GLFW_MOUSE_BUTTON_LEFT)
		return;

	Potion& potion = registry.potions.get(throwing_potion);

	if (potion.is_flying || ring.open || !holding_usable(false))
		return;

	if (is_aiming && action == GLFW_PRESS && is_in_garden && has_valid_throwing_target)
	{
		const InventorySlot& slot = ring.slots[ring.held];

		potion.target_element = get_potion_element(slot.type);
		potion.target_soil = throwing_target_soil;
		potion_system->launchPotion(throwing_potion, mouse_aiming_pos);

		use_held_item();
	}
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

	registry.renderRequests.get(object).layer = RENDER_LAYER::OVERLAY;

	// std::cout << "Holding objec? " << is_holding_object << std::endl;
}

/* Place the holding object at position */
void WorldSystem::placeHoldingObject(vec2 position)
{
	if (!is_holding_object)
	{
		return;
	}

	registry.motions.get(held_object).position = position;

	if (registry.rocks.has(held_object))
	{
		registry.solids.emplace(held_object);
	}

	registry.renderRequests.get(held_object).layer = RENDER_LAYER::WORLD;
	is_holding_object = false;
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

// what happens when the player opens the ring
void WorldSystem::open_ring()
{
	if (ring.open)
		return; // never build a second ring
	ring.open = true;
	ring.hovered = -1;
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
		// dim the icon when the player has none left
		registry.colors.insert(e, slot.count > 0 ? def.tint : def.tint * 0.35f);
		registry.radialSlots.emplace(e, RadialSlot{i, offset});

		// counter: one pip per item, rows of 5 under the icon
		int pips = slot.count < MAX_PIPS ? slot.count : MAX_PIPS;
		for (int p = 0; p < pips; p++)
		{
			int col = p % 5;
			int row = p / 5;
			vec2 pip_offset = offset + vec2((col - 2) * 8.f, 32.f + row * 8.f);
			spawn_ring_dot(player_pos, pip_offset, 5.f);
		}
	}
}

// what happens when you close the ring
void WorldSystem::close_ring()
{
	if (!ring.open)
		return;

	if (ring.hovered != -1)
	{
		ring.held = ring.hovered;
		InventorySlot &slot = ring.slots[ring.held];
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

// use one of the held item; seed planting / potion throwing will hook in here later
void WorldSystem::use_held_item()
{
	InventorySlot &slot = ring.slots[ring.held];
	const char *name = get_item_def(slot.type).name;
	if (slot.count <= 0)
	{
		printf("No %s left\n", name);
		return;
	}
	slot.count--;
	printf("Used %s, %d left\n", name, slot.count);
}

// true if the ring's held item is the right kind (seed or potion) and has some left
bool WorldSystem::holding_usable(bool want_seed)
{
	InventorySlot &slot = ring.slots[ring.held];
	bool is_seed = slot.type <= ItemType::SEED_4; // seeds come first in the enum
	return is_seed == want_seed && slot.count > 0;
}

Element WorldSystem::get_potion_element(ItemType type){
	switch (type)
	{
		case ItemType::POTION_1: return Element::WATER;
		case ItemType::POTION_2: return Element::FIRE;
		case ItemType::POTION_3: return Element::LIGHTNING;
		case ItemType::POTION_4: return Element::ICE;
	}
	return Element::NEUTRAL;
}