#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform vec3 element_colour;
uniform float tint_opacity;

// Output color
layout(location = 0) out vec4 color;

void main()
{
    vec4 grass = texture(sampler0, texcoord);
    vec3 tinted_grass = mix(grass.rgb, element_colour, tint_opacity);
    color = vec4(tinted_grass, grass.a);
}
