#version 330

uniform sampler2D screen_texture;
uniform float time;
uniform float night_darkness; // 0 = full daylight, 1 = full night
uniform vec4 fade;

uniform mat3 inverse_projection;
uniform float persp;
uniform vec2 fog_centre;
uniform float fog_radius;
uniform vec3 fog_wall_colour;
uniform vec2 world_min; 
uniform vec2 world_max;
uniform float fog_amount;
uniform float heat_amount; // 0 = no heatwave, 1 = full heatwave

uniform sampler2D biome_map;      // one channel per biome, 1 = inside
uniform vec2 biome_map_origin;
uniform vec2 biome_map_size;
uniform vec4 biome_fog_colour[4]; // rgb, a = amount
uniform vec2 biome_corner[4]; // each biome's map corner
uniform vec2 biome_lock[4];
uniform float biome_reach;

in vec2 texcoord;

const float VIGNETTE_STRENGTH = 0.35;

layout(location = 0) out vec4 color;

vec2 screen_to_world(vec2 uv)
{
	float d = uv.y / (1.0 + persp - persp * uv.y);// undo the vertical squash (solved for d)
	float w = 1.0 + persp * d;
	vec2 p = vec2((uv.x * 2.0 - 1.0) * w / (1.0 + persp), d * 2.0 - 1.0);
	return (inverse_projection * vec3(p, 1.0)).xy;
}

// "Hash without Sine" by Dave Hoskins (MIT): https://www.shadertoy.com/view/4djSRW
float hash(vec2 p)
{
	vec3 p3 = fract(vec3(p.xyx) * 0.1031);
	p3 += dot(p3, p3.yzx + 33.33);
	return fract((p3.x + p3.y) * p3.z);
}

float noise(vec2 p)
{
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	float a = hash(i);
	float b = hash(i + vec2(1.0, 0.0));
	float c = hash(i + vec2(0.0, 1.0));
	float e = hash(i + vec2(1.0, 1.0));
	return mix(mix(a, b, f.x), mix(c, e, f.x), f.y);
}

// Heatwave mirage: same idea as the A1 water waves, but much smaller and faster
vec2 distort(vec2 uv)
{
	if (heat_amount <= 0.0)
		return uv;

	float wave_x = sin(uv.y * 90.0 + time * 0.8) * 0.0015;
	float wave_y = cos(uv.x * 60.0 + time * 0.6) * 0.0008;

	// stronger near the bottom of the screen, like heat rising off the ground
	float strength = heat_amount * mix(1.0, 0.4, uv.y);

	// clamp so the edges don't sample outside the screen
	return clamp(uv + vec2(wave_x, wave_y) * strength, vec2(0.002), vec2(0.998));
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

	vec2 world = screen_to_world(texcoord);
	float t = time * 0.1;
	float n = noise(world / 180.0 + vec2(t * 0.15, 0.0)) * 0.65 + noise(world / 70.0 - vec2(0.0, t * 0.25)) * 0.35;

	const float MAP_FOG_INSET = 200.0; // how far into the map the edge fog starts
	float edge = fog_radius + (n - 0.5) * 140.0;
	float wall = smoothstep(edge, edge + 160.0, distance(world, fog_centre));

	vec2 past = max(world_min - world, world - world_max);//>0 on the side you're past
	float outside = length(max(past, 0.0)) + min(max(past.x, past.y), 0.0);//how far outside the map (negative = inside)
	float map_edge = -MAP_FOG_INSET + (n - 0.5) * 140.0;
	wall = max(wall, smoothstep(map_edge, map_edge + 160.0, outside));

	in_color.rgb = mix(in_color.rgb, fog_wall_colour * (0.9 + 0.2 * n), wall);
	
	float border = smoothstep(-60.0, 140.0, outside + (n - 0.5) * 120.0);
	in_color.rgb = mix(in_color.rgb, fog_wall_colour * (0.9 + 0.2 * n), border);

	float mist = n * fog_amount * 0.25;
	in_color.rgb = mix(in_color.rgb, fog_wall_colour, mist);

	vec4 biome_weight = texture(biome_map, (world - biome_map_origin) / biome_map_size);
	for (int i = 0; i < 4; i++)
	{
		if (biome_fog_colour[i].a <= 0.0)
			continue;
		float span = biome_reach * 1.2 + 220.0;
		float front = (1.0 - biome_fog_colour[i].a) * span - 220.0; // radius of the clear circle around the lock
		float d = distance(world, biome_lock[i]) + (n - 0.5) * 160.0;//noise so looks cool
		float covered = smoothstep(front, front + 120.0, d);
		float inside = smoothstep(0.1, 0.9, biome_weight[i] + (n - 0.5) * 0.5);
		float density = inside * covered * (0.7 + 0.3 * n);
		in_color.rgb = mix(in_color.rgb, biome_fog_colour[i].rgb * (0.9 + 0.2 * n), density * 0.95);
	}

    color = night_color(in_color);

	vec2 p = (texcoord - vec2(0.5, 0.55)) * vec2(1.0, 1.1);
    float vig = smoothstep(0.35, 0.85, length(p));
    color.rgb *= 1.0 - vig * VIGNETTE_STRENGTH;
	color.rgb = mix(color.rgb, fade.rgb, fade.a);
	color.a = 1.0;
}