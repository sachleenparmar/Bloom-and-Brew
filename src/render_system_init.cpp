// internal
#include "render_system.hpp"

#include <array>
#include <fstream>

#include "../ext/stb_image/stb_image.h"

// This creates circular header inclusion, that is quite bad.
#include "tiny_ecs_registry.hpp"

// stlib
#include <iostream>
#include <sstream>

// World initialization
bool RenderSystem::init(GLFWwindow *window_arg)
{
	this->window = window_arg;

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1); // vsync

	// Load OpenGL function pointers
	const int is_fine = gl3w_init();
	assert(is_fine == 0);

	// Create a frame buffer
	frame_buffer = 0;
	glGenFramebuffers(1, &frame_buffer);
	glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
	gl_has_errors();

	// For some high DPI displays (ex. Retina Display on Macbooks)
	// https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value
	int frame_buffer_width_px, frame_buffer_height_px;
	glfwGetFramebufferSize(window, &frame_buffer_width_px, &frame_buffer_height_px); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays
	if (frame_buffer_width_px != window_width_px)
	{
		printf("WARNING: retina display! https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value\n");
		// printf("glfwGetFramebufferSize = %d,%d\n", frame_buffer_width_px, frame_buffer_height_px);
		// printf("window width_height = %d,%d\n", window_width_px, window_height_px);
	}

	// Hint: Ask your TA for how to setup pretty OpenGL error callbacks.
	// This can not be done in macOS, so do not enable
	// it unless you are on Linux or Windows. You will need to change the window creation
	// code to use OpenGL 4.3 (not suported in macOS) and add additional .h and .cpp
	// glDebugMessageCallback((GLDEBUGPROC)errorCallback, nullptr);

	// We are not really using VAO's but without at least one bound we will crash in
	// some systems.
	glGenVertexArrays(1, &default_vao);
	glBindVertexArray(default_vao);
	gl_has_errors();

	initScreenTexture();
	initializeGlTextures();
	initializeGlEffects();
	initializeGlGeometryBuffers();
	fontInit();//font chosen
	uiInit();
	GrassInstancedInit();
	RainInstancedInit();
	ShadowInstancedInit();

	return true;
}

