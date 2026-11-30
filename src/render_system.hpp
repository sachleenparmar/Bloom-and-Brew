#pragma once

#include <array>
#include <utility>
#include <map>

#include "common.hpp"
#include "components.hpp"
#include "biome_system.hpp"
#include "crow_dialogue.hpp"
#include "tiny_ecs.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H

// font character structure
struct Character
{
	unsigned int TextureID; // the font's atlas texture (shared by every glyph)
	glm::ivec2 Size;		// Size of glyph
	glm::ivec2 Bearing;		// Offset from baseline to left/top of glyph
	unsigned int Advance;	// Offset to advance to next glyph
	char character;
	glm::vec2 uv_min = {0.f, 0.f}; // this glyph's top-left corner in the atlas (0..1)
	glm::vec2 uv_max = {0.f, 0.f}; // this glyph's bottom-right corner in the atlas (0..1)
};

// Nine Slice UI Drawing
struct NineSliceBorder
{
	float left;
	float right;
	float top;
	float bottom;
};

enum class FontId
{
	PixelifyRegular,
	PixelifyBold,
	PressStart2PRegular
};

struct FontData
{
	std::map<char, Character> characters;
	GLuint atlas = 0; // one texture holding every glyph of this font
};

enum class SaveDialogState
{
	None,
	ConfirmLoad,
	ConfirmOverwrite,
	SaveSucceeded,
	SaveFailed,
	LoadFailed,
	SaveUnavailableInTutorial,
	LoadUnavailableInTutorial,
	ConfirmSaveAndReturnHome,
	ConfirmReturnHomeWithoutSave,
	ChooseTutorial
};

enum class ManualPage
{
	GettingStarted,
	Controls,
	Gardening,
	Potions,
	Crafting,
	Creatures,
	WeatherNight,
	BiomesDecor
};

struct GrassInstance
{
	vec2 position;
	vec3 element_colour;
	float tint_opacity;
};

struct RainInstance
{
	vec2 position;
	vec2 size;
};

// everything shadow_instanced.vs.glsl needs to know about ONE shadow
struct ShadowInstance
{
	vec2 position; // where the sprite's centre is drawn
	vec2 scale;
	float angle;
	float lift;	 // height above the ground (pushes the shadow away)
	float alpha; // fading sprites fade their shadow too
	vec4 uv;	 // xy = uv_scale, zw = uv_offset (sprite sheet frame)
};
const size_t MAX_SHADOWS = 4096;

// what the inventory popup needs to know about one item (filled in by the world system)
struct InventoryItemView
{
	TEXTURE_ASSET_ID texture;
	vec3 tint;
	int count;
	int ring_position;
	bool animated;
	std::string name;
	bool can_equip = true;
	ivec2 icon_grid = {1, 1};
	ivec2 icon_cell = {0, 0};
};

struct CraftingItemView
{
	TEXTURE_ASSET_ID texture;
	vec3 tint;
	int count; // in inventory
	bool animated;
	std::string description;
	bool can_craft;
	ivec2 icon_grid = {1, 1};
	ivec2 icon_cell = {0, 0};

	struct Ingredient
	{
		TEXTURE_ASSET_ID texture;
		vec3 tint;
		int need;
		int have;
	};
	std::vector<Ingredient> ingredients;
};

// System responsible for setting up OpenGL and for rendering all the
// visual entities in the game
class RenderSystem
{
	/**
	 * The following arrays store the assets the game will use. They are loaded
	 * at initialization and are assumed to not be modified by the render loop.
	 *
	 * Whenever possible, add to these lists instead of creating dynamic state
	 * it is easier to debug and faster to execute for the computer.
	 */
	std::array<GLuint, texture_count> texture_gl_handles;
	std::array<ivec2, texture_count> texture_dimensions;

