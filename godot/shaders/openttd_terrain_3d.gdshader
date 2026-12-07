shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

uniform float grid_strength : hint_range(0.0, 0.25) = 0.035;
uniform float detail_strength : hint_range(0.0, 0.4) = 0.16;

varying vec3 v_world_pos;
varying vec3 v_world_normal;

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

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
}

void fragment() {
	vec3 base_col = srgb_to_linear(COLOR.rgb);
	float up_factor = clamp(v_world_normal.y, 0.0, 1.0);

	// Rich organic multi-octave ground grain
	float n_broad = fbm(v_world_pos.xz * 1.35);
	float n_fine = fbm(v_world_pos.xz * 6.8);
	float grain = (n_broad * 0.55 + n_fine * 0.45) - 0.5;
	vec3 col = base_col * (1.0 + grain * detail_strength);

	// Slope-driven geological rock strata on steep hillsides (avoid tinting bright snow or dark asphalt/iron)
	float lum_srgb = dot(COLOR.rgb, vec3(0.299, 0.587, 0.114));
	float slope = 1.0 - up_factor;
	if (slope > 0.14 && lum_srgb < 0.80 && lum_srgb > 0.24) {
		float strata = sin(v_world_pos.y * 14.0 + n_fine * 3.0) * 0.5 + 0.5;
		vec3 rock_col = mix(vec3(0.11, 0.105, 0.095), vec3(0.19, 0.18, 0.17), strata);
		float rock_blend = smoothstep(0.14, 0.42, slope) * 0.72;
		col = mix(col, rock_col, rock_blend);
	}

	// Distance-faded subtle tile boundary hint
	vec2 tile_uv = fract(v_world_pos.xz);
	float edge_dist = min(min(tile_uv.x, 1.0 - tile_uv.x), min(tile_uv.y, 1.0 - tile_uv.y));
	float grid_line = 1.0 - smoothstep(0.0, 0.025, edge_dist);
	col *= 1.0 - grid_line * grid_strength * smoothstep(0.65, 0.92, up_factor);

	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = mix(0.92, 0.72, slope);
	METALLIC = 0.03;
	SPECULAR = 0.35;
}
