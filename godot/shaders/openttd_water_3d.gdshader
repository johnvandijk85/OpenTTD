shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 shallow_colour : source_color = vec3(0.04, 0.24, 0.36);
uniform vec3 deep_colour : source_color = vec3(0.015, 0.075, 0.17);
uniform float wave_strength : hint_range(0.0, 0.30) = 0.09;

varying vec3 v_world_pos;
varying vec3 v_world_normal;
varying vec2 v_flow;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

float vnoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	vec2 u = f * f * (3.0 - 2.0 * f);
	float a = hash21(i);
	float b = hash21(i + vec2(1.0, 0.0));
	float c = hash21(i + vec2(0.0, 1.0));
	float d = hash21(i + vec2(1.0, 1.0));
	return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_flow = UV2;
	float flow_len = clamp(length(UV2), 0.0, 1.3);
	float w = sin(v_world_pos.x * 2.1 + v_world_pos.z * 0.8 + TIME * 1.8) * 0.5
	        + cos(v_world_pos.x * -1.3 + v_world_pos.z * 2.4 - TIME * 1.4) * 0.5;
	float chop = sin(v_world_pos.x * 9.5 + v_world_pos.z * 7.2 - TIME * 6.5) * 0.5
	           + cos(v_world_pos.x * 6.3 - v_world_pos.z * 11.4 + TIME * 5.2) * 0.5;
	VERTEX.y += w * 0.010 + chop * 0.012 * flow_len;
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

	float flow_mag = length(v_flow);
	float rapids = smoothstep(0.08, 0.85, flow_mag);
	float whitewater = 0.0;
	vec2 rapid_grad = vec2(0.0);

	if (flow_mag > 0.005) {
		vec2 flow_dir = v_flow / flow_mag;
		vec2 flow_perp = vec2(-flow_dir.y, flow_dir.x);
		float along = dot(p, flow_dir);
		float across = dot(p, flow_perp);

		// Downhill current streaks & domain-warped frothy foam
		float s1 = vnoise(vec2(across * 9.0, along * 2.1 - t * 5.2));
		float s2 = vnoise(vec2(across * 16.5 + 4.3, along * 3.6 - t * 7.8));
		float streaks = mix(s1, s1 * 0.56 + s2 * 0.44, nyq4);

		float warp = (s1 - 0.5) * 1.4;
		float f1 = vnoise(vec2(across * 7.5 + warp, along * 5.2 - t * 4.2));
		float f2 = vnoise(vec2(across * 14.5 - warp, along * 10.2 - t * 6.5));
		float froth = f1 * 0.65 + f2 * 0.35 * nyq4;

		float foam_pat = streaks * 0.60 + froth * 0.40;
		float foam_edge = smoothstep(0.66 - rapids * 0.36, 0.90 - rapids * 0.22, foam_pat) * smoothstep(0.06, 0.55, flow_mag);
		float foam_core = smoothstep(0.32, 0.92, flow_mag) * smoothstep(0.38, 0.78, streaks * 0.72 + froth * 0.28);
		whitewater = clamp(foam_edge * 0.74 + foam_core * 0.48, 0.0, 0.86);

		// High-energy downhill chop ripples
		float r1 = along * 18.0 - t * 9.0 + across * 4.5;
		float r2 = along * 13.0 - t * 7.2 - across * 7.5;
		rapid_grad = (flow_dir * cos(r1) * 0.75 + flow_perp * cos(r2) * 0.55) * (rapids * bump_fade * nyq4);
	}

	vec2 total_grad = grad + rapid_grad;
	vec3 base_n = normalize(v_world_normal);
	vec3 tan_x = normalize(vec3(base_n.y, -base_n.x, 0.0));
	vec3 tan_z = normalize(cross(tan_x, base_n));
	vec3 w_norm = normalize(base_n - tan_x * (total_grad.x * wave_strength) - tan_z * (total_grad.y * wave_strength));
	// Transform perturbed sloped world normal into VIEW SPACE for Godot 4
	NORMAL = normalize((VIEW_MATRIX * vec4(w_norm, 0.0)).xyz);

	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.6);
	float crest = smoothstep(0.62, 0.96, 0.5 + 0.45 * h);

	vec3 tint = mix(shallow_colour, deep_colour, clamp(0.48 + 0.32 * h, 0.0, 1.0));
	vec3 base_water = mix(srgb_to_linear(COLOR.rgb) * 0.55, tint, 0.72);
	base_water = mix(base_water, vec3(0.08, 0.36, 0.48), rapids * 0.55);

	vec3 sky_bounce = vec3(0.18, 0.34, 0.56);
	vec3 col = mix(base_water, sky_bounce, fresnel * 0.46 * (1.0 - whitewater * 0.65));
	col = mix(col, vec3(0.55, 0.70, 0.82), crest * 0.10);
	col = mix(col, vec3(0.76, 0.85, 0.92), whitewater);

	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = mix(0.06, 0.62, whitewater);
	METALLIC = mix(0.14, 0.02, whitewater);
	SPECULAR = mix(0.92, 0.35, whitewater);
	ALPHA = mix(0.92, 0.98, whitewater);
}
