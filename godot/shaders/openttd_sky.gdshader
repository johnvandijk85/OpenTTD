shader_type sky;

uniform vec3 sky_top_color : source_color = vec3(0.11, 0.34, 0.78);
uniform vec3 sky_horizon_color : source_color = vec3(0.68, 0.83, 0.96);
uniform vec3 ground_horizon_color : source_color = vec3(0.66, 0.80, 0.94);
uniform vec3 ground_bottom_color : source_color = vec3(0.46, 0.62, 0.78);
uniform vec3 sun_color : source_color = vec3(1.0, 0.93, 0.78);
uniform vec3 sun_dir = vec3(-0.52, 0.56, 0.64);
uniform vec3 cloud_lit_color : source_color = vec3(1.0, 0.98, 0.94);
uniform vec3 cloud_shadow_color : source_color = vec3(0.56, 0.64, 0.78);
uniform float cloud_coverage : hint_range(0.0, 1.0) = 0.42;
uniform float use_detail_textures = 0.0;
uniform sampler2D surface_detail_tex : filter_linear_mipmap, repeat_enable;

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

float vnoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), f.x),
	           mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), f.x), f.y);
}

float fbm(vec2 p) {
	float v = 0.0;
	v += 0.55 * vnoise(p);
	v += 0.30 * vnoise(p * 2.13 + vec2(11.3, 27.1));
	v += 0.15 * vnoise(p * 4.41 + vec2(43.2, 7.9));
	return v;
}

float sample_cloud(vec2 uv) {
	if (use_detail_textures > 0.5) {
		return texture(surface_detail_tex, uv).a;
	}
	return fbm(uv * 8.0);
}

void sky() {
	vec3 d = normalize(EYEDIR);
	vec3 s = normalize(sun_dir);
	float up = d.y;

	// Atmospheric Rayleigh/Mie gradient (crisp postcard azure zenith -> soft luminous horizon)
	float zenith_t = pow(clamp(up, 0.0, 1.0), 0.44);
	vec3 col = mix(sky_horizon_color, sky_top_color, zenith_t);

	// Soft horizon haze & lower hemisphere (visible beyond distant map edge in iso views)
	if (up < 0.0) {
		float down_t = pow(clamp(-up, 0.0, 1.0), 0.42);
		col = mix(ground_horizon_color, ground_bottom_color, down_t);
	} else {
		// Horizon Mie scattering glow toward sun azimuth
		float sun_dot = max(dot(d, s), 0.0);
		float horiz_mie = pow(1.0 - clamp(up, 0.0, 1.0), 4.0) * pow(sun_dot, 3.0);
		col += sun_color * horiz_mie * 0.44;

		// Soft solar aureole & crisp sun disc
		col += sun_color * pow(sun_dot, 22.0) * 0.30;
		col += sun_color * smoothstep(0.9986, 0.9996, sun_dot) * 2.4;

		// Two-layer volumetric-style drifting sunlit cumulus & feathery high cirrus clouds
		if (up > 0.008) {
			float proj_h = max(up, 0.085);
			vec2 p_low = d.xz / proj_h;
			vec2 uv_low = p_low * 0.085 + vec2(-TIME * 0.0085, -TIME * 0.0052);
			vec2 uv_det = p_low * 0.19 + vec2(-TIME * 0.0110, -TIME * 0.0068);
			float c_base = sample_cloud(uv_low);
			float c_detail = sample_cloud(uv_det);
			float c_raw = c_base * 0.72 + c_detail * 0.28;
			// Calibrated to PeriodicFbm variance (~0.32..0.68) so puffy cumulus clouds reliably sculpt the horizon
			float thr = mix(0.56, 0.36, cloud_coverage);
			float dens = smoothstep(thr, thr + 0.15, c_raw);

			// Directional self-shadowing offset toward the sun
			vec2 sun_off = normalize(s.xz + vec2(1e-4, 0.0)) * 0.042;
			float c_lit_s = sample_cloud(uv_low + sun_off) * 0.72 + sample_cloud(uv_det + sun_off) * 0.28;
			float lit_amt = clamp(0.58 + (c_raw - c_lit_s) * 4.6, 0.0, 1.0);
			float silver = pow(sun_dot, 6.0) * (1.0 - dens * 0.45) * 0.42;
			vec3 c_col = mix(cloud_shadow_color, cloud_lit_color, lit_amt) + sun_color * silver;

			// Keep clouds clearly visible right above low-angle mountain ridges (pitch 10-16 deg!)
			float h_fade = smoothstep(0.008, 0.11, up);
			col = mix(col, c_col, dens * h_fade * 0.90);

			// Feathery high cirrus wisps
			vec2 uv_ci = p_low * vec2(0.055, 0.14) + vec2(-TIME * 0.0038, TIME * 0.0016);
			float ci = smoothstep(0.50, 0.68, sample_cloud(uv_ci));
			col = mix(col, mix(sky_horizon_color, cloud_lit_color, 0.84), ci * h_fade * 0.28);
		}
	}

	COLOR = col;
}
