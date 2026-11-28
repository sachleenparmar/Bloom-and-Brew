#pragma once
#include <optional>
#include <vector>
#include "common.hpp"
#include "bezier.hpp"

struct BezierAnimationSettings{
	bezier::CubicBezierPath path;
	std::vector<float> segment_durations_ms;
	bool ease_in_out = false;
};

enum class BezierAnimationStatus{
	PLAYING,
	COMPLETED,
	CANCELLED
};

struct BezierAnimationState{
	uint64_t id = 0;
	Entity entity{0};
	BezierAnimationSettings settings;
	float elapsed_ms = 0.f;	// Current elapsed time
	float total_duration_ms	= 0.f;	// Total animation duration
	BezierAnimationStatus status = BezierAnimationStatus::PLAYING;
};

//for moving things with bezier paths outside of cutscenes
class BezierSystem
{
public:
	uint64_t add_bezier_animation(Entity e, const BezierAnimationSettings &settings);
	std::optional<BezierAnimationStatus> get_bezier_animation_status(uint64_t id) const;
	std::optional<glm::vec3> get_active_endpoint(Entity entity) const;
	void update_bezier_animations(float elapsed_ms, std::optional<Entity> only_entity = std::nullopt);//call every frame
	void cancel_bezier_animations();
	std::vector<bezier::CubicBezierSegment> get_bezier_preview_segments() const;

private:
	std::vector<BezierAnimationState> bezier_animations;
	uint64_t next_bezier_animation_id = 1;
};