void RenderSystem::initializeGlTextures()
{
	glGenTextures((GLsizei)texture_gl_handles.size(), texture_gl_handles.data());

	for (uint i = 0; i < texture_paths.size(); i++)
	{
		const std::string &path = texture_paths[i];
		ivec2 &dimensions = texture_dimensions[i];

		stbi_uc *data;
		data = stbi_load(path.c_str(), &dimensions.x, &dimensions.y, NULL, 4);

		if (data == NULL)
		{
			const std::string message = "Could not load the file " + path + ".";
			fprintf(stderr, "%s", message.c_str());
			assert(false);
		}
		glBindTexture(GL_TEXTURE_2D, texture_gl_handles[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, dimensions.x, dimensions.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
		// glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		// glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

		gl_has_errors();
		stbi_image_free(data);
	}
	gl_has_errors();
}

void RenderSystem::initializeGlEffects()
{
	for (uint i = 0; i < effect_paths.size(); i++)
	{
		const std::string vertex_shader_name = effect_paths[i] + ".vs.glsl";
		const std::string fragment_shader_name = effect_paths[i] + ".fs.glsl";

		bool is_valid = loadEffectFromFile(vertex_shader_name, fragment_shader_name, effects[i]);
		assert(is_valid && (GLuint)effects[i] != 0);
		const GLuint g = effects[i];
		uniform_locs[i] = {
			glGetUniformLocation(g, "transform"), 
			glGetUniformLocation(g, "projection"),
			glGetUniformLocation(g, "persp"), 
			glGetUniformLocation(g, "fcolor"),
			glGetUniformLocation(g, "uv_scale"), 
			glGetUniformLocation(g, "uv_offset"),
			glGetUniformLocation(g, "element_colour"), 
			glGetUniformLocation(g, "tint_opacity"),
			glGetUniformLocation(g, "shadow_alpha"),
			glGetUniformLocation(g, "use_preview_tint"),
			glGetUniformLocation(g, "light_up"),
			glGetUniformLocation(g, "fog_amount"),
			glGetUniformLocation(g, "OVERHEAD_COLOUR"),
			glGetUniformLocation(g, "OVERHEAD_STRENGTH"),
			glGetUniformLocation(g, "ground_warp"),
			glGetUniformLocation(g, "alpha_mul"),
			glGetUniformLocation(g, "time"),
			glGetUniformLocation(g, "night_darkness"),
			glGetUniformLocation(g, "fade"),
			glGetUniformLocation(g, "inverse_projection"),
			glGetUniformLocation(g, "fog_centre"),
			glGetUniformLocation(g, "fog_radius"),
			glGetUniformLocation(g, "fog_wall_colour"),
			glGetUniformLocation(g, "glow"),
			glGetUniformLocation(g, "glow_colour"),
			glGetUniformLocation(g, "lift"),
			glGetUniformLocation(g, "heat_amount")
		};

		attr_position[i] = glGetAttribLocation(g, "in_position");
		attr_texcoord[i] = glGetAttribLocation(g, "in_texcoord");
		attr_color[i] = glGetAttribLocation(g, "in_color");
		last_projection[i] = mat3(0.f); // means "nothing sent yet"
	}
}

// One could merge the following two functions as a template function...
template <class T>
void RenderSystem::bindVBOandIBO(GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices)
{
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(uint)gid]);
	glBufferData(GL_ARRAY_BUFFER,
				 sizeof(vertices[0]) * vertices.size(), vertices.data(), GL_STATIC_DRAW);
	gl_has_errors();

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffers[(uint)gid]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,
				 sizeof(indices[0]) * indices.size(), indices.data(), GL_STATIC_DRAW);
	gl_has_errors();
}

void RenderSystem::uiInit()
{
	bool shader_load = loadEffectFromFile(shader_path("ui.vs.glsl"), shader_path("ui.fs.glsl"), m_ui_shaderProgram);
	assert(shader_load);

	float panel_vertices[] = {
		0.f, 0.f,
		1.f, 0.f,
		0.f, 1.f,

		1.f, 0.f,
		1.f, 1.f,
		0.f, 1.f,
	};

	glGenVertexArrays(1, &m_ui_vao);
	glGenBuffers(1, &m_ui_vbo);
	
	glBindVertexArray(m_ui_vao);
	glBindBuffer(GL_ARRAY_BUFFER, m_ui_vbo);

	glBufferData(GL_ARRAY_BUFFER, sizeof(panel_vertices), panel_vertices, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);

	glUseProgram(m_ui_shaderProgram);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(default_vao);

	m_ui_locs = {
    glGetUniformLocation(m_ui_shaderProgram, "position"),
    glGetUniformLocation(m_ui_shaderProgram, "size"),
    glGetUniformLocation(m_ui_shaderProgram, "fcolor"),
    glGetUniformLocation(m_ui_shaderProgram, "use_texture"),
    glGetUniformLocation(m_ui_shaderProgram, "uv_min"),
    glGetUniformLocation(m_ui_shaderProgram, "uv_max"),
    glGetUniformLocation(m_ui_shaderProgram, "angle")};
	mat4 projection = ortho(0.f, (float)window_width_px, (float)window_height_px, 0.f);
	glUniformMatrix4fv(glGetUniformLocation(m_ui_shaderProgram, "projection"), 1, GL_FALSE, value_ptr(projection));
	glUniform1i(glGetUniformLocation(m_ui_shaderProgram, "ui_texture"), 0);
}

