#include "cutscene_system.hpp"
#include "render_system.hpp"
#include "tiny_ecs_registry.hpp"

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
	s.to_height = height;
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

//actually running it
void CutsceneSystem::init(RenderSystem *renderer_arg)
{
	renderer = renderer_arg;
}

void CutsceneSystem::play(const Cutscene &scene)
{
	steps = scene.steps;
	index = 0;
	step_started = false;
	play_count++;
}

void CutsceneSystem::stop()
{
	steps.clear();
	index = 0;
	step_started = false;
	locked = false;
	play_count++;
    if (renderer)
		renderer->camera_override = false;
    text = "";
}

void CutsceneSystem::step(float elapsed_ms)
{
	while (index < steps.size())
	{
		CutsceneStep &s = steps[index];
		bool done = false;

		if (!step_started)
			timer_ms = s.duration_ms;
		else
			timer_ms -= elapsed_ms;
		const float t = (s.duration_ms > 0.f) ? 1.f - glm::max(timer_ms, 0.f) / s.duration_ms : 1.f;

		switch (s.type)
		{
            case CutsceneStep::Type::WAIT:
            {
                done = timer_ms <= 0.f;
                break;
            }
            case CutsceneStep::Type::CALL:
            {
                const int before = play_count;
                std::function<void()> fn = s.fn;
                if (fn)
                    fn();
                if (play_count != before)//call triggered other cutscene or stopped this one basically
                    return;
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
                if (!step_started)
                {
                    from_pos = renderer->getCameraFocus();
                    renderer->camera_override = true;
                }
                vec2 target = s.to_pos;
                if (s.flag && !registry.players.entities.empty())
                    target = registry.motions.get(registry.players.entities[0]).position;
                renderer->camera_override_focus = glm::mix(from_pos, target, ease(t));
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
                if (!step_started)
                {
                    from_pos = m.position;
                    from_height = h.h;
                    const vec2 d = s.to_pos - from_pos;
                    if (d != vec2(0.f) && registry.animations.has(s.entity))//handles facing right direction
                    {
                        Animation &anim = registry.animations.get(s.entity);
                        anim.direction = (std::abs(d.x) >= std::abs(d.y)) ? (d.x > 0.f ? 1 : 3) : (d.y > 0.f ? 2 : 0);
                    }
                }
                m.position = glm::mix(from_pos, s.to_pos, ease(t));
                h.h = glm::mix(from_height, s.to_height, ease(t));
                done = t >= 1.f;
                break;
            }
            case CutsceneStep::Type::SAY:
            {
                if (!step_started)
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
		}

		step_started = true;
		if (!done)
			return; 

		index++;
		step_started = false;
	}

	locked = false;//guarantees unlock once end forplayer
}