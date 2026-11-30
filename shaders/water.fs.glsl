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
uniform sampler2D ground_texture; // garden ground (same textures and blending as grass.fs.glsl)
uniform sampler2D space_tex;
uniform sampler2D crystal_tex;
uniform sampler2D underwater_tex;
uniform sampler2D fairy_tex; // (biome_corner and biome_reach are declared further down, used by the biome fog too)
uniform vec2 world_min; // map bounds in world pixels
uniform vec2 world_max;
uniform vec3 biome_ground_colour[4];
uniform float biome_fog[4];
uniform vec3 OVERHEAD_COLOUR;
uniform float OVERHEAD_STRENGTH;

uniform float fog_amount;
uniform float heat_amount; // 0 = no heatwave, 1 = full heatwave

uniform sampler2D biome_map;      // one channel per biome, 1 = inside
uniform vec2 biome_map_origin;
uniform vec2 biome_map_size;
uniform vec4 biome_fog_colour[4]; // rgb, a = amount
uniform vec2 biome_corner[4]; // each biome's map corner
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

	// Past the map's edge nothing gets drawn, so those pixels are still transparent (see the clear in
	// RenderSystem::draw). Only they get filled, so nothing in the world is ever covered: the same grass
	// carries on past every edge, but darker and greyer (like it's in shadow) with a dark line at the edge,
	// so players can see where the walkable world ends. They can't go there: movement stays inside the map.
	float empty = 1.0 - in_color.a;
	if (empty > 0.001)
	{
		// ground: same textures, scales and biome blending as sample_ground in grass.fs.glsl, so it lines up
		// with the real ground (the biome map's edge pixels repeat past the map, so biomes carry on too)
		vec4 w = texture(biome_map, (world - biome_map_origin) / biome_map_size);
		vec4 covered;
		for (int i = 0; i < 4; i++)
		{
			float front = biome_fog[i] * (biome_reach + 200.0) - 100.0;
			covered[i] = 1.0 - smoothstep(front - 120.0, front, distance(world, biome_corner[i]));
		}
		w = smoothstep(0.0, 1.0, w) * (1.0 - covered);
		vec4 ground = texture(ground_texture, world / 55.0);
		ground = mix(ground, texture(space_tex, world / 700.0), w.x);
		ground = mix(ground, texture(crystal_tex, world / 50.0), w.y);
		ground = mix(ground, texture(underwater_tex, world / 900.0), w.z);
		ground = mix(ground, texture(fairy_tex, world / 200.0), w.w);
		vec3 grass = ground.rgb;
		float luma = dot(ground.rgb, vec3(0.299, 0.587, 0.114));
		grass = mix(grass, OVERHEAD_COLOUR, OVERHEAD_STRENGTH); // weather tint, like the ground gets

		// out of bounds: greyer and darker (a bit more the further out), with a dark brown line where the
		// walkable ground ends that fades out into the lighter off-map grass
		const vec3 EDGE_BROWN = vec3(0.46, 0.34, 0.21); // lighter, softer brown
		vec2 past_xy = max(world_min - world, world - world_max);
		float past = max(past_xy.x, past_xy.y);				   // px past the map's edge
		grass = mix(grass, vec3(luma), 0.45) * 0.62;		   // desaturate + darken
		grass *= 1.0 - 0.25 * smoothstep(0.0, 400.0, past);	   // fades darker further out
		float edge_line = 1.0 - smoothstep(0.0, 45.0, past);   // 1 right at the edge -> 0 about a tile out
		grass = mix(grass, EDGE_BROWN, 0.35 * edge_line);	   // brown at the edge, fading into the grass
		in_color.rgb = mix(in_color.rgb, grass, empty);
		in_color.a = 1.0;
	}
	float edge = fog_radius + (n - 0.5) * 140.0;
	float wall = smoothstep(edge, edge + 160.0, distance(world, fog_centre));
	in_color.rgb = mix(in_color.rgb, fog_wall_colour * (0.9 + 0.2 * n), wall);

	float mist = n * fog_amount * 0.25;
	in_color.rgb = mix(in_color.rgb, fog_wall_colour, mist);

	vec4 biome_weight = texture(biome_map, (world - biome_map_origin) / biome_map_size);
	for (int i = 0; i < 4; i++)
	{
		if (biome_fog_colour[i].a <= 0.0)
			continue;
		float front = biome_fog_colour[i].a * (biome_reach + 200.0) - 100.0;   
		float d = distance(world, biome_corner[i]) + (n - 0.5) * 160.0;//noise so looks cool       
		float covered = 1.0 - smoothstep(front - 120.0, front, d);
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