	// Make sure these paths remain in sync with the associated enumerators.
	// Associated id with .obj path
	const std::vector<std::pair<GEOMETRY_BUFFER_ID, std::string>> mesh_paths =
		{
			std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::PLAYER, mesh_path("salmon.obj"))
			// specify meshes of other assets here
	};

	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, texture_count> texture_paths = {
		textures_path("person.png"),
		textures_path("grass.png"),
		// textures_path("soil.png"),
		textures_path("flower_blue.png"),
		textures_path("flower_red.png"),
		textures_path("flower_yellow.png"),
		textures_path("potion_blue.png"),
		textures_path("potion_red.png"),
		textures_path("potion_yellow.png"),
		textures_path("potion_white.png"),
		textures_path("potion_triangle_green.png"),	 // Placeholder for enemy repellant
		textures_path("potion_triangle_black.png"), // Placeholder for obstacle destroying potion
		textures_path("rock.png"),
		textures_path("smol_rock.png"),
		textures_path("PLACEHOLDER_mushroom.png"), // Placeholder for mushroom obstacle
		textures_path("PLACEHOLDER_tree.png"),	   // Placeholder for tree obstacle
		textures_path("PLACEHOLDER_branch.png"),   // Placeholder for branch obstacle
		textures_path("blue_flower_seed_bag.png"),
		textures_path("blue_flower_sprouts.png"),
		textures_path("red_flower_seed_bag.png"),
		textures_path("yellow_flower_seed_bag.png"),
		textures_path("white_flower_seed_bag.png"),
		textures_path("slime.png"),
		textures_path("slime_white.png"),
		textures_path("crow.png"),

		textures_path("Blue_Flower_Bud.png"),
		textures_path("red_flower_sprouts.png"),
		textures_path("yellow_flower_sprouts.png"),
		textures_path("white_flower_sprouts.png"),
		textures_path("Red_Flower_Bud.png"),
		textures_path("Yellow_Flower_Bud.png"),
		textures_path("White_Flower_Bud.png"),
		textures_path("flower_white.png"),
		textures_path("crafting.png"),

		textures_path("altar.png"),
		textures_path("smol_altar.png"),

		textures_path("tutorials/tutorial_btn_next.png"),
		textures_path("tutorials/tutorial_btn_skip.png"),
		textures_path("tutorials/tutorial_move.png"),
		textures_path("tutorials/tutorial_rock.png"),
		textures_path("tutorials/tutorial_seed_reveal.png"),
		textures_path("tutorials/tutorial_inventory.png"),
		textures_path("tutorials/tutorial_seed_plant.png"),
		textures_path("tutorials/tutorial_element_matching.png"),
		textures_path("tutorials/tutorial_potion_throwing.png"),
		textures_path("tutorials/tutorial_growth_stage.png"),
		textures_path("tutorials/tutorial_harvesting.png"),
		textures_path("tutorials/tutorial_crafting_potion.png"),
		textures_path("tutorials/tutorial_enemies.png"),
		textures_path("tutorials/tutorial_goal.png"),
		textures_path("tutorials/tutorial_btn_final.png"),

		textures_path("tutorials/tutorial_goal_bar_move.png"),
		textures_path("tutorials/tutorial_goal_bar_rock.png"),
		textures_path("tutorials/tutorial_goal_bar_seed_reveal.png"),
		textures_path("tutorials/tutorial_goal_bar_inventory.png"),
		textures_path("tutorials/tutorial_goal_bar_seed_plant.png"),
		textures_path("tutorials/tutorial_goal_bar_element_matching.png"),
		textures_path("tutorials/tutorial_goal_bar_potion_throwing.png"),
		textures_path("tutorials/tutorial_goal_bar_growth_stage.png"),
		textures_path("tutorials/tutorial_goal_bar_harvesting.png"),
		textures_path("tutorials/tutorial_goal_bar_crafting_potion.png"),
		textures_path("tutorials/tutorial_goal_bar_enemies.png"),
		textures_path("tutorials/tutorial_goal_bar_start.png"),

		textures_path("ui/ui_9slice_panel.png"),
		textures_path("ui/ui_9slice_btn_green.png"),
		textures_path("ui/ui_9slice_btn_paper.png"),
		textures_path("ui/ui_9slice_btn_red.png"),
		textures_path("ui/ui_9slice_btn_wood.png"),

		textures_path("rock_item.png"),
		textures_path("mushroom_item.png"),
		textures_path("wood_item.png"),

		textures_path("mushroom.png"),

		textures_path("decorations/torch_red.png"),
		textures_path("decorations/torch_blue.png"),
		textures_path("decorations/torch_yellow.png"),
		textures_path("decorations/torch_white.png"),
		textures_path("decorations/Fences.png"),
		textures_path("decorations/Paths.png"),
		textures_path("decorations/bed.png"),
		textures_path("decorations/pot_4.png"),
		textures_path("decorations/christmas tree still.png"),
		textures_path("decorations/bench.png"),
		textures_path("decorations/Piknik basket.png"),
		textures_path("decorations/Piknik blanket.png"),
		textures_path("decorations/stone_bench.png"),
		textures_path("decorations/stone_prayer_statue.png"),
		textures_path("decorations/pond.png"),
		textures_path("decorations/birdhouse.png"),
		textures_path("decorations/floating crystal.png"),
		textures_path("decorations/frog statue.png"),
		textures_path("decorations/orb man statue.png"),
		textures_path("decorations/fence_gate.png"),
		textures_path("decorations/banner_crow.png"),
    	textures_path("decorations/banner_crystal.png"),
    	textures_path("decorations/banner_heart.png"),
    	textures_path("decorations/banner_mushroom.png"),
    	textures_path("decorations/banner_space.png"),
    	textures_path("decorations/banner_squid.png"),
    	textures_path("decorations/Crystal_Ball.png"),
    	textures_path("decorations/crystal_shelf.png"),
    	textures_path("decorations/Rune_Stone.png"),
    	textures_path("decorations/throne.png"),
		textures_path("decorations/Wishing_Well.png"),
		textures_path("decorations/silver_fire_trophy.png"),
    	textures_path("decorations/silver_ice_trophy.png"),
    	textures_path("decorations/silver_lightning_trophy.png"),
    	textures_path("decorations/silver_water_trophy.png"),
		textures_path("decorations/gold_fire_trophy.png"),
    	textures_path("decorations/gold_ice_trophy.png"),
    	textures_path("decorations/gold_lightning_trophy.png"),
    	textures_path("decorations/gold_water_trophy.png"),
		textures_path("decorations/FINAL_TROPHY.png"),


		textures_path("tutorials/tutorial_btn_back.png"),
		textures_path("tutorials/tutorial_goal_tick.png"),

		textures_path("circle.png"),

		textures_path("manuals/ui-manual-1-getting-started-panel.png"),
		textures_path("manuals/ui-manual-2-controls-panel.png"),
		textures_path("manuals/ui-manual-3-gardening-panel.png"),
		textures_path("manuals/ui-manual-4-potions-panel.png"),
		textures_path("manuals/ui-manual-5-crafting-panel.png"),
		textures_path("manuals/ui-manual-6-creatures-panel.png"),
		textures_path("manuals/ui-manual-7-weather-night-panel.png"),
		textures_path("manuals/ui-manual-8-exploration-decorating-panel.png"),

		textures_path("home/ui-home-bglogo.png"),
		textures_path("rune_strip.png"),

		textures_path("letter.png"),
		textures_path("rating/ui-evaluation-star-filled.png"),
		textures_path("rating/ui-evaluation-star-half.png"),
		textures_path("rating/ui-evaluation-star-empty.png"),

		textures_path("ui/key_q.png"),
		textures_path("ui/key_e.png"),
		textures_path("ui/mouse_left.png"),
		textures_path("ui/mouse_right.png"),

		textures_path("ground_grass.png"),
		textures_path("biomes/space/ground_space.png"),
		textures_path("biomes/crystal/ground_crystal.png"),
		textures_path("biomes/underwater/ground_underwater.png"),
		textures_path("biomes/fairy/ground_fairy.png"),

		textures_path("clock/sky_24h.png"),
		textures_path("clock/weather_sunny.png"),
		textures_path("clock/weather_rain.png"),
		textures_path("clock/weather_windy.png"),
		textures_path("clock/weather_snow.png"),
		textures_path("clock/weather_storm.png"),
		textures_path("clock/weather_heatwave.png"),
		textures_path("clock/weather_night_clear.png"),
		textures_path("biomes/space/gemini_32px.png"),
		textures_path("biomes/space/libra_32px.png"),
		textures_path("biomes/space/pisces_32px.png"),
		textures_path("biomes/space/spark_32px.png"),

		textures_path("biomes/crystal/Pink_crystal4.png"),
		textures_path("biomes/crystal/Violet_crystal4.png"),
		textures_path("biomes/crystal/Yellow-green_crystal4.png"),

		textures_path("biomes/underwater/Blue_coral3_shadow2.png"),
		textures_path("biomes/underwater/Pearl_sea_shell1_shadow2.png"),
		textures_path("biomes/underwater/Riff4_shadow2.png"),
		textures_path("biomes/underwater/Starfish2_shadow2.png"),
		textures_path("biomes/underwater/Yellow-white-gray_shell1_shadow2.png"),

		textures_path("biomes/fairy/fairy_jar_blue.png"),
		textures_path("biomes/fairy/fairy_jar_red.png"),
		textures_path("biomes/fairy/fairy_jar_green.png"),

		textures_path("biomes/locks/Shield-like Padlock - GOLD - 0001.png"),
		textures_path("biomes/locks/Shield-like Padlock - GOLD - 0003.png"),

		textures_path("biomes/decor/crystal_blue.png"),
		textures_path("biomes/decor/crystal_dark_red.png"),
		textures_path("biomes/decor/crystal_pink.png"),
		textures_path("biomes/decor/crystal_violet.png"),
		textures_path("biomes/decor/crystal_yellow_green.png"),
		textures_path("biomes/decor/crystal_yellow.png"),
		textures_path("biomes/decor/fairy_curved_tree.png"),
		textures_path("biomes/decor/fairy_light_balls_tree.png"),
		textures_path("biomes/decor/fairy_gazebo.png"),
		textures_path("biomes/decor/fairy_tree_idol.png"),
		textures_path("biomes/decor/underwater_anchor.png"),
		textures_path("biomes/decor/underwater_crab.png"),
		textures_path("biomes/decor/underwater_statue.png"),
		textures_path("biomes/decor/underwater_broken_column.png"),
		textures_path("biomes/decor/space_moon_purple.png"),
		textures_path("biomes/decor/space_moon_sand.png"),
		textures_path("biomes/decor/space_moon_red.png"),
		textures_path("biomes/decor/space_star_red.png"),
		textures_path("biomes/decor/space_star_cyan.png"),
		textures_path("biomes/decor/space_star_yellow.png"),
		textures_path("biomes/decor/space_star_pink.png"),
		textures_path("biomes/decor/space_asteroid_a.png"),
		textures_path("biomes/decor/space_asteroid_b.png"),
		textures_path("biomes/decor/space_asteroid_c.png"),
		textures_path("biomes/decor/space_planet_blue.png"),
		textures_path("biomes/decor/space_planet_teal.png"),
		textures_path("ui/mouse_2.png"),
		textures_path("ui/arrow.png"),

	};

	std::array<GLuint, effect_count> effects;
	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, effect_count> effect_paths = {
		shader_path("coloured"),
		shader_path("egg"),
		shader_path("salmon"),
		shader_path("textured"),
		// shader_path("soil"),
		shader_path("grass"),
		shader_path("water"),
		shader_path("torch"),
		shader_path("shadow")};

	struct UniformLocs
	{
		GLint transform,
			projection,
			persp,
			fcolor,
			uv_scale,
			uv_offset,
			element_colour,
			tint_opacity,
			shadow_alpha,
			use_preview_tint,
			light_up,
			fog_amount,
			OVERHEAD_COLOUR,
			OVERHEAD_STRENGTH,
			ground_warp,
			alpha_mul,
			time,
			night_darkness,
			fade,
			inverse_projection,
			fog_centre,
			fog_radius,
			fog_wall_colour,
			glow,
			glow_colour,
			lift,
			heat_amount;
	};
	std::array<UniformLocs, effect_count> uniform_locs;

	// vertex attribute locations per shader, looked up once (glGetAttribLocation is a slow string lookup)
	std::array<GLint, effect_count> attr_position;
	std::array<GLint, effect_count> attr_texcoord; 
	std::array<GLint, effect_count> attr_color;	   

	// the last projection sent to each shader, so it's only sent again when it actually changes
	std::array<mat3, effect_count> last_projection;

	std::array<GLuint, geometry_count> vertex_buffers;
	std::array<GLuint, geometry_count> index_buffers;
	std::array<Mesh, geometry_count> meshes;

