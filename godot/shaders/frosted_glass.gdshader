shader_type canvas_item;

uniform sampler2D screen_texture : hint_screen_texture, repeat_disable, filter_linear_mipmap;
uniform vec2 panel_size = vec2(368.0, 560.0);
uniform float corner_radius = 16.0;
uniform float blur_radius = 3.0;
uniform vec4 tint_color : source_color = vec4(0.055, 0.085, 0.135, 0.80);
uniform vec4 border_color : source_color = vec4(0.68, 0.82, 1.0, 0.20);

float rounded_box_sdf(vec2 center_pos, vec2 half_size, float radius) {
	vec2 q = abs(center_pos) - half_size + vec2(radius);
	return length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0) - radius;
}

void fragment() {
	vec2 safe_size = max(panel_size, vec2(4.0));
	vec2 px = UV * safe_size;
	vec2 half_size = safe_size * 0.5;
	float r = min(corner_radius, min(half_size.x, half_size.y));
	float d = rounded_box_sdf(px - half_size, half_size, r);

	float outer_alpha = 1.0 - smoothstep(-0.75, 0.75, d);
	if (outer_alpha <= 0.001) {
		discard;
	}

	vec2 step_uv = SCREEN_PIXEL_SIZE * blur_radius;
	vec3 bg = textureLod(screen_texture, SCREEN_UV, 2.2).rgb * 0.28;
	bg += textureLod(screen_texture, SCREEN_UV + vec2(step_uv.x, 0.0), 1.8).rgb * 0.10;
	bg += textureLod(screen_texture, SCREEN_UV - vec2(step_uv.x, 0.0), 1.8).rgb * 0.10;
	bg += textureLod(screen_texture, SCREEN_UV + vec2(0.0, step_uv.y), 1.8).rgb * 0.10;
	bg += textureLod(screen_texture, SCREEN_UV - vec2(0.0, step_uv.y), 1.8).rgb * 0.10;
	bg += textureLod(screen_texture, SCREEN_UV + vec2(step_uv.x, step_uv.y) * 0.75, 2.0).rgb * 0.08;
	bg += textureLod(screen_texture, SCREEN_UV + vec2(-step_uv.x, step_uv.y) * 0.75, 2.0).rgb * 0.08;
	bg += textureLod(screen_texture, SCREEN_UV + vec2(step_uv.x, -step_uv.y) * 0.75, 2.0).rgb * 0.08;
	bg += textureLod(screen_texture, SCREEN_UV + vec2(-step_uv.x, -step_uv.y) * 0.75, 2.0).rgb * 0.08;

	// Subtle vertical glass sheen (slightly brighter near top highlight)
	float top_sheen = (1.0 - UV.y) * 0.045;
	vec3 frosted = mix(bg, tint_color.rgb, tint_color.a) + vec3(top_sheen * 0.75, top_sheen * 0.90, top_sheen * 1.15);

	// 1.2px luminous hairline border, brightest along top bevel
	float border_mask = smoothstep(-1.5, -0.35, d) * (1.0 - smoothstep(-0.35, 0.75, d));
	float bevel = mix(0.65, 1.35, 1.0 - UV.y);
	vec3 final_col = mix(frosted, border_color.rgb, clamp(border_mask * border_color.a * bevel * 1.4, 0.0, 1.0));

	COLOR = vec4(final_col, outer_alpha);
}
