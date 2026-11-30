#version 330

// From vertex shader
in vec2 texcoord;
in vec2 ground_position;
in float alpha_mul; // per shadow now (fading sprites)

// Application data
uniform sampler2D sampler0;

// World boundary
uniform vec2 world_min;
uniform vec2 world_max;

uniform float shadow_alpha; // shadow intensity

// Output color
out vec4 color;

void main()
{
    if (ground_position.x < world_min.x || ground_position.x > world_max.x || ground_position.y < world_min.y || ground_position.y > world_max.y)
    {
        discard;
    }
    else
    {
        float alpha = texture(sampler0, texcoord).a;
        if (alpha < 0.01) discard; // for shadow no overlap
        color = vec4(0.0, 0.0, 0.0, alpha * shadow_alpha * alpha_mul);
    }
}