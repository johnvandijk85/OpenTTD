shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 shallow_colour : source_color = vec3(0.04, 0.30, 0.42);
uniform vec3 deep_colour : source_color = vec3(0.012, 0.068, 0.165);
uniform float wave_strength : hint_range(0.0, 0.30) = 0.09;
uniform float season_phase = 0.45;
uniform float season_winter = 0.0;
uniform float season_spring = 0.0;
uniform float season_summer = 1.0;
uniform float season_autumn = 0.0;
uniform float crop_growth = 1.0;
uniform float use_detail_textures = 0.0;
uniform sampler2D depth_tex : hint_depth_texture, filter_linear_mipmap, repeat_disable;
uniform sampler2D screen_tex : hint_screen_texture, filter_linear_mipmap, repeat_disable;
uniform sampler2D water_normal_tex : filter_linear_mipmap, repeat_enable;
uniform sampler2D foam_tex : filter_linear_mipmap, repeat_enable;
uniform sampler2D surface_detail_tex : filter_linear_mipmap, repeat_enable;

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
	vec3 horizon = mix(vec3(0.32, 0.50, 0.70), vec3(0.58, 0.48, 0.40), season_autumn * 0.45);
	horizon = mix(horizon, vec3(0.46, 0.56, 0.68), season_winter * 0.55);
	vec3 zenith = mix(vec3(0.06, 0.20, 0.48), vec3(0.14, 0.28, 0.56), season_winter * 0.40);
	return mix(horizon, zenith, smoothstep(0.0, 0.62, h));
}

float linearize_depth(float raw_d, vec2 suv, mat4 inv_proj) {
	vec4 ndc = vec4(suv * 2.0 - 1.0, raw_d, 1.0);
	vec4 view_p = inv_proj * ndc;
	return -(view_p.z / max(view_p.w, 1e-5));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_flow = UV2;
	float flow_len = clamp(length(UV2), 0.0, 1.3);
	// Restrained swell so water stays strictly below adjacent land corners (-0.09 offset)
	float w = sin(v_world_pos.x * 1.9 + v_world_pos.z * 1.1 + TIME * 1.65) * 0.5
	        + cos(v_world_pos.x * -1.3 + v_world_pos.z * 2.3 - TIME * 1.35) * 0.5;
	float chop = sin(v_world_pos.x * 9.8 + v_world_pos.z * 7.4 - TIME * 6.5) * 0.5
	           + cos(v_world_pos.x * 6.1 - v_world_pos.z * 11.6 + TIME * 5.3) * 0.5;
	VERTEX.y += w * 0.008 + chop * 0.012 * flow_len;
}

