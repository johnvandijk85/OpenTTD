shader_type canvas_item;

// 0 = 32bpp direct (BGRA8 uploaded as RGBA8 -> swizzle .bgr)
// 1 = 40bpp-anim (BGRA8 + R8 anim mask + 256x1 RGBA8 palette)
// 2 = 8bpp indexed (R8 + 256x1 RGBA8 palette)
uniform int blitter_mode = 1;
uniform bool ui_overlay_mode = true;
uniform sampler2D screen_tex : hint_screen_texture, filter_linear_mipmap;
uniform sampler2D anim_tex : filter_nearest, repeat_disable;
uniform sampler2D palette_tex : filter_nearest, repeat_disable;

uniform sampler2D subvp_tex_1 : filter_linear, repeat_disable;
uniform sampler2D subvp_tex_2 : filter_linear, repeat_disable;
uniform sampler2D subvp_tex_3 : filter_linear, repeat_disable;
uniform sampler2D subvp_tex_4 : filter_linear, repeat_disable;
uniform sampler2D subvp_tex_5 : filter_linear, repeat_disable;
uniform sampler2D subvp_tex_6 : filter_linear, repeat_disable;

uniform vec4 subvp_rect_1 = vec4(0.0);
uniform vec4 subvp_rect_2 = vec4(0.0);
uniform vec4 subvp_rect_3 = vec4(0.0);
uniform vec4 subvp_rect_4 = vec4(0.0);
uniform vec4 subvp_rect_5 = vec4(0.0);
uniform vec4 subvp_rect_6 = vec4(0.0);

uniform float subvp_tint_1 = 0.0;
uniform float subvp_tint_2 = 0.0;
uniform float subvp_tint_3 = 0.0;
uniform float subvp_tint_4 = 0.0;
uniform float subvp_tint_5 = 0.0;
uniform float subvp_tint_6 = 0.0;

float max3(vec3 v) {
	return max(max(v.x, v.y), v.z);
}

vec3 adj_brightness(vec3 colour, float brightness) {
	vec3 adj = colour * (brightness > 0.0 ? brightness / 0.5 : 1.0);
	vec3 ob_vec = clamp(adj - 1.0, 0.0, 1.0);
	float ob = (ob_vec.r + ob_vec.g + ob_vec.b) / 2.0;
	return clamp(adj + ob * (1.0 - adj), 0.0, 1.0);
}

vec3 sample_frosted_bg(vec2 suv, vec2 px_size) {
	vec2 step_uv = px_size * 2.6;
	vec3 bg = textureLod(screen_tex, suv, 2.1).rgb * 0.36;
	bg += textureLod(screen_tex, suv + vec2(step_uv.x, step_uv.y), 1.8).rgb * 0.16;
	bg += textureLod(screen_tex, suv + vec2(-step_uv.x, step_uv.y), 1.8).rgb * 0.16;
	bg += textureLod(screen_tex, suv + vec2(step_uv.x, -step_uv.y), 1.8).rgb * 0.16;
	bg += textureLod(screen_tex, suv + vec2(-step_uv.x, -step_uv.y), 1.8).rgb * 0.16;
	return bg;
}

