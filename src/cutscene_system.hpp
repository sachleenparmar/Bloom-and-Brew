#pragma once

#include <functional>
#include <vector>
#include <string>
#include "common.hpp"

#include "bezier.hpp"
#include <optional>

class RenderSystem;

struct BezierAnimationSettings{
	bezier::CubicBezierPath path;
	std::vector<float> segment_durations_ms;
	bool ease_in_out = false;
	bool update_facing = false;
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

struct CutsceneStep
{
	enum class Type
	{
		WAIT,//waits ms
		WAIT_UNTIL,
		CALL,//calls any code we want
		LOCK_INPUT,
		CAMERA,//moves cam->to_pos
        MOVE,
        SAY
	};
	Type type = Type::WAIT;
	float duration_ms = 0.f;//for WAIT, CAMERA
	bool flag = false;//for LOCK_INPUT, CAMERA
	std::function<void()> fn;//for CALL
	std::function<bool()> condition; // for WAIT_UNTIL
	vec2 to_pos = {0.f, 0.f};//for CAMERA
    Entity entity{0};//for MOVE
	float to_height = 0.f;//for MOVE
    std::string text;//for SAY

};

//can chain :) like ->   Custcene s;
//s.lock_input(true).wait(42069).call([&]{ std::cout << "yo mama" << std::endl; }).lock_input(false);
class Cutscene
{
public:
	Cutscene &wait(float ms);
	Cutscene &wait_until(std::function<bool()> condition);
	Cutscene &call(std::function<void()> fn);
	Cutscene &lock_input(bool locked);
    Cutscene &camera_to(vec2 pos, float ms);
	Cutscene &camera_to_player(float ms);
    Cutscene &move(Entity e, vec2 pos, float height, float ms);
    Cutscene &say(const std::string &text);

	std::vector<CutsceneStep> steps;
};

//one Cutscene at a time, sequentially basically
class CutsceneSystem
{
public:
	void play(const Cutscene &scene); 
	void stop();					 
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

	uint64_t add_bezier_animation(Entity e, const BezierAnimationSettings& settings);
	std::optional<BezierAnimationStatus> get_bezier_animation_status(uint64_t id) const;

private:
	std::vector<CutsceneStep> steps;
	size_t index = 0;
	bool step_started = false; 
	float timer_ms = 0.f;	
	bool locked = false;
	int play_count = 0;// play/stop calls
    bool clicked = false;
	std::string text;

    RenderSystem *renderer = nullptr;
	vec2 from_pos = {0.f, 0.f};
    float from_height = 0.f;

	/* Bezier Animation */
	// Store animation state for each entity
	std::vector<BezierAnimationState> bezier_animations;
	uint64_t next_bezier_animation_id = 1;

	void update_bezier_animations(float elapsed_ms);
	void cancel_bezier_animations();
};