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
const float GROUND_TEX_WORLD_SIZE = 48.0;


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

void main(){
    vec2 ground_uv = world_pos / GROUND_TEX_WORLD_SIZE;
    vec4 grass = texture(sampler0, ground_uv);
    
    vec3 tinted_grass;
    if (tint_opacity < 0.0)
    {
        // biome: keep the grass's light/dark pattern, take colour from element_colour
        float luma = dot(grass.rgb, vec3(0.299, 0.587, 0.114));
        vec3 shaded = clamp(element_colour * (luma / GRASS_AVG_LUMA), 0.0, 1.0);
        tinted_grass = mix(grass.rgb, shaded, -tint_opacity);
    }
    else
        tinted_grass = mix(grass.rgb, element_colour, tint_opacity);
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
