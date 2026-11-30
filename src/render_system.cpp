// internal
#include "render_system.hpp"
#include <SDL.h>
#include <iostream>

#include "tiny_ecs_registry.hpp"
#include "ui_layout.hpp"
#include "day_night_system.hpp"

const float PERSPECTIVE = 0.65f;

static void carried_ground_fix(Entity e, vec2 &position, float &h)
{
	if (!registry.sortFollows.has(e))
		return;
	const float TILT = 0.45f; // same as the shaders and compare_y
	const Motion &self = registry.motions.get(e);
	const Motion &target = registry.motions.get(registry.sortFollows.get(e).target);
	const float drop = (target.position.y + std::abs(target.scale.y) * TILT) -
					   (self.position.y + std::abs(self.scale.y) * TILT);
	position.y += drop;
	h += drop;
}

static void sprite_uv(Entity entity, vec2 &uv_scale, vec2 &uv_offset)
{
	uv_scale = {1.f, 1.f}; // default
	uv_offset = {0.f, 0.f};
	if (registry.animations.has(entity))
	{
		const Animation &anim = registry.animations.get(entity);

		uv_scale = vec2(
			1.f / anim.columns, // size of frame
			1.f / anim.rows);

		int column = 0;

		if (registry.players.has(entity))
		{
			column = registry.players.get(entity).facing;
		}
		else if (!anim.segments.empty())
		{
			const AnimationSegment &seg = anim.segments[anim.current_segment];
			column = seg.column_offset + anim.direction;
		}
		else
		{
			column = anim.direction;
		}

		uv_offset = vec2(
			column * uv_scale.x,
			anim.row * uv_scale.y);
	}
	if (registry.uvScrolls.has(entity))
	{
		const UVScroll &scroll = registry.uvScrolls.get(entity);
		uv_scale *= scroll.repeat;
		uv_offset += scroll.offset;
	}
}

void RenderSystem::drawTexturedMesh(Entity entity, const RenderRequest &render_request,
									Motion &motion, const mat3 &projection)
{
	// Transformation code, see Rendering and Transformation in the template
	// specification for more info Incrementally updates transformation matrix,
	// thus ORDER IS IMPORTANT
	Transform transform;

	// only the sprite move
	vec2 draw_position = motion.position + motion.sprite_offset;

	/* Offset the held item sprite upward by its height without changing its ground position */
	float lift = 0.f; // height after perspective

	if (registry.heights.has(entity) || registry.sortFollows.has(entity))
	{
		float h = registry.heights.has(entity) ? registry.heights.get(entity).h : 0.f;

		if (render_request.used_effect == EFFECT_ASSET_ID::SHADOW)
			h = 0.f; // drawShadow moves the shadow's ground point itself and passes the height as shadow_lift
		else
		{
			carried_ground_fix(entity, draw_position, h); // carried things stand where their carrier stands
			if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED && render_request.layer != RENDER_LAYER::GROUND)
			{
				lift = h;
				h = 0.f;
			}
		}
		transform.translate(draw_position - glm::vec2(0, h));
	}

	else if (registry.flowers.has(entity))
	{
		// Offset the flower sprite to stays at its tile centre.
		transform.translate(draw_position - vec2(0.f, registry.flowers.get(entity).sprite_offset_y));
	}
	else
	{
		transform.translate(draw_position);
	}
	transform.rotate(motion.angle); // used by the angled debug lines of collision meshes
	transform.scale(motion.scale);

	const GLuint used_effect_enum = (GLuint)render_request.used_effect;
	assert(used_effect_enum != (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT);
	const GLuint program = (GLuint)effects[used_effect_enum];

	// Setting shaders
	glUseProgram(program);
	const UniformLocs &u_loc = uniform_locs[used_effect_enum];

	// menus and UI stay flat, everything else gets the perspective
	float persp = (render_request.layer >= RENDER_LAYER::FLAT_START) ? 0.f : PERSPECTIVE;
	glUniform1f(u_loc.persp, persp);

	if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED)
	{
		glUniform1f(u_loc.ground_warp, render_request.layer == RENDER_LAYER::GROUND ? 1.f : 0.f);
		glUniform1f(u_loc.lift, lift);
		const bool glows = registry.glows.has(entity);
		const vec3 glow_col = glows ? registry.glows.get(entity).colour : vec3(1.f);
		glUniform1f(u_loc.glow, glows ? registry.glows.get(entity).amount : 0.f);
		glUniform3f(u_loc.glow_colour, glow_col.r, glow_col.g, glow_col.b);
	}
	float alpha = 1.f;
	if (registry.occlusionFades.has(entity) && render_request.used_effect != EFFECT_ASSET_ID::SHADOW)
		alpha = registry.occlusionFades.get(entity).alpha;
	if (registry.fades.has(entity))
		alpha *= registry.fades.get(entity).alpha;
	glUniform1f(u_loc.alpha_mul, alpha);

	assert(render_request.used_geometry != GEOMETRY_BUFFER_ID::GEOMETRY_COUNT);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

	// Input data location as in the vertex buffer
	if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED ||
		render_request.used_effect == EFFECT_ASSET_ID::TORCH ||
		render_request.used_effect == EFFECT_ASSET_ID::SHADOW)
	{
		const GLint in_position_loc = attr_position[used_effect_enum]; // looked up once in initializeGlEffects
		const GLint in_texcoord_loc = attr_texcoord[used_effect_enum];
		assert(in_texcoord_loc >= 0);

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(TexturedVertex), (void *)0);

		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(
			in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
			(void *)sizeof(
				vec3)); // note the stride to skip the preceeding vertex position

		// Enabling and binding texture to slot 0
		glActiveTexture(GL_TEXTURE0);

		GLuint texture_id = texture_gl_handles[(GLuint)render_request.used_texture];
		glBindTexture(GL_TEXTURE_2D, texture_id);

		if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED ||
			render_request.used_effect == EFFECT_ASSET_ID::SHADOW)
		{
			vec2 uv_scale, uv_offset;
			sprite_uv(entity, uv_scale, uv_offset);
			glUniform2f(u_loc.uv_scale, uv_scale.x, uv_scale.y);
			glUniform2f(u_loc.uv_offset, uv_offset.x, uv_offset.y);
		}
	}
	else if (render_request.used_effect == EFFECT_ASSET_ID::PLAYER || render_request.used_effect == EFFECT_ASSET_ID::EGG)
	{
		const GLint in_position_loc = attr_position[used_effect_enum];
		const GLint in_color_loc = attr_color[used_effect_enum];

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(ColoredVertex), (void *)0);

		glEnableVertexAttribArray(in_color_loc);
		glVertexAttribPointer(in_color_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(ColoredVertex), (void *)sizeof(vec3));

		if (render_request.used_effect == EFFECT_ASSET_ID::EGG)
		{
			const float height = registry.dripDrops.has(entity) ? registry.heights.get(entity).h : 0.f;
			glUniform1f(glGetUniformLocation(program, "height"), height);
		}

		if (render_request.used_effect == EFFECT_ASSET_ID::PLAYER)
		{
			// Light up?
			assert(u_loc.light_up >= 0);

			// !!! TODO A1: set the light_up shader variable using glUniform1i,
			// similar to the glUniform1f call below. The 1f or 1i specified the type, here a single int.
		}
	}
	else
	{
		assert(false && "Type of render request not supported");
	}

	// Getting uniform locations for glUniform* calls
	GLint color_uloc = u_loc.fcolor;
	vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1.f);
	if (render_request.used_effect == EFFECT_ASSET_ID::TORCH && registry.torches.has(entity))
		color = element_colour(registry.torches.get(entity).element);

	// biome tint
	if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED &&
		render_request.layer < RENDER_LAYER::FLAT_START &&
		!biome_tint_table.empty())
	{
		const vec2 pos = registry.motions.get(entity).position;
		ivec2 tile = ivec2(glm::floor((pos - world_bounds.min) / ground_tile_size));
		tile = glm::clamp(tile, ivec2(0), ivec2(garden_columns - 1, garden_rows - 1));
		color *= biome_tint_table[tile.y * garden_columns + tile.x];
	}
	/* Preview Color Change */
	bool use_preview_tint = false;
	bool action_allowed = false;

	if (registry.previewFeed.has(entity))
	{
		use_preview_tint = true;
		action_allowed = registry.previewFeed.get(entity).can_feed;
	}
	else if (registry.previewPlacement.has(entity))
	{
		use_preview_tint = true;
		action_allowed = registry.previewPlacement.get(entity).can_place;
	}
	else if (registry.previewPickup.has(entity))
	{
		use_preview_tint = true;
		action_allowed = registry.previewPickup.get(entity).can_pick_up;
	}

	if (use_preview_tint)
	{
		color = action_allowed
					? vec3(0.2f, 1.f, 0.2f)	 // Green
					: vec3(1.f, 0.2f, 0.2f); // Red
	}
	else if (registry.breakablePreviews.has(entity))
	{
		color = vec3(1.f, 0.2f, 0.2f);
	}

	if (drawing_outline)
		color = vec3(2.f);
	glUniform3fv(color_uloc, 1, (float *)&color);
	glUniform1i(u_loc.use_preview_tint, use_preview_tint ? 1 : 0);

	// Get number of indices from index buffer, which has elements uint16_t
	// index count per geometry looked up once now
	static GLsizei index_counts[(int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT] = {}; // 0 = unknown
	GLsizei &cached = index_counts[(GLuint)render_request.used_geometry];
	if (cached == 0)
	{
		GLint size = 0;
		glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
		cached = size / sizeof(uint16_t);
	}
	GLsizei num_indices = cached;
	// Setting uniform values to the currently bound program
	glUniformMatrix3fv(u_loc.transform, 1, GL_FALSE, (float *)&transform.mat);
	if (last_projection[used_effect_enum] != projection)
	{
		glUniformMatrix3fv(u_loc.projection, 1, GL_FALSE, (float *)&projection);
		last_projection[used_effect_enum] = projection;
	}
	// Drawing of num_indices/3 triangles specified in the index buffer
	draw_calls_this_frame++;
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
}

void RenderSystem::drawOutline(Entity entity, const RenderRequest &render_request, const mat3 &projection)
{
	const float OUTLINE = 0.9f; //thickness
	const vec2 nudges[8] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7f, 0.7f}, {-0.7f, 0.7f}, {0.7f, -0.7f}, {-0.7f, -0.7f}};
	drawing_outline = true;
	for (vec2 n : nudges)
	{
		Motion nudged = registry.motions.get(entity);
		nudged.position += n * OUTLINE;
		drawTexturedMesh(entity, render_request, nudged, projection);
	}
	drawing_outline = false;
}

// one texel per tile, one channel per biome (r = space, g = crystal, b = underwater, a = fairy),
// blurred a little so the shaders can fade between biomes instead of drawing square edges
void RenderSystem::upload_biome_map()
{
	std::vector<unsigned char> pixels(garden_rows * garden_columns * 4, 0);
	for (int row = 0; row < garden_rows; row++)
		for (int col = 0; col < garden_columns; col++)
			for (int b = 1; b < (int)Biome::COUNT; b++)
			{
				int hits = 0;
				for (int dr = -1; dr <= 1; dr++)
					for (int dc = -1; dc <= 1; dc++)
					{
						const int r = std::clamp(row + dr, 0, garden_rows - 1);
						const int c = std::clamp(col + dc, 0, garden_columns - 1);
						hits += biome_at_tile(r, c) == (Biome)b;
					}
				pixels[(row * garden_columns + col) * 4 + (b - 1)] = (unsigned char)(hits * 255 / 9);
			}

	if (biome_map_texture == 0)
		glGenTextures(1, &biome_map_texture);
	glBindTexture(GL_TEXTURE_2D, biome_map_texture);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, garden_columns, garden_rows, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	biome_tint_table.resize(garden_rows * garden_columns);
	for (int row = 0; row < garden_rows; row++)
		for (int col = 0; col < garden_columns; col++)
		{
			const vec2 centre = world_bounds.min + (vec2(col, row) + 0.5f) * ground_tile_size;
			biome_tint_table[row * garden_columns + col] = biome_ambient_tint(centre);
		}
}

void RenderSystem::bind_biome_map(GLuint program)
{
	// slots 0-4 hold the garden and biome ground textures
	glActiveTexture(GL_TEXTURE5);
	glBindTexture(GL_TEXTURE_2D, biome_map_texture);
	glActiveTexture(GL_TEXTURE0);

	vec3 ground_colours[4];
	vec4 fog_colours[4];
	float fog[4];
	for (int i = 0; i < 4; i++)
	{
		const BiomeDef &d = get_biome_def((Biome)(i + 1));
		ground_colours[i] = d.ground_colour;
		fog_colours[i] = vec4(glm::mix(FOG_WALL_COLOUR, d.ground_colour, 0.5f), biome_fog[i + 1]);
		fog[i] = biome_fog[i + 1];
	}

	vec2 corners[4];
	for (int i = 0; i < 4; i++)
	{
		const ivec2 c = get_biome_def((Biome)(i + 1)).corner;
		corners[i] = vec2(c.x ? world_bounds.max.x : world_bounds.min.x, c.y ? world_bounds.max.y : world_bounds.min.y);
	}
	glUniform2fv(glGetUniformLocation(program, "biome_corner"), 4, (float *)corners);
	vec2 locks[4];
	for (int i = 0; i < 4; i++)
		locks[i] = biome_map().lock_pos[i + 1]; //world spot of each padlock
	glUniform2fv(glGetUniformLocation(program, "biome_lock"), 4, (float *)locks);
	glUniform1f(glGetUniformLocation(program, "biome_reach"), 1.6f * BIOME_RADIUS_TILES * ground_tile_size);
	glUniform1i(glGetUniformLocation(program, "biome_map"), 5);
	glUniform2f(glGetUniformLocation(program, "biome_map_origin"), world_bounds.min.x, world_bounds.min.y);
	glUniform2f(glGetUniformLocation(program, "biome_map_size"), garden_columns * ground_tile_size, garden_rows * ground_tile_size);
	glUniform3fv(glGetUniformLocation(program, "biome_ground_colour"), 4, (float *)ground_colours);
	glUniform1fv(glGetUniformLocation(program, "biome_fog"), 4, fog);
	glUniform4fv(glGetUniformLocation(program, "biome_fog_colour"), 4, (float *)fog_colours);
}

float RenderSystem::text_width(FontId font_id, const std::string &text, float scale) const
{
	const auto font_it = m_fonts.find(font_id);
	if (font_it == m_fonts.end())
		return 0.f;
	float width = 0.f;
	for (char c : text)
	{
		const auto it = font_it->second.characters.find(c);
		if (it != font_it->second.characters.end())
			width += static_cast<float>(it->second.Advance >> 6) * scale;
	}
	return width;
}

// Where a biome's lock is drawn and clicked. If the real lock is off-screen (or under the HUD) it's
// pinned to the edge of the screen in its direction; drawBiomeLocks only shows a pinned lock while the
// player is right next to that biome's fog
void RenderSystem::biome_lock_rect(int biome, vec2 &centre, vec2 &size, bool *pinned) const
{
	float s;
	centre = worldToScreen(biome_map().lock_pos[biome], s);
	const vec2 real_centre = centre;
	size = BIOME_LOCK_SIZE; // always the regular size (it used to grow/shrink with the tilt and zoom)
	(void)s;

	// safe area: leaves room for the cost row under the lock, and stays clear of the clock (top left)
	const float min_x = 110.f, max_x = window_width_px - 110.f;
	const float min_y = 150.f + size.y * 0.5f;				   // below the clock and MENU button
	const float max_y = window_height_px - size.y * 0.5f - 90.f; // room for the cost and warning text
	centre = glm::clamp(centre, vec2(min_x, min_y), vec2(max_x, max_y));

	// ...and clear of the ring in the bottom right (see RING_HUD_CENTER in world_system.cpp)
	const vec2 ring_corner = {window_width_px - 330.f, window_height_px - 330.f};
	if (centre.x > ring_corner.x && centre.y > ring_corner.y)
		centre.x = ring_corner.x;

	if (pinned)
		*pinned = glm::distance(centre, real_centre) > size.x; // moved well away from where the lock really is
}

