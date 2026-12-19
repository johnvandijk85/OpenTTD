namespace {

void AddTramCamberedRoof(MeshData &m, float base_y, float width, float z_center, float length, float arch_h,
	const Color &col, float mat_id = 0.0f)
{
	constexpr int kSegs = 6;
	float z0 = z_center - length * 0.5f;
	float z1 = z_center + length * 0.5f;
	float hw = width * 0.5f;
	auto surf_pt = [&](int i, float z) -> Vector3 {
		float f = static_cast<float>(i) / static_cast<float>(kSegs);
		float x = -hw + width * f;
		float t = f * 2.0f - 1.0f;
		return Vector3(x, base_y + arch_h * std::max(0.0f, 1.0f - t * t), z);
	};
	auto surf_n = [&](int i) -> Vector3 {
		float f = static_cast<float>(i) / static_cast<float>(kSegs);
		float t = f * 2.0f - 1.0f;
		return Vector3(2.0f * arch_h * t / std::max(hw, 0.01f), 1.0f, 0.0f).normalized();
	};
	for (int i = 0; i < kSegs; i++) {
		Vector3 a0 = surf_pt(i, z0), a1 = surf_pt(i + 1, z0);
		Vector3 b0 = surf_pt(i, z1), b1 = surf_pt(i + 1, z1);
		Vector3 na = surf_n(i), nb = surf_n(i + 1);
		m.add_quad_smooth(a0, a1, b1, b0, na, nb, nb, na, (na + nb).normalized(), col,
			Vector2(static_cast<float>(i) * 0.05f, 0.0f), Vector2(static_cast<float>(i + 1) * 0.05f, 0.0f),
			Vector2(static_cast<float>(i + 1) * 0.05f, length), Vector2(static_cast<float>(i) * 0.05f, length), mat_id, 0.0f);
		m.add_tri_facing(Vector3(0.0f, base_y, z0), a1, a0, Vector3(0.0f, 0.0f, -1.0f), ShadeCol(col, 0.86f),
			Vector2(0, 0), Vector2(0.08f, 0), Vector2(0.04f, 0.04f), mat_id, 0.0f);
		m.add_tri_facing(Vector3(0.0f, base_y, z1), b0, b1, Vector3(0.0f, 0.0f, 1.0f), ShadeCol(col, 0.84f),
			Vector2(0, 0), Vector2(0.08f, 0), Vector2(0.04f, 0.04f), mat_id, 0.0f);
	}
}

void AddTramInsulatorBase(MeshData &m, float y_base, float z_center, float span_x, float span_z,
	const Color &steel, const Color &ceramic)
{
	Color collar(0.24f, 0.18f, 0.16f, 0.0f);
	for (float sx : {-1.0f, 1.0f}) {
		for (float sz : {-1.0f, 1.0f}) {
			m.add_prism_cone(Vector3(sx * span_x, y_base, z_center + sz * span_z), 0.0095f, 0.0090f, 0.004f, 5, collar, 3.0f);
			m.add_prism_cone(Vector3(sx * span_x, y_base + 0.004f, z_center + sz * span_z), 0.008f, 0.0055f, 0.009f, 5, ceramic, 0.0f);
		}
		m.add_box(Vector3(sx * span_x, y_base + 0.014f, z_center), Vector3(0.007f, 0.005f, span_z * 2.15f), steel, 1.0f);
	}
	m.add_box(Vector3(0.0f, y_base + 0.014f, z_center), Vector3(span_x * 2.1f, 0.005f, 0.022f), steel, 1.0f);
}

void AddTramCollectorBow(MeshData &m, float y_top, float z_center, const Color &steel, const Color &carbon)
{
	// Twin carbon contact strips + angled side arcing horns w/ copper-bronze wiper tips
	Color copper(0.76f, 0.44f, 0.22f, 0.0f);
	for (float dz : {-0.008f, 0.008f}) {
		m.add_box(Vector3(0.0f, y_top, z_center + dz), Vector3(0.116f, 0.005f, 0.006f), carbon, 3.0f);
	}
	m.add_box(Vector3(0.0f, y_top - 0.004f, z_center), Vector3(0.106f, 0.005f, 0.022f), steel, 1.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_beam(Vector3(sx * 0.056f, y_top - 0.002f, z_center), Vector3(sx * 0.074f, y_top - 0.018f, z_center), 0.006f, 0.005f, steel, 1.0f);
		m.add_box(Vector3(sx * 0.074f, y_top - 0.019f, z_center), Vector3(0.006f, 0.005f, 0.008f), copper, 1.0f);
	}
}

void AddTramDiamondPantograph(MeshData &m, float y_base, float z_center, float y_top,
	const Color &steel, const Color &carbon, const Color &ceramic)
{
	AddTramInsulatorBase(m, y_base, z_center, 0.032f, 0.044f, steel, ceramic);
	float y0 = y_base + 0.016f;
	float ym = (y0 + y_top - 0.006f) * 0.5f;
	float yh = y_top - 0.006f;
	for (float sx : {-0.020f, 0.020f}) {
		m.add_beam(Vector3(sx, y0, z_center - 0.038f), Vector3(sx, ym, z_center - 0.098f), 0.007f, 0.006f, steel, 1.0f);
		m.add_beam(Vector3(sx, y0, z_center + 0.038f), Vector3(sx, ym, z_center + 0.098f), 0.007f, 0.006f, steel, 1.0f);
		m.add_beam(Vector3(sx, ym, z_center - 0.098f), Vector3(sx, yh, z_center), 0.007f, 0.006f, steel, 1.0f);
		m.add_beam(Vector3(sx, ym, z_center + 0.098f), Vector3(sx, yh, z_center), 0.007f, 0.006f, steel, 1.0f);
	}
	// Cross-tie struts at elbows
	m.add_box(Vector3(0.0f, ym, z_center - 0.098f), Vector3(0.046f, 0.006f, 0.006f), steel, 1.0f);
	m.add_box(Vector3(0.0f, ym, z_center + 0.098f), Vector3(0.046f, 0.006f, 0.006f), steel, 1.0f);
	AddTramCollectorBow(m, y_top, z_center, steel, carbon);
}

void AddTramSingleArmPantograph(MeshData &m, float y_base, float z_base, float z_knee, float z_head, float y_top,
	const Color &steel, const Color &carbon, const Color &ceramic)
{
	AddTramInsulatorBase(m, y_base, z_base, 0.028f, 0.030f, steel, ceramic);
	float y0 = y_base + 0.016f;
	float ym = (y0 + y_top - 0.006f) * 0.52f;
	float yh = y_top - 0.006f;
	// Lower main boom + parallel control rod
	m.add_beam(Vector3(0.0f, y0, z_base), Vector3(0.0f, ym, z_knee), 0.014f, 0.008f, steel, 1.0f);
	m.add_beam(Vector3(0.014f, y0 + 0.006f, z_base), Vector3(0.014f, ym, z_knee), 0.005f, 0.005f, steel, 1.0f);
	// Elbow hinge pin
	m.add_cylinder_h(Vector3(-0.018f, ym, z_knee), Vector3(0.018f, ym, z_knee), 0.007f, 12, carbon, 3.0f);
	// Upper V-braced twin arms up to collector head
	for (float sx : {-0.026f, 0.026f}) {
		m.add_beam(Vector3(sx * 0.45f, ym, z_knee), Vector3(sx, yh, z_head), 0.007f, 0.006f, steel, 1.0f);
	}
	AddTramCollectorBow(m, y_top, z_head, steel, carbon);
}

// Recessed passenger window w/ warm subtle interior backlight strip & dark seatback/pole silhouettes
void AddTramPassengerWindow(MeshData &m, float body_half_w, float y_center, float z_center,
	float win_h, float win_w, const Color &frame_col, const Color &glass_col, const Color &warm_lit, const Color &pole_col)
{
	m.add_box(Vector3(0.0f, y_center, z_center), Vector3(body_half_w * 2.0f + 0.005f, win_h + 0.006f, win_w + 0.006f), frame_col, 3.0f);
	m.add_box(Vector3(0.0f, y_center, z_center), Vector3(body_half_w * 2.0f + 0.008f, win_h, win_w), glass_col, 2.0f);
	// Warm dim interior ceiling/seatband glow visible through opaque windows
	m.add_box(Vector3(0.0f, y_center - win_h * 0.22f, z_center), Vector3(body_half_w * 2.0f + 0.010f, win_h * 0.30f, win_w - 0.006f), warm_lit, 5.0f);
	// Subtle vertical grab-pole / seat silhouette crossing window bay
	m.add_box(Vector3(0.0f, y_center, z_center), Vector3(body_half_w * 2.0f + 0.011f, win_h, 0.005f), pole_col, 3.0f);
}

void AddTramWrapWindshield(MeshData &m, float width, float y_center, float z_end, float z_out_sign,
	float win_h, const Color &frame_col, const Color &glass_col, bool with_wiper = true)
{
	float wz = z_end + z_out_sign * 0.006f;
	m.add_box(Vector3(0.0f, y_center, wz), Vector3(width + 0.006f, win_h + 0.008f, 0.014f), frame_col, 3.0f);
	m.add_box(Vector3(0.0f, y_center, wz + z_out_sign * 0.004f), Vector3(width, win_h, 0.010f), glass_col, 2.0f);
	// Thin vertical mullions framing 3-piece wraparound panes
	for (float mx : {-width * 0.22f, width * 0.22f}) {
		m.add_box(Vector3(mx, y_center, wz + z_out_sign * 0.009f), Vector3(0.005f, win_h + 0.002f, 0.004f), frame_col, 3.0f);
	}
	if (with_wiper) {
		m.add_beam(Vector3(-0.022f, y_center - win_h * 0.42f, wz + z_out_sign * 0.010f),
			Vector3(0.014f, y_center + win_h * 0.14f, wz + z_out_sign * 0.010f), 0.004f, 0.004f, frame_col, 3.0f);
	}
}

void AddTramDestinationBox(MeshData &m, float z_end, float z_out_sign, float y_center,
	float width, float height, const Color &iron, const Color &glow_col)
{
	float dz = z_end + z_out_sign * 0.008f;
	float num_w = width * 0.24f;
	float text_w = width * 0.68f;
	m.add_box(Vector3(0.0f, y_center, dz), Vector3(width + 0.012f, height + 0.008f, 0.016f), ShadeCol(iron, 0.72f), 3.0f);
	// Split route-number badge chip + crisp dark-separated amber destination bar
	m.add_box(Vector3(-width * 0.36f, y_center, dz + z_out_sign * 0.006f), Vector3(num_w, height, 0.008f), Color(0.86f, 0.90f, 0.94f, 0.0f), 5.0f);
	m.add_box(Vector3( width * 0.14f, y_center, dz + z_out_sign * 0.006f), Vector3(text_w, height * 0.86f, 0.008f), glow_col, 5.0f);
}

void AddTramDoorPair(MeshData &m, float body_half_w, float y_bot, float door_h, float z_center, float door_w,
	const Color &door_col, const Color &iron, const Color &glass, const Color &step_col)
{
	float cy = y_bot + door_h * 0.5f;
	m.add_box(Vector3(0.0f, cy, z_center), Vector3(body_half_w * 2.0f + 0.006f, door_h, door_w), door_col, 0.0f);
	m.add_box(Vector3(0.0f, cy, z_center), Vector3(body_half_w * 2.0f + 0.009f, door_h - 0.004f, 0.005f), iron, 3.0f);
	for (float dz : {-door_w * 0.23f, door_w * 0.23f}) {
		m.add_box(Vector3(0.0f, y_bot + door_h * 0.66f, z_center + dz), Vector3(body_half_w * 2.0f + 0.009f, door_h * 0.36f, door_w * 0.28f), glass, 2.0f);
	}
	// Highlighted low-entry threshold step edge
	m.add_box(Vector3(0.0f, y_bot + 0.006f, z_center), Vector3(body_half_w * 2.0f + 0.010f, 0.008f, door_w + 0.004f), step_col, 1.0f);
}

void AddTramAccordionBellows(MeshData &m, float z_center, float width, float y_bot, float y_top, float total_len,
	const Color &rubber, const Color &iron)
{
	float h = y_top - y_bot;
	float cy = (y_bot + y_top) * 0.5f;
	// Inner dark valley core
	m.add_box(Vector3(0.0f, cy, z_center), Vector3(width - 0.014f, h - 0.008f, total_len), ShadeCol(rubber, 0.62f), 3.0f);
	// 5 crisp accordion rubber folds
	constexpr int kPleats = 5;
	for (int i = 0; i < kPleats; i++) {
		float f = static_cast<float>(i) / static_cast<float>(kPleats - 1) - 0.5f;
		float pz = z_center + f * (total_len - 0.012f);
		Color pc = (i == 2) ? iron : rubber;
		m.add_box(Vector3(0.0f, cy, pz), Vector3(width, h, 0.008f), pc, 3.0f);
	}
	// Top roof shroud cap over bellows
	m.add_box(Vector3(0.0f, y_top + 0.005f, z_center), Vector3(width - 0.010f, 0.010f, total_len + 0.010f), iron, 3.0f);
}

void AddTramBogieSkirt(MeshData &m, float body_half_w, float z_center, float len, float y_center, float height, const Color &col, const Color &trim_col)
{
	// Keep skirt outer shell cleanly outside wheel outer faces (x = ±0.090) w/ brushed trim + grime seam
	float sx_abs = std::max(body_half_w - 0.001f, 0.095f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * sx_abs, y_center, z_center), Vector3(0.008f, height, len), col, 0.0f);
		m.add_box(Vector3(sx * (sx_abs + 0.0025f), y_center + height * 0.36f, z_center), Vector3(0.003f, 0.005f, len + 0.002f), trim_col, 1.0f);
		m.add_box(Vector3(sx * (sx_abs + 0.003f), y_center - height * 0.42f, z_center), Vector3(0.004f, 0.006f, len + 0.002f), trim_col, 1.0f);
	}
}

} // namespace

