#include "decoration_system.hpp"

#include "common.hpp"
#include "render_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "world_init.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace
{
enum class PlacementMode
{
	SINGLE,
	LINE,
	TORCH
};

struct DecorationDefinition
{
	TEXTURE_ASSET_ID texture;
	vec2 size;
	vec2 held_size;
	vec2 collider_size;
	vec2 collider_offset;
	vec2 sprite_offset;
	bool solid;
	PlacementMode placement_mode;
	RENDER_LAYER render_layer;
};

DecorationDefinition getDecorationDefinition(DecorationType type)
{
	switch (type)
	{
	case DecorationType::FENCE:
		return {TEXTURE_ASSET_ID::WOOD_FENCE, {ground_tile_size, ground_tile_size},
				{24.f, 24.f},
				{ground_tile_size, ground_tile_size}, {0.f, 0.f}, {0.f, 0.f}, true,
				PlacementMode::LINE, RENDER_LAYER::WORLD};
	case DecorationType::FENCE_GATE:
		return {TEXTURE_ASSET_ID::FENCE_GATE, {2.f * ground_tile_size, ground_tile_size},
				{48.f, 24.f},
				{2.f * ground_tile_size, ground_tile_size}, {0.f, 0.f}, {0.f, 0.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::WOOD_PATH:
		return {TEXTURE_ASSET_ID::WOOD_PATH, {ground_tile_size, ground_tile_size},
				{24.f, 24.f},
				{ground_tile_size, ground_tile_size}, {0.f, 0.f}, {0.f, 0.f}, false,
				PlacementMode::LINE, RENDER_LAYER::GROUND};
	case DecorationType::TORCH:
		return {TEXTURE_ASSET_ID::TORCH_RED, {24.f, 34.f},
				{24.f, 34.f},
				{24.f, 34.f}, {0.f, 0.f}, {0.f, 0.f}, false,
				PlacementMode::TORCH, RENDER_LAYER::WORLD};
	case DecorationType::BED:
		return {TEXTURE_ASSET_ID::BED, {72.f, 108.f},
				{48.f, 64.f},
				{72.f, 108.f}, {0.f, 0.f}, {0.f, 0.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::GROUND};
	case DecorationType::STONE_POT:
		return {TEXTURE_ASSET_ID::STONE_POT, {48.f, 48.f}, 
				{36.f, 36.f},
				{48.f, 48.f}, {0.f, 0.f}, {0.f, 0.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::CHRISTMAS_TREE:
		return {TEXTURE_ASSET_ID::CHRISTMAS_TREE, {144.f, 168.f},
				{64.f, 64.f},
				{108.f, 48.f}, {0.f, 0.f}, {0.f, -72.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::WOOD_BENCH:
		return {TEXTURE_ASSET_ID::WOOD_BENCH, {84.f, 60.f},
				{48.f, 32.f},
				{84.f, 36.f}, {0.f, 0.f}, {0.f, -12.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::PICNIC_BASKET:
		return {TEXTURE_ASSET_ID::PICNIC_BASKET, {36.f, 36.f},
				{36.f, 36.f},
				{36.f, 36.f}, {0.f, 0.f}, {0.f, 0.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::PICNIC_BLANKET:
		return {TEXTURE_ASSET_ID::PICNIC_BLANKET, {144.f, 144.f},
				{60.f, 60.f},
				{144.f, 144.f}, {0.f, 0.f}, {0.f, 0.f}, false,
				PlacementMode::SINGLE, RENDER_LAYER::GROUND};
	case DecorationType::STONE_BENCH:
		return {TEXTURE_ASSET_ID::STONE_BENCH, {84.f, 60.f}, 
				{48.f, 32.f},
				{84.f, 36.f}, {0.f, 0.f}, {0.f, -12.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::PRAYER_STATUE:
		return {TEXTURE_ASSET_ID::PRAYER_STATUE, {108.f, 168.f}, 
				{64.f, 64.f},
				{108.f, 48.f}, {0.f, 0.f}, {0.f, -60.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::POND:
		return {TEXTURE_ASSET_ID::POND, {96.f, 96.f}, 
				{36.f, 36.f},
				{96.f, 96.f}, {0.f, 0.f}, {0.f, 0.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::GROUND};
	case DecorationType::BIRDHOUSE:
		return {TEXTURE_ASSET_ID::BIRDHOUSE, {48.f, 96.f},
				{24.f, 48.f},
				{24.f, 24.f}, {0.f, 0.f}, {0.f, -36.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::FLOATING_CRYSTAL:
		return {TEXTURE_ASSET_ID::FLOATING_CRYSTAL, {72.f, 96.f},
				{48.f, 48.f},
				{60.f, 48.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::FROG_STATUE:
		return {TEXTURE_ASSET_ID::FROG_STATUE, {72.f, 72.f},
				{48.f, 48.f},
				{72.f, 36.f}, {0.f, 0.f}, {0.f, -12.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::ORB_MAN_STATUE:
		return {TEXTURE_ASSET_ID::ORB_MAN_STATUE, {96.f, 96.f},
				{48.f, 48.f},
				{96.f, 48.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::BANNER_CROW:
		return {TEXTURE_ASSET_ID::BANNER_CROW, {72.f, 72.f}, 
				{36.f, 36.f},
				{36.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::BANNER_CRYSTAL:
		return {TEXTURE_ASSET_ID::BANNER_CRYSTAL, {72.f, 72.f}, 
				{36.f, 36.f},
				{36.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::BANNER_HEART:
		return {TEXTURE_ASSET_ID::BANNER_HEART, {72.f, 72.f}, 
				{36.f, 36.f},
				{36.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::BANNER_MUSHROOM:
		return {TEXTURE_ASSET_ID::BANNER_MUSHROOM, {72.f, 72.f}, 
				{36.f, 36.f},
				{36.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::BANNER_SPACE:
		return {TEXTURE_ASSET_ID::BANNER_SPACE, {72.f, 72.f}, 
				{36.f, 36.f},
				{36.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::BANNER_SQUID:
		return {TEXTURE_ASSET_ID::BANNER_SQUID, {72.f, 72.f}, 
				{36.f, 36.f},
				{36.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::CRYSTAL_BALL:
		return {TEXTURE_ASSET_ID::CRYSTAL_BALL, {60.f, 60.f}, 
				{36.f, 36.f},
				{36.f, 18.f}, {0.f, 0.f}, {0.f, -18.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::CRYSTAL_SHELF:
		return {TEXTURE_ASSET_ID::CRYSTAL_SHELF, {72.f, 72.f}, 
				{36.f, 36.f},
				{60.f, 24.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::RUNE_STONE:
		return {TEXTURE_ASSET_ID::RUNE_STONE, {60.f, 96.f}, 
				{36.f, 36.f},
				{36.f, 36.f}, {0.f, 0.f}, {0.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::THRONE:
		return {TEXTURE_ASSET_ID::THRONE, {72.f, 108.f}, 
				{36.f, 36.f},
				{60.f, 36.f}, {0.f, 0.f}, {0.f, -36.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::WELL:
		return {TEXTURE_ASSET_ID::WELL, {108.f, 108.f}, 
				{36.f, 36.f},
				{84.f, 48.f}, {0.f, 0.f}, {8.f, -24.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::SILVER_FIRE_TROPHY:
		return {TEXTURE_ASSET_ID::SILVER_FIRE_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::SILVER_ICE_TROPHY:
		return {TEXTURE_ASSET_ID::SILVER_ICE_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::SILVER_LIGHTNING_TROPHY:
		return {TEXTURE_ASSET_ID::SILVER_LIGHTNING_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::SILVER_WATER_TROPHY:
		return {TEXTURE_ASSET_ID::SILVER_WATER_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::GOLD_FIRE_TROPHY:
		return {TEXTURE_ASSET_ID::GOLD_FIRE_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::GOLD_ICE_TROPHY:
		return {TEXTURE_ASSET_ID::GOLD_ICE_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::GOLD_LIGHTNING_TROPHY:
		return {TEXTURE_ASSET_ID::GOLD_LIGHTNING_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::GOLD_WATER_TROPHY:
		return {TEXTURE_ASSET_ID::GOLD_WATER_TROPHY, {48.f, 48.f}, 
				{36.f, 36.f},
				{42.f, 36.f}, {0.f, 0.f}, {0.f, -6.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	case DecorationType::FINAL_TROPHY:
		return {TEXTURE_ASSET_ID::FINAL_TROPHY, {72.f, 108.f}, 
				{36.f, 48.f},
				{72.f, 48.f}, {0.f, 0.f}, {0.f, -30.f}, true,
				PlacementMode::SINGLE, RENDER_LAYER::WORLD};
	}
	return {TEXTURE_ASSET_ID::WOOD_FENCE, {ground_tile_size, ground_tile_size},
			{24.f, 24.f},
			{ground_tile_size, ground_tile_size}, {0.f, 0.f}, {0.f, 0.f}, true,
			PlacementMode::SINGLE, RENDER_LAYER::WORLD};
}

TEXTURE_ASSET_ID torchTexture(Element element)
{
	switch (element)
	{
	case Element::FIRE:
		return TEXTURE_ASSET_ID::TORCH_RED;
	case Element::ICE:
		return TEXTURE_ASSET_ID::TORCH_WHITE;
	case Element::WATER:
		return TEXTURE_ASSET_ID::TORCH_BLUE;
	case Element::LIGHTNING:
		return TEXTURE_ASSET_ID::TORCH_YELLOW;
	default:
		return TEXTURE_ASSET_ID::TORCH_RED;
	}
}

vec2 decorationSize(DecorationType type)
{
	return getDecorationDefinition(type).collider_size;
}

vec2 decorationPlacementPosition(DecorationType type, vec2 position)
{
	if (type != DecorationType::FENCE_GATE)
		return position;

	ivec2 tile = ivec2(glm::floor((position - world_bounds.min) / ground_tile_size));
	tile.x = glm::clamp(tile.x, 0, garden_columns - 2);
	tile.y = glm::clamp(tile.y, 0, garden_rows - 1);
	return world_bounds.min + (vec2(tile) + vec2(1.f, 0.5f)) * ground_tile_size;
}

ivec2 decorationFrameForConnections(std::uint8_t connections)
{
	const bool north = (connections & Fence::NORTH) != 0;
	const bool east = (connections & Fence::EAST) != 0;
	const bool south = (connections & Fence::SOUTH) != 0;
	const bool west = (connections & Fence::WEST) != 0;

	const int row = north ? (south ? 1 : 2) : (south ? 0 : 3);
	const int column = west ? (east ? 2 : 3) : (east ? 1 : 0);
	return {column, row};
}

ivec2 pathFrameForConnections(std::uint8_t connections)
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

std::uint8_t limitPathConnections(std::uint8_t connections)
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
}

Entity DecorationSystem::createDecoration(RenderSystem *renderer, DecorationType type,
										  vec2 position, Element element)
{
	if (type == DecorationType::TORCH)
		return createTorch(renderer, position, element, false).first;

	const DecorationDefinition def = getDecorationDefinition(type);
	Entity entity = createSprite(renderer, position, def.size, def.texture, def.render_layer);
	registry.colliders.insert(entity, {def.collider_size, def.collider_offset});
	if (def.solid)
		registry.solids.emplace(entity);
	registry.objects.emplace(entity, Object{true, def.solid});
	registry.placedDecorations.emplace(entity, PlacedDecoration{type});
	registry.motions.get(entity).sprite_offset = def.sprite_offset;
	registry.heights.emplace(entity);

	if (type == DecorationType::FENCE)
	{
		registry.fences.emplace(entity);
		Animation &animation = registry.animations.emplace(entity);
		animation.columns = 4;
		animation.rows = 4;
		animation.row = 3;
	}
	else if (type == DecorationType::FENCE_GATE)
	{
		registry.fenceGates.emplace(entity);
		Animation &animation = registry.animations.emplace(entity);
		animation.columns = 1;
		animation.rows = 4;
		animation.row = 3;
	}
	else if (type == DecorationType::WOOD_PATH)
	{
		registry.decoPaths.emplace(entity);
		Animation &animation = registry.animations.emplace(entity);
		animation.columns = 4;
		animation.rows = 4;
		animation.row = 1;
	}

	return entity;
}

std::pair<Entity, Entity> DecorationSystem::createTorch(RenderSystem *renderer,
														vec2 position, Element element,
														bool follows_player)
{
	const vec2 torch_position = position + (follows_player ? vec2(20.f, -8.f) : vec2(0.f));
	Entity torch = createSprite(renderer, torch_position, {24.f, 34.f},
								torchTexture(element), RENDER_LAYER::WORLD);

	Animation &animation = registry.animations.emplace(torch);
	animation.columns = 1;
	animation.rows = 8;
	animation.segments.push_back({{0, 1, 2, 3, 4, 5, 6, 7}, 100.f, true});
	animation.play = true;

	Entity glow = createSprite(renderer, torch_position, {420.f, 420.f},
							   TEXTURE_ASSET_ID::GRASS, RENDER_LAYER::LIGHT);
	registry.renderRequests.get(glow).used_effect = EFFECT_ASSET_ID::TORCH;

	registry.torches.emplace(torch, Torch{element, !follows_player});
	registry.torches.emplace(glow, Torch{element, !follows_player});
	if (!follows_player)
		registry.placedDecorations.emplace(torch, PlacedDecoration{DecorationType::TORCH});

	return {torch, glow};
}

void DecorationSystem::beginLinePlacement(ivec2 start_tile)
{
	line_drag_start_tile = start_tile;
	line_placement_dragging = true;
}

void DecorationSystem::endLinePlacement()
{
	line_placement_dragging = false;
	clearLinePreview();
}

void DecorationSystem::clearLinePreview()
{
	for (Entity preview : line_placement_previews)
		registry.remove_all_components_of(preview);
	line_placement_previews.clear();
}

void DecorationSystem::clearHeldDecorationPreview()
{
	if (held_decoration_preview.has_value())
		registry.remove_all_components_of(held_decoration_preview.value());
	held_decoration_preview.reset();
}

void DecorationSystem::clearSingleDecorationPreview()
{
	if (single_decoration_preview.has_value())
		registry.remove_all_components_of(single_decoration_preview.value());
	single_decoration_preview.reset();
}

void DecorationSystem::clearTorchPlacementPreview()
{
	if (torch_placement_preview.has_value())
		registry.remove_all_components_of(torch_placement_preview.value());
	torch_placement_preview.reset();
}

void DecorationSystem::clearPlacementPreview()
{
	line_placement_dragging = false;
	clearLinePreview();
	clearHeldDecorationPreview();
	clearSingleDecorationPreview();
	clearTorchPlacementPreview();
}

std::vector<vec2> DecorationSystem::getLinePositions(
	int available_count, vec2 target_position, vec2 clamped_target_position) const
{
	std::vector<vec2> positions;
	if (available_count <= 0)
		return positions;

	const ivec2 clamped_target_tile = ivec2(glm::floor(
		(clamped_target_position - world_bounds.min) / ground_tile_size));
	ivec2 target_tile = ivec2(glm::floor(
		(target_position - world_bounds.min) / ground_tile_size));
	target_tile.x = glm::clamp(target_tile.x, 0, garden_columns - 1);
	target_tile.y = glm::clamp(target_tile.y, 0, garden_rows - 1);

	const ivec2 start_tile = line_placement_dragging
								 ? line_drag_start_tile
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
	const int tile_count = std::min(std::abs(end_axis - start_axis) + 1, available_count);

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

bool DecorationSystem::canPlaceLine(DecorationType type,
									const std::vector<vec2> &positions,
									int available_count,
									const PlacementCheck &can_place_obstacle) const
{
	if (getDecorationDefinition(type).placement_mode != PlacementMode::LINE ||
		positions.empty() || available_count < static_cast<int>(positions.size()))
	{
		return false;
	}

	for (vec2 position : positions)
	{
		if (!can_place_obstacle(position, decorationSize(type)))
			return false;
	}

	return true;
}

bool DecorationSystem::canPlaceTorch(vec2 position, std::optional<Entity> held_torch,
									 const PlacementCheck &can_place_obstacle) const
{
	if (!held_torch || !can_place_obstacle(position, decorationSize(DecorationType::TORCH)))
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

void DecorationSystem::updatePlacementPreview(
	RenderSystem *renderer, std::optional<DecorationType> type,
	int available_count, bool ring_open, bool in_garden, bool has_valid_torch_target,
	vec2 player_position, vec2 player_scale, vec2 line_target_position,
	vec2 clamped_line_target_position, vec2 torch_target_position,
	std::optional<Entity> held_torch, const PlacementCheck &can_place_obstacle)
{
	if (!type || ring_open || available_count <= 0 || !in_garden)
	{
		clearPlacementPreview();
		return;
	}

	if (*type == DecorationType::TORCH)
	{
		clearLinePreview();
		clearHeldDecorationPreview();
		clearSingleDecorationPreview();
		if (!held_torch || !registry.motions.has(held_torch.value()))
		{
			clearTorchPlacementPreview();
			return;
		}

		if (!torch_placement_preview.has_value() ||
			!registry.motions.has(torch_placement_preview.value()))
		{
			torch_placement_preview = createPreviewEntity(held_torch.value(), torch_target_position);
		}

		const Entity preview = torch_placement_preview.value();
		registry.motions.get(preview).position = torch_target_position;
		registry.previewPlacement.get(preview).can_place =
			has_valid_torch_target &&
			canPlaceTorch(torch_target_position, held_torch, can_place_obstacle);

		if (!registry.animations.has(preview))
			registry.animations.emplace(preview);
		Animation &animation = registry.animations.get(preview);
		animation.columns = 1;
		animation.rows = 8;
		animation.row = 0;
		animation.play = false;
		registry.motions.get(preview).scale = registry.motions.get(held_torch.value()).scale;
		registry.renderRequests.get(preview).used_texture =
			registry.renderRequests.get(held_torch.value()).used_texture;
		return;
	}

	clearTorchPlacementPreview();
	const DecorationDefinition definition = getDecorationDefinition(*type);
	if (definition.placement_mode == PlacementMode::SINGLE)
	{
		clearLinePreview();
		const vec2 placement_position =
			decorationPlacementPosition(*type, torch_target_position);
		if (!single_decoration_preview.has_value() ||
			!registry.motions.has(single_decoration_preview.value()))
		{
			single_decoration_preview = createSprite(
				renderer, placement_position, definition.size, definition.texture,
				definition.render_layer);
			registry.previewPlacement.emplace(single_decoration_preview.value());
		}

		const Entity preview = single_decoration_preview.value();
		if (*type == DecorationType::FENCE_GATE)
		{
			Animation &animation = registry.animations.has(preview)
									   ? registry.animations.get(preview)
									   : registry.animations.emplace(preview);
			animation.columns = 1;
			animation.rows = 4;
			animation.row = 3;
		}
		else if (registry.animations.has(preview))
		{
			registry.animations.remove(preview);
		}

		registry.motions.get(preview).position = placement_position;
		registry.motions.get(preview).scale = definition.size;
		registry.motions.get(preview).sprite_offset = definition.sprite_offset;
		registry.renderRequests.get(preview).used_texture = definition.texture;
		registry.renderRequests.get(preview).layer = definition.render_layer;
		registry.previewPlacement.get(preview).can_place =
			can_place_obstacle(placement_position, definition.collider_size);

		if (!held_decoration_preview.has_value() ||
			!registry.motions.has(held_decoration_preview.value()))
		{
			held_decoration_preview = createSprite(
				renderer, {0.f, 0.f}, definition.held_size, definition.texture,
				RENDER_LAYER::PLAYER);
		}
		Motion &held_motion = registry.motions.get(held_decoration_preview.value());
		held_motion.position =
			player_position + vec2(0.f, -glm::abs(player_scale.y) / 2.f - 12.f);
		held_motion.scale = definition.held_size;
		registry.renderRequests.get(held_decoration_preview.value()).used_texture =
			definition.texture;
		if (*type == DecorationType::FENCE_GATE)
		{
			Animation &animation = registry.animations.has(held_decoration_preview.value())
									   ? registry.animations.get(held_decoration_preview.value())
									   : registry.animations.emplace(held_decoration_preview.value());
			animation.columns = 1;
			animation.rows = 4;
			animation.row = 3;
		}
		else if (registry.animations.has(held_decoration_preview.value()))
		{
			registry.animations.remove(held_decoration_preview.value());
		}
		return;
	}

	clearSingleDecorationPreview();
	const TEXTURE_ASSET_ID texture = definition.texture;
	const int preview_row = *type == DecorationType::FENCE ? 3 : 1;
	if (!held_decoration_preview.has_value() ||
		!registry.motions.has(held_decoration_preview.value()))
	{
		held_decoration_preview = createSprite(
			renderer, {0.f, 0.f}, definition.held_size, texture, RENDER_LAYER::PLAYER);
	}
	if (!registry.animations.has(held_decoration_preview.value()))
	{
		Animation &animation = registry.animations.emplace(held_decoration_preview.value());
		animation.columns = 4;
		animation.rows = 4;
	}

	Motion &held_motion = registry.motions.get(held_decoration_preview.value());
	held_motion.position = player_position + vec2(0.f, -glm::abs(player_scale.y) / 2.f - 12.f);
	held_motion.scale = definition.held_size;
	registry.renderRequests.get(held_decoration_preview.value()).used_texture = texture;
	Animation &held_animation = registry.animations.get(held_decoration_preview.value());
	held_animation.direction = 0;
	held_animation.row = preview_row;

	const std::vector<vec2> positions = getLinePositions(
		available_count, line_target_position, clamped_line_target_position);
	while (line_placement_previews.size() > positions.size())
	{
		registry.remove_all_components_of(line_placement_previews.back());
		line_placement_previews.pop_back();
	}

	while (line_placement_previews.size() < positions.size())
	{
		Entity preview = createSprite(
			renderer, {0.f, 0.f}, {ground_tile_size, ground_tile_size},
			texture, RENDER_LAYER::WORLD);
		Animation &animation = registry.animations.emplace(preview);
		animation.columns = 4;
		animation.rows = 4;
		registry.previewPlacement.emplace(preview);
		line_placement_previews.push_back(preview);
	}

	const bool can_place_line = canPlaceLine(
		*type, positions, available_count, can_place_obstacle);
	for (std::size_t i = 0; i < positions.size(); ++i)
	{
		const Entity preview = line_placement_previews[i];
		registry.motions.get(preview).position = positions[i];
		registry.renderRequests.get(preview).used_texture = texture;
		registry.renderRequests.get(preview).layer = definition.render_layer;
		Animation &animation = registry.animations.get(preview);
		animation.direction = 0;
		animation.row = preview_row;
		registry.previewPlacement.get(preview).can_place = can_place_line;
	}
}

int DecorationSystem::placeLine(RenderSystem *renderer, DecorationType type,
								const std::vector<vec2> &positions, int available_count,
								const PlacementCheck &can_place_obstacle)
{
	if (!canPlaceLine(type, positions, available_count, can_place_obstacle))
		return 0;

	for (vec2 position : positions)
		createDecoration(renderer, type, position);
	refreshConnections();
	return static_cast<int>(positions.size());
}

bool DecorationSystem::isSinglePlaceable(DecorationType type) const
{
	const DecorationDefinition definition = getDecorationDefinition(type);
	return definition.placement_mode == PlacementMode::SINGLE;
}

bool DecorationSystem::isLinePlaceable(DecorationType type) const
{
	return getDecorationDefinition(type).placement_mode == PlacementMode::LINE;
}

bool DecorationSystem::placeSingle(RenderSystem *renderer, DecorationType type,
								   vec2 position,
								   const PlacementCheck &can_place_obstacle)
{
	position = decorationPlacementPosition(type, position);
	if (!isSinglePlaceable(type) ||
		!can_place_obstacle(position, decorationSize(type)))
	{
		return false;
	}

	createDecoration(renderer, type, position);
	if (type == DecorationType::FENCE_GATE)
		refreshConnections();
	return true;
}

bool DecorationSystem::toggleFenceGate(Entity gate)
{
	if (!registry.fenceGates.has(gate))
		return false;

	Animation &animation = registry.animations.get(gate);
	const int start_row = animation.row;
	const bool open = !registry.fenceGates.get(gate).open;
	setFenceGateOpen(gate, open);

	const int target_row = open ? 0 : 3;
	animation.row = start_row;
	if (start_row == target_row)
		return true;

	std::vector<int> frames;
	const int step = target_row > start_row ? 1 : -1;
	for (int row = start_row + step; ; row += step)
	{
		frames.push_back(row);
		if (row == target_row)
			break;
	}

	animation.segments.push_back({std::move(frames), 45.f, false});
	animation.current_segment = 0;
	animation.frame_index = 0;
	animation.timer_ms = 0.f;
	animation.play = true;
	return true;
}

void DecorationSystem::setFenceGateOpen(Entity gate, bool open)
{
	FenceGate &fence_gate = registry.fenceGates.get(gate);
	fence_gate.open = open;
	Animation &animation = registry.animations.get(gate);
	animation.row = open ? 0 : 3;
	animation.segments.clear();
	animation.current_segment = 0;
	animation.frame_index = 0;
	animation.timer_ms = 0.f;
	animation.play = false;

	Object &object = registry.objects.get(gate);
	object.solid = !open;
	if (open)
	{
		if (registry.solids.has(gate))
			registry.solids.remove(gate);
	}
	else if (!registry.solids.has(gate))
		registry.solids.emplace(gate);
}

bool DecorationSystem::placeTorch(RenderSystem *renderer, vec2 position, Element element,
								  std::optional<Entity> held_torch, bool has_valid_target,
								  const PlacementCheck &can_place_obstacle)
{
	if (!has_valid_target || !canPlaceTorch(position, held_torch, can_place_obstacle))
		return false;

	createTorch(renderer, position, element, false);
	return true;
}

void DecorationSystem::refreshConnections()
{
	std::unordered_map<int, Entity> fences_by_tile;
	std::unordered_map<int, Entity> gate_endpoints_by_tile;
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
			const DecorationType type = registry.placedDecorations.get(decoration).type;
			if (type == DecorationType::FENCE)
				fences_by_tile.emplace(key, decoration);
			else if (type == DecorationType::FENCE_GATE)
			{
				const vec2 pos = registry.motions.get(decoration).position;
				const int left_tile_x =
					int(glm::round((pos.x - world_bounds.min.x) / ground_tile_size)) - 1;

				for (int dx = 0; dx < 2; ++dx)
				{
					const ivec2 gate_tile(left_tile_x + dx, tile.y);
					if (gate_tile.x >= 0 && gate_tile.x < garden_columns)
						gate_endpoints_by_tile.emplace(tile_key(gate_tile), decoration);
				}
			}
			else if (type == DecorationType::WOOD_PATH)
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
				(fences_by_tile.find(tile_key(neighbor)) != fences_by_tile.end() ||
				 gate_endpoints_by_tile.find(tile_key(neighbor)) != gate_endpoints_by_tile.end()))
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