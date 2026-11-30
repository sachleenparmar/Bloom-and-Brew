#pragma once

#include <functional>
#include <vector>
#include <string>
#include "common.hpp"
#include "bezier.hpp"
#include <optional>
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif

#include <SDL_mixer.h>

const int CUTSCENE_SFX_CHANNEL = 1;

class RenderSystem;

struct CutsceneStep
{
	enum class Type
	{
		WAIT,//waits ms
		CALL,//calls any code we want
		LOCK_INPUT,
		CAMERA,//moves cam->to_pos
        MOVE,
        SAY,
		WAIT_UNTIL,//waits until condition()
		ZOOM,
		FADE,//fades screen alpha
		CURVE,//like MOVE but along a bezier curve
		TWEEN//eases any float
	};
	Type type = Type::WAIT;

	float duration_ms = 0.f;//for WAIT, CAMERA
	bool flag = false;//for LOCK_INPUT, CAMERA
	std::function<void()> fn;//for CALL
	vec2 to_pos = {0.f, 0.f};//for CAMERA
    Entity entity{0};//for MOVE
    std::string text;//for SAY
	std::function<bool()> condition;//for WAIT_UNTIL
	float to_value = 0.f;//for MOVE (target height), ZOOM (target zoom), FADE (target alpha)
	vec3 color = {0.f, 0.f, 0.f};//for FADE
	vec3 handle_start = {0.f, 0.f, 0.f};//for CURVE
	vec3 handle_end = {0.f, 0.f, 0.f};//for CURVE
	float *target = nullptr;//for TWEEN

	bool with_next = false;//for starting steps together

	bool step_started = false;
	bool done = false;
	float timer_ms = 0.f;
	vec2 from_pos = {0.f, 0.f};
	float from_value = 0.f;
};

//can chain :) like ->   Custcene s;
//s.lock_input(true).wait(42069).call([&]{ std::cout << "yo mama" << std::endl; }).lock_input(false);
class Cutscene
{
public:
	Cutscene &wait(float ms);
	Cutscene &call(std::function<void()> fn);
	Cutscene &lock_input(bool locked);
    Cutscene &camera_to(vec2 pos, float ms);
	Cutscene &camera_to_player(float ms);
    Cutscene &move(Entity e, vec2 pos, float height, float ms);
    Cutscene &say(const std::string &text);
	Cutscene &wait_until(std::function<bool()> cond);
	Cutscene &zoom_to(float zoom, float ms);// can snap zooms with ms=0
	Cutscene &fade(vec3 color, float alpha, float ms);//alpha 1=full colour, 0 =clear
	Cutscene &with();//a.with().b runs a and b together
	Cutscene &anim(Entity e, int segment);
	Cutscene &move_curve(Entity e, vec2 pos, float height, float ms, vec3 handle_start, vec3 handle_end);
	Cutscene &sound(Mix_Chunk *chunk, int volume = MIX_MAX_VOLUME);
	Cutscene &tween(float *value, float to, float ms, bool linear = false);
	Cutscene &player_face(Entity target);

	bool allow_dialogue_skip = true;
	std::vector<CutsceneStep> steps;
};

//one Cutscene at a time, sequentially basically
class CutsceneSystem
{
public:
	void play(const Cutscene &scene); 
	void stop();					 
	void skip_dialogue();
	void step(float elapsed_ms);	  
    void init(RenderSystem *renderer_arg);

	bool is_playing() const { 
        return index < steps.size(); 
    }
	bool input_locked() const { 
        return locked; 
    }
    void click(){ 
        clicked = true; 
    }//for SAY
	const std::string &current_text() const {
		return text;
	}

	/* Preview */
	const std::vector<bezier::CubicBezierSegment>&get_bezier_preview_segments() const {
		return bezier_preview_segments;
	}

private:
	std::vector<CutsceneStep> steps;
	size_t index = 0;
	bool locked = false;
	int play_count = 0;// play/stop calls
    bool clicked = false;
	bool skipping_dialogue = false;
	std::string text;

    RenderSystem *renderer = nullptr;
	bool run_step(CutsceneStep &s, float elapsed_ms);//finished when true

	/* Preview */
	std::vector<bezier::CubicBezierSegment> bezier_preview_segments;
};