bool RenderSystem::biome_lock_hit(int biome, vec2 mouse) const
{
	if (biome_lock_anim[biome] != 0.f)
		return false;
	vec2 centre, size;
	bool pinned = false;
	biome_lock_rect(biome, centre, size, &pinned);
	if (pinned && !player_beside_biome(biome))
		return false; // a hidden pinned lock can't be clicked (same rule as drawBiomeLocks)
	return std::abs(mouse.x - centre.x) <= size.x * 0.7f && std::abs(mouse.y - centre.y) <= size.y * 0.6f;
}

// true if any tile within a few tiles of the player's feet belongs to this biome
bool RenderSystem::player_beside_biome(int biome) const
{
	if (registry.players.entities.empty())
		return false;
	const Motion &m = registry.motions.get(registry.players.entities[0]);
	const vec2 feet = m.position + vec2(0.f, std::abs(m.scale.y) * 0.5f);
	const ivec2 tile = ivec2(glm::floor((feet - world_bounds.min) / ground_tile_size));
	const int NEAR_TILES = 3;
	for (int dy = -NEAR_TILES; dy <= NEAR_TILES; dy++)
		for (int dx = -NEAR_TILES; dx <= NEAR_TILES; dx++)
			if (biome_at_tile(tile.y + dy, tile.x + dx) == (Biome)biome)
				return true;
	return false;
}

void RenderSystem::drawBiomeLocks()
{
	const float now = (float)glfwGetTime();
	for (int b = 1; b < (int)Biome::COUNT; b++)
	{
		const float t = biome_lock_anim[b];
		if (t < 0.f)
			continue;

		vec2 centre, size;
		bool pinned = false;
		biome_lock_rect(b, centre, size, &pinned); // pinned to the screen edge if the real lock is off-screen
		// a pinned lock only shows while the player is right next to this biome's fog (and not during
		// crow dialogue or the letter); a lock that's actually on screen always shows, like before
		if (pinned && (!player_beside_biome(b) || !dialogue_text.empty() || evaluation_letter_open))
			continue;

		const float px = size.y / BIOME_LOCK_SIZE.y; // keeps the motion the same size at any zoom
		vec2 offset = {0.f, 0.f};
		vec2 scale = {1.f, 1.f};
		float alpha = 1.f;
		TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::BIOME_LOCK_CLOSED;

		const float error_ms = biome_lock_error_ms[b];
		if (error_ms > 1600.f)
			offset.x += std::sin(error_ms * 0.08f) * 5.f * px * (error_ms - 1600.f) / 400.f;

		if (t == 0.f)
			offset.y += std::sin(now * 2.f) * 3.f * px;
		else if (t < 0.25f)
		{
			// wind up: squash and rattle
			const float squash = glm::smoothstep(0.f, 0.25f, t);
			scale = {1.f + 0.12f * squash, 1.f - 0.1f * squash};
			offset.x += std::sin(t * 120.f) * 3.f * px * squash;
		}
		else
		{
			texture = TEXTURE_ASSET_ID::BIOME_LOCK_OPEN;
			// pop back with an overshoot (ease out back)
			const float p = glm::clamp((t - 0.25f) / 0.25f, 0.f, 1.f) - 1.f;
			const float back = 1.f + 2.70158f * p * p * p + 1.70158f * p * p;
			scale = {glm::mix(1.12f, 1.f, back), glm::mix(0.9f, 1.f, back)};
			// then float up and fade (ease out cubic)
			const float r = glm::clamp((t - 0.5f) / 0.5f, 0.f, 1.f);
			const float rise = 1.f - (1.f - r) * (1.f - r) * (1.f - r);
			offset.y -= 50.f * px * rise;
			scale *= 1.f + 0.3f * rise;
			alpha = 1.f - rise;
		}

		const vec2 draw_size = size * scale;
		drawUIImage(centre + offset - draw_size * 0.5f, draw_size, texture, {0.f, 0.f}, {1.f, 1.f}, glm::vec4(1.f, 1.f, 1.f, alpha));

		if (t > 0.f)
			continue;

		// cost under the lock: the seed bag you need, then how many (e.g. [yellow bag] 50)
		const BiomeUnlockCost cost = get_biome_unlock_cost((Biome)b);
		const std::string amount = std::to_string(cost.amount);
		const float text_scale = 0.45f; // a little bigger than before so it's easier to read
		const float text_y = window_height_px - (centre.y + size.y * 0.5f + 24.f);

		// seed bag icon for the seed this lock wants
		TEXTURE_ASSET_ID seed_icon = TEXTURE_ASSET_ID::SEED_BAG_BLUE;
		if (cost.seed == ItemType::SEED_2)
			seed_icon = TEXTURE_ASSET_ID::SEED_BAG_RED;
		else if (cost.seed == ItemType::SEED_3)
			seed_icon = TEXTURE_ASSET_ID::SEED_BAG_YELLOW;
		else if (cost.seed == ItemType::SEED_4)
			seed_icon = TEXTURE_ASSET_ID::SEED_BAG_WHITE;

		
		const vec2 icon_size = vec2(26.f, 30.f);
		const float gap = 6.f;
		const float amount_w = text_width(FontId::PressStart2PRegular, amount, text_scale);
		const float row_x = centre.x + offset.x - (icon_size.x + gap + amount_w) * 0.5f;
		const float icon_top = (window_height_px - text_y) - icon_size.y + 4.f;
		drawUIImage({row_x, icon_top}, icon_size, seed_icon, {0.f, 0.f}, {1.f, 1.f});

		const float amount_x = row_x + icon_size.x + gap;
		renderText(FontId::PressStart2PRegular, amount, amount_x + 2.f, text_y - 2.f, text_scale, glm::vec3(0.f));
		renderText(FontId::PressStart2PRegular, amount, amount_x, text_y, text_scale, cost.colour);

		if (error_ms > 0.f)
		{
			const std::string error = "Don't have enough seeds";
			const float error_scale = 0.32f;
			const float error_w = text_width(FontId::PressStart2PRegular, error, error_scale);
			// keep the whole message on screen even when the lock is pinned near an edge
			const float error_x = glm::clamp(centre.x - error_w * 0.5f, 10.f, window_width_px - error_w - 10.f);
			renderText(FontId::PressStart2PRegular, error, error_x + 2.f, text_y - 30.f, error_scale, glm::vec3(0.f));
			renderText(FontId::PressStart2PRegular, error, error_x, text_y - 28.f, error_scale, glm::vec3(1.f, 0.2f, 0.2f));
		}
	}
}

void RenderSystem::GrassInstancedDraw(const mat3 &projection)
{
	static std::vector<GrassInstance> g_instances;
	g_instances.clear();
	for (size_t i = 0; i < registry.grassTiles.entities.size(); ++i)
	{
		Entity entity = registry.grassTiles.entities[i];
		GrassTile &tile = registry.grassTiles.components[i];
		Element display_element = tile.element;
		float tint_opacity = 0.7f;
		tint_opacity *= 0.3f + 0.7f * clamp(tile.charge / TILE_CHARGE_MAX, 0.f, 1.f);
		tint_opacity *= element_tint;
		if (!registry.previewThrowing.entities.empty() && registry.previewThrowing.has(entity))
		{
			display_element = registry.previewThrowing.get(entity).element;
			tint_opacity = 0.35f;
		}
		vec3 element_colour = ::element_colour(display_element);
		switch (display_element)
		{
		case Element::NEUTRAL:
			tint_opacity = 0.f;
			break;
		}

		if (dream_ground > 0.f && !tile.plantable && display_element == Element::NEUTRAL)
		{
			element_colour = {0.85f, 0.85f, 0.9f};
			tint_opacity = 0.75f * dream_ground;
		}

		const vec2 pos = world_bounds.min + (vec2(tile.column, tile.row) + 0.5f) * ground_tile_size;
		GrassInstance g = {pos, element_colour, tint_opacity};
		g_instances.push_back(g);
	}
	glUseProgram(effects[(int)EFFECT_ASSET_ID::GRASS]);
	glActiveTexture(GL_TEXTURE0);
	// glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::GRASS]);
	glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::GROUND_GRASS]);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::GROUND_SPACE]);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::GROUND_CRYSTAL]);
	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::GROUND_UNDERWATER]);
	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_2D, texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::GROUND_FAIRY]);
	glActiveTexture(GL_TEXTURE0);

	const UniformLocs &u = uniform_locs[(int)EFFECT_ASSET_ID::GRASS];
	glUniformMatrix3fv(u.projection, 1, GL_FALSE, (float *)&projection);
	glUniform1f(u.persp, PERSPECTIVE);
	glUniform1f(m_grass_tile_size_loc, ground_tile_size);
	glUniform1f(m_grass_grid_alpha_loc, grid_alpha);
	glUniform2f(m_grass_grid_centre_loc, grid_centre.x, grid_centre.y);
	glUniform1f(m_grass_grid_radius_loc, grid_radius);
	bind_biome_map(effects[(int)EFFECT_ASSET_ID::GRASS]);

	glBindBuffer(GL_ARRAY_BUFFER, m_grass_instance_vbo);
	glBufferSubData(GL_ARRAY_BUFFER, 0, g_instances.size() * sizeof(GrassInstance), g_instances.data());

	// TODO 4: ONE call that draws the 6-index quad 3 times
	glBindVertexArray(m_grass_vao);
	glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, (GLsizei)g_instances.size());
	draw_calls_this_frame++;
	glBindVertexArray(default_vao);
}

// Weather particles: rain drops, then wind streaks. Both are plain colored rectangles,
// so they share the rain shader and instance buffer and only differ in color.
void RenderSystem::RainInstancedDraw(const mat3 &projection)
{
	ParticleInstancedDraw(projection, registry.rainDrops.entities, vec3(0.6f, 0.75f, 1.f));		// light blue
	ParticleInstancedDraw(projection, registry.windStreaks.entities, vec3(0.78f, 0.78f, 0.8f)); // light grey
	ParticleInstancedDraw(projection, registry.snowflakes.entities, vec3(1.f, 1.f, 1.f));		// white
}

void RenderSystem::ParticleInstancedDraw(const mat3 &projection, const std::vector<Entity> &entities, vec3 color)
{
	static std::vector<RainInstance> r_instances;
	r_instances.clear();
	r_instances.reserve(entities.size());
	for (Entity entity : entities)
	{
		Motion &m = registry.motions.get(entity);
		RainInstance r = {m.position, m.scale};
		r_instances.push_back(r);
	}
	if (r_instances.empty())
		return;

	// the instance buffer only holds MAX_RAIN_DROPS; writing past it is a GL error
	const size_t count = std::min(r_instances.size(), MAX_RAIN_DROPS);

	glUseProgram(m_rain_program);

	glUniformMatrix3fv(m_rain_projection_loc, 1, GL_FALSE, (float *)&projection);
	glUniform3f(m_rain_fcolor_loc, color.r, color.g, color.b);

	glBindBuffer(GL_ARRAY_BUFFER, m_rain_instance_vbo);
	glBufferSubData(GL_ARRAY_BUFFER, 0, count * sizeof(RainInstance), r_instances.data());

	glBindVertexArray(m_rain_vao);
	glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, (GLsizei)count);
	draw_calls_this_frame++;
	glBindVertexArray(default_vao);
}

// draw the intermediate texture to the screen, with some distortion to simulate
// water
void RenderSystem::drawToScreen()
{
	// Setting shaders
	// get the water texture, sprite mesh, and program
	glUseProgram(effects[(GLuint)EFFECT_ASSET_ID::WATER]);
	// Clearing backbuffer
	int w, h;
	glfwGetFramebufferSize(window, &w, &h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, w, h);
	glDepthRange(0, 10);
	glClearColor(0.f, 0.f, 0.f, 1.0);
	glClearDepth(1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	const UIRect fit = getGameFitRect(vec2(w, h)); // w, h are framebuffer pixels, so this works on retina too
	glViewport((int)fit.position.x, (int)fit.position.y, (int)fit.size.x, (int)fit.size.y);
	// Enabling alpha channel for textures
	glDisable(GL_BLEND);
	// glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST);

	// Draw the screen texture on the quad geometry
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]);
	glBindBuffer(
		GL_ELEMENT_ARRAY_BUFFER,
		index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]); // Note, GL_ELEMENT_ARRAY_BUFFER associates
																	 // indices to the bound GL_ARRAY_BUFFER
	const GLuint water_program = effects[(GLuint)EFFECT_ASSET_ID::WATER];
	const UniformLocs &u = uniform_locs[(int)EFFECT_ASSET_ID::WATER];

	// Set clock
	glUniform1f(u.time, (float)(glfwGetTime() * 10.0f));

	// brighten and darken at 25% of the day start and end; fully dark at night;
	night_darkness = 1.f;
	if (!is_night)
		night_darkness = glm::smoothstep(0.75f, 1.f, day_time);       // bright, then darkens at the end
	else
		night_darkness = 1.f - glm::smoothstep(0.75f, 1.f, day_time);// dark, then brightens at the end

	glUniform1f(u.night_darkness, night_darkness);
	// Set the vertex position and vertex texture coordinates (both stored in the
	// same VBO)
	GLint in_position_loc = glGetAttribLocation(water_program, "in_position");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void *)0);

	glUniform4f(u.fade, fade_color.r, fade_color.g, fade_color.b, fade_alpha);

	glUniformMatrix3fv(u.inverse_projection, 1, GL_FALSE, (float *)&inverse_projection);
	glUniform1f(u.persp, PERSPECTIVE);
	glUniform2f(u.fog_centre, fog_centre.x, fog_centre.y);
	glUniform1f(u.fog_radius, fog_radius);
	glUniform3f(u.fog_wall_colour, fog_wall_colour.r, fog_wall_colour.g, fog_wall_colour.b);
	glUniform1f(u.fog_amount, fog_amount);
	glUniform2f(glGetUniformLocation(water_program, "world_min"), world_bounds.min.x, world_bounds.min.y);
	glUniform2f(glGetUniformLocation(water_program, "world_max"), world_bounds.max.x, world_bounds.max.y);
	glUniform1f(u.heat_amount, heat_amount);
	glUniform2f(glGetUniformLocation(water_program, "world_min"), world_bounds.min.x, world_bounds.min.y);
	glUniform2f(glGetUniformLocation(water_program, "world_max"), world_bounds.max.x, world_bounds.max.y);

	bind_biome_map(water_program);

	// Bind our texture in Texture Unit 0
	glActiveTexture(GL_TEXTURE0);

	glBindTexture(GL_TEXTURE_2D, off_screen_render_buffer_color);
	// Draw
	glDrawElements(
		GL_TRIANGLES, 3, GL_UNSIGNED_SHORT,
		nullptr); // one triangle = 3 vertices; nullptr indicates that there is
				  // no offset from the bound index buffer
	draw_calls_this_frame++;
}

// Render our game world
// http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-14-render-to-texture/
static float compare_y(Entity e)
{
	if (registry.previewDots.has(e))
		return registry.previewDots.get(e).ground_y;

	if (registry.sortFollows.has(e))
	{
		const SortFollow &s = registry.sortFollows.get(e);
		const Motion &m = registry.motions.get(s.target);
		return m.position.y + m.scale.y * 0.45f + s.bias; // 0.45 matches TILT now
	}
	const Motion &m = registry.motions.get(e);
	float y = m.position.y + m.sprite_offset.y + m.scale.y * 0.45f; // sort by where the sprite is drawn
	if (registry.flowers.has(e))									// take into account flower shift
		y -= registry.flowers.get(e).sprite_offset_y;
	return y;
}

