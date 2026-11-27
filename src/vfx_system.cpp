#include "vfx_system.hpp"
#include <algorithm>
#include <cmath>

// fades now; glow and scrolling get added here in the next commits
void VfxSystem::step(float elapsed_ms)
{
	// backwards so removing doesn't skip anyone (same trick as the drip loop)
	for (int i = (int)registry.fades.entities.size() - 1; i >= 0; --i)
	{
		Entity e = registry.fades.entities[i];
		Fade &f = registry.fades.components[i];
		f.alpha = glm::clamp(f.alpha + f.speed * elapsed_ms, 0.f, 1.f);
		if (f.alpha <= 0.f && f.speed < 0.f && f.remove_when_gone)
			registry.remove_all_components_of(e);
	}

	for (Glow &g : registry.glows.components)
	{
		if (g.pulsing)
		{
			g.counter_ms = std::fmod(g.counter_ms + elapsed_ms, g.duration_ms);
			float t = pulse_wave(g.counter_ms, g.duration_ms);
			t = t * t * (3.f - 2.f * t); // smoothstep: breathes instead of bouncing
			g.amount = mix(g.min_amount, g.max_amount, t);
		}
		else
		{
			// step toward target without overshooting, either direction
			const float step = g.speed * elapsed_ms;
			if (g.amount < g.target)
				g.amount = std::min(g.amount + step, g.target);
			else
				g.amount = std::max(g.amount - step, g.target);
		}
	}
	for (UVScroll &s : registry.uvScrolls.components)
		s.offset = glm::fract(s.offset + s.speed * elapsed_ms / 1000.f); // keep it in 0..1 so the float never grows; the wrap hides the jump
}

void fade_out(Entity e, float ms)
{
	if (!registry.motions.has(e))
		return;
	if (!registry.fades.has(e))
		registry.fades.emplace(e);
	Fade &f = registry.fades.get(e);
	f.speed = -f.alpha / ms; // reaches 0 in `ms`, from wherever it is now
	f.remove_when_gone = true;
}

void fade_in(Entity e, float ms)
{
	if (!registry.motions.has(e))
		return;
	if (!registry.fades.has(e))
		registry.fades.emplace(e).alpha = 0.f; // brand new: start invisible
	Fade &f = registry.fades.get(e);
	f.speed = (1.f - f.alpha) / ms; // reach 1 in `ms`
	f.remove_when_gone = false;     // it's appearing, don't delete it
}

void glow_to(Entity e, float amount, float ms, vec3 colour)
{
	if (!registry.motions.has(e))
		return;
	if (!registry.glows.has(e))
		registry.glows.emplace(e); // starts at amount 0
	Glow &g = registry.glows.get(e);
	g.pulsing = false;
	g.colour = colour;
	g.target = amount;
	g.speed = std::abs(amount - g.amount) / std::max(ms, 1.f); // exact duration, like Fade (max avoids divide by 0)
}

void glow_pulse(Entity e, vec3 colour)
{
	if (!registry.motions.has(e))
		return;
	if (!registry.glows.has(e))
		registry.glows.emplace(e);
	Glow &g = registry.glows.get(e);
	g.pulsing = true;
	g.colour = colour;
}