void RenderSystem::GrassInstancedInit()
{	

	bool ok = loadEffectFromFile(shader_path("grass.vs.glsl"), shader_path("grass.fs.glsl"), effects[(int)EFFECT_ASSET_ID::GRASS]);
	assert(ok);
	m_grass_tile_size_loc = glGetUniformLocation(effects[(int)EFFECT_ASSET_ID::GRASS], "tile_size");
	m_grass_grid_alpha_loc = glGetUniformLocation(effects[(int)EFFECT_ASSET_ID::GRASS], "grid_alpha");
	m_grass_grid_centre_loc = glGetUniformLocation(effects[(int)EFFECT_ASSET_ID::GRASS], "grid_centre");
	m_grass_grid_radius_loc = glGetUniformLocation(effects[(int)EFFECT_ASSET_ID::GRASS], "grid_radius");

	glGenVertexArrays(1, &m_grass_vao);
	glGenBuffers(1, &m_grass_instance_vbo);

	glBindVertexArray(m_grass_vao);

	//buffer 1, borrow current sprite data
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE]);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void *)0);
	glEnableVertexAttribArray (1);
	glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(TexturedVertex), (void*)12);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE]);

	//buffer 2, new per-instance buffer
	glBindBuffer(GL_ARRAY_BUFFER, m_grass_instance_vbo);
	glBufferData(GL_ARRAY_BUFFER, garden_rows * garden_columns * sizeof(GrassInstance), nullptr, GL_DYNAMIC_DRAW);


	glEnableVertexAttribArray (2);
	glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(GrassInstance), (void*)0);
	glEnableVertexAttribArray (3);
	glVertexAttribPointer(3,3,GL_FLOAT,GL_FALSE,sizeof(GrassInstance), (void*)8);
	glEnableVertexAttribArray (4);
	glVertexAttribPointer(4,1,GL_FLOAT,GL_FALSE,sizeof(GrassInstance), (void*)20);

	//divisor is the key to instance based in this case, setting "1" handles the offset for each tile 
	glVertexAttribDivisor(2, 1);
	glVertexAttribDivisor(3, 1);
	glVertexAttribDivisor(4, 1);

	glBindVertexArray(default_vao);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	gl_has_errors();

	GLuint grass_prog = effects[(int)EFFECT_ASSET_ID::GRASS];
	glUseProgram(grass_prog);
	glUniform1i(glGetUniformLocation(grass_prog, "space_tex"), 1);
	glUniform1i(glGetUniformLocation(grass_prog, "crystal_tex"), 2);
	glUniform1i(glGetUniformLocation(grass_prog, "underwater_tex"), 3);
	glUniform1i(glGetUniformLocation(grass_prog, "fairy_tex"), 4);
	glUseProgram(0);

m_grass_biome_rects_loc = glGetUniformLocation(grass_prog, "biome_rects");
}

void RenderSystem::RainInstancedInit()
{	

	bool ok = loadEffectFromFile(shader_path("rain.vs.glsl"), shader_path("rain.fs.glsl"),m_rain_program);
	assert(ok);

	m_rain_projection_loc = glGetUniformLocation(m_rain_program, "projection");
	m_rain_fcolor_loc = glGetUniformLocation(m_rain_program, "fcolor");

	glGenVertexArrays(1, &m_rain_vao);
	glGenBuffers(1, &m_rain_instance_vbo);

	glBindVertexArray(m_rain_vao);

	//buffer 1, borrow current sprite data
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(int)GEOMETRY_BUFFER_ID::RAIN_DROP]);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void *)0);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffers[(int)GEOMETRY_BUFFER_ID::RAIN_DROP]);

	//buffer 2, new per-instance buffer
	glBindBuffer(GL_ARRAY_BUFFER, m_rain_instance_vbo);
	glBufferData(GL_ARRAY_BUFFER, MAX_RAIN_DROPS *sizeof(RainInstance), nullptr, GL_DYNAMIC_DRAW);

	glEnableVertexAttribArray (1);
	glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(RainInstance), (void*)0);
	glEnableVertexAttribArray (2);
	glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(RainInstance), (void*)8);

	//divisor is the key to instance based in this case, setting "1" handles the offset for each tile 
	glVertexAttribDivisor(1, 1);
	glVertexAttribDivisor(2, 1);
	
	glBindVertexArray(default_vao);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	gl_has_errors();
}

