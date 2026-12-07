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

			// Masonry / Plaster surface texture
			if (v_detail < 0.30) {
				// Running-bond Brick courses
				float row = floor(v_uv.y * 18.0);
				vec2 brk_uv = vec2(v_uv.x * 10.0 + mod(row, 2.0) * 0.5, v_uv.y * 18.0);
				vec2 bf = fract(brk_uv);
				float brk_rnd = hash21(floor(brk_uv));
				float mortar = smoothstep(0.0, 0.11, bf.x) * smoothstep(0.0, 0.14, bf.y);
				col = mix(col * 0.62, col * (0.86 + 0.28 * brk_rnd), mortar);
				bump += vec2((0.5 - bf.x), (0.5 - bf.y)) * (1.0 - mortar) * 0.14;
			} else {
				// Textured Stucco / Clapboard
				float grain = value_noise(v_uv * 24.0) - 0.5;
				col *= 1.0 + grain * 0.10;
				bump += noise_grad(v_uv * 18.0, 0.12) * 0.06;
			}

			// Floor ledge cornices & recessed window bays
			if (lum > 0.22 && lum < 0.92 && v_uv.y > 0.04) {
				float fy = fract(v_uv.y * 3.8);
				float fx = fract(v_uv.x * 4.4);
				float bx = floor(v_uv.x * 4.4 + v_world_pos.x * 0.7);
				float by = floor(v_uv.y * 3.8 + v_world_pos.z * 0.7);

				if (fy < 0.08) {
					// Horizontal stone floor band
					col *= 1.10;
					bump.y -= 0.12;
				} else {
					bool in_sill = (fx > 0.18 && fx < 0.82 && fy > 0.14 && fy < 0.23);
					bool in_frame = (fx > 0.20 && fx < 0.80 && fy > 0.22 && fy < 0.86);
					bool in_glass = (fx > 0.26 && fx < 0.74 && fy > 0.27 && fy < 0.80);
					if (in_sill) {
						col *= 0.85;
						bump.y += 0.16;
					} else if (in_glass) {
						float mullion = (abs(fx - 0.5) < 0.03 || abs(fy - 0.54) < 0.03) ? 1.0 : 0.0;
						if (mullion > 0.5) {
							col = vec3(0.18, 0.17, 0.16);
							rough = 0.50;
						} else {
							float room_rnd = hash21(vec2(bx, by));
							vec3 dark_glass = mix(vec3(0.025, 0.045, 0.085), vec3(0.06, 0.09, 0.13), fy);
							if (room_rnd > 0.76) {
								dark_glass = mix(vec3(0.36, 0.26, 0.12), vec3(0.45, 0.35, 0.18), fy);
								emit = dark_glass * 0.42;
							} else if (room_rnd > 0.54 && fy > 0.55) {
								// Drawn interior blind
								dark_glass = vec3(0.22, 0.21, 0.18);
							}
							col = mix(col, dark_glass, 0.92);
							rough = 0.09;
							metal = 0.30;
							spec = 0.94;
							bump *= 0.0;
						}
					} else if (in_frame) {
						col *= 0.55;
						rough = 0.55;
					}
				}
			}
		}
	} else if (mat_id == 1) {
		// Glass Curtain-Wall Office Towers: dark bronze/aluminum mullions + rich tinted reflective glass
		if (is_wall > 0.45) {
			float gx = fract(v_uv.x * 5.0);
			float gy = fract(v_uv.y * 4.2);
			float bx = floor(v_uv.x * 5.0 + v_world_pos.x);
			float by = floor(v_uv.y * 4.2 + v_world_pos.z);
			bool is_mullion = (gx < 0.11 || gx > 0.89 || gy < 0.14);
			if (is_mullion) {
				col = col * 0.35 + vec3(0.06, 0.065, 0.075);
				metal = 0.78;
				rough = 0.24;
				spec = 0.84;
				bump = vec2((gx < 0.11 ? -0.1 : 0.1), gy < 0.14 ? -0.1 : 0.0);
			} else {
				float lit = hash21(vec2(bx, by));
				vec3 glass_tint = mix(col * 0.24 + vec3(0.015, 0.035, 0.065), col * 0.34, gy);
				if (lit > 0.78) {
					vec3 office = vec3(0.32, 0.26, 0.14);
					glass_tint = mix(glass_tint, office, 0.65);
					emit = office * 0.38;
				} else if (gy < 0.28) {
					glass_tint *= 0.52;
				}
				col = glass_tint;
				rough = 0.07;
				metal = 0.38;
				spec = 0.96;
			}
		} else {
			col *= 0.72;
			rough = 0.48;
			metal = 0.35;
		}
	} else if (mat_id == 2) {
		// Roofs: Terracotta Barrel Tiles / Slate Shingles / Corrugated Steel
		if (v_detail < 0.35) {
			// Curved terracotta tiles
			float row = floor(v_uv.y * 12.0);
			float barrel = sin(v_uv.x * 48.0);
			float step_y = fract(v_uv.y * 12.0);
			float tile_rnd = hash21(vec2(floor(v_uv.x * 16.0), row));
			col *= (0.84 + 0.22 * tile_rnd) * mix(0.78, 1.06, step_y) * (0.94 + 0.08 * barrel);
			bump = vec2(cos(v_uv.x * 48.0) * 0.14, -0.10 * (1.0 - step_y));
			rough = 0.74;
		} else if (v_detail < 0.70) {
			// Staggered slate shingles
			float row = floor(v_uv.y * 14.0);
			vec2 suv = vec2(v_uv.x * 12.0 + mod(row, 2.0) * 0.5, v_uv.y * 14.0);
			vec2 sf = fract(suv);
			float srnd = hash21(floor(suv));
			float edge = smoothstep(0.0, 0.12, sf.y);
			col *= (0.85 + 0.24 * srnd) * mix(0.75, 1.0, edge);
			bump = vec2((0.5 - sf.x) * 0.06, -0.14 * (1.0 - edge));
			rough = 0.62;
		} else {
			// Corrugated steel roofing ribs
			float rib = sin(v_uv.x * 54.0);
			col *= (0.90 + 0.14 * rib);
			bump = vec2(cos(v_uv.x * 54.0) * 0.18, 0.0);
			metal = 0.52;
			rough = 0.38;
			spec = 0.76;
		}
	} else if (mat_id == 3) {
		// Tree Foliage & Garden Shrubs
		float leaf_clump = value_noise(v_world_pos.xz * 18.0 + vec2(v_world_pos.y * 9.0, 0.0));
		float fine_leaf = value_noise(v_world_pos.xz * 42.0 - vec2(0.0, v_world_pos.y * 17.0));
		vec3 warm_tip = col * vec3(1.18, 1.15, 0.82);
		vec3 cool_hollow = col * vec3(0.62, 0.74, 0.76);
		col = mix(cool_hollow, warm_tip, clamp(leaf_clump * 0.65 + fine_leaf * 0.35 + w_n.y * 0.20, 0.0, 1.0));
		bump = noise_grad(v_world_pos.xz * 24.0 + v_world_pos.y * 11.0, 0.12) * 0.18;
		rough = 0.88;
		spec = 0.22;
		backl = col * 0.28;
	} else if (mat_id == 4) {
		// Bark & Timber Planks
		if (v_detail < 0.5) {
			float furrow = value_noise(vec2(v_uv.x * 26.0, v_uv.y * 6.0));
			col *= (0.76 + 0.42 * furrow);
			bump = vec2((furrow - 0.5) * 0.22, 0.0);
			rough = 0.92;
		} else {
			float plank = fract(v_uv.y * 10.0);
			float grain = value_noise(vec2(v_uv.x * 4.0, v_uv.y * 36.0));
			float seam = smoothstep(0.0, 0.12, plank);
			col *= (0.86 + 0.22 * grain) * mix(0.68, 1.0, seam);
			bump = vec2(0.0, -0.14 * (1.0 - seam));
			rough = 0.84;
		}
	} else if (mat_id == 5) {
		if (v_detail < 0.5) {
			// Formwork Architectural Concrete
			vec2 fuv = fract(v_uv * 2.5);
			float seam = min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y));
			float joint = smoothstep(0.0, 0.05, seam);
			float grit = value_noise(v_uv * 24.0) - 0.5;
			col *= (0.92 + grit * 0.14) * mix(0.78, 1.0, joint) * mix(0.82, 1.0, smoothstep(0.0, 0.15, v_uv.y));
			bump = noise_grad(v_uv * 16.0, 0.15) * 0.08;
			rough = 0.80;
		} else {
			// Riveted Structural Steel Girders / Cranes / Towers
			float panel = fract(v_uv.x * 4.0) * fract(v_uv.y * 4.0);
			float grit = value_noise(v_uv * 18.0) - 0.5;
			col *= (0.94 + grit * 0.12);
			metal = 0.68;
			rough = 0.34;
			spec = 0.82;
			bump = vec2(cos(v_uv.x * 25.0) * 0.05, sin(v_uv.y * 25.0) * 0.05) * (1.0 - smoothstep(0.0, 0.2, panel));
		}
	} else if (mat_id == 6) {
		if (v_detail >= 0.5) {
			// Emissive Signal Lamps / Beacons / Lantern Room
			emit = col * 1.9;
			rough = 0.12;
			metal = 0.10;
		} else {
			// Structural Skylight / Control Tower Glazing
			float gx = fract(v_uv.x * 5.0);
			float gy = fract(v_uv.y * 5.0);
			bool mull = (gx < 0.09 || gy < 0.09);
			if (mull) {
				col = vec3(0.18, 0.20, 0.24);
				metal = 0.72;
				rough = 0.30;
			} else {
				col = mix(col, vec3(0.08, 0.16, 0.26), 0.55);
				rough = 0.07;
				metal = 0.32;
				spec = 0.96;
			}
		}
	} else if (mat_id == 7) {
		// Dressed Ashlar Stone (Plinths, Tunnels, Bridge Piers, Lock Walls)
		float row = floor(v_uv.y * 6.0);
		vec2 suv = vec2(v_uv.x * 3.2 + mod(row, 2.0) * 0.5, v_uv.y * 6.0);
		vec2 bf = fract(suv);
		float brnd = hash21(floor(suv));
		float seam = min(min(bf.x, 1.0 - bf.x), min(bf.y, 1.0 - bf.y));
		float mortar = smoothstep(0.0, 0.09, seam);
		col *= (0.78 + 0.34 * brnd) * mix(0.56, 1.0, mortar) * mix(0.76, 1.0, smoothstep(0.0, 0.12, v_uv.y));
		bump = noise_grad(v_uv * 16.0, 0.12) * 0.14;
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
