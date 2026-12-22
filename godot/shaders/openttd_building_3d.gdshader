shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

uniform float season_phase = 0.45;
uniform float season_winter = 0.0;
uniform float season_spring = 0.0;
uniform float season_summer = 1.0;
uniform float season_autumn = 0.0;
uniform float crop_growth = 1.0;
uniform float use_detail_textures = 0.0;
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
	p = fract(p * vec2(127.1, 311.7));
	p += dot(p, p + 34.5);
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

float fbm2(vec2 p) {
	float v = 0.62 * value_noise(p);
	v += 0.38 * value_noise(p * 2.17 + vec2(13.7, 29.3));
	return v;
}

vec2 noise_grad(vec2 p, float eps) {
	float c = value_noise(p);
	return vec2(value_noise(p + vec2(eps, 0.0)) - c, value_noise(p + vec2(0.0, eps)) - c) / eps;
}

float aa_box(vec2 p, vec2 lo, vec2 hi, vec2 fw) {
	vec2 enter = smoothstep(lo - fw, lo + fw, p);
	vec2 exit = smoothstep(hi - fw, hi + fw, p);
	vec2 inside = enter * (1.0 - exit);
	return inside.x * inside.y;
}

float aa_line(float x, float center, float half_w, float fw_x) {
	float d = abs(x - center);
	return 1.0 - smoothstep(half_w - fw_x, half_w + fw_x, d);
}

vec3 sky_env_reflection(vec3 refl_dir) {
	float h = clamp(refl_dir.y, -1.0, 1.0);
	vec3 ground_b = vec3(0.09, 0.095, 0.09);
	vec3 horizon = vec3(0.54, 0.68, 0.84);
	vec3 zenith = vec3(0.11, 0.28, 0.58);
	vec3 sky = mix(horizon, zenith, smoothstep(0.0, 0.62, max(h, 0.0)));
	return mix(ground_b, sky, smoothstep(-0.18, 0.10, h));
}

void vertex() {
	vec3 w_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	// Subtle anchored breeze motion only on foliage crowns (mat_id == 3)
	if (abs(UV2.x - 3.0) < 0.3) {
		float crown_w = smoothstep(-0.25, 0.70, NORMAL.y);
		float phase = w_pos.x * 2.1 + w_pos.z * 1.7 + w_pos.y * 1.3;
		float gust = sin(TIME * 1.65 + phase) * 0.65 + sin(TIME * 2.9 - phase * 1.4) * 0.35;
		float sway = gust * 0.0055 * crown_w;
		VERTEX.x += sway;
		VERTEX.z += sway * 0.62;
		w_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	}
	v_world_pos = w_pos;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_uv = UV;
	v_mat_id = UV2.x;
	v_detail = UV2.y;
}

