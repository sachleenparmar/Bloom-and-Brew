#version 330

uniform sampler2D screen_texture;
uniform float time;
uniform float night_darkness; // 0 = full daylight, 1 = full night
uniform vec4 fade;

in vec2 texcoord;

const float VIGNETTE_STRENGTH = 0.35;

layout(location = 0) out vec4 color;

vec2 distort(vec2 uv) 
{
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: HANDLE THE WATER DISTORTION HERE (you may want to try sin/cos)
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	return uv;
}

vec4 color_shift(vec4 in_color) 
{
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: HANDLE THE COLOR SHIFTING HERE (you may want to make it blue-ish)
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	return in_color;
}

vec4 night_color(vec4 in_color)
{
	vec3 night = in_color.rgb * vec3(0.35, 0.45, 0.75); // midnight blue
	in_color.rgb = mix(in_color.rgb, night, night_darkness);
	return in_color;
}

void main()
{
	vec2 coord = distort(texcoord);

    vec4 in_color = texture(screen_texture, coord);
    color = night_color(in_color);

	vec2 p = (texcoord - vec2(0.5, 0.55)) * vec2(1.0, 1.1);
    float vig = smoothstep(0.35, 0.85, length(p));
    color.rgb *= 1.0 - vig * VIGNETTE_STRENGTH;
	color.rgb = mix(color.rgb, fade.rgb, fade.a);
}