public:
	// Initialize the window
	bool init(GLFWwindow *window);

	template <class T>
	void bindVBOandIBO(GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices);

	void initializeGlTextures();

	void initializeGlEffects();

	bool fontInit();
	void renderText(FontId font_id, const std::string &text, float x, float y, float scale, const glm::vec3 &color);

	/* UI Init */
	void uiInit();

	void initializeGlMeshes();
	Mesh &getMesh(GEOMETRY_BUFFER_ID id) { return meshes[(int)id]; };

	void initializeGlGeometryBuffers();
	// Initialize the screen texture used as intermediate render target
	// The draw loop first renders to this texture, then it is used for the wind
	// shader
	bool initScreenTexture();

	// Destroy resources associated to one or all entities created by the system
	~RenderSystem();

	// Draw all entities
	void draw();

	mat3 createProjectionMatrix();

	vec2 screenToWorld(vec2 screen_position) const;
	vec2 screenToWorldFlat(vec2 screen_position) const; // no perspective for menus
	vec2 worldToScreen(vec2 world, float &scale) const;

	void drawBadgeNumber(vec2 centre, const std::string &text, float size_factor, vec3 color, bool circle, float brightness = 1.f);
	// which key equips a slot: a small wood keycap, e.g. "3" or "E"
	void drawKeyBadge(vec2 centre, const std::string &key, float size, glm::vec4 tint = glm::vec4(1.f));
	// how many you have: a dark "x3" tag, red when you have none (bottom_left = tag's bottom left corner)
	void drawCountTag(vec2 bottom_left, int count, float size_factor, glm::vec4 tint = glm::vec4(1.f));
	void drawCountLabels();

	vec2 getCameraPosition() const { return camera_position; }
	bool camera_override = false;
	vec2 camera_override_focus = {0.f, 0.f};
	float camera_zoom = 1.f;
	vec2 getCameraFocus() const
	{
		return camera_focus;
	}
	float effectiveZoom() const
	{
		return glm::clamp(camera_zoom, 0.5f, 8.f);
	}

	bool show_fps = false;

	float fog_amount = 0.f;
	float heat_amount = 0.f; // heatwave mirage strength, 0..1
	glm::vec4 ring_hud_tint = glm::vec4(1.f); // greys out the ring HUD while idle (set by WorldSystem)
	vec3 overhead_colour = vec3(1.);
	float overhead_strength = 0.f;

	// std::string timer_text;
	std::string dialogue_text; // cutscene text, empty = hidden
	bool show_crow_dialogue_skip = true;
	void setCrowDialogueText(const std::string &text);
	bool advanceCrowDialoguePage();
	float letterbox = 0.f;
	std::vector<std::string> results_lines; // empty = hidden
	std::array<int, MATERIAL_TYPE_COUNT> material_counts = {};
	std::array<int, 4> crafting_seed_counts = {};
	std::string crafting_hover_description = "Hover over a recipe for more information.";
	float crafting_scroll = 0.f;
	float inventory_scroll = 0.f;

	/* day night */
	float day_time = 0.5f; // 0-1 sunrise - sunset, starts at noon so the screen is bright
	bool is_night = false;
	float night_darkness = 0.f; // 0 = full day, 1 = full night, kept for the debug overlay

	/* UI */
	bool show_game_hud = false;
	bool menu_button_hovered = false;
	vec2 mouse_position = {0.f, 0.f}; 
	bool inventory_open = false; // inventory popup (ring slot 9)
	std::vector<InventoryItemView> inventory_items;
	int inventory_selected = -1;   // index into inventory_items, -1 = nothing selected
	std::string inventory_message; // feedback after pressing a button
	int inventory_hovered_item = -1;
	int inventory_hovered_button = -1; // 0 = add, 1 = remove, 2 = close
	bool prompt_holding_item = false;
	bool prompts_visible = true;
	bool show_tutorial_skip = false;

	bool crafting_open = false; // crafting popup
	std::vector<CraftingItemView> crafting_items;
	int crafting_selected = -1; // index into crafting_items, -1 = nothing selected
	int crafting_hovered_item = -1;
	int crafting_hovered_button = -1;

	bool menu_open = false;
	bool home_open = false;
	bool score_history_open = false;
	bool options_open = false;
	bool options[6] = {};
	std::string score_history_text = "No scores yet";
	std::array<int, 4> score_history_ratings{};
	std::string score_history_grade; // Empty when no evaluation is available.
	bool manual_open = false;
	ManualPage manual_page = ManualPage::GettingStarted;

	/* Rating Letter */
	bool evaluation_letter_open = false;
	std::vector<std::string> evaluation_letter_lines;
	std::vector<int> evaluation_letter_ratings;
	std::string evaluation_letter_grade;

	/*  0 → Resume
		1 → Manual
		2 → Load Game
		3 → Save
		4 → Save & Return to Home    */
	int menu_item_hovered = -1;

	SaveDialogState save_dialog = SaveDialogState::None;
	int save_dialog_hovered = -1;

	int current_day = 1;
	std::string current_weather = "SUNNY";
	std::vector<std::string> current_weather_effects; // current weather effect explanation

	vec3 fade_color = {1.f, 1.f, 1.f};
	float fade_alpha = 0.f;

	vec2 fog_centre = {0.f, 0.f};
	float fog_radius = 100000.f; // hyuuuuge = no fog wall
	float camera_shake = 0.f;
	vec3 fog_wall_colour = FOG_WALL_COLOUR;
	bool fog_wall_locked = false;
	float dream_ground = 0.f;
	std::array<float, (int)Biome::COUNT> biome_fog = {}; // 0 = clear, 1 = fully fogged
	GLuint biome_map_texture = 0;
	std::vector<vec3> biome_tint_table; // one tint per tile
	void upload_biome_map();
	void bind_biome_map(GLuint program);

	// padlocks: anim < 0 hidden, 0 closed, 0..1 opening
	std::array<float, (int)Biome::COUNT> biome_lock_anim = {-1.f, -1.f, -1.f, -1.f, -1.f};
	std::array<float, (int)Biome::COUNT> biome_lock_error_ms = {};
	void biome_lock_rect(int biome, vec2 &centre, vec2 &size, bool *pinned = nullptr) const;
	bool biome_lock_hit(int biome, vec2 mouse) const;
	bool player_beside_biome(int biome) const; // within a few tiles of that biome's fog
	void drawBiomeLocks();
	float text_width(FontId font_id, const std::string &text, float scale) const;
	float element_tint = 1.f;

	float grid_alpha = 0.f;
	vec2 grid_centre = {0.f, 0.f};
	float grid_radius = 0.f;

	bool guide_visible = false;
	vec2 guide_centre = {0.f, 0.f};
	float guide_radius = 0.f; 
	void drawGuidePointer();