void RenderSystem::drawShadow(const mat3 &projection)
{
	// night time
	vec2 day_light_pos = world_bounds.max + vec2(300.f, 500.f);
	float shadow_length = 1.f;
	float intensity = 1.f; // 1 = full, 0 = none
	if (is_night)
	{
		intensity = 0.3f;
	}

	vec2 world_center = world_bounds.max / 2.f;
	vec2 sunrise_pos = world_center + vec2(20000.f, 8000.f);
	vec2 sunset_pos = world_center + vec2(-20000.f, 8000.f);

	day_light_pos = glm::mix(sunrise_pos, sunset_pos, day_time);

	float low_sun = glm::abs(day_time - 0.5f) * 2.f;  // 1 - 0 - 1
	shadow_length = 0.7f + 0.6f * low_sun * low_sun; // shadow length change according to time

	// fade in after sunrise and out before sunset
	float shadow_alpha = intensity * 0.4f * (is_night ? 1.f : 1.f - glm::smoothstep(0.75f, 1.f, day_time));

	// these are the same for every shadow this frame, so they stay uniforms
	glUseProgram(m_shadow_program);
	glUniform1f(glGetUniformLocation(m_shadow_program, "shadow_alpha"), shadow_alpha);
	glUniform1f(glGetUniformLocation(m_shadow_program, "shadow_length"), shadow_length);
	glUniform2f(glGetUniformLocation(m_shadow_program, "light_position"), day_light_pos.x, day_light_pos.y);
	glUniform2f(glGetUniformLocation(m_shadow_program, "world_min"), world_bounds.min.x, world_bounds.min.y);
	glUniform2f(glGetUniformLocation(m_shadow_program, "world_max"), world_bounds.max.x, world_bounds.max.y);
	glUniformMatrix3fv(glGetUniformLocation(m_shadow_program, "projection"), 1, GL_FALSE, (float *)&projection);
	glUniform1f(glGetUniformLocation(m_shadow_program, "persp"), PERSPECTIVE);

	// one list of shadows per texture: every shadow that shares a texture is drawn in ONE call
	static std::array<std::vector<ShadowInstance>, texture_count> buckets;
	for (auto &bucket : buckets)
		bucket.clear();

	auto &requests = registry.renderRequests;
	for (size_t i = 0; i < requests.entities.size(); ++i)
	{
		const RenderRequest &request = requests.components[i]; // straight from the array, no lookup

		// grass tiles (GRASS effect), UI and flat ground layers leave here before any lookup
		if (request.used_effect != EFFECT_ASSET_ID::TEXTURED ||
			request.layer >= RENDER_LAYER::FLAT_START ||
			request.layer == RENDER_LAYER::GROUND)
			continue;
		if ((int)request.used_texture >= (int)texture_count)
			continue;

		Entity entity = requests.entities[i];
		if (!registry.motions.has(entity))
			continue;

		if (registry.previewPlacement.has(entity))
			continue;

		if (registry.potions.has(entity) && !registry.potions.get(entity).is_visible)
			continue;

		if (registry.flowers.has(entity) && registry.flowers.get(entity).stage == GrowthStage::SPROUT)
			continue; // no shadow for sprouts

		Motion &motion = registry.motions.get(entity);
		vec2 distance = glm::abs(motion.position - camera_position); // exclude drawing shadow for objects far outside the screen
		vec2 scale = glm::abs(motion.scale);

		const vec2 half_view = vec2(window_width_px, window_height_px) / (2.f * effectiveZoom());
		if (distance.x > half_view.x + scale.x + scale.y || distance.y > half_view.y + scale.y * 2.f)
			continue;

		Motion shadow_motion = motion;
		float lift = registry.heights.has(entity) ? registry.heights.get(entity).h : 0.f;
		carried_ground_fix(entity, shadow_motion.position, lift);
		if (registry.fences.has(entity))
			shadow_motion.position.y -= glm::abs(motion.scale.y) * 1 / 4;

		// the same centre drawTexturedMesh used for a shadow (flowers sit up by sprite_offset_y)
		vec2 centre = shadow_motion.position + shadow_motion.sprite_offset;
		if (!registry.heights.has(entity) && !registry.sortFollows.has(entity) && registry.flowers.has(entity))
			centre.y -= registry.flowers.get(entity).sprite_offset_y;

		ShadowInstance s;
		s.position = centre;
		s.scale = shadow_motion.scale;
		s.angle = shadow_motion.angle;
		s.lift = lift;
		s.alpha = registry.fades.has(entity) ? registry.fades.get(entity).alpha : 1.f;
		vec2 uv_scale, uv_offset;
		sprite_uv(entity, uv_scale, uv_offset);
		s.uv = vec4(uv_scale, uv_offset);

		buckets[(int)request.used_texture].push_back(s);
	}

	glEnable(GL_DEPTH_TEST); // so shadows dont overlap
	glDepthFunc(GL_LESS);
	glDepthMask(GL_TRUE);

	glBindVertexArray(m_shadow_vao);
	glActiveTexture(GL_TEXTURE0);
	for (int t = 0; t < (int)texture_count; t++)
	{
		const std::vector<ShadowInstance> &bucket = buckets[t];
		if (bucket.empty())
			continue;

		// the instance buffer only holds MAX_SHADOWS; writing past it is a GL error
		const size_t count = std::min(bucket.size(), MAX_SHADOWS);

		glBindTexture(GL_TEXTURE_2D, texture_gl_handles[t]);
		glBindBuffer(GL_ARRAY_BUFFER, m_shadow_instance_vbo);
		glBufferSubData(GL_ARRAY_BUFFER, 0, count * sizeof(ShadowInstance), bucket.data());

		glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, (GLsizei)count);
		draw_calls_this_frame++;
	}
	glBindVertexArray(default_vao);

	glDisable(GL_DEPTH_TEST); // stops everything from breaking (looked so crazy)
}

void RenderSystem::draw()
{
	draw_calls_this_frame = 0;
	// Getting size of window
	int w, h;
	glfwGetFramebufferSize(window, &w, &h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays
	if (w == 0 || h == 0)
		return;
	if (home_open)
	{
		// Home and its overlays do not require a world or player
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, w, h);
		glDepthMask(GL_TRUE);
		glClearColor(0.f, 0.f, 0.f, 1.f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		drawUI();
		world_calls_this_frame = 0;
		world_calls_display = 0;
		total_calls_display = draw_calls_this_frame;
		glfwSwapBuffers(window);
#ifndef NDEBUG
		gl_has_errors(); // glGetError makes the CPU wait for the GPU, so only check while debugging
#endif
		return;
	}

	// First render to the custom framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
	// Clearing backbuffer
	glViewport(0, 0, window_width_px, window_height_px); // matches the window-size texture from initScreenTexture
	glDepthRange(0.00001, 10);
	// clear to fully transparent: anything the world draws is opaque, so pixels still transparent afterwards
	// are past the map's edge, and drawToScreen fills them with water / fog (see water.fs.glsl)
	glClearColor(0.f, 0.f, 0.f, 0.f);
	glClearDepth(10.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_BLEND);
	// colour blends as usual; alpha only adds up, so a shadow drawn on the ground keeps it fully opaque
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST); // native OpenGL does not work with a depth buffer
							  // and alpha blending, one would have to sort
							  // sprites back to front
	mat3 projection_2D = createProjectionMatrix();
	inverse_projection = glm::inverse(projection_2D);

	const mat3 projection_ui = {
		{2.f / window_width_px, 0.f, 0.f},
		{0.f, -2.f / window_height_px, 0.f},
		{-1.f, 1.f, 1.f}};

	for (EFFECT_ASSET_ID id : {EFFECT_ASSET_ID::TEXTURED, EFFECT_ASSET_ID::GRASS}) // fog
	{
		glUseProgram(effects[(int)id]);
		glUniform1f(uniform_locs[(int)id].fog_amount, fog_amount);
		glUniform3f(uniform_locs[(int)id].OVERHEAD_COLOUR, overhead_colour.r, overhead_colour.g, overhead_colour.b);
		glUniform1f(uniform_locs[(int)id].OVERHEAD_STRENGTH, overhead_strength);
	}

	vec2 half_screen_size = vec2(window_width_px, window_height_px) / (2.f * effectiveZoom()); // what the camera actually sees in world units

	auto y_sorted_layer = [](int layer)
	{
		return layer == static_cast<int>(RENDER_LAYER::WORLD) ||
			   layer == static_cast<int>(RENDER_LAYER::GROUND) ||
			   layer == static_cast<int>(RENDER_LAYER::LIGHT);
	};

	struct DrawData
	{
		float y;
		unsigned int id;
		size_t index;
	};

	static std::vector<DrawData> entities_by_layer[(int)RENDER_LAYER::COUNT];
	for (auto &v : entities_by_layer)
		v.clear();

	auto &requests = registry.renderRequests;
	for (size_t i = 0; i < requests.entities.size(); ++i)
	{
		int layer = static_cast<int>(requests.components[i].layer);
		if (layer == (int)RENDER_LAYER::GRASS || layer == (int)RENDER_LAYER::RAIN)
			continue; // handled by the instanced rendering now
		Entity entity = requests.entities[i];
		if (!registry.motions.has(entity))
			continue;
		Motion &motion = registry.motions.get(entity);

		if (layer < static_cast<int>(RENDER_LAYER::HUD))
		{
			vec2 draw_position = motion.position + motion.sprite_offset;
			if (registry.flowers.has(entity))
			{
				draw_position.y -= registry.flowers.get(entity).sprite_offset_y;
			}
			if (registry.heights.has(entity))
				draw_position.y -= registry.heights.get(entity).h; 
			vec2 distance = glm::abs(draw_position - camera_position);
			vec2 half_size = glm::abs(motion.scale) / 2.f;
			if (distance.x > half_screen_size.x + half_size.x || distance.y > half_screen_size.y + half_size.y)
			{
				continue;
			}
		}
		if (registry.potions.has(entity))
		{
			if (!registry.potions.get(entity).is_visible)
				continue;
		}
		float y = y_sorted_layer(layer) ? compare_y(entity) : 0.f;
		entities_by_layer[layer].push_back({y, (unsigned int)entity, i});
	}

	auto &hud_entities = entities_by_layer[(int)RENDER_LAYER::HUD];
	std::stable_partition(hud_entities.begin(), hud_entities.end(), [&requests](const DrawData &d)
						  { return registry.ringDots.has(requests.entities[d.index]); });

	for (int layer = 0; layer < static_cast<int>(RENDER_LAYER::OVERLAY); ++layer)
	{
		if (layer == static_cast<int>(RENDER_LAYER::LIGHT))
			continue;
		// Render shadow before rendering objects
		if (layer == static_cast<int>(RENDER_LAYER::WORLD))
		{
			drawShadow(projection_2D); // use the same projection to shadow
		}
		auto &layer_entities = entities_by_layer[layer];
		if (y_sorted_layer(layer))
		{
			std::sort(layer_entities.begin(), layer_entities.end(),
					  [](const DrawData &a, const DrawData &b)
					  { return a.y != b.y ? a.y < b.y : a.id < b.id; });
		}
		for (const DrawData &data : layer_entities)
		{
			Entity entity = requests.entities[data.index];
			//if (registry.flowers.has(entity) && ((registry.flowers.get(entity).stage == GrowthStage::SPROUT) ||(registry.flowers.get(entity).stage == GrowthStage::BUD))) //outline for sprouts
			//	drawOutline(entity, requests.components[data.index], projection_2D); TESTED OUTLINE BUT IDK IF IMPACTS PERF
			drawTexturedMesh(entity, requests.components[data.index], registry.motions.get(entity), projection_2D);
		}
		if (layer == static_cast<int>(RENDER_LAYER::RAIN))
			RainInstancedDraw(projection_2D);

		if (layer == static_cast<int>(RENDER_LAYER::GRASS))
			GrassInstancedDraw(projection_2D);
	}

	// Truely render to the screen
	world_calls_this_frame = draw_calls_this_frame;
	drawToScreen();

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // drawToScreen turned blending off
	glDisable(GL_DEPTH_TEST);

	drawBiomeLocks(); // after the fog so the locks sit on top of it

	for (const DrawData &data : entities_by_layer[(int)RENDER_LAYER::LIGHT])
	{
		Entity entity = requests.entities[data.index];
		drawTexturedMesh(entity, requests.components[data.index],
						 registry.motions.get(entity), projection_2D);
	}

	for (int layer = static_cast<int>(RENDER_LAYER::OVERLAY);
		 layer < static_cast<int>(RENDER_LAYER::COUNT); ++layer)
	{
		for (const DrawData &data : entities_by_layer[layer])
		{
			Entity entity = requests.entities[data.index];
			const RenderRequest &request = requests.components[data.index];
			const bool is_crafting_panel =
				layer == static_cast<int>(RENDER_LAYER::MENU_BG) &&
				request.used_texture == TEXTURE_ASSET_ID::UI_PANEL_PLAIN;
			const bool is_crafting_button =
				layer == static_cast<int>(RENDER_LAYER::UI) &&
				registry.craftingButtons.has(entity) &&
				(request.used_texture == TEXTURE_ASSET_ID::UI_BTN_GREEN ||
				 request.used_texture == TEXTURE_ASSET_ID::UI_BTN_RED);
			const bool is_crafting_scrollbar =
				layer == static_cast<int>(RENDER_LAYER::UI) &&
				registry.craftingMenus.has(entity) &&
				(request.used_texture == TEXTURE_ASSET_ID::UI_BTN_WOOD ||
				 request.used_texture == TEXTURE_ASSET_ID::UI_BTN_PAPER);
			if (is_crafting_panel || is_crafting_button || is_crafting_scrollbar)
			{
				const Motion &motion = registry.motions.get(entity);
				const glm::vec2 size = glm::abs(motion.scale);
				const glm::vec2 position =
					glm::vec2(window_width_px, window_height_px) * 0.5f +
					(motion.position - camera_position) - size * 0.5f;
				const NineSliceBorder source_border = is_crafting_panel
														  ? NineSliceBorder{56.f, 56.f, 56.f, 56.f}
														  : NineSliceBorder{24.f, 24.f, 24.f, 32.f};
				const NineSliceBorder display_border = is_crafting_panel
														   ? NineSliceBorder{28.f * MENU_SCALE, 28.f * MENU_SCALE, 28.f * MENU_SCALE, 28.f * MENU_SCALE}
														   : NineSliceBorder{16.f * MENU_SCALE, 16.f * MENU_SCALE, 16.f * MENU_SCALE, 20.f * MENU_SCALE};
				if (is_crafting_button)
				{
					drawUIButton(
						position,
						size,
						"Craft",
						0.25f,
						glm::vec3(1.f, 0.9f, 0.9f),
						FontId::PressStart2PRegular,
						request.used_texture,
						source_border,
						display_border);
				}
				else
				{
					drawNineSliceUI(position, size, request.used_texture, source_border, display_border);
				}
				continue;
			}
			// ring HUD panel and cells: nine-slice like the inventory, so the borders don't stretch
			if (layer == static_cast<int>(RENDER_LAYER::HUD) && registry.ringDots.has(entity) &&
				request.used_texture != TEXTURE_ASSET_ID::TEXTURE_COUNT)
			{
				const glm::vec2 size = glm::abs(registry.motions.get(entity).scale);
				const glm::vec2 position = registry.motions.get(entity).position - size * 0.5f; // HUD is already screen pixels
				if (request.used_texture == TEXTURE_ASSET_ID::UI_PANEL_PLAIN)
					drawNineSliceUI(position, size, request.used_texture,
									NineSliceBorder{56.f, 56.f, 56.f, 56.f}, NineSliceBorder{28.f, 28.f, 28.f, 28.f});
				else
					drawNineSliceUI(position, size, request.used_texture,
									NineSliceBorder{24.f, 24.f, 24.f, 32.f}, NineSliceBorder{14.f, 14.f, 14.f, 18.f}, ring_hud_tint);
				continue;
			}
			const bool screen_layer = layer == static_cast<int>(RENDER_LAYER::HUD) ||
									  layer == static_cast<int>(RENDER_LAYER::TUTORIAL_PANEL) ||
									  layer == static_cast<int>(RENDER_LAYER::TUTORIAL_BUTTON);
			drawTexturedMesh(entity, requests.components[data.index], registry.motions.get(entity), screen_layer ? projection_ui : projection_2D);
		}
	}

	drawCountLabels();

	// FPS
	fps_frame_count++;
	double now = glfwGetTime();
	if (now - fps_last_time >= 0.5)
	{
		fps_display = (int)(fps_frame_count / (now - fps_last_time) + 0.5); // avg frames in this half of a second
		fps_frame_count = 0;												// reset
		fps_last_time = now;												// moves frame
	}

	vec3 w_color = vec3(1.);
	std::string w_msg = ""; // sunny and wind: no bonus
	if (current_weather == "RAIN")
	{
		w_color = vec3(0.216, 0.424, 0.871);
		w_msg = " (blue seed x2)";
	}
	else if (current_weather == "THUNDERSTORM")
	{
		w_color = vec3(0.890, 0.812, 0.373);
		w_msg = " (yellow seed x2)";
	}
	else if (current_weather == "SNOWSTORM")
	{
		w_msg = " (white seed x2)";
	}
	else if (current_weather == "HEATWAVE")
	{
		w_color = vec3(0.871, 0.271, 0.216);
		w_msg = " (red seed x2)";
	}

	if (show_fps)
	{
		renderText(FontId::PressStart2PRegular, "FPS: " + std::to_string(fps_display), 30.f, window_height_px - 170.f, 0.4f, glm::vec3(1.f, 1.f, 0.f)); // format is (string,x pos, y pos, size, color)
		renderText(FontId::PressStart2PRegular, "[drawCalls] world: " + std::to_string((int)world_calls_display) + " | total(world+UI):" + std::to_string((int)total_calls_display), 245.f, window_height_px - 35.f, 0.4f, glm::vec3(1.f, 1.f, 0.f));

		/* debug: time of the day, for checking the day/night cycle */
		renderText(FontId::PressStart2PRegular, std::string(is_night ? "NIGHT" : "DAY") + " time: " + std::to_string(day_time).substr(0, 4) + " darkness: " + std::to_string(night_darkness).substr(0, 4), 245.f, window_height_px - 57.f, 0.25f,
				   glm::vec3(1.f, 1.f, 0.f));

		renderText(FontId::PressStart2PRegular, ((is_night) ? "NIGHT " : "DAY ") + std::to_string(current_day) + " - WEATHER: ", 245.f, window_height_px - 85.f, 0.4f, vec3(1.f, 1.f, 1.f));
		renderText(FontId::PressStart2PRegular, current_weather + w_msg, 345.f + 200.f, window_height_px - 85.f, 0.4f, w_color);
	}
	// fonts text test
	// renderText("TEST AHH THIS IS TEXT IN THE SCREEEEN maybe? :0", 50.f, window_height_px - 50.f, 1.f, glm::vec3(1.f, 1.f, 1.f));
	//  flicker-free display with a double buffer

	const bool crafting_menu_visible = crafting_open;

	if (letterbox > 0.f)
	{
		const float bar_h = 70.f * glm::smoothstep(0.f, 1.f, letterbox);
		const glm::vec4 black(0.f, 0.f, 0.f, 1.f);
		drawUIRect({0.f, 0.f}, {window_width_px, bar_h}, black);					  // top
		drawUIRect({0.f, window_height_px - bar_h}, {window_width_px, bar_h}, black); // bottom
	}

	if (show_tutorial_skip)
	{
		const UIRect skip = getTutorialSkipRect();
		drawNineSliceUI(skip.position, skip.size, TEXTURE_ASSET_ID::UI_BTN_PAPER,
						NineSliceBorder{24.f, 24.f, 24.f, 32.f}, NineSliceBorder{12.f, 12.f, 12.f, 16.f},
						glm::vec4(0.7f, 0.7f, 0.7f, 0.85f));

		const std::string label = "Skip Tutorial";
		const float scale = 0.2f;
		const vec2 centre = skip.position + skip.size * 0.5f;
		const float x = centre.x - text_width(FontId::PressStart2PRegular, label, scale) * 0.5f;
		const float y = window_height_px - (centre.y + 21.f * scale); 
		renderText(FontId::PressStart2PRegular, label, x, y, scale, glm::vec3(0.45f, 0.42f, 0.4f)); 
	}

	drawCrowDialogue();

	// countdown top right like fps counter
	/*if (show_game_hud)
	{
		// renderText(FontId::PressStart2PRegular, timer_text, window_width_px - 250.f, window_height_px - 55.f, 0.4f, glm::vec3(1.f, 1.f, 1.f));
		if (!crafting_menu_visible && dialogue_text.empty())
		{
			renderText(FontId::PressStart2PRegular, "Materials: ", 24.f, 108.f, 0.4f, glm::vec3(1.f, 1.f, 1.f));
			renderText(FontId::PressStart2PRegular, "Stone: " + std::to_string(material_counts[0]), 24.f, 80.f, 0.4f, glm::vec3(1.f, 1.f, 1.f));
			renderText(FontId::PressStart2PRegular, "Mushroom: " + std::to_string(material_counts[1]), 24.f, 52.f, 0.4f, glm::vec3(1.f, 1.f, 1.f));
			renderText(FontId::PressStart2PRegular, "Wood: " + std::to_string(material_counts[2]), 24.f, 24.f, 0.4f, glm::vec3(1.f, 1.f, 1.f));
		}
	}*/
	if (debugging.in_debug_mode || (prompts_visible && !crafting_menu_visible && dialogue_text.empty()))
	{
		drawButtonPrompts();
	}
	if (!crafting_menu_visible && dialogue_text.empty())
		drawEdgeWarning();

	/*if (crafting_menu_visible)
	{
		for (int i = 0; i < 7; ++i)
		{
			const int count = i < 4 ? crafting_seed_counts[i] : material_counts[i - 4];
			const float row_offset = -3.f * 48.f + i * 48.f;
			const float baseline_y = window_height_px / 2.f - row_offset - 5.f;
			renderText(FontId::PressStart2PRegular, std::to_string(count),
					   window_width_px / 2.f - 460.f, baseline_y, 0.4f, glm::vec3(0.25f, 0.2f, 0.15f));
		}

		const float box_top = window_height_px - 72.f;
		const float box_height = 56.f;
		drawNineSliceUI(
			glm::vec2(80.f, box_top),
			glm::vec2(window_width_px - 160.f, box_height),
			TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
			NineSliceBorder{56.f, 56.f, 56.f, 56.f},
			NineSliceBorder{14.f, 14.f, 14.f, 14.f});
		renderText(
			FontId::PixelifyRegular,
			crafting_hover_description,
			100.f,
			window_height_px - (box_top + box_height / 2.f) - 5.f,
			0.4f,
			glm::vec3(0.25f, 0.2f, 0.15f));
	}*/

	// // result screen txt
	// float line_y = 600.f;
	// for (const std::string &line : results_lines)
	// {
	// 	renderText(FontId::PixelifyRegular, line, 140.f, line_y, 0.6f, glm::vec3(0.1f, 0.1f, 0.1f));
	// 	line_y -= 60.f;
	// }
	// if (!results_lines.empty())
	// 	renderText(FontId::PixelifyRegular, "Continue :)", 595.f, 153.f, 0.6f, glm::vec3(0.f, 0.f, 0.f));

	/* UI Screen */
	drawUI();
	world_calls_display = world_calls_this_frame;
	total_calls_display = draw_calls_this_frame;
	drawGuidePointer();
	glfwSwapBuffers(window);
#ifndef NDEBUG
	gl_has_errors(); // only in Debug builds, see above
#endif
}

