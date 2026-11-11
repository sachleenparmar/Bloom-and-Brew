#version 330

in vec3 in_position;
in vec2 in_texcoord;

out vec2 texcoord;

uniform mat3 transform;
uniform mat3 projection;
uniform float persp;

void main()
{
	texcoord = in_texcoord;
	vec2 centre = (projection * transform * vec3(0.0, 0.0, 1.0)).xy;
	vec2 p = (projection * transform * vec3(in_position.xy, 1.0)).xy;
	float d = max(centre.y * 0.5 + 0.5, -0.5);
	float w = 1.0 + persp * d;
	float s = (1.0 + persp) / w;
	vec2 warped_centre = vec2(centre.x * s, (d * s) * 2.0 - 1.0);
	gl_Position = vec4(warped_centre + (p - centre) * s, in_position.z, 1.0);
}
