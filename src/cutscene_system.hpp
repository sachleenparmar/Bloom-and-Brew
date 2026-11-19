#pragma once

#include <functional>
#include <vector>

#include "common.hpp"

struct CutsceneStep
{
	enum class Type
	{
		WAIT,//waits ms
		CALL,//calls any code we want
		LOCK_INPUT//self explanatory
	};
	Type type = Type::WAIT;
	float duration_ms = 0.f;//for WAIT
	bool flag = false;//for LOCK_INPUT
	std::function<void()> fn;//for CALL
};

//can chain :) like ->   Custcene s;
//s.lock_input(true).wait(42069).call([&]{ std::cout << "yo mama" << std::endl; }).lock_input(false);
class Cutscene
{
public:
	Cutscene &wait(float ms);
	Cutscene &call(std::function<void()> fn);
	Cutscene &lock_input(bool locked);

	std::vector<CutsceneStep> steps;
};

//one Cutscene at a time, sequentially basically
class CutsceneSystem
{
public:
	void play(const Cutscene &scene); 
	void stop();					 
	void step(float elapsed_ms);	  

	bool is_playing() const { 
        return index < steps.size(); 
    }
	bool input_locked() const { 
        return locked; 
    }

private:
	std::vector<CutsceneStep> steps;
	size_t index = 0;
	bool step_started = false; 
	float timer_ms = 0.f;	
	bool locked = false;
	int play_count = 0;// play/stop calls
};