void RenderSystem::ShadowInstancedInit()
{
	bool ok = loadEffectFromFile(shader_path("shadow_instanced.vs.glsl"), shader_path("shadow_instanced.fs.glsl"), m_shadow_program);
	assert(ok);

	glGenVertexArrays(1, &m_shadow_vao);
	glGenBuffers(1, &m_shadow_instance_vbo);

	glBindVertexArray(m_shadow_vao);

	//buffer 1, borrow current sprite data
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE]);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void *)12);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE]);

	//buffer 2, new per-instance buffer (one ShadowInstance per shadow)
	glBindBuffer(GL_ARRAY_BUFFER, m_shadow_instance_vbo);
	glBufferData(GL_ARRAY_BUFFER, MAX_SHADOWS * sizeof(ShadowInstance), nullptr, GL_DYNAMIC_DRAW);

	glEnableVertexAttribArray(2); // position
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(ShadowInstance), (void *)0);
	glEnableVertexAttribArray(3); // scale
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(ShadowInstance), (void *)8);
	glEnableVertexAttribArray(4); // angle
	glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(ShadowInstance), (void *)16);
	glEnableVertexAttribArray(5); // lift
	glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(ShadowInstance), (void *)20);
	glEnableVertexAttribArray(6); // alpha
	glVertexAttribPointer(6, 1, GL_FLOAT, GL_FALSE, sizeof(ShadowInstance), (void *)24);
	glEnableVertexAttribArray(7); // uv (scale + offset)
	glVertexAttribPointer(7, 4, GL_FLOAT, GL_FALSE, sizeof(ShadowInstance), (void *)28);

	//divisor is the key to instance based in this case, setting "1" moves to the next shadow per instance
	glVertexAttribDivisor(2, 1);
	glVertexAttribDivisor(3, 1);
	glVertexAttribDivisor(4, 1);
	glVertexAttribDivisor(5, 1);
	glVertexAttribDivisor(6, 1);
	glVertexAttribDivisor(7, 1);

	glBindVertexArray(default_vao);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	gl_has_errors();
}

void RenderSystem::initializeGlMeshes()
{
	for (uint i = 0; i < mesh_paths.size(); i++)
	{
		// Initialize meshes
		GEOMETRY_BUFFER_ID geom_index = mesh_paths[i].first;
		std::string name = mesh_paths[i].second;
		Mesh::loadFromOBJFile(name,
							  meshes[(int)geom_index].vertices,
							  meshes[(int)geom_index].vertex_indices,
							  meshes[(int)geom_index].original_size);

		bindVBOandIBO(geom_index,
					  meshes[(int)geom_index].vertices,
					  meshes[(int)geom_index].vertex_indices);
	}
}

