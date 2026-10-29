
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

using Clock = std::chrono::high_resolution_clock;

// Entry point
int main()
{
	// Global systems
	WorldSystem world;
	AISystem ai;
	RenderSystem renderer;
	PhysicsSystem physics;
	PotionSystem potion;
	FlowerSystem flower_system;

	// Initializing window
	GLFWwindow* window = world.create_window();
	if (!window) {
		// Time to read the error message
		printf("Press any key to exit");
		getchar();
		return EXIT_FAILURE;
	}

	// initialize the main systems
	renderer.init(window);
	world.init(&renderer, &potion, &physics);
	flower_system.init(&renderer);
	ai.init(&renderer);
	

	// variable timestep loop
	auto t = Clock::now();
	while (!world.is_over()) {
		// Processes system messages, if this wasn't present the window would become unresponsive
		glfwPollEvents();

		// Calculating elapsed times in milliseconds from the previous iteration
		auto now = Clock::now();
		float elapsed_ms =
			(float)(std::chrono::duration_cast<std::chrono::microseconds>(now - t)).count() / 1000;
		t = now;

		if(!world.is_tutorial_instruction_showing()){
			world.step(elapsed_ms);
			flower_system.step(elapsed_ms);
			ai.step(elapsed_ms);
			physics.step(elapsed_ms);
			potion.step(elapsed_ms);
			world.handle_collisions();
		}
		
		renderer.draw();
	}

	return EXIT_SUCCESS;
}
