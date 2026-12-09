shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

varying vec3 v_livery;
varying vec3 v_world_normal;
varying vec2 v_uv;
varying float v_mat_id;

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

void vertex() {
	v_livery = INSTANCE_CUSTOM.rgb;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_uv = UV;
	v_mat_id = UV2.x;
}

void fragment() {
	// COLOR.rgb = true part material color in sRGB
	// COLOR.a   = company livery mask (0.0 = untouched realistic material, 1.0 = company livery)
	vec3 mat_lin = srgb_to_linear(COLOR.rgb);
	vec3 liv_lin = srgb_to_linear(v_livery);
	vec3 albedo = mix(mat_lin, mat_lin * liv_lin, COLOR.a);

	int mat_id = int(round(v_mat_id));
	vec3 w_n = normalize(v_world_normal);
	vec2 bump = vec2(0.0);
	float rough = 0.72;
	float metal = 0.14;
	float spec = 0.45;
	vec3 emit = vec3(0.0);

	if (mat_id == 0) {
		// Glossy Painted Coachwork + subtle anti-aliased panel seam lines
		vec2 p_uv = v_uv * 10.0;
		vec2 puv = fract(p_uv);
		vec2 fw = max(fwidth(p_uv), vec2(0.001));
		vec2 seam = min(puv, 1.0 - puv);
		float lx = smoothstep(0.02 - fw.x, 0.02 + fw.x, seam.x);
		float ly = smoothstep(0.02 - fw.y, 0.02 + fw.y, seam.y);
		float nyq = 1.0 - smoothstep(0.32, 0.85, max(fw.x, fw.y));
		float line = mix(1.0, lx * ly, nyq);
		albedo *= mix(0.78, 1.0, line);
		rough = 0.22;
		metal = 0.26;
		spec = 0.78;
	} else if (mat_id == 1) {
		// Brushed Steel / Chrome / Wheels / Railings / Engine Nacelles
		float fw_b = fwidth(v_uv.x * 60.0) + fwidth(v_uv.y * 60.0);
		float nyq = 1.0 - smoothstep(0.35, 0.90, fw_b);
		float brushed = (value_noise(v_uv * 60.0) - 0.5) * nyq;
		albedo *= 1.0 + brushed * 0.08;
		metal = 0.82;
		rough = 0.26;
		spec = 0.90;
	} else if (mat_id == 2) {
		// Deep Tinted Reflective Vehicle Windows & Cockpits
		rough = 0.06;
		metal = 0.38;
		spec = 0.96;
	} else if (mat_id == 3) {
		// Matte Rubber Tires / Dark Iron Underframe / Coal Heaps
		float fw_g = fwidth(v_uv.x * 48.0) + fwidth(v_uv.y * 48.0);
		float nyq = 1.0 - smoothstep(0.35, 0.90, fw_g);
		float grit = (value_noise(v_uv * 48.0) - 0.5) * nyq;
		albedo *= 1.0 + grit * 0.16;
		bump = vec2(grit * 0.10, grit * 0.10);
		rough = 0.88;
		metal = 0.06;
		spec = 0.22;
	} else if (mat_id == 4) {
		// Corrugated Shipping Containers / Wood Timber / Canvas
		float phase = v_uv.x * 75.0;
		float fw_r = fwidth(phase) / 6.283185;
		float nyq = 1.0 - smoothstep(0.28, 0.78, fw_r);
		float rib = sin(phase) * nyq;
		albedo *= 0.90 + 0.12 * rib;
		bump = vec2(cos(phase) * 0.14 * nyq, 0.0);
		rough = 0.54;
		metal = 0.22;
		spec = 0.55;
	} else if (mat_id == 5) {
		// Emissive Headlights / Red Taillights / Navigation Beacons
		emit = albedo * 2.0;
		rough = 0.12;
		metal = 0.10;
	}

	vec3 up_ref = abs(w_n.y) > 0.85 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
	vec3 t_x = normalize(cross(up_ref, w_n));
	vec3 t_y = normalize(cross(w_n, t_x));
	vec3 w_pert = normalize(w_n + t_x * bump.x + t_y * bump.y);
	NORMAL = normalize((VIEW_MATRIX * vec4(w_pert, 0.0)).xyz);

	ALBEDO = clamp(albedo, 0.0, 1.0);
	ROUGHNESS = clamp(rough, 0.05, 1.0);
	METALLIC = metal;
	SPECULAR = spec;
	EMISSION = emit;
}
