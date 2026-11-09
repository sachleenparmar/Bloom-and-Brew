#version 330

// Input attributes
in vec3 in_position;
in vec2 in_texcoord;

// Passed to fragment shader
out vec2 texcoord;

// Application data
uniform mat3 transform;
uniform mat3 projection;
uniform float persp;  

void main()
{
    texcoord = in_texcoord;
    vec3 pos = projection * transform * vec3(in_position.xy, 1.0);
    float d = max(pos.y * 0.5 + 0.5, -0.5);
    float w = 1.0 + persp * d;                      
    pos.x *= (1.0 + persp) / w;                     
    pos.y = (d * (1.0 + persp) / w) * 2.0 - 1.0;   // vertical squash 
    gl_Position = vec4(pos.xy, in_position.z, 1.0);
}
