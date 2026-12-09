shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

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

float aa_line(float x, float center, float half_w, vec2 fw_x) {
	float d = abs(x - center);
	return 1.0 - smoothstep(half_w - fw_x.x, half_w + fw_x.x, d);
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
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

	float rough = 0.80;
	float metal = 0.04;
	float spec = 0.42;
	vec3 emit = vec3(0.0);
	vec3 backl = vec3(0.0);
	vec2 bump = vec2(0.0);

	if (mat_id == 0) {
		// Brick / Stone / Stucco Building Walls with mortar, ledges, framed glass & warm interiors
		if (is_wall > 0.45) {
			float lum = dot(COLOR.rgb, vec3(0.299, 0.587, 0.114));
			float base_ao = mix(0.76, 1.0, smoothstep(0.0, 0.10, v_uv.y));
			col *= base_ao;

			// Masonry / Plaster surface texture with Nyquist attenuation
			if (v_detail < 0.30) {
				// Running-bond Brick courses
				float row = floor(v_uv.y * 18.0);
				vec2 brk_uv = vec2(v_uv.x * 10.0 + mod(row, 2.0) * 0.5, v_uv.y * 18.0);
				vec2 bf = fract(brk_uv);
				vec2 bfw = max(fwidth(brk_uv), vec2(0.001));
				float nyq_b = 1.0 - smoothstep(0.30, 0.82, max(bfw.x, bfw.y));
				float brk_rnd = hash21(floor(brk_uv));
				float mortar = mix(0.92, smoothstep(0.06 - bfw.x, 0.06 + bfw.x, bf.x) * smoothstep(0.07 - bfw.y, 0.07 + bfw.y, bf.y), nyq_b);
				col = mix(col * 0.62, col * (0.86 + 0.28 * mix(0.5, brk_rnd, nyq_b)), mortar);
				bump += vec2((0.5 - bf.x), (0.5 - bf.y)) * (1.0 - mortar) * 0.14 * nyq_b;
			} else {
				// Textured Stucco / Clapboard
				vec2 g_uv = v_uv * 24.0;
				float nyq_g = 1.0 - smoothstep(0.28, 0.80, max(fwidth(g_uv.x), fwidth(g_uv.y)));
				float grain = (value_noise(g_uv) - 0.5) * nyq_g;
				col *= 1.0 + grain * 0.10;
				bump += noise_grad(v_uv * 18.0, 0.12) * 0.06 * nyq_g;
			}

			// Floor ledge cornices & recessed derivative-antialiased window bays
			if (lum > 0.22 && lum < 0.92 && v_uv.y > 0.04) {
				vec2 wuv = vec2(v_uv.x * 4.4, v_uv.y * 3.8);
				vec2 wfw = max(fwidth(wuv), vec2(0.002));
				float nyq_w = 1.0 - smoothstep(0.32, 0.78, max(wfw.x, wfw.y));
				float fx = fract(wuv.x);
				float fy = fract(wuv.y);
				float bx = floor(wuv.x + v_world_pos.x * 0.7);
				float by = floor(wuv.y + v_world_pos.z * 0.7);

				float ledge_m = (1.0 - smoothstep(0.08 - wfw.y, 0.08 + wfw.y, fy)) * nyq_w;
				float sill_m = aa_box(vec2(fx, fy), vec2(0.18, 0.14), vec2(0.82, 0.23), wfw) * nyq_w;
				float frame_m = aa_box(vec2(fx, fy), vec2(0.20, 0.22), vec2(0.80, 0.86), wfw) * nyq_w;
				float glass_m = aa_box(vec2(fx, fy), vec2(0.26, 0.27), vec2(0.74, 0.80), wfw) * nyq_w;
				float mull_x = aa_line(fx, 0.5, 0.03, vec2(wfw.x, 0.0));
				float mull_y = aa_line(fy, 0.54, 0.03, vec2(wfw.y, 0.0));
				float mull_m = clamp(mull_x + mull_y, 0.0, 1.0) * glass_m;

				col *= mix(1.0, 1.10, ledge_m);
				bump.y -= 0.12 * ledge_m;

				float frame_only = max(frame_m - glass_m, 0.0);
				col = mix(col, col * 0.55, frame_only);
				rough = mix(rough, 0.55, frame_only);

				col = mix(col, col * 0.85, sill_m * (1.0 - glass_m));
				bump.y += 0.16 * sill_m * (1.0 - glass_m);

				float room_rnd = hash21(vec2(bx, by));
				vec3 dark_glass = mix(vec3(0.025, 0.045, 0.085), vec3(0.06, 0.09, 0.13), fy);
				vec3 lit_emit = vec3(0.0);
				if (room_rnd > 0.76) {
					dark_glass = mix(vec3(0.36, 0.26, 0.12), vec3(0.45, 0.35, 0.18), fy);
					lit_emit = dark_glass * 0.42;
				} else if (room_rnd > 0.54 && fy > 0.55) {
					dark_glass = vec3(0.22, 0.21, 0.18);
				}

				float pane_m = max(glass_m - mull_m, 0.0);
				col = mix(col, mix(col, dark_glass, 0.92), pane_m);
				rough = mix(rough, 0.09, pane_m);
				metal = mix(metal, 0.30, pane_m);
				spec = mix(spec, 0.94, pane_m);
				emit = mix(emit, lit_emit, pane_m);
				bump *= (1.0 - pane_m);

				col = mix(col, vec3(0.18, 0.17, 0.16), mull_m);
				rough = mix(rough, 0.50, mull_m);
			}
		}
	} else if (mat_id == 1) {
		// Glass Curtain-Wall Office Towers: derivative-antialiased bronze/aluminum mullions + reflective glass
		if (is_wall > 0.45) {
			vec2 guv_scaled = vec2(v_uv.x * 5.0, v_uv.y * 4.2);
			vec2 gfw = max(fwidth(guv_scaled), vec2(0.002));
			float nyq_c = 1.0 - smoothstep(0.32, 0.80, max(gfw.x, gfw.y));
			float gx = fract(guv_scaled.x);
			float gy = fract(guv_scaled.y);
			float bx = floor(guv_scaled.x + v_world_pos.x);
			float by = floor(guv_scaled.y + v_world_pos.z);

			float edge_x = 1.0 - aa_box(vec2(gx, 0.5), vec2(0.11, 0.0), vec2(0.89, 1.0), vec2(gfw.x, 0.001));
			float edge_y = 1.0 - smoothstep(0.14 - gfw.y, 0.14 + gfw.y, gy);
			float mull_m = clamp(max(edge_x, edge_y), 0.0, 1.0) * nyq_c;
			float pane_m = 1.0 - mull_m;

			float lit = hash21(vec2(bx, by));
			vec3 glass_tint = mix(col * 0.24 + vec3(0.015, 0.035, 0.065), col * 0.34, gy);
			vec3 off_emit = vec3(0.0);
			if (lit > 0.78) {
				vec3 office = vec3(0.32, 0.26, 0.14);
				glass_tint = mix(glass_tint, office, 0.65);
				off_emit = office * 0.38;
			} else if (gy < 0.28) {
				glass_tint *= 0.52;
			}

			vec3 mull_col = col * 0.35 + vec3(0.06, 0.065, 0.075);
			col = mix(glass_tint, mull_col, mull_m);
			rough = mix(0.07, 0.24, mull_m);
			metal = mix(0.38, 0.78, mull_m);
			spec = mix(0.96, 0.84, mull_m);
			emit = off_emit * pane_m;
			bump = vec2((gx < 0.11 ? -0.1 : 0.1), gy < 0.14 ? -0.1 : 0.0) * mull_m;
		} else {
			col *= 0.72;
			rough = 0.48;
			metal = 0.35;
		}
	} else if (mat_id == 2) {
		// Roofs: Terracotta Barrel Tiles / Slate Shingles / Corrugated Steel with Nyquist attenuation
		if (v_detail < 0.35) {
			// Curved terracotta tiles
			float row = floor(v_uv.y * 12.0);
			float phase = v_uv.x * 48.0;
			float nyq_t = 1.0 - smoothstep(0.28, 0.80, fwidth(phase) / 6.283185);
			float barrel = sin(phase) * nyq_t;
			float step_y = mix(0.9, fract(v_uv.y * 12.0), nyq_t);
			float tile_rnd = hash21(vec2(floor(v_uv.x * 16.0), row));
			col *= (0.84 + 0.22 * mix(0.5, tile_rnd, nyq_t)) * mix(0.78, 1.06, step_y) * (0.94 + 0.08 * barrel);
			bump = vec2(cos(phase) * 0.14, -0.10 * (1.0 - step_y)) * nyq_t;
			rough = 0.74;
		} else if (v_detail < 0.70) {
			// Staggered slate shingles
			float row = floor(v_uv.y * 14.0);
			vec2 suv = vec2(v_uv.x * 12.0 + mod(row, 2.0) * 0.5, v_uv.y * 14.0);
			vec2 sfw = max(fwidth(suv), vec2(0.002));
			float nyq_s = 1.0 - smoothstep(0.30, 0.82, max(sfw.x, sfw.y));
			vec2 sf = fract(suv);
			float srnd = hash21(floor(suv));
			float edge = mix(0.92, smoothstep(0.06 - sfw.y, 0.06 + sfw.y, sf.y), nyq_s);
			col *= (0.85 + 0.24 * mix(0.5, srnd, nyq_s)) * mix(0.75, 1.0, edge);
			bump = vec2((0.5 - sf.x) * 0.06, -0.14 * (1.0 - edge)) * nyq_s;
			rough = 0.62;
		} else {
			// Corrugated steel roofing ribs
			float phase = v_uv.x * 54.0;
			float nyq_c = 1.0 - smoothstep(0.28, 0.78, fwidth(phase) / 6.283185);
			float rib = sin(phase) * nyq_c;
			col *= (0.90 + 0.14 * rib);
			bump = vec2(cos(phase) * 0.18 * nyq_c, 0.0);
			metal = 0.52;
			rough = 0.38;
			spec = 0.76;
		}
	} else if (mat_id == 3) {
		// Tree Foliage & Garden Shrubs
		vec2 f_uv = v_world_pos.xz * 18.0 + vec2(v_world_pos.y * 9.0, 0.0);
		float nyq_l = 1.0 - smoothstep(0.25, 0.75, max(fwidth(f_uv.x), fwidth(f_uv.y)));
		float leaf_clump = mix(0.5, value_noise(f_uv), nyq_l);
		float fine_leaf = mix(0.5, value_noise(v_world_pos.xz * 42.0 - vec2(0.0, v_world_pos.y * 17.0)), nyq_l);
		vec3 warm_tip = col * vec3(1.18, 1.15, 0.82);
		vec3 cool_hollow = col * vec3(0.62, 0.74, 0.76);
		col = mix(cool_hollow, warm_tip, clamp(leaf_clump * 0.65 + fine_leaf * 0.35 + w_n.y * 0.20, 0.0, 1.0));
		bump = noise_grad(v_world_pos.xz * 24.0 + v_world_pos.y * 11.0, 0.12) * 0.18 * nyq_l;
		rough = 0.88;
		spec = 0.22;
		backl = col * 0.28;
	} else if (mat_id == 4) {
		// Bark & Timber Planks
		if (v_detail < 0.5) {
			vec2 b_uv = vec2(v_uv.x * 26.0, v_uv.y * 6.0);
			float nyq_k = 1.0 - smoothstep(0.30, 0.82, max(fwidth(b_uv.x), fwidth(b_uv.y)));
			float furrow = mix(0.5, value_noise(b_uv), nyq_k);
			col *= (0.76 + 0.42 * furrow);
			bump = vec2((furrow - 0.5) * 0.22, 0.0);
			rough = 0.92;
		} else {
			float p_y = v_uv.y * 10.0;
			float fw_y = fwidth(p_y);
			float nyq_k = 1.0 - smoothstep(0.30, 0.82, fw_y);
			float plank = fract(p_y);
			float grain = mix(0.5, value_noise(vec2(v_uv.x * 4.0, v_uv.y * 36.0)), nyq_k);
			float seam = mix(0.92, smoothstep(0.06 - fw_y, 0.06 + fw_y, plank), nyq_k);
			col *= (0.86 + 0.22 * grain) * mix(0.68, 1.0, seam);
			bump = vec2(0.0, -0.14 * (1.0 - seam));
			rough = 0.84;
		}
	} else if (mat_id == 5) {
		if (v_detail < 0.5) {
			// Formwork Architectural Concrete
			vec2 f_sc = v_uv * 2.5;
			vec2 ffw = max(fwidth(f_sc), vec2(0.002));
			float nyq_m = 1.0 - smoothstep(0.30, 0.82, max(ffw.x, ffw.y));
			vec2 fuv = fract(f_sc);
			float seam = min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y));
			float joint = mix(0.95, smoothstep(0.025 - ffw.x, 0.025 + ffw.x, seam), nyq_m);
			float grit = (value_noise(v_uv * 24.0) - 0.5) * nyq_m;
			col *= (0.92 + grit * 0.14) * mix(0.78, 1.0, joint) * mix(0.82, 1.0, smoothstep(0.0, 0.15, v_uv.y));
			bump = noise_grad(v_uv * 16.0, 0.15) * 0.08 * nyq_m;
			rough = 0.80;
		} else {
			// Riveted Structural Steel Girders / Cranes / Towers
			float panel = fract(v_uv.x * 4.0) * fract(v_uv.y * 4.0);
			float nyq_m = 1.0 - smoothstep(0.30, 0.82, max(fwidth(v_uv.x * 18.0), fwidth(v_uv.y * 18.0)));
			float grit = (value_noise(v_uv * 18.0) - 0.5) * nyq_m;
			col *= (0.94 + grit * 0.12);
			metal = 0.68;
			rough = 0.34;
			spec = 0.82;
			bump = vec2(cos(v_uv.x * 25.0) * 0.05, sin(v_uv.y * 25.0) * 0.05) * (1.0 - smoothstep(0.0, 0.2, panel)) * nyq_m;
		}
	} else if (mat_id == 6) {
		if (v_detail >= 0.5) {
			// Emissive Signal Lamps / Beacons / Lantern Room
			emit = col * 1.9;
			rough = 0.12;
			metal = 0.10;
		} else {
			// Structural Skylight / Control Tower Glazing (derivative-antialiased mullions)
			vec2 suv = v_uv * 5.0;
			vec2 sfw = max(fwidth(suv), vec2(0.002));
			float nyq_sk = 1.0 - smoothstep(0.32, 0.82, max(sfw.x, sfw.y));
			vec2 sf = fract(suv);
			float edge_x = 1.0 - smoothstep(0.09 - sfw.x, 0.09 + sfw.x, sf.x);
			float edge_y = 1.0 - smoothstep(0.09 - sfw.y, 0.09 + sfw.y, sf.y);
			float mull_m = clamp(max(edge_x, edge_y), 0.0, 1.0) * nyq_sk;
			col = mix(mix(col, vec3(0.08, 0.16, 0.26), 0.55), vec3(0.18, 0.20, 0.24), mull_m);
			rough = mix(0.07, 0.30, mull_m);
			metal = mix(0.32, 0.72, mull_m);
			spec = mix(0.96, 0.50, mull_m);
		}
	} else if (mat_id == 7) {
		// Dressed Ashlar Stone (Plinths, Tunnels, Bridge Piers, Lock Walls)
		float row = floor(v_uv.y * 6.0);
		vec2 suv = vec2(v_uv.x * 3.2 + mod(row, 2.0) * 0.5, v_uv.y * 6.0);
		vec2 sfw = max(fwidth(suv), vec2(0.002));
		float nyq_a = 1.0 - smoothstep(0.30, 0.82, max(sfw.x, sfw.y));
		vec2 bf = fract(suv);
		float brnd = hash21(floor(suv));
		float seam = min(min(bf.x, 1.0 - bf.x), min(bf.y, 1.0 - bf.y));
		float mortar = mix(0.92, smoothstep(0.045 - sfw.x, 0.045 + sfw.x, seam), nyq_a);
		col *= (0.78 + 0.34 * mix(0.5, brnd, nyq_a)) * mix(0.56, 1.0, mortar) * mix(0.76, 1.0, smoothstep(0.0, 0.12, v_uv.y));
		bump = noise_grad(v_uv * 16.0, 0.12) * 0.14 * nyq_a;
		rough = 0.86;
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
	EMISSION = emit;
	BACKLIGHT = backl;
}
