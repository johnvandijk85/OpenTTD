shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 shallow_colour : source_color = vec3(0.04, 0.24, 0.36);
uniform vec3 deep_colour : source_color = vec3(0.015, 0.075, 0.17);
uniform float wave_strength : hint_range(0.0, 0.30) = 0.09;
uniform float season_phase = 0.45;
uniform float season_winter = 0.0;
uniform float season_spring = 0.0;
uniform float season_summer = 1.0;
uniform float season_autumn = 0.0;
uniform float crop_growth = 1.0;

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

vec3 sky_env_reflection(vec3 refl_dir) {
	float h = clamp(refl_dir.y, 0.0, 1.0);
	vec3 horizon = vec3(0.24, 0.42, 0.62);
	vec3 zenith = vec3(0.08, 0.22, 0.48);
	return mix(horizon, zenith, smoothstep(0.0, 0.65, h));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_flow = UV2;
	float flow_len = clamp(length(UV2), 0.0, 1.3);
	// Restrained vertical swell so water always stays cleanly below adjacent land corners (-0.09 offset)
	float w = sin(v_world_pos.x * 2.1 + v_world_pos.z * 0.9 + TIME * 1.9) * 0.5
	        + cos(v_world_pos.x * -1.4 + v_world_pos.z * 2.5 - TIME * 1.5) * 0.5;
	float chop = sin(v_world_pos.x * 9.8 + v_world_pos.z * 7.4 - TIME * 6.8) * 0.5
	           + cos(v_world_pos.x * 6.1 - v_world_pos.z * 11.6 + TIME * 5.6) * 0.5;
	VERTEX.y += w * 0.011 + chop * 0.014 * flow_len;
}

