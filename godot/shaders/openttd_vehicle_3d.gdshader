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

varying vec3 v_livery;
varying vec3 v_world_normal;
varying vec2 v_uv;
varying float v_mat_id;
varying float v_local_y;
varying vec3 v_world_pos;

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
	return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
	           mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x), f.y);
}

vec2 noise_grad(vec2 p, float eps) {
	float c = value_noise(p);
	return vec2(value_noise(p + vec2(eps, 0.0)) - c, value_noise(p + vec2(0.0, eps)) - c) / eps;
}

vec3 sky_env_reflection(vec3 refl_dir) {
	float h = clamp(refl_dir.y, -1.0, 1.0);
	vec3 ground_b = vec3(0.10, 0.092, 0.082);
	vec3 horizon = vec3(0.62, 0.74, 0.86);
	vec3 zenith = vec3(0.14, 0.32, 0.64);
	vec3 sky = mix(horizon, zenith, smoothstep(0.0, 0.60, max(h, 0.0)));
	return mix(ground_b, sky, smoothstep(-0.18, 0.12, h));
}

void vertex() {
	v_livery = INSTANCE_CUSTOM.rgb;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_uv = UV;
	v_mat_id = UV2.x;
	v_local_y = VERTEX.y;
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	// COLOR.rgb = true part material color in sRGB
	// COLOR.a   = company livery mask (0.0 = untouched realistic material, 1.0 = company livery)
	vec3 mat_lin = srgb_to_linear(COLOR.rgb);
	vec3 liv_lin = srgb_to_linear(v_livery);
	vec3 albedo = mix(mat_lin, mat_lin * liv_lin, COLOR.a);

	int mat_id = int(round(v_mat_id));
	vec3 w_n = normalize(v_world_normal);
	vec3 w_view = normalize((INV_VIEW_MATRIX * vec4(VIEW, 0.0)).xyz);
	vec3 refl_w = reflect(-w_view, w_n);
	float fresnel_v = pow(1.0 - clamp(dot(w_n, w_view), 0.0, 1.0), 3.4);

	// Richer undercarriage AO + warm ground-bounce vs crisp sky top highlight
	float top_f = smoothstep(-0.52, 0.68, w_n.y);
	vec3 hemi_tint = mix(vec3(0.76, 0.72, 0.67), vec3(1.05, 1.05, 1.06), top_f);
	float wheel_ao = mix(0.84, 1.0, smoothstep(0.0, 0.085, v_local_y));
	if (mat_id != 5) {
		albedo *= hemi_tint * wheel_ao;
		// Subtle warm road-dust/grime hint on lower vertical panels near wheels/chassis
		float grime = (1.0 - smoothstep(0.02, 0.095, v_local_y)) * (1.0 - abs(w_n.y)) * 0.22;
		albedo = mix(albedo, vec3(0.20, 0.17, 0.13), grime);
	}

	vec2 bump = vec2(0.0);
	float rough = 0.72;
	float metal = 0.14;
	float spec = 0.45;
	float clearcoat = 0.0;
	float cc_rough = 0.25;
	vec3 emit = vec3(0.0);

	if (mat_id == 0) {
		// Rich clearcoat painted coachwork + crisp anti-aliased panel seams & corner rivets
		vec2 p_uv = v_uv * 10.0;
		vec2 puv = fract(p_uv);
		vec2 fw = max(fwidth(p_uv), vec2(0.001));
		vec2 seam = min(puv, 1.0 - puv);
		float lx = smoothstep(0.018 - fw.x, 0.018 + fw.x, seam.x);
		float ly = smoothstep(0.018 - fw.y, 0.018 + fw.y, seam.y);
		float nyq = 1.0 - smoothstep(0.32, 0.85, max(fw.x, fw.y));
		float line = mix(1.0, lx * ly, nyq);

		float nyq_riv = 1.0 - smoothstep(0.06, 0.16, max(fw.x, fw.y));
		float edge_band = (1.0 - smoothstep(0.04, 0.065, min(seam.x, seam.y))) * smoothstep(0.022, 0.036, min(seam.x, seam.y));
		float rivet_pat = sin(puv.x * 50.265) * sin(puv.y * 50.265);
		float rivet = step(0.55, rivet_pat) * edge_band * nyq_riv;

		float fw_fl = max(fwidth(v_uv.x * 95.0), fwidth(v_uv.y * 95.0));
		float nyq_fl = 1.0 - smoothstep(0.30, 0.82, fw_fl);
		float flake = (value_noise(v_uv * 95.0) - 0.5) * nyq_fl;

		albedo *= mix(0.70, 1.0, line) * (1.0 + flake * 0.045 + rivet * 0.06);
		vec2 seam_grad = vec2((puv.x < 0.5 ? -1.0 : 1.0) * (1.0 - lx), (puv.y < 0.5 ? -1.0 : 1.0) * (1.0 - ly)) * 0.18 * nyq;
		bump = seam_grad + vec2(rivet * 0.07);
		rough = mix(0.18, 0.44, (1.0 - line) * 0.82);
		metal = 0.30;
		spec = 0.86;
		clearcoat = 0.94;
		cc_rough = 0.065;
	} else if (mat_id == 1) {
		// Directional brushed steel / chrome / wheels / engine nacelles
		vec2 b_uv = vec2(v_uv.x * 110.0, v_uv.y * 18.0);
		float fw_b = max(fwidth(b_uv.x), fwidth(b_uv.y));
		float nyq = 1.0 - smoothstep(0.35, 0.90, fw_b);
		float brushed = (value_noise(b_uv) - 0.5) * nyq;
		albedo *= 1.0 + brushed * 0.12;
		bump = vec2(0.0, brushed * 0.08);
		metal = 0.90;
		rough = clamp(0.20 + brushed * 0.08, 0.12, 0.32);
		spec = 0.96;
		clearcoat = 0.34;
		cc_rough = 0.12;
	} else if (mat_id == 2) {
		// Deep tinted sky-reflected vehicle windows & cockpits
		vec3 env_r = sky_env_reflection(refl_w);
		albedo = mix(albedo * 0.38 + vec3(0.012, 0.026, 0.050), env_r * 0.76, 0.44 + fresnel_v * 0.48);
		rough = 0.038;
		metal = 0.44;
		spec = 0.98;
		clearcoat = 0.98;
		cc_rough = 0.025;
	} else if (mat_id == 3) {
		// Matte rubber tires / dark iron underframe / mineral & coal heaps
		vec2 g_uv = v_uv * 48.0;
		float fw_g = max(fwidth(g_uv.x), fwidth(g_uv.y));
		float nyq = 1.0 - smoothstep(0.35, 0.90, fw_g);
		float grit = (value_noise(g_uv) - 0.5) * nyq;
		float fine_g = (value_noise(v_uv * 96.0) - 0.5) * nyq;
		albedo *= 1.0 + grit * 0.20 + fine_g * 0.12;
		bump = noise_grad(g_uv, 0.14) * 0.14 * nyq;
		rough = clamp(0.92 + grit * 0.05, 0.85, 0.98);
		metal = 0.04;
		spec = 0.18;
	} else if (mat_id == 4) {
		// Corrugated shipping containers / wood timber / canvas
		float phase = v_uv.x * 75.0;
		float fw_r = fwidth(phase) / 6.283185;
		float nyq = 1.0 - smoothstep(0.28, 0.78, fw_r);
		float rib = (sin(phase) + 0.18 * sin(phase * 3.0)) * nyq;
		float wear = (value_noise(v_uv * 28.0) - 0.5) * nyq;
		albedo *= (0.88 + 0.14 * rib + wear * 0.09);
		bump = vec2(cos(phase) * 0.20 * nyq, 0.0);
		rough = clamp(0.56 - 0.06 * rib, 0.44, 0.68);
		metal = 0.26;
		spec = 0.58;
	} else if (mat_id == 5) {
		// Refined steady headlights / taillights / beacons (subtle warmer/brighter headlights in winter)
		bool is_headlight = (COLOR.r > 0.78 && COLOR.g > 0.72);
		float boost = is_headlight ? (2.75 + 0.38 * season_winter) : 2.35;
		vec3 warm_shift = is_headlight ? mix(vec3(1.0), vec3(1.05, 0.96, 0.84), season_winter) : vec3(1.0);
		emit = albedo * warm_shift * boost;
		rough = 0.08;
		metal = 0.10;
		spec = 0.92;
		clearcoat = 0.92;
		cc_rough = 0.04;
	}

	// Light frost/snow dusting ONLY on nearly horizontal upward roofs (keeps liveries & cargo unmistakable!)
	if (season_winter > 0.01 && mat_id != 2 && mat_id != 5 && w_n.y > 0.82) {
		float dust_n = value_noise(v_uv * 16.0);
		float frost_top = smoothstep(0.82, 0.96, w_n.y) * smoothstep(0.28, 0.76, dust_n) * min(season_winter * 0.26, 0.26);
		albedo = mix(albedo, vec3(0.62, 0.68, 0.76), frost_top);
		rough = mix(rough, 0.72, frost_top);
		metal = mix(metal, 0.04, frost_top);
		clearcoat = mix(clearcoat, 0.0, frost_top);
	}

	// Real seamless PBR micro-grain + subtle synchronized cloud shadows across moving vehicles
	if (use_detail_textures > 0.5 && mat_id != 5) {
		float det_v = texture(surface_detail_tex, v_uv * 2.4).b;
		albedo *= 0.93 + 0.14 * det_v;
		vec2 c_uv = v_world_pos.xz * 0.022 + vec2(-TIME * 0.0085, -TIME * 0.0052);
		float c_d = texture(surface_detail_tex, c_uv).a;
		float c_sh = smoothstep(0.46, 0.78, c_d) * (1.0 - season_winter * 0.35);
		albedo *= mix(vec3(1.03, 1.01, 0.97), vec3(0.78, 0.84, 0.94), c_sh * 0.35);
	}

	vec3 up_ref = abs(w_n.y) > 0.85 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
	vec3 t_x = normalize(cross(up_ref, w_n));
	vec3 t_y = normalize(cross(w_n, t_x));
	vec3 w_pert = normalize(w_n + t_x * bump.x + t_y * bump.y);
	NORMAL = normalize((VIEW_MATRIX * vec4(w_pert, 0.0)).xyz);

	ALBEDO = clamp(albedo, 0.0, 1.0);
	ROUGHNESS = clamp(rough, 0.04, 1.0);
	METALLIC = metal;
	SPECULAR = spec;
	CLEARCOAT = clearcoat;
	CLEARCOAT_ROUGHNESS = cc_rough;
	EMISSION = emit;
}
