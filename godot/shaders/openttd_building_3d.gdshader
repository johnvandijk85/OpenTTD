shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

varying vec3 v_world_pos;
varying vec3 v_world_normal;
varying float v_local_y;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

float hash21(vec2 p) {
	p = fract(p * vec2(127.1, 311.7));
	p += dot(p, p + 34.5);
	return fract(p.x * p.y);
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_local_y = VERTEX.y;
}

void fragment() {
	vec3 col = srgb_to_linear(COLOR.rgb);
	float up_factor = clamp(v_world_normal.y, 0.0, 1.0);
	float is_wall = 1.0 - smoothstep(0.35, 0.75, abs(v_world_normal.y));
	float lum_srgb = dot(COLOR.rgb, vec3(0.299, 0.587, 0.114));

	float rough = 0.82;
	float metal = 0.04;
	float spec = 0.40;
	vec3 emit = vec3(0.0);

	// Architectural masonry & glass bays on vertical walls of buildings
	if (is_wall > 0.5 && lum_srgb > 0.24 && lum_srgb < 0.90) {
		vec2 wall_uv = vec2(v_world_pos.x + v_world_pos.z, v_world_pos.y);
		float bx = floor(wall_uv.x * 5.0);
		float by = floor(wall_uv.y * 4.5);
		float win_x = fract(wall_uv.x * 5.0);
		float win_y = fract(wall_uv.y * 4.5);

		// Brick/panel micro-variation
		float masonry = hash21(vec2(floor(wall_uv.x * 16.0), floor(wall_uv.y * 12.0))) - 0.5;
		col *= (1.0 + masonry * 0.07);

		// Recessed dark frame + reflective glass pane
		bool in_frame = (win_x > 0.18 && win_x < 0.82 && win_y > 0.20 && win_y < 0.84);
		bool in_glass = (win_x > 0.23 && win_x < 0.77 && win_y > 0.26 && win_y < 0.78);
		if (in_glass && fract(v_world_pos.y * 2.0) > 0.18) {
			float lit_rnd = hash21(vec2(bx, by));
			vec3 glass_col = vec3(0.03, 0.055, 0.095);
			if (lit_rnd > 0.76) {
				glass_col = vec3(0.28, 0.22, 0.11);
				emit = glass_col * 0.35;
			}
			col = mix(col, glass_col, 0.88 * is_wall);
			rough = 0.12;
			metal = 0.25;
			spec = 0.90;
		} else if (in_frame) {
			col *= 0.65;
			rough = 0.55;
		}
	} else if (up_factor > 0.55) {
		// Subtle shingle / roof membrane variation
		float sh = sin(v_world_pos.x * 26.0 + v_world_pos.z * 26.0) * 0.03;
		col *= (1.0 + sh);
		rough = 0.78;
	}

	ALBEDO = clamp(col, 0.0, 1.0);
	ROUGHNESS = rough;
	METALLIC = metal;
	SPECULAR = spec;
	EMISSION = emit;
}
