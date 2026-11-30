#version 330

// From vertex shader
in vec2 texcoord;
in vec3 element_colour;
in float tint_opacity;
in float fog;
in vec2 world_pos;

const vec3 FOG_COLOUR = vec3(0.54, 0.82, 0.78); 
const float GRASS_AVG_LUMA = 0.5;
const float FOG_STRENGTH = 0.8;   
const float GARDEN_TEX_WORLD_SIZE = 55.0;
const float SPACE_TEX_WORLD_SIZE = 700.0;
const float CRYSTAL_TEX_WORLD_SIZE = 400.0;
const float UNDERWATER_TEX_WORLD_SIZE = 900.0;
const float FAIRY_TEX_WORLD_SIZE = 200.0;

// Application data
uniform sampler2D sampler0;
uniform float fog_amount; // 0 = clear, 1 = full fog
uniform vec3 OVERHEAD_COLOUR = vec3(1.);
uniform float OVERHEAD_STRENGTH = 0.;
uniform float grid_alpha;  // 0 = hidden, 1 = fully shown
uniform vec2 grid_centre;   
uniform float grid_radius;

uniform sampler2D biome_map;   // one channel per biome, 1 = inside (noise shapes, blurred for a soft edge)
uniform vec2 biome_map_origin;
uniform vec2 biome_map_size;
uniform float biome_fog[4];    // a biome's ground only shows once its fog clears

const vec3 GRID_COLOUR = vec3(0.90, 0.90, 0.90);
const float GRID_WIDTH = 0.03;   
const float GRID_STRENGTH = 0.9;
// Output color
layout(location = 0) out vec4 color;

//Biome data
uniform sampler2D space_tex;
uniform sampler2D crystal_tex;
uniform sampler2D underwater_tex;
uniform sampler2D fairy_tex;
uniform vec2 biome_corner[4]; 
uniform float biome_reach;

vec4 sample_ground(vec2 p)
{
    vec4 w = texture(biome_map, (p - biome_map_origin) / biome_map_size);

    /*vec4 covered; I THINK IT LOOKS BETTER IF BIOMES SHOW GROUND ALWAYS 
    for (int i = 0; i < 4; i++)
    {
        float front = biome_fog[i] * (biome_reach + 200.0) - 100.0;
        covered[i] = 1.0 - smoothstep(front - 120.0, front, distance(p, biome_corner[i]));
    }
    w = smoothstep(0.0, 1.0, w) * (1.0 - covered);*/

    w = smoothstep(0.0, 1.0, w);

    vec4 ground = texture(sampler0, p / GARDEN_TEX_WORLD_SIZE);// garden
    ground = mix(ground, texture(space_tex, p / SPACE_TEX_WORLD_SIZE), w.x);
    ground = mix(ground, texture(crystal_tex, p / CRYSTAL_TEX_WORLD_SIZE), w.y);
    ground = mix(ground, texture(underwater_tex, p / UNDERWATER_TEX_WORLD_SIZE), w.z);
    ground = mix(ground, texture(fairy_tex, p / FAIRY_TEX_WORLD_SIZE), w.w);
    return ground;
}

void main(){
    vec4 grass = sample_ground(world_pos);

    vec3 tinted_grass = mix(grass.rgb, element_colour, tint_opacity);
    color = vec4(tinted_grass, grass.a);

    float edge = min(min(texcoord.x, 1.0 - texcoord.x), min(texcoord.y, 1.0 - texcoord.y));
    float on_line = step(edge, GRID_WIDTH);
    // fade out from chosen center
    float dist = length(world_pos - grid_centre);
    float radial = 1.0 - smoothstep(grid_radius * 0.5, grid_radius, dist);

    color.rgb = mix(color.rgb, GRID_COLOUR, on_line * GRID_STRENGTH * grid_alpha * radial);

    // Subtle blue tint while raining
    color.rgb = mix(color.rgb,OVERHEAD_COLOUR , 1. * OVERHEAD_STRENGTH);

    // Existing fog gradient (unchanged)
    color.rgb = mix(color.rgb, FOG_COLOUR, fog * FOG_STRENGTH * fog_amount);
}
