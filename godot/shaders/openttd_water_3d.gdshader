shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 shallow_colour : source_color = vec3(0.04, 0.24, 0.36);
uniform vec3 deep_colour : source_color = vec3(0.015, 0.075, 0.17);
uniform float wave_strength : hint_range(0.0, 0.30) = 0.09;

varying vec3 v_world_pos;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float w = sin(v_world_pos.x * 2.1 + v_world_pos.z * 0.8 + TIME * 1.8) * 0.5
	        + cos(v_world_pos.x * -1.3 + v_world_pos.z * 2.4 - TIME * 1.4) * 0.5;
	VERTEX.y += w * 0.010;
}

void fragment() {
	float t = TIME;
	vec2 p = v_world_pos.xz;
	float fw = max(max(fwidth(p.x), fwidth(p.y)), 0.001);
	float nyq4 = 1.0 - smoothstep(0.08, 0.22, fw);
	float nyq5 = 1.0 - smoothstep(0.05, 0.15, fw);
	float bump_fade = 1.0 - smoothstep(0.18, 0.55, fw);

	// 5 non-axis-aligned angled wave swells (avoids checkerboard patterns)
	vec2 d1 = vec2(0.956, 0.292);
	vec2 d2 = vec2(-0.454, 0.891);
	vec2 d3 = vec2(0.788, -0.616);
	vec2 d4 = vec2(-0.883, -0.469);
	vec2 d5 = vec2(0.242, 0.970);

	float p1 = dot(p, d1) * 5.2 + t * 1.9;
	float p2 = dot(p, d2) * 8.7 - t * 2.3;
	float p3 = dot(p, d3) * 14.3 + t * 2.9;
	float p4 = dot(p, d4) * 23.0 - t * 3.6;
	float p5 = dot(p, d5) * 34.0 + t * 4.2;

	float h = sin(p1) * 0.34 + sin(p2) * 0.26 + sin(p3) * 0.20 + sin(p4) * 0.12 * nyq4 + sin(p5) * 0.08 * nyq5;
	vec2 grad = (d1 * cos(p1) * 0.34
	           + d2 * cos(p2) * 0.32
	           + d3 * cos(p3) * 0.28
	           + d4 * cos(p4) * 0.20 * nyq4
	           + d5 * cos(p5) * 0.14 * nyq5) * bump_fade;

	// Transform wave world normal into VIEW SPACE for Godot 4
	vec3 w_norm = normalize(vec3(-grad.x * wave_strength, 1.0, -grad.y * wave_strength));
	NORMAL = normalize((VIEW_MATRIX * vec4(w_norm, 0.0)).xyz);

	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.6);
	float crest = smoothstep(0.62, 0.96, 0.5 + 0.45 * h);

	vec3 tint = mix(shallow_colour, deep_colour, clamp(0.48 + 0.32 * h, 0.0, 1.0));
	vec3 base_water = mix(srgb_to_linear(COLOR.rgb) * 0.55, tint, 0.72);
	vec3 sky_bounce = vec3(0.18, 0.34, 0.56);
	vec3 col = mix(base_water, sky_bounce, fresnel * 0.46);
	col = mix(col, vec3(0.55, 0.70, 0.82), crest * 0.10);

	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = 0.06;
	METALLIC = 0.14;
	SPECULAR = 0.92;
	ALPHA = 0.92;
}