mat3 RenderSystem::createProjectionMatrix()
{
	const float zoom = effectiveZoom();

	// cam takeouver :3
	if (camera_override)
		camera_focus = camera_override_focus;
	else if (registry.players.entities.size() > 0)
		camera_focus = registry.motions.get(registry.players.entities[0]).position;

	camera_position = camera_focus;
	camera_position.y -= (window_height_px * 0.25f * PERSPECTIVE / (1.f + 0.5f * PERSPECTIVE)) / zoom; // fixed perspective making player look higher up

	const vec2 half_screen = vec2(window_width_px, window_height_px) / 2.f;
	const vec2 camera_inset = vec2(410.f, half_screen.y) / zoom;
	const vec2 camera_min = world_bounds.min + camera_inset - vec2(0.f, 50.f / zoom);
	const vec2 camera_max = world_bounds.max - camera_inset;
	camera_position = clamp(camera_position, camera_min, camera_max);
	if (camera_shake > 0.f) // screen shakke
		camera_position += vec2(rand() % 2001 - 1000, rand() % 2001 - 1000) / 1000.f * camera_shake / zoom;

	float left = camera_position.x - window_width_px / (2.f * zoom);
	float right = camera_position.x + window_width_px / (2.f * zoom);
	float top = camera_position.y - window_height_px / (2.f * zoom);
	float bottom = camera_position.y + window_height_px / (2.f * zoom);

	float sx = 2.f / (right - left);
	float sy = 2.f / (top - bottom);
	float tx = -(right + left) / (right - left);
	float ty = -(top + bottom) / (top - bottom);
	return {{sx, 0.f, 0.f}, {0.f, sy, 0.f}, {tx, ty, 1.f}};
}

// switch from screen coordinates to world coordinates, where the camera is centered on the player
vec2 RenderSystem::screenToWorld(vec2 s) const
{
	float k = PERSPECTIVE;
	float dp = 1.f - s.y / window_height_px; // warped height, 0 bottom, 1 top
	float d = dp / (1.f + k - k * dp);		 // original height
	float w = 1.f + k * d;
	float clip_x = (s.x / window_width_px) * 2.f - 1.f;
	s.x = (clip_x * w / (1.f + k) + 1.f) * 0.5f * window_width_px;
	s.y = (1.f - d) * window_height_px;
	return camera_position + (s - vec2(window_width_px / 2.f, window_height_px / 2.f)) / effectiveZoom();
}

// no perspective, for the menus (they use the flat layers)
vec2 RenderSystem::screenToWorldFlat(vec2 screen_position) const
{
	return camera_position + screen_position - vec2(window_width_px / 2.f, window_height_px / 2.f);
}

void RenderSystem::renderText(FontId font_id, const std::string &text, float x, float y, float scale, const glm::vec3 &color)
{
	const auto font_it = m_fonts.find(font_id);
	if (font_it == m_fonts.end() || text.empty())
		return;

	const auto &characters = font_it->second.characters;

	// build every letter's quad into one list first, then draw the whole string at once
	static std::vector<float> vertices; // static: the memory is reused every call instead of reallocated
	vertices.clear();

	for (char c : text)
	{
		const auto glyph_it = characters.find(c);
		if (glyph_it == characters.end())
			continue;

		const Character &ch = glyph_it->second;

		float xpos = x + ch.Bearing.x * scale;
		float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
		float w = ch.Size.x * scale;
		float h = ch.Size.y * scale;
		const glm::vec2 a = ch.uv_min; // where this letter sits in the atlas
		const glm::vec2 b = ch.uv_max;

		// same quad as before, but the texture coords point into the atlas instead of 0..1
		const float quad[6][4] = {
			{xpos, ypos + h, a.x, a.y},
			{xpos, ypos, a.x, b.y},
			{xpos + w, ypos, b.x, b.y},

			{xpos, ypos + h, a.x, a.y},
			{xpos + w, ypos, b.x, b.y},
			{xpos + w, ypos + h, b.x, a.y}};
		vertices.insert(vertices.end(), &quad[0][0], &quad[0][0] + 24);

		// advance position for next glyph (note that advance is number of 1/64 pixels)
		x += (ch.Advance >> 6) * scale;
	}
	if (vertices.empty())
		return;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glUseProgram(m_font_shaderProgram);
	glUniform3f(m_font_color_loc, color.x, color.y, color.z);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, font_it->second.atlas);

	glBindVertexArray(m_font_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
	// glBufferData (not SubData) hands the driver a fresh buffer, so it never waits on the previous draw
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	// ONE draw for the whole string
	glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(vertices.size() / 4));
	draw_calls_this_frame++;

	glBindVertexArray(default_vao);
	glBindTexture(GL_TEXTURE_2D, 0);
}

/* UI Drawing */
void RenderSystem::drawUI()
{
	glDisable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	if (evaluation_letter_open)
	{
		drawEvaluationLetter();
		return;
	}

	// Menu Panel
	if (home_open)
	{
		drawHomePage();
		if (score_history_open)
		{
			drawUIRect({0.f, 0.f}, glm::vec2(window_width_px, window_height_px),
					   glm::vec4(0.f, 0.f, 0.f, 0.7f));
			drawScoreHistoryPanel();
		}
		if (options_open)
		{
			drawUIRect({0.f, 0.f}, glm::vec2(window_width_px, window_height_px), glm::vec4(0.f, 0.f, 0.f, 0.7f));
			const UIRect panel = getOptionsPanelRect();
			drawNineSliceUI(panel.position, panel.size, TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
							NineSliceBorder{56.f, 56.f, 56.f, 56.f}, NineSliceBorder{24.f, 24.f, 24.f, 24.f});
			const char *text[7] = {
				options[0] ? "Inventory: Hotbar" : "Inventory: Ring",
				options[1] ? "Cursor: Hand" : "Cursor: Arrow",
				options[2] ? "Music: Mute" : "Music: Play",
				options[3] ? "Sound FX: Mute" : "Sound FX: Play",
				options[4] ? "HUD: Fade" : "HUD: Always On",
				options[5] ? "Display: Fullscreen" : "Display: Windowed",
				"Back"};
			for (int i = 0; i < 7; i++)
			{
				const UIRect b = getOptionsButtonRect(i);
				drawUIButton(b.position, b.size, text[i], 0.3f, glm::vec3(0.4f, 0.3f, 0.2f), FontId::PressStart2PRegular,
							TEXTURE_ASSET_ID::UI_BTN_PAPER, NineSliceBorder{24.f, 24.f, 24.f, 32.f}, NineSliceBorder{16.f, 16.f, 16.f, 20.f});
			}
		}

		if (manual_open)
		{
			drawUIRect({0.f, 0.f}, glm::vec2(window_width_px, window_height_px),
					   glm::vec4(0.f, 0.f, 0.f, 0.7f));
			drawManualPanel();
		}
		if (save_dialog != SaveDialogState::None)
		{
			drawUIRect({0.f, 0.f}, glm::vec2(window_width_px, window_height_px),
					   glm::vec4(0.f, 0.f, 0.f, 0.4f));
			drawSaveDialog();
		}
		return;
	}

	if (menu_open)
	{
		drawUIRect(
			glm::vec2(0, 0),
			glm::vec2(window_width_px, window_height_px),
			glm::vec4(0.f, 0.f, 0.f, 0.7f));

		if (manual_open)
			drawManualPanel();
		else
			drawMenuPanel();

		if (save_dialog != SaveDialogState::None)
		{
			// Dim the menu behind the dialog
			drawUIRect(
				glm::vec2(0, 0),
				glm::vec2(window_width_px, window_height_px),
				glm::vec4(0.f, 0.f, 0.f, 0.4f));
			drawSaveDialog();
		}
		return;
	}

	// inventory popup: covers the game, no MENU button while it's open
	if (inventory_open)
	{
		drawUIRect(glm::vec2(0.f), glm::vec2(window_width_px, window_height_px),
				   glm::vec4(0.f, 0.f, 0.f, 0.6f));
		drawInventoryPopup();
		return;
	}

	// same as inventory for now, will tweak soon
	if (crafting_open)
	{
		drawUIRect(glm::vec2(0.f), glm::vec2(window_width_px, window_height_px),
				   glm::vec4(0.f, 0.f, 0.f, 0.6f));
		drawCraftingPopup();
	}

	// Hover
	const glm::vec3 menu_text_color = menu_button_hovered ? glm::vec3(1.f, 0.9f, 0.5f) : // Hovered : Yellow
										  glm::vec3(1.f, 0.9f, 0.9f);					 // Normal : White

	if (show_game_hud)
	{
		drawClockHUD();
		drawEaterArrows();
	}

	// Menu Button
	if (fade_alpha <= 0.f) // hidden while the screen is faded (intro zoom)
	{
		const UIRect menu_rect = getMenuButtonRect();
		drawUIButton(
			menu_rect.position,
			menu_rect.size,
			"MENU",
			0.3f,
			menu_text_color,
			FontId::PressStart2PRegular,
			TEXTURE_ASSET_ID::UI_BTN_WOOD,
			NineSliceBorder{24.f, 24.f, 24.f, 32.f},
			NineSliceBorder{13.f, 13.f, 13.f, 13.f});
	}
}

