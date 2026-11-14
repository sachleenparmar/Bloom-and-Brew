#version 330

// Input attributes
in vec3 in_position;
in vec2 in_texcoord;

// Passed to fragment shader
out vec2 texcoord;
out vec2 ground_position;

// Application data
uniform mat3 transform;
uniform mat3 projection;
uniform vec2 light_position;
uniform float persp;
uniform float shadow_length;
uniform float shadow_lift;

//for spritesheets (chooses sub rectangle in sprite sheet) standars is uv_offset(0,0) and uv_scale(1,1) for single sprites
uniform vec2 uv_offset;
uniform vec2 uv_scale;
float TILT = 0.45; // same as object's sprite so shadow attach to it

void main()
{
    texcoord = in_texcoord * uv_scale + uv_offset;

    vec2 base = (transform * vec3(0.0, TILT, 1.0)).xy; // same as the object base
    vec2 direction = normalize(base - light_position); // direction of the shadow  

    float sprite_height = length(transform[1].xy); // sprite's scaled height
    vec2 stretch = direction * sprite_height * shadow_length;

    mat3 move_to_local = mat3(
        vec3(1.0, 0.0, 0.0),
        vec3(0.0, 1.0, 0.0),
        vec3(0.0, -TILT, 1.0)  // translate sprite so its bottom is at the origin
    );

    mat3 flatten = mat3(
        vec3(transform[0].xy, 0.0),  // scale sprite's x axis to same a object
        vec3(-stretch, 0.0),    // lay the sprite away from the light
        vec3(0.0, 0.0, 1.0)    
    );

    mat3 move_to_world = mat3(
        vec3(1.0, 0.0, 0.0),
        vec3(0.0, 1.0, 0.0),
        vec3(base, 1.0)  // translate back to world
    );

    mat3 shadow_transform = move_to_world * flatten * move_to_local;
    vec2 ground = (shadow_transform * vec3(in_position.xy, 1.0)).xy; // transform vertex into its shadow position
    ground += direction * shadow_lift * shadow_length;//accounting for being lifted

    ground_position = ground;

    // Same persepctive as grass so shadow lies on the ground
    vec3 pos = projection * vec3(ground, 1.0);
    float d = max(pos.y * 0.5 + 0.5, -0.5);
    float w = 1.0 + persp * d;                      
    pos.x *= (1.0 + persp) / w;                     
    pos.y = (d * (1.0 + persp) / w) * 2.0 - 1.0;   // vertical squash 
    gl_Position = vec4(pos.xy, in_position.z, 1.0);
}
