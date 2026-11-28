#include "bezier_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <cmath>

/* Bezier Animation */
uint64_t BezierSystem::add_bezier_animation(Entity e, const BezierAnimationSettings &settings)
{
    // Setting Check
    if (settings.path.segments.empty() ||
        settings.path.segments.size() != settings.segment_durations_ms.size()){
        return 0;
    }

    // Need for playing animation
    if (!registry.motions.has(e) || !registry.heights.has(e)){
        return 0;
    }

    // Calculate total duration
    float total_duration_ms = 0.f;

    for (const float duration_ms : settings.segment_durations_ms){
        if (!std::isfinite(duration_ms) || duration_ms < 0.f){
            return 0;
        }

        total_duration_ms += duration_ms;

        if (!std::isfinite(total_duration_ms)){
            return 0;
        }
    }

    bezier_animations.erase(//stops from growing on and on and on
        std::remove_if(bezier_animations.begin(), bezier_animations.end(),
            [](const BezierAnimationState &a) { return a.status != BezierAnimationStatus::PLAYING; }),bezier_animations.end());

    uint64_t id = next_bezier_animation_id;
    BezierAnimationState state;
    state.id = id;
    state.entity = e;
    state.settings = settings;
    state.total_duration_ms = total_duration_ms;
    
    bezier_animations.push_back(state);
    next_bezier_animation_id++;

    return id;
}

std::optional<BezierAnimationStatus> BezierSystem::get_bezier_animation_status(uint64_t id) const
{
    for (const BezierAnimationState& animation : bezier_animations) {
        if (animation.id == id) {
            return animation.status;
        }
    }

    return std::nullopt;
}

std::optional<glm::vec3> BezierSystem::get_active_endpoint(Entity entity) const
{
    for (auto it = bezier_animations.rbegin(); it != bezier_animations.rend(); ++it) {
        if (it->entity == entity && it->status == BezierAnimationStatus::PLAYING &&
            !it->settings.path.segments.empty())
            return it->settings.path.segments.back().p3;
    }
    return std::nullopt;
}

void BezierSystem::cancel_bezier_animations()
{
    for (BezierAnimationState& animation : bezier_animations) {
        if (animation.status == BezierAnimationStatus::PLAYING) {
            animation.status = BezierAnimationStatus::CANCELLED;
        }
    }
}

std::vector<bezier::CubicBezierSegment> BezierSystem::get_bezier_preview_segments() const
{
    std::vector<bezier::CubicBezierSegment> segments;

    for (const BezierAnimationState& animation : bezier_animations){
        if (animation.status != BezierAnimationStatus::PLAYING) continue;

        const auto& path_segments = animation.settings.path.segments;
        segments.insert(segments.end(), path_segments.begin(), path_segments.end());
    }

    return segments;
}

void BezierSystem::update_bezier_animations(float elapsed_ms, std::optional<Entity> only_entity)
{
    if (elapsed_ms < 0 || !std::isfinite(elapsed_ms)) return;

    for (BezierAnimationState& animation: bezier_animations){
        if (only_entity && animation.entity != *only_entity) continue;
        if (animation.status != BezierAnimationStatus::PLAYING) continue;
        if (!registry.motions.has(animation.entity)
            || !registry.heights.has(animation.entity)){
            animation.status = BezierAnimationStatus::CANCELLED;
            continue;
        }

        animation.elapsed_ms = min(animation.elapsed_ms + elapsed_ms, animation.total_duration_ms);

        if (animation.elapsed_ms >= animation.total_duration_ms){
            glm::vec3 end_point = animation.settings.path.segments.back().p3;
            registry.motions.get(animation.entity).position = {end_point.x, end_point.y};
            registry.heights.get(animation.entity).h = end_point.z;
            animation.status = BezierAnimationStatus::COMPLETED;
            continue;
        }

        float remaining_ms = animation.elapsed_ms;
        size_t segment_index = animation.settings.path.segments.size() - 1;
        float t = 1.f;

        for (size_t i = 0; i < animation.settings.segment_durations_ms.size(); ++i) {
            const float duration_ms = animation.settings.segment_durations_ms[i];

            if (duration_ms == 0.f) continue;

            if (remaining_ms < duration_ms) {
                segment_index = i;
                t = remaining_ms / duration_ms;
                break;
            }

            remaining_ms -= duration_ms;
        }

        // const glm::vec3 position = bezier::calculate_position(animation.settings.path.segments[segment_index], t);
        float path_t = t;

        if (animation.settings.ease_in_out){
            const float power = 2.f;

            if (t < 0.5f){
                path_t = 0.5f * std::pow(2.f * t, power);
            }
            else {
                path_t = 1.f - 0.5f * std::pow(2.f * (1.f - t), power);
            }
        }

        const glm::vec3 position = bezier::calculate_position(
            animation.settings.path.segments[segment_index], path_t);

        registry.motions.get(animation.entity).position = {position.x, position.y};
        registry.heights.get(animation.entity).h = position.z;
    }
}