void RenderSystem::initializeGlGeometryBuffers()
{
	// Vertex Buffer creation.
	glGenBuffers((GLsizei)vertex_buffers.size(), vertex_buffers.data());
	// Index Buffer creation.
	glGenBuffers((GLsizei)index_buffers.size(), index_buffers.data());

	// Index and Vertex buffer data initialization.
	initializeGlMeshes();

	//////////////////////////
	// Initialize sprite
	// The position corresponds to the center of the texture.
	std::vector<TexturedVertex> textured_vertices(4);
	textured_vertices[0].position = {-1.f / 2, +1.f / 2, 0.f};
	textured_vertices[1].position = {+1.f / 2, +1.f / 2, 0.f};
	textured_vertices[2].position = {+1.f / 2, -1.f / 2, 0.f};
	textured_vertices[3].position = {-1.f / 2, -1.f / 2, 0.f};
	textured_vertices[0].texcoord = {0.f, 1.f};
	textured_vertices[1].texcoord = {1.f, 1.f};
	textured_vertices[2].texcoord = {1.f, 0.f};
	textured_vertices[3].texcoord = {0.f, 0.f};

	// Counterclockwise as it's the default opengl front winding direction.
	const std::vector<uint16_t> textured_indices = {0, 3, 1, 1, 3, 2};
	bindVBOandIBO(GEOMETRY_BUFFER_ID::SPRITE, textured_vertices, textured_indices);

	////////////////////////
	// Initialize Egg
	std::vector<ColoredVertex> egg_vertices;
	std::vector<uint16_t> egg_indices;
	constexpr float z = -0.1f;
	constexpr int NUM_TRIANGLES = 62;

	for (int i = 0; i < NUM_TRIANGLES; i++)
	{
		const float t = float(i) * M_PI * 2.f / float(NUM_TRIANGLES - 1);
		egg_vertices.push_back({});
		egg_vertices.back().position = {0.5 * cos(t), 0.5 * sin(t), z};
		egg_vertices.back().color = {0.8, 0.8, 0.8};
	}
	egg_vertices.push_back({});
	egg_vertices.back().position = {0, 0, 0};
	egg_vertices.back().color = {1, 1, 1};
	for (int i = 0; i < NUM_TRIANGLES; i++)
	{
		egg_indices.push_back((uint16_t)i);
		egg_indices.push_back((uint16_t)((i + 1) % NUM_TRIANGLES));
		egg_indices.push_back((uint16_t)NUM_TRIANGLES);
	}
	int geom_index = (int)GEOMETRY_BUFFER_ID::EGG;
	meshes[geom_index].vertices = egg_vertices;
	meshes[geom_index].vertex_indices = egg_indices;
	bindVBOandIBO(GEOMETRY_BUFFER_ID::EGG, meshes[geom_index].vertices, meshes[geom_index].vertex_indices);

	//////////////////////////////////
	// Initialize debug line
	std::vector<ColoredVertex> line_vertices;
	std::vector<uint16_t> line_indices;

	constexpr float depth = 0.5f;
	constexpr vec3 red = {0.8, 0.1, 0.1};

	// Corner points
	line_vertices = {
		{{-0.5, -0.5, depth}, red},
		{{-0.5, 0.5, depth}, red},
		{{0.5, 0.5, depth}, red},
		{{0.5, -0.5, depth}, red},
	};

	// Two triangles
	line_indices = {0, 1, 3, 1, 2, 3};

	geom_index = (int)GEOMETRY_BUFFER_ID::DEBUG_LINE;
	meshes[geom_index].vertices = line_vertices;
	meshes[geom_index].vertex_indices = line_indices;
	bindVBOandIBO(GEOMETRY_BUFFER_ID::DEBUG_LINE, line_vertices, line_indices);

	// init rain drops
	std::vector<ColoredVertex> rain_vertices = {
		{{-0.5f, -0.5f, 0.5f}, {1.f, 1.f, 1.f}},
		{{-0.5f, 0.5f, 0.5f}, {1.f, 1.f, 1.f}},
		{{0.5f, 0.5f, 0.5f}, {1.f, 1.f, 1.f}},
		{{0.5f, -0.5f, 0.5f}, {1.f, 1.f, 1.f}},
	};
	std::vector<uint16_t> rain_indices = {0, 1, 3, 1, 2, 3};

	geom_index = (int)GEOMETRY_BUFFER_ID::RAIN_DROP;
	meshes[geom_index].vertices = rain_vertices;
	meshes[geom_index].vertex_indices = rain_indices;
	bindVBOandIBO(GEOMETRY_BUFFER_ID::RAIN_DROP, rain_vertices, rain_indices);

	///////////////////////////////////////////////////////
	// Initialize screen triangle (yes, triangle, not quad; its more efficient).
	std::vector<vec3> screen_vertices(3);
	screen_vertices[0] = {-1, -6, 0.f};
	screen_vertices[1] = {6, -1, 0.f};
	screen_vertices[2] = {-1, 6, 0.f};

	// Counterclockwise as it's the default opengl front winding direction.
	const std::vector<uint16_t> screen_indices = {0, 1, 2};
	bindVBOandIBO(GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE, screen_vertices, screen_indices);
}

