#version 330

// From vertex shader
in vec2 texcoord;
in vec3 element_colour;
in float tint_opacity;
in float fog;

const vec3 FOG_COLOUR = vec3(0.54, 0.82, 0.78);  
const float FOG_STRENGTH = 0.8;   

// Application data
uniform sampler2D sampler0;
uniform float fog_amount;   // 0 = clear, 1 = full fog

// Output color
layout(location = 0) out vec4 color;

void main()
{
    vec4 grass = texture(sampler0, texcoord);
    vec3 tinted_grass = mix(grass.rgb, element_colour, tint_opacity);
    color = vec4(tinted_grass, grass.a);
    color.rgb = mix(color.rgb, FOG_COLOUR, fog * FOG_STRENGTH * fog_amount);
}
