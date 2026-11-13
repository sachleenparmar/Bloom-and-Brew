#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;

// Output color
out vec4 color;

void main()
{
    float alpha = texture(sampler0, texcoord).a;
    color = vec4(0.0, 0.0, 0.0, alpha * 0.4);
}
