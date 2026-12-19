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

vec2 vnoise_grad(vec2 p, float eps) {
	float c = vnoise(p);
	return vec2(vnoise(p + vec2(eps, 0.0)) - c, vnoise(p + vec2(0.0, eps)) - c) / eps;
}

vec3 sky_env_reflection(vec3 refl_dir) {
	float h = clamp(refl_dir.y, 0.0, 1.0);
	vec3 horizon = vec3(0.22, 0.40, 0.60);
	vec3 zenith = vec3(0.07, 0.20, 0.46);
	return mix(horizon, zenith, smoothstep(0.0, 0.65, h));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_flow = UV2;
	float flow_len = clamp(length(UV2), 0.0, 1.3);
	// Restrained vertical swell so water always stays cleanly below adjacent land corners (-0.09 offset)
	float w = sin(v_world_pos.x * 2.1 + v_world_pos.z * 0.9 + TIME * 1.8) * 0.5
	        + cos(v_world_pos.x * -1.4 + v_world_pos.z * 2.5 - TIME * 1.4) * 0.5;
	float chop = sin(v_world_pos.x * 9.8 + v_world_pos.z * 7.4 - TIME * 6.5) * 0.5
	           + cos(v_world_pos.x * 6.1 - v_world_pos.z * 11.6 + TIME * 5.3) * 0.5;
	VERTEX.y += w * 0.010 + chop * 0.013 * flow_len;
}

