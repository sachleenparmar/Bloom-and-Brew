#include "cutscene_system.hpp"
#include "render_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <cmath>

static float ease(float t)//slow start, slow end
{
	return t * t * (3.f - 2.f * t);
}

//Legos for cutscene
Cutscene &Cutscene::wait(float ms)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::WAIT;
	s.duration_ms = ms;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::call(std::function<void()> fn)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::CALL;
	s.fn = fn;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::lock_input(bool lock)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::LOCK_INPUT;
	s.flag = lock;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::camera_to(vec2 pos, float ms)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::CAMERA;
	s.to_pos = pos;
	s.duration_ms = ms;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::camera_to_player(float ms)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::CAMERA;
	s.flag = true;
	s.duration_ms = ms;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::move(Entity e, vec2 pos, float height, float ms)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::MOVE;
	s.entity = e;
	s.to_pos = pos;
	s.to_value = height;
	s.duration_ms = ms;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::say(const std::string &text)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::SAY;
	s.text = text;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::wait_until(std::function<bool()> cond)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::WAIT_UNTIL;
	s.condition = cond;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::zoom_to(float zoom, float ms)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::ZOOM;
	s.to_value = zoom;
	s.duration_ms = ms;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::fade(vec3 color, float alpha, float ms)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::FADE;
	s.color = color;
	s.to_value = alpha;
	s.duration_ms = ms;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::with()
{
	if (!steps.empty())
		steps.back().with_next = true;
	return *this;
}

Cutscene &Cutscene::anim(Entity e, int segment)
{
	return call([e, segment] {
		if (!registry.animations.has(e))
			return;
		Animation &a = registry.animations.get(e);
		a.current_segment = segment;
		a.frame_index = 0;//in case segment has fewer frames
		a.timer_ms = 0.f;
		a.play = true;
	});
}

//actually running it
void CutsceneSystem::init(RenderSystem *renderer_arg)
{
	renderer = renderer_arg;
}
void CutsceneSystem::play(const Cutscene &scene)
{
    cancel_bezier_animations();
    
	steps = scene.steps;
	index = 0;
	play_count++;
}

void CutsceneSystem::stop()
{
    cancel_bezier_animations();

	steps.clear();
	index = 0;
	locked = false;
	play_count++;
    if (renderer)
	{
		renderer->camera_override = false;
		renderer->fade_alpha = 0.f;
	}//woops forgot braces before...
    text = "";
}

/* Bezier Animation */
uint64_t CutsceneSystem::add_bezier_animation(Entity e, const BezierAnimationSettings &settings)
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

std::optional<BezierAnimationStatus> CutsceneSystem::get_bezier_animation_status(uint64_t id) const
{
    for (const BezierAnimationState& animation : bezier_animations) {
        if (animation.id == id) {
            return animation.status;
        }
    }

    return std::nullopt;
}

void CutsceneSystem::cancel_bezier_animations()
{
    for (BezierAnimationState& animation : bezier_animations) {
        if (animation.status == BezierAnimationStatus::PLAYING) {
            animation.status = BezierAnimationStatus::CANCELLED;
        }
    }
}

void CutsceneSystem::update_bezier_animations(float elapsed_ms)
{
    if (elapsed_ms < 0 || !std::isfinite(elapsed_ms)) return;

    for (BezierAnimationState& animation: bezier_animations){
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

        const glm::vec3 position = bezier::calculate_position(animation.settings.path.segments[segment_index], t);

        registry.motions.get(animation.entity).position = {position.x, position.y};
        registry.heights.get(animation.entity).h = position.z;
    }
}

void CutsceneSystem::step(float elapsed_ms)
{
    update_bezier_animations (elapsed_ms);

	while (index < steps.size())
	{
		size_t end = index;//handles with()
		while (end + 1 < steps.size() && steps[end].with_next)
			end++;
		end++;
		bool all_done = true;

		for (size_t i = index; i < end; i++)
		{
			CutsceneStep &s = steps[i];
			if (s.done)
				continue;

			const int before = play_count;
			const bool done = run_step(s, elapsed_ms);
			if (play_count != before)
				return;

			s.done = done;
			if (!done)
				all_done = false;
		}
		if (!all_done)
			return;
		index = end;
	}

	locked = false;//guarantees unlock once end forplayer
}

bool CutsceneSystem::run_step(CutsceneStep &s, float elapsed_ms)
{
	bool done = false;

	if (!s.step_started)
		s.timer_ms = s.duration_ms;
	else
		s.timer_ms -= elapsed_ms;
	const float t = (s.duration_ms > 0.f) ? 1.f - max(s.timer_ms, 0.f) / s.duration_ms : 1.f;

	switch (s.type)
    {
        case CutsceneStep::Type::WAIT:
        {
            done = s.timer_ms <= 0.f;
            break;
        }
        case CutsceneStep::Type::CALL:
		{
			std::function<void()> fn = s.fn;
			if (fn)
				fn();
			done = true;
			break;
		}
        case CutsceneStep::Type::LOCK_INPUT:
        {
            locked = s.flag;
            done = true;
            break;
        }
        case CutsceneStep::Type::CAMERA:
        {
            if (!s.step_started)
            {
                s.from_pos = renderer->getCameraFocus();
                renderer->camera_override = true;
            }
            vec2 target = s.to_pos;
            if (s.flag && !registry.players.entities.empty())
                target = registry.motions.get(registry.players.entities[0]).position;
            renderer->camera_override_focus = mix(s.from_pos, target, ease(t));
            done = t >= 1.f;
            if (done && s.flag)
                renderer->camera_override = false;//normal follow again
            break;
        }
        case CutsceneStep::Type::MOVE:
        {
            if (!registry.motions.has(s.entity) || !registry.heights.has(s.entity))
            {
                done = true;//skip if deleted
                break;
            }
            Motion &m = registry.motions.get(s.entity);
            Height &h = registry.heights.get(s.entity);
            if (!s.step_started)
            {
                s.from_pos = m.position;
                s.from_value = h.h;
                const vec2 d = s.to_pos - s.from_pos;
                if (d != vec2(0.f) && registry.animations.has(s.entity))//handles facing right direction
                {
                    Animation &anim = registry.animations.get(s.entity);
                    anim.direction = (std::abs(d.x) >= std::abs(d.y)) ? (d.x > 0.f ? 1 : 3) : (d.y > 0.f ? 2 : 0);
                }
            }
            m.position = mix(s.from_pos, s.to_pos, ease(t));
            h.h = mix(s.from_value, s.to_value, ease(t));
            done = t >= 1.f;
            break;
        }
        case CutsceneStep::Type::SAY:
        {
            if (!s.step_started)
            {
                text = s.text;
                clicked = false;//old clicks dont count
            }
            done = clicked;
            if (done)
            {
                text = "";
                clicked = false;
            }
            break;
        }
        case CutsceneStep::Type::WAIT_UNTIL:
        {
            done = !s.condition || s.condition();
            break;
        }
        case CutsceneStep::Type::ZOOM:
        {
            if (!s.step_started)
                s.from_value = renderer->camera_zoom;
            renderer->camera_zoom = mix(s.from_value, s.to_value, ease(t));
            done = t >= 1.f;
            break;
        }
        case CutsceneStep::Type::FADE:
        {
            if (!s.step_started)
            {
                s.from_value = renderer->fade_alpha;
                renderer->fade_color = s.color;
            }
            renderer->fade_alpha = mix(s.from_value, s.to_value, ease(t));
            done = t >= 1.f;
            break;
        }
    }

	if (s.type != CutsceneStep::Type::CALL)
		s.step_started = true;
	return done;
}