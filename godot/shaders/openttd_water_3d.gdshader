shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 shallow_colour : source_color = vec3(0.08, 0.34, 0.52);
uniform vec3 deep_colour : source_color = vec3(0.03, 0.14, 0.29);
uniform float wave_strength : hint_range(0.0, 0.25) = 0.09;

varying vec3 v_world_pos;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float w = sin(v_world_pos.x * 2.6 + TIME * 1.9) * cos(v_world_pos.z * 2.2 - TIME * 1.5);
	VERTEX.y += w * 0.014;
}

void fragment() {
	float t = TIME;
	float w1 = sin(v_world_pos.x * 4.2 + t * 2.1) * cos(v_world_pos.z * 3.7 - t * 1.7);
	float w2 = sin(v_world_pos.x * 9.5 - t * 3.2 + v_world_pos.z * 7.1);
	float dx = cos(v_world_pos.x * 4.2 + t * 2.1) * 0.38 + cos(v_world_pos.x * 9.5 - t * 3.2 + v_world_pos.z * 7.1) * 0.26;
	float dz = -sin(v_world_pos.z * 3.7 - t * 1.7) * 0.38 + cos(v_world_pos.x * 9.5 - t * 3.2 + v_world_pos.z * 7.1) * 0.22;

	NORMAL = normalize(vec3(-dx * wave_strength, 1.0, -dz * wave_strength));

	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.2);
	vec3 tint = mix(shallow_colour, deep_colour, clamp(0.45 + 0.25 * w1 + 0.15 * w2, 0.0, 1.0));
	vec3 base_water = mix(srgb_to_linear(COLOR.rgb), tint, 0.62);
	vec3 sky_bounce = vec3(0.24, 0.44, 0.68);
	ALBEDO = mix(base_water, sky_bounce, fresnel * 0.48);
	ROUGHNESS = 0.09;
	METALLIC = 0.12;
	SPECULAR = 0.85;
	ALPHA = 0.90;
}