void RenderSystem::drawClockHUD()
{
	const float SCALE = 2.f;
	const vec2 CLOCK_POS = {16.f, 16.f};
	const vec2 CLOCK_FRAME = {80.f, 64.f};	 // size of one sky frame
	const vec2 WEATHER_FRAME = {28.f, 28.f}; // size of one weather frame
	const int TOTAL_SKY_FRAMES = 48;

	// game time -> clock hour
	const float CLOCK_OFFSET_HOURS = 1.5f; // sunrise/sunset now sit at the END of night/day, slide the sky art to match
	const float hour = (is_night ? 18.f : 6.f) + CLOCK_OFFSET_HOURS + day_time * 12.f;
	const int current_sky_frame = (int)(hour * 2.f) % TOTAL_SKY_FRAMES;

	// Sky clock
	drawUIImage(CLOCK_POS, CLOCK_FRAME * SCALE, TEXTURE_ASSET_ID::CLOCK_SKY,
				{(float)current_sky_frame / TOTAL_SKY_FRAMES, 0.f}, {(float)(current_sky_frame + 1) / TOTAL_SKY_FRAMES, 1.f});

	// Day
	const std::string day_text = "DAY " + std::to_string(current_day);

	const vec2 plaque_pos = CLOCK_POS + vec2(8.f, 42.f) * SCALE;
	const vec2 plaque_size = vec2(64.f, 16.f) * SCALE;
	const float text_scale = 0.3f;

	const vec2 text_size = vec2(day_text.size() * 48.f, 42.f) * text_scale;
	const vec2 text_pos = plaque_pos + (plaque_size - text_size) / 2.f;

	renderText(FontId::PressStart2PRegular, day_text,
			   text_pos.x, window_height_px - (text_pos.y + text_size.y),
			   text_scale, vec3(0.32f, 0.2f, 0.12f));

	// Weather
	TEXTURE_ASSET_ID weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_SUNNY;
	int weather_frames = 4;
	float frame_ms = 110.f;

	if (current_weather == "RAIN")
	{
		weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_RAIN;
		weather_frames = 7;
	}
	else if (current_weather == "WIND")
	{
		weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_WINDY;
		weather_frames = 8;
	}
	else if (current_weather == "SNOWSTORM")
	{
		weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_SNOW;
		weather_frames = 6;
	}
	else if (current_weather == "THUNDERSTORM")
	{
		weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_STORM;
		weather_frames = 6;
	}
	else if (current_weather == "HEATWAVE")
	{
		weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_HEATWAVE;
		weather_frames = 1;
	}
	else if (is_night)
	{
		weather_texture = TEXTURE_ASSET_ID::CLOCK_WEATHER_NIGHT;
		frame_ms = 140.f;
	}
	const int current_weather_frame = (int)(glfwGetTime() * 1000.0 / frame_ms) % weather_frames;
	const vec2 weather_pos = CLOCK_POS + vec2(CLOCK_FRAME.x * SCALE + 6.f, 0.f);
	drawUIImage(weather_pos, WEATHER_FRAME * SCALE, weather_texture,
				{(float)current_weather_frame / weather_frames, 0.f}, {(float)(current_weather_frame + 1) / weather_frames, 1.f});

	const vec2 weather_size = WEATHER_FRAME * SCALE;
	// check mouse hovered over weather icon
	const bool weather_hovered =
		mouse_position.x >= weather_pos.x && mouse_position.x < weather_pos.x + weather_size.x &&
		mouse_position.y >= weather_pos.y && mouse_position.y < weather_pos.y + weather_size.y;

	if (weather_hovered)
		drawWeatherExplanation(weather_pos, weather_size);
}

void RenderSystem::drawWeatherExplanation(vec2 pos, vec2 size)
{
	const std::vector<std::string> &lines = current_weather_effects;

	const float text_size = 0.25f;
	const float line_height = 42.f * text_size;
	const float line_gap = 8.f;
	const float padding = 10.f;

	size_t longest = 0;
	for (const std::string &line : lines)
		longest = std::max(longest, line.size()); // longest line size

	const vec2 box_pos = pos + vec2(0.f, size.y + 6.f);
	const vec2 box_size = vec2(longest * 48.f * text_size + padding * 2.f,
							   lines.size() * (line_height + line_gap) - line_gap + padding * 2.f);
	drawUIRect(box_pos, box_size, glm::vec4(0.f, 0.f, 0.f, 0.7f));

	for (size_t i = 0; i < lines.size(); i++)
	{
		const float line_top = box_pos.y + padding + i * (line_height + line_gap);

		vec3 colour = i == 0 ? vec3(1.f, 0.9f, 0.5f) : vec3(1.f);
		renderText(FontId::PressStart2PRegular, lines[i],
				   box_pos.x + padding, window_height_px - (line_top + line_height),
				   text_size, colour);
	}
}

void RenderSystem::drawUIRect(glm::vec2 position, glm::vec2 size, glm::vec4 color)
{
	glUseProgram(m_ui_shaderProgram);

	glUniform2f(m_ui_locs.position, position.x, position.y);
	glUniform2f(m_ui_locs.size, size.x, size.y);
	glUniform4f(m_ui_locs.fcolor, color.r, color.g, color.b, color.a);
	glUniform1i(m_ui_locs.use_texture, 0);

	glBindVertexArray(m_ui_vao);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	draw_calls_this_frame++;
	glBindVertexArray(default_vao);
}

// plain placeholder look
void RenderSystem::drawInventoryPopup()
{
	const UIRect panel = getInventoryPanelRect();
	drawNineSliceUI(panel.position, panel.size, TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
					NineSliceBorder{56.f, 56.f, 56.f, 56.f},
					NineSliceBorder{28.f, 28.f, 28.f, 28.f});

	const glm::vec3 brown(0.3f, 0.2f, 0.1f);
	const glm::vec3 faded_brown(0.55f, 0.45f, 0.35f);
	const glm::vec3 hover_yellow(0.9f, 0.9f, 0.1f);
	const glm::vec3 button_white(1.f, 0.9f, 0.9f);
	const NineSliceBorder btn_src{24.f, 24.f, 24.f, 32.f};
	const NineSliceBorder btn_dst{16.f, 16.f, 16.f, 20.f};

	// renderText measures y from the bottom
	auto text_at = [&](const std::string &s, float x, float top_y, float scale, glm::vec3 color)
	{
		renderText(FontId::PressStart2PRegular, s, x, window_height_px - top_y, scale, color);
	};

	const float left = getInventoryCellRect(0).position.x;
	text_at("Inventory", left, panel.position.y + 68.f, 0.5f, brown);

	const UIRect close = getInventoryCloseRect();
	drawUIButton(close.position, close.size, "X", 0.35f,
				 inventory_hovered_button == 2 ? hover_yellow : button_white,
				 FontId::PressStart2PRegular, TEXTURE_ASSET_ID::UI_BTN_RED,
				 btn_src, NineSliceBorder{12.f, 12.f, 12.f, 14.f});

	// clip the grid to its visible area (same trick as the crafting menu)
	const UIRect view = getInventoryGridViewRect();
	int fb_w, fb_h;
	glfwGetFramebufferSize(window, &fb_w, &fb_h);
	const vec2 px = vec2(fb_w, fb_h) / vec2(window_width_px, window_height_px); // 2 on retina screens, else 1
	glEnable(GL_SCISSOR_TEST);
	glScissor((GLint)(view.position.x * px.x), (GLint)((window_height_px - view.position.y - view.size.y) * px.y),
			  (GLsizei)(view.size.x * px.x), (GLsizei)(view.size.y * px.y));

	for (int i = 0; i < (int)inventory_items.size(); i++)
	{
		const InventoryItemView &item = inventory_items[i];
		const UIRect cell = getInventoryScrolledCellRect(i, inventory_scroll);

		const TEXTURE_ASSET_ID bg = (item.ring_position >= 0) ? TEXTURE_ASSET_ID::UI_BTN_GREEN : TEXTURE_ASSET_ID::UI_BTN_PAPER;
		drawNineSliceUI(cell.position, cell.size, bg, btn_src, btn_dst);
		if (i == inventory_hovered_item)
			drawUIRect(cell.position + vec2(4.f), cell.size - vec2(8.f), glm::vec4(1.f, 1.f, 1.f, 0.25f));

		const vec2 icon_size = {48.f, 56.f};
		const vec2 uv_min = vec2(item.icon_cell) / vec2(item.icon_grid);
		const vec2 uv_max = uv_min + vec2(1.f / item.icon_grid.x, 1.f / item.icon_grid.y);
		const float shade = item.count > 0 ? 1.f : 0.35f;
		drawUIImage(cell.position + (cell.size - icon_size) * 0.5f - vec2(0.f, 2.f), icon_size, item.texture,
					uv_min, uv_max, glm::vec4(item.tint * shade, 1.f));

		drawCountTag(cell.position + vec2(5.f, cell.size.y - 5.f), item.count, 0.75f);
		if (item.ring_position >= 0)
			drawKeyBadge(cell.position + vec2(cell.size.x - 16.f, 16.f), std::to_string(item.ring_position + 1), 24.f);
	}

	glDisable(GL_SCISSOR_TEST);

	// scrollbar only if more than fits
	const float max_scroll = getInventoryMaxScroll((int)inventory_items.size());
	if (max_scroll > 0.f)
	{
		const UIRect track = getScrollbarTrackRect(view);
		const UIRect thumb = getScrollbarThumbRect(view, inventory_scroll, max_scroll);
		drawUIRect(track.position, track.size, glm::vec4(0.3f, 0.2f, 0.1f, 0.25f)); // faint brown
		drawUIRect(thumb.position, thumb.size, glm::vec4(0.3f, 0.2f, 0.1f, 0.8f));
	}

	const int n = (int)inventory_items.size();
	const bool has_selection = inventory_selected >= 0 && inventory_selected < n;
	// const bool in_ring = has_selection && inventory_items[inventory_selected].ring_position >= 0;
	const int info_index = has_selection ? inventory_selected : inventory_hovered_item;
	const float info_y = getInventoryGridBottom() + 36.f; // no longer depends on the last item's row

	if (info_index >= 0 && info_index < n)
	{
		const InventoryItemView &item = inventory_items[info_index];
		const std::string where = !item.can_equip			? "Material"
								  : item.ring_position >= 0 ? "In ring on key " + std::to_string(item.ring_position + 1)
															: "Not in ring";
		text_at(item.name + "  x" + std::to_string(item.count) + "  -  " + where, left, info_y, 0.3f, has_selection ? brown : faded_brown);
	}
	else
		text_at("Click an item to add or remove it", left, info_y, 0.3f, faded_brown);

	if (!inventory_message.empty())
		text_at(inventory_message, left, info_y + 34.f, 0.25f, glm::vec3(0.2f, 0.4f, 0.15f));

	/*const char *labels[2] = {"Add to Ring", "Remove from Ring"};
	const bool enabled[2] = {has_selection && !in_ring, in_ring};
	const TEXTURE_ASSET_ID active_tex[2] = {TEXTURE_ASSET_ID::UI_BTN_GREEN, TEXTURE_ASSET_ID::UI_BTN_RED};
	for (int b = 0; b < 2; b++)
	{
		const UIRect r = getInventoryButtonRect(b);
		glm::vec3 color = faded_brown;
		TEXTURE_ASSET_ID tex = TEXTURE_ASSET_ID::UI_BTN_PAPER;
		if (enabled[b])
		{
			tex = active_tex[b];
			color = (inventory_hovered_button == b) ? hover_yellow : button_white;
		}
		drawUIButton(r.position, r.size, labels[b], 0.3f, color, FontId::PressStart2PRegular, tex, btn_src, btn_dst);
	}*/

	drawMaterialTotals(false);
}

void RenderSystem::drawCraftingPopup()
{
	const UIRect panel = getCraftingPanelRect();
	drawNineSliceUI(panel.position, panel.size, TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
					NineSliceBorder{56.f, 56.f, 56.f, 56.f},
					NineSliceBorder{28.f, 28.f, 28.f, 28.f});

	const glm::vec3 brown(0.3f, 0.2f, 0.1f);
	const glm::vec3 faded_brown(0.55f, 0.45f, 0.35f);
	const glm::vec3 hover_yellow(0.9f, 0.9f, 0.1f);
	const glm::vec3 button_white(1.f, 0.9f, 0.9f);
	const glm::vec3 missing_red(0.9, 0.129f, 0.129f);
	const NineSliceBorder btn_src{24.f, 24.f, 24.f, 32.f};
	const NineSliceBorder btn_dst{16.f, 16.f, 16.f, 20.f};

	auto text_at = [&](const std::string &s, float x, float top_y, float scale, glm::vec3 color)
	{
		renderText(FontId::PressStart2PRegular, s, x, window_height_px - top_y, scale, color);
	};

	const float left = getInventoryCellRect(0).position.x;
	text_at("Crafting", left, panel.position.y + 68.f, 0.5f, brown);

	const UIRect close = getInventoryCloseRect();
	drawUIButton(close.position, close.size, "X", 0.35f,
				 crafting_hovered_button == 1 ? hover_yellow : button_white,
				 FontId::PressStart2PRegular, TEXTURE_ASSET_ID::UI_BTN_RED,
				 btn_src, NineSliceBorder{12.f, 12.f, 12.f, 14.f});

	const UIRect view = getCraftingGridViewRect();
	int fb_w, fb_h;
	glfwGetFramebufferSize(window, &fb_w, &fb_h);
	const vec2 px = vec2(fb_w, fb_h) / vec2(window_width_px, window_height_px); // 2 on retina screens, else 1
	glEnable(GL_SCISSOR_TEST);
	glScissor((GLint)(view.position.x * px.x), (GLint)((window_height_px - view.position.y - view.size.y) * px.y),
			  (GLsizei)(view.size.x * px.x), (GLsizei)(view.size.y * px.y));

	for (int i = 0; i < (int)crafting_items.size(); i++)
	{
		const CraftingItemView &item = crafting_items[i];
		const UIRect cell = getCraftingCellRect(i, crafting_scroll);

		const TEXTURE_ASSET_ID bg = (i == crafting_selected) ? TEXTURE_ASSET_ID::UI_BTN_GREEN : TEXTURE_ASSET_ID::UI_BTN_PAPER;
		drawNineSliceUI(cell.position, cell.size, bg, btn_src, btn_dst);

		if (!item.can_craft)
			drawUIRect(cell.position + vec2(4.f), cell.size - vec2(8.f), glm::vec4(0.f, 0.f, 0.f, 0.25f));

		if (i == crafting_hovered_item && i != crafting_selected)
			drawUIRect(cell.position + vec2(4.f), cell.size - vec2(8.f), glm::vec4(1.f, 1.f, 1.f, 0.25f));

		const vec2 icon_size = {48.f, 56.f};
		const vec2 uv_min = vec2(item.icon_cell) / vec2(item.icon_grid);
		const vec2 uv_max = uv_min + vec2(1.f / item.icon_grid.x, 1.f / item.icon_grid.y);
		const float shade = item.can_craft ? 1.f : 0.35f; // dim recipes you can't afford yet
		drawUIImage(cell.position + (cell.size - icon_size) * 0.5f - vec2(0.f, 2.f), icon_size, item.texture,
					uv_min, uv_max, glm::vec4(item.tint * shade, 1.f));

		// same as inventory
		drawCountTag(cell.position + vec2(5.f, cell.size.y - 5.f), item.count, 0.75f);
	}

	glDisable(GL_SCISSOR_TEST);

	// scrollbar only if more than fits
	const float max_scroll = getCraftingMaxScroll((int)crafting_items.size());
	if (max_scroll > 0.f)
	{
		const UIRect track = getScrollbarTrackRect(view);
		const UIRect thumb = getScrollbarThumbRect(view, crafting_scroll, max_scroll);
		drawUIRect(track.position, track.size, glm::vec4(0.3f, 0.2f, 0.1f, 0.25f)); // faint brown
		drawUIRect(thumb.position, thumb.size, glm::vec4(0.3f, 0.2f, 0.1f, 0.8f));
	}

	// hovered stays, otherwise selected stays
	const int n = (int)crafting_items.size();
	const bool has_selection = crafting_selected >= 0 && crafting_selected < n;
	const int info_index = crafting_hovered_item >= 0 ? crafting_hovered_item : crafting_selected;

	if (info_index >= 0 && info_index < n)
	{
		const CraftingItemView &item = crafting_items[info_index];
		const glm::vec3 text_color = info_index == crafting_selected ? brown : faded_brown;

		const float text_scale = 0.25f;
		const UIRect last_column = getInventoryCellRect(INVENTORY_GRID_COLUMNS - 1);
		const float text_width = last_column.position.x + last_column.size.x - left;
		const size_t chars_per_line = (size_t)(text_width / (48.f * text_scale));

		const size_t colon = item.description.find(':');
		const std::string title = colon == std::string::npos ? item.description : item.description.substr(0, colon);
		const std::string body = colon == std::string::npos ? "" : item.description.substr(colon + 2);

		text_at(title + "  (inventory: " + std::to_string(item.count) + ")", left, getCraftingTitleY(), 0.3f, text_color);
		text_at(body, left, getCraftingBodyY(), 0.22f, text_color);

		// ingredients like old craft menu
		for (int k = 0; k < (int)item.ingredients.size(); k++)
		{
			const CraftingItemView::Ingredient &ingredient = item.ingredients[k];
			const UIRect r = getCraftingIngredientRect(k);
			const bool enough = ingredient.have >= ingredient.need;
			drawUIImage(r.position, r.size, ingredient.texture, vec2(0.f), vec2(1.f),
						glm::vec4(ingredient.tint * (enough ? 1.f : 0.35f), 1.f));

			drawBadgeNumber(r.position + r.size, "x" + std::to_string(ingredient.need), 1.f,
							enough ? vec3(0.2f) : missing_red, false);

			if (k > 0)
				drawBadgeNumber(r.position + vec2(-CRAFTING_PLUS_GAP * 0.5f, r.size.y * 0.5f), "+", 1.5f, brown, false);
		}
	}
	else
		text_at("Click a recipe to select it", left, getCraftingTitleY(), 0.3f, faded_brown);

	// craft button
	const bool can_craft = has_selection && crafting_items[crafting_selected].can_craft;
	const UIRect craft_rect = getCraftingButtonRect();
	glm::vec3 button_color = faded_brown;
	TEXTURE_ASSET_ID tex = TEXTURE_ASSET_ID::UI_BTN_PAPER;
	if (can_craft)
	{
		tex = TEXTURE_ASSET_ID::UI_BTN_GREEN;
		button_color = crafting_hovered_button == 0 ? hover_yellow : button_white;
	}
	drawUIButton(craft_rect.position, craft_rect.size, "Craft", 0.3f, button_color,
				 FontId::PressStart2PRegular, tex, btn_src, btn_dst);
	drawMaterialTotals(true);
}