void fragment() {
	float t = TIME;
	vec2 p = v_world_pos.xz;
	float fw = max(max(fwidth(p.x), fwidth(p.y)), 0.001);
	float nyq4 = 1.0 - smoothstep(0.07, 0.20, fw);
	float nyq5 = 1.0 - smoothstep(0.035, 0.12, fw);
	float nyq6 = 1.0 - smoothstep(0.016, 0.065, fw);
	float bump_fade = 1.0 - smoothstep(0.09, 0.34, fw);

	// Silky dual-scale organic noise swells + crisp fine directional capillary ripples (zero boxy/blobby specular!)
	vec2 swell_g1 = vnoise_grad(p * 1.55 + vec2(t * 0.28, -t * 0.19), 0.18);
	vec2 swell_g2 = vnoise_grad(p * 3.25 + vec2(-t * 0.34, t * 0.26), 0.18);
	vec2 cap_g1 = vnoise_grad(p * 9.80 + vec2(t * 0.82, t * 0.54), 0.14) * nyq4;
	vec2 cap_g2 = vnoise_grad(p * 19.5 + vec2(-t * 1.15, t * 0.78), 0.14) * nyq5;
	float h = (vnoise(p * 1.55 + vec2(t * 0.28, -t * 0.19)) - 0.5) * 0.60
	        + (vnoise(p * 3.25 + vec2(-t * 0.34, t * 0.26)) - 0.5) * 0.40;
	h *= bump_fade;

	// Subtle high-frequency angled anisotropic micro-ripples to break sun reflection into shimmering wavelets
	vec2 d1 = vec2(0.866, 0.500);
	vec2 d2 = vec2(-0.574, 0.819);
	vec2 d3 = vec2(0.743, -0.669);
	float p1 = dot(p, d1) * 16.0 + t * 2.5;
	float p2 = dot(p, d2) * 26.0 - t * 3.2;
	float p3 = dot(p, d3) * 42.0 + t * 4.1;
	vec2 grad = (swell_g1 * 0.46 + swell_g2 * 0.42 + cap_g1 * 0.38 + cap_g2 * 0.28
	           + d1 * cos(p1) * 0.20 * nyq4
	           + d2 * cos(p2) * 0.16 * nyq5
	           + d3 * cos(p3) * 0.12 * nyq6) * bump_fade;

	// Shallow coastal / river / canal detection from OpenTTD vertex color contract
	float shallow_mask = smoothstep(0.115, 0.178, COLOR.r);
	float coast_mask = smoothstep(0.163, 0.179, COLOR.r);
	float canal_mask = smoothstep(0.128, 0.142, COLOR.r) * (1.0 - smoothstep(0.152, 0.165, COLOR.r));

	float flow_mag = length(v_flow);
	float rapids = smoothstep(0.08, 0.85, flow_mag);
	float whitewater = 0.0;
	vec2 rapid_grad = vec2(0.0);

	if (flow_mag > 0.005) {
		vec2 flow_dir = v_flow / flow_mag;
		vec2 flow_perp = vec2(-flow_dir.y, flow_dir.x);
		float along = dot(p, flow_dir);
		float across = dot(p, flow_perp);

		// Multi-layered streaky cerulean-white waterfall rapids (rich translucent water peeking between streaks!)
		float st1 = vnoise(vec2(across * 13.0, along * 2.4 - t * 6.2));
		float st2 = vnoise(vec2(across * 25.0 + 4.3, along * 4.2 - t * 9.5));
		float streaks = mix(st1, st1 * 0.48 + st2 * 0.52, nyq4);

		float warp = (st1 - 0.5) * 1.4;
		float f1 = vnoise(vec2(across * 9.5 + warp, along * 6.0 - t * 5.0));
		float f2 = vnoise(vec2(across * 18.0 - warp, along * 12.0 - t * 7.8));
		float froth = f1 * 0.60 + f2 * 0.40 * nyq4;

		float streak_lace = smoothstep(0.54 - rapids * 0.24, 0.90 - rapids * 0.18, streaks * 0.66 + froth * 0.34) * smoothstep(0.05, 0.48, flow_mag);
		float cascade_crest = smoothstep(0.32, 0.92, flow_mag) * smoothstep(0.50, 0.86, streaks * 0.78 + froth * 0.22);
		whitewater = clamp(streak_lace * 0.64 + cascade_crest * 0.38, 0.0, 0.78);

		float r1 = along * 22.0 - t * 10.4 + across * 4.8;
		float r2 = along * 15.0 - t * 8.2 - across * 8.2;
		rapid_grad = (flow_dir * cos(r1) * 0.72 + flow_perp * cos(r2) * 0.54) * (rapids * bump_fade * nyq4);
	}

	// Whisper-delicate caustics STRICTLY on very shallow coastal/river edges (ZERO neon soup in deep sea!)
	float caustic_mask = smoothstep(0.62, 0.98, shallow_mask) * (1.0 - rapids * 0.75) * (1.0 - season_winter * 0.65);
	float caustics = 0.0;
	if (caustic_mask > 0.01) {
		float ca1 = vnoise(p * 6.4 + vec2(t * 0.36, -t * 0.28));
		float ca2 = vnoise(p * 8.2 + vec2(-t * 0.30, t * 0.40));
		caustics = pow(clamp(1.0 - abs(ca1 - ca2) * 3.4, 0.0, 1.0), 4.0) * nyq4 * caustic_mask;
	}

	// Delicate broken foamy lace surf lapping coastlines
	float surf_n = vnoise(p * 6.0 + vec2(t * 0.56, -t * 0.40));
	float surf_n2 = vnoise(p * 13.5 - vec2(t * 0.80, t * 0.48));
	float surf_lace = smoothstep(0.68, 0.90, surf_n * 0.52 + surf_n2 * 0.48 * nyq4 + h * 0.14);
	float coast_foam = surf_lace * coast_mask * (1.0 - rapids) * 0.32;
	whitewater = clamp(whitewater + coast_foam, 0.0, 0.82);

	vec2 total_grad = grad + rapid_grad;
	vec3 base_n = normalize(v_world_normal);
	vec3 tan_x = abs(base_n.y) > 0.15 ? normalize(vec3(base_n.y, -base_n.x, 0.0)) : vec3(0.0, 0.0, 1.0);
	vec3 tan_z = normalize(cross(tan_x, base_n));
	vec3 w_norm = normalize(base_n - tan_x * (total_grad.x * wave_strength * 0.88) - tan_z * (total_grad.y * wave_strength * 0.88));
	// Transform perturbed sloped world normal into VIEW SPACE for Godot 4
	NORMAL = normalize((VIEW_MATRIX * vec4(w_norm, 0.0)).xyz);

	vec3 w_view = normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz);
	vec3 refl_w = reflect(-w_view, w_norm);
	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.6);
	float crest = smoothstep(0.56, 0.94, 0.5 + 0.55 * h);

	// Gorgeous shallow crystal-turquoise -> cerulean -> deep navy-sapphire ocean gradient
	vec3 navy_deep = min(deep_colour, vec3(0.010, 0.055, 0.145));
	vec3 cerulean = mix(vec3(0.025, 0.19, 0.34), shallow_colour, 0.35);
	vec3 turquoise = mix(vec3(0.045, 0.34, 0.40), vec3(0.040, 0.32, 0.36), season_spring * 0.55);
	vec3 depth_col = mix(navy_deep, cerulean, smoothstep(0.0, 0.55, shallow_mask) * 0.78 + 0.18 * (0.5 - h));
	vec3 base_water = mix(srgb_to_linear(COLOR.rgb) * 0.42, depth_col, 0.78);
	base_water = mix(base_water, turquoise, smoothstep(0.32, 1.0, shallow_mask) * (0.48 + 0.06 * season_spring));
	// Seasonal cooling (autumn slate-blue, winter crisp icy-blue; waterfalls stay energetic cerulean)
	base_water = mix(base_water, vec3(0.028, 0.11, 0.20), season_autumn * 0.26 * (1.0 - rapids * 0.5));
	base_water = mix(base_water, vec3(0.050, 0.17, 0.29), season_winter * 0.40 * (1.0 - rapids * 0.55));
	base_water = mix(base_water, vec3(0.065, 0.36, 0.52), rapids * 0.62);
	base_water += vec3(0.020, 0.048, 0.056) * caustics * (1.0 - whitewater * 0.7);

	// Thin crystalline winter frost/slush rim near calm coasts & canals (never freezes rapids or open sea)
	float ice_n = vnoise(p * 4.2 + vec2(2.7, 9.3));
	float ice_n2 = vnoise(p * 10.5 - vec2(5.1, 1.4));
	float shore_ice = smoothstep(0.62 - season_winter * 0.28, 0.86 - season_winter * 0.12, ice_n * 0.58 + ice_n2 * 0.42 * nyq4)
		* max(coast_mask * 0.82, canal_mask * 0.62) * (1.0 - smoothstep(0.04, 0.28, rapids)) * smoothstep(0.18, 0.85, season_winter);

	// Capped maritime Fresnel sky reflection (zero grazing whiteout!)
	vec3 sky_refl = sky_env_reflection(refl_w);
	float fres_w = min(fresnel * 0.34, 0.22) * (1.0 - whitewater * 0.68);
	vec3 col = mix(base_water, sky_refl, fres_w);
	col = mix(col, vec3(0.12, 0.44, 0.52), crest * (0.08 + 0.06 * shallow_mask) * bump_fade * (1.0 - whitewater));
	col = mix(col, vec3(0.60, 0.73, 0.85), shore_ice * 0.70);
	col = mix(col, vec3(0.76, 0.86, 0.93), whitewater);

	// Delicate fine pinpoint micro-sparkle (zero chunky rectangular glare blobs!)
	float gl_a = sin(dot(p, vec2(29.3, 19.7)) + t * 3.1);
	float gl_b = sin(dot(p, vec2(-23.1, 31.4)) - t * 3.7);
	float gl_c = vnoise(p * 24.0 + vec2(t * 1.4, -t * 1.1));
	float sparkle = smoothstep(0.945, 0.996, (gl_a * gl_b * 0.5 + 0.5) * 0.45 + gl_c * 0.55) * nyq5 * (1.0 - whitewater) * (1.0 - shore_ice);

	float surf_mix = clamp(whitewater + shore_ice * 0.65, 0.0, 1.0);
	ALBEDO = clamp(col, 0.0, 1.0);
	// Controlled specular/roughness & zero clearcoat prevents HDR white sun-glint blowout blob
	ROUGHNESS = mix(mix(0.21, 0.08, sparkle), 0.64, surf_mix);
	METALLIC = mix(0.03, 0.02, surf_mix);
	SPECULAR = mix(0.36, 0.28, surf_mix);
	CLEARCOAT = 0.0;
	CLEARCOAT_ROUGHNESS = 0.25;
	EMISSION = vec3(0.055, 0.072, 0.092) * sparkle * (0.45 + min(fresnel, 0.7) * 0.55);
	ALPHA = mix(mix(0.95, 0.89, shallow_mask * 0.62), 0.99, surf_mix);
}
