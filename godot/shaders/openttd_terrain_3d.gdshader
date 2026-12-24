shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

uniform float grid_strength : hint_range(0.0, 0.25) = 0.0;
uniform float detail_strength : hint_range(0.0, 0.5) = 0.28;
uniform float season_phase = 0.45;
uniform float season_winter = 0.0;
uniform float season_spring = 0.0;
uniform float season_summer = 1.0;
uniform float season_autumn = 0.0;
uniform float crop_growth = 1.0;
uniform float use_detail_textures = 0.0;
uniform float sea_level = -0.09;
uniform sampler2D surface_detail_tex : filter_linear_mipmap, repeat_enable;

varying vec3 v_world_pos;
varying vec3 v_world_normal;
varying vec2 v_uv;
varying float v_mat_id;
varying float v_detail;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

float value_noise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	float a = hash21(i);
	float b = hash21(i + vec2(1.0, 0.0));
	float c = hash21(i + vec2(0.0, 1.0));
	float d = hash21(i + vec2(1.0, 1.0));
	return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
	float v = 0.0;
	v += 0.55 * value_noise(p);
	v += 0.30 * value_noise(p * 2.13 + vec2(17.1, 31.7));
	v += 0.15 * value_noise(p * 4.71 + vec2(53.4, 11.2));
	return v;
}

vec2 noise_grad(vec2 p, float eps) {
	float c = value_noise(p);
	float hx = value_noise(p + vec2(eps, 0.0));
	float hz = value_noise(p + vec2(0.0, eps));
	return vec2(hx - c, hz - c) / eps;
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_uv = UV;
	v_mat_id = UV2.x;
	v_detail = UV2.y;
}

