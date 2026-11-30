#ifdef _MSC_VER
#include <crtdbg.h>
#endif

#define GL3W_IMPLEMENTATION
#include <gl3w.h>

// stlib
#include <chrono>

// internal
#include "physics_system.hpp"
#include "render_system.hpp"
#include "world_system.hpp"
#include "potion_system.hpp"
#include "ai_system.hpp"
#include "flower_system.hpp"
#include "animation_system.hpp"
#include "day_night_system.hpp"
#include "score_system.hpp"
#include "particle_system.hpp"
#include "vfx_system.hpp"

// random seed
#include <cstdlib>
#include <random>

using Clock = std::chrono::high_resolution_clock;

// Entry point
int main()
{
#ifdef _MSC_VER
	// report anything still allocated when the program exits
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	// print the report in the terminal instead of only in a debugger window
	_CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
	_CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
#endif
	// New Seed
	std::srand(std::random_device{}());

	// Global systems
	WorldSystem world;
	AISystem ai;
	RenderSystem renderer;
	PhysicsSystem physics;
	PotionSystem potion;
	FlowerSystem flower_system;
	AnimationSystem animation_system;
	DayNightSystem day_night;
	ScoreSystem score;
	ParticleSystem particle_system;
	VfxSystem vfx;

	// Initializing window
	GLFWwindow *window = world.create_window();
	if (!window)
	{
		// Time to read the error message
		printf("Press any key to exit");
		getchar();
		return EXIT_FAILURE;
	}

	// initialize the main systems
	renderer.init(window);
	potion.init(&renderer, &score);
	particle_system.init(&renderer);
	world.init(&renderer, &potion, &physics, &day_night, &ai, &score, &particle_system);
	flower_system.init(&renderer, &world);
	ai.init(&renderer, &day_night, &world, &score);

	// variable timestep loop
	auto t = Clock::now();

	// Debug: print 1 per second
	// double last_print_time = glfwGetTime();

	while (!world.is_over())
	{
		// Processes system messages, if this wasn't present the window would become unresponsive
		glfwPollEvents();

		// Calculating elapsed times in milliseconds from the previous iteration
		auto now = Clock::now();
		float elapsed_ms =
			(float)(std::chrono::duration_cast<std::chrono::microseconds>(now - t)).count() / 1000;
		t = now;

		// double start = 0.f;
		// double after_world = 0.f;
		// double after_flowers = 0.f;
		// double after_ai = 0.f;
		// double after_physics = 0.f;
		// double after_potions = 0.f;
		// double after_collisions = 0.f;

		world.update_pause_music();
		if (!renderer.menu_open && !renderer.evaluation_letter_open)
		{
			// double start = glfwGetTime();
			world.step(elapsed_ms);
			// double after_world = glfwGetTime();

			if (!renderer.menu_open && !renderer.evaluation_letter_open){
				if (world.is_crow_visit_paused()) {
					// Keep Crow and weather moving while the rest of gameplay waits.
					if (const auto crow = world.get_active_visit_crow())
						animation_system.step(elapsed_ms, crow);
					physics.step_weather(elapsed_ms);
					particle_system.set_lightning_can_break(false);
					particle_system.step(elapsed_ms);
				} else {
					// weather gameplay effects (the tutorial has no weather)
					const bool weather_active = !world.is_tutorial_active();
					ai.speed_multiplier = weather_active ? particle_system.ai_speed_multiplier() : 1.f;
					physics.speed_multiplier = weather_active ? particle_system.world_speed_multiplier() : 1.f;
					particle_system.set_lightning_can_break(weather_active);

					if (!(world.is_tutorial_active() && world.is_cutscene_locked()))
					{
						flower_system.set_night(day_night.is_night);
						if (world.is_tutorial_active())
							flower_system.clear_boost();//tutorial has no weather
						else
							flower_system.set_boost(particle_system.get_weather());
						flower_system.step(elapsed_ms);
						// double after_flowers = glfwGetTime();
						ai.step(elapsed_ms);
						// double after_ai = glfwGetTime();
					}
					animation_system.step(elapsed_ms);
					// double after_animation = glfwGetTime();
					vfx.step(elapsed_ms);
					physics.step(elapsed_ms);
					// double after_physics = glfwGetTime();
					if (potion.step(elapsed_ms * physics.speed_multiplier)) // thrown potions fly slower in snow too
						ai.mark_nav_dirty();
					// double after_potions = glfwGetTime();
					world.post_physics_step(elapsed_ms);
					particle_system.step(elapsed_ms);

					world.handle_collisions();
					// double after_collisions = glfwGetTime();
				}
			}
		}

		renderer.draw();
		// double after_render = glfwGetTime();

		// // Print one frame's timings each second, in milliseconds.
		// if (after_render - last_print_time >= 1.0) {
		// 	printf("ms | World %.2f | Flowers %.2f | AI %.2f | Physics %.2f | Potions %.2f | Collisions %.2f | Render %.2f | FPS %.2f\n",
		// 		(after_world - start) * 1000.0,
		// 		(after_flowers - after_world) * 1000.0,
		// 		(after_ai - after_flowers) * 1000.0,
		// 		(after_animation - after_ai) * 1000.0,
		//		(after_physics - after_animation) * 1000.0,
		// 		(after_potions - after_physics) * 1000.0,
		// 		(after_collisions - after_potions) * 1000.0,
		// 		(after_render - after_collisions) * 1000.0,
		// 		1000.0 / elapsed_ms);
		// 	last_print_time = after_render;
		// }
	}

	return EXIT_SUCCESS;
}