void RenderSystem::drawMaterialTotals(bool show_seeds)
{
	constexpr int seed_count = 4;
	const int first = show_seeds ? 0 : seed_count;
	const int rows = (show_seeds ? seed_count : 0) + MATERIAL_TYPE_COUNT;
	const float first_row_y = -((rows - 1) / 2) * 48.f;

	const vec2 totals_size = vec2(150.f, (rows - 1) * 48.f + 122.f);
	vec2 totals_pos(window_width_px / 2.f - 540.f, window_height_px / 2.f + first_row_y - 76.f);
	if (show_seeds)
	{
		const UIRect crafting_panel = getCraftingPanelRect();
		totals_pos.x = crafting_panel.position.x + crafting_panel.size.x + 20.f;
		totals_pos.y = crafting_panel.position.y + (crafting_panel.size.y - totals_size.y) * 0.5f;
	}

	// box behind the column
	drawNineSliceUI(totals_pos, totals_size, TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
					NineSliceBorder{56.f, 56.f, 56.f, 56.f},
					NineSliceBorder{20.f, 20.f, 20.f, 20.f});

	//"Have" label above column
	const std::string have_label = "Have";
	const float label_scale = 0.3f;
	const float label_width = have_label.size() * 48.f * label_scale; // PressStart2P letters are 48 * scale wide
	renderText(FontId::PressStart2PRegular, have_label,
			   totals_pos.x + (totals_size.x - label_width) * 0.5f, window_height_px - totals_pos.y - 45.f,
			   label_scale, glm::vec3(0.25f, 0.2f, 0.15f));

	// material totals
	const std::array<TEXTURE_ASSET_ID, seed_count + MATERIAL_TYPE_COUNT> resource_textures = {
		TEXTURE_ASSET_ID::SEED_BAG_BLUE,
		TEXTURE_ASSET_ID::SEED_BAG_RED,
		TEXTURE_ASSET_ID::SEED_BAG_YELLOW,
		TEXTURE_ASSET_ID::SEED_BAG_WHITE,
		TEXTURE_ASSET_ID::STONE_ICON,
		TEXTURE_ASSET_ID::MUSHROOM_ICON,
		TEXTURE_ASSET_ID::WOOD_ICON,
		TEXTURE_ASSET_ID::SPACE_SPARK,
		TEXTURE_ASSET_ID::CRYSTAL_VIOLET,
		TEXTURE_ASSET_ID::UNDERWATER_BLUE_CORAL,
		TEXTURE_ASSET_ID::FAIRY_JAR_BLUE};
	for (int i = first; i < first + rows; ++i)
	{
		const float row_y = totals_pos.y + 76.f + (i - first) * 48.f; // shown rows stack from the top
		const vec2 centre = vec2(totals_pos.x + 40.f, row_y);
		const vec2 icon_size = {36.f, 42.f};
		drawUIImage(centre - icon_size * 0.5f, icon_size, resource_textures[i], vec2(0.f), vec2(1.f));

		const int count = i < 4 ? crafting_seed_counts[i] : material_counts[i - 4];
		renderText(FontId::PressStart2PRegular, std::to_string(count),
				   totals_pos.x + 80.f, window_height_px - row_y - 5.f,
				   0.4f, glm::vec3(0.25f, 0.2f, 0.15f));
	}
}

void RenderSystem::drawUIImage(glm::vec2 position, glm::vec2 size, TEXTURE_ASSET_ID texture, glm::vec2 uv_min, glm::vec2 uv_max, glm::vec4 tint, float angle)
{
	glUseProgram(m_ui_shaderProgram);

	glUniform2f(m_ui_locs.position, position.x, position.y);
	glUniform2f(m_ui_locs.size, size.x, size.y);
	glUniform4f(m_ui_locs.fcolor, tint.r, tint.g, tint.b, tint.a);

	// Texture
	glUniform1i(m_ui_locs.use_texture, 1);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture_gl_handles[static_cast<size_t>(texture)]);

	// UV Range Select
	glUniform2f(m_ui_locs.uv_min, uv_min.x, uv_min.y);
	glUniform2f(m_ui_locs.uv_max, uv_max.x, uv_max.y);

	glUniform1f(m_ui_locs.angle, angle);

	glBindVertexArray(m_ui_vao);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	glUniform1f(m_ui_locs.angle, 0.f);
	draw_calls_this_frame++;
	glBindVertexArray(default_vao);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void RenderSystem::drawNineSliceUI(glm::vec2 position, glm::vec2 size, TEXTURE_ASSET_ID texture, NineSliceBorder source_border, NineSliceBorder display_border, glm::vec4 tint)
{
	/* 9 Slice Reference : https://gamemaker.io/en/blog/slick-interfaces-with-9-slice*/

	// Get Texture Width and Height
	const size_t texture_index = static_cast<size_t>(texture);
	if (texture_index >= texture_dimensions.size())
		return;

	const glm::ivec2 dimensions = texture_dimensions[texture_index];
	const float texture_width = static_cast<float>(dimensions.x);
	const float texture_height = static_cast<float>(dimensions.y);

	if (texture_width <= 0.f || texture_height <= 0.f)
		return;

	/* Validity Check */
	const auto valid_border = [](const NineSliceBorder &border)
	{
		return border.left >= 0.f &&
			   border.right >= 0.f &&
			   border.top >= 0.f &&
			   border.bottom >= 0.f;
	};

	// All borders must larger than 0
	if (!valid_border(source_border) || !valid_border(display_border))
		return;

	// Check if there's a center area where the content should be go in
	if (source_border.left + source_border.right >= texture_width ||
		source_border.top + source_border.bottom >= texture_height)
		return;

	// Panel should be large enough so that the borders do not overlap
	if (size.x <= 0.f || size.y <= 0.f ||
		size.x < display_border.left + display_border.right ||
		size.y < display_border.top + display_border.bottom)
		return;

	/* X and Y Range Calculation for each slice */
	/* x[0] ---------- x[1] ------------------ x[2] --------- x[3]
			Left Slice			Center Slice 		Right Slice */
	const float x[4] = {
		position.x,
		position.x + display_border.left,
		position.x + size.x - display_border.right,
		position.x + size.x};

	const float y[4] = {
		position.y,
		position.y + display_border.top,
		position.y + size.y - display_border.bottom,
		position.y + size.y};

	/* U and V Range Calculation for each slice */
	const float u[4] = {
		0.f,
		source_border.left / texture_width,
		1.f - source_border.right / texture_width,
		1.f};

	const float v[4] = {
		0.f,
		source_border.top / texture_height,
		1.f - source_border.bottom / texture_height,
		1.f};

	/* Loop 3 x 3 slices and draw each slice using drawUIImage */
	for (int row = 0; row < 3; ++row)
	{
		for (int col = 0; col < 3; ++col)
		{
			const glm::vec2 slice_position(x[col], y[row]);

			const glm::vec2 slice_size(
				x[col + 1] - x[col],
				y[row + 1] - y[row]);

			if (slice_size.x <= 0.f || slice_size.y <= 0.f)
				continue;

			drawUIImage(
				slice_position,
				slice_size,
				texture,
				glm::vec2(u[col], v[row]),
				glm::vec2(u[col + 1], v[row + 1]),
				tint);
		}
	}
}

void RenderSystem::drawUIButton(
	glm::vec2 position, glm::vec2 size,
	const std::string &text, float text_scale, glm::vec3 text_color, FontId font_id,
	TEXTURE_ASSET_ID texture, NineSliceBorder source_border, NineSliceBorder display_border, float text_left_inset)
{
	// Background Drawing
	drawNineSliceUI(position, size, texture, source_border, display_border);

	if (text.empty() || text_scale <= 0.f)
		return;

	const auto font_it = m_fonts.find(font_id);
	if (font_it == m_fonts.end())
		return;

	const auto &characters = font_it->second.characters;

	// Find text width and offset above and below the baseline
	// to calculate the position of text when center aligned
	float text_width = 0.f;
	float ascent = 0.f;
	float descent = 0.f;

	for (char c : text)
	{
		const auto it = characters.find(c);
		if (it == characters.end())
			continue;

		const Character &glyph = it->second;

		text_width += static_cast<float>(glyph.Advance >> 6) * text_scale;

		const float glyph_ascent = static_cast<float>(glyph.Bearing.y) * text_scale;
		const float glyph_descent = static_cast<float>(glyph.Size.y - glyph.Bearing.y) * text_scale;

		if (glyph_ascent > ascent)
			ascent = glyph_ascent;
		if (glyph_descent > descent)
			descent = glyph_descent;
	}

	// Center by default, or align to an explicit left inset for navigation labels.
	const float text_x = position.x + (text_left_inset >= 0.f ? text_left_inset : (size.x - text_width) * 0.5f);
	const float text_height = ascent + descent;
	const float baseline_from_top = position.y + (size.y - text_height) * 0.5f + ascent;

	// Convert UI's Y which measures from the top to
	// renderText's Y which measures from the bottom
	const float text_y = static_cast<float>(window_height_px) - baseline_from_top;

	// Render Text
	renderText(font_id, text, text_x, text_y, text_scale, text_color);
}

void RenderSystem::drawScoreHistoryPanel()
{
	const UIRect panel = getScoreHistoryPanelRect();
	const float scale = panel.size.x / 640.f;
	const vec3 ink = {0.25f, 0.2f, 0.15f};

	// Panel
	drawNineSliceUI(
		panel.position, panel.size,
		TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
		NineSliceBorder{56.f, 56.f, 56.f, 56.f},
		NineSliceBorder{24.f * scale, 24.f * scale, 24.f * scale, 24.f * scale});

	// Title
	renderText(FontId::PressStart2PRegular, "Latest Evaluation",
			   panel.position.x + 40.f * scale,
			   window_height_px - (panel.position.y + 70.f * scale), 0.55f * scale, ink);

	if (!score_history_grade.empty())
	{
		const char *labels[] = {"Flower Count:", "Element Diversity:", "Decoration:", "Decoration Diversity:"};
		for (std::size_t i = 0; i < score_history_ratings.size(); ++i)
		{
			const float top = 125.f + static_cast<float>(i) * 44.f;

			// Rating Text
			renderText(FontId::PixelifyRegular, labels[i], panel.position.x + 40.f * scale,
					   window_height_px - (panel.position.y + top * scale), 0.6f * scale, ink);

			// Rating Star
			drawRatingStars(score_history_ratings[i],
							panel.position + vec2(360.f * scale, (top - 25.6f + 4.f) * scale), scale);
		}

		// Grade
		renderText(FontId::PressStart2PRegular, score_history_grade,
				   panel.position.x + 540.f * scale,
				   window_height_px - (panel.position.y + 320.f * scale),
				   1.5f * scale, {0.8f, 0.12f, 0.12f});
	}

	// History Empty Text
	if (!score_history_text.empty())
	{
		const float top = score_history_grade.empty() ? 200.f : 350.f;
		renderText(FontId::PixelifyRegular, score_history_text,
				   panel.position.x + 40.f * scale,
				   window_height_px - (panel.position.y + top * scale), 0.4f * scale, ink);
	}

	// Back
	const UIRect back = getScoreHistoryBackRect();
	drawUIButton(
		back.position, back.size, "Back", 0.35f * scale,
		glm::vec3(0.4f, 0.3f, 0.2f), FontId::PressStart2PRegular,
		TEXTURE_ASSET_ID::UI_BTN_PAPER,
		NineSliceBorder{24.f, 24.f, 24.f, 32.f},
		NineSliceBorder{16.f * scale, 16.f * scale, 16.f * scale, 20.f * scale});
}

void RenderSystem::drawRatingStars(int rating, glm::vec2 position, float scale)
{
	const int value = glm::clamp(rating, 0, 10);
	const int filled = value / 2;
	const int half = value % 2;
	const float size = 25.6f * scale;
	const float gap = 6.f * scale;
	for (int i = 0; i < 5; ++i)
	{
		TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::RATING_STAR_EMPTY;
		if (i < filled)
			texture = TEXTURE_ASSET_ID::RATING_STAR_FILLED;
		else if (half != 0 && i == filled)
			texture = TEXTURE_ASSET_ID::RATING_STAR_HALF;
		drawUIImage(position + vec2(static_cast<float>(i) * (size + gap), 0.f),
					{size, size}, texture, {0.f, 0.f}, {1.f, 1.f});
	}
}

