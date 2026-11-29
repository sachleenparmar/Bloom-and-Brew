#pragma once

#include "components.hpp"
#include "tiny_ecs.hpp"

#include <functional>
#include <optional>
#include <utility>
#include <vector>

class RenderSystem;

class DecorationSystem
{
public:
	using PlacementCheck = std::function<bool(vec2, vec2)>;

	Entity createDecoration(RenderSystem *renderer, DecorationType type, vec2 position,
						   Element element = Element::NEUTRAL);
	std::pair<Entity, Entity> createTorch(RenderSystem *renderer, vec2 position,
										  Element element, bool follows_player);

	void beginLinePlacement(ivec2 start_tile);
	bool isLinePlacementDragging() const { return line_placement_dragging; }
	void endLinePlacement();
	void clearLinePreview();
	void clearPlacementPreview();

	std::vector<vec2> getLinePositions(int available_count, vec2 target_position,
									   vec2 clamped_target_position) const;
	void updatePlacementPreview(RenderSystem *renderer,
								std::optional<DecorationType> type,
								int available_count,
								bool ring_open, bool in_garden,
								bool has_valid_torch_target,
								vec2 player_position, vec2 player_scale,
								vec2 line_target_position, vec2 clamped_line_target_position,
								vec2 torch_target_position,
								std::optional<Entity> held_torch,
								const PlacementCheck &can_place_obstacle);
	int placeLine(RenderSystem *renderer, DecorationType type,
				  const std::vector<vec2> &positions, int available_count,
				  const PlacementCheck &can_place_obstacle);
	bool placeSingle(RenderSystem *renderer, DecorationType type, vec2 position,
					 const PlacementCheck &can_place_obstacle);
	bool isSinglePlaceable(DecorationType type) const;
	bool isLinePlaceable(DecorationType type) const;
	bool placeTorch(RenderSystem *renderer, vec2 position, Element element,
					std::optional<Entity> held_torch, bool has_valid_target,
					const PlacementCheck &can_place_obstacle);

	bool toggleFenceGate(Entity gate);
	void setFenceGateOpen(Entity gate, bool open);
	void refreshConnections();

private:
	bool canPlaceLine(DecorationType type, const std::vector<vec2> &positions,
					  int available_count,
					  const PlacementCheck &can_place_obstacle) const;
	bool canPlaceTorch(vec2 position, std::optional<Entity> held_torch,
					   const PlacementCheck &can_place_obstacle) const;
	void clearHeldDecorationPreview();
	void clearSingleDecorationPreview();
	void clearTorchPlacementPreview();

	std::optional<Entity> held_decoration_preview;
	std::optional<Entity> single_decoration_preview;
	std::optional<Entity> torch_placement_preview;
	std::vector<Entity> line_placement_previews;
	ivec2 line_drag_start_tile = {0, 0};
	bool line_placement_dragging = false;
};