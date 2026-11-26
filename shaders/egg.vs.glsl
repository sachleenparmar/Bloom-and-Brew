#version 330

// Input attributes
in vec3 in_color;
in vec3 in_position;

out vec3 vcolor;

// Application data
uniform mat3 transform;
uniform mat3 projection;
uniform float persp;   
uniform float height;

void main()
{
	vcolor = in_color; 
	vec3 pos = projection * transform * vec3(in_position.xy, 1.0);
	float d = max(pos.y * 0.5 + 0.5, -0.5);        
	float w = 1.0 + persp * d;                         
	pos.x *= (1.0 + persp) / w;                        
	pos.y  = (d * (1.0 + persp) / w) * 2.0 - 1.0;      
	pos.y -= height * projection[1][1];
	gl_Position = vec4(pos.xy, in_position.z, 1.0);
}