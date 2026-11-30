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

Cutscene &Cutscene::player_face(Entity target)
{
	return call([target] {
		if (registry.players.entities.empty() || !registry.motions.has(target))
			return;
		Entity player = registry.players.entities[0];
		vec2 to = registry.motions.get(target).position;
		if (registry.heights.has(target))
			to.y -= registry.heights.get(target).h;//look at where it's drawn (up in the tree)
		registry.players.get(player).facing =
			facing_toward(to - registry.motions.get(player).position);
	});
}

Cutscene &Cutscene::move_curve(Entity e, vec2 pos, float height, float ms, vec3 handle_start, vec3 handle_end)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::CURVE;
	s.entity = e;
	s.to_pos = pos;
	s.to_value = height;
	s.duration_ms = ms;
	s.handle_start = handle_start;
	s.handle_end = handle_end;
	steps.push_back(s);
	return *this;
}

Cutscene &Cutscene::sound(Mix_Chunk *chunk, int volume)
{
	return call([chunk, volume] {
		if (!chunk)
			return;
		Mix_Volume(CUTSCENE_SFX_CHANNEL, volume);
		Mix_PlayChannel(CUTSCENE_SFX_CHANNEL, chunk, 0);
	});
}

Cutscene &Cutscene::tween(float *value, float to, float ms, bool linear)
{
	CutsceneStep s;
	s.type = CutsceneStep::Type::TWEEN;
	s.target = value;
	s.to_value = to;
	s.duration_ms = ms;
	s.flag = linear;
	steps.push_back(s);
	return *this;
}

//actually running it
void CutsceneSystem::init(RenderSystem *renderer_arg)
{
	renderer = renderer_arg;
}
void CutsceneSystem::play(const Cutscene &scene)
{
	if (renderer)
		renderer->show_crow_dialogue_skip = scene.allow_dialogue_skip;
	bezier_preview_segments.clear();
    steps = scene.steps;
	index = 0;
	play_count++;
	skipping_dialogue = false;
	clicked = false;
	text.clear();
}

void CutsceneSystem::stop()
{
	bezier_preview_segments.clear();
    steps.clear();
	index = 0;
	locked = false;
	skipping_dialogue = false;
	clicked = false;
	play_count++;
    if (renderer)
	{
		renderer->show_crow_dialogue_skip = true;
		renderer->camera_override = false;
		renderer->fade_alpha = 0.f;
		renderer->camera_zoom = 1.f;
	}//woops forgot braces before...
    text = "";
}

void CutsceneSystem::skip_dialogue()
{
	if (!is_playing() || (renderer && !renderer->show_crow_dialogue_skip))
		return;
		
	skipping_dialogue = true;
	clicked = false;
	text.clear();
}

void CutsceneSystem::step(float elapsed_ms)
{
	bezier_preview_segments.clear();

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
	
	if (renderer)
		renderer->show_crow_dialogue_skip = true;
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
			return true;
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
            if (skipping_dialogue)
            {
                text.clear();
                clicked = false;
                done = true;
                break;
            }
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
        case CutsceneStep::Type::CURVE:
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
            }
            bezier::CubicBezierSegment seg;
            seg.p0 = vec3(s.from_pos, s.from_value);
            seg.p3 = vec3(s.to_pos, s.to_value);
            seg.p1 = seg.p0 + s.handle_start;
            seg.p2 = seg.p3 + s.handle_end;

            const vec3 p = bezier::calculate_position(seg, ease(t));
            m.position = {p.x, p.y};
            h.h = p.z;

            //face left/right along the curve
            const vec3 dir = bezier::calculate_tangent(seg, ease(t));
            if (registry.animations.has(s.entity) && std::abs(dir.x) > 0.001f)
                registry.animations.get(s.entity).direction = dir.x > 0.f ? 1 : 3;
            done = (t >= 1.f);

			if (!done){
				bezier_preview_segments.push_back(seg);
			}
            break;
        } 
		case CutsceneStep::Type::TWEEN:
        {
            if (!s.target)
            {
                done = true;
                break;
            }
            if (!s.step_started)
                s.from_value = *s.target;
            *s.target = mix(s.from_value, s.to_value, s.flag ? t : ease(t));
            done = t >= 1.f;
            break;
        }
    }

	if (s.type != CutsceneStep::Type::CALL)
		s.step_started = true;
	return done;
}