RenderSystem::~RenderSystem()
{
	// Don't need to free gl resources since they last for as long as the program,
	// but it's polite to clean after yourself.
	glDeleteBuffers((GLsizei)vertex_buffers.size(), vertex_buffers.data());
	glDeleteBuffers((GLsizei)index_buffers.size(), index_buffers.data());
	glDeleteTextures((GLsizei)texture_gl_handles.size(), texture_gl_handles.data());
	glDeleteTextures(1, &off_screen_render_buffer_color);
	glDeleteRenderbuffers(1, &off_screen_render_buffer_depth);
	gl_has_errors();

	for (uint i = 0; i < effect_count; i++)
	{
		glDeleteProgram(effects[i]);
	}

	//fonts 
	for (auto& font_entry : m_fonts){
		for (auto& glyph_entry : font_entry.second.characters){
			glDeleteTextures(1, &glyph_entry.second.TextureID);
		}
	}
	glDeleteProgram(m_font_shaderProgram);
	glDeleteBuffers(1, &m_font_VBO);
	glDeleteVertexArrays(1, &m_font_VAO);

	// ui
	glDeleteProgram(m_ui_shaderProgram);
	glDeleteBuffers(1, &m_ui_vbo);
	glDeleteVertexArrays(1, &m_ui_vao);

	//instance
	glDeleteVertexArrays(1, &m_grass_vao);
	glDeleteBuffers(1, &m_grass_instance_vbo);
	glDeleteVertexArrays(1, &m_rain_vao);
	glDeleteBuffers(1, &m_rain_instance_vbo);
	glDeleteProgram(m_rain_program);

	// delete allocated resources
	glDeleteFramebuffers(1, &frame_buffer);
	gl_has_errors();

	// remove all entities created by the render system
	while (registry.renderRequests.entities.size() > 0)
		registry.remove_all_components_of(registry.renderRequests.entities.back());
}

// Initialize the screen texture from a standard sprite
bool RenderSystem::initScreenTexture()
{
	registry.screenStates.emplace(screen_state_entity);

	int framebuffer_width, framebuffer_height;
	glfwGetFramebufferSize(const_cast<GLFWwindow *>(window), &framebuffer_width, &framebuffer_height); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays

	glGenTextures(1, &off_screen_render_buffer_color);
	glBindTexture(GL_TEXTURE_2D, off_screen_render_buffer_color);
	// draw the world at window size; on retina the final pass scales it up 2x (pixel art looks the same, 4x fewer pixels)
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, window_width_px, window_height_px, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); // crisp pixels when scaled up
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	gl_has_errors();

	glGenRenderbuffers(1, &off_screen_render_buffer_depth);
	glBindRenderbuffer(GL_RENDERBUFFER, off_screen_render_buffer_depth);
	glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, off_screen_render_buffer_color, 0);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, window_width_px, window_height_px);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, off_screen_render_buffer_depth); // attach depth so overlapping shadows don't stack
	gl_has_errors();

	assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

	return true;
}

bool gl_compile_shader(GLuint shader)
{
	glCompileShader(shader);
	gl_has_errors();
	GLint success = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (success == GL_FALSE)
	{
		GLint log_len;
		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
		std::vector<char> log(log_len);
		glGetShaderInfoLog(shader, log_len, &log_len, log.data());
		glDeleteShader(shader);

		gl_has_errors();

		fprintf(stderr, "GLSL: %s", log.data());
		return false;
	}

	return true;
}

