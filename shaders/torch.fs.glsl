#version 330

in vec2 texcoord;

uniform vec3 fcolor;

layout(location = 0) out vec4 color;

void main()
{
	float radius = length((texcoord - vec2(0.5)) * 2.0);
	float alpha = 0.45 * pow(max(1.0 - smoothstep(0.0, 1.0, radius), 0.0), 2.0);
	color = vec4(fcolor, alpha);
}
