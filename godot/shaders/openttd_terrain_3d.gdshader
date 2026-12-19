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
	float rough = 0.88;
	float metal = 0.02;
	float spec = 0.34;
	vec2 bump = vec2(0.0);

	vec2 wp = v_world_pos.xz;
	float fw = max(max(fwidth(wp.x), fwidth(wp.y)), 0.001);
	float nyq_mid = 1.0 - smoothstep(0.18, 0.45, fw);
	float nyq_fine = 1.0 - smoothstep(0.05, 0.14, fw);
	float nyq_ultra = 1.0 - smoothstep(0.015, 0.045, fw);
	float n_macro = fbm(wp * 0.45);
	float n_mid = mix(0.5, fbm(wp * 2.4), nyq_mid);
	float n_fine = mix(0.5, value_noise(wp * 14.0), nyq_fine);

	// Gentle wind wave envelope used for grass & crop fields
	vec2 wind_dir = vec2(0.84, 0.54);
	float wind_p = dot(wp, wind_dir) * 1.15 - t * 1.25 + n_macro * 2.2;
	float wind_gust = sin(wind_p) * 0.5 + 0.5;
	float wind_ripple = sin(dot(wp, wind_dir) * 3.8 - t * 2.8 + n_mid * 3.0) * 0.5 + 0.5;

	if (mat_id == 0) {
		// Natural Grass / Meadow / Roughland — multi-scale meadow patches + seasonal shifts + gentle breeze sheen
		float blades = mix(0.5, value_noise(wp * 28.0 + vec2(wind_gust * 0.06, 0.0)), nyq_ultra);
		float n_region = fbm(wp * 0.12);
		float n_patch = fbm(wp * 0.85 + vec2(9.4, 21.2));
		vec3 warm_grass = base_col * vec3(1.24, 1.14, 0.70);
		vec3 deep_grass = base_col * vec3(0.68, 0.88, 0.66);
		vec3 clover_tint = base_col * vec3(0.92, 1.12, 0.82);
		col = mix(deep_grass, warm_grass, clamp(n_macro * 0.58 + n_region * 0.42, 0.0, 1.0));
		col = mix(col, clover_tint, smoothstep(0.56, 0.82, n_patch) * 0.28);
		// Seasonal meadow tinting (spring fresh emerald, summer lush deep green, autumn olive-gold)
		vec3 spring_tint = mix(vec3(1.0), vec3(0.93, 1.14, 0.88), season_spring * 0.62);
		vec3 autumn_tint = mix(vec3(1.0), vec3(1.16, 0.94, 0.60), season_autumn * 0.66);
		col *= spring_tint * autumn_tint;
		col *= 1.0 + ((blades - 0.5) * 0.24 + (n_mid - 0.5) * 0.22) * detail_strength * 2.2;
		// Subtle drifting wind-wave sheen across meadows
		float wind_sheen = mix(0.96, 1.065, wind_gust * 0.70 + wind_ripple * 0.30 * nyq_mid) * smoothstep(0.55, 0.90, up_factor);
		col *= mix(1.0, wind_sheen, 0.85 * (1.0 - season_winter * 0.75));
		if (v_detail > 0.4) {
			// Roughland sandy soil, pebbles & scrub tufts
			float soil = smoothstep(0.50, 0.76, n_mid);
			float heather = smoothstep(0.68, 0.88, n_patch);
			col = mix(col, vec3(0.16, 0.12, 0.075), soil * 0.58);
			col = mix(col, vec3(0.17, 0.14, 0.10), heather * 0.26);
		} else {
			// Smooth circular anti-aliased meadow wildflower flecks (boosted pastel clusters in spring, fallen leaves in autumn)
			vec2 fuv = fract(wp * 11.0) - vec2(0.5);
			float flower_cell = hash21(floor(wp * 11.0));
			float fl_thresh = mix(0.952, 0.905, season_spring) + season_winter * 0.06;
			float f_mask = step(fl_thresh, flower_cell) * step(0.48, blades) * nyq_fine * (1.0 - season_winter);
			float circle = 1.0 - smoothstep(0.22 - fw * 11.0, 0.22 + fw * 11.0, length(fuv));
			vec3 fl_col = flower_cell > 0.978 ? vec3(0.76, 0.74, 0.68)
				: (flower_cell > 0.958 ? vec3(0.68, 0.46, 0.56)
				: (flower_cell > 0.935 ? vec3(0.54, 0.44, 0.66) : vec3(0.64, 0.53, 0.16)));
			col = mix(col, fl_col, (0.50 + 0.12 * season_spring) * f_mask * circle);
			if (season_autumn > 0.08) {
				vec2 luv = fract(wp * 9.5 + vec2(3.1, 7.4)) - vec2(0.5);
				float leaf_cell = hash21(floor(wp * 9.5 + vec2(3.1, 7.4)));
				float l_mask = step(0.86, leaf_cell) * nyq_fine * season_autumn;
				float l_dot = 1.0 - smoothstep(0.20 - fw * 9.5, 0.20 + fw * 9.5, length(luv));
				vec3 l_col = leaf_cell > 0.95 ? vec3(0.44, 0.11, 0.04) : (leaf_cell > 0.91 ? vec3(0.56, 0.24, 0.04) : vec3(0.58, 0.40, 0.06));
				col = mix(col, l_col, 0.58 * l_mask * l_dot);
			}
		}
		bump = noise_grad(wp * 13.0, 0.15) * 0.10 * nyq_fine + noise_grad(wp * 2.5, 0.25) * 0.06 * nyq_mid;
		rough = mix(0.84, 0.94, blades) - wind_gust * 0.05;
		spec = 0.28 + wind_gust * 0.08;
	} else if (mat_id == 1) {
		// Farm Fields with directional plowed furrows, seasonal crop growth cycle & gentle wind ripples
		float coord = (v_detail < 0.4) ? (wp.x + wp.y * 0.35) : (wp.y - wp.x * 0.35);
		float nyq_furrow = 1.0 - smoothstep(0.06, 0.18, fwidth(coord) * 4.5);
		float furrow = (sin(coord * 28.0) + 0.18 * sin(coord * 56.0)) * nyq_furrow;
		float df = cos(coord * 28.0) * nyq_furrow;
		float stalk = (value_noise(wp * 32.0) - 0.5) * nyq_ultra;
		float crop_wave = mix(0.95, 1.09, wind_gust * 0.62 + wind_ripple * 0.38 * nyq_mid);

		vec3 damp_soil = vec3(0.11, 0.075, 0.045) * (0.84 + 0.28 * furrow + (n_fine - 0.5) * 0.16);
		vec3 spring_sprout = vec3(0.12, 0.34, 0.06) * (0.86 + 0.26 * furrow + stalk * 0.16);
		vec3 summer_crop = base_col * (0.85 + 0.24 * furrow + (n_fine - 0.5) * 0.14 + stalk * 0.12) * crop_wave;
		vec3 autumn_stubble = mix(vec3(0.13, 0.09, 0.05), vec3(0.42, 0.30, 0.09), clamp(0.42 + 0.48 * furrow, 0.0, 1.0)) * (0.90 + (n_fine - 0.5) * 0.18);

		float row_band = smoothstep(-0.35, 0.65, furrow);
		vec3 growing_col = mix(damp_soil, spring_sprout, clamp(crop_growth * 1.8, 0.0, 1.0) * (0.28 + 0.72 * row_band));
		growing_col = mix(growing_col, summer_crop, smoothstep(0.32, 0.90, crop_growth));
		col = mix(growing_col, autumn_stubble, season_autumn * 0.85);
		// Retain crisp bare soil furrow look in deep winter before snow cover
		col = mix(col, damp_soil, season_winter * (1.0 - smoothstep(0.05, 0.35, crop_growth)) * 0.75);

		bump = ((v_detail < 0.4) ? vec2(df, df * 0.35) : vec2(-df * 0.35, df)) * 0.18;
		rough = clamp(0.92 - 0.12 * furrow - wind_gust * 0.04 * crop_growth, 0.72, 0.96);
		spec = 0.28 + wind_gust * 0.06 * crop_growth;
	} else if (mat_id == 2) {
		// Rocky Ground: fractured granite strata, mineral veins & lichen
		float crack_n = abs(fbm(wp * 3.1) - 0.5) * 2.0;
		float crack = mix(0.5, smoothstep(0.08, 0.28, crack_n), nyq_mid);
		float mineral = fbm(wp * 1.1 + vec2(31.2, 7.8));
		vec3 rock_hue = mix(vec3(0.92, 0.92, 0.98), vec3(1.08, 1.02, 0.94), mineral);
		col = base_col * rock_hue * (0.68 + 0.46 * crack + (n_fine - 0.5) * 0.24);
		float lichen = smoothstep(0.66, 0.84, n_macro) * smoothstep(0.62, 0.92, up_factor);
		col = mix(col, base_col * vec3(0.84, 1.18, 0.70), lichen * 0.38);
		bump = noise_grad(wp * 8.5, 0.16) * 0.24 * nyq_fine + noise_grad(wp * 2.2, 0.25) * 0.12 * nyq_mid;
		rough = mix(0.66, 0.94, crack);
		spec = 0.38;
	} else if (mat_id == 3) {
		// Snow: wind-sculpted sastrugi drifts & restrained Nyquist-safe frost sparkle
		float drift = sin(wp.x * 3.6 + wp.y * 2.2 + n_mid * 3.2) * 0.5 + 0.5;
		float fine_drift = sin(wp.x * 9.5 - wp.y * 6.5 + n_fine * 2.0) * 0.5 + 0.5;
		vec3 hollow = base_col * vec3(0.82, 0.90, 1.04);
		vec3 crest = base_col * vec3(1.02, 1.02, 1.00);
		col = mix(hollow, crest, drift * 0.75 + fine_drift * 0.25 * nyq_fine);
		// Restrained crisp circular ice-crystal glints
		vec2 g_uv = fract(wp * 34.0) - vec2(0.5);
		float glint_cell = hash21(floor(wp * 34.0));
		float glint_anim = 0.5 + 0.5 * sin(t * 2.4 + glint_cell * 62.83);
		float glint_dot = 1.0 - smoothstep(0.16, 0.34, length(g_uv));
		float frost = step(0.962, glint_cell) * glint_anim * glint_dot * nyq_ultra;
		bump = (noise_grad(wp * 3.2, 0.22) * 0.08 + noise_grad(wp * 11.0, 0.16) * 0.04 * nyq_fine) * nyq_mid;
		rough = mix(0.48, 0.14, frost);
		spec = mix(0.62, 0.95, frost);
	} else if (mat_id == 4) {
		// Desert & Coastal Beach Sand with crisp wind dunes & lively wet shoreline shimmer
		float ripple_p = wp.x * 16.0 + wp.y * 10.0 + n_mid * 4.2;
		float ripple = mix(0.5, sin(ripple_p) * 0.5 + 0.5, nyq_fine);
		float sand_grain = (value_noise(wp * 42.0) - 0.5) * nyq_ultra;
		vec3 dune_cool = base_col * vec3(0.91, 0.88, 0.84);
		vec3 dune_warm = base_col * vec3(1.08, 1.03, 0.90);
		col = mix(dune_cool, dune_warm, ripple) * (0.94 + (n_fine - 0.5) * 0.12 + sand_grain * 0.10);
		bump = (vec2(cos(ripple_p), cos(ripple_p) * 0.62) * 0.07 + noise_grad(wp * 16.0, 0.14) * 0.05) * nyq_fine;
		if (v_detail > 0.5 && v_world_pos.y < 0.24) {
			// Wet shoreline sand with subtle animated damp wave edge
			float tide_wob = sin(wp.x * 3.4 + wp.y * 2.7 + t * 1.4) * 0.018;
			float wet = smoothstep(0.23, 0.04, v_world_pos.y + tide_wob);
			col *= mix(1.0, 0.58, wet);
			rough = mix(0.86, 0.18, wet);
			spec = mix(0.32, 0.84, wet);
		} else {
			rough = 0.86;
			spec = 0.30;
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
		vec3 stone_var = mix(vec3(0.95, 0.96, 1.00), vec3(1.04, 1.01, 0.95), tile_hue);
		col = base_col * stone_var * (0.87 + 0.22 * mix(0.5, tile_rnd, nyq_p) + (n_fine - 0.5) * 0.10) * mix(0.60, 1.0, mortar);
		vec2 bevel = vec2(0.5 - puv.x, 0.5 - puv.y) * (1.0 - mortar) * 0.22;
		bump = (bevel + noise_grad(wp * 14.0, 0.14) * 0.05) * nyq_p;
		rough = mix(0.94, 0.74, mortar);
		spec = 0.36;
	} else if (mat_id == 6) {
		// Asphalt Roads & Airport Tarmac with fine mineral aggregate & worn track sheen
		float agg = mix(0.5, value_noise(wp * 46.0), nyq_ultra);
		float wear = mix(0.5, fbm(wp * 1.6), nyq_mid);
		float tar = smoothstep(0.76, 0.92, fbm(wp * 0.9 + vec2(5.1, 13.7))) * nyq_mid;
		col = base_col * (0.85 + 0.28 * agg) * (0.89 + 0.18 * wear) * mix(1.0, 0.82, tar * 0.45);
		bump = noise_grad(wp * 34.0, 0.12) * 0.11 * nyq_ultra;
		rough = mix(0.84, 0.66, wear * 0.45 + tar * 0.35);
		spec = mix(0.38, 0.54, wear * 0.4 + tar * 0.3);
	} else if (mat_id == 7) {
		if (v_detail > 0.5) {
			// Crushed Granite Rail Ballast with subtle rust/iron brake-dust hint
			float pebble = mix(0.5, value_noise(wp * 38.0), nyq_ultra);
			float dust = fbm(wp * 1.8);
			col = base_col * (0.68 + 0.60 * pebble) * mix(vec3(1.0, 1.0, 1.0), vec3(1.08, 0.92, 0.80), dust * 0.25);
			bump = noise_grad(wp * 30.0, 0.10) * 0.22 * nyq_ultra;
			rough = 0.92;
		} else {
			// Ashlar Stone Retaining Walls with mortar & damp moss base
			vec2 suv = vec2(v_world_pos.x + v_world_pos.z, v_world_pos.y);
			float row = floor(suv.y * 5.0);
			vec2 bcoord = vec2(suv.x * 2.8 + mod(row, 2.0) * 0.5, suv.y * 5.0);
			vec2 buv = fract(bcoord);
			float fw_b = max(fwidth(bcoord.x), fwidth(bcoord.y));
			float brnd = hash21(floor(bcoord));
			float seam = min(min(buv.x, 1.0 - buv.x), min(buv.y, 1.0 - buv.y));
			float nyq_b = 1.0 - smoothstep(0.32, 0.82, fw_b);
			float mortar = mix(0.90, smoothstep(0.04 - fw_b, 0.04 + fw_b, seam), nyq_b);
			col = base_col * (0.76 + 0.36 * mix(0.5, brnd, nyq_b)) * mix(0.50, 1.0, mortar);
			bump = (noise_grad(suv * 14.0, 0.12) * 0.16 + vec2(0.5 - buv.x, 0.5 - buv.y) * (1.0 - mortar) * 0.18) * nyq_b;
			rough = mix(0.96, 0.86, mortar);
		}
	} else if (mat_id == 8) {
		// Seabed silt ripples with gentle drifting underwater caustics
		float sil = sin(wp.x * 8.0 + wp.y * 6.0 + n_mid * 2.0) * 0.5 + 0.5;
		float ca1 = value_noise(wp * 4.2 + vec2(t * 0.32, -t * 0.24));
		float ca2 = value_noise(wp * 5.6 + vec2(-t * 0.26, t * 0.35));
		float caust = pow(clamp(1.0 - abs(ca1 - ca2) * 2.4, 0.0, 1.0), 3.0) * nyq_mid;
		col = base_col * (0.84 + 0.24 * sil) + vec3(0.04, 0.09, 0.11) * caust;
		rough = 0.92;
	} else if (mat_id == 9) {
		if (v_detail > 0.6) {
			// Brushed Steel Rails
			col = base_col * (0.94 + 0.14 * n_fine);
			metal = 0.88;
			rough = 0.20;
			spec = 0.95;
		} else if (v_detail > 0.2) {
			// Creosote Timber Sleepers
			col = base_col * (0.80 + 0.34 * mix(0.5, value_noise(wp * 28.0), nyq_ultra));
			bump = noise_grad(wp * 24.0, 0.12) * 0.08 * nyq_ultra;
			rough = 0.90;
		} else {
			// Road Paint Stripes & Airport Markings (subtle worn grit)
			col = base_col * (0.90 + 0.12 * n_fine);
			rough = 0.64;
			spec = 0.44;
		}
	}

	// Crisp slope-driven geological rock strata on hillsides & cliffs (including steep snow peaks!)
	if (mat_id <= 2 && slope > 0.14) {
		float strata_w = v_world_pos.y * 16.0 + n_mid * 3.8 + n_macro * 1.8;
		float strata = sin(strata_w) * 0.5 + 0.5;
		float crack = smoothstep(0.84, 0.98, abs(sin(strata_w * 0.5 + 0.6))) * nyq_mid;
		vec3 rock_dark = vec3(0.095, 0.090, 0.084);
		vec3 rock_light = vec3(0.24, 0.215, 0.19);
		vec3 rock_col = mix(rock_dark, rock_light, strata) * (0.82 + 0.34 * n_fine) * mix(1.0, 0.64, crack);
		float rock_blend = smoothstep(0.14, 0.38, slope) * 0.84;
		col = mix(col, rock_col, rock_blend);
		bump += (noise_grad(wp * 10.0, 0.15) * 0.22 + vec2(0.0, cos(strata_w) * 0.16)) * rock_blend * nyq_fine;
		rough = mix(rough, 0.78, rock_blend);
		spec = mix(spec, 0.38, rock_blend);
	} else if (mat_id == 3 && slope > 0.38) {
		// Steep alpine snow cliffs shed snow to reveal crisp dark granite rock faces
		float strata_s = sin(v_world_pos.y * 16.0 + n_mid * 3.5) * 0.5 + 0.5;
		vec3 alpine_rock = mix(vec3(0.11, 0.115, 0.13), vec3(0.24, 0.24, 0.25), strata_s) * (0.86 + 0.28 * n_fine);
		float shed = smoothstep(0.38, 0.60, slope) * (0.45 + 0.55 * n_mid);
		col = mix(col, alpine_rock, shed * 0.82);
		bump += noise_grad(wp * 9.0, 0.15) * shed * 0.18 * nyq_fine;
		rough = mix(rough, 0.78, shed);
	}

	// Dynamic seasonal snow blanket (strictly 0 on Tropic/Toyland; keeps cliffs, roads & rails readable!)
	if (season_winter > 0.01 && mat_id != 3 && mat_id != 8) {
		float snow_noise = fbm(wp * 1.65 + vec2(4.1, 8.7));
		float snow_drift = sin(wp.x * 3.1 + wp.y * 2.0 + n_mid * 2.8) * 0.5 + 0.5;
		float slope_keep = smoothstep(0.42, 0.14, slope);
		float patch_m = smoothstep(0.86 - season_winter * 0.84, 1.02 - season_winter * 0.52, snow_noise * 0.58 + n_macro * 0.42);
		float w_cov = 0.0;
		if (mat_id == 0) {
			// Grass & roughland catch full crisp winter blanket (roughland slightly patchier)
			w_cov = patch_m * slope_keep * (v_detail > 0.4 ? 0.82 : 0.96);
		} else if (mat_id == 1) {
			// Farm fields: snow settles in furrow troughs, ridges subtly peek in mild winter
			float f_coord = (v_detail < 0.4) ? (wp.x + wp.y * 0.35) : (wp.y - wp.x * 0.35);
			float fur_w = smoothstep(0.15, 0.85, sin(f_coord * 28.0) * 0.5 + 0.5);
			w_cov = patch_m * slope_keep * mix(0.68, 0.96, fur_w * (1.0 - season_winter) + season_winter);
		} else if (mat_id == 2) {
			// Rocky ground keeps dark granite ridges visible while snow clings to crevices & flat ledges
			w_cov = patch_m * slope_keep * (0.48 + 0.24 * n_mid);
		} else if (mat_id == 4) {
			// Beach/sand: light drift above waterline; wet shore stays dark
			float dry_m = smoothstep(0.08, 0.26, v_world_pos.y);
			w_cov = patch_m * slope_keep * 0.48 * dry_m;
		} else if (mat_id == 5) {
			// Urban paving/sidewalks: light frosted dusting along cobbles
			w_cov = patch_m * 0.36;
		} else if (mat_id == 6) {
			// Asphalt roads/tarmac kept mostly cleared & readable, light slushy frost edges only
			float edge_frost = smoothstep(0.56, 0.90, snow_noise);
			w_cov = edge_frost * season_winter * 0.14;
		} else if (mat_id == 7) {
			// Rail ballast gets light snow tucked between pebbles; retaining walls stay stone
			w_cov = (v_detail > 0.5 ? 0.38 : 0.0) * patch_m;
		} else if (mat_id == 9) {
			// Sleepers lightly frosted; polished steel rails & crisp markings stay readable
			w_cov = (v_detail > 0.2 && v_detail <= 0.6) ? (patch_m * 0.24) : 0.0;
		}
		w_cov = clamp(w_cov * smoothstep(0.01, 0.25, season_winter), 0.0, 0.96);
		if (w_cov > 0.005) {
			vec3 w_hollow = vec3(0.46, 0.53, 0.66);
			vec3 w_crest = vec3(0.64, 0.69, 0.77);
			vec3 w_snow = mix(w_hollow, w_crest, snow_drift * 0.72 + n_fine * 0.28);
			vec2 wg_uv = fract(wp * 30.0) - vec2(0.5);
			float wg_cell = hash21(floor(wp * 30.0));
			float wg_dot = 1.0 - smoothstep(0.16, 0.34, length(wg_uv));
			float wg_spark = step(0.965, wg_cell) * (0.5 + 0.5 * sin(t * 2.1 + wg_cell * 50.0)) * wg_dot * nyq_ultra;
			col = mix(col, w_snow, w_cov);
			bump = mix(bump, noise_grad(wp * 3.4, 0.22) * 0.06 * nyq_mid, w_cov * 0.75);
			rough = mix(rough, mix(0.62, 0.20, wg_spark), w_cov);
			spec = mix(spec, mix(0.40, 0.85, wg_spark), w_cov);
		}
	}

	// Subtle drifting cloud-shadow modulation across the entire landscape (never dark/muddy!)
	if (mat_id <= 7) {
		vec2 c_uv = wp * 0.048 + vec2(-t * 0.011, -t * 0.007);
		float c_n = fbm(c_uv);
		float sun_patch = smoothstep(0.34, 0.68, c_n);
		vec3 cloud_mod = mix(vec3(0.89, 0.92, 0.98), vec3(1.03, 1.01, 0.97), sun_patch);
		col *= cloud_mod;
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