vec4 sample_subvp(int slot, vec2 screen_uv) {
	vec4 r = vec4(0.0);
	vec4 tex = vec4(0.0, 0.0, 0.0, 1.0);
	float tint = 0.0;
	if (slot == 1) {
		r = subvp_rect_1;
		tint = subvp_tint_1;
		vec2 luv = clamp((screen_uv - r.xy) / max(r.zw, vec2(0.0001)), 0.0, 1.0);
		tex = texture(subvp_tex_1, luv);
	} else if (slot == 2) {
		r = subvp_rect_2;
		tint = subvp_tint_2;
		vec2 luv = clamp((screen_uv - r.xy) / max(r.zw, vec2(0.0001)), 0.0, 1.0);
		tex = texture(subvp_tex_2, luv);
	} else if (slot == 3) {
		r = subvp_rect_3;
		tint = subvp_tint_3;
		vec2 luv = clamp((screen_uv - r.xy) / max(r.zw, vec2(0.0001)), 0.0, 1.0);
		tex = texture(subvp_tex_3, luv);
	} else if (slot == 4) {
		r = subvp_rect_4;
		tint = subvp_tint_4;
		vec2 luv = clamp((screen_uv - r.xy) / max(r.zw, vec2(0.0001)), 0.0, 1.0);
		tex = texture(subvp_tex_4, luv);
	} else if (slot == 5) {
		r = subvp_rect_5;
		tint = subvp_tint_5;
		vec2 luv = clamp((screen_uv - r.xy) / max(r.zw, vec2(0.0001)), 0.0, 1.0);
		tex = texture(subvp_tex_5, luv);
	} else if (slot == 6) {
		r = subvp_rect_6;
		tint = subvp_tint_6;
		vec2 luv = clamp((screen_uv - r.xy) / max(r.zw, vec2(0.0001)), 0.0, 1.0);
		tex = texture(subvp_tex_6, luv);
	}
	if (tint > 0.5) {
		float g = dot(tex.rgb, vec3(0.299, 0.587, 0.114));
		tex.rgb = vec3(g * 0.96, g * 0.93, g * 0.85);
	}
	return vec4(tex.rgb, 1.0);
}

void fragment() {
	if (blitter_mode == 2) {
		float idx = texture(TEXTURE, UV).r;
		if (ui_overlay_mode && idx == 0.0) {
			COLOR = vec4(0.0);
		} else {
			float u = (idx * 255.0 + 0.5) / 256.0;
			COLOR = vec4(texture(palette_tex, vec2(u, 0.5)).rgb, 1.0);
		}
	} else if (blitter_mode == 1) {
		vec4 raw = texture(TEXTURE, UV);
		vec3 rgb_col = raw.bgr;
		float idx = texture(anim_tex, UV).r;
		int tag = int(round(raw.a * 255.0));
		if (ui_overlay_mode && idx == 0.0 && tag == 0) {
			COLOR = vec4(0.0);
		} else if (ui_overlay_mode && idx == 0.0 && tag >= 1 && tag <= 6) {
			COLOR = sample_subvp(tag, UV);
		} else if (idx > 0.0) {
			float u = (idx * 255.0 + 0.5) / 256.0;
			vec3 pal_col = texture(palette_tex, vec2(u, 0.5)).rgb;
			COLOR = vec4(adj_brightness(pal_col, max3(rgb_col)), 1.0);
		} else if (ui_overlay_mode && tag >= 180 && tag <= 248) {
			COLOR = vec4(mix(sample_frosted_bg(SCREEN_UV, SCREEN_PIXEL_SIZE), rgb_col, raw.a), 1.0);
		} else if (ui_overlay_mode && tag >= 7 && tag < 180) {
			COLOR = vec4(rgb_col, raw.a);
		} else {
			COLOR = vec4(rgb_col, 1.0);
		}
	} else {
		vec4 raw = texture(TEXTURE, UV);
		vec3 rgb_col = raw.bgr;
		int tag = int(round(raw.a * 255.0));
		if (ui_overlay_mode && tag == 0) {
			COLOR = vec4(0.0);
		} else if (ui_overlay_mode && tag >= 1 && tag <= 6) {
			COLOR = sample_subvp(tag, UV);
		} else if (ui_overlay_mode && tag >= 180 && tag <= 248) {
			COLOR = vec4(mix(sample_frosted_bg(SCREEN_UV, SCREEN_PIXEL_SIZE), rgb_col, raw.a), 1.0);
		} else if (ui_overlay_mode && tag >= 7 && tag < 180) {
			COLOR = vec4(rgb_col, raw.a);
		} else {
			COLOR = vec4(rgb_col, 1.0);
		}
	}
}
