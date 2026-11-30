#version 330

// Local Coordinates
layout(location = 0) in vec2 in_position;

// UI Position and Size
uniform vec2 position;
uniform vec2 size;

// Orthogonal Projection Matrix
uniform mat4 projection;

// Texture
uniform vec2 uv_min;
uniform vec2 uv_max;
uniform float angle;

out vec2 texcoord;

void main() {
    vec2 local = (in_position - 0.5) * size; 
    float c = cos(angle);
    float s = sin(angle);
    local = vec2(c * local.x - s * local.y, s * local.x + c * local.y);
    vec2 screen_position = position + 0.5 * size + local;
    gl_Position = projection * vec4(screen_position, 0.0, 1.0);

    texcoord = mix(uv_min, uv_max, in_position);
}