#version 330

// same sprite quad for every shadow
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec2 in_texcoord;

// per shadow (one set of these per sprite, see ShadowInstance in render_system.hpp)
layout(location = 2) in vec2 in_pos;   // where the sprite's centre is drawn
layout(location = 3) in vec2 in_scale; // sprite size
layout(location = 4) in float in_angle;
layout(location = 5) in float in_lift; // height above the ground
layout(location = 6) in float in_alpha;
layout(location = 7) in vec4 in_uv;	   // xy = uv_scale, zw = uv_offset (sprite sheet frame)

// Passed to fragment shader
out vec2 texcoord;
out vec2 ground_position;
out float alpha_mul;

// Application data (same for every shadow this frame)
uniform mat3 projection;
uniform vec2 light_position;
uniform float persp;
uniform float shadow_length;
const float TILT = 0.45; // same as object's sprite so shadow attach to it

void main()
{
    texcoord = in_texcoord * in_uv.xy + in_uv.zw;
    alpha_mul = in_alpha;

    // rebuild the transform drawTexturedMesh used to make on the CPU: translate * rotate * scale
    float c = cos(in_angle);
    float s = sin(in_angle);
    mat3 transform = mat3(
        vec3(c * in_scale.x, s * in_scale.x, 0.0),
        vec3(-s * in_scale.y, c * in_scale.y, 0.0),
        vec3(in_pos, 1.0));

    // ---- everything below is the same as shadow.vs.glsl ----
    vec2 base = (transform * vec3(0.0, TILT, 1.0)).xy; // same as the object base
    vec2 direction = normalize(base - light_position); // direction of the shadow

    float sprite_height = length(transform[1].xy); // sprite's scaled height
    vec2 stretch = direction * sprite_height * shadow_length;

    mat3 move_to_local = mat3(
        vec3(1.0, 0.0, 0.0),
        vec3(0.0, 1.0, 0.0),
        vec3(0.0, -TILT, 1.0)); // translate sprite so its bottom is at the origin

    mat3 flatten = mat3(
        vec3(transform[0].xy, 0.0), // scale sprite's x axis to same a object
        vec3(-stretch, 0.0),        // lay the sprite away from the light
        vec3(0.0, 0.0, 1.0));

    mat3 move_to_world = mat3(
        vec3(1.0, 0.0, 0.0),
        vec3(0.0, 1.0, 0.0),
        vec3(base, 1.0)); // translate back to world

    mat3 shadow_transform = move_to_world * flatten * move_to_local;
    vec2 ground = (shadow_transform * vec3(in_position.xy, 1.0)).xy;
    ground += direction * in_lift * shadow_length; // accounting for being lifted

    ground_position = ground;

    // Same persepctive as grass so shadow lies on the ground
    vec3 pos = projection * vec3(ground, 1.0);
    float d = max(pos.y * 0.5 + 0.5, -0.5);
    float w = 1.0 + persp * d;
    pos.x *= (1.0 + persp) / w;
    pos.y = (d * (1.0 + persp) / w) * 2.0 - 1.0; // vertical squash
    gl_Position = vec4(pos.xy, in_position.z, 1.0);
}