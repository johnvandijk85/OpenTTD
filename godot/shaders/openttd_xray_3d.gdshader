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

float grid_line(vec2 coord, float half_px) {
	vec2 fuv = abs(fract(coord - 0.5) - 0.5);
	vec2 fw = max(fwidth(coord), vec2(0.0008));
	vec2 d = fuv / fw;
	return 1.0 - smoothstep(half_px * 0.55, half_px * 1.35, min(d.x, d.y));
}

void vertex() {
	v_world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	v_world_normal = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz);
	v_mat_id = UV2.x;
}

void fragment() {
	vec3 base_lin = srgb_to_linear(COLOR.rgb);
	vec3 tint_lin = srgb_to_linear(tint_color);
	float base_lum = dot(base_lin, vec3(0.299, 0.587, 0.114));

	vec3 w_n = normalize(v_world_normal);
	float view_dist = length(VERTEX);
	float ndv = clamp(abs(dot(normalize(NORMAL), normalize(VIEW))), 0.0, 1.0);
	float fresnel = pow(1.0 - ndv, 2.35);
	float wall_factor = 1.0 - abs(w_n.y);
	int mat_id = int(round(v_mat_id));

	/* Clean architectural blueprint ramp (cool slate shadows -> frosted ice highlights, zero muddy grey smear) */
	vec3 slate_dark = tint_lin * vec3(0.20, 0.28, 0.40);
	vec3 blueprint_hi = mix(tint_lin * 1.28, vec3(0.66, 0.84, 1.0), 0.35);
	vec3 col = mix(slate_dark, blueprint_hi, smoothstep(0.02, 0.72, base_lum));
	col = mix(col, base_lin, 0.14);

	float dist_fade = mix(1.0, 0.56, smoothstep(26.0, 78.0, view_dist));
	float alpha = xray_alpha;

	if (building_mode > 0.5) {
		/* Frosted architectural glass shells with crisp Fresnel edge-rim separation */
		float rim_sharp = smoothstep(0.38, 0.92, fresnel);
		float edge_w = mix(0.26, 1.0, clamp(fresnel * 0.72 + wall_factor * 0.38, 0.0, 1.0));
		vec3 glass_body = mix(tint_lin * 0.46, vec3(0.58, 0.82, 1.0), 0.22 + 0.30 * wall_factor);
		vec3 rim_glow = mix(tint_lin * 1.35, vec3(0.76, 0.92, 1.0), 0.58);
		col = mix(glass_body, rim_glow, rim_sharp * 0.78);

		if (mat_id == 3) {
			/* Soften foliage/trees heavily so parks never clutter underground views */
			col = mix(col, vec3(0.20, 0.46, 0.50), 0.42);
			alpha = xray_alpha * mix(0.22, 0.62, fresnel) * dist_fade;
		} else if (mat_id == 6) {
			/* Subtle crisp outline on glazed canopies, skylights & metro entrance glass */
			alpha = xray_alpha * mix(0.58, 1.75, rim_sharp) * mix(1.0, 0.78, smoothstep(30.0, 82.0, view_dist));
		} else {
			/* Keep building interiors airy so stacked footprints never turn murky */
			alpha = xray_alpha * (edge_w * 0.95 + rim_sharp * 1.25) * dist_fade;
		}
		alpha = clamp(alpha, 0.02, 0.46);
	} else {
		/* Terrain / Water blueprint veil with Nyquist-safe flicker-free minor + major CAD grid */
		float fw_minor = max(fwidth(v_world_pos.x), fwidth(v_world_pos.z));
		float nyq_minor = 1.0 - smoothstep(0.08, 0.24, fw_minor);
		float nyq_major = 1.0 - smoothstep(0.26, 0.72, fw_minor);

		float g_minor = grid_line(v_world_pos.xz, 1.05) * nyq_minor * dist_fade;
		float g_major = grid_line(v_world_pos.xz * 0.25, 1.35) * nyq_major * mix(1.0, 0.68, smoothstep(36.0, 90.0, view_dist));
		float grid_mix = clamp(max(g_minor * 0.62, g_major), 0.0, 1.0);

		vec3 grid_col = mix(tint_lin * 1.38, vec3(0.70, 0.88, 1.0), 0.45);
		col = mix(col, vec3(0.52, 0.74, 0.94), fresnel * 0.22);

		/* Suppress noisy natural-terrain veil while preserving crisp roads, rails & town footprints */
		float surface_weight = 0.70;
		if (mat_id == 6) {
			/* Asphalt roads & tarmac: crisp blueprint orientation ribbon */
			col = mix(col, vec3(0.62, 0.83, 1.0), 0.56);
			surface_weight = 1.32;
		} else if (mat_id == 9) {
			/* Steel rails, crosswalks & lane markings: ultra-legible thin guides */
			col = mix(col, vec3(0.80, 0.93, 1.0), 0.72);
			surface_weight = 1.52;
		} else if (mat_id == 5) {
			/* Sidewalks, plazas & curbs: soft crisp street-edge framing */
			col = mix(col, vec3(0.52, 0.76, 0.96), 0.34);
			surface_weight = 1.00;
		} else if (mat_id == 7) {
			/* Ballast & retaining walls */
			col = mix(col, vec3(0.46, 0.68, 0.90), 0.25);
			surface_weight = 0.92;
		} else if (mat_id == 8) {
			/* Seabed silt beneath frosted water */
			surface_weight = 0.54;
		} else {
			/* Natural grass/farm/rock/snow/sand: quiet translucent blueprint wash */
			col *= 0.88;
			surface_weight = mix(0.66, 0.82, clamp(wall_factor * 1.5, 0.0, 1.0));
		}

		/* Water-mode detection via low grid_alpha keeps ocean frosted without heavy terrain grids */
		float is_water_like = smoothstep(0.24, 0.14, grid_alpha);
		if (is_water_like > 0.5) {
			col = mix(col, mix(tint_lin * 0.95, vec3(0.48, 0.78, 0.96), fresnel * 0.45), 0.36);
		}

		float veil_a = xray_alpha * surface_weight * mix(0.76, 1.18, fresnel * 0.70 + wall_factor * 0.30);
		veil_a *= mix(1.0, 0.74, smoothstep(32.0, 88.0, view_dist));

		col = mix(col, grid_col, grid_mix * clamp(grid_alpha * 1.45, 0.0, 0.92));
		alpha = max(veil_a, grid_mix * grid_alpha * 0.82);
		alpha = clamp(alpha, 0.03, 0.78);
	}

	ALBEDO = clamp(col, 0.0, 1.0);
	ALPHA = alpha;
}
