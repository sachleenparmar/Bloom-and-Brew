#version 330

// Input attributes
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec2 in_texcoord;
layout(location = 2) in vec2 in_offset;
layout(location = 3) in vec3 in_element_colour;
layout(location = 4) in float in_tint_opacity;

// Passed to fragment shader
out vec2 texcoord;
out vec3 element_colour;
out float tint_opacity;
out float fog;
out vec2 world_pos; 

// Application data
uniform mat3 projection;
uniform float persp;  
uniform float tile_size;

void main()
{
    texcoord = in_texcoord;
    element_colour = in_element_colour;
    tint_opacity = in_tint_opacity;

    vec2 world = in_position.xy * tile_size + in_offset;
    world_pos = world;
    vec3 pos = projection * vec3(world, 1.0);
    float d = max(pos.y * 0.5 + 0.5, -0.5);

    fog = (persp > 0.0) ? smoothstep(0.4, 1.1, d) : 0.0;

    float w = 1.0 + persp * d;                      
    pos.x *= (1.0 + persp) / w;                     
    pos.y = (d * (1.0 + persp) / w) * 2.0 - 1.0;   // vertical squash 
    gl_Position = vec4(pos.xy, in_position.z, 1.0);
}