void fragment() {
	vec3 col = srgb_to_linear(COLOR.rgb);
	vec3 w_n = normalize(v_world_normal);
	float is_wall = 1.0 - smoothstep(0.35, 0.72, abs(w_n.y));
	int mat_id = int(round(v_mat_id));
	vec3 w_view = normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz);
	vec3 refl_w = reflect(-w_view, w_n);
	float ndv = clamp(dot(w_n, w_view), 0.0, 1.0);
	float fresnel_g = pow(1.0 - ndv, 3.5);
	float t = TIME;

	float rough = 0.84;
	float metal = 0.03;
	float spec = 0.34;
	float clearcoat = 0.0;
	float cc_rough = 0.25;
	vec3 emit = vec3(0.0);
	vec3 backl = vec3(0.0);
	vec2 bump = vec2(0.0);

	if (mat_id == 0) {
		// Brick / Stone / Stucco / Clapboard Building Walls with deeper recess AO, weathering & cozy interiors
		if (is_wall > 0.45) {
			float lum = dot(COLOR.rgb, vec3(0.299, 0.587, 0.114));
			float base_ao = mix(0.66, 1.0, smoothstep(0.0, 0.16, v_uv.y));
			float streak_n = fbm2(vec2(v_world_pos.x * 3.8 + v_world_pos.z * 3.8, v_uv.y * 1.4));
			float damp = (1.0 - smoothstep(0.0, 0.18, v_uv.y)) * (0.35 + 0.65 * streak_n);
			float patina_macro = (fbm2(v_world_pos.xz * 1.8 + vec2(v_uv.y * 2.2)) - 0.5) * 0.14;
			col *= base_ao * (1.0 + patina_macro) * mix(1.0, 0.88, damp * 0.50);
			col = mix(col, col * vec3(0.80, 0.88, 0.72), damp * 0.18);

			if (v_detail < 0.30) {
				// Warm varied running-bond brick courses with kiln shift & recessed mortar
				float row = floor(v_uv.y * 18.0);
				vec2 brk_uv = vec2(v_uv.x * 10.0 + mod(row, 2.0) * 0.5, v_uv.y * 18.0);
				vec2 bf = fract(brk_uv);
				vec2 bfw = max(fwidth(brk_uv), vec2(0.001));
				float nyq_b = 1.0 - smoothstep(0.28, 0.80, max(bfw.x, bfw.y));
				float brk_rnd = hash21(floor(brk_uv));
				float brk_tint_r = hash21(floor(brk_uv) + vec2(7.3, 19.1));
				float mortar_x = smoothstep(0.068 - bfw.x, 0.068 + bfw.x, bf.x) * (1.0 - smoothstep(0.952 - bfw.x, 0.952 + bfw.x, bf.x));
				float mortar_y = smoothstep(0.082 - bfw.y, 0.082 + bfw.y, bf.y) * (1.0 - smoothstep(0.938 - bfw.y, 0.938 + bfw.y, bf.y));
				float mortar = mix(0.92, mortar_x * mortar_y, nyq_b);
				float grit = (value_noise(v_uv * 50.0) - 0.5) * nyq_b;
				vec3 brk_hue = mix(vec3(0.86, 0.79, 0.75), vec3(1.16, 1.02, 0.90), brk_tint_r);
				vec3 mortar_col = mix(col * 0.52, vec3(0.30, 0.28, 0.25), 0.34);
				vec3 brick_col = col * brk_hue * (0.84 + 0.30 * mix(0.5, brk_rnd, nyq_b) + grit * 0.16);
				col = mix(mortar_col, brick_col, mortar);
				bump += vec2((0.5 - bf.x), (0.5 - bf.y)) * (1.0 - mortar) * 0.22 * nyq_b;
				bump += noise_grad(v_uv * 34.0, 0.14) * 0.06 * nyq_b;
				rough = mix(0.96, 0.88 + grit * 0.06, mortar);
				spec = 0.26;
			} else if (v_detail > 0.65) {
				// Painted horizontal timber clapboard siding
				float c_y = v_uv.y * 22.0;
				float fw_c = max(fwidth(c_y), 0.001);
				float nyq_c = 1.0 - smoothstep(0.28, 0.78, fw_c);
				float cf = fract(c_y);
				float lap = mix(0.92, smoothstep(0.08 - fw_c, 0.08 + fw_c, cf), nyq_c);
				float grain = (value_noise(vec2(v_uv.x * 8.0, v_uv.y * 48.0)) - 0.5) * nyq_c;
				col *= mix(0.70, 0.96 + 0.12 * cf + grain * 0.09, lap);
				bump += vec2(0.0, (cf - 0.5) * 0.12 - (1.0 - lap) * 0.22) * nyq_c;
				rough = 0.84;
				spec = 0.30;
			} else {
				// Aged lime-plaster stucco / sandstone with trowel texture & faint weathering
				vec2 g_uv = v_uv * 24.0;
				float nyq_g = 1.0 - smoothstep(0.28, 0.80, max(fwidth(g_uv.x), fwidth(g_uv.y)));
				float grain = (value_noise(g_uv) - 0.5) * nyq_g;
				col *= 1.0 + grain * 0.15;
				bump += noise_grad(v_uv * 20.0, 0.12) * 0.09 * nyq_g;
				rough = 0.88;
				spec = 0.28;
			}

			// Floor ledge cornices, sills, lintels & recessed derivative-antialiased window bays
			if (lum > 0.12 && lum < 0.92 && v_uv.y > 0.04) {
				vec2 wuv = vec2(v_uv.x * 4.4, v_uv.y * 3.8);
				vec2 wfw = max(fwidth(wuv), vec2(0.002));
				float nyq_w = 1.0 - smoothstep(0.32, 0.78, max(wfw.x, wfw.y));
				float fx = fract(wuv.x);
				float fy = fract(wuv.y);
				vec2 wn_xz = normalize(w_n.xz + vec2(1e-5, 0.0));
				float wall_id = floor(dot(v_world_pos.xz, wn_xz) * 3.7 + 0.19);
				float side_id = floor(w_n.x * 2.0 + 0.5) * 3.0 + floor(w_n.z * 2.0 + 0.5);
				float bx = floor(wuv.x) + side_id * 17.0;
				float by = floor(wuv.y) + wall_id * 23.0;

				float ledge_m = (1.0 - smoothstep(0.08 - wfw.y, 0.08 + wfw.y, fy)) * nyq_w;
				float under_ledge_ao = (1.0 - smoothstep(0.08, 0.19, fy)) * smoothstep(0.06, 0.09, fy) * nyq_w;
				float sill_m = aa_box(vec2(fx, fy), vec2(0.16, 0.13), vec2(0.84, 0.22), wfw) * nyq_w;
				float sill_drip = aa_box(vec2(fx, fy), vec2(0.18, 0.09), vec2(0.82, 0.14), wfw) * nyq_w;
				float lintel_m = aa_box(vec2(fx, fy), vec2(0.17, 0.84), vec2(0.83, 0.91), wfw) * nyq_w;
				float frame_m = aa_box(vec2(fx, fy), vec2(0.20, 0.22), vec2(0.80, 0.85), wfw) * nyq_w;
				float glass_m = aa_box(vec2(fx, fy), vec2(0.26, 0.27), vec2(0.74, 0.79), wfw) * nyq_w;
				float mull_x = aa_line(fx, 0.5, 0.026, wfw.x);
				float mull_y = aa_line(fy, 0.54, 0.024, wfw.y);
				float mull_m = clamp(mull_x + mull_y, 0.0, 1.0) * glass_m;

				col *= mix(1.0, 1.10, ledge_m);
				col *= mix(1.0, 0.76, under_ledge_ao);
				col *= mix(1.0, 0.82, sill_drip * (1.0 - sill_m));
				bump.y -= 0.15 * ledge_m;

				float frame_only = max(frame_m - glass_m, 0.0);
				col = mix(col, col * 0.44, frame_only);
				rough = mix(rough, 0.58, frame_only);

				float sill_only = sill_m * (1.0 - glass_m);
				col = mix(col, col * 0.88 + vec3(0.03), sill_only);
				bump.y += 0.20 * sill_only;

				float lintel_only = lintel_m * (1.0 - glass_m);
				col = mix(col, col * 0.72, lintel_only);
				bump.y -= 0.16 * lintel_only;

				float room_rnd = hash21(vec2(bx, by));
				float room_rnd2 = hash21(vec2(bx * 1.7 + 11.3, by * 2.3 + 5.1));
				vec3 env_r = sky_env_reflection(refl_w);
				vec3 dark_glass = mix(vec3(0.018, 0.036, 0.072), env_r * 0.36, 0.44 + fresnel_g * 0.46);
				// Deeper window-reveal top overhang AO
				dark_glass *= mix(0.96, 0.52, smoothstep(0.64, 0.79, fy));

				vec3 lit_emit = vec3(0.0);
				float cozy = clamp(season_winter + season_autumn * 0.55, 0.0, 1.0);
				float lit_thresh = mix(0.76, 0.57, cozy);
				float shimmer = 0.92 + 0.08 * sin(t * (0.7 + room_rnd2 * 1.4) + room_rnd * 42.0);
				if (room_rnd > lit_thresh) {
					vec3 warm_a = vec3(0.42, 0.26, 0.10);
					vec3 warm_b = vec3(0.46, 0.36, 0.18);
					vec3 warm_int = mix(warm_a, warm_b, room_rnd2) * mix(0.82, 1.06, 1.0 - fy);
					float drape = smoothstep(0.28, 0.40, fx) * smoothstep(0.72, 0.60, fx);
					warm_int *= mix(0.66, 1.04, drape);
					dark_glass = mix(dark_glass, warm_int, 0.80);
					lit_emit = warm_int * ((0.56 + 0.24 * cozy) * shimmer);
				} else if (room_rnd > (lit_thresh - 0.05) && room_rnd2 > 0.58) {
					float tv = 0.78 + 0.22 * sin(t * 3.1 + room_rnd2 * 50.0) * sin(t * 1.7 + bx);
					vec3 cool_int = vec3(0.15, 0.22, 0.32);
					dark_glass = mix(dark_glass, cool_int, 0.65);
					lit_emit = cool_int * (0.34 * tv);
				} else if (room_rnd > 0.46) {
					float blind_h = 0.48 + room_rnd2 * 0.22;
					float slat = 0.88 + 0.12 * sin(fy * 55.0) * nyq_w;
					vec3 blind_col = mix(vec3(0.20, 0.19, 0.16), vec3(0.14, 0.17, 0.16), step(0.6, room_rnd2)) * slat;
					if (fy > blind_h) {
						dark_glass = mix(dark_glass, blind_col, 0.60);
					}
				}

				float pane_m = max(glass_m - mull_m, 0.0);
				col = mix(col, mix(col, dark_glass, 0.94), pane_m);
				rough = mix(rough, 0.06, pane_m);
				metal = mix(metal, 0.28, pane_m);
				spec = mix(spec, 0.95, pane_m);
				clearcoat = mix(clearcoat, 0.85, pane_m);
				cc_rough = mix(cc_rough, 0.04, pane_m);
				emit = mix(emit, lit_emit, pane_m);
				bump *= (1.0 - pane_m);

				col = mix(col, vec3(0.14, 0.13, 0.12), mull_m);
				rough = mix(rough, 0.48, mull_m);
			}
		} else {
			float grit = (fbm2(v_world_pos.xz * 8.0) - 0.5) * 0.10;
			col *= 0.93 + grit;
			rough = 0.86;
			spec = 0.30;
		}
	} else if (mat_id == 1) {
		// Film-miniature Skyscraper Curtain-Wall Towers: fine multi-pane mullions, louver bands, slab shadows & realistic desk bays
		if (is_wall > 0.45) {
			vec2 guv_scaled = vec2(v_uv.x * 8.0, v_uv.y * 5.8);
			vec2 gfw = max(fwidth(guv_scaled), vec2(0.002));
			float nyq_c = 1.0 - smoothstep(0.32, 0.80, max(gfw.x, gfw.y));
			float gx = fract(guv_scaled.x);
			float gy = fract(guv_scaled.y);
			float row_idx = floor(guv_scaled.y);

			vec2 wn_xz = normalize(w_n.xz + vec2(1e-5, 0.0));
			float wall_id = floor(dot(v_world_pos.xz, wn_xz) * 3.7 + 0.19);
			float side_id = floor(w_n.x * 2.0 + 0.5) * 3.0 + floor(w_n.z * 2.0 + 0.5);
			// Split each mullion bay into smaller realistic suite/office keys (zero diagonal cuts!)
			float bx = floor(guv_scaled.x) + side_id * 17.0;
			float by = row_idx + wall_id * 23.0;

			float edge_x = 1.0 - aa_box(vec2(gx, 0.5), vec2(0.075, 0.0), vec2(0.925, 1.0), vec2(gfw.x, 0.001));
			float sub_mull = aa_line(gx, 0.50, 0.020, gfw.x) * 0.72;
			float edge_y = 1.0 - smoothstep(0.11 - gfw.y, 0.11 + gfw.y, gy);
			float transom = aa_line(gy, 0.30, 0.016, gfw.y) * 0.75;
			float mull_m = clamp(max(max(edge_x, sub_mull), max(edge_y, transom)), 0.0, 1.0) * nyq_c;
			float pane_m = 1.0 - mull_m;

			float lit = hash21(vec2(bx, by));
			float lit2 = hash21(vec2(bx * 1.3 + 4.1, by * 2.1 + 9.7));
			float spandrel = 1.0 - smoothstep(0.24 - gfw.y, 0.30 + gfw.y, gy);
			float slab_ao = (1.0 - smoothstep(0.84, 0.99, gy)) * 0.38;

			// Dark architectural mechanical louver band every 6th floor above ground lobby
			bool is_mech_floor = (v_uv.y > 0.65 && mod(row_idx, 6.0) > 4.5);

			// Slight tempered-glass bow + faux-parallax interior depth band per pane
			vec3 pane_n = normalize(w_n + vec3((lit - 0.5) * 0.055, (lit2 - 0.5) * 0.045, 0.0));
			vec3 env_r = sky_env_reflection(reflect(-w_view, pane_n));
			float px_off = clamp((dot(w_view, cross(vec3(0.0, 1.0, 0.0), w_n))) * 0.18, -0.14, 0.14);
			float py_off = clamp(-w_view.y * 0.14, -0.12, 0.12);
			float back_wall = smoothstep(0.18, 0.84, gy + py_off) * (0.86 + 0.14 * sin((gx + px_off) * 18.84));
			vec3 glass_tint = mix(col * 0.18 + env_r * 0.44, col * 0.28 + env_r * 0.58, gy) * (0.88 + 0.22 * back_wall);
			glass_tint *= (1.0 - slab_ao);
			// Subtle vertical blinds inside unlit panes
			float blinds = smoothstep(0.45, 0.75, sin(gx * 25.13)) * step(0.42, lit2) * nyq_c;
			glass_tint = mix(glass_tint, glass_tint * 0.78 + vec3(0.045, 0.048, 0.052), blinds * 0.38 * (1.0 - spandrel));
			glass_tint = mix(glass_tint, col * 0.11 + vec3(0.012, 0.020, 0.036), spandrel * 0.84);

			vec3 off_emit = vec3(0.0);
			float cozy_o = clamp(season_winter + season_autumn * 0.50, 0.0, 1.0);
			float lobby = (1.0 - smoothstep(0.0, 0.34, v_uv.y));
			float shimmer = 0.93 + 0.07 * sin(t * (0.6 + lit2 * 1.2) + lit * 30.0);

			if (is_mech_floor) {
				// Crisp horizontal dark aluminum mechanical louvers with tight Nyquist fade
				float nyq_louv = 1.0 - smoothstep(0.05, 0.14, gfw.y);
				float louv = (sin(gy * 62.83) * 0.5 + 0.5) * nyq_louv;
				vec3 mech_col = mix(vec3(0.045, 0.052, 0.062), vec3(0.11, 0.125, 0.145), louv);
				glass_tint = mech_col;
				rough = mix(0.48, 0.26, mull_m);
				metal = mix(0.65, 0.80, mull_m);
				spec = mix(0.55, 0.84, mull_m);
				bump = vec2(0.0, cos(gy * 62.83) * 0.18 * nyq_louv);
			} else if (lit > mix(0.75, 0.60, cozy_o) && spandrel < 0.5) {
				float half_bay = step(0.5, gx);
				float sub_rnd = hash21(vec2(bx * 2.0 + half_bay, by));
				if (sub_rnd > 0.32) {
					float troffer = smoothstep(0.70, 0.88, gy) * aa_box(vec2(gx, 0.5), vec2(0.14, 0.0), vec2(0.86, 1.0), vec2(gfw.x, 0.01));
					vec3 office_col = mix(vec3(0.36, 0.27, 0.12), vec3(0.28, 0.32, 0.30), step(0.60, lit2));
					glass_tint = mix(glass_tint, office_col * (0.78 + 0.42 * troffer), 0.68);
					off_emit = office_col * ((0.38 + 0.32 * troffer) * (1.0 + 0.22 * cozy_o)) * shimmer;
				}
			} else if (lobby > 0.18 && spandrel < 0.5) {
				vec3 lobby_glow = vec3(0.38, 0.28, 0.14) * lobby;
				glass_tint = mix(glass_tint, lobby_glow, 0.52);
				off_emit = lobby_glow * 0.42;
			}

			vec3 mull_col = col * 0.28 + vec3(0.06, 0.068, 0.082);
			col = mix(glass_tint, mull_col, mull_m);
			if (!is_mech_floor) {
				rough = mix(0.11, 0.26, mull_m);
				metal = mix(0.36, 0.78, mull_m);
				spec = mix(0.68, 0.76, mull_m);
				clearcoat = mix(0.32, 0.10, mull_m);
				cc_rough = mix(0.10, 0.22, mull_m);
				bump = vec2((gx < 0.075 ? -0.14 : 0.14), gy < 0.11 ? -0.14 : 0.0) * mull_m;
			}
			emit = off_emit * pane_m;
		} else {
			float roof_g = (fbm2(v_world_pos.xz * 6.0) - 0.5) * 0.10;
			col *= 0.70 + roof_g;
			rough = 0.58;
			metal = 0.24;
			spec = 0.44;
		}
	} else if (mat_id == 2) {
		// Roofs: Terracotta Barrel Tiles / Slate Shingles / Matte Corrugated Metal + moss & weathering
		float moss_n = fbm2(v_world_pos.xz * 3.6 + vec2(4.2, 9.1));
		float moss_m = smoothstep(0.62, 0.84, moss_n) * smoothstep(0.25, 0.75, w_n.y);
		if (v_detail < 0.35) {
			float row = floor(v_uv.y * 12.0);
			float phase = v_uv.x * 48.0;
			float nyq_t = 1.0 - smoothstep(0.28, 0.80, fwidth(phase) / 6.283185);
			float barrel = sin(phase) * nyq_t;
			float step_y = mix(0.9, fract(v_uv.y * 12.0), nyq_t);
			float tile_rnd = hash21(vec2(floor(v_uv.x * 16.0), row));
			vec3 clay_shift = mix(vec3(0.86, 0.78, 0.72), vec3(1.14, 0.96, 0.84), tile_rnd);
			float under_lip = mix(0.66, 1.06, smoothstep(0.0, 0.24, step_y) * 0.7 + step_y * 0.3);
			col *= clay_shift * under_lip * (0.93 + 0.10 * barrel);
			col = mix(col, vec3(0.10, 0.145, 0.055), moss_m * 0.34 * (1.0 - step_y * 0.5));
			bump = vec2(cos(phase) * 0.20, -0.15 * (1.0 - step_y)) * nyq_t;
			rough = mix(0.78, 0.92, moss_m * 0.5);
			spec = 0.32;
		} else if (v_detail < 0.70) {
			float row = floor(v_uv.y * 14.0);
			vec2 suv = vec2(v_uv.x * 12.0 + mod(row, 2.0) * 0.5, v_uv.y * 14.0);
			vec2 sfw = max(fwidth(suv), vec2(0.002));
			float nyq_s = 1.0 - smoothstep(0.30, 0.82, max(sfw.x, sfw.y));
			vec2 sf = fract(suv);
			float srnd = hash21(floor(suv));
			float edge = mix(0.92, smoothstep(0.075 - sfw.y, 0.075 + sfw.y, sf.y), nyq_s);
			float side_s = mix(0.95, smoothstep(0.03 - sfw.x, 0.03 + sfw.x, min(sf.x, 1.0 - sf.x)), nyq_s);
			vec3 slate_shift = mix(vec3(0.88, 0.92, 1.04), vec3(1.06, 1.01, 0.94), srnd);
			col *= slate_shift * (0.82 + 0.24 * mix(0.5, srnd, nyq_s)) * mix(0.64, 1.0, edge) * mix(0.82, 1.0, side_s);
			col = mix(col, vec3(0.09, 0.135, 0.06), moss_m * 0.26);
			bump = vec2((0.5 - sf.x) * 0.09, -0.19 * (1.0 - edge)) * nyq_s;
			rough = mix(0.66, 0.80, srnd * 0.5 + moss_m * 0.4);
			spec = 0.34;
		} else {
			// Painted corrugated metal roofing (matte/controlled specular — zero sun whiteout!)
			float phase = v_uv.x * 54.0;
			float nyq_c = 1.0 - smoothstep(0.28, 0.78, fwidth(phase) / 6.283185);
			float rib = (sin(phase) + 0.20 * sin(phase * 3.0)) * nyq_c;
			float seam_y = aa_line(fract(v_uv.y * 1.4), 0.03, 0.025, max(fwidth(v_uv.y * 1.4), 0.002));
			float patina = fbm2(v_world_pos.xz * 4.5);
			float rust = smoothstep(0.72, 0.90, patina) * (0.5 + 0.5 * seam_y);
			col *= (0.84 + 0.14 * rib) * mix(1.0, 0.78, seam_y * 0.6);
			col = mix(col, vec3(0.20, 0.11, 0.06), rust * 0.28);
			bump = vec2(cos(phase) * 0.18 * nyq_c, -0.10 * seam_y * nyq_c);
			metal = mix(0.30, 0.12, rust);
			rough = mix(0.56, 0.82, rust);
			spec = mix(0.46, 0.30, rust);
		}
	} else if (mat_id == 3) {
		// Lush Volumetric Botanical Foliage: plush wrapped crowns, organic snow frosting & species/season tapestry
		vec2 f_uv = v_world_pos.xz * 18.0 + vec2(v_world_pos.y * 9.0, 0.0);
		float nyq_l = 1.0 - smoothstep(0.25, 0.75, max(fwidth(f_uv.x), fwidth(f_uv.y)));
		float leaf_clump = mix(0.5, value_noise(f_uv), nyq_l);
		float fine_leaf = mix(0.5, value_noise(v_world_pos.xz * 44.0 - vec2(0.0, v_world_pos.y * 18.0)), nyq_l);
		float tex_leaf = (use_detail_textures > 0.5) ? texture(surface_detail_tex, v_world_pos.xz * 0.85 + vec2(v_world_pos.y * 0.45)).r : fine_leaf;
		float dapple = 0.94 + 0.06 * sin(t * 2.1 + v_world_pos.x * 3.1 + v_world_pos.z * 2.3);

		// Classify species cleanly from AddDetailedTrees vertex color contract (sRGB COLOR.rgb)
		bool is_snow_cap = (COLOR.r > 0.62 && COLOR.g > 0.68 && COLOR.b > 0.72);
		bool is_conifer = (!is_snow_cap) && ((COLOR.r < COLOR.g * 0.34 && COLOR.g < 0.402) || (COLOR.b > COLOR.g * 0.62 && COLOR.g > COLOR.r * 1.4));
		bool is_palm = (!is_snow_cap) && (COLOR.r < COLOR.g * 0.35 && COLOR.g >= 0.402);

		vec3 base_leaf = col;
		float winter_bough_snow = 0.0;
		if (is_snow_cap) {
			base_leaf = vec3(0.58, 0.64, 0.74);
		} else if (is_conifer) {
			// Frosty muted spruce tone in winter + upward-biased snow blanket (no neon-green bald cone tips!)
			base_leaf = mix(col, col * vec3(0.68, 0.80, 0.86), season_winter * 0.68);
			float bough_n = fbm2(v_world_pos.xz * 2.8 + vec2(v_world_pos.y * 1.1 + 3.1, 1.7));
			float tip_h = smoothstep(0.08, 0.48, w_n.y);
			float upper_boost = clamp((v_world_pos.y - floor(v_world_pos.y)) * 0.35, 0.0, 0.22);
			winter_bough_snow = tip_h * smoothstep(0.16, 0.64, bough_n + w_n.y * 0.34 + upper_boost) * season_winter * 0.90;
		} else if (!is_palm) {
			float grove_a = fbm2(v_world_pos.xz * 0.42 + vec2(2.3, 6.7));
			float grove_b = value_noise(v_world_pos.xz * 0.78 + vec2(17.3, 9.1));
			// Spring: fresh luminous emerald + delicate pink/cream cherry-blossom groves
			vec3 spring_green = base_leaf * vec3(1.04, 1.20, 0.82);
			vec3 blossom_col = mix(vec3(0.72, 0.44, 0.50), vec3(0.78, 0.74, 0.66), smoothstep(0.35, 0.75, grove_a));
			float blossom_m = smoothstep(0.68, 0.84, grove_b) * 0.88;
			base_leaf = mix(base_leaf, mix(spring_green, blossom_col, blossom_m), season_spring * 0.82);
			// Autumn: rich tapestry of golden yellow, burnt orange, copper, crimson & lingering olive
			vec3 aut_col = mix(vec3(0.24, 0.27, 0.055), vec3(0.62, 0.42, 0.055), smoothstep(0.18, 0.38, grove_a));
			aut_col = mix(aut_col, vec3(0.58, 0.21, 0.036), smoothstep(0.38, 0.56, grove_a));
			aut_col = mix(aut_col, vec3(0.44, 0.11, 0.036), smoothstep(0.56, 0.74, grove_a));
			aut_col = mix(aut_col, vec3(0.48, 0.068, 0.045), smoothstep(0.74, 0.90, grove_a));
			base_leaf = mix(base_leaf, aut_col, season_autumn * 0.90);
			// Winter: frosted muted slate-brown dormant crowns + soft feathered snow caps
			vec3 bare_tint = vec3(0.15, 0.122, 0.106) * (0.76 + 0.48 * tex_leaf);
			base_leaf = mix(base_leaf, bare_tint, season_winter * 0.84);
			float cap_n = fbm2(v_world_pos.xz * 3.8 + vec2(v_world_pos.y * 2.2));
			winter_bough_snow = smoothstep(0.18, 0.64, w_n.y) * smoothstep(0.28, 0.74, cap_n + w_n.y * 0.22) * season_winter * 0.86;
		}

		// Plush half-Lambert feel: soft mossy inner shadow -> warm sunlit outer leaf lobes
		float lobe_ao = clamp(leaf_clump * 0.40 + tex_leaf * 0.42 + w_n.y * 0.42 - 0.04, 0.0, 1.0);
		vec3 warm_tip = base_leaf * vec3(1.28, 1.22, 0.78);
		vec3 cool_hollow = base_leaf * vec3(0.46, 0.58, 0.60);
		col = mix(cool_hollow, warm_tip, smoothstep(0.06, 0.90, lobe_ao)) * dapple;
		if (winter_bough_snow > 0.01) {
			vec3 b_snow = mix(vec3(0.50, 0.57, 0.68), vec3(0.68, 0.72, 0.79), tex_leaf);
			col = mix(col, b_snow, winter_bough_snow);
		}
		bump = noise_grad(v_world_pos.xz * 28.0 + v_world_pos.y * 14.0, 0.12) * 0.34 * nyq_l;
		rough = mix(0.86, 0.72, winter_bough_snow);
		spec = mix(0.18, 0.30, winter_bough_snow);
		backl = col * 0.54 * (1.0 - winter_bough_snow * 0.72);
	} else if (mat_id == 4) {
		// Bark & Timber Planks
		if (v_detail < 0.5) {
			vec2 b_uv = vec2(v_uv.x * 26.0, v_uv.y * 6.0);
			float nyq_k = 1.0 - smoothstep(0.30, 0.82, max(fwidth(b_uv.x), fwidth(b_uv.y)));
			float furrow = mix(0.5, fbm2(b_uv), nyq_k);
			float north_moss = smoothstep(0.25, 0.85, -w_n.z) * (1.0 - smoothstep(0.0, 0.55, v_uv.y));
			col *= (0.70 + 0.48 * furrow);
			col = mix(col, vec3(0.11, 0.17, 0.07), north_moss * 0.30);
			bump = vec2((furrow - 0.5) * 0.30, 0.0);
			rough = 0.92;
			spec = 0.20;
		} else {
			float p_y = v_uv.y * 10.0;
			float fw_y = max(fwidth(p_y), 0.001);
			float nyq_k = 1.0 - smoothstep(0.30, 0.82, fw_y);
			float plank = fract(p_y);
			float p_row = floor(p_y);
			float butt_x = fract(v_uv.x * 2.2 + mod(p_row, 2.0) * 0.5);
			float butt_seam = mix(1.0, smoothstep(0.025, 0.055, min(butt_x, 1.0 - butt_x)), nyq_k);
			float plank_rnd = hash21(vec2(floor(v_uv.x * 2.2 + mod(p_row, 2.0) * 0.5), p_row));
			float grain = mix(0.5, value_noise(vec2(v_uv.x * 5.0, v_uv.y * 42.0)), nyq_k);
			float seam = mix(0.92, smoothstep(0.06 - fw_y, 0.06 + fw_y, plank), nyq_k);
			col *= (0.84 + 0.24 * grain) * mix(0.90, 1.08, plank_rnd) * mix(0.62, 1.0, seam * butt_seam);
			bump = vec2((1.0 - butt_seam) * 0.10, -0.18 * (1.0 - seam));
			rough = 0.84;
			spec = 0.26;
		}
	} else if (mat_id == 5) {
		if (v_detail < 0.5) {
			vec2 f_sc = v_uv * 2.5;
			vec2 ffw = max(fwidth(f_sc), vec2(0.002));
			float nyq_m = 1.0 - smoothstep(0.30, 0.82, max(ffw.x, ffw.y));
			vec2 fuv = fract(f_sc);
			float seam = min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y));
			float joint = mix(0.95, smoothstep(0.024 - ffw.x, 0.024 + ffw.x, seam), nyq_m);
			float nyq_pin = 1.0 - smoothstep(0.08, 0.20, max(ffw.x, ffw.y));
			vec2 pin_d = abs(fuv - vec2(0.5)) - vec2(0.28, 0.24);
			float pinhole = (1.0 - smoothstep(0.022, 0.045, length(pin_d))) * nyq_pin;
			float grit = (fbm2(v_uv * 22.0) - 0.5) * nyq_m;
			float base_ao = mix(0.74, 1.0, smoothstep(0.0, 0.20, v_uv.y));
			col *= (0.92 + grit * 0.18) * mix(0.74, 1.0, joint) * mix(1.0, 0.65, pinhole) * base_ao;
			bump = noise_grad(v_uv * 18.0, 0.14) * 0.10 * nyq_m;
			rough = 0.86;
			spec = 0.28;
		} else {
			vec2 s_sc = v_uv * 4.0;
			vec2 sfw = max(fwidth(s_sc), vec2(0.002));
			float nyq_m = 1.0 - smoothstep(0.30, 0.82, max(sfw.x, sfw.y));
			vec2 sf = fract(s_sc);
			float edge = min(min(sf.x, 1.0 - sf.x), min(sf.y, 1.0 - sf.y));
			float seam = mix(1.0, smoothstep(0.025, 0.055, edge), nyq_m);
			float nyq_riv = 1.0 - smoothstep(0.06, 0.16, max(sfw.x, sfw.y));
			float rivet_row = smoothstep(0.075, 0.095, edge) * (1.0 - smoothstep(0.115, 0.135, edge));
			float rivet_dot = sin(sf.x * 50.265) * sin(sf.y * 50.265);
			float rivet = step(0.45, rivet_dot) * rivet_row * nyq_riv;
			float grit = (value_noise(v_uv * 22.0) - 0.5) * nyq_m;
			float wear = smoothstep(0.70, 0.90, fbm2(v_world_pos.xz * 6.0 + vec2(v_world_pos.y * 3.0)));
			col *= (0.92 + grit * 0.14) * mix(0.78, 1.0, seam) * (1.0 + rivet * 0.10);
			col = mix(col, col * vec3(1.10, 0.82, 0.64), wear * 0.20);
			metal = mix(0.74, 0.30, wear * 0.6);
			rough = mix(0.30, 0.56, wear * 0.6);
			spec = 0.84;
			bump = (noise_grad(v_uv * 24.0, 0.12) * 0.05 + vec2(rivet * 0.12)) * nyq_m;
		}
	} else if (mat_id == 6) {
		if (v_detail >= 0.5) {
			bool is_red_beacon = (COLOR.r > 0.72 && COLOR.g < 0.35 && COLOR.b < 0.35);
			float pulse = 1.0;
			if (is_red_beacon) {
				float p_wave = sin(t * 2.6 + v_world_pos.x * 1.9 + v_world_pos.z * 2.7);
				pulse = mix(0.42, 1.42, smoothstep(0.15, 0.92, p_wave));
			} else {
				pulse = 0.96 + 0.04 * sin(t * 3.2 + v_world_pos.x * 4.0);
			}
			emit = col * (2.15 * pulse);
			rough = 0.10;
			metal = 0.10;
			spec = 0.85;
		} else {
			vec2 suv = v_uv * 5.0;
			vec2 sfw = max(fwidth(suv), vec2(0.002));
			float nyq_sk = 1.0 - smoothstep(0.32, 0.82, max(sfw.x, sfw.y));
			vec2 sf = fract(suv);
			float edge_x = 1.0 - smoothstep(0.09 - sfw.x, 0.09 + sfw.x, sf.x);
			float edge_y = 1.0 - smoothstep(0.09 - sfw.y, 0.09 + sfw.y, sf.y);
			float mull_m = clamp(max(edge_x, edge_y), 0.0, 1.0) * nyq_sk;
			vec3 glass_c = mix(col, sky_env_reflection(refl_w) * 0.65 + vec3(0.04, 0.09, 0.16), 0.58 + fresnel_g * 0.30);
			col = mix(glass_c, vec3(0.16, 0.19, 0.23), mull_m);
			rough = mix(0.06, 0.28, mull_m);
			metal = mix(0.34, 0.78, mull_m);
			spec = mix(0.95, 0.56, mull_m);
			clearcoat = mix(0.88, 0.12, mull_m);
			cc_rough = mix(0.04, 0.22, mull_m);
		}
	} else if (mat_id == 7) {
		// Dressed Ashlar Stone (Plinths, Tunnels, Bridge Piers, Lock Walls) with chiseled patina & base moss
		float row = floor(v_uv.y * 6.0);
		vec2 suv = vec2(v_uv.x * 3.2 + mod(row, 2.0) * 0.5, v_uv.y * 6.0);
		vec2 sfw = max(fwidth(suv), vec2(0.002));
		float nyq_a = 1.0 - smoothstep(0.30, 0.82, max(sfw.x, sfw.y));
		vec2 bf = fract(suv);
		float brnd = hash21(floor(suv));
		float btint = hash21(floor(suv) + vec2(3.7, 13.1));
		float seam = min(min(bf.x, 1.0 - bf.x), min(bf.y, 1.0 - bf.y));
		float mortar = mix(0.92, smoothstep(0.045 - sfw.x, 0.045 + sfw.x, seam), nyq_a);
		float chisel = (fbm2(v_uv * 28.0) - 0.5) * nyq_a;
		float base_moss = (1.0 - smoothstep(0.0, 0.20, v_uv.y)) * (0.4 + 0.6 * fbm2(v_world_pos.xz * 7.0));
		vec3 stone_shift = mix(vec3(0.91, 0.91, 0.95), vec3(1.08, 1.01, 0.90), btint);
		col *= stone_shift * (0.74 + 0.36 * mix(0.5, brnd, nyq_a) + chisel * 0.20) * mix(0.48, 1.0, mortar) * mix(0.70, 1.0, smoothstep(0.0, 0.14, v_uv.y));
		col = mix(col, col * vec3(0.64, 0.86, 0.56), base_moss * 0.38);
		bump = (noise_grad(v_uv * 18.0, 0.12) * 0.20 + vec2((0.5 - bf.x), (0.5 - bf.y)) * (1.0 - mortar) * 0.20) * nyq_a;
		rough = mix(0.96, 0.88, mortar);
		spec = 0.26;
	}

	// Winter snow resting naturally ONLY on upward surfaces (roofs, flat tops, stone ledges — never vertical walls/windows/beacons!)
	if (season_winter > 0.01 && mat_id != 3 && !(mat_id == 6 && v_detail >= 0.5) && w_n.y > 0.48) {
		float sn_n = fbm2(v_world_pos.xz * 3.4 + vec2(v_world_pos.y * 1.9));
		float up_m = smoothstep(0.48, 0.78, w_n.y);
		float base_cov = 0.0;
		if (mat_id == 2) {
			float rib_peek = (v_detail < 0.35 || v_detail >= 0.70) ? (0.78 + 0.22 * sin(v_uv.x * 48.0)) : 0.90;
			base_cov = smoothstep(0.76 - season_winter * 0.70, 0.96 - season_winter * 0.36, sn_n) * rib_peek;
		} else if (mat_id == 5 || mat_id == 7 || (mat_id <= 1 && is_wall <= 0.45)) {
			base_cov = smoothstep(0.80 - season_winter * 0.72, 0.98 - season_winter * 0.38, sn_n) * 0.88;
		}
		float roof_snow = clamp(base_cov * up_m * smoothstep(0.01, 0.25, season_winter), 0.0, 0.90);
		if (roof_snow > 0.005) {
			vec3 r_snow = mix(vec3(0.46, 0.54, 0.66), vec3(0.63, 0.68, 0.76), sn_n);
			col = mix(col, r_snow, roof_snow);
			rough = mix(rough, 0.74, roof_snow);
			metal = mix(metal, 0.0, roof_snow);
			spec = mix(spec, 0.34, roof_snow);
			clearcoat = mix(clearcoat, 0.0, roof_snow);
		}
	}

	// Real seamless PBR micro-grain (brick/stucco/stone) + synchronized drifting cloud shadows!
	if (use_detail_textures > 0.5) {
		if (mat_id != 3 && !(mat_id == 6 && v_detail >= 0.5)) {
			vec2 d_uv = (w_n.y > 0.65) ? (v_world_pos.xz * 0.95) : vec2((v_world_pos.x + v_world_pos.z) * 0.95, v_world_pos.y * 0.95);
			float tex_b = texture(surface_detail_tex, d_uv).b;
			col *= 0.90 + 0.20 * tex_b;
		}
		vec2 c_uv = v_world_pos.xz * 0.022 + vec2(-t * 0.0085, -t * 0.0052);
		float c_d = texture(surface_detail_tex, c_uv).a;
		float c_sh = smoothstep(0.46, 0.78, c_d) * (1.0 - season_winter * 0.35);
		col *= mix(vec3(1.03, 1.01, 0.97), vec3(0.76, 0.82, 0.94), c_sh * 0.40);
	}

	vec3 up_ref = abs(w_n.y) > 0.85 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
	vec3 t_x = normalize(cross(up_ref, w_n));
	vec3 t_y = normalize(cross(w_n, t_x));
	vec3 w_pert = normalize(w_n + t_x * bump.x + t_y * bump.y);
	NORMAL = normalize((VIEW_MATRIX * vec4(w_pert, 0.0)).xyz);

	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = clamp(rough, 0.05, 1.0);
	METALLIC = metal;
	SPECULAR = spec;
	CLEARCOAT = clearcoat;
	CLEARCOAT_ROUGHNESS = cc_rough;
	EMISSION = emit;
	BACKLIGHT = backl;
}
