#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform vec3 fcolor;
uniform bool is_placement_preview;

// Output color
layout(location = 0) out  vec4 color;

void main()
{
	vec4 tex = texture(sampler0, texcoord);

	if (is_placement_preview){
		color = vec4(mix(tex.rgb, fcolor, 0.35), tex.a);
	} else {
		color = vec4(fcolor, 1.0) * tex;
	}
}