private:
	// Internal drawing functions for each entity type
	void drawTexturedMesh(Entity entity, const RenderRequest &render_request,
						  Motion &motion, const mat3 &projection);
	bool drawing_outline = false;
	void drawOutline(Entity entity, const RenderRequest &render_request, const mat3 &projection);
	void drawToScreen();
	void drawShadow(const mat3 &projection);

	// Window handle
	GLFWwindow *window;

	// font members
	std::map<FontId, FontData> m_fonts;
	// std::map<char, Character> m_ftCharacters;
	GLuint m_font_shaderProgram = 0;
	GLuint m_font_VAO = 0;
	GLuint m_font_VBO = 0;
	GLuint default_vao = 0;

	GLuint m_grass_vao = 0;
	GLuint m_grass_instance_vbo = 0;
	GLuint m_grass_tile_size_loc = -1;
	GLint m_grass_grid_alpha_loc = -1;
	GLint m_grass_biome_rects_loc;
	GLint m_grass_grid_centre_loc = -1;
	GLint m_grass_grid_radius_loc = -1;
	void GrassInstancedInit();
	void GrassInstancedDraw(const mat3 &projection);

	GLuint m_rain_program = 0;
	GLuint m_rain_vao = 0;
	GLuint m_rain_instance_vbo = 0;
	GLuint m_rain_projection_loc;
	GLuint m_rain_fcolor_loc;
	void RainInstancedInit();
	void RainInstancedDraw(const mat3 &projection);

	GLuint m_shadow_program = 0;
	GLuint m_shadow_vao = 0;
	GLuint m_shadow_instance_vbo = 0;
	void ShadowInstancedInit();

	void ParticleInstancedDraw(const mat3 &projection, const std::vector<Entity> &entities, vec3 color);

	bool initFontRendering();
	bool loadFont(FontId id, const std::string &filename, unsigned int pixel_size);

	double fps_last_time = 0.0;
	int fps_frame_count = 0;
	int fps_display = 0;

	int draw_calls_this_frame = 0; // for performance
	int world_calls_this_frame = 0;
	int world_calls_display = 0;
	int total_calls_display = 0;

	// Screen texture handles
	GLuint frame_buffer;
	GLuint off_screen_render_buffer_color;
	GLuint off_screen_render_buffer_depth;

	Entity screen_state_entity;

	vec2 camera_position = {0.f, 0.f};
	vec2 camera_focus = {0.f, 0.f};

	// ui members
	GLuint m_ui_shaderProgram = 0;
	struct UILocs { GLint position, size, fcolor, use_texture, uv_min, uv_max, angle; };//same as others for performance
	UILocs m_ui_locs;
	GLint m_font_color_loc = -1;
	GLuint m_ui_vao = 0;
	GLuint m_ui_vbo = 0;
	void drawUI();
	void drawButtonPrompts();
	void drawEdgeWarning(); // "Can not explore this area" while the player is at the map's edge
	void drawUIRect(glm::vec2 position, glm::vec2 size, glm::vec4 color);
	void drawInventoryPopup();
	void drawCraftingPopup();
	void drawMaterialTotals(bool show_seeds);
	void drawUIImage(glm::vec2 position, glm::vec2 size, TEXTURE_ASSET_ID texture, glm::vec2 uv_min, glm::vec2 uv_max, glm::vec4 tint = glm::vec4(1.f), float angle = 0.f);
	void drawNineSliceUI(
		glm::vec2 position, glm::vec2 size, TEXTURE_ASSET_ID texture,
		NineSliceBorder source_border, NineSliceBorder display_border, glm::vec4 tint = glm::vec4(1.f));
	void drawUIButton(
		glm::vec2 position, glm::vec2 size,
		const std::string &text, float text_scale, glm::vec3 text_color,
		FontId font_id,
		TEXTURE_ASSET_ID texture,
		NineSliceBorder source_border, NineSliceBorder display_border, float text_left_inset = -1.f);
	void drawMenuPanel();
	void drawManualPanel();
	void drawHomePage();
	void drawScoreHistoryPanel();
	void drawRatingStars(int rating, glm::vec2 position, float scale);
	void drawSaveDialog();
	void drawEvaluationLetter();
	void drawClockHUD();
	void drawCrowDialogue();
	void drawRichLine(const std::string &line, float x, float baseline, float scale, FontId font,
	                  vec3 base_colour, vec3 &colour, bool draw = true);
	void updateCrowDialogue();
	void drawWeatherExplanation(vec2 pos, vec2 size);
	void drawEaterArrows();
	CrowDialogue crow_dialogue;

	mat3 inverse_projection = mat3(1.f);
};

bool loadEffectFromFile(
	const std::string &vs_path, const std::string &fs_path, GLuint &out_program);