void RenderSystem::drawHomePage()
{
	
	// Draw Home Background
	drawUIImage(
		{0.f, 0.f}, glm::vec2(window_width_px, window_height_px),
		TEXTURE_ASSET_ID::HOME_BACKGROUND, {0.f, 0.f}, {1.f, 1.f});

	// Draw Home Button Panel
	const UIRect panel = getHomePanelRect();
	const float scale = panel.size.x / 672.f;
	drawNineSliceUI(
		panel.position, panel.size, TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
		NineSliceBorder{56.f, 56.f, 56.f, 56.f},
		NineSliceBorder{28.f * scale, 28.f * scale, 28.f * scale, 28.f * scale});

	// Draw Home Buttons
	const char *labels[] = {"Start New Game", "Load Game", "Score History", "Manual", "Options", "Quit"};
	for (int index = 0; index < 6; ++index)
	{
		const UIRect button = getHomeButtonRect(index);

		const bool primary = index == 0;
		const glm::vec3 text_color = primary ? glm::vec3(1.f, 0.9f, 0.9f) : glm::vec3(0.4f, 0.3f, 0.2f);
		const TEXTURE_ASSET_ID texture = primary ? TEXTURE_ASSET_ID::UI_BTN_GREEN : TEXTURE_ASSET_ID::UI_BTN_PAPER;

		drawUIButton(button.position, button.size, labels[index], 0.5f * scale,
					 text_color, FontId::PressStart2PRegular, texture,
					 NineSliceBorder{24.f, 24.f, 24.f, 32.f},
					 NineSliceBorder{16.f * scale, 16.f * scale, 16.f * scale, 20.f * scale});
	}
}

void RenderSystem::drawManualPanel()
{
	const std::array<TEXTURE_ASSET_ID, MANUAL_PAGE_COUNT> page_textures = {
		TEXTURE_ASSET_ID::MANUAL_GETTING_STARTED,
		TEXTURE_ASSET_ID::MANUAL_CONTROLS,
		TEXTURE_ASSET_ID::MANUAL_GARDENING,
		TEXTURE_ASSET_ID::MANUAL_POTIONS,
		TEXTURE_ASSET_ID::MANUAL_CRAFTING,
		TEXTURE_ASSET_ID::MANUAL_CREATURES,
		TEXTURE_ASSET_ID::MANUAL_WEATHER_NIGHT,
		TEXTURE_ASSET_ID::MANUAL_EXPLORATION_DECORATING};

	const int page_index = static_cast<int>(manual_page);
	if (page_index < 0 || page_index >= MANUAL_PAGE_COUNT)
		return;

	const TEXTURE_ASSET_ID texture = page_textures[page_index];
	const UIRect panel = getManualPanelRect();
	const float scale = panel.size.x / 1824.f;

	// Draw Panel
	drawUIImage(panel.position, panel.size, texture, {0.f, 0.f}, {1.f, 1.f});

	// Draw Buttons
	const std::array<const char *, MANUAL_PAGE_COUNT + 1> labels = {
		"Getting Started", "Controls", "Gardening",
		"Potions", "Crafting", "Creatures", "Weather & Night", "Biomes & Decor", "Back"};

	for (int index = 0; index <= MANUAL_BACK_INDEX; ++index)
	{
		const bool selected = (index == page_index);
		const UIRect button = getManualButtonRect(index);
		const glm::vec3 text_color = selected ? glm::vec3(1.f, 0.9f, 0.9f) : // White
										 glm::vec3(0.4f, 0.3f, 0.2f);		 // Dark Brown
		const TEXTURE_ASSET_ID texture = selected ? TEXTURE_ASSET_ID::UI_BTN_GREEN : TEXTURE_ASSET_ID::UI_BTN_PAPER;

		drawUIButton(
			button.position,
			button.size,
			labels[index], 0.4f * scale,
			text_color,
			FontId::PressStart2PRegular,
			texture,
			NineSliceBorder{24.f, 24.f, 24.f, 32.f},
			NineSliceBorder{16.f * scale, 16.f * scale, 16.f * scale, 20.f * scale},
			index == MANUAL_BACK_INDEX ? -1.f : 32.f * scale);
	}
}

void RenderSystem::drawMenuPanel()
{
	const UIRect panel = getMenuPanelRect();

	drawNineSliceUI(
		panel.position,
		panel.size,
		TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
		NineSliceBorder{56.f, 56.f, 56.f, 56.f},
		NineSliceBorder{28.f * MENU_SCALE, 28.f * MENU_SCALE, 28.f * MENU_SCALE, 28.f * MENU_SCALE});

	const char *labels[] = {
		"Resume",
		"Manual",
		"Load Game",
		"Save",
		"Return to Home Page"};

	for (int i = 0; i < 5; i++)
	{
		const UIRect button = getMenuItemRect(i);
		const bool is_resume = i == 0;

		const TEXTURE_ASSET_ID texture = is_resume
											 ? TEXTURE_ASSET_ID::UI_BTN_GREEN
											 : TEXTURE_ASSET_ID::UI_BTN_PAPER;

		glm::vec3 text_color = is_resume
								   ? glm::vec3(1.f, 0.9f, 0.9f)	  // Normal Resume : White
								   : glm::vec3(0.4f, 0.3f, 0.2f); // Normal Button : Brown

		if (menu_item_hovered == i)
		{
			text_color = is_resume
							 ? glm::vec3(0.9f, 0.9f, 0.1f)	// Hovered Resume : Yellow
							 : glm::vec3(0.2f, 0.1f, 0.1f); // Hovered Button : Dark Brown
		}

		drawUIButton(
			button.position,
			button.size,
			labels[i],
			0.4f * MENU_SCALE,
			text_color,
			FontId::PressStart2PRegular,
			texture,
			NineSliceBorder{24.f, 24.f, 24.f, 32.f},
			NineSliceBorder{16.f * MENU_SCALE, 16.f * MENU_SCALE, 16.f * MENU_SCALE, 20.f * MENU_SCALE});
	}
}

vec2 RenderSystem::worldToScreen(vec2 world, float &s) const // useful for in world text
{
	const float persp = PERSPECTIVE;

	// world position->clip space
	vec2 p;
	p.x = (world.x - camera_position.x) * effectiveZoom() / (window_width_px / 2.f);
	p.y = -(world.y - camera_position.y) * effectiveZoom() / (window_height_px / 2.f);

	// shader math yet again oh my gawd
	float d = glm::max(p.y * 0.5f + 0.5f, -0.5f);
	float w = 1.f + persp * d;
	s = (1.f + persp) / w;
	vec2 ndc = {p.x * s, (d * s) * 2.f - 1.f};

	// clip->pixels
	return {(ndc.x * 0.5f + 0.5f) * window_width_px, (1.f - (ndc.y * 0.5f + 0.5f)) * window_height_px};
}

void RenderSystem::drawBadgeNumber(vec2 centre, const std::string &text, float size_factor, vec3 color, bool circle, float brightness)
{
	if (circle)
	{
		float d = 24.f * size_factor;
		drawUIImage(centre - vec2(d * 0.5f), vec2(d), TEXTURE_ASSET_ID::UI_BADGE, {0.f, 0.f}, {1.f, 1.f}, vec4(vec3(brightness), 1.f));
	}
	float text_scale = 0.3f * size_factor; // text scale
	float char_width = 48.f * text_scale;  // HAS TO MATCH THE PX FONT WAS LOADED AT OR IT LOOKS BAD (checked and its 48)
	float x = centre.x - text.size() * char_width / 2.f;
	float y = window_height_px - (centre.y + 21.f * text_scale);

	renderText(FontId::PressStart2PRegular, text, x, y, text_scale, color * brightness);
}

// Key badges and count tags look different on purpose, so players can tell
// "press 3 for this" apart from "you have 3 of these"
void RenderSystem::drawKeyBadge(vec2 centre, const std::string &key, float size, glm::vec4 tint)
{
	const vec2 box = vec2(size);
	drawUIImage(centre - box * 0.5f, box, TEXTURE_ASSET_ID::UI_BTN_WOOD, {0.f, 0.f}, {1.f, 1.f}, tint); // tiny, 9-slice not needed
	drawBadgeNumber(centre - vec2(0.f, 1.f), key, size / 26.f, vec3(1.f, 0.95f, 0.85f) * vec3(tint), false);
}

void RenderSystem::drawCountTag(vec2 bottom_left, int count, float size_factor, glm::vec4 tint)
{
	const std::string text = "x" + std::to_string(count);
	const float char_width = 48.f * 0.3f * size_factor; // same text size as drawBadgeNumber
	const vec2 box = {text.size() * char_width + 8.f, char_width + 8.f};
	const vec2 top_left = bottom_left - vec2(0.f, box.y);
	drawUIRect(top_left, box, glm::vec4(0.18f, 0.11f, 0.05f, 0.85f) * tint); // dark brown
	drawBadgeNumber(top_left + box * 0.5f, text, size_factor,
					(count > 0 ? vec3(1.f) : vec3(1.f, 0.45f, 0.4f)) * vec3(tint), false);
}

void RenderSystem::drawCountLabels()
{
	// inventory ring (HUD positions are already screen pixels)
	for (size_t i = 0; i < registry.radialSlots.entities.size(); i++)
	{
		const RadialSlot &slot = registry.radialSlots.components[i];
		const Motion &m = registry.motions.get(registry.radialSlots.entities[i]);

		// count tag bottom left, keycap top right, same as the inventory
		const vec2 half = (slot.cell_size.x > 0.f ? slot.cell_size : glm::abs(m.scale)) * 0.5f;
		const float inset = 11.f;

		if (slot.count >= 0)
			drawCountTag(m.position + vec2(-half.x + 4.f, half.y - 4.f), slot.count, 0.6f, ring_hud_tint);

		if (slot.label)
			drawBadgeNumber(m.position, slot.label, 0.7f, vec3(1.f, 0.9f, 0.9f) * vec3(ring_hud_tint), false);

		// key hint (1-8 or E), top right
		vec2 key_pos = m.position + vec2(half.x - inset, -half.y + inset);
		const std::string key = slot.key ? slot.key : std::to_string(slot.index + 1);
		drawKeyBadge(key_pos, key, 20.f, ring_hud_tint);
	}

	// btm right for manu
	for (size_t i = 0; i < registry.craftingMenus.entities.size(); i++)
	{
		int count = registry.craftingMenus.components[i].count;
		if (count <= 0)
			continue;
		const Motion &m = registry.motions.get(registry.craftingMenus.entities[i]);
		vec2 c = m.position - camera_position + vec2(window_width_px, window_height_px) / 2.f;
		vec2 p = c + vec2(0.5f, 0.5f) * glm::abs(m.scale);
		drawBadgeNumber(p, "x" + std::to_string(count), 1.f, vec3(0.2f), false);
	}
}

// The ground past the map's edge is drawn but can't be walked on (see water.fs.glsl), so tell the
// player when they walk up to it
void RenderSystem::drawEdgeWarning()
{
	if (registry.players.entities.empty())
		return;
	// same box the physics keeps inside the map (collider if it has one, else its size)
	const Entity player = registry.players.entities[0];
	const Motion &m = registry.motions.get(player);
	vec2 size = glm::abs(m.scale), offset = {0.f, 0.f};
	if (registry.colliders.has(player))
	{
		size = registry.colliders.get(player).size;
		offset = registry.colliders.get(player).offset;
	}
	const vec2 box_min = m.position + offset - size * 0.5f;
	const vec2 box_max = m.position + offset + size * 0.5f;
	const float NEAR_EDGE = 12.f; // px; the player is held inside the map, so this means "pushing against it"
	const bool at_edge = box_min.x < world_bounds.min.x + NEAR_EDGE || box_max.x > world_bounds.max.x - NEAR_EDGE ||
						 box_min.y < world_bounds.min.y + NEAR_EDGE || box_max.y > world_bounds.max.y - NEAR_EDGE;
	if (!at_edge)
		return;

	const std::string text = "Can not explore this area";
	const float scale = 0.4f;
	const float x = (window_width_px - text_width(FontId::PressStart2PRegular, text, scale)) * 0.5f;
	const float y = window_height_px - 150.f;										   // renderText measures y from the bottom
	renderText(FontId::PressStart2PRegular, text, x + 2.f, y - 2.f, scale, vec3(0.f)); // shadow
	renderText(FontId::PressStart2PRegular, text, x, y, scale, vec3(1.f, 0.2f, 0.2f)); // red, same as the biome lock warning
}

void RenderSystem::drawButtonPrompts()
{
	// row 0 is bottom row
	auto draw_row = [&](int row, const std::string &label, TEXTURE_ASSET_ID icon)
	{
		const float top = window_height_px - 56.f - row * 40.f;
		drawUIImage({24.f, top}, vec2(32.f), icon, {0.f, 0.f}, {1.f, 1.f});
		renderText(FontId::PressStart2PRegular, label, 68.f, window_height_px - top - 26.f, 0.3f, glm::vec3(1.f));
	};

	if (debugging.in_debug_mode)
	{
		const char *lines[] = {
			"[T] Debug mode",
			"[F] FPS counter",
			"[R] Restart",
			"[0] +10 of everything",
			"[J] Skip cutscene",
			"[K] Crow test cutscene",
			"[L] Test letter / tutorial finale",
			"[B] Bezier preview",
			"[N] End night",
			"[P] Switch day/night",
			"[Y] Toggle rain",
			"[U] Toggle wind",
			"[Z] Zoom",
			"[C] Lock camera",
		};
		const int count = sizeof(lines) / sizeof(lines[0]);
		for (int i = 0; i < count; i++)
		{
			const float y = 24.f + (count - 1 - i) * 20.f;
			renderText(FontId::PressStart2PRegular, lines[i], 24.f, y, 0.25f, glm::vec3(1.f, 1.f, 0.f));
		}
		return;
	}
	else if (prompt_holding_item)
	{
		draw_row(1, "Unequip", TEXTURE_ASSET_ID::PROMPT_KEY_Q);
		draw_row(0, "Place", TEXTURE_ASSET_ID::PROMPT_MOUSE_LEFT);
	}
	else
	{
		draw_row(1, "Open Inventory", TEXTURE_ASSET_ID::PROMPT_KEY_E);
		draw_row(0, "Shoo slimes", TEXTURE_ASSET_ID::PROMPT_MOUSE_RIGHT);
	}
}

