shader_type spatial;
render_mode cull_back, diffuse_burley, specular_schlick_ggx;

varying vec3 v_livery;

vec3 srgb_to_linear(vec3 c) {
	return pow(max(c, vec3(0.0)), vec3(2.2));
}

void vertex() {
	v_livery = INSTANCE_CUSTOM.rgb;
}

void fragment() {
	// COLOR.rgb = true part material color in sRGB (wheels, chassis, glass, trim, cargo)
	// COLOR.a   = company livery mask (0.0 = untouched realistic material, 1.0 = company livery)
	// v_livery  = company livery sRGB tint passed from INSTANCE_CUSTOM in vertex()
	vec3 mat_lin = srgb_to_linear(COLOR.rgb);
	vec3 liv_lin = srgb_to_linear(v_livery);

	float livery_mask = COLOR.a;
	vec3 albedo = mix(mat_lin, mat_lin * liv_lin, livery_mask);

	ALBEDO = albedo;

	// Emissive warm headlights / red taillights when brightness is high & non-livery
	bool is_headlight = (livery_mask < 0.05 && COLOR.r > 0.94 && COLOR.g > 0.80 && COLOR.b < 0.55);
	bool is_glass = (livery_mask < 0.05 && COLOR.b > COLOR.r * 1.25 && COLOR.b < 0.50);

	if (is_headlight) {
		EMISSION = albedo * 1.4;
		ROUGHNESS = 0.15;
		METALLIC = 0.1;
	} else if (is_glass) {
		ROUGHNESS = 0.10;
		METALLIC = 0.35;
		SPECULAR = 0.95;
	} else if (livery_mask > 0.5) {
		// Glossy painted coachwork
		ROUGHNESS = 0.28;
		METALLIC = 0.24;
		SPECULAR = 0.65;
	} else {
		// Tires, bogies, timber, cargo
		ROUGHNESS = 0.78;
		METALLIC = 0.12;
		SPECULAR = 0.40;
	}
}