bool loadEffectFromFile(
	const std::string &vs_path, const std::string &fs_path, GLuint &out_program)
{
	// Opening files
	std::ifstream vs_is(vs_path);
	std::ifstream fs_is(fs_path);
	if (!vs_is.good() || !fs_is.good())
	{
		fprintf(stderr, "Failed to load shader files %s, %s", vs_path.c_str(), fs_path.c_str());
		assert(false);
		return false;
	}

	// Reading sources
	std::stringstream vs_ss, fs_ss;
	vs_ss << vs_is.rdbuf();
	fs_ss << fs_is.rdbuf();
	std::string vs_str = vs_ss.str();
	std::string fs_str = fs_ss.str();
	const char *vs_src = vs_str.c_str();
	const char *fs_src = fs_str.c_str();
	GLsizei vs_len = (GLsizei)vs_str.size();
	GLsizei fs_len = (GLsizei)fs_str.size();

	GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertex, 1, &vs_src, &vs_len);
	GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragment, 1, &fs_src, &fs_len);
	gl_has_errors();

	// Compiling
	if (!gl_compile_shader(vertex))
	{
		fprintf(stderr, "Vertex compilation failed");
		assert(false);
		return false;
	}
	if (!gl_compile_shader(fragment))
	{
		fprintf(stderr, "Vertex compilation failed");
		assert(false);
		return false;
	}

	// Linking
	out_program = glCreateProgram();
	glAttachShader(out_program, vertex);
	glAttachShader(out_program, fragment);
	glLinkProgram(out_program);
	gl_has_errors();

	{
		GLint is_linked = GL_FALSE;
		glGetProgramiv(out_program, GL_LINK_STATUS, &is_linked);
		if (is_linked == GL_FALSE)
		{
			GLint log_len;
			glGetProgramiv(out_program, GL_INFO_LOG_LENGTH, &log_len);
			std::vector<char> log(log_len);
			glGetProgramInfoLog(out_program, log_len, &log_len, log.data());
			gl_has_errors();

			fprintf(stderr, "Link error: %s", log.data());
			assert(false);
			return false;
		}
	}

	// No need to carry this around. Keeping these objects is only useful if we recycle
	// the same shaders over and over, which we don't, so no need and this is simpler.
	glDetachShader(out_program, vertex);
	glDetachShader(out_program, fragment);
	glDeleteShader(vertex);
	glDeleteShader(fragment);
	gl_has_errors();

	return true;
}

bool RenderSystem::fontInit()//FROM CLASS SIMPLEGL 3
{
	if (!initFontRendering())
		return false;

	if (!loadFont(FontId::PixelifyRegular, fonts_path("PixelifySans-Regular.ttf"), 48)){
		return false;
	}

	if (!loadFont(FontId::PixelifyBold, fonts_path("PixelifySans-Bold.ttf"), 48)){
		return false;
	}

	if (!loadFont(FontId::PressStart2PRegular, fonts_path("PressStart2P-Regular.ttf"), 48)){
		return false;
	}

	return true;
}

bool RenderSystem::initFontRendering()
{
	// uses existing helper instead of the class stuff sorta
	bool ok = loadEffectFromFile(shader_path("font.vs.glsl"), shader_path("font.fs.glsl"), m_font_shaderProgram);
	assert(ok);

	// one-time projection: pixel coordinates, origin bottom-left, y goes UP
	glUseProgram(m_font_shaderProgram);
	glm::mat4 projection = glm::ortho(0.0f, (float)window_width_px, 0.0f, (float)window_height_px);
	GLint project_location = glGetUniformLocation(m_font_shaderProgram, "projection");
	assert(project_location > -1);
	// std::cout << "project_location: " << project_location << std::endl;
	glUniformMatrix4fv(project_location, 1, GL_FALSE, glm::value_ptr(projection));
	m_font_color_loc = glGetUniformLocation(m_font_shaderProgram, "textColor");
	assert(m_font_color_loc > -1);

	mat4 identity(1.0f);
	glUniformMatrix4fv(glGetUniformLocation(m_font_shaderProgram, "transform"), 1, GL_FALSE, glm::value_ptr(identity));

	// font buffer setup
	glGenVertexArrays(1, &m_font_VAO);
	glGenBuffers(1, &m_font_VBO);

	// bind buffers
	glBindVertexArray(m_font_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);

	// release buffers
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(default_vao);

    return true;
}