inline void BuildTramMeshes(std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DTramKind::Count)> &trams)
{
	const Color iron(0.14f, 0.14f, 0.17f, 0.0f);
	const Color dark_iron(0.09f, 0.09f, 0.11f, 0.0f);
	const Color rubber(0.10f, 0.10f, 0.12f, 0.0f);
	const Color steel(0.70f, 0.72f, 0.77f, 0.0f);
	const Color chrome(0.84f, 0.86f, 0.90f, 0.0f);
	const Color brass(0.84f, 0.68f, 0.28f, 0.0f);
	const Color ceramic(0.90f, 0.86f, 0.78f, 0.0f);
	const Color glass(0.11f, 0.21f, 0.34f, 0.0f);
	const Color cream(0.90f, 0.85f, 0.72f, 0.0f);
	const Color silver_white(0.86f, 0.88f, 0.91f, 0.0f);
	const Color warm_light(1.0f, 0.92f, 0.62f, 0.0f);
	const Color warm_interior(0.46f, 0.36f, 0.19f, 0.0f);
	const Color headsign_amber(0.92f, 0.64f, 0.16f, 0.0f);
	const Color tail_light(0.98f, 0.18f, 0.14f, 0.0f);

	// 0. HeritageStreetcar: vintage teak-and-cream clerestory streetcar w/ diamond pantograph
	{
		MeshData m;
		const Color teak(0.46f, 0.28f, 0.16f, 0.0f);
		m.add_box(Vector3(0, 0.048f, 0), Vector3(0.168f, 0.036f, 0.436f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.138f), 0.170f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.138f), 0.170f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		// Bogie sideframes + axle boxes
		for (float sx : {-1.0f, 1.0f}) {
			m.add_box(Vector3(sx * 0.088f, 0.042f, 0.0f), Vector3(0.010f, 0.022f, 0.310f), dark_iron, 3.0f);
		}
		// Front & rear vintage lifeguard cowcatcher fender trays
		for (float sz : {-1.0f, 1.0f}) {
			m.add_box(Vector3(0.0f, 0.032f, sz * 0.224f), Vector3(0.172f, 0.012f, 0.022f), iron, 3.0f);
		}
		// Livery lower body + gold pinstripe + teak belt + cream upper window band
		m.add_box(Vector3(0, 0.114f, 0), Vector3(0.186f, 0.098f, 0.428f), LiveryColor(0.96f), 0.0f);
		m.add_box(Vector3(0, 0.156f, 0), Vector3(0.192f, 0.008f, 0.432f), brass, 1.0f);
		m.add_box(Vector3(0, 0.194f, 0), Vector3(0.184f, 0.070f, 0.412f), cream, 0.0f);
		// Entry bi-fold teak doors near ends + brass corner grab stanchions
		for (float dz : {-0.178f, 0.178f}) {
			AddTramDoorPair(m, 0.093f, 0.068f, 0.154f, dz, 0.046f, teak, iron, glass, brass);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.096f, 0.128f, dz + (dz < 0 ? -0.026f : 0.026f)), Vector3(0.005f, 0.092f, 0.005f), brass, 1.0f);
			}
		}
		// 3 main side windows w/ teak frames, warm lit interior strip & dark seat/pole silhouettes
		for (int w = 0; w < 3; w++) {
			float wz = -0.096f + static_cast<float>(w) * 0.096f;
			AddTramPassengerWindow(m, 0.092f, 0.194f, wz, 0.046f, 0.066f, teak, glass, warm_interior, iron);
		}
		// Multi-frame 3-piece wraparound end windshields + illuminated rollsigns
		AddTramWrapWindshield(m, 0.152f, 0.194f, -0.206f, -1.0f, 0.048f, teak, glass, true);
		AddTramWrapWindshield(m, 0.152f, 0.194f,  0.206f,  1.0f, 0.048f, teak, glass, false);
		AddTramDestinationBox(m, -0.206f, -1.0f, 0.232f, 0.096f, 0.016f, teak, headsign_amber);
		AddTramDestinationBox(m,  0.206f,  1.0f, 0.232f, 0.096f, 0.016f, teak, headsign_amber);
		// Beveled clerestory roof + raised monitor deck w/ amber clerestory side vents
		AddTramCamberedRoof(m, 0.229f, 0.192f, 0.0f, 0.432f, 0.022f, teak, 4.0f);
		m.add_box(Vector3(0, 0.260f, 0), Vector3(0.106f, 0.024f, 0.304f), teak, 4.0f);
		m.add_box(Vector3(0, 0.260f, 0), Vector3(0.110f, 0.011f, 0.268f), warm_interior, 5.0f);
		AddTramCamberedRoof(m, 0.272f, 0.112f, 0.0f, 0.312f, 0.010f, MatColor(0.36f, 0.22f, 0.13f), 4.0f);
		// Detailed diamond pantograph on porcelain insulators (top y = 0.406)
		AddTramDiamondPantograph(m, 0.281f, 0.0f, 0.406f, steel, dark_iron, ceramic);
		// Prominent brass headlamp + corner marker lamps + red rear marker
		m.add_box(Vector3(0, 0.110f, -0.220f), Vector3(0.044f, 0.044f, 0.016f), brass, 1.0f);
		m.add_box(Vector3(0, 0.110f, -0.226f), Vector3(0.032f, 0.032f, 0.012f), warm_light, 5.0f);
		m.add_box(Vector3(-0.068f, 0.110f, -0.218f), Vector3(0.014f, 0.014f, 0.010f), warm_light, 5.0f);
		m.add_box(Vector3( 0.068f, 0.110f, -0.218f), Vector3(0.014f, 0.014f, 0.010f), warm_light, 5.0f);
		m.add_box(Vector3(0, 0.110f,  0.220f), Vector3(0.030f, 0.024f, 0.014f), tail_light, 5.0f);
		trams[static_cast<size_t>(Godot3DTramKind::HeritageStreetcar)] = m.build_mesh();
	}

	// 1. StreamlinerPCC: mid-century aerodynamic streetcar w/ standee windows, skirts & resistor pods
	{
		MeshData m;
		m.add_box(Vector3(0, 0.046f, 0), Vector3(0.178f, 0.038f, 0.476f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.158f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.158f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		// Mid-century streamlined body + tapered nose bevels + bogie side skirts
		m.add_box(Vector3(0, 0.114f, 0), Vector3(0.194f, 0.100f, 0.464f), LiveryColor(0.95f), 0.0f);
		for (float sz : {-1.0f, 1.0f}) {
			m.add_box(Vector3(0, 0.112f, sz * 0.238f), Vector3(0.172f, 0.096f, 0.016f), LiveryColor(0.92f), 0.0f);
			m.add_box(Vector3(0, 0.190f, sz * 0.228f), Vector3(0.168f, 0.066f, 0.016f), cream, 0.0f);
			m.add_box(Vector3(0, 0.060f, sz * 0.249f), Vector3(0.188f, 0.018f, 0.016f), chrome, 1.0f);
			// Bumper guards
			for (float bx : {-0.056f, 0.056f}) {
				m.add_box(Vector3(bx, 0.060f, sz * 0.258f), Vector3(0.014f, 0.026f, 0.008f), chrome, 1.0f);
			}
		}
		AddTramBogieSkirt(m, 0.097f, 0.0f, 0.440f, 0.064f, 0.028f, LiveryColor(0.88f), chrome);
		// Chrome beltline pinstripe + cream upper greenhouse
		m.add_box(Vector3(0, 0.158f, 0), Vector3(0.198f, 0.008f, 0.466f), chrome, 1.0f);
		m.add_box(Vector3(0, 0.192f, 0), Vector3(0.190f, 0.066f, 0.452f), cream, 0.0f);
		// Bi-fold chrome-trimmed doors + 4 side windows + signature PCC standee pillbox windows
		AddTramDoorPair(m, 0.097f, 0.068f, 0.148f, -0.186f, 0.048f, cream, iron, glass, chrome);
		for (int w = 0; w < 4; w++) {
			float wz = -0.108f + static_cast<float>(w) * 0.088f;
			AddTramPassengerWindow(m, 0.095f, 0.188f, wz, 0.036f, 0.064f, iron, glass, warm_interior, iron);
			// Standee upper oval-hint pillbox window
			m.add_box(Vector3(0, 0.214f, wz), Vector3(0.194f, 0.011f, 0.044f), glass, 2.0f);
		}
		// Wraparound sloped front & rear windshields + illuminated destination brow box
		AddTramWrapWindshield(m, 0.154f, 0.188f, -0.232f, -1.0f, 0.048f, iron, glass, true);
		AddTramWrapWindshield(m, 0.154f, 0.188f,  0.232f,  1.0f, 0.048f, iron, glass, false);
		AddTramDestinationBox(m, -0.228f, -1.0f, 0.224f, 0.098f, 0.015f, iron, headsign_amber);
		// Cambered aerodynamic roof + ribbed resistor pod cooling shroud
		AddTramCamberedRoof(m, 0.225f, 0.188f, 0.0f, 0.448f, 0.026f, cream, 0.0f);
		m.add_box(Vector3(0, 0.256f, 0.068f), Vector3(0.098f, 0.020f, 0.168f), MatColor(0.62f, 0.64f, 0.68f), 1.0f);
		for (int l = 0; l < 4; l++) {
			m.add_box(Vector3(0, 0.268f, 0.008f + static_cast<float>(l) * 0.040f), Vector3(0.082f, 0.005f, 0.014f), iron, 3.0f);
		}
		// Single-arm pantograph on insulators (top y = 0.406) + roof cable conduit / arrestor box
		m.add_box(Vector3(0.0f, 0.254f, -0.008f), Vector3(0.068f, 0.012f, 0.022f), iron, 3.0f);
		m.add_box(Vector3(0.036f, 0.251f, 0.068f), Vector3(0.006f, 0.006f, 0.160f), dark_iron, 3.0f);
		AddTramSingleArmPantograph(m, 0.249f, -0.055f, -0.130f, -0.050f, 0.406f, steel, dark_iron, ceramic);
		// Dual chrome-ringed headlamps + nose emblem + taillights
		m.add_box(Vector3(0, 0.126f, -0.248f), Vector3(0.042f, 0.008f, 0.006f), chrome, 1.0f);
		for (float sx : {-0.056f, 0.056f}) {
			m.add_box(Vector3(sx, 0.104f, -0.246f), Vector3(0.028f, 0.024f, 0.012f), chrome, 1.0f);
			m.add_box(Vector3(sx, 0.104f, -0.250f), Vector3(0.022f, 0.018f, 0.008f), warm_light, 5.0f);
			m.add_box(Vector3(sx, 0.104f,  0.246f), Vector3(0.024f, 0.020f, 0.012f), tail_light, 5.0f);
		}
		trams[static_cast<size_t>(Godot3DTramKind::StreamlinerPCC)] = m.build_mesh();
	}

	// 2. ArticulatedMetro: 2-section European articulated tram w/ pleated bellows & HVAC pods
	{
		MeshData m;
		m.add_box(Vector3(0, 0.044f, 0), Vector3(0.178f, 0.036f, 0.576f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.210f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.000f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.210f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);

		// Front & rear carbody sections w/ crisp cantrail bevels, skirts, doors & lit windows
		for (float cz : {-0.155f, 0.155f}) {
			m.add_box(Vector3(0, 0.118f, cz), Vector3(0.194f, 0.104f, 0.264f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0, 0.162f, cz), Vector3(0.198f, 0.008f, 0.266f), silver_white, 0.0f);
			m.add_box(Vector3(0, 0.196f, cz), Vector3(0.192f, 0.066f, 0.262f), silver_white, 0.0f);
			AddTramBogieSkirt(m, 0.097f, cz, 0.252f, 0.064f, 0.028f, LiveryColor(0.84f), steel);
			// Double sliding passenger door in center of each car section
			AddTramDoorPair(m, 0.097f, 0.072f, 0.150f, cz, 0.062f, silver_white, iron, glass, MatColor(0.96f, 0.78f, 0.18f));
			// Flanking warm-lit passenger windows
			for (float wz : {-0.082f, 0.082f}) {
				AddTramPassengerWindow(m, 0.096f, 0.196f, cz + wz, 0.048f, 0.064f, iron, glass, warm_interior, iron);
			}
			// Cambered roof shroud + HVAC pod
			m.add_box(Vector3(0, 0.232f, cz), Vector3(0.188f, 0.010f, 0.262f), LiveryColor(0.88f), 0.0f);
			AddTramCamberedRoof(m, 0.237f, 0.182f, cz, 0.256f, 0.014f, MatColor(0.80f, 0.82f, 0.86f), 1.0f);
		}
		// Rear roof HVAC unit
		m.add_box(Vector3(0, 0.256f, 0.155f), Vector3(0.118f, 0.018f, 0.140f), silver_white, 1.0f);
		m.add_box(Vector3(0, 0.266f, 0.155f), Vector3(0.082f, 0.005f, 0.098f), iron, 3.0f);
		// Multi-pleat corrugated accordion bellows between sections
		AddTramAccordionBellows(m, 0.0f, 0.184f, 0.066f, 0.232f, 0.056f, rubber, iron);
		// Sculpted cab windshields + illuminated destination headsigns + side mirrors + bumpers
		AddTramWrapWindshield(m, 0.168f, 0.186f, -0.285f, -1.0f, 0.064f, iron, glass, true);
		AddTramWrapWindshield(m, 0.168f, 0.186f,  0.285f,  1.0f, 0.064f, iron, glass, false);
		AddTramDestinationBox(m, -0.282f, -1.0f, 0.228f, 0.126f, 0.018f, iron, headsign_amber);
		AddTramDestinationBox(m,  0.282f,  1.0f, 0.228f, 0.126f, 0.018f, iron, headsign_amber);
		for (float sx : {-1.0f, 1.0f}) {
			m.add_box(Vector3(sx * 0.104f, 0.184f, -0.278f), Vector3(0.012f, 0.028f, 0.010f), iron, 3.0f);
		}
		m.add_box(Vector3(0, 0.062f, -0.294f), Vector3(0.188f, 0.020f, 0.018f), dark_iron, 3.0f);
		m.add_box(Vector3(0, 0.072f, -0.295f), Vector3(0.190f, 0.005f, 0.019f), steel, 1.0f);
		m.add_box(Vector3(0, 0.062f,  0.294f), Vector3(0.188f, 0.020f, 0.018f), dark_iron, 3.0f);
		m.add_box(Vector3(0, 0.072f,  0.295f), Vector3(0.190f, 0.005f, 0.019f), steel, 1.0f);
		// Modern Z-arm pantograph over front car + HV roof cable conduit (top y = 0.406)
		m.add_box(Vector3(0.034f, 0.251f, 0.030f), Vector3(0.006f, 0.006f, 0.240f), dark_iron, 3.0f);
		m.add_box(Vector3(-0.042f, 0.255f, -0.156f), Vector3(0.034f, 0.012f, 0.036f), iron, 3.0f);
		AddTramSingleArmPantograph(m, 0.249f, -0.100f, -0.188f, -0.100f, 0.406f, steel, dark_iron, ceramic);
		// Headlights + corner amber turn lamps + red rear markers
		for (float sx : {-0.062f, 0.062f}) {
			m.add_box(Vector3(sx, 0.095f, -0.292f), Vector3(0.028f, 0.022f, 0.014f), warm_light, 5.0f);
			m.add_box(Vector3(sx, 0.095f,  0.292f), Vector3(0.026f, 0.020f, 0.014f), tail_light, 5.0f);
		}
		trams[static_cast<size_t>(Godot3DTramKind::ArticulatedMetro)] = m.build_mesh();
	}

	// 3. ModernLowFloor: sleek Eurotram LRV w/ continuous flush window ribbon, tapered noses & HVAC fairings
	{
		MeshData m;
		m.add_box(Vector3(0, 0.038f, 0), Vector3(0.190f, 0.030f, 0.594f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.032f, -0.220f), 0.180f, 0.032f, 0.020f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.032f,  0.000f), 0.180f, 0.032f, 0.020f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.032f,  0.220f), 0.180f, 0.032f, 0.020f, iron, steel, 1.0f, 1.0f);
		// Sleek low-floor skirt + bold livery swoosh band + lower trim
		m.add_box(Vector3(0, 0.090f, 0), Vector3(0.198f, 0.072f, 0.588f), silver_white, 0.0f);
		m.add_box(Vector3(0, 0.120f, 0), Vector3(0.201f, 0.024f, 0.592f), LiveryColor(0.95f), 0.0f);
		AddTramBogieSkirt(m, 0.099f, 0.0f, 0.576f, 0.056f, 0.024f, silver_white, steel);
		// Continuous smoked-glass window ribbon + subtle warm interior strip + dark structural pillars
		m.add_box(Vector3(0, 0.180f, 0), Vector3(0.196f, 0.092f, 0.580f), glass, 2.0f);
		m.add_box(Vector3(0, 0.158f, 0), Vector3(0.199f, 0.024f, 0.556f), warm_interior, 5.0f);
		for (int p = -2; p <= 2; p++) {
			float pz = static_cast<float>(p) * 0.114f;
			m.add_box(Vector3(0, 0.180f, pz), Vector3(0.200f, 0.094f, 0.014f), dark_iron, 3.0f);
		}
		// Double flush plug-door seams & bright threshold strips
		for (float dz : {-0.172f, 0.172f}) {
			m.add_box(Vector3(0, 0.130f, dz), Vector3(0.202f, 0.150f, 0.006f), dark_iron, 3.0f);
			m.add_box(Vector3(0, 0.060f, dz), Vector3(0.203f, 0.008f, 0.066f), MatColor(0.96f, 0.78f, 0.18f), 1.0f);
		}
		// Tapered aerodynamic nose & tail shrouds + panoramic windshields + LED headsign
		for (float sz : {-1.0f, 1.0f}) {
			m.add_box(Vector3(0, 0.090f, sz * 0.300f), Vector3(0.184f, 0.070f, 0.018f), dark_iron, 3.0f);
			m.add_box(Vector3(0, 0.156f, sz * 0.296f), Vector3(0.176f, 0.104f, 0.022f), glass, 2.0f);
			m.add_beam(Vector3(-0.024f, 0.110f, sz * 0.309f), Vector3(0.016f, 0.168f, sz * 0.309f), 0.004f, 0.004f, dark_iron, 3.0f);
			AddTramDestinationBox(m, sz * 0.292f, sz, 0.214f, 0.118f, 0.016f, dark_iron, headsign_amber);
		}
		// Sculpted roof shroud + twin aerodynamic HVAC pods + resistor bank
		m.add_box(Vector3(0, 0.232f, 0), Vector3(0.188f, 0.016f, 0.580f), LiveryColor(0.90f), 0.0f);
		AddTramCamberedRoof(m, 0.240f, 0.178f, 0.0f, 0.568f, 0.012f, silver_white, 0.0f);
		for (float hz : {-0.150f, 0.150f}) {
			m.add_box(Vector3(0, 0.256f, hz), Vector3(0.132f, 0.020f, 0.158f), silver_white, 1.0f);
			m.add_box(Vector3(0, 0.267f, hz), Vector3(0.088f, 0.005f, 0.112f), iron, 3.0f);
		}
		// Full-width LED light bars + corner DRL accents
		m.add_box(Vector3(0, 0.088f, -0.310f), Vector3(0.154f, 0.014f, 0.010f), warm_light, 5.0f);
		m.add_box(Vector3(0, 0.088f,  0.310f), Vector3(0.154f, 0.014f, 0.010f), tail_light, 5.0f);
		// Center sleek Z-arm pantograph on porcelain insulators + HV conduit (top y = 0.408)
		m.add_box(Vector3(0.0f, 0.253f, -0.028f), Vector3(0.068f, 0.010f, 0.028f), iron, 3.0f);
		m.add_box(Vector3(0.038f, 0.252f, 0.0f), Vector3(0.006f, 0.006f, 0.300f), dark_iron, 3.0f);
		AddTramSingleArmPantograph(m, 0.250f, 0.040f, -0.045f, 0.040f, 0.408f, steel, dark_iron, ceramic);
		trams[static_cast<size_t>(Godot3DTramKind::ModernLowFloor)] = m.build_mesh();
	}

	// 4. CargoTram: twin-cab urban freight tram w/ corrugated cargo container bay & amber beacons
	{
		MeshData m;
		const Color container_col(0.32f, 0.44f, 0.56f, 0.0f);
		const Color container_frame(0.24f, 0.30f, 0.38f, 0.0f);
		const Color hazard_yellow(0.94f, 0.78f, 0.14f, 0.0f);
		const Color amber_beacon(0.98f, 0.66f, 0.12f, 0.0f);

		m.add_box(Vector3(0, 0.044f, 0), Vector3(0.184f, 0.040f, 0.556f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.200f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.200f), 0.180f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		AddTramBogieSkirt(m, 0.092f, -0.200f, 0.130f, 0.060f, 0.024f, LiveryColor(0.86f), hazard_yellow);
		AddTramBogieSkirt(m, 0.092f,  0.200f, 0.130f, 0.060f, 0.024f, LiveryColor(0.86f), hazard_yellow);

		// Front & rear driver cabs w/ windshields, route headsign, mirrors & amber strobe beacons
		for (float cz : {-0.215f, 0.215f}) {
			float s = (cz < 0.0f) ? -1.0f : 1.0f;
			m.add_box(Vector3(0, 0.120f, cz), Vector3(0.192f, 0.106f, 0.124f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0, 0.196f, cz), Vector3(0.186f, 0.056f, 0.118f), glass, 2.0f);
			m.add_box(Vector3(0, 0.232f, cz), Vector3(0.178f, 0.018f, 0.116f), silver_white, 1.0f);
			AddTramWrapWindshield(m, 0.164f, 0.196f, cz + s * 0.058f, s, 0.048f, iron, glass, s < 0.0f);
			AddTramDestinationBox(m, cz + s * 0.056f, s, 0.228f, 0.094f, 0.014f, iron, headsign_amber);
			// Dual corner amber beacons seated cleanly clear of front-cab pantograph base
			for (float bx : {-0.056f, 0.056f}) {
				m.add_box(Vector3(bx, 0.248f, cz + s * 0.042f), Vector3(0.018f, 0.014f, 0.018f), amber_beacon, 5.0f);
			}
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.102f, 0.188f, cz + s * 0.044f), Vector3(0.012f, 0.024f, 0.010f), iron, 3.0f);
			}
		}

		// Central corrugated steel cargo container bay w/ corner castings, locking bars & manifest plate
		m.add_box(Vector3(0, 0.146f, 0), Vector3(0.190f, 0.162f, 0.300f), container_col, 4.0f);
		m.add_box(Vector3(0, 0.232f, 0), Vector3(0.192f, 0.018f, 0.302f), MatColor(0.56f, 0.58f, 0.62f), 1.0f);
		for (float sz : {-0.146f, 0.146f}) {
			m.add_box(Vector3(0, 0.146f, sz), Vector3(0.196f, 0.166f, 0.012f), container_frame, 1.0f);
			m.add_box(Vector3(0, 0.234f, sz), Vector3(0.196f, 0.018f, 0.016f), steel, 1.0f); // corner castings
		}
		m.add_box(Vector3(0, 0.146f, 0), Vector3(0.196f, 0.024f, 0.288f), LiveryColor(0.92f), 0.0f);
		for (float sx : {-1.0f, 1.0f}) {
			m.add_box(Vector3(sx * 0.097f, 0.146f, -0.020f), Vector3(0.004f, 0.138f, 0.005f), steel, 1.0f);
			m.add_box(Vector3(sx * 0.097f, 0.146f,  0.020f), Vector3(0.004f, 0.138f, 0.005f), steel, 1.0f);
			m.add_box(Vector3(sx * 0.098f, 0.192f, sx * 0.088f), Vector3(0.004f, 0.024f, 0.042f), MatColor(0.95f, 0.93f, 0.86f), 0.0f);
		}

		// Hazard bumpers + headlights + taillights
		m.add_box(Vector3(0, 0.068f, -0.282f), Vector3(0.190f, 0.022f, 0.016f), hazard_yellow, 0.0f);
		m.add_box(Vector3(0, 0.068f,  0.282f), Vector3(0.190f, 0.022f, 0.016f), hazard_yellow, 0.0f);
		for (float sx : {-0.060f, 0.060f}) {
			m.add_box(Vector3(sx, 0.102f, -0.282f), Vector3(0.028f, 0.022f, 0.014f), warm_light, 5.0f);
			m.add_box(Vector3(sx, 0.102f,  0.282f), Vector3(0.026f, 0.020f, 0.014f), tail_light, 5.0f);
		}
		// Front-cab single-arm pantograph on insulators (top y = 0.406)
		AddTramSingleArmPantograph(m, 0.241f, -0.184f, -0.248f, -0.184f, 0.406f, steel, dark_iron, ceramic);
		trams[static_cast<size_t>(Godot3DTramKind::CargoTram)] = m.build_mesh();
	}
}
