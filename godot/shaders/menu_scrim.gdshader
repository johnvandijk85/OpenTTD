shader_type canvas_item;

void fragment() {
	// Smooth left-hand editorial scrim so the menu stays razor-readable while keeping
	// the live 3D world open and bright across the right half of the viewport.
	float left_fade = 1.0 - smoothstep(0.06, 0.54, UV.x);
	float vert_soft = mix(0.92, 1.0, sin(UV.y * 3.14159));

	// Very subtle bottom-right scrim under the version pill
	vec2 br = vec2(1.0 - UV.x, 1.0 - UV.y);
	float br_vignette = (1.0 - smoothstep(0.0, 0.36, length(br * vec2(0.85, 1.6)))) * 0.34;

	float alpha = clamp(left_fade * 0.70 * vert_soft + br_vignette, 0.0, 0.78);
	vec3 tint = vec3(0.032, 0.048, 0.082);
	COLOR = vec4(tint, alpha);
}
