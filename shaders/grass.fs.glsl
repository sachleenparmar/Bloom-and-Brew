#version 330

// From vertex shader
in vec2 texcoord;
in vec3 element_colour;
in float tint_opacity;
in float fog;

const vec3 FOG_COLOUR = vec3(0.54, 0.82, 0.78); 
const float GRASS_AVG_LUMA = 0.5;
const float FOG_STRENGTH = 0.8;   



// Application data
uniform sampler2D sampler0;
uniform float fog_amount;   // 0 = clear, 1 = full fog
uniform vec3 OVERHEAD_COLOUR = vec3(1.);
uniform float OVERHEAD_STRENGTH = 0.;
// Output color
layout(location = 0) out vec4 color;

void main(){
    vec4 grass = texture(sampler0, texcoord);
    
    vec3 tinted_grass;
    if (tint_opacity < 0.0)
    {
        // biome: keep the grass's light/dark pattern, take colour from element_colour
        float luma = dot(grass.rgb, vec3(0.299, 0.587, 0.114));
        vec3 shaded = clamp(element_colour * (luma / GRASS_AVG_LUMA), 0.0, 1.0);
        tinted_grass = mix(grass.rgb, shaded, -tint_opacity);
    }
    else
        tinted_grass = mix(grass.rgb, element_colour, tint_opacity);
    color = vec4(tinted_grass, grass.a);

    // Subtle blue tint while raining
    color.rgb = mix(color.rgb,OVERHEAD_COLOUR , 1. * OVERHEAD_STRENGTH);

    // Existing fog gradient (unchanged)
    color.rgb = mix(color.rgb, FOG_COLOUR, fog * FOG_STRENGTH * fog_amount);
}
