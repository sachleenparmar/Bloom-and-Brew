#version 330

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec2 in_offset;
layout(location = 2) in vec2 in_size;

uniform mat3 projection;

void main()
{
    vec2 world = in_position.xy * in_size + in_offset;
    vec3 pos = projection * vec3(world, 1.0);
    gl_Position = vec4(pos.xy, in_position.z, 1.0);
}