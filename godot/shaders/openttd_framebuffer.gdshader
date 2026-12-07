shader_type canvas_item;

// 0 = 32bpp direct (BGRA8 uploaded as RGBA8 -> swizzle .bgr)
// 1 = 40bpp-anim (BGRA8 + R8 anim mask + 256x1 RGBA8 palette)
// 2 = 8bpp indexed (R8 + 256x1 RGBA8 palette)
uniform int blitter_mode = 1;
uniform sampler2D anim_tex : filter_nearest, repeat_disable;
uniform sampler2D palette_tex : filter_nearest, repeat_disable;

float max3(vec3 v) {
	return max(max(v.x, v.y), v.z);
}

vec3 adj_brightness(vec3 colour, float brightness) {
	vec3 adj = colour * (brightness > 0.0 ? brightness / 0.5 : 1.0);
	vec3 ob_vec = clamp(adj - 1.0, 0.0, 1.0);
	float ob = (ob_vec.r + ob_vec.g + ob_vec.b) / 2.0;
	return clamp(adj + ob * (1.0 - adj), 0.0, 1.0);
}

void fragment() {
	if (blitter_mode == 2) {
		float idx = texture(TEXTURE, UV).r;
		float u = (idx * 255.0 + 0.5) / 256.0;
		COLOR = vec4(texture(palette_tex, vec2(u, 0.5)).rgb, 1.0);
	} else if (blitter_mode == 1) {
		vec3 rgb_col = texture(TEXTURE, UV).bgr;
		float idx = texture(anim_tex, UV).r;
		if (idx > 0.0) {
			float u = (idx * 255.0 + 0.5) / 256.0;
			vec3 pal_col = texture(palette_tex, vec2(u, 0.5)).rgb;
			COLOR = vec4(adj_brightness(pal_col, max3(rgb_col)), 1.0);
		} else {
			COLOR = vec4(rgb_col, 1.0);
		}
	} else {
		COLOR = vec4(texture(TEXTURE, UV).bgr, 1.0);
	}
}
