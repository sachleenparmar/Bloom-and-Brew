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

	// per-system timing: adds up how long each system takes, prints the average once a second
	double ms_world = 0, ms_flowers = 0, ms_ai = 0, ms_anim = 0, ms_physics = 0,
		   ms_potions = 0, ms_post = 0, ms_particles = 0, ms_collisions = 0, ms_render = 0;
	int frames_timed = 0;
	double last_print_time = glfwGetTime();

	// runs fn() and adds how long it took (in ms) to total
	auto timed = [](double &total, auto &&fn)
	{
		const double start = glfwGetTime();
		fn();
		total += (glfwGetTime() - start) * 1000.0;
	};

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

		world.update_pause_music();
		if (!renderer.menu_open && !renderer.evaluation_letter_open)
		{
			timed(ms_world, [&] { world.step(elapsed_ms); });

			if (!renderer.menu_open && !renderer.evaluation_letter_open)
			{
				if (world.is_crow_visit_paused())
				{
					// Keep Crow and weather moving while the rest of gameplay waits.
					if (const auto crow = world.get_active_visit_crow())
						animation_system.step(elapsed_ms, crow);
					physics.step_weather(elapsed_ms);
					particle_system.set_lightning_can_break(false);
					particle_system.step(elapsed_ms);
				}
				else
				{
					// weather gameplay effects (the tutorial has no weather)
					const bool weather_active = !world.is_tutorial_active();
					ai.speed_multiplier = weather_active ? particle_system.ai_speed_multiplier() : 1.f;
					physics.speed_multiplier = weather_active ? particle_system.world_speed_multiplier() : 1.f;
					particle_system.set_lightning_can_break(weather_active);

					if (!(world.is_tutorial_active() && world.is_cutscene_locked()))
					{
						flower_system.set_night(day_night.is_night);
						if (world.is_tutorial_active())
							flower_system.clear_boost(); // tutorial has no weather
						else
							flower_system.set_boost(particle_system.get_weather());
						timed(ms_flowers, [&] { flower_system.step(elapsed_ms); });
						timed(ms_ai, [&] { ai.step(elapsed_ms); });
					}
					timed(ms_anim, [&] { animation_system.step(elapsed_ms); vfx.step(elapsed_ms); });
					timed(ms_physics, [&] { physics.step(elapsed_ms); });
					timed(ms_potions, [&] {
						if (potion.step(elapsed_ms * physics.speed_multiplier)) // thrown potions fly slower in snow too
							ai.mark_nav_dirty();
					});
					timed(ms_post, [&] { world.post_physics_step(elapsed_ms); });
					timed(ms_particles, [&] { particle_system.step(elapsed_ms); });
					timed(ms_collisions, [&] { world.handle_collisions(); });
				}
			}
		}

		timed(ms_render, [&] { renderer.draw(); });

		// once a second: print each system's average ms per frame, then start counting again
		frames_timed++;
		if (glfwGetTime() - last_print_time >= 1.0)
		{
			const double n = frames_timed;
			printf("[ms] world %.1f | flowers %.1f | ai %.1f | anim %.1f | physics %.1f | potions %.1f | post %.1f | particles %.1f | collisions %.1f | render %.1f | fps %d\n",
				   ms_world / n, ms_flowers / n, ms_ai / n, ms_anim / n, ms_physics / n,
				   ms_potions / n, ms_post / n, ms_particles / n, ms_collisions / n, ms_render / n, frames_timed);
			ms_world = ms_flowers = ms_ai = ms_anim = ms_physics = 0;
			ms_potions = ms_post = ms_particles = ms_collisions = ms_render = 0;
			frames_timed = 0;
			last_print_time = glfwGetTime();
		}
	}

	return EXIT_SUCCESS;
}