void fragment() {
	float t = TIME;
	vec2 p = v_world_pos.xz;
	float fw = max(max(fwidth(p.x), fwidth(p.y)), 0.001);
	float nyq4 = 1.0 - smoothstep(0.08, 0.22, fw);
	float nyq5 = 1.0 - smoothstep(0.045, 0.14, fw);
	float nyq6 = 1.0 - smoothstep(0.02, 0.075, fw);
	float bump_fade = 1.0 - smoothstep(0.10, 0.36, fw);

	// 6 non-axis-aligned multi-directional wave swells + fine capillary ripples
	vec2 d1 = vec2(0.860, 0.510);
	vec2 d2 = vec2(-0.580, 0.815);
	vec2 d3 = vec2(0.766, -0.643);
	vec2 d4 = vec2(-0.914, -0.407);
	vec2 d5 = vec2(0.276, 0.961);
	vec2 d6 = vec2(-0.669, 0.743);

	float env_swell = 0.82 + 0.18 * sin(dot(p, vec2(0.32, 0.24)) - t * 0.55);
	float p1 = dot(p, d1) * 3.4 + t * 1.8;
	float p2 = dot(p, d2) * 6.3 - t * 2.2;
	float p3 = dot(p, d3) * 11.7 + t * 2.9;
	float p4 = dot(p, d4) * 21.2 - t * 3.7;
	float p5 = dot(p, d5) * 34.5 + t * 4.5;
	float p6 = dot(p, d6) * 51.0 - t * 5.4;

	// Subtle crest sharpening (trochoidal ridge feel)
	float s1 = sin(p1) + 0.20 * sin(p1 * 2.0);
	float s2 = sin(p2) + 0.16 * sin(p2 * 2.0);
	float h = (s1 * 0.30 + s2 * 0.24 + sin(p3) * 0.20 + sin(p4) * 0.13 * nyq4 + sin(p5) * 0.08 * nyq5 + sin(p6) * 0.05 * nyq6) * env_swell * bump_fade;

	vec2 grad = (d1 * (cos(p1) + 0.40 * cos(p1 * 2.0)) * 0.34
	           + d2 * (cos(p2) + 0.32 * cos(p2 * 2.0)) * 0.30
	           + d3 * cos(p3) * 0.28
	           + d4 * cos(p4) * 0.22 * nyq4
	           + d5 * cos(p5) * 0.16 * nyq5
	           + d6 * cos(p6) * 0.12 * nyq6) * (bump_fade * env_swell);

	// Detect shallow coastal water / rivers / canals softly via OpenTTD vertex color contract
	float shallow_mask = smoothstep(0.115, 0.178, COLOR.r);
	float coast_mask = smoothstep(0.163, 0.179, COLOR.r);

	float flow_mag = length(v_flow);
	float rapids = smoothstep(0.08, 0.85, flow_mag);
	float whitewater = 0.0;
	vec2 rapid_grad = vec2(0.0);

	if (flow_mag > 0.005) {
		vec2 flow_dir = v_flow / flow_mag;
		vec2 flow_perp = vec2(-flow_dir.y, flow_dir.x);
		float along = dot(p, flow_dir);
		float across = dot(p, flow_perp);

		// Lively downhill current streaks & domain-warped billowing foam
		float st1 = vnoise(vec2(across * 9.5, along * 2.0 - t * 6.0));
		float st2 = vnoise(vec2(across * 17.5 + 4.3, along * 3.8 - t * 9.2));
		float streaks = mix(st1, st1 * 0.54 + st2 * 0.46, nyq4);

		float warp = (st1 - 0.5) * 1.6;
		float f1 = vnoise(vec2(across * 7.8 + warp, along * 5.6 - t * 4.8));
		float f2 = vnoise(vec2(across * 15.8 - warp, along * 11.2 - t * 7.4));
		float froth = f1 * 0.62 + f2 * 0.38 * nyq4;

		float foam_pat = streaks * 0.58 + froth * 0.42;
		float foam_edge = smoothstep(0.64 - rapids * 0.36, 0.88 - rapids * 0.22, foam_pat) * smoothstep(0.05, 0.52, flow_mag);
		float foam_core = smoothstep(0.28, 0.90, flow_mag) * smoothstep(0.35, 0.76, streaks * 0.70 + froth * 0.30);
		whitewater = clamp(foam_edge * 0.78 + foam_core * 0.52, 0.0, 0.90);

		// Energetic downhill standing-wave chop
		float r1 = along * 20.0 - t * 10.2 + across * 4.8;
		float r2 = along * 14.0 - t * 8.0 - across * 7.8;
		rapid_grad = (flow_dir * cos(r1) * 0.85 + flow_perp * cos(r2) * 0.62) * (rapids * bump_fade * nyq4);
	}

	// Organic animated shallow caustic lace & gentle broken coastal lapping foam (seam-safe)
	float ca1 = vnoise(p * 4.4 + vec2(t * 0.48, -t * 0.34));
	float ca2 = vnoise(p * 6.0 + vec2(-t * 0.38, t * 0.52));
	float caustics = pow(clamp(1.0 - abs(ca1 - ca2) * 2.3, 0.0, 1.0), 3.0) * nyq4 * (0.28 + 0.72 * shallow_mask);

	float surf_n = vnoise(p * 5.2 + vec2(t * 0.62, -t * 0.44));
	float surf_n2 = vnoise(p * 10.8 - vec2(t * 0.85, t * 0.52));
	float surf_lace = smoothstep(0.68, 0.90, surf_n * 0.55 + surf_n2 * 0.45 * nyq4 + h * 0.16);
	float coast_foam = surf_lace * coast_mask * (1.0 - rapids) * 0.34;
	whitewater = clamp(whitewater + coast_foam, 0.0, 0.92);

	vec2 total_grad = grad + rapid_grad;
	vec3 base_n = normalize(v_world_normal);
	vec3 tan_x = abs(base_n.y) > 0.15 ? normalize(vec3(base_n.y, -base_n.x, 0.0)) : vec3(0.0, 0.0, 1.0);
	vec3 tan_z = normalize(cross(tan_x, base_n));
	vec3 w_norm = normalize(base_n - tan_x * (total_grad.x * wave_strength * 1.15) - tan_z * (total_grad.y * wave_strength * 1.15));
	// Transform perturbed sloped world normal into VIEW SPACE for Godot 4
	NORMAL = normalize((VIEW_MATRIX * vec4(w_norm, 0.0)).xyz);

	vec3 w_view = normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz);
	vec3 refl_w = reflect(-w_view, w_norm);
	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.4);
	float crest = smoothstep(0.58, 0.95, 0.5 + 0.48 * h);

	// Rich depth tint: deep open-sea sapphire to clear shallow coastal turquoise + seasonal tint
	vec3 deep_mix = mix(deep_colour, shallow_colour, clamp(0.34 - 0.28 * h + shallow_mask * 0.54, 0.0, 1.0));
	vec3 turquoise_lift = mix(vec3(0.055, 0.36, 0.42), vec3(0.045, 0.35, 0.38), season_spring * 0.65);
	vec3 base_water = mix(srgb_to_linear(COLOR.rgb) * 0.48, deep_mix, 0.74);
	base_water = mix(base_water, turquoise_lift, shallow_mask * (0.32 + 0.06 * season_spring));
	// Autumn shifts subtly cooler steel-slate; winter shifts crisp icy-blue without freezing rivers solid
	base_water = mix(base_water, vec3(0.032, 0.12, 0.21), season_autumn * 0.28 * (1.0 - rapids * 0.5));
	base_water = mix(base_water, vec3(0.055, 0.18, 0.30), season_winter * 0.42 * (1.0 - rapids * 0.55));
	base_water = mix(base_water, vec3(0.09, 0.42, 0.54), rapids * 0.58);
	base_water += vec3(0.06, 0.14, 0.15) * caustics * (1.0 - whitewater * 0.7) * (1.0 - season_winter * 0.55);

	// Thin crystalline winter frost/slush rim near calm coasts & canals (never blocks rapid waterfalls!)
	float canal_mask = smoothstep(0.128, 0.142, COLOR.r) * (1.0 - smoothstep(0.152, 0.165, COLOR.r));
	float ice_n = vnoise(p * 3.8 + vec2(2.7, 9.3));
	float ice_n2 = vnoise(p * 9.5 - vec2(5.1, 1.4));
	float shore_ice = smoothstep(0.62 - season_winter * 0.28, 0.86 - season_winter * 0.12, ice_n * 0.60 + ice_n2 * 0.40 * nyq4)
		* max(coast_mask * 0.85, canal_mask * 0.65) * (1.0 - smoothstep(0.04, 0.28, rapids)) * smoothstep(0.18, 0.85, season_winter);

	// Capped Fresnel sky reflection keeps far ocean sapphire-blue (prevents grazing silver-white washout)
	vec3 sky_refl = sky_env_reflection(refl_w);
	float fres_w = min(fresnel * 0.36, 0.24) * (1.0 - whitewater * 0.68);
	vec3 col = mix(base_water, sky_refl, fres_w);
	col = mix(col, vec3(0.16, 0.50, 0.58), crest * (0.11 + 0.08 * shallow_mask) * bump_fade * (1.0 - whitewater));
	col = mix(col, vec3(0.62, 0.74, 0.86), shore_ice * 0.72);
	col = mix(col, vec3(0.84, 0.91, 0.96), whitewater);

	// Smooth organic Nyquist-safe ripple sparkle roughness modulation for crisp sun glints
	float gl_a = sin(dot(p, vec2(17.3, 11.7)) + t * 2.9);
	float gl_b = sin(dot(p, vec2(-13.1, 19.4)) - t * 3.4);
	float gl_c = vnoise(p * 12.5 + vec2(t * 1.1, -t * 0.9));
	float sparkle = smoothstep(0.84, 0.99, (gl_a * gl_b * 0.5 + 0.5) * 0.55 + gl_c * 0.45) * smoothstep(0.28, 0.80, crest) * nyq5 * (1.0 - whitewater) * (1.0 - shore_ice);

	float surf_mix = clamp(whitewater + shore_ice * 0.65, 0.0, 1.0);
	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = mix(mix(0.075, 0.028, sparkle), 0.60, surf_mix);
	METALLIC = mix(0.06, 0.02, surf_mix);
	SPECULAR = mix(0.76, 0.36, surf_mix);
	CLEARCOAT = mix(0.42, 0.0, surf_mix);
	CLEARCOAT_ROUGHNESS = mix(0.045, 0.35, surf_mix);
	EMISSION = vec3(0.14, 0.18, 0.22) * sparkle * (0.5 + min(fresnel, 0.7) * 0.6);
	ALPHA = mix(mix(0.95, 0.89, shallow_mask * 0.65), 0.99, surf_mix);
}