bool RenderSystem::loadFont(FontId id, const std::string &filename, unsigned int pixel_size)
{
	if (pixel_size == 0 || m_fonts.find(id) != m_fonts.end()) return false;

	// init FreeType fonts
	FT_Library ft;
	if (FT_Init_FreeType(&ft))
	{
		std::cerr << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
		return false;
	}

	FT_Face face;
	if (FT_New_Face(ft, filename.c_str(), 0, &face))
	{
		std::cerr << "ERROR::FREETYPE: Failed to load font: " << filename << std::endl;
		FT_Done_FreeType(ft);
		return false;
	}

	// extract a default size
	if (FT_Set_Pixel_Sizes(face, 0, pixel_size))
    {
        FT_Done_Face(face);
        FT_Done_FreeType(ft);
        return false;
    }

	FontData font;

    GLint previous_alignment;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_alignment);

	// disable byte-alignment restriction in OpenGL
	// disable byte-alignment restriction in OpenGL
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	// one big texture (atlas) for all 128 glyphs in a 16 x 8 grid of equal cells,
	// so a whole string uses one texture and one draw call (like an old console's font tileset)
	const int PAD = 2; // empty pixels around each glyph so linear filtering doesn't bleed into its neighbours
	const int cell_w = (int)(face->size->metrics.max_advance >> 6) + PAD * 2;
	const int cell_h = (int)((face->size->metrics.ascender - face->size->metrics.descender) >> 6) + PAD * 2;
	const int COLS = 16, ROWS = 8;
	const int atlas_w = COLS * cell_w, atlas_h = ROWS * cell_h;

	glGenTextures(1, &font.atlas);
	glBindTexture(GL_TEXTURE_2D, font.atlas);
	std::vector<unsigned char> blank(atlas_w * atlas_h, 0); // start fully transparent
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, atlas_w, atlas_h, 0, GL_RED, GL_UNSIGNED_BYTE, blank.data());
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// load each of the chars - note only first 128 ASCII chars
	for (unsigned int c = 0; c < 128; c++)
	{
		if (FT_Load_Char(face, c, FT_LOAD_RENDER))
		{
			std::cerr << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
			continue;
		}

		const int w = face->glyph->bitmap.width;
		const int h = face->glyph->bitmap.rows;
		const int x = (c % COLS) * cell_w + PAD; // this glyph's cell in the grid
		const int y = (c / COLS) * cell_h + PAD;

		if (w > cell_w - PAD * 2 || h > cell_h - PAD * 2)
		{
			std::cerr << "glyph " << c << " is too big for its atlas cell" << std::endl;
			continue;
		}

		// copy the glyph's pixels into its cell
		if (w > 0 && h > 0) // space has no pixels
			glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);

		Character ch = {
			font.atlas,
			glm::ivec2(w, h),
			glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
			static_cast<unsigned int>(face->glyph->advance.x),
			static_cast<char>(c)};
		ch.uv_min = glm::vec2(x, y) / glm::vec2(atlas_w, atlas_h);
		ch.uv_max = glm::vec2(x + w, y + h) / glm::vec2(atlas_w, atlas_h);
		font.characters.emplace(c, ch);
	}

	glBindTexture(GL_TEXTURE_2D, 0);
	glPixelStorei(GL_UNPACK_ALIGNMENT, previous_alignment);

	// clean up
	FT_Done_Face(face);
	FT_Done_FreeType(ft);

    if (font.characters.empty()) return false;

    m_fonts.emplace(id, std::move(font));
    return true;
}