void fragment() {
	vec3 base_col = srgb_to_linear(COLOR.rgb);
	vec3 w_n = normalize(v_world_normal);
	float up_factor = clamp(w_n.y, 0.0, 1.0);
	float slope = 1.0 - up_factor;
	int mat_id = int(round(v_mat_id));
	float t = TIME;

	vec3 col = base_col;
	float rough = 0.90;
	float metal = 0.02;
	float spec = 0.30;
	vec2 bump = vec2(0.0);

	vec2 wp = v_world_pos.xz;
	float fw = max(max(fwidth(wp.x), fwidth(wp.y)), 0.001);
	float nyq_mid = 1.0 - smoothstep(0.18, 0.45, fw);
	float nyq_fine = 1.0 - smoothstep(0.05, 0.14, fw);
	float nyq_ultra = 1.0 - smoothstep(0.015, 0.045, fw);
	float n_continent = fbm(wp * 0.055 + vec2(3.7, 9.2));
	float n_macro = fbm(wp * 0.32);
	float n_mid = mix(0.5, fbm(wp * 2.1), nyq_mid);
	float n_fine = mix(0.5, value_noise(wp * 14.0), nyq_fine);

	// Gentle wind wave envelope used for meadows & crop fields
	vec2 wind_dir = vec2(0.84, 0.54);
	float wind_p = dot(wp, wind_dir) * 1.05 - t * 1.15 + n_macro * 2.6;
	float wind_gust = sin(wind_p) * 0.5 + 0.5;
	float wind_ripple = sin(dot(wp, wind_dir) * 3.6 - t * 2.6 + n_mid * 3.0) * 0.5 + 0.5;

	if (mat_id == 0) {
		// Painterly sunlit miniature-diorama meadow grass (natural sage/olive/emerald — zero neon lime or polka dots!)
		float blades = mix(0.5, value_noise(wp * 30.0 + vec2(wind_gust * 0.05, 0.0)), nyq_ultra);
		float micro_tuft = mix(0.5, value_noise(wp * 9.5 + vec2(4.3, 1.9)), nyq_fine);
		float n_patch = fbm(wp * 0.78 + vec2(9.4, 21.2));

		// Gently desaturate raw OpenTTD lime green toward lush sunlit pastoral greens (never sage-grey!)
		float green_dom = smoothstep(0.02, 0.14, base_col.g - max(base_col.r, base_col.b));
		float lum = dot(base_col, vec3(0.299, 0.587, 0.114));
		vec3 natural_base = mix(base_col, mix(base_col, vec3(lum * 1.04, lum * 1.06, lum * 0.72), 0.20), green_dom);

		vec3 olive_hill = natural_base * vec3(1.16, 1.00, 0.66);
		vec3 sage_meadow = natural_base * vec3(0.82, 0.96, 0.78);
		vec3 deep_hollow = natural_base * vec3(0.64, 0.80, 0.60);
		float patch_mix = clamp(n_continent * 0.42 + n_macro * 0.38 + n_patch * 0.20, 0.0, 1.0);
		col = mix(deep_hollow, sage_meadow, smoothstep(0.20, 0.58, patch_mix));
		col = mix(col, olive_hill, smoothstep(0.52, 0.86, patch_mix) * (0.45 + 0.55 * green_dom));

		// Subtle elevation warmth (cooler damp valleys, warmer sunlit crests)
		col *= mix(vec3(0.95, 0.98, 0.97), vec3(1.04, 1.01, 0.95), clamp(v_world_pos.y * 0.28, 0.0, 1.0));

		// Clear, unmistakable 4-season meadow shifts
		vec3 spring_tint = mix(vec3(1.0), vec3(0.90, 1.10, 0.86), season_spring * 0.68 * green_dom);
		vec3 summer_tint = mix(vec3(1.0), vec3(0.95, 0.99, 0.78), season_summer * 0.45 * green_dom);
		vec3 autumn_tint = mix(vec3(1.0), vec3(1.24, 0.86, 0.44), season_autumn * 0.78 * green_dom);
		col *= spring_tint * summer_tint * autumn_tint;

		// Soft multi-scale turf texture (keeps biome-blended corners harmonious) + real seamless grass blade map
		float det_grass = (use_detail_textures > 0.5) ? texture(surface_detail_tex, wp * 0.42).r : blades;
		col *= 1.0 + ((blades - 0.5) * 0.16 + (det_grass - 0.5) * 0.28 + (micro_tuft - 0.5) * 0.14 + (n_mid - 0.5) * 0.16) * detail_strength * 2.0;

		// Gentle drifting wind-wave sheen
		float wind_sheen = mix(0.96, 1.055, wind_gust * 0.70 + wind_ripple * 0.30 * nyq_mid) * smoothstep(0.55, 0.90, up_factor);
		col *= mix(1.0, wind_sheen, 0.75 * (1.0 - season_winter * 0.80));

		if (v_detail > 0.4) {
			// Roughland: warm sandy earth, dry grass tufts & subtle scrub
			float soil = smoothstep(0.46, 0.78, n_mid * 0.65 + n_macro * 0.35);
			float heather = smoothstep(0.64, 0.88, n_patch);
			col = mix(col, vec3(0.18, 0.135, 0.082), soil * 0.50);
			col = mix(col, vec3(0.19, 0.145, 0.095), heather * 0.24);
		} else {
			// Rare clustered wildflowers ONLY inside organic meadow patches (NO uniform polka dots!)
			float fl_zone = smoothstep(0.68, 0.86, fbm(wp * 0.34 + vec2(12.3, 4.7)));
			float active_fl = max(season_spring, season_summer * 0.28) * (1.0 - season_winter) * (1.0 - season_autumn * 0.85) * green_dom;
			if (fl_zone > 0.02 && active_fl > 0.02) {
				vec2 fuv = fract(wp * 14.0) - vec2(0.5);
				float flower_cell = hash21(floor(wp * 14.0));
				float fl_thresh = mix(0.975, 0.905, season_spring);
				float f_mask = step(fl_thresh, flower_cell) * fl_zone * active_fl * nyq_fine;
				float circle = 1.0 - smoothstep(0.19 - fw * 14.0, 0.19 + fw * 14.0, length(fuv));
				vec3 fl_col = flower_cell > 0.980 ? vec3(0.70, 0.68, 0.62)
					: (flower_cell > 0.955 ? vec3(0.62, 0.40, 0.48)
					: (flower_cell > 0.930 ? vec3(0.48, 0.38, 0.58) : vec3(0.60, 0.48, 0.14)));
				col = mix(col, fl_col, 0.52 * f_mask * circle);
			}
			// Clustered fallen copper/amber/crimson autumn leaves on meadows
			if (season_autumn > 0.08 && green_dom > 0.15) {
				float aut_zone = smoothstep(0.46, 0.78, fbm(wp * 0.45 + vec2(23.1, 8.9)));
				vec2 luv = fract(wp * 11.5 + vec2(3.1, 7.4)) - vec2(0.5);
				float leaf_cell = hash21(floor(wp * 11.5 + vec2(3.1, 7.4)));
				float l_mask = step(0.84, leaf_cell) * aut_zone * nyq_fine * season_autumn;
				float l_dot = 1.0 - smoothstep(0.18 - fw * 11.5, 0.18 + fw * 11.5, length(luv));
				vec3 l_col = leaf_cell > 0.95 ? vec3(0.40, 0.095, 0.035) : (leaf_cell > 0.90 ? vec3(0.52, 0.21, 0.038) : vec3(0.56, 0.36, 0.055));
				col = mix(col, l_col, 0.60 * l_mask * l_dot);
			}
		}
		bump = noise_grad(wp * 14.0, 0.15) * 0.11 * nyq_fine + noise_grad(wp * 2.4, 0.25) * 0.06 * nyq_mid;
		rough = mix(0.86, 0.96, blades);
		spec = 0.24 + wind_gust * 0.05;
	} else if (mat_id == 1) {
		// Farm Fields: crisp fine micro-furrows & rich organic crop rows (aligned gently with LifeCrops sin(coord*28)==+1 ridges!)
		float coord = (v_detail < 0.4) ? (wp.x + wp.y * 0.35) : (wp.y - wp.x * 0.35);
		float along = (v_detail < 0.4) ? (wp.y - wp.x * 0.35) : (wp.x + wp.y * 0.35);
		float nyq_row = 1.0 - smoothstep(0.06, 0.18, fwidth(coord) * 4.5);
		float nyq_micro = 1.0 - smoothstep(0.03, 0.11, fwidth(coord) * 9.0);
		float macro_row = sin(coord * 28.0) * nyq_row;
		float micro_row = (sin(coord * 84.0) * 0.62 + sin(coord * 140.0 + along * 4.0) * 0.38) * nyq_micro;
		float stalk_tex = (value_noise(vec2(coord * 18.0, along * 54.0)) - 0.5) * nyq_ultra;
		float clod_tex = (value_noise(wp * 36.0) - 0.5) * nyq_ultra;
		float df = (cos(coord * 28.0) * 0.36 * nyq_row + cos(coord * 84.0) * 0.64 * nyq_micro);
		float crop_wave = mix(0.95, 1.08, wind_gust * 0.62 + wind_ripple * 0.38 * nyq_mid);

		// Distinguish wheat/golden fields vs green crops cleanly
		float is_wheat = smoothstep(0.55, 0.92, base_col.r / max(base_col.g, 0.01));
		vec3 loam_dark = vec3(0.072, 0.044, 0.024);
		vec3 loam_ridge = vec3(0.125, 0.080, 0.045);
		vec3 damp_soil = mix(loam_dark, loam_ridge, clamp(0.45 + 0.24 * macro_row + 0.26 * micro_row + clod_tex * 0.36, 0.0, 1.0));

		vec3 spring_row = mix(vec3(0.095, 0.21, 0.052), vec3(0.155, 0.31, 0.072), clamp(0.45 + 0.34 * micro_row + stalk_tex * 0.45, 0.0, 1.0));
		vec3 wheat_summer = mix(vec3(0.32, 0.22, 0.06), vec3(0.54, 0.40, 0.12), clamp(0.48 + 0.20 * macro_row + 0.28 * micro_row + stalk_tex * 0.55 + (n_mid - 0.5) * 0.30, 0.0, 1.0)) * crop_wave;
		vec3 green_summer = mix(vec3(0.075, 0.19, 0.04), vec3(0.17, 0.33, 0.075), clamp(0.48 + 0.20 * macro_row + 0.28 * micro_row + stalk_tex * 0.50 + (n_mid - 0.5) * 0.28, 0.0, 1.0)) * crop_wave;
		vec3 summer_crop = mix(green_summer, wheat_summer, is_wheat);
		vec3 autumn_stubble = mix(loam_ridge * 0.92, vec3(0.39, 0.27, 0.082), clamp(0.38 + 0.24 * macro_row + 0.34 * micro_row + clod_tex * 0.35, 0.0, 1.0));

		// Softened row_band biased to crisp micro-rows avoids wide dark/green zebra bands in spring
		float row_band = mix(0.46, 0.94, smoothstep(-0.45, 0.55, micro_row * 0.65 + macro_row * 0.35));
		vec3 spring_soil = mix(loam_ridge * 0.95, vec3(0.135, 0.145, 0.065), 0.38);
		vec3 growing_col = mix(spring_soil, spring_row, clamp(0.35 + crop_growth * 1.15, 0.0, 1.0) * row_band);
		growing_col = mix(growing_col, summer_crop, smoothstep(0.32, 0.90, crop_growth));
		col = mix(growing_col, autumn_stubble, season_autumn * 0.86);
		col = mix(col, damp_soil, season_winter * (1.0 - smoothstep(0.05, 0.35, crop_growth)) * 0.78);

		bump = ((v_detail < 0.4) ? vec2(df, df * 0.35) : vec2(-df * 0.35, df)) * 0.19 + noise_grad(wp * 26.0, 0.14) * 0.07 * nyq_ultra;
		rough = clamp(0.93 - 0.09 * micro_row - wind_gust * 0.03 * crop_growth, 0.76, 0.97);
		spec = 0.24 + wind_gust * 0.05 * crop_growth;
	} else if (mat_id == 2) {
		// Soft mottled natural stone (harmonized warm-olive/granite tones — no dark slate camo blotches!)
		float mottle = mix(0.5, fbm(wp * 2.2) * 0.58 + value_noise(wp * 7.5) * 0.42, nyq_mid);
		float mineral = fbm(wp * 1.2 + vec2(31.2, 7.8));
		vec3 rock_hue = mix(vec3(0.92, 0.94, 0.88), vec3(1.06, 1.01, 0.91), mineral);
		col = base_col * rock_hue * (0.86 + 0.24 * mottle + (n_fine - 0.5) * 0.14);
		float lichen = smoothstep(0.62, 0.88, n_macro) * smoothstep(0.58, 0.92, up_factor);
		col = mix(col, base_col * vec3(0.84, 1.04, 0.74), lichen * 0.22);
		bump = noise_grad(wp * 7.8, 0.16) * 0.18 * nyq_fine + noise_grad(wp * 2.2, 0.25) * 0.10 * nyq_mid;
		rough = mix(0.76, 0.94, mottle);
		spec = 0.30;
	} else if (mat_id == 3) {
		// Arctic Snow: soft velvet sastrugi drifts & restrained circular ice-crystal glints
		float drift = sin(wp.x * 3.4 + wp.y * 2.1 + n_mid * 3.2) * 0.5 + 0.5;
		float fine_drift = sin(wp.x * 9.2 - wp.y * 6.2 + n_fine * 2.2) * 0.5 + 0.5;
		vec3 hollow = base_col * vec3(0.76, 0.84, 1.00);
		vec3 crest = base_col * vec3(0.96, 0.97, 0.98);
		col = mix(hollow, crest, drift * 0.74 + fine_drift * 0.26 * nyq_fine);
		vec2 g_uv = fract(wp * 34.0) - vec2(0.5);
		float glint_cell = hash21(floor(wp * 34.0));
		float glint_anim = 0.5 + 0.5 * sin(t * 2.2 + glint_cell * 62.83);
		float glint_dot = 1.0 - smoothstep(0.16, 0.34, length(g_uv));
		float frost = step(0.965, glint_cell) * glint_anim * glint_dot * nyq_ultra;
		bump = (noise_grad(wp * 3.2, 0.22) * 0.08 + noise_grad(wp * 11.0, 0.16) * 0.04 * nyq_fine) * nyq_mid;
		rough = mix(0.58, 0.18, frost);
		spec = mix(0.46, 0.88, frost);
	} else if (mat_id == 4) {
		// Sculpted Desert Dunes & Coastal Beach Sand (warm terracotta-ochre variation + crisp wind ripples)
		float dune_p = dot(wp, vec2(0.76, 0.65)) * 1.15 + n_macro * 4.2;
		float dune = sin(dune_p) * 0.5 + 0.5;
		float rip_p = dot(wp, vec2(0.84, 0.54)) * 20.0 + n_mid * 4.8;
		float ripple = mix(0.5, (sin(rip_p) + 0.24 * sin(rip_p * 2.0 - 0.8)) * 0.42 + 0.5, nyq_fine);
		float sand_grain = (value_noise(wp * 46.0) - 0.5) * nyq_ultra;
		float pebble = smoothstep(0.78, 0.94, value_noise(wp * 19.0 + vec2(7.1, 2.9))) * nyq_fine * (1.0 - dune * 0.5);
		vec3 sand_shadow = base_col * vec3(0.79, 0.66, 0.49);
		vec3 sand_sun = base_col * vec3(1.02, 0.94, 0.78);
		col = mix(sand_shadow, sand_sun, clamp(dune * 0.55 + ripple * 0.45, 0.0, 1.0));
		col *= (0.94 + (n_mid - 0.5) * 0.14 + sand_grain * 0.11);
		col = mix(col, base_col * vec3(0.62, 0.52, 0.40), pebble * 0.30);
		bump = (vec2(0.84, 0.54) * cos(rip_p) * 0.09 + vec2(0.76, 0.65) * cos(dune_p) * 0.05 + noise_grad(wp * 18.0, 0.14) * 0.05) * nyq_fine;
		if (v_detail > 0.5 && v_world_pos.y < 0.24) {
			// Damp coastal shoreline sand with subtle animated tide edge
			float tide_wob = sin(wp.x * 3.4 + wp.y * 2.7 + t * 1.4) * 0.018;
			float wet = smoothstep(0.23, 0.04, v_world_pos.y + tide_wob);
			col *= mix(1.0, 0.54, wet);
			rough = mix(0.88, 0.18, wet);
			spec = mix(0.26, 0.80, wet);
		} else {
			rough = mix(0.90, 0.84, sand_grain + 0.5);
			spec = 0.26;
		}
	} else if (mat_id == 5) {
		// Urban Paving / Sidewalk Concrete / Cobblestones
		float scale = (v_detail > 0.25) ? 6.0 : 3.0;
		vec2 puv_scaled = wp * scale;
		vec2 puv = fract(puv_scaled);
		float tile_rnd = hash21(floor(puv_scaled));
		float tile_hue = hash21(floor(puv_scaled) + vec2(17.1, 4.9));
		float fw_p = max(fwidth(puv_scaled.x), fwidth(puv_scaled.y));
		float seam = min(min(puv.x, 1.0 - puv.x), min(puv.y, 1.0 - puv.y));
		float mortar = smoothstep(0.04 - fw_p, 0.04 + fw_p, seam);
		float nyq_p = 1.0 - smoothstep(0.32, 0.82, fw_p);
		mortar = mix(0.92, mortar, nyq_p);
		vec3 stone_var = mix(vec3(0.94, 0.95, 0.99), vec3(1.05, 1.00, 0.93), tile_hue);
		col = base_col * stone_var * (0.86 + 0.22 * mix(0.5, tile_rnd, nyq_p) + (n_fine - 0.5) * 0.10) * mix(0.58, 1.0, mortar);
		vec2 bevel = vec2(0.5 - puv.x, 0.5 - puv.y) * (1.0 - mortar) * 0.22;
		bump = (bevel + noise_grad(wp * 14.0, 0.14) * 0.05) * nyq_p;
		rough = mix(0.94, 0.76, mortar);
		spec = 0.34;
	} else if (mat_id == 6) {
		if (v_detail > 0.5) {
			// Classic Dutch running-bond red brick (klinker) inner-city streets
			float row = floor(wp.y * 16.0);
			vec2 bcoord = vec2(wp.x * 8.0 + mod(row, 2.0) * 0.5, wp.y * 16.0);
			vec2 buv = fract(bcoord);
			float fw_b = max(fwidth(bcoord.x), fwidth(bcoord.y));
			float nyq_b = 1.0 - smoothstep(0.28, 0.78, fw_b);
			float seam = min(min(buv.x, 1.0 - buv.x), min(buv.y, 1.0 - buv.y));
			float mortar = mix(0.88, smoothstep(0.065 - fw_b, 0.065 + fw_b, seam), nyq_b);
			float brnd = hash21(floor(bcoord));
			float bhue = hash21(floor(bcoord) + vec2(11.3, 27.7));
			float wear = mix(0.5, fbm(wp * 1.4), nyq_mid);
			vec3 kiln_tint = mix(vec3(0.72, 0.64, 0.62), vec3(1.20, 1.06, 0.88), bhue);
			vec3 brick_col = base_col * kiln_tint * (0.84 + 0.30 * mix(0.5, brnd, nyq_b));
			vec3 mortar_col = base_col * vec3(0.38, 0.42, 0.46);
			col = mix(mortar_col, brick_col, mortar) * (0.94 + 0.12 * wear);
			vec2 bevel = vec2(0.5 - buv.x, 0.5 - buv.y) * (1.0 - mortar) * 0.24;
			bump = (bevel + noise_grad(wp * 26.0, 0.12) * 0.08) * nyq_b;
			rough = mix(0.92, 0.72, mortar);
			spec = 0.34;
		} else {
			// Weathered charcoal-slate Asphalt Roads & Airport Tarmac with real granite aggregate grit, tire tracks & tar cracks
			float agg_tex = (use_detail_textures > 0.5) ? texture(surface_detail_tex, wp * 1.4).g : mix(0.5, value_noise(wp * 52.0), nyq_ultra);
			float agg = mix(0.5, agg_tex, nyq_fine);
			float wear = mix(0.5, fbm(wp * 1.35), nyq_mid);
			float track_u = abs(fract(wp.x) - 0.5);
			float track_v = abs(fract(wp.y) - 0.5);
			float tire_band = smoothstep(0.09, 0.16, track_u) * (1.0 - smoothstep(0.24, 0.31, track_u))
			                + smoothstep(0.09, 0.16, track_v) * (1.0 - smoothstep(0.24, 0.31, track_v));
			tire_band = clamp(tire_band * 0.52, 0.0, 0.52) * nyq_mid;
			float crack_tar = (1.0 - smoothstep(0.012, 0.042, abs(fbm(wp * 2.8 + vec2(5.1, 13.7)) - 0.5))) * nyq_fine;
			// Lift dark rubber-black asphalt into realistic weathered warm charcoal-slate
			vec3 asphalt_base = max(base_col * 1.28, vec3(0.062, 0.065, 0.072));
			col = asphalt_base * (0.80 + 0.38 * agg) * (0.90 + 0.18 * wear) * (1.0 - tire_band * 0.18) * mix(1.0, 0.68, crack_tar * 0.60);
			bump = noise_grad(wp * 38.0, 0.12) * 0.16 * nyq_ultra;
			rough = clamp(mix(0.84, 0.58, tire_band + crack_tar * 0.4), 0.52, 0.90);
			spec = mix(0.36, 0.56, tire_band);
		}
	} else if (mat_id == 7) {
		if (v_detail > 0.5) {
			// Crushed Granite Rail Ballast with multi-tone gravel & subtle iron brake-dust
			float pebble_tex = (use_detail_textures > 0.5) ? texture(surface_detail_tex, wp * 1.8).g : value_noise(wp * 42.0);
			float pebble = mix(0.5, pebble_tex, nyq_fine);
			float speck = mix(0.5, value_noise(wp * 21.0 + vec2(8.3, 4.1)), nyq_fine);
			float dust = fbm(wp * 1.6);
			col = base_col * (0.62 + 0.58 * pebble + (speck - 0.5) * 0.24) * mix(vec3(1.0), vec3(1.12, 0.88, 0.72), dust * 0.30);
			bump = noise_grad(wp * 32.0, 0.10) * 0.26 * nyq_ultra;
			rough = 0.94;
		} else {
			// Warm European Ashlar Stone Retaining Walls with chiseled texture & damp moss base
			vec2 suv = vec2(v_world_pos.x + v_world_pos.z, v_world_pos.y);
			float row = floor(suv.y * 5.0);
			vec2 bcoord = vec2(suv.x * 2.8 + mod(row, 2.0) * 0.5, suv.y * 5.0);
			vec2 buv = fract(bcoord);
			float fw_b = max(fwidth(bcoord.x), fwidth(bcoord.y));
			float brnd = hash21(floor(bcoord));
			float bhue = hash21(floor(bcoord) + vec2(7.3, 19.1));
			float seam = min(min(buv.x, 1.0 - buv.x), min(buv.y, 1.0 - buv.y));
			float nyq_b = 1.0 - smoothstep(0.32, 0.82, fw_b);
			float mortar = mix(0.90, smoothstep(0.042 - fw_b, 0.042 + fw_b, seam), nyq_b);
			float det_st = (use_detail_textures > 0.5) ? texture(surface_detail_tex, suv * 0.9).b : 0.5;
			float damp_moss = (1.0 - smoothstep(0.0, 0.55, fract(v_world_pos.y * 0.85 + 0.15))) * smoothstep(0.35, 0.78, fbm(wp * 2.8)) * 0.36;
			vec3 warm_stone = mix(vec3(0.90, 0.88, 0.85), vec3(1.12, 1.02, 0.86), bhue);
			col = base_col * warm_stone * (0.72 + 0.34 * mix(0.5, brnd, nyq_b) + (det_st - 0.5) * 0.22) * mix(0.44, 1.0, mortar);
			col = mix(col, col * vec3(0.62, 0.84, 0.52), damp_moss);
			bump = (noise_grad(suv * 14.0, 0.12) * 0.22 + vec2(0.5 - buv.x, 0.5 - buv.y) * (1.0 - mortar) * 0.24) * nyq_b;
			rough = mix(0.96, 0.86, mortar);
		}
	} else if (mat_id == 8) {
		// Subtle sandy seabed silt ripples (whisper-soft underwater caustic glint only, zero neon soup)
		float sil = sin(wp.x * 8.0 + wp.y * 6.0 + n_mid * 2.0) * 0.5 + 0.5;
		float ca1 = value_noise(wp * 5.2 + vec2(t * 0.26, -t * 0.20));
		float ca2 = value_noise(wp * 6.8 + vec2(-t * 0.22, t * 0.28));
		float caust = pow(clamp(1.0 - abs(ca1 - ca2) * 3.0, 0.0, 1.0), 4.0) * nyq_mid;
		col = base_col * (0.84 + 0.22 * sil) + vec3(0.015, 0.032, 0.040) * caust;
		rough = 0.94;
	} else if (mat_id == 9) {
		if (v_detail > 0.6) {
			// Brushed Steel Rails (satin metallic — zero blinding grazing white sun streak!)
			col = base_col * (0.86 + 0.14 * n_fine);
			metal = 0.74;
			rough = 0.36;
			spec = 0.62;
		} else if (v_detail > 0.2) {
			// Creosote Timber Sleepers
			col = base_col * (0.78 + 0.34 * mix(0.5, value_noise(wp * 28.0), nyq_ultra));
			bump = noise_grad(wp * 24.0, 0.12) * 0.09 * nyq_ultra;
			rough = 0.90;
		} else {
			// Road Paint Stripes & Airport Markings (subtle worn grit)
			col = base_col * (0.88 + 0.14 * n_fine);
			rough = 0.66;
			spec = 0.40;
		}
	} else if (mat_id == 10) {
		// Dedicated Square / Plaza Paving (4 distinct real-world Dutch stone & brick patterns)
		if (v_detail < 0.25) {
			// Royal Belgian Bluestone & Decorative Mosaic (Dam Square, Beursplein, Spui)
			vec2 psc = wp * 4.5;
			vec2 cell = floor(psc);
			vec2 puv = fract(psc);
			float fw_p = max(fwidth(psc.x), fwidth(psc.y));
			float nyq_p = 1.0 - smoothstep(0.28, 0.78, fw_p);
			float seam = min(min(puv.x, 1.0 - puv.x), min(puv.y, 1.0 - puv.y));
			float mortar = mix(0.90, smoothstep(0.048 - fw_p, 0.048 + fw_p, seam), nyq_p);
			float checker = mod(cell.x + cell.y, 2.0);
			float rnd = hash21(cell);
			float hue = hash21(cell + vec2(19.7, 3.1));
			vec3 stone_var = mix(vec3(0.90, 0.92, 0.96), vec3(1.06, 1.04, 0.99), hue);
			float diag = smoothstep(0.45, 0.50, abs(fract((wp.x + wp.y) * 0.5) - 0.5)) * 0.08 * nyq_mid;
			vec3 tile_col = base_col * stone_var * mix(0.93, 1.07, checker) * (0.90 + 0.18 * mix(0.5, rnd, nyq_p) - diag);
			col = mix(base_col * vec3(0.48, 0.48, 0.50), tile_col, mortar);
			vec2 bevel = vec2(0.5 - puv.x, 0.5 - puv.y) * (1.0 - mortar) * 0.20;
			bump = (bevel + noise_grad(wp * 20.0, 0.12) * 0.05) * nyq_p;
			rough = mix(0.92, 0.68, mortar);
			spec = 0.38;
		} else if (v_detail < 0.50) {
			// Historic Dutch Cobblestones / Kinderkopjes (Nieuwmarkt, Waterlooplein, Noordermarkt, Grote Markt Haarlem)
			float row = floor(wp.y * 12.0);
			vec2 ccoord = vec2(wp.x * 10.0 + mod(row, 2.0) * 0.5, wp.y * 12.0);
			vec2 cuv = fract(ccoord);
			vec2 cid = floor(ccoord);
			float fw_c = max(fwidth(ccoord.x), fwidth(ccoord.y));
			float nyq_c = 1.0 - smoothstep(0.28, 0.78, fw_c);
			vec2 d_edge = abs(cuv - vec2(0.5));
			float round_d = length(max(d_edge - vec2(0.26), vec2(0.0)));
			float stone_m = mix(0.86, 1.0 - smoothstep(0.14 - fw_c, 0.19 + fw_c, round_d), nyq_c);
			float crnd = hash21(cid);
			float chue = hash21(cid + vec2(7.9, 23.3));
			vec3 sett_tint = mix(vec3(0.76, 0.76, 0.80), vec3(1.16, 1.06, 0.94), chue);
			vec3 sett_col = base_col * sett_tint * (0.78 + 0.36 * mix(0.5, crnd, nyq_c));
			col = mix(base_col * vec3(0.36, 0.35, 0.33), sett_col, stone_m);
			vec2 bevel = (vec2(0.5) - cuv) * (1.0 - stone_m) * 0.34;
			bump = (bevel + noise_grad(wp * 28.0, 0.12) * 0.08) * nyq_c;
			rough = mix(0.95, 0.64, stone_m);
			spec = 0.40;
		} else if (v_detail < 0.75) {
			// Warm Dutch Plaza Bricks / Plein Klinkers (Rembrandtplein, Leidseplein, Marie Heinekenplein, Mercatorplein)
			float row = floor(wp.y * 14.0);
			vec2 bcoord = vec2(wp.x * 7.5 + mod(row, 2.0) * 0.5, wp.y * 14.0);
			vec2 buv = fract(bcoord);
			float fw_b = max(fwidth(bcoord.x), fwidth(bcoord.y));
			float nyq_b = 1.0 - smoothstep(0.28, 0.78, fw_b);
			float seam = min(min(buv.x, 1.0 - buv.x), min(buv.y, 1.0 - buv.y));
			float mortar = mix(0.88, smoothstep(0.060 - fw_b, 0.060 + fw_b, seam), nyq_b);
			float brnd = hash21(floor(bcoord));
			float bhue = hash21(floor(bcoord) + vec2(13.1, 29.3));
			vec3 kiln_tint = mix(vec3(0.76, 0.66, 0.62), vec3(1.18, 1.05, 0.88), bhue);
			vec3 brick_col = base_col * kiln_tint * (0.86 + 0.26 * mix(0.5, brnd, nyq_b));
			// Subtle pale granite trim band every tile border for authentic square framing
			vec2 tuv = fract(wp);
			float border = 1.0 - smoothstep(0.04, 0.065, min(min(tuv.x, 1.0 - tuv.x), min(tuv.y, 1.0 - tuv.y)));
			col = mix(base_col * vec3(0.42, 0.41, 0.40), brick_col, mortar);
			col = mix(col, base_col * vec3(1.22, 1.20, 1.18), border * 0.32 * nyq_mid);
			vec2 bevel = vec2(0.5 - buv.x, 0.5 - buv.y) * (1.0 - mortar) * 0.22;
			bump = (bevel + noise_grad(wp * 24.0, 0.12) * 0.06) * nyq_b;
			rough = mix(0.92, 0.72, mortar);
			spec = 0.34;
		} else {
			// Contemporary Architectural Granite Flagstones (Stationsplein, Museumplein, Frederiksplein, ArenA Boulevard, Gustav Mahlerplein)
			vec2 gsc = vec2(wp.x * 2.5, wp.y * 5.0);
			float row = floor(gsc.y);
			gsc.x += mod(row, 2.0) * 0.5;
			vec2 guv = fract(gsc);
			vec2 gid = floor(gsc);
			float fw_g = max(fwidth(gsc.x), fwidth(gsc.y));
			float nyq_g = 1.0 - smoothstep(0.28, 0.78, fw_g);
			float seam = min(min(guv.x, 1.0 - guv.x) * 2.0, min(guv.y, 1.0 - guv.y));
			float mortar = mix(0.92, smoothstep(0.042 - fw_g, 0.042 + fw_g, seam), nyq_g);
			float grnd = hash21(gid);
			float speckle = (value_noise(wp * 42.0) - 0.5) * 0.08 * nyq_ultra;
			col = mix(base_col * vec3(0.46, 0.48, 0.50), base_col * (0.90 + 0.18 * mix(0.5, grnd, nyq_g) + speckle), mortar);
			bump = (vec2(0.5 - guv.x, 0.5 - guv.y) * (1.0 - mortar) * 0.16 + noise_grad(wp * 32.0, 0.12) * 0.05) * nyq_g;
			rough = mix(0.90, 0.62, mortar);
			spec = 0.42;
		}
	}

	// Crisp slope-driven geological rock strata on hillsides & cliffs (including steep snow peaks!)
	if (mat_id <= 2 && slope > 0.14) {
		float strata_w = v_world_pos.y * 16.0 + n_mid * 3.8 + n_macro * 1.8;
		float strata = sin(strata_w) * 0.5 + 0.5;
		float crack = smoothstep(0.84, 0.98, abs(sin(strata_w * 0.5 + 0.6))) * nyq_mid;
		vec3 rock_dark = vec3(0.088, 0.082, 0.076);
		vec3 rock_light = vec3(0.24, 0.21, 0.18);
		vec3 rock_col = mix(rock_dark, rock_light, strata) * (0.82 + 0.34 * n_fine) * mix(1.0, 0.62, crack);
		float rock_blend = smoothstep(0.14, 0.38, slope) * 0.86;
		col = mix(col, rock_col, rock_blend);
		bump += (noise_grad(wp * 10.0, 0.15) * 0.24 + vec2(0.0, cos(strata_w) * 0.18)) * rock_blend * nyq_fine;
		rough = mix(rough, 0.80, rock_blend);
		spec = mix(spec, 0.34, rock_blend);
	} else if (mat_id == 3 && slope > 0.38) {
		float strata_s = sin(v_world_pos.y * 16.0 + n_mid * 3.5) * 0.5 + 0.5;
		vec3 alpine_rock = mix(vec3(0.10, 0.105, 0.12), vec3(0.24, 0.24, 0.25), strata_s) * (0.86 + 0.28 * n_fine);
		float shed = smoothstep(0.38, 0.60, slope) * (0.45 + 0.55 * n_mid);
		col = mix(col, alpine_rock, shed * 0.84);
		bump += noise_grad(wp * 9.0, 0.15) * shed * 0.18 * nyq_fine;
		rough = mix(rough, 0.80, shed);
	}

	// Dynamic seasonal snow blanket (strictly 0 on Tropic/Toyland; keeps cliffs, roads & rails readable!)
	if (season_winter > 0.01 && mat_id != 3 && mat_id != 8) {
		float snow_noise = fbm(wp * 1.65 + vec2(4.1, 8.7));
		float snow_drift = sin(wp.x * 3.1 + wp.y * 2.0 + n_mid * 2.8) * 0.5 + 0.5;
		float slope_keep = smoothstep(0.42, 0.14, slope);
		float patch_m = smoothstep(0.86 - season_winter * 0.84, 1.02 - season_winter * 0.52, snow_noise * 0.58 + n_macro * 0.42);
		float w_cov = 0.0;
		if (mat_id == 0) {
			w_cov = patch_m * slope_keep * (v_detail > 0.4 ? 0.82 : 0.96);
		} else if (mat_id == 1) {
			float f_coord = (v_detail < 0.4) ? (wp.x + wp.y * 0.35) : (wp.y - wp.x * 0.35);
			float fur_w = smoothstep(0.15, 0.85, sin(f_coord * 28.0) * 0.5 + 0.5);
			w_cov = patch_m * slope_keep * mix(0.68, 0.96, fur_w * (1.0 - season_winter) + season_winter);
		} else if (mat_id == 2) {
			w_cov = patch_m * slope_keep * (0.74 + 0.18 * n_mid);
		} else if (mat_id == 4) {
			float dry_m = smoothstep(0.08, 0.26, v_world_pos.y);
			w_cov = patch_m * slope_keep * 0.48 * dry_m;
		} else if (mat_id == 5) {
			w_cov = patch_m * 0.36;
		} else if (mat_id == 6) {
			float edge_frost = smoothstep(0.56, 0.90, snow_noise);
			w_cov = edge_frost * season_winter * 0.14;
		} else if (mat_id == 7) {
			w_cov = (v_detail > 0.5 ? 0.38 : 0.0) * patch_m;
		} else if (mat_id == 9) {
			w_cov = (v_detail > 0.2 && v_detail <= 0.6) ? (patch_m * 0.24) : 0.0;
		} else if (mat_id == 10) {
			w_cov = patch_m * 0.28;
		}
		w_cov = clamp(w_cov * smoothstep(0.01, 0.25, season_winter), 0.0, 0.96);
		if (w_cov > 0.005) {
			vec3 w_hollow = vec3(0.45, 0.52, 0.66);
			vec3 w_crest = vec3(0.63, 0.68, 0.76);
			vec3 w_snow = mix(w_hollow, w_crest, snow_drift * 0.72 + n_fine * 0.28);
			vec2 wg_uv = fract(wp * 30.0) - vec2(0.5);
			float wg_cell = hash21(floor(wp * 30.0));
			float wg_dot = 1.0 - smoothstep(0.16, 0.34, length(wg_uv));
			float wg_spark = step(0.968, wg_cell) * (0.5 + 0.5 * sin(t * 2.1 + wg_cell * 50.0)) * wg_dot * nyq_ultra;
			col = mix(col, w_snow, w_cov);
			bump = mix(bump, noise_grad(wp * 3.4, 0.22) * 0.06 * nyq_mid, w_cov * 0.75);
			rough = mix(rough, mix(0.64, 0.20, wg_spark), w_cov);
			spec = mix(spec, mix(0.36, 0.82, wg_spark), w_cov);
		}
	}

	// Height-driven seamless shoreline sand on gentle beaches ONLY (steep sea cliffs stay damp rock!)
	if (mat_id == 0 || mat_id == 2 || mat_id == 4) {
		float h_above_sea = v_world_pos.y - sea_level;
		if (h_above_sea < 0.22 && h_above_sea > -0.25) {
			float sh_noise = (fbm(wp * 1.45 + vec2(6.3, 1.9)) - 0.5) * 0.10;
			float gentle_slope = smoothstep(0.68, 0.90, up_factor);
			float cliff_wet_m = (1.0 - gentle_slope) * (1.0 - smoothstep(-0.02, 0.12 + sh_noise * 0.3, h_above_sea));
			float shore_dry = (1.0 - smoothstep(0.06, 0.20 + sh_noise, h_above_sea)) * gentle_slope;
			float shore_wet = (1.0 - smoothstep(-0.02, 0.075 + sh_noise * 0.3, h_above_sea)) * gentle_slope;
			vec3 sand_dry = vec3(0.46, 0.39, 0.26) * (0.88 + 0.24 * n_fine);
			vec3 sand_wet = vec3(0.18, 0.15, 0.11) * (0.86 + 0.28 * n_fine);
			vec3 cliff_damp = vec3(0.12, 0.125, 0.13) * (0.84 + 0.30 * n_fine);
			float dry_w = shore_dry * (1.0 - season_winter * 0.55) * 0.72;
			col = mix(col, sand_dry, dry_w);
			col = mix(col, sand_wet, shore_wet * 0.82);
			col = mix(col, cliff_damp, cliff_wet_m * 0.78);
			rough = mix(rough, 0.34, max(shore_wet, cliff_wet_m) * 0.72);
			spec = mix(spec, 0.56, max(shore_wet, cliff_wet_m) * 0.62);
		}
	}

	// Synchronized drifting cloud shadows matching sky dome, water & buildings!
	if (mat_id <= 7 || mat_id == 10) {
		if (use_detail_textures > 0.5) {
			vec2 c_uv = wp * 0.022 + vec2(-t * 0.0085, -t * 0.0052);
			float c_d = texture(surface_detail_tex, c_uv).a;
			float c_sh = smoothstep(0.46, 0.78, c_d) * (1.0 - season_winter * 0.35);
			col *= mix(vec3(1.04, 1.02, 0.96), vec3(0.76, 0.82, 0.94), c_sh * 0.44);
		} else {
			vec2 c_uv = wp * 0.048 + vec2(-t * 0.011, -t * 0.007);
			float c_n = fbm(c_uv);
			float sun_patch = smoothstep(0.34, 0.68, c_n);
			col *= mix(vec3(0.89, 0.92, 0.98), vec3(1.03, 1.01, 0.97), sun_patch);
		}
	}

	// Distance-faded subtle tile boundary only on natural ground
	if (mat_id <= 4) {
		vec2 tile_uv = fract(wp);
		float edge_dist = min(min(tile_uv.x, 1.0 - tile_uv.x), min(tile_uv.y, 1.0 - tile_uv.y));
		float grid_line = 1.0 - smoothstep(0.01 - fw, 0.022 + fw, edge_dist);
		col *= 1.0 - grid_line * grid_strength * smoothstep(0.70, 0.95, up_factor);
	}

	// Transform world-space normal perturbation into VIEW SPACE for Godot 4
	vec3 up_ref = abs(w_n.y) > 0.85 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
	vec3 t_x = normalize(cross(up_ref, w_n));
	vec3 t_y = normalize(cross(w_n, t_x));
	vec3 w_pert = normalize(w_n + t_x * bump.x + t_y * bump.y);
	NORMAL = normalize((VIEW_MATRIX * vec4(w_pert, 0.0)).xyz);

	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = clamp(rough, 0.05, 1.0);
	METALLIC = metal;
	SPECULAR = spec;
}
