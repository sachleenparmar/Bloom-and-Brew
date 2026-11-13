#version 330

uniform vec3 fcolor;

layout(location = 0) out vec4 color;


void main() { 
    color = vec4(fcolor, 1.0); 
}