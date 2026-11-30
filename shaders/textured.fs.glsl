#version 330

// From vertex shader
in vec2 texcoord;
in float fog;

const vec3 FOG_COLOUR = vec3(0.62, 0.74, 0.82);
const float FOG_STRENGTH = 0.8;

// Application data
uniform sampler2D sampler0;
uniform vec3 fcolor;
uniform bool use_preview_tint;
uniform float fog_amount;// 0 = clear, 1 = full fog
uniform vec3 OVERHEAD_COLOUR = vec3(1.);
uniform float OVERHEAD_STRENGTH = 0.;
uniform float alpha_mul;
uniform vec3 glow_colour;
uniform float glow;

// Output color
layout(location = 0) out  vec4 color;

void main()
{
	vec4 tex = texture(sampler0, texcoord);

	if (fcolor.r > 1.0) //silhouette
	{
		color = vec4(0.48, 0.52, 0.46, tex.a * alpha_mul);
		return;
	}

	if (use_preview_tint){
		color = vec4(mix(tex.rgb, fcolor, 0.35), tex.a);
	} else {
		color = vec4(fcolor, 1.0) * tex;
	}
	// Subtle blue tint while raining
    color.rgb = mix(color.rgb,OVERHEAD_COLOUR , 0.4 * OVERHEAD_STRENGTH);
	//glow
	color.rgb += glow_colour * glow;
    // Existing fog gradient (unchanged)
    color.rgb = mix(color.rgb, FOG_COLOUR, fog * FOG_STRENGTH * fog_amount);
	color.a *= alpha_mul;
}
