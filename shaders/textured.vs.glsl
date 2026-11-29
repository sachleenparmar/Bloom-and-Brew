#version 330

// Input attributes
in vec3 in_position;
in vec2 in_texcoord;

// Passed to fragment shader
out vec2 texcoord;
out float fog;

// Application data
uniform mat3 transform;
uniform mat3 projection;
uniform float persp;
uniform float ground_warp;
uniform float lift;

//for spritesheets (chooses sub rectangle in sprite sheet) standars is uv_offset(0,0) and uv_scale(1,1) for single sprites
uniform vec2 uv_offset;
uniform vec2 uv_scale;
float TILT = 0.45;
void main()
{
	texcoord = in_texcoord * uv_scale + uv_offset;

	if (ground_warp > 0.5)//FOR GROUD "flat" LOOK (same math as grass shader)
	{
		vec2 p = (projection * transform * vec3(in_position.xy, 1.0)).xy;
		float d = max(p.y * 0.5 + 0.5, -0.5);
		fog = (persp > 0.0) ? smoothstep(0.4, 1.1, d) : 0.0;
		float w = 1.0 + persp * d;
		gl_Position = vec4(p.x * (1.0 + persp), d * (1.0 + persp) * 2.0 - w, in_position.z * w, w);//changing the w to GPU helped fix the tetxure issues (they bend weird on diagonal, this was taught in 314 recently)
		return;
	}

	vec2 centre = (projection * transform * vec3(0.0, TILT, 1.0)).xy;
	vec2 p = (projection * transform * vec3(in_position.xy, 1.0)).xy;
	float d_raw = centre.y * 0.5 + 0.5;
	float d = max(d_raw, -0.5);

	fog = (persp > 0.0) ? smoothstep(0.4, 1.1, d) : 0.0;

	float w = 1.0 + persp * d;
	float s = (1.0 + persp) / w;// how much closer
	float past_clamp = min(d_raw + 0.5, 0.0);
	vec2 warped_centre = vec2(centre.x * s, ((d + past_clamp) * s) * 2.0 - 1.0);
	vec2 lift_offset = (projection * vec3(0.0, -lift, 0.0)).xy * s; // straight up on screen, shrunk like the sprite
	gl_Position = vec4(warped_centre + (p - centre) * s + lift_offset, in_position.z, 1.0);
}