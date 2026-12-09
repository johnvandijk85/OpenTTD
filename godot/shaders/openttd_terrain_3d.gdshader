shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

uniform float grid_strength : hint_range(0.0, 0.25) = 0.0;
uniform float detail_strength : hint_range(0.0, 0.5) = 0.28;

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

	vec3 col = base_col;
	float rough = 0.88;
	float metal = 0.02;
	float spec = 0.35;
	vec2 bump = vec2(0.0);

	vec2 wp = v_world_pos.xz;
	float fw = max(max(fwidth(wp.x), fwidth(wp.y)), 0.001);
	float nyq_mid = 1.0 - smoothstep(0.18, 0.45, fw);
	float nyq_fine = 1.0 - smoothstep(0.05, 0.14, fw);
	float nyq_ultra = 1.0 - smoothstep(0.015, 0.045, fw);
	float n_macro = fbm(wp * 0.45);
	float n_mid = mix(0.5, fbm(wp * 2.4), nyq_mid);
	float n_fine = mix(0.5, value_noise(wp * 14.0), nyq_fine);

	if (mat_id == 0) {
		// Natural Grass / Meadow / Roughland — continuous multi-scale meadow patches (zero tile grid seams)
		float blades = mix(0.5, value_noise(wp * 26.0), nyq_ultra);
		float n_region = fbm(wp * 0.14);
		vec3 warm_grass = base_col * vec3(1.22, 1.12, 0.72);
		vec3 deep_grass = base_col * vec3(0.70, 0.88, 0.68);
		col = mix(deep_grass, warm_grass, clamp(n_macro * 0.65 + n_region * 0.35, 0.0, 1.0));
		col *= 1.0 + ((blades - 0.5) * 0.22 + (n_mid - 0.5) * 0.20) * detail_strength * 2.2;
		if (v_detail > 0.4) {
			// Roughland sandy soil & scrub tufts
			float soil = smoothstep(0.55, 0.78, n_mid);
			col = mix(col, vec3(0.14, 0.11, 0.07), soil * 0.55);
		} else {
			// Smooth circular anti-aliased meadow clover/wildflower flecks (no pixel squares)
			vec2 fuv = fract(wp * 11.0) - vec2(0.5);
			float flower_cell = hash21(floor(wp * 11.0));
			float f_mask = step(0.965, flower_cell) * step(0.55, blades) * nyq_fine;
			float circle = 1.0 - smoothstep(0.24 - fw * 11.0, 0.24 + fw * 11.0, length(fuv));
			col = mix(col, vec3(0.55, 0.48, 0.16), 0.55 * f_mask * circle);
		}
		bump = noise_grad(wp * 12.0, 0.15) * 0.08 * nyq_fine + noise_grad(wp * 2.5, 0.25) * 0.05 * nyq_mid;
		rough = mix(0.86, 0.94, blades);
	} else if (mat_id == 1) {
		// Farm Fields with directional plowed furrows / crop rows
		float coord = (v_detail < 0.4) ? (wp.x + wp.y * 0.35) : (wp.y - wp.x * 0.35);
		float nyq_furrow = 1.0 - smoothstep(0.06, 0.18, fwidth(coord) * 4.5);
		float furrow = sin(coord * 28.0) * nyq_furrow;
		float df = cos(coord * 28.0) * nyq_furrow;
		col = base_col * (0.86 + 0.22 * furrow + (n_fine - 0.5) * 0.12);
		bump = (v_detail < 0.4) ? vec2(df, df * 0.35) * 0.14 : vec2(-df * 0.35, df) * 0.14;
		rough = 0.88 - 0.10 * furrow;
	} else if (mat_id == 2) {
		// Rocky Ground: fractured granite & lichen patches
		float crack = mix(0.5, smoothstep(0.46, 0.54, n_mid), nyq_mid);
		col = base_col * (0.72 + 0.42 * crack + (n_fine - 0.5) * 0.20);
		float lichen = smoothstep(0.68, 0.82, n_macro);
		col = mix(col, base_col * vec3(0.85, 1.15, 0.72), lichen * 0.35);
		bump = noise_grad(wp * 7.5, 0.18) * 0.20 * nyq_fine + noise_grad(wp * 2.2, 0.25) * 0.10 * nyq_mid;
		rough = mix(0.68, 0.92, crack);
	} else if (mat_id == 3) {
		// Snow: wind-sculpted drifts & subtle frost sparkle
		float drift = sin(wp.x * 3.8 + wp.y * 2.4 + n_mid * 3.0) * 0.5 + 0.5;
		col = mix(base_col * vec3(0.86, 0.92, 1.02), base_col * 1.04, drift);
		bump = noise_grad(wp * 3.0, 0.25) * 0.06 * nyq_mid;
		rough = 0.46;
		spec = 0.65;
	} else if (mat_id == 4) {
		// Desert & Coastal Beach Sand
		float ripple = mix(0.5, sin(wp.x * 16.0 + wp.y * 10.0 + n_mid * 4.0) * 0.5 + 0.5, nyq_fine);
		col = base_col * (0.90 + 0.16 * ripple + (n_fine - 0.5) * 0.10);
		bump = (vec2(cos(wp.x * 16.0), sin(wp.y * 10.0)) * 0.05 + noise_grad(wp * 14.0, 0.15) * 0.04) * nyq_fine;
		if (v_detail > 0.5 && v_world_pos.y < 0.22) {
			// Wet shoreline sand shimmer
			float wet = smoothstep(0.22, 0.04, v_world_pos.y);
			col *= mix(1.0, 0.62, wet);
			rough = mix(0.84, 0.22, wet);
			spec = mix(0.35, 0.78, wet);
		} else {
			rough = 0.85;
		}
	} else if (mat_id == 5) {
		// Urban Paving / Sidewalk Concrete / Cobblestones
		float scale = (v_detail > 0.25) ? 6.0 : 3.0;
		vec2 puv_scaled = wp * scale;
		vec2 puv = fract(puv_scaled);
		float tile_rnd = hash21(floor(puv_scaled));
		float fw_p = max(fwidth(puv_scaled.x), fwidth(puv_scaled.y));
		float seam = min(min(puv.x, 1.0 - puv.x), min(puv.y, 1.0 - puv.y));
		float mortar = smoothstep(0.04 - fw_p, 0.04 + fw_p, seam);
		float nyq_p = 1.0 - smoothstep(0.32, 0.82, fw_p);
		mortar = mix(0.92, mortar, nyq_p);
		col = base_col * (0.88 + 0.20 * mix(0.5, tile_rnd, nyq_p) + (n_fine - 0.5) * 0.08) * mix(0.65, 1.0, mortar);
		bump = ((1.0 - mortar) * noise_grad(puv_scaled * 2.0, 0.15) * 0.12 + noise_grad(wp * 12.0, 0.15) * 0.04) * nyq_p;
		rough = mix(0.92, 0.76, mortar);
	} else if (mat_id == 6) {
		// Asphalt Roads & Airport Tarmac
		float agg = mix(0.5, value_noise(wp * 42.0), nyq_ultra);
		float wear = mix(0.5, fbm(wp * 1.8), nyq_mid);
		col = base_col * (0.86 + 0.26 * agg) * (0.90 + 0.16 * wear);
		bump = noise_grad(wp * 32.0, 0.12) * 0.09 * nyq_ultra;
		rough = 0.82;
		spec = 0.42;
	} else if (mat_id == 7) {
		if (v_detail > 0.5) {
			// Crushed Granite Rail Ballast
			float pebble = mix(0.5, value_noise(wp * 36.0), nyq_ultra);
			col = base_col * (0.72 + 0.54 * pebble);
			bump = noise_grad(wp * 28.0, 0.10) * 0.18 * nyq_ultra;
			rough = 0.90;
		} else {
			// Ashlar Stone Retaining Walls
			vec2 suv = vec2(v_world_pos.x + v_world_pos.z, v_world_pos.y);
			float row = floor(suv.y * 5.0);
			vec2 bcoord = vec2(suv.x * 2.8 + mod(row, 2.0) * 0.5, suv.y * 5.0);
			vec2 buv = fract(bcoord);
			float fw_b = max(fwidth(bcoord.x), fwidth(bcoord.y));
			float brnd = hash21(floor(bcoord));
			float seam = min(min(buv.x, 1.0 - buv.x), min(buv.y, 1.0 - buv.y));
			float nyq_b = 1.0 - smoothstep(0.32, 0.82, fw_b);
			float mortar = mix(0.90, smoothstep(0.04 - fw_b, 0.04 + fw_b, seam), nyq_b);
			col = base_col * (0.78 + 0.34 * mix(0.5, brnd, nyq_b)) * mix(0.55, 1.0, mortar);
			bump = noise_grad(suv * 12.0, 0.12) * 0.14 * nyq_b;
			rough = 0.88;
		}
	} else if (mat_id == 8) {
		// Seabed silt ripples
		float sil = sin(wp.x * 8.0 + wp.y * 6.0) * 0.5 + 0.5;
		col = base_col * (0.85 + 0.25 * sil);
		rough = 0.92;
	} else if (mat_id == 9) {
		if (v_detail > 0.6) {
			// Brushed Steel Rails
			col = base_col * (0.94 + 0.12 * n_fine);
			metal = 0.85;
			rough = 0.24;
			spec = 0.92;
		} else if (v_detail > 0.2) {
			// Creosote Timber Sleepers
			col = base_col * (0.82 + 0.30 * mix(0.5, value_noise(wp * 24.0), nyq_ultra));
			rough = 0.88;
		} else {
			// Road Paint Stripes & Airport Markings
			col = base_col * (0.92 + 0.10 * n_fine);
			rough = 0.68;
		}
	}

	// Slope-driven geological rock strata on natural terrain hillsides
	if (mat_id <= 2 && slope > 0.15) {
		float strata = sin(v_world_pos.y * 15.0 + n_mid * 3.5) * 0.5 + 0.5;
		vec3 rock_col = mix(vec3(0.11, 0.105, 0.095), vec3(0.22, 0.20, 0.18), strata) * (0.85 + 0.30 * n_fine);
		float rock_blend = smoothstep(0.15, 0.40, slope) * 0.78;
		col = mix(col, rock_col, rock_blend);
		bump += noise_grad(wp * 9.0, 0.15) * rock_blend * 0.18 * nyq_fine;
		rough = mix(rough, 0.76, rock_blend);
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
