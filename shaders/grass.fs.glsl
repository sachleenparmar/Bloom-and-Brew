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
const float GARDEN_TEX_WORLD_SIZE = 48.0;
const float SPACE_TEX_WORLD_SIZE = 700.0;
const float CRYSTAL_TEX_WORLD_SIZE = 48.0;
const float UNDERWATER_TEX_WORLD_SIZE = 48.0;
const float FAIRY_TEX_WORLD_SIZE = 48.0;


// Application data
uniform sampler2D sampler0;
uniform float fog_amount;   // 0 = clear, 1 = full fog
uniform vec3 OVERHEAD_COLOUR = vec3(1.);
uniform float OVERHEAD_STRENGTH = 0.;
uniform float grid_alpha;    // 0 = hidden, 1 = fully shown
uniform vec2 grid_centre;   
uniform float grid_radius;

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
uniform vec4 biome_rects[4]; 
uniform float tile_size;

const float BIOME_BLEND_TILES = 1.0;

float rect_dist(vec2 p, vec4 r)
{
    vec2 centre = (r.xy + r.zw) * 0.5;
    vec2 half_size = (r.zw - r.xy) * 0.5;
    vec2 d = abs(p - centre) - half_size;
    return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0);
}

float biome_weight(int i)
{
    float blend = BIOME_BLEND_TILES * tile_size;
    return 1.0 - smoothstep(-blend, blend, rect_dist(world_pos, biome_rects[i]));
}

vec4 sample_ground(vec2 p)
{
    vec4 ground = texture(sampler0, p / GARDEN_TEX_WORLD_SIZE);// garden
    ground = mix(ground, texture(space_tex, p / SPACE_TEX_WORLD_SIZE), biome_weight(0));
    ground = mix(ground, texture(crystal_tex, p / CRYSTAL_TEX_WORLD_SIZE), biome_weight(1));
    ground = mix(ground, texture(underwater_tex, p / UNDERWATER_TEX_WORLD_SIZE), biome_weight(2));
    ground = mix(ground, texture(fairy_tex, p / FAIRY_TEX_WORLD_SIZE), biome_weight(3));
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