void fragment() {
	float t = TIME;
	vec2 p = v_world_pos.xz;
	float fw = max(max(fwidth(p.x), fwidth(p.y)), 0.001);
	float nyq4 = 1.0 - smoothstep(0.07, 0.22, fw);
	float nyq5 = 1.0 - smoothstep(0.035, 0.14, fw);
	float bump_fade = 1.0 - smoothstep(0.08, 0.36, fw);

	// Real dual-scrolling seamless tangent-space wave normal map!
	vec2 grad = vec2(0.0);
	float h = 0.0;
	if (use_detail_textures > 0.5) {
		vec3 n1 = texture(water_normal_tex, p * 0.18 + vec2(t * 0.022, -t * 0.014)).rgb * 2.0 - 1.0;
		vec3 n2 = texture(water_normal_tex, p * 0.34 + vec2(-t * 0.028, t * 0.021)).rgb * 2.0 - 1.0;
		vec3 n3 = texture(water_normal_tex, p * 0.85 + vec2(t * 0.042, t * 0.031)).rgb * 2.0 - 1.0;
		grad = (n1.xy * 0.68 + n2.xy * 0.60 + n3.xy * 0.34 * nyq4) * 1.12 * bump_fade;
		h = (n1.x * 0.35 + n2.y * 0.35 + n3.x * 0.30) * 0.48 * bump_fade;
	} else {
		vec2 swell_g1 = vnoise_grad(p * 1.55 + vec2(t * 0.28, -t * 0.19), 0.18);
		vec2 swell_g2 = vnoise_grad(p * 3.25 + vec2(-t * 0.34, t * 0.26), 0.18);
		grad = (swell_g1 * 0.46 + swell_g2 * 0.42) * bump_fade;
		h = (vnoise(p * 1.55 + vec2(t * 0.28, -t * 0.19)) - 0.5) * 0.5 * bump_fade;
	}

	// Shallow coastal / river / canal baseline from OpenTTD vertex color contract
	float shallow_vcol = smoothstep(0.115, 0.178, COLOR.r);
	float canal_mask = smoothstep(0.128, 0.142, COLOR.r) * (1.0 - smoothstep(0.152, 0.165, COLOR.r));

	// TRUE depth-based water thickness from opaque riverbed / piers / beaches behind water
	float raw_scene_d = textureLod(depth_tex, SCREEN_UV, 0.0).r;
	float scene_z = linearize_depth(raw_scene_d, SCREEN_UV, INV_PROJECTION_MATRIX);
	float frag_z = -VERTEX.z;
	float water_depth = max(scene_z - frag_z, 0.0);

	// Distance-scaled vertical thickness proxy keeps Beer-Lambert consistent across zoom & pitch
	float view_up = max(abs(dot(normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz), normalize(v_world_normal))), 0.22);
	float vert_depth = water_depth * view_up;

	float flow_mag = length(v_flow);
	float rapids = smoothstep(0.08, 0.85, flow_mag);
	float whitewater = 0.0;
	vec2 rapid_grad = vec2(0.0);

	if (flow_mag > 0.005) {
		vec2 flow_dir = v_flow / flow_mag;
		vec2 flow_perp = vec2(-flow_dir.y, flow_dir.x);
		float along = dot(p, flow_dir);
		float across = dot(p, flow_perp);

		// Silky longitudinal whitewater cascade streaks (stretched along flow_dir — zero webby honeycomb!)
		float st1 = vnoise(vec2(across * 18.0, along * 1.5 - t * 6.8));
		float st2 = vnoise(vec2(across * 34.0 + 4.3, along * 2.6 - t * 10.2));
		float st3 = vnoise(vec2(across * 9.5 + 1.9, along * 1.1 - t * 4.8));
		float streaks = mix(st1 * 0.65 + st3 * 0.35, st1 * 0.42 + st2 * 0.38 + st3 * 0.20, nyq4);

		float warp = (st3 - 0.5) * 0.85;
		float mist_n = vnoise(vec2(across * 7.5 + warp, along * 2.4 - t * 5.8));
		float sheet_foam = smoothstep(0.32 - rapids * 0.18, 0.78 - rapids * 0.14, streaks * 0.74 + mist_n * 0.26) * smoothstep(0.05, 0.42, flow_mag);
		float crest_spray = smoothstep(0.28, 0.85, flow_mag) * smoothstep(0.38, 0.76, mist_n * 0.65 + st1 * 0.35);
		whitewater = clamp(sheet_foam * 0.68 + crest_spray * 0.42, 0.0, 0.88);

		float r1 = along * 22.0 - t * 10.4 + across * 4.8;
		float r2 = along * 15.0 - t * 8.2 - across * 8.2;
		rapid_grad = (flow_dir * cos(r1) * 0.72 + flow_perp * cos(r2) * 0.54) * (rapids * bump_fade * nyq4);
	}

	vec2 total_grad = grad + rapid_grad;
	vec3 base_n = normalize(v_world_normal);
	vec3 tan_x = abs(base_n.y) > 0.15 ? normalize(vec3(base_n.y, -base_n.x, 0.0)) : vec3(0.0, 0.0, 1.0);
	vec3 tan_z = normalize(cross(tan_x, base_n));
	vec3 w_norm = normalize(base_n - tan_x * (total_grad.x * wave_strength * 0.92) - tan_z * (total_grad.y * wave_strength * 0.92));
	NORMAL = normalize((VIEW_MATRIX * vec4(w_norm, 0.0)).xyz);

	// Refracted underwater riverbed / pier / piling sampling with foreground-occlusion guard
	vec2 refr_off = total_grad * clamp(vert_depth * 0.14, 0.0, 0.018) * (1.0 - rapids * 0.6);
	vec2 refr_uv = clamp(SCREEN_UV + refr_off, vec2(0.002), vec2(0.998));
	float raw_refr_d = textureLod(depth_tex, refr_uv, 0.0).r;
	float refr_z = linearize_depth(raw_refr_d, refr_uv, INV_PROJECTION_MATRIX);
	if (refr_z < frag_z) {
		refr_uv = SCREEN_UV;
	}
	vec3 under_col = textureLod(screen_tex, refr_uv, 0.0).rgb;

	// Beer-Lambert exponential absorption: crystal-clear shallow beaches -> emerald/cerulean -> deep navy ocean
	float opt_d = vert_depth * 5.8 + (1.0 - shallow_vcol) * 1.15;
	vec3 absorb = exp(-opt_d * vec3(2.35, 0.85, 0.42));
	vec3 navy_deep = min(deep_colour, vec3(0.008, 0.048, 0.135));
	vec3 cerulean = mix(vec3(0.018, 0.175, 0.32), shallow_colour, 0.40);
	vec3 turquoise = mix(vec3(0.032, 0.34, 0.39), vec3(0.030, 0.32, 0.35), season_spring * 0.55);

	float deep_t = smoothstep(0.08, 1.35, opt_d);
	vec3 volume_col = mix(turquoise, cerulean, smoothstep(0.04, 0.52, opt_d));
	volume_col = mix(volume_col, navy_deep, deep_t);
	// Seasonal palette harmony
	volume_col = mix(volume_col, vec3(0.022, 0.10, 0.19), season_autumn * 0.28 * (1.0 - rapids * 0.5));
	volume_col = mix(volume_col, vec3(0.048, 0.17, 0.28), season_winter * 0.40 * (1.0 - rapids * 0.55));
	volume_col = mix(volume_col, vec3(0.055, 0.35, 0.52), rapids * 0.58);

	// True refracted underwater blend (pilings, submerged sand & boulders peek cleanly through shallow edges!)
	vec3 base_water = mix(volume_col, under_col * absorb + volume_col * (vec3(1.0) - absorb), clamp(0.72 * (1.0 - deep_t * 0.55), 0.25, 0.72));

	// Whisper-delicate caustics strictly in shallow clear water (zero neon soup in deep sea!)
	float caustic_mask = (1.0 - smoothstep(0.03, 0.18, vert_depth)) * shallow_vcol * (1.0 - rapids * 0.75) * (1.0 - season_winter * 0.65);
	if (caustic_mask > 0.01) {
		float ca1 = vnoise(p * 7.2 + vec2(t * 0.36, -t * 0.28));
		float ca2 = vnoise(p * 9.0 + vec2(-t * 0.30, t * 0.40));
		float caustics = pow(clamp(1.0 - abs(ca1 - ca2) * 3.8, 0.0, 1.0), 4.0) * nyq4 * caustic_mask;
		base_water += vec3(0.025, 0.060, 0.068) * caustics;
	}

	// Automatic zero-seam shoreline contact foam hugging beaches, rocks, bridge piers & dock pilings!
	float foam_lace = 0.5;
	if (use_detail_textures > 0.5) {
		float fl1 = texture(foam_tex, p * 0.45 + vec2(t * 0.042, -t * 0.028)).r;
		float fl2 = texture(foam_tex, p * 0.92 + vec2(-t * 0.055, t * 0.038)).r;
		foam_lace = fl1 * 0.58 + fl2 * 0.42;
	} else {
		foam_lace = vnoise(p * 8.0 + vec2(t * 0.5, -t * 0.3));
	}
	float shore_band = 1.0 - smoothstep(0.008, 0.088, vert_depth);
	float edge_jitter = (foam_lace - 0.5) * 0.018;
	float edge_line = (1.0 - smoothstep(0.0, 0.030, vert_depth + edge_jitter)) * (0.42 + 0.42 * foam_lace);
	float lapping = smoothstep(0.44, 0.84, foam_lace + shore_band * 0.34 + sin(vert_depth * 56.0 - t * 2.3 + foam_lace * 3.1) * 0.14);
	float shore_foam = clamp((lapping * shore_band * 0.52 + edge_line * 0.38) * (1.0 - rapids * 0.5), 0.0, 0.78);
	whitewater = clamp(max(whitewater, shore_foam), 0.0, 0.86);

	// Thin crystalline winter frost/slush rim near calm coasts & canals
	float ice_n = vnoise(p * 4.2 + vec2(2.7, 9.3));
	float ice_n2 = vnoise(p * 10.5 - vec2(5.1, 1.4));
	float shore_ice = smoothstep(0.58 - season_winter * 0.28, 0.84 - season_winter * 0.10, ice_n * 0.58 + ice_n2 * 0.42 * nyq4)
		* max(shore_band * 0.92, canal_mask * 0.46) * (1.0 - smoothstep(0.04, 0.28, rapids)) * smoothstep(0.18, 0.85, season_winter);

	// Capped maritime Fresnel sky reflection (zero grazing whiteout!)
	vec3 w_view = normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz);
	vec3 refl_w = reflect(-w_view, w_norm);
	float fresnel = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.8);
	vec3 sky_refl = sky_env_reflection(refl_w);
	float fres_w = min(fresnel * 0.40, 0.28) * (1.0 - whitewater * 0.68);
	vec3 col = mix(base_water, sky_refl, fres_w);
	col = mix(col, vec3(0.10, 0.42, 0.50), smoothstep(0.54, 0.94, 0.5 + 0.55 * h) * (0.08 + 0.06 * shallow_vcol) * bump_fade * (1.0 - whitewater));

	// Synchronized drifting cloud shadows matching sky dome, terrain & buildings
	if (use_detail_textures > 0.5) {
		vec2 cloud_uv = p * 0.022 + vec2(-t * 0.0085, -t * 0.0052);
		float cloud_d = texture(surface_detail_tex, cloud_uv).a;
		float cloud_sh = smoothstep(0.46, 0.78, cloud_d) * (1.0 - season_winter * 0.40);
		col *= mix(vec3(1.02, 1.01, 0.98), vec3(0.76, 0.82, 0.93), cloud_sh * 0.36);
	}

	col = mix(col, vec3(0.60, 0.72, 0.84), shore_ice * 0.68);
	col = mix(col, vec3(0.78, 0.87, 0.93), whitewater * (0.86 + 0.14 * foam_lace));

	// Delicate fine pinpoint micro-sparkle (zero blown-out white sun patch!)
	float gl_a = sin(dot(p, vec2(29.3, 19.7)) + t * 3.1);
	float gl_b = sin(dot(p, vec2(-23.1, 31.4)) - t * 3.7);
	float gl_c = vnoise(p * 26.0 + vec2(t * 1.4, -t * 1.1));
	float sparkle = smoothstep(0.952, 0.996, (gl_a * gl_b * 0.5 + 0.5) * 0.45 + gl_c * 0.55) * nyq5 * (1.0 - whitewater) * (1.0 - shore_ice);

	float surf_mix = clamp(whitewater + shore_ice * 0.65, 0.0, 1.0);
	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = mix(mix(0.29, 0.12, sparkle), 0.70, surf_mix);
	METALLIC = mix(0.03, 0.01, surf_mix);
	SPECULAR = mix(0.28, 0.22, surf_mix);
	CLEARCOAT = 0.0;
	CLEARCOAT_ROUGHNESS = 0.25;
	EMISSION = vec3(0.045, 0.062, 0.082) * sparkle * (0.45 + min(fresnel, 0.7) * 0.55);
	ALPHA = 1.0; // Blending with refracted underwater color is handled physically via Beer-Lambert!
}
