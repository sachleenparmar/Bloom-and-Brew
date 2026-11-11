#version 330

uniform vec4 fcolor;

// Add Texture
uniform bool use_texture;
in vec2 texcoord;
uniform sampler2D ui_texture;

out vec4 color;

void main(){
    if (use_texture)
        color = texture(ui_texture, texcoord) * fcolor;
    else
        color = fcolor;
}