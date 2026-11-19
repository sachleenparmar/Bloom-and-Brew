#include "cutscene_system.hpp"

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

//actually running it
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
}

void CutsceneSystem::step(float elapsed_ms)
{
	while (index < steps.size())
	{
		CutsceneStep &s = steps[index];
		bool done = false;

		switch (s.type)
		{
		case CutsceneStep::Type::WAIT:
			if (!step_started)
				timer_ms = s.duration_ms;
			else
				timer_ms -= elapsed_ms;
			done = timer_ms <= 0.f;
			break;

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
			locked = s.flag;
			done = true;
			break;
		}

		step_started = true;
		if (!done)
			return; 

		index++;
		step_started = false;
	}

	locked = false;//guarantees unlock once end forplayer
}