shader_type spatial;
render_mode blend_mix, depth_draw_never, cull_back, unshaded;

uniform float xray_alpha : hint_range(0.05, 0.85) = 0.22;
uniform float grid_alpha : hint_range(0.0, 0.85) = 0.32;
uniform vec3 tint_color : source_color = vec3(0.45, 0.72, 0.96);
uniform float building_mode = 0.0;

varying vec3 v_world_pos;
varying vec3 v_world_normal;
varying float v_mat_id;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_mat_id = UV2.x;
}

void fragment() {
	vec3 base_lin = srgb_to_linear(COLOR.rgb);
	vec3 tint_lin = srgb_to_linear(tint_color);
	vec3 col = mix(base_lin, tint_lin, 0.62);
	float alpha = xray_alpha;

	if (building_mode > 0.5) {
		float edge_rim = 1.0 - abs(normalize(v_world_normal).y);
		alpha = xray_alpha * mix(0.65, 1.35, edge_rim);
	} else {
		vec2 fuv = fract(v_world_pos.xz);
		float edge = min(min(fuv.x, 1.0 - fuv.x), min(fuv.y, 1.0 - fuv.y));
		float g = 1.0 - smoothstep(0.015, 0.045, edge);
		col = mix(col, tint_lin * 1.35, g * grid_alpha);
		int mat_id = int(round(v_mat_id));
		if (mat_id >= 5 && mat_id <= 9) {
			/* Keep surface roads, rails, and tracks recognizable as crisp blueprint guides */
			alpha = max(alpha, xray_alpha * 1.35);
			col = mix(col, vec3(0.65, 0.85, 1.0), 0.35);
		}
		alpha = max(alpha, g * grid_alpha * 0.75);
	}

	ALBEDO = clamp(col, 0.0, 1.0);
	ALPHA = clamp(alpha, 0.04, 0.85);
}
