#version 330 core

layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;
layout(location = 3) in vec3 a_color;

uniform mat4 u_view_proj;
uniform mat4 u_model;
uniform vec3 u_camera;

out vec2 v_uv;
out vec3 v_light;
out float v_fog;

const vec3 SUND_DIR = normalize(vec3(0.6, 0.5, 0.3));
const vec3 SUN = vec3(1.0, 0.85, 0.6);
const vec3 AMBIENT = vec3(0.42, 0.38, 0.44);

void main() {
	vec4 world_pos = u_model * vec4(a_pos, 1.0);
	gl_Position = u_view_proj * world_pos;
	v_uv = a_uv;

	// Lighting and fog
	float diffuse = max(dot(normalize(mat3(u_model) * a_normal), SUND_DIR), 0.0);
	v_light = a_color * (AMBIENT + SUN * diffuse);
	v_fog = smoothstep(40.0, 250.0, distance(a_pos, u_camera));
}
