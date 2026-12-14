#version 330 core

in vec2 v_uv;
in vec3 v_light;
in float v_fog;

uniform sampler2D u_texture;
uniform vec3 u_fog;
uniform bool u_dither;

out vec4 frag_color;

const float BAYER[16] = float[16](
	0.0, 8.0, 2.0, 10.0,
	12.0, 4.0, 14.0, 6.0,
	3.0, 11.0, 1.0, 9.0,
	15.0, 7.0, 13.0, 5.0
);

void main() {
	vec3 color = texture(u_texture, v_uv).rgb * v_light;
	color = mix(clamp(color, 0.0, 1.0), u_fog, v_fog);

	if (u_dither) {
		ivec2 p = ivec2(gl_FragCoord.xy) % 4;
		float threshold = (BAYER[p.y * 4 + p.x] +0.5) / 16.0;
		color = floor(color * 31.0 + threshold) / 31.0;
	}

	frag_color = vec4(color, 1.0);
}
