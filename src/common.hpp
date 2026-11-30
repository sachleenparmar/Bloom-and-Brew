#pragma once

// standard libs
#include <string>
#include <tuple>
#include <vector>

// glfw (OpenGL)
#define NOMINMAX
#include <gl3w.h>
#include <GLFW/glfw3.h>

// font stuff
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp> 
#include <glm/gtc/type_ptr.hpp>         

// The glm library provides vector and matrix operations as in GLSL
#include <glm/vec2.hpp>				// vec2
#include <glm/ext/vector_int2.hpp>  // ivec2
#include <glm/vec3.hpp>             // vec3
#include <glm/mat3x3.hpp>           // mat3
using namespace glm;

#include "tiny_ecs.hpp"

// Simple utility functions to avoid mistyping directory name
// audio_path("audio.ogg") -> data/audio/audio.ogg
// Get defintion of PROJECT_SOURCE_DIR from:
#include "../ext/project_path.hpp"
inline std::string data_path() { return std::string(PROJECT_SOURCE_DIR) + "data"; };
inline std::string shader_path(const std::string& name) {return std::string(PROJECT_SOURCE_DIR) + "/shaders/" + name;};
inline std::string textures_path(const std::string& name) {return data_path() + "/textures/" + std::string(name);};
inline std::string audio_path(const std::string& name) {return data_path() + "/audio/" + std::string(name);};
inline std::string mesh_path(const std::string& name) {return data_path() + "/meshes/" + std::string(name);};
inline std::string fonts_path(const std::string& name) { return data_path() + "/fonts/" + name; };

const int window_width_px = 1296;
const int window_height_px = 768;

/* Save and Load */
// Day and Night
const float DAY_NIGHT_SWITCH_MS = 60000.f; // day length

// AI
constexpr int AI_ZONE_SIZE = 5; // Navigation tiles per memory zone side

// size of the garden
const int garden_rows = 100;
const int garden_columns = 100;
const float ground_tile_size = 48.f;

const size_t MAX_RAIN_DROPS = 1000;
// wind streaks share the rain's instance buffer, so keep this <= MAX_RAIN_DROPS
const size_t MAX_WIND_STREAKS = 250;
// snowflakes also share the rain's instance buffer, so keep this <= MAX_RAIN_DROPS
const size_t MAX_SNOWFLAKES = 900;
const float HELD_ITEM_HEIGHT = 48.f;
const float TILE_CHARGE_MAX = 4.f;

const vec3 FOG_WALL_COLOUR = {0.85f, 0.85f, 0.9f};

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// The 'Transform' component handles transformations passed to the Vertex shader
// (similar to the gl Immediate mode equivalent, e.g., glTranslate()...)
// We recomment making all components non-copyable by derving from ComponentNonCopyable
struct Transform {
	mat3 mat = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f}, { 0.f, 0.f, 1.f} }; // start with the identity
	void scale(vec2 scale);
	void rotate(float radians);
	void translate(vec2 offset);
};

bool gl_has_errors();

inline int facing_toward(vec2 d, int directions = 8)
{
	const float slice = 2.f * M_PI / directions;
	float angle = atan2(d.y, d.x);	   // -pi..pi, y points down
	angle += M_PI / 2.f + slice / 2.f; // north centred at the top
	angle = fmod(angle + 2.f * M_PI, 2.f * M_PI);
	return (int)(angle / slice) % directions;
}