void RenderSystem::drawSaveDialog()
{
	if (save_dialog == SaveDialogState::None)
		return;

	std::string title;
	std::string message;
	std::string second_line;
	std::string confirm_label;
	std::string cancel_label = "Cancel";

	const bool confirmation =
		save_dialog == SaveDialogState::ChooseTutorial ||
		save_dialog == SaveDialogState::ConfirmLoad ||
		save_dialog == SaveDialogState::ConfirmOverwrite ||
		save_dialog == SaveDialogState::ConfirmSaveAndReturnHome ||
		save_dialog == SaveDialogState::ConfirmReturnHomeWithoutSave;

	switch (save_dialog)
	{
	case SaveDialogState::ChooseTutorial:
		title = "Play Tutorial?";
		message = "Learn the basics before you begin,";
		second_line = "or skip straight to a new game.";
		cancel_label = "Skip";
		confirm_label = "Tutorial";
		break;

	case SaveDialogState::ConfirmLoad:
		title = "Load Game?";
		message = "Any unsaved progress will be lost.";
		confirm_label = "Load";
		break;

	case SaveDialogState::ConfirmOverwrite:
		title = "Overwrite Save?";
		message = "This will replace your existing";
		second_line = "save file.";
		confirm_label = "Overwrite";
		break;

	case SaveDialogState::ConfirmSaveAndReturnHome:
		title = "Save & Return Home?";
		message = "Save progress and return home.";
		second_line = "Any existing save will be replaced.";
		confirm_label = "OK";
		break;

	case SaveDialogState::ConfirmReturnHomeWithoutSave:
		title = "Return Home?";
		message = "Tutorial progress cannot be saved.";
		second_line = "Return home without saving?";
		confirm_label = "OK";
		break;

	case SaveDialogState::SaveSucceeded:
		title = "Game Saved!";
		message = "Your progress has been saved.";
		break;

	case SaveDialogState::SaveUnavailableInTutorial:
		title = "Cannot Save Yet";
		message = "Saving is unavailable during";
		second_line = "the tutorial. Finish or skip it first.";
		break;

	case SaveDialogState::LoadUnavailableInTutorial:
		title = "Cannot Load Yet";
		message = "Loading is unavailable during";
		second_line = "the tutorial. Finish or skip it first.";
		break;

	case SaveDialogState::SaveFailed:
		title = "Save Failed";
		message = "Could not save your progress.";
		second_line = "See the console for details.";
		break;

	case SaveDialogState::LoadFailed:
		title = "Load Failed";
		message = "Could not load the saved game.";
		second_line = "See the console for details.";
		break;

	case SaveDialogState::None:
		return;
	}

	// Panel
	const UIRect panel = getSaveDialogPanelRect();

	drawNineSliceUI(
		panel.position,
		panel.size,
		TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
		NineSliceBorder{56.f, 56.f, 56.f, 56.f},
		NineSliceBorder{28.f, 28.f, 28.f, 28.f});

	// Main Body
	const glm::vec3 text_color(0.3f, 0.2f, 0.1f);
	const float text_x = panel.position.x + 48.f;

	// renderText uses Y measured from the bottom of the screen.
	renderText(
		FontId::PressStart2PRegular,
		title,
		text_x,
		window_height_px - (panel.position.y + 68.f),
		0.5f,
		text_color);

	renderText(
		FontId::PressStart2PRegular,
		message,
		text_x,
		window_height_px - (panel.position.y + 120.f),
		0.3f,
		text_color);

	if (!second_line.empty())
	{
		renderText(
			FontId::PressStart2PRegular,
			second_line,
			text_x,
			window_height_px - (panel.position.y + 150.f),
			0.3f,
			text_color);
	}

	// Button
	const int button_count = confirmation ? 2 : 1;

	for (int index = 0; index < button_count; ++index)
	{
		const UIRect button = getSaveDialogButtonRect(index, confirmation);

		const bool cancel_button = confirmation && index == 0;
		const bool overwrite_button =
			save_dialog == SaveDialogState::ConfirmOverwrite &&
			index == 1;

		std::string label;
		if (cancel_button)
			label = cancel_label;
		else if (confirmation)
			label = confirm_label;
		else
			label = "OK";

		TEXTURE_ASSET_ID texture = TEXTURE_ASSET_ID::UI_BTN_GREEN;

		if (cancel_button)
			texture = TEXTURE_ASSET_ID::UI_BTN_PAPER;
		else if (overwrite_button)
			texture = TEXTURE_ASSET_ID::UI_BTN_RED;

		glm::vec3 button_text_color = cancel_button
										  ? glm::vec3(0.4f, 0.3f, 0.2f) // Brown
										  : glm::vec3(1.f, 0.9f, 0.9f); // White

		if (save_dialog_hovered == index)
		{
			button_text_color = cancel_button
									? glm::vec3(0.2f, 0.1f, 0.1f)  // Black
									: glm::vec3(0.9f, 0.9f, 0.1f); // White
		}

		drawUIButton(
			button.position, button.size,
			label, 0.35f, button_text_color,
			FontId::PressStart2PRegular, texture,
			NineSliceBorder{24.f, 24.f, 24.f, 32.f},
			NineSliceBorder{16.f, 16.f, 16.f, 20.f});
	}
}

void RenderSystem::drawEvaluationLetter()
{
	const UIRect panel = getEvaluationLetterPanelRect();
	const UIRect close_button = getEvaluationLetterCloseRect();
	const float scale = panel.size.x / 640.f;

	const vec3 ink = {0.25f, 0.2f, 0.15f};

	drawUIRect(
		{0.f, 0.f},
		vec2(window_width_px, window_height_px),
		{0.f, 0.f, 0.f, 0.65f});

	drawNineSliceUI(
		panel.position, panel.size,
		TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
		NineSliceBorder{56.f, 56.f, 56.f, 56.f},
		NineSliceBorder{24.f * scale, 24.f * scale, 24.f * scale, 24.f * scale});

	renderText(
		FontId::PressStart2PRegular,
		"Farm Evaluation",
		panel.position.x + 40.f * scale,
		window_height_px - (panel.position.y + 80.f * scale),
		0.7f,
		ink);

	const auto draw_line = [&](const std::string &text, float top)
	{
		renderText(
			FontId::PixelifyRegular, text,
			panel.position.x + 40.f * scale,
			window_height_px - (panel.position.y + top * scale),
			0.6f * scale, ink);
	};

	const auto draw_star = [&](const int rate, float top)
	{
		drawRatingStars(rate,
						panel.position + vec2(360.f * scale, (top - 25.6f + 4.f) * scale), scale);
	};

	// draw_line("Farm Evaluation", 60.f);

	for (size_t i = 0; i < evaluation_letter_lines.size(); ++i)
	{
		const float top = 125.f + static_cast<float>(i) * 44.f;

		draw_line(evaluation_letter_lines[i], top);
		draw_star(evaluation_letter_ratings[i], top);
	}

	if (!evaluation_letter_grade.empty())
	{
		const vec3 grade_red = {0.8f, 0.12f, 0.12f};

		renderText(
			FontId::PressStart2PRegular,
			evaluation_letter_grade,
			panel.position.x + 540.f * scale,
			window_height_px - (panel.position.y + 320.f * scale),
			1.5f * scale, grade_red);
	}

	drawUIButton(
		close_button.position, close_button.size,
		"Close", 0.5f * scale, ink,
		FontId::PixelifyRegular, TEXTURE_ASSET_ID::UI_BTN_PAPER,
		NineSliceBorder{24.f, 24.f, 24.f, 32.f},
		NineSliceBorder{12.f * scale, 12.f * scale, 12.f * scale, 16.f * scale});
}

/* Crow */
void RenderSystem::setCrowDialogueText(const std::string &text)
{
	if (text != dialogue_text || text.empty())
		crow_dialogue.reset();
	dialogue_text = text;
}

void RenderSystem::updateCrowDialogue()
{
	std::array<float, 256> advances = {};
	const auto font = m_fonts.find(FontId::PixelifyRegular);
	if (font == m_fonts.end())
		return;
	for (const auto &entry : font->second.characters)
		advances[static_cast<unsigned char>(entry.first)] = (entry.second.Advance >> 6) * 0.6f;
	crow_dialogue.update(dialogue_text, getCrowDialogueBodyRect().size.x, advances);
}

bool RenderSystem::advanceCrowDialoguePage()
{
	updateCrowDialogue();
	return crow_dialogue.advance();
}

// darker than the world element colours so they read on the paper panel
static bool rich_colour(const std::string &name, vec3 &out)
{
	if (name == "red") out = {0.8f, 0.15f, 0.1f};
	else if (name == "yellow") out = {0.8f, 0.55f, 0.f};  // gold, real yellow vanishes on paper
	else if (name == "blue") out = {0.15f, 0.4f, 0.85f};
	else if (name == "white") out = {0.45f, 0.6f, 0.75f}; // icy, real white vanishes on paper
	else if (name == "black") out = {0.3f, 0.1f, 0.4f};
	else if (name == "green") out = {0.2f, 0.55f, 0.2f};
	else return false;
	return true;
}

struct RichIcon
{
	TEXTURE_ASSET_ID texture;
	vec2 size;
};

static bool rich_icon(const std::string &name, RichIcon &out)
{
	const vec2 BAG = {26.f, 30.f};    // same as the lock's seed bag
	const vec2 PROMPT = {30.f, 30.f}; // the bottom-left button prompt art is square
	static const std::unordered_map<std::string, RichIcon> icons = {
		{"seed_red", {TEXTURE_ASSET_ID::SEED_BAG_RED, BAG}},
		{"seed_yellow", {TEXTURE_ASSET_ID::SEED_BAG_YELLOW, BAG}},
		{"seed_blue", {TEXTURE_ASSET_ID::SEED_BAG_BLUE, BAG}},
		{"seed_white", {TEXTURE_ASSET_ID::SEED_BAG_WHITE, BAG}},
		{"potion_red", {TEXTURE_ASSET_ID::POTION_RED, BAG}},
		{"potion_yellow", {TEXTURE_ASSET_ID::POTION_YELLOW, BAG}},
		{"potion_blue", {TEXTURE_ASSET_ID::POTION_BLUE, BAG}},
		{"potion_white", {TEXTURE_ASSET_ID::POTION_WHITE, BAG}},
		{"potion_black", {TEXTURE_ASSET_ID::POTION_BLACK, BAG}},
		{"potion_green", {TEXTURE_ASSET_ID::POTION_GREEN, BAG}},
		{"key_q", {TEXTURE_ASSET_ID::PROMPT_KEY_Q, PROMPT}},
		{"key_e", {TEXTURE_ASSET_ID::PROMPT_KEY_E, PROMPT}},
		{"left_click", {TEXTURE_ASSET_ID::PROMPT_MOUSE_LEFT, PROMPT}},
		{"right_click", {TEXTURE_ASSET_ID::PROMPT_MOUSE_RIGHT, PROMPT}},
	};
	const auto it = icons.find(name);
	if (it == icons.end())
		return false;
	out = it->second;
	return true;
}

void RenderSystem::drawRichLine(const std::string &line, float x, float baseline, float scale, FontId font,
                                vec3 base_colour, vec3 &colour, bool draw)
{
	size_t pos = 0;
	while (pos < line.size())
	{
		if (line[pos] == '[')
		{
			const size_t close = line.find(']', pos);
			if (close != std::string::npos)
			{
				const std::string tag = line.substr(pos + 1, close - pos - 1);
				pos = close + 1;
				RichIcon icon;
				if (tag == "/")
					colour = base_colour; // back to normal
				else if (tag.rfind("icon:", 0) == 0 && rich_icon(tag.substr(5), icon))
				{
					if (draw)
						drawUIImage({x, baseline - icon.size.y + 6.f}, icon.size, icon.texture, {0.f, 0.f}, {1.f, 1.f});
					x += CrowDialogue::ICON_WIDTH;
				}
				else if (tag.rfind("key:", 0) == 0)
				{
					if (draw)
						drawKeyBadge({x + 14.f, baseline - 10.f}, tag.substr(4), 26.f, glm::vec4(1.f));
					x += CrowDialogue::ICON_WIDTH;
				}
				else
					rich_colour(tag, colour); // unknown tags are just skipped
				continue;
			}
		}
		// plain text up to the next tag
		size_t next = line.find('[', pos + 1);
		if (next == std::string::npos)
			next = line.size();
		const std::string run = line.substr(pos, next - pos);
		if (draw)
			renderText(font, run, x, window_height_px - baseline, scale, colour);
		x += text_width(font, run, scale);
		pos = next;
	}
}

void RenderSystem::drawCrowDialogue()
{
	updateCrowDialogue();
	if (dialogue_text.empty())
		return;

	const UIRect panel = getCrowDialoguePanelRect();
	const UIRect name = getCrowDialogueNameRect();
	const UIRect body = getCrowDialogueBodyRect();
	const UIRect skip = getCrowDialogueSkipRect();
	const UIRect arrow = getCrowDialogueArrowRect();
	const glm::vec3 brown(0.3f, 0.2f, 0.1f);
	const NineSliceBorder button_source{24.f, 24.f, 24.f, 32.f};
	const NineSliceBorder button_display{16.f, 16.f, 16.f, 20.f};

	// Panel
	drawNineSliceUI(panel.position, panel.size, TEXTURE_ASSET_ID::UI_PANEL_PLAIN,
					NineSliceBorder{56.f, 56.f, 56.f, 56.f},
					NineSliceBorder{28.f, 28.f, 28.f, 28.f});

	// Nametag
	drawUIButton(name.position, name.size, "Crow", 0.6f, glm::vec3(1.f),
				 FontId::PixelifyRegular, TEXTURE_ASSET_ID::UI_BTN_WOOD, button_source, button_display);

	// Skip Button
	if (show_crow_dialogue_skip)
		drawUIButton(skip.position, skip.size, "Skip", 0.6f, brown,
					 FontId::PixelifyRegular, TEXTURE_ASSET_ID::UI_BTN_PAPER, button_source, button_display);

	// Dialogue
	const auto font = m_fonts.find(FontId::PixelifyRegular);
	if (font != m_fonts.end())
	{
		float ascent = 0.f;
		float descent = 0.f;
		for (const auto &entry : font->second.characters)
		{
			ascent = std::max(ascent, entry.second.Bearing.y * 0.6f);
			descent = std::max(descent, (entry.second.Size.y - entry.second.Bearing.y) * 0.6f);
		}
		const float line_height = body.size.y / CrowDialogue::LINES_PER_PAGE;
		const float first_baseline = body.position.y + (line_height - ascent - descent) * 0.5f + ascent;
		const auto &lines = crow_dialogue.lines();
		const size_t first = crow_dialogue.firstLine();
		vec3 colour = brown;
		for (size_t line = 0; line < lines.size() && line < first + CrowDialogue::LINES_PER_PAGE; ++line)
		{
			const bool on_page = line >= first;
			const float baseline = first_baseline + (on_page ? line - first : 0) * line_height;
			drawRichLine(lines[line], body.position.x, baseline, 0.6f, FontId::PixelifyRegular, brown, colour, on_page);
		}
	}

	// Click
	renderText(FontId::PixelifyRegular, "Click", arrow.position.x,
			   window_height_px - (arrow.position.y + arrow.size.y), 0.6f, brown);
}

void RenderSystem::drawGuidePointer()
{
	if (!guide_visible)
		return;

	const vec2 SIZE = {80.f, 80.f}; 
	const float BOUNCE = 12.f;    
	const float SPEED = 6.f;      
	const vec3 GREEN = {0.4f, 1.f, 0.4f};

	vec2 from = vec2(window_width_px, window_height_px) * 0.5f - guide_centre;
	from = glm::length(from) > 1.f ? glm::normalize(from) : vec2(0.7071f);

	// tip bobs towards and away from the target 
	const float bob = (0.5f + 0.5f * std::sin((float)glfwGetTime() * SPEED)) * BOUNCE;
	const vec2 tip = guide_centre + from * (guide_radius + bob);
	const vec2 centre = tip + from * glm::length(SIZE) * 0.5f; 

	const vec2 dir = -from;
	const float angle = std::atan2(dir.y, dir.x) - std::atan2(-1.f, -1.f);

	// white outline
	const float OUTLINE = 3.f;
	const vec2 nudges[8] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7f, 0.7f}, {-0.7f, 0.7f}, {0.7f, -0.7f}, {-0.7f, -0.7f}};
	for (vec2 n : nudges)
		drawUIImage(centre - SIZE * 0.5f + n * OUTLINE, SIZE, TEXTURE_ASSET_ID::GUIDE_CURSOR,
					{0.f, 0.f}, {1.f / 3.f, 1.f}, glm::vec4(2.f, 2.f, 2.f, 1.f), angle);

	drawUIImage(centre - SIZE * 0.5f, SIZE, TEXTURE_ASSET_ID::GUIDE_CURSOR,
				{0.f, 0.f}, {1.f / 3.f, 1.f}, glm::vec4(GREEN, 1.f), angle);
}

void RenderSystem::drawEaterArrows()
{
	const float ARROW_SIZE = 40.f;
	const float EDGE_MARGIN = 40.f;
	const vec2 screen_size = vec2(window_width_px, window_height_px);
	if (registry.players.entities.empty())
		return;
	const vec2 player_pos = registry.motions.get(registry.players.entities.front()).position;

	for (Entity e : registry.plantEaters.entities)
	{
		const EaterState state = registry.plantEaters.get(e).state;
		if (state != EaterState::MOVING && state != EaterState::EATING)
			continue;

		const vec2 slime_pos = registry.motions.get(e).position;
		const vec2 offset = glm::abs(slime_pos - camera_position);
		if (offset.x < screen_size.x * 0.5f && offset.y < screen_size.y * 0.5f)
			continue;

		float s;
		const vec2 screen_pos = worldToScreen(slime_pos, s);
		const vec2 arrow_pos = glm::clamp(screen_pos, vec2(EDGE_MARGIN), screen_size - EDGE_MARGIN);

		const vec2 dir = slime_pos - player_pos;
		drawUIImage(arrow_pos - vec2(ARROW_SIZE * 0.5f), vec2(ARROW_SIZE), TEXTURE_ASSET_ID::ARROW,
					{0.f, 0.f}, {1.f, 1.f}, glm::vec4(1.f), std::atan2(dir.y, dir.x));
	}
}
