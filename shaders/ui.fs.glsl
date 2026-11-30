#version 330

uniform vec4 fcolor;

// Add Texture
uniform bool use_texture;
in vec2 texcoord;
uniform sampler2D ui_texture;

out vec4 color;

void main(){
    if (use_texture)
    {
        vec4 tex = texture(ui_texture, texcoord);
        if (fcolor.r > 1.0)
            color = vec4(1.0, 1.0, 1.0, tex.a * fcolor.a); //silhouette
        else
            color = tex * fcolor;
    }
    else
        color = fcolor;
}