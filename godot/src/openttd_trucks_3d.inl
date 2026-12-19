// Detailed 3D Procedural Road Truck Meshes for OpenTTD Godot Port
// Included by godot/src/openttd_world_3d.cpp inside the anonymous namespace after MeshData and AddBulkHeapMound.

namespace {

void AddTruckTankerWaistStripe(MeshData &m, float cy, float cyl_r, float bed_zc, float cyl_len, const Color &col, float mat_id = 0.0f)
{
	float r = cyl_r + 0.0024f;
	float z0 = bed_zc - cyl_len * 0.45f;
	float z1 = bed_zc + cyl_len * 0.45f;
	constexpr float kHalfArc = 0.24f;
	constexpr int kSteps = 3;
	for (float side : {-1.0f, 1.0f}) {
		for (int i = 0; i < kSteps; i++) {
			float a0 = -kHalfArc + (2.0f * kHalfArc * static_cast<float>(i)) / static_cast<float>(kSteps);
			float a1 = -kHalfArc + (2.0f * kHalfArc * static_cast<float>(i + 1)) / static_cast<float>(kSteps);
			Vector3 n0(side * std::cos(a0), std::sin(a0), 0.0f);
			Vector3 n1(side * std::cos(a1), std::sin(a1), 0.0f);
			Vector3 p00(n0.x * r, cy + n0.y * r, z0);
			Vector3 p01(n0.x * r, cy + n0.y * r, z1);
			Vector3 p11(n1.x * r, cy + n1.y * r, z1);
			Vector3 p10(n1.x * r, cy + n1.y * r, z0);
			m.add_quad_smooth(p00, p01, p11, p10, n0, n0, n1, n1, (n0 + n1).normalized(), col,
				Vector2(0.0f, 0.0f), Vector2(cyl_len * 0.4f, 0.0f), Vector2(cyl_len * 0.4f, 0.04f), Vector2(0.0f, 0.04f), mat_id, 0.0f);
		}
	}
}

void AddTruckOreChunk(MeshData &m, const Vector3 &center, float sx, float sy, float sz, const Color &col, float mat_id, uint32_t seed)
{
	auto j = [&](uint32_t k) -> float {
		uint32_t h = (seed ^ (k * 2654435761u)) * 1597334677u;
		return 0.78f + static_cast<float>((h >> 16) & 63u) * (0.44f / 63.0f);
	};
	Vector3 top(center.x + (j(1) - 1.0f) * sx * 0.5f, center.y + sy * j(2), center.z + (j(3) - 1.0f) * sz * 0.5f);
	Vector3 bot(center.x, center.y - sy * 0.50f, center.z);
	Vector3 r0(center.x - sx * j(4), center.y, center.z - sz * j(5));
	Vector3 r1(center.x + sx * j(6), center.y, center.z - sz * j(7));
	Vector3 r2(center.x + sx * j(8), center.y, center.z + sz * j(9));
	Vector3 r3(center.x - sx * j(10), center.y, center.z + sz * j(11));
	m.add_tri_facing(r0, r1, top, Vector3(0.0f, 1.0f, -1.0f), ShadeCol(col, 1.06f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r1, r2, top, Vector3(1.0f, 1.0f, 0.0f), ShadeCol(col, 0.94f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r2, r3, top, Vector3(0.0f, 1.0f, 1.0f), ShadeCol(col, 0.86f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r3, r0, top, Vector3(-1.0f, 1.0f, 0.0f), ShadeCol(col, 0.98f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r1, r0, bot, Vector3(0.0f, -1.0f, -1.0f), ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r2, r1, bot, Vector3(1.0f, -1.0f, 0.0f), ShadeCol(col, 0.68f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r3, r2, bot, Vector3(0.0f, -1.0f, 1.0f), ShadeCol(col, 0.66f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
	m.add_tri_facing(r0, r3, bot, Vector3(-1.0f, -1.0f, 0.0f), ShadeCol(col, 0.70f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), mat_id, 0.3f);
}

void AddTruckCamberedRoof(MeshData &m, float base_y, float width, float z_center, float length, float arch_h,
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

void AddTruckSideMirrors(MeshData &m, float cab_half_w, float y_pos, float z_pos, const Color &iron)
{
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (cab_half_w + 0.009f), y_pos + 0.010f, z_pos), Vector3(0.016f, 0.004f, 0.004f), iron, 3.0f);
		m.add_box(Vector3(sx * (cab_half_w + 0.009f), y_pos - 0.010f, z_pos), Vector3(0.016f, 0.004f, 0.004f), iron, 3.0f);
		m.add_box(Vector3(sx * (cab_half_w + 0.017f), y_pos, z_pos), Vector3(0.007f, 0.032f, 0.012f), iron, 3.0f);
	}
}

// cab_style: 0=standard cab-over, 1=mining dump cab w/ rock-guard & amber beacon, 2=heavy flatbed tractor w/ headache rack, 3=armored nose cab
void AddTruckChassisAndCab(MeshData &m, int cab_style, const Color &cab_col, float cab_mat = 0.0f)
{
	Color iron(0.14f, 0.14f, 0.16f, 0.0f);
	Color dark_iron(0.10f, 0.10f, 0.11f, 0.0f);
	Color tire(0.10f, 0.10f, 0.11f, 0.0f);
	Color chrome(0.76f, 0.78f, 0.82f, 0.0f);
	Color glass(0.11f, 0.21f, 0.34f, 0.0f);
	Color amber(0.98f, 0.66f, 0.14f, 0.0f);
	Color plate_white(0.94f, 0.94f, 0.92f, 0.0f);

	// Ladder frame rails + crossmembers + wheel arch fenders & hanging mudflaps w/ rubber/reflector edges
	Color grime(0.24f, 0.21f, 0.18f, 0.0f);
	Color dot_red(0.86f, 0.16f, 0.14f, 0.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.056f, 0.050f, 0.012f), Vector3(0.034f, 0.036f, 0.422f), iron, 3.0f);
		// Subtle lower-chassis road-grime shading band
		m.add_box(Vector3(sx * 0.074f, 0.036f, 0.012f), Vector3(0.004f, 0.010f, 0.390f), grime, 3.0f);
		// Cylindrical saddle fuel tank + retaining straps + boarding step below cab door
		m.add_cylinder_h(Vector3(sx * 0.082f, 0.048f, -0.048f), Vector3(sx * 0.082f, 0.048f, 0.012f), 0.017f, 12, chrome, 1.0f);
		for (float tz : {-0.036f, 0.000f}) {
			m.add_cylinder_h(Vector3(sx * 0.082f, 0.048f, tz - 0.004f), Vector3(sx * 0.082f, 0.048f, tz + 0.004f), 0.0185f, 12, iron, 3.0f);
		}
		// Cab boarding step bar (clear of front wheel at z=-0.099 and fuel tank at z=-0.048)
		m.add_box(Vector3(sx * 0.092f, 0.052f, -0.074f), Vector3(0.014f, 0.008f, 0.032f), chrome, 1.0f);
		// Rear tandem fender arch top + hanging rubber mudflaps w/ crisp rubber lip & reflector edge
		m.add_box(Vector3(sx * 0.089f, 0.073f, 0.115f), Vector3(0.030f, 0.008f, 0.186f), dark_iron, 3.0f);
		m.add_box(Vector3(sx * 0.089f, 0.036f, 0.208f), Vector3(0.028f, 0.046f, 0.006f), dark_iron, 3.0f);
		m.add_box(Vector3(sx * 0.089f, 0.014f, 0.209f), Vector3(0.029f, 0.006f, 0.007f), MatColor(0.22f, 0.22f, 0.24f), 3.0f);
		m.add_box(Vector3(sx * 0.089f, 0.020f, 0.212f), Vector3(0.022f, 0.004f, 0.002f), plate_white, 0.0f);
	}
	m.add_box(Vector3(0.0f, 0.052f, 0.012f), Vector3(0.110f, 0.022f, 0.400f), dark_iron, 3.0f);

	// 3 axles (steerable front + dual rear) — wheel bottom seated cleanly at y = 0.0
	m.add_wheel_axle(Vector3(0.0f, 0.036f, -0.135f), 0.194f, 0.036f, 0.024f, tire, chrome, 3.0f, 1.0f);
	m.add_wheel_axle(Vector3(0.0f, 0.036f,  0.065f), 0.198f, 0.036f, 0.026f, tire, chrome, 3.0f, 1.0f);
	m.add_wheel_axle(Vector3(0.0f, 0.036f,  0.165f), 0.198f, 0.036f, 0.026f, tire, chrome, 3.0f, 1.0f);
	// Crisp wheel lug/hub cap contrast bosses on all 6 outer wheels
	for (float az : {-0.135f, 0.065f, 0.165f}) {
		float hw = (az < 0.0f) ? 0.097f : 0.099f;
		for (float sx : {-1.0f, 1.0f}) {
			m.add_cylinder_h(Vector3(sx * (hw + 0.001f), 0.036f, az), Vector3(sx * (hw + 0.004f), 0.036f, az), 0.013f, 12, iron, 3.0f);
			m.add_cylinder_h(Vector3(sx * (hw + 0.003f), 0.036f, az), Vector3(sx * (hw + 0.0055f), 0.036f, az), 0.007f, 12, chrome, 1.0f);
		}
	}

	// Cab body
	if (cab_style == 3) {
		// Riveted gunmetal armored cab integrated tightly with nose
		m.add_box(Vector3(0.0f, 0.118f, -0.125f), Vector3(0.184f, 0.112f, 0.145f), cab_col, 1.0f);
		m.add_box(Vector3(0.0f, 0.095f, -0.192f), Vector3(0.182f, 0.066f, 0.044f), cab_col, 1.0f);
		// Sloped armored hood louver + side wheel flares
		m.add_box(Vector3(0.0f, 0.112f, -0.214f), Vector3(0.098f, 0.026f, 0.008f), iron, 3.0f);
		m.add_box(Vector3(0.0f, 0.118f, -0.218f), Vector3(0.092f, 0.004f, 0.004f), chrome, 1.0f);
		m.add_box(Vector3(0.0f, 0.106f, -0.218f), Vector3(0.092f, 0.004f, 0.004f), chrome, 1.0f);
		// Narrow armored slit visor w/ center mullion + side gun-ports
		m.add_box(Vector3(0.0f, 0.144f, -0.172f), Vector3(0.148f, 0.024f, 0.038f), iron, 3.0f);
		m.add_box(Vector3(0.0f, 0.144f, -0.189f), Vector3(0.136f, 0.014f, 0.008f), glass, 2.0f);
		m.add_box(Vector3(0.0f, 0.144f, -0.193f), Vector3(0.010f, 0.022f, 0.005f), cab_col, 1.0f);
		for (float sx : {-1.0f, 1.0f}) {
			m.add_box(Vector3(sx * 0.094f, 0.136f, -0.130f), Vector3(0.006f, 0.020f, 0.044f), iron, 3.0f);
		}
		// Ramming push bumper + license plate
		m.add_box(Vector3(0.0f, 0.068f, -0.214f), Vector3(0.196f, 0.030f, 0.022f), chrome, 1.0f);
		m.add_box(Vector3(0.0f, 0.068f, -0.226f), Vector3(0.046f, 0.014f, 0.004f), plate_white, 0.0f);
		// Roof armored hatch + blue strobe beacon
		m.add_box(Vector3(0.0f, 0.178f, -0.125f), Vector3(0.092f, 0.010f, 0.072f), ShadeCol(cab_col, 0.80f), 1.0f);
		m.add_box(Vector3(0.0f, 0.188f, -0.120f), Vector3(0.034f, 0.016f, 0.034f), MatColor(0.24f, 0.62f, 0.98f), 5.0f);
		AddTruckSideMirrors(m, 0.092f, 0.136f, -0.165f, iron);
	} else {
		// Lower cab body + slightly tapered upper greenhouse + sculpted sun-visor brow & chrome beltline trim
		m.add_box(Vector3(0.0f, 0.102f, -0.125f), Vector3(0.178f, 0.076f, 0.128f), cab_col, cab_mat);
		m.add_box(Vector3(0.0f, 0.126f, -0.125f), Vector3(0.181f, 0.006f, 0.130f), chrome, 1.0f);
		m.add_box(Vector3(0.0f, 0.156f, -0.121f), Vector3(0.172f, 0.048f, 0.120f), cab_col, cab_mat);
		m.add_box(Vector3(0.0f, 0.182f, -0.126f), Vector3(0.170f, 0.010f, 0.132f), ShadeCol(cab_col, 0.92f), cab_mat);
		m.add_box(Vector3(0.0f, 0.177f, -0.191f), Vector3(0.164f, 0.008f, 0.016f), dark_iron, 3.0f);

		// Recessed wraparound dark windshield + A-pillar mullions + side door glass + wipers
		m.add_box(Vector3(0.0f, 0.148f, -0.158f), Vector3(0.156f, 0.044f, 0.056f), glass, 2.0f);
		m.add_box(Vector3(0.0f, 0.148f, -0.186f), Vector3(0.008f, 0.046f, 0.006f), iron, 3.0f);
		m.add_box(Vector3(0.0f, 0.148f, -0.122f), Vector3(0.176f, 0.040f, 0.056f), glass, 2.0f);
		// Windshield wipers
		m.add_beam(Vector3(-0.048f, 0.128f, -0.188f), Vector3(-0.018f, 0.146f, -0.188f), 0.004f, 0.004f, dark_iron, 3.0f);
		m.add_beam(Vector3( 0.016f, 0.128f, -0.188f), Vector3( 0.048f, 0.146f, -0.188f), 0.004f, 0.004f, dark_iron, 3.0f);
		// Chrome door handles
		for (float sx : {-1.0f, 1.0f}) {
			m.add_box(Vector3(sx * 0.090f, 0.114f, -0.104f), Vector3(0.004f, 0.006f, 0.018f), chrome, 1.0f);
		}
		// 3 tiny roof clearance marker lights
		for (float mx : {-0.044f, 0.0f, 0.044f}) {
			m.add_box(Vector3(mx, 0.188f, -0.182f), Vector3(0.012f, 0.006f, 0.008f), amber, 5.0f);
		}

		// Heavy front bumper + license plate + radiator grille w/ 3 horizontal chrome slats
		m.add_box(Vector3(0.0f, 0.072f, -0.190f), Vector3(0.184f, 0.026f, 0.018f), (cab_style == 1) ? iron : chrome, (cab_style == 1) ? 3.0f : 1.0f);
		if (cab_style == 1) {
			m.add_box(Vector3(0.0f, 0.072f, -0.200f), Vector3(0.140f, 0.012f, 0.004f), amber, 0.0f);
		}
		m.add_box(Vector3(0.0f, 0.070f, -0.201f), Vector3(0.044f, 0.012f, 0.004f), plate_white, 0.0f);
		m.add_box(Vector3(0.0f, 0.102f, -0.190f), Vector3(0.096f, 0.028f, 0.010f), dark_iron, 3.0f);
		for (int g = 0; g < 3; g++) {
			m.add_box(Vector3(0.0f, 0.093f + static_cast<float>(g) * 0.009f, -0.195f), Vector3(0.088f, 0.004f, 0.004f), chrome, 1.0f);
		}

		AddTruckSideMirrors(m, 0.088f, 0.144f, -0.168f, iron);

		if (cab_style == 1) {
			// Heavy mining dump truck overhead rock-guard canopy + amber warning strobe bar
			m.add_box(Vector3(0.0f, 0.196f, -0.112f), Vector3(0.188f, 0.014f, 0.144f), ShadeCol(cab_col, 0.78f), 1.0f);
			m.add_box(Vector3(0.0f, 0.210f, -0.125f), Vector3(0.068f, 0.014f, 0.024f), amber, 5.0f);
			m.add_cylinder_h(Vector3(0.084f, 0.104f, -0.056f), Vector3(0.084f, 0.220f, -0.056f), 0.008f, 12, chrome, 1.0f);
		} else if (cab_style == 2) {
			// Heavy flatbed tractor w/ slatted steel headache rack & twin chrome vertical exhaust stacks
			m.add_box(Vector3(0.0f, 0.148f, -0.052f), Vector3(0.190f, 0.142f, 0.014f), chrome, 1.0f);
			for (float hx : {-0.054f, 0.0f, 0.054f}) {
				m.add_box(Vector3(hx, 0.156f, -0.044f), Vector3(0.010f, 0.126f, 0.006f), iron, 3.0f);
			}
			for (float sx : {-1.0f, 1.0f}) {
				m.add_cylinder_h(Vector3(sx * 0.084f, 0.102f, -0.062f), Vector3(sx * 0.084f, 0.232f, -0.062f), 0.008f, 12, chrome, 1.0f);
				m.add_box(Vector3(sx * 0.048f, 0.192f, -0.130f), Vector3(0.010f, 0.008f, 0.032f), chrome, 1.0f); // air horn
			}
		} else {
			m.add_cylinder_h(Vector3(0.082f, 0.100f, -0.058f), Vector3(0.082f, 0.214f, -0.058f), 0.007f, 12, chrome, 1.0f);
		}
	}

	// Headlights + corner amber turn signals
	float front_z = (cab_style == 3) ? -0.218f : -0.192f;
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.062f, 0.094f, front_z), Vector3(0.026f, 0.020f, 0.012f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
		m.add_box(Vector3(sx * 0.080f, 0.094f, front_z), Vector3(0.010f, 0.016f, 0.012f), amber, 5.0f);
	}
	// Rear steel underride bumper + license plate + red/white DOT chevron trim + tail lights + amber signals
	m.add_box(Vector3(0.0f, 0.072f, 0.224f), Vector3(0.188f, 0.024f, 0.014f), iron, 3.0f);
	m.add_box(Vector3(0.0f, 0.062f, 0.232f), Vector3(0.166f, 0.006f, 0.003f), dot_red, 0.0f);
	m.add_box(Vector3(0.0f, 0.062f, 0.233f), Vector3(0.062f, 0.006f, 0.003f), plate_white, 0.0f);
	m.add_box(Vector3(0.0f, 0.072f, 0.232f), Vector3(0.042f, 0.012f, 0.004f), plate_white, 0.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.062f, 0.076f, 0.228f), Vector3(0.024f, 0.016f, 0.012f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
		m.add_box(Vector3(sx * 0.080f, 0.076f, 0.228f), Vector3(0.010f, 0.014f, 0.012f), amber, 5.0f);
	}
}

void AddTruckOpenBed(MeshData &m, float wall_h, const Color &wall_col, float wall_mat, const Color &rib_col, float rim_thick = 0.018f)
{
	float deck_y = 0.070f;
	float bed_w = 0.196f;
	float bed_d = 0.270f;
	float bed_zc = 0.088f;
	float cy = deck_y + wall_h * 0.5f;
	Color floor_col = ShadeCol(wall_col, 0.44f);
	Color chrome(0.76f, 0.78f, 0.82f, 0.0f);
	Color iron(0.14f, 0.14f, 0.16f, 0.0f);

	// Front hydraulic tipper hoist cylinder tucked cleanly between cab and front bed wall
	m.add_cylinder_h(Vector3(0.0f, deck_y + 0.004f, -0.052f), Vector3(0.0f, deck_y + wall_h * 0.78f, -0.052f), 0.012f, 12, iron, 3.0f);
	m.add_cylinder_h(Vector3(0.0f, deck_y + wall_h * 0.46f, -0.052f), Vector3(0.0f, deck_y + wall_h * 0.96f, -0.052f), 0.008f, 12, chrome, 1.0f);

	// Hollow floor for clear empty depth
	Color dot_red(0.86f, 0.16f, 0.14f, 0.0f);
	Color dot_white(0.92f, 0.92f, 0.90f, 0.0f);
	Color bed_grime = wall_col.lerp(Color(0.24f, 0.18f, 0.14f, 0.0f), 0.45f);
	m.add_box(Vector3(0.0f, deck_y + 0.006f, bed_zc), Vector3(bed_w - rim_thick * 1.3f, 0.012f, bed_d - rim_thick * 1.3f), floor_col, 3.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (bed_w * 0.5f - rim_thick * 0.5f), cy, bed_zc), Vector3(rim_thick, wall_h, bed_d), wall_col, wall_mat);
		m.add_box(Vector3(sx * (bed_w * 0.5f + 0.002f), deck_y + wall_h * 0.34f, bed_zc), Vector3(0.006f, wall_h * 0.22f, bed_d * 0.92f), LiveryColor(0.94f), 0.0f);
		// Lower road-grime band + alternating red/white DOT reflector strip
		m.add_box(Vector3(sx * (bed_w * 0.5f + 0.0025f), deck_y + 0.012f, bed_zc), Vector3(0.004f, 0.018f, bed_d * 0.96f), bed_grime, 3.0f);
		for (int d = 0; d < 4; d++) {
			float dz = bed_zc - 0.096f + static_cast<float>(d) * 0.064f;
			m.add_box(Vector3(sx * (bed_w * 0.5f + 0.005f), deck_y + 0.010f, dz), Vector3(0.003f, 0.007f, 0.032f), (d & 1) ? dot_white : dot_red, 0.0f);
		}
		// Exterior-only vertical stanchion ribs + tarp tie-down rope hooks/cleats
		for (int i = 0; i < 4; i++) {
			float rz = bed_zc - 0.105f + static_cast<float>(i) * 0.070f;
			m.add_box(Vector3(sx * (bed_w * 0.5f + 0.004f), cy, rz), Vector3(0.010f, wall_h + 0.004f, 0.012f), rib_col, 1.0f);
			m.add_box(Vector3(sx * (bed_w * 0.5f + 0.0065f), deck_y + wall_h * 0.18f, rz), Vector3(0.004f, 0.008f, 0.008f), chrome, 1.0f);
		}
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, cy, bed_zc + sz * (bed_d * 0.5f - rim_thick * 0.5f)), Vector3(bed_w, wall_h, rim_thick), ShadeCol(wall_col, 0.92f), wall_mat);
	}
	// Rear tailgate hinge lugs + hazard corner chevrons
	float rear_z = bed_zc + bed_d * 0.5f + 0.003f;
	for (float sx : {-0.072f, 0.072f}) {
		m.add_box(Vector3(sx, deck_y + wall_h - 0.008f, rear_z), Vector3(0.012f, 0.016f, 0.008f), chrome, 1.0f);
		m.add_box(Vector3(sx, deck_y + 0.014f, rear_z), Vector3(0.012f, 0.014f, 0.008f), iron, 3.0f);
		m.add_box(Vector3(sx * 1.15f, cy, rear_z), Vector3(0.014f, wall_h * 0.48f, 0.004f), MatColor(0.95f, 0.72f, 0.16f), 0.0f);
	}

	// Top rolled rim collar
	float top_y = deck_y + wall_h;
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (bed_w * 0.5f - rim_thick * 0.5f), top_y + 0.006f, bed_zc), Vector3(rim_thick + 0.008f, 0.012f, bed_d + 0.008f), rib_col, 1.0f);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, top_y + 0.006f, bed_zc + sz * (bed_d * 0.5f - rim_thick * 0.5f)), Vector3(bed_w + 0.008f, 0.012f, rim_thick + 0.008f), rib_col, 1.0f);
	}
}

void AddTruckTankerBody(MeshData &m, const Color &tank_col, float tank_mat, const Color &cap_col,
	const Color &band_col, float band_mat, const Color &stripe_col, bool twin_domes, bool use_livery_stripe)
{
	Color steel(0.64f, 0.66f, 0.72f, 0.0f);
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color hazard_orange(0.95f, 0.54f, 0.12f, 0.0f);
	float deck_y = 0.070f;
	float cyl_r = 0.080f;
	float cyl_len = 0.255f;
	float bed_zc = 0.088f;
	float cy = deck_y + cyl_r + 0.012f;

	// V-shaped bolster saddles resting on chassis
	for (float sz : {-0.088f, 0.0f, 0.088f}) {
		m.add_box(Vector3(0.0f, deck_y + 0.014f, bed_zc + sz), Vector3(0.148f, 0.028f, 0.026f), iron, 3.0f);
		for (float sx : {-1.0f, 1.0f}) {
			m.add_beam(Vector3(sx * 0.068f, deck_y + 0.010f, bed_zc + sz), Vector3(sx * 0.046f, cy - cyl_r * 0.45f, bed_zc + sz), 0.014f, 0.008f, iron, 3.0f);
		}
	}

	m.add_cylinder_h(Vector3(0.0f, cy, bed_zc - cyl_len * 0.5f), Vector3(0.0f, cy, bed_zc + cyl_len * 0.5f),
		cyl_r, 16, tank_col, tank_mat, 0.2f, &cap_col, tank_mat, 0.2f);
	m.add_sphere_tank(Vector3(0.0f, cy, bed_zc - cyl_len * 0.5f), cyl_r * 0.98f, cyl_r * 0.98f, 0.028f, 12, cap_col, tank_mat, 0.2f);
	m.add_sphere_tank(Vector3(0.0f, cy, bed_zc + cyl_len * 0.5f), cyl_r * 0.98f, cyl_r * 0.98f, 0.028f, 12, cap_col, tank_mat, 0.2f);

	for (float bz : {-0.086f, 0.0f, 0.086f}) {
		m.add_cylinder_h(Vector3(0.0f, cy, bed_zc + bz - 0.007f), Vector3(0.0f, cy, bed_zc + bz + 0.007f),
			cyl_r + 0.004f, 16, band_col, band_mat, 0.1f, &band_col, band_mat, 0.1f);
	}

	// Curved wrapped waist stripe (clean cylinder-hugged contour!)
	Color sc = use_livery_stripe ? LiveryColor(0.95f) : stripe_col;
	AddTruckTankerWaistStripe(m, cy, cyl_r, bed_zc, cyl_len, sc, 0.0f);

	// Hazard / cargo identification placard plates on sides & rear dome
	Color placard = use_livery_stripe ? hazard_orange : MatColor(0.94f, 0.94f, 0.96f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (cyl_r + 0.005f), cy - 0.004f, bed_zc + sx * 0.044f), Vector3(0.004f, 0.022f, 0.026f), placard, 0.0f);
	}
	m.add_box(Vector3(0.0f, cy, bed_zc + cyl_len * 0.5f + 0.028f), Vector3(0.028f, 0.024f, 0.006f), placard, 0.0f);

	// Top loading dome(s) w/ bolted collars, relief valve stems & pressure gauge
	if (twin_domes) {
		for (float dz : {-0.064f, 0.064f}) {
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.008f, bed_zc + dz), 0.032f, 0.028f, 0.012f, 10, band_col, band_mat);
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.004f, bed_zc + dz), 0.028f, 0.026f, 0.022f, 10, steel, 1.0f);
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.026f, bed_zc + dz), 0.012f, 0.010f, 0.010f, 5, band_col, band_mat);
		}
	} else {
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.008f, bed_zc), 0.036f, 0.032f, 0.014f, 10, band_col, band_mat);
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.006f, bed_zc), 0.032f, 0.030f, 0.024f, 10, band_col, band_mat);
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.030f, bed_zc), 0.014f, 0.012f, 0.010f, 5, steel, 1.0f);
	}
	// Subtle lower saddle-spill grime strip along tank skirt
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.064f, deck_y + 0.007f, bed_zc), Vector3(0.008f, 0.010f, cyl_len * 0.78f), MatColor(0.22f, 0.17f, 0.14f), 3.0f);
	}

	// Top slatted catwalk + safety handrails
	float cw_y = cy + cyl_r + 0.005f;
	m.add_box(Vector3(0.0f, cw_y, bed_zc), Vector3(0.052f, 0.005f, cyl_len * 0.80f), steel, 1.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.028f, cw_y + 0.022f, bed_zc), Vector3(0.004f, 0.004f, cyl_len * 0.78f), steel, 1.0f);
		for (float pz : {-0.08f, 0.0f, 0.08f}) {
			m.add_box(Vector3(sx * 0.028f, cw_y + 0.011f, bed_zc + pz), Vector3(0.004f, 0.022f, 0.004f), steel, 1.0f);
		}
	}

	// Rear access ladder + manifold discharge valve bar
	float lz = bed_zc + cyl_len * 0.5f + 0.026f;
	for (float lx : {-0.052f, -0.022f}) {
		m.add_box(Vector3(lx, deck_y + cyl_r * 0.90f, lz), Vector3(0.004f, cyl_r * 1.45f, 0.004f), steel, 1.0f);
	}
	for (int r = 0; r < 4; r++) {
		m.add_box(Vector3(-0.037f, deck_y + 0.054f + static_cast<float>(r) * 0.034f, lz), Vector3(0.032f, 0.004f, 0.004f), steel, 1.0f);
	}
	m.add_box(Vector3(0.0f, deck_y + 0.036f, bed_zc + cyl_len * 0.5f + 0.018f), Vector3(0.148f, 0.028f, 0.022f), steel, 1.0f);
	m.add_cylinder_h(Vector3(0.032f, deck_y + 0.036f, bed_zc + cyl_len * 0.5f + 0.028f),
		Vector3(0.032f, deck_y + 0.036f, bed_zc + cyl_len * 0.5f + 0.042f), 0.010f, 12, iron, 3.0f);
}

void AddTruckHeap(MeshData &m, float base_y, float ridge_h, const Color &col, float mat_id, uint32_t seed)
{
	float bed_zc = 0.088f;
	float w = 0.160f;
	float d = 0.236f;
	bool smooth_grain = (seed == 404u || seed == 505u || seed == 606u);
	float jagged = smooth_grain ? 0.36f : 0.90f;

	constexpr int kNx = 5;
	constexpr int kNz = 6;
	float hgrid[kNx][kNz];
	for (int ix = 0; ix < kNx; ix++) {
		float ux = (static_cast<float>(ix) / static_cast<float>(kNx - 1)) * 2.0f - 1.0f;
		float ex = std::max(0.0f, 1.0f - ux * ux);
		for (int iz = 0; iz < kNz; iz++) {
			float vz = (static_cast<float>(iz) / static_cast<float>(kNz - 1)) * 2.0f - 1.0f;
			float ez = std::max(0.0f, 1.0f - vz * vz * 0.88f);
			uint32_t h = seed * 747796405u + static_cast<uint32_t>(ix * 31 + iz * 17) * 2891336453u;
			h ^= h >> 13;
			float n = (static_cast<float>(h & 255u) / 255.0f) * 2.0f - 1.0f;
			float profile = std::pow(ex, 0.72f) * std::pow(ez, 0.52f);
			float bump = (ix == 0 || ix == kNx - 1 || iz == 0 || iz == kNz - 1) ? 0.0f : n * jagged * 0.28f;
			hgrid[ix][iz] = base_y + std::max(0.0f, ridge_h * (profile + bump));
		}
	}

	auto pt = [&](int ix, int iz) -> Vector3 {
		float u = static_cast<float>(ix) / static_cast<float>(kNx - 1) - 0.5f;
		float v = static_cast<float>(iz) / static_cast<float>(kNz - 1) - 0.5f;
		return Vector3(u * w, hgrid[ix][iz], bed_zc + v * d);
	};

	for (int ix = 0; ix < kNx - 1; ix++) {
		for (int iz = 0; iz < kNz - 1; iz++) {
			Vector3 p00 = pt(ix, iz), p10 = pt(ix + 1, iz), p11 = pt(ix + 1, iz + 1), p01 = pt(ix, iz + 1);
			uint32_t h = seed * 1664525u + static_cast<uint32_t>(ix * 13 + iz * 37) * 1013904223u;
			float s0 = 0.80f + static_cast<float>((h >> 4) & 31u) * (0.36f / 31.0f);
			float s1 = 0.80f + static_cast<float>((h >> 12) & 31u) * (0.36f / 31.0f);
			m.add_tri_facing(p00, p10, p11, Vector3(0.0f, 1.0f, 0.0f), ShadeCol(col, s0), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.1f), mat_id, 0.3f);
			m.add_tri_facing(p00, p11, p01, Vector3(0.0f, 1.0f, 0.0f), ShadeCol(col, s1), Vector2(0, 0), Vector2(0.1f, 0.1f), Vector2(0, 0.1f), mat_id, 0.3f);
		}
	}
	float skirt_y = base_y - 0.022f;
	for (int iz = 0; iz < kNz - 1; iz++) {
		Vector3 l0 = pt(0, iz), l1 = pt(0, iz + 1);
		m.add_quad_facing(Vector3(l0.x, skirt_y, l0.z), Vector3(l1.x, skirt_y, l1.z), l1, l0,
			Vector3(-1.0f, 0.0f, 0.0f), ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.05f), Vector2(0, 0.05f), mat_id, 0.2f);
		Vector3 r0 = pt(kNx - 1, iz), r1 = pt(kNx - 1, iz + 1);
		m.add_quad_facing(Vector3(r1.x, skirt_y, r1.z), Vector3(r0.x, skirt_y, r0.z), r0, r1,
			Vector3(1.0f, 0.0f, 0.0f), ShadeCol(col, 0.76f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.05f), Vector2(0, 0.05f), mat_id, 0.2f);
	}
	for (int ix = 0; ix < kNx - 1; ix++) {
		Vector3 f0 = pt(ix, 0), f1 = pt(ix + 1, 0);
		m.add_quad_facing(Vector3(f1.x, skirt_y, f1.z), Vector3(f0.x, skirt_y, f0.z), f0, f1,
			Vector3(0.0f, 0.0f, -1.0f), ShadeCol(col, 0.74f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.05f), Vector2(0, 0.05f), mat_id, 0.2f);
		Vector3 b0 = pt(ix, kNz - 1), b1 = pt(ix + 1, kNz - 1);
		m.add_quad_facing(Vector3(b0.x, skirt_y, b0.z), Vector3(b1.x, skirt_y, b1.z), b1, b0,
			Vector3(0.0f, 0.0f, 1.0f), ShadeCol(col, 0.70f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.05f), Vector2(0, 0.05f), mat_id, 0.2f);
	}

	if (!smooth_grain) {
		static constexpr float kLumps[4][3] = {
			{-0.022f, 0.34f, -0.058f}, { 0.024f, 0.44f, -0.008f},
			{-0.016f, 0.40f,  0.056f}, { 0.018f, 0.32f,  0.072f},
		};
		for (int i = 0; i < 4; i++) {
			uint32_t h = seed * 1103515245u + static_cast<uint32_t>(i) * 12345u;
			float shade = 0.78f + static_cast<float>((h >> 6) & 31u) * (0.40f / 31.0f);
			AddTruckOreChunk(m, Vector3(kLumps[i][0], base_y + ridge_h * kLumps[i][1], bed_zc + kLumps[i][2]),
				0.028f, ridge_h * 0.34f, 0.032f, ShadeCol(col, shade), mat_id, h);
		}
	}
}

void BuildSingleRoadTruckMesh(Godot3DWagonKind kind, bool loaded, Ref<ArrayMesh> &out_mesh)
{
	MeshData m;
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color steel(0.64f, 0.66f, 0.72f, 0.0f);
	Color glass(0.11f, 0.21f, 0.34f, 0.0f);
	Color warm_glow(0.54f, 0.44f, 0.24f, 0.0f);
	float bed_zc = 0.088f;

	switch (kind) {
		case Godot3DWagonKind::Passenger: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			m.add_box(Vector3(0.0f, 0.138f, bed_zc), Vector3(0.184f, 0.130f, 0.265f), LiveryColor(0.94f), 0.0f);
			m.add_box(Vector3(0.0f, 0.170f, bed_zc), Vector3(0.182f, 0.056f, 0.262f), MatColor(0.89f, 0.85f, 0.75f), 0.0f);
			for (int w = 0; w < 3; w++) {
				float wz = bed_zc - 0.080f + static_cast<float>(w) * 0.080f;
				m.add_box(Vector3(0.0f, 0.172f, wz), Vector3(0.188f, 0.044f, 0.064f), iron, 3.0f);
				m.add_box(Vector3(0.0f, 0.172f, wz), Vector3(0.191f, 0.036f, 0.056f), glass, 2.0f);
				m.add_box(Vector3(0.0f, 0.160f, wz), Vector3(0.193f, 0.008f, 0.050f), warm_glow, 5.0f);
			}
			// Rear double window doors
			m.add_box(Vector3(0.0f, 0.172f, bed_zc + 0.132f), Vector3(0.128f, 0.036f, 0.008f), glass, 2.0f);
			m.add_box(Vector3(0.0f, 0.140f, bed_zc + 0.134f), Vector3(0.008f, 0.120f, 0.006f), iron, 3.0f);
			AddTruckCamberedRoof(m, 0.203f, 0.182f, bed_zc, 0.264f, 0.016f, steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.222f, bed_zc), Vector3(0.105f, 0.014f, 0.095f), MatColor(0.84f, 0.86f, 0.90f), 1.0f);
			break;
		}

		case Godot3DWagonKind::Mail: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.94f));
			Color postal_yellow(0.96f, 0.78f, 0.14f, 0.0f);
			m.add_box(Vector3(0.0f, 0.150f, bed_zc), Vector3(0.188f, 0.150f, 0.270f), LiveryColor(0.92f), 0.0f);
			m.add_box(Vector3(0.0f, 0.148f, bed_zc), Vector3(0.194f, 0.036f, 0.274f), postal_yellow, 0.0f);
			// Rear double doors w/ chrome locking bars & hinges
			m.add_box(Vector3(0.0f, 0.150f, bed_zc + 0.136f), Vector3(0.152f, 0.130f, 0.010f), postal_yellow, 4.0f);
			m.add_box(Vector3(0.0f, 0.150f, bed_zc + 0.140f), Vector3(0.010f, 0.128f, 0.006f), iron, 3.0f);
			for (float lx : {-0.022f, 0.022f}) {
				m.add_box(Vector3(lx, 0.150f, bed_zc + 0.143f), Vector3(0.005f, 0.118f, 0.005f), steel, 1.0f);
			}
			m.add_box(Vector3(0.0f, 0.198f, -0.125f), Vector3(0.032f, 0.016f, 0.032f), MatColor(0.98f, 0.68f, 0.12f), 5.0f);
			AddTruckCamberedRoof(m, 0.225f, 0.186f, bed_zc, 0.268f, 0.016f, steel, 1.0f);
			break;
		}

		case Godot3DWagonKind::Coal: {
			AddTruckChassisAndCab(m, 1, MatColor(0.28f, 0.30f, 0.34f), 1.0f);
			AddTruckOpenBed(m, 0.112f, MatColor(0.26f, 0.26f, 0.28f), 4.0f, MatColor(0.20f, 0.20f, 0.22f));
			if (loaded) {
				AddTruckHeap(m, 0.165f, 0.070f, MatColor(0.09f, 0.09f, 0.10f), 3.0f, 101u);
				AddTruckOreChunk(m, Vector3( 0.028f, 0.210f, bed_zc - 0.04f), 0.024f, 0.020f, 0.026f, MatColor(0.19f, 0.20f, 0.23f), 1.0f, 119u);
			}
			break;
		}

		case Godot3DWagonKind::IronOre: {
			AddTruckChassisAndCab(m, 1, MatColor(0.76f, 0.42f, 0.16f), 0.0f);
			AddTruckOpenBed(m, 0.105f, MatColor(0.44f, 0.46f, 0.50f), 1.0f, MatColor(0.30f, 0.32f, 0.36f));
			if (loaded) {
				AddTruckHeap(m, 0.160f, 0.074f, MatColor(0.66f, 0.20f, 0.11f), 3.0f, 202u);
				AddTruckOreChunk(m, Vector3(-0.024f, 0.208f, bed_zc + 0.03f), 0.026f, 0.022f, 0.026f, MatColor(0.32f, 0.13f, 0.10f), 3.0f, 217u);
			}
			break;
		}

		case Godot3DWagonKind::CopperOre: {
			AddTruckChassisAndCab(m, 1, MatColor(0.48f, 0.38f, 0.26f), 0.0f);
			AddTruckOpenBed(m, 0.105f, MatColor(0.40f, 0.33f, 0.26f), 4.0f, MatColor(0.27f, 0.24f, 0.21f));
			if (loaded) {
				AddTruckHeap(m, 0.160f, 0.072f, MatColor(0.16f, 0.62f, 0.46f), 3.0f, 303u);
				AddTruckOreChunk(m, Vector3(-0.024f, 0.208f, bed_zc - 0.038f), 0.028f, 0.024f, 0.030f, MatColor(0.72f, 0.34f, 0.14f), 3.0f, 313u);
				AddTruckOreChunk(m, Vector3( 0.026f, 0.204f, bed_zc + 0.044f), 0.026f, 0.022f, 0.028f, MatColor(0.74f, 0.38f, 0.16f), 3.0f, 331u);
			}
			break;
		}

		case Godot3DWagonKind::Oil: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckTankerBody(m, MatColor(0.14f, 0.14f, 0.16f), 0.0f, MatColor(0.18f, 0.18f, 0.20f), steel, 1.0f, LiveryColor(0.95f), false, true);
			break;
		}

		case Godot3DWagonKind::Water: {
			AddTruckChassisAndCab(m, 0, MatColor(0.16f, 0.56f, 0.88f));
			Color sky_blue = MatColor(0.16f, 0.56f, 0.88f);
			AddTruckTankerBody(m, MatColor(0.78f, 0.84f, 0.90f), 1.0f, sky_blue, sky_blue, 0.0f, sky_blue, false, false);
			break;
		}

		case Godot3DWagonKind::Rubber: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckTankerBody(m, MatColor(0.84f, 0.78f, 0.64f), 0.0f, MatColor(0.76f, 0.70f, 0.56f), iron, 3.0f, LiveryColor(0.90f), true, true);
			break;
		}

		case Godot3DWagonKind::Livestock: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			Color oak(0.58f, 0.39f, 0.22f, 0.0f);
			Color frame(0.42f, 0.26f, 0.14f, 0.0f);
			Color dark_inside(0.08f, 0.06f, 0.05f, 0.0f);
			Color cow_brown(0.48f, 0.30f, 0.18f, 0.0f);
			Color cow_cream(0.86f, 0.82f, 0.74f, 0.0f);
			m.add_box(Vector3(0.0f, 0.148f, bed_zc), Vector3(0.164f, 0.140f, 0.254f), dark_inside, 3.0f);
			for (int c = 0; c < 3; c++) {
				m.add_box(Vector3(0.0f, 0.158f, bed_zc - 0.075f + static_cast<float>(c) * 0.075f), Vector3(0.170f, 0.036f, 0.048f), (c & 1) ? cow_cream : cow_brown, 3.0f);
			}
			m.add_box(Vector3(0.0f, 0.100f, bed_zc), Vector3(0.194f, 0.058f, 0.268f), frame, 4.0f);
			m.add_box(Vector3(0.0f, 0.100f, bed_zc), Vector3(0.198f, 0.020f, 0.270f), LiveryColor(0.92f), 0.0f);
			for (float sz : {-0.125f, -0.042f, 0.042f, 0.125f}) {
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.092f, 0.148f, bed_zc + sz), Vector3(0.014f, 0.148f, 0.016f), frame, 4.0f);
				}
			}
			for (int s = 0; s < 3; s++) {
				float sy = 0.142f + static_cast<float>(s) * 0.032f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.093f, sy, bed_zc), Vector3(0.011f, 0.015f, 0.262f), oak, 4.0f);
				}
			}
			// Rear folding cattle loading ramp w/ horizontal grip cleats
			m.add_box(Vector3(0.0f, 0.148f, bed_zc + 0.136f), Vector3(0.176f, 0.140f, 0.010f), oak, 4.0f);
			for (int c = 0; c < 4; c++) {
				m.add_box(Vector3(0.0f, 0.098f + static_cast<float>(c) * 0.032f, bed_zc + 0.143f), Vector3(0.168f, 0.006f, 0.005f), frame, 4.0f);
			}
			AddTruckCamberedRoof(m, 0.220f, 0.200f, bed_zc, 0.272f, 0.022f, MatColor(0.38f, 0.28f, 0.20f), 4.0f);
			break;
		}

		case Godot3DWagonKind::Goods: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			m.add_box(Vector3(0.0f, 0.153f, bed_zc), Vector3(0.192f, 0.152f, 0.265f), MatColor(0.88f, 0.86f, 0.80f), 4.0f);
			// Aluminum corner trim posts + rub rail
			for (float sz : {-0.130f, 0.130f}) {
				m.add_box(Vector3(0.0f, 0.153f, bed_zc + sz), Vector3(0.196f, 0.154f, 0.010f), steel, 1.0f);
			}
			m.add_box(Vector3(0.0f, 0.130f, bed_zc), Vector3(0.198f, 0.030f, 0.258f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.150f, bed_zc), Vector3(0.199f, 0.124f, 0.085f), MatColor(0.76f, 0.78f, 0.82f), 1.0f);
			// Lower skirt grime band & DOT reflector dashes + rear chrome rub rail
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.097f, 0.084f, bed_zc), Vector3(0.004f, 0.016f, 0.262f), MatColor(0.26f, 0.21f, 0.17f), 3.0f);
				for (int d = 0; d < 4; d++) {
					float dz = bed_zc - 0.096f + static_cast<float>(d) * 0.064f;
					m.add_box(Vector3(sx * 0.0995f, 0.084f, dz), Vector3(0.003f, 0.006f, 0.030f), (d & 1) ? MatColor(0.92f, 0.92f, 0.90f) : MatColor(0.86f, 0.16f, 0.14f), 0.0f);
				}
			}
			// Rear roll-up cargo door w/ twin vertical locking bars & hinges
			m.add_box(Vector3(0.0f, 0.152f, bed_zc + 0.134f), Vector3(0.168f, 0.134f, 0.008f), MatColor(0.78f, 0.80f, 0.84f), 4.0f);
			for (float lx : {-0.028f, 0.028f}) {
				m.add_box(Vector3(lx, 0.152f, bed_zc + 0.140f), Vector3(0.005f, 0.122f, 0.005f), steel, 1.0f);
			}
			AddTruckCamberedRoof(m, 0.229f, 0.194f, bed_zc, 0.266f, 0.012f, steel, 1.0f);
			break;
		}

		case Godot3DWagonKind::Grain: {
			AddTruckChassisAndCab(m, 0, MatColor(0.72f, 0.56f, 0.28f), 0.0f);
			AddTruckOpenBed(m, 0.112f, MatColor(0.74f, 0.62f, 0.40f), 4.0f, MatColor(0.56f, 0.46f, 0.28f));
			// Rolled canvas tarp bundle across front rim + side tarp tie-down cords
			m.add_cylinder_h(Vector3(-0.096f, 0.192f, bed_zc - 0.124f), Vector3(0.096f, 0.192f, bed_zc - 0.124f), 0.012f, 12, MatColor(0.24f, 0.40f, 0.56f), 4.0f);
			for (float bz : {-0.082f, 0.082f}) {
				m.add_box(Vector3(0.0f, 0.192f, bed_zc + bz), Vector3(0.192f, 0.006f, 0.006f), steel, 1.0f);
				for (float sx : {-1.0f, 1.0f}) {
					m.add_beam(Vector3(sx * 0.098f, 0.188f, bed_zc + bz), Vector3(sx * 0.103f, 0.092f, bed_zc + bz), 0.004f, 0.004f, MatColor(0.24f, 0.40f, 0.56f), 4.0f);
				}
			}
			if (loaded) {
				AddTruckHeap(m, 0.165f, 0.062f, MatColor(0.88f, 0.66f, 0.14f), 3.0f, 404u);
			}
			break;
		}

		case Godot3DWagonKind::Wood: {
			AddTruckChassisAndCab(m, 2, LiveryColor(0.94f));
			float deck_y = 0.070f;
			Color timber_deck(0.46f, 0.34f, 0.22f, 0.0f);
			Color stake_col(0.76f, 0.24f, 0.16f, 0.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.192f, 0.014f, 0.270f), timber_deck, 4.0f);
			for (int p = 0; p < 3; p++) {
				float px = -0.056f + static_cast<float>(p) * 0.056f;
				m.add_box(Vector3(px, deck_y + 0.015f, bed_zc), Vector3(0.044f, 0.003f, 0.258f), (p == 1) ? MatColor(0.51f, 0.37f, 0.24f) : MatColor(0.40f, 0.29f, 0.18f), 4.0f);
			}
			m.add_box(Vector3(0.0f, deck_y + 0.072f, bed_zc + 0.130f), Vector3(0.190f, 0.130f, 0.014f), iron, 1.0f);
			for (int i = 0; i < 3; i++) {
				float pz = bed_zc - 0.085f + static_cast<float>(i) * 0.085f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.092f, deck_y + 0.018f, pz), Vector3(0.018f, 0.022f, 0.018f), iron, 3.0f);
					m.add_box(Vector3(sx * 0.090f, deck_y + 0.074f, pz), Vector3(0.013f, 0.136f, 0.013f), stake_col, 0.0f);
				}
			}
			if (loaded) {
				Color bark(0.32f, 0.19f, 0.10f, 0.0f);
				Color cut_wood(0.82f, 0.68f, 0.44f, 0.0f);
				Color heartwood(0.54f, 0.35f, 0.19f, 0.0f);
				static constexpr float kLogPos[6][3] = {
					{-0.050f, 0.106f, 0.024f}, { 0.000f, 0.106f, 0.025f}, { 0.050f, 0.106f, 0.023f},
					{-0.026f, 0.148f, 0.024f}, { 0.026f, 0.148f, 0.023f}, { 0.000f, 0.188f, 0.025f},
				};
				for (int i = 0; i < 6; i++) {
					float lx = kLogPos[i][0], ly = kLogPos[i][1], lr = kLogPos[i][2];
					float sh = (i % 3 == 0) ? 0.88f : ((i % 3 == 1) ? 1.06f : 0.96f);
					m.add_cylinder_h(Vector3(lx, ly, bed_zc - 0.118f), Vector3(lx, ly, bed_zc + 0.118f), lr, 12,
						ShadeCol(bark, sh), 3.0f, 0.3f, &cut_wood, 4.0f, 0.6f);
					m.add_cylinder_h(Vector3(lx, ly, bed_zc - 0.120f), Vector3(lx, ly, bed_zc + 0.120f), lr * 0.36f, 12,
						heartwood, 4.0f, 0.2f, &heartwood, 4.0f, 0.2f);
				}
				for (float sz : {-0.055f, 0.055f}) {
					m.add_box(Vector3(0.0f, 0.148f, bed_zc + sz), Vector3(0.160f, 0.126f, 0.008f), iron, 3.0f);
					m.add_box(Vector3(0.082f, 0.128f, bed_zc + sz), Vector3(0.010f, 0.018f, 0.014f), MatColor(0.92f, 0.72f, 0.16f), 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Steel: {
			AddTruckChassisAndCab(m, 2, MatColor(0.24f, 0.34f, 0.48f), 0.0f);
			float deck_y = 0.072f;
			Color hazard_orange(0.92f, 0.48f, 0.14f, 0.0f);
			Color chock_wood(0.58f, 0.42f, 0.24f, 0.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.198f, 0.014f, 0.274f), MatColor(0.32f, 0.34f, 0.38f), 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.094f, deck_y + 0.020f, bed_zc), Vector3(0.014f, 0.020f, 0.274f), hazard_orange, 0.0f);
				for (int d = 0; d < 4; d++) {
					float dz = bed_zc - 0.096f + static_cast<float>(d) * 0.064f;
					m.add_box(Vector3(sx * 0.102f, deck_y + 0.016f, dz), Vector3(0.003f, 0.006f, 0.030f), (d & 1) ? MatColor(0.92f, 0.92f, 0.90f) : MatColor(0.86f, 0.16f, 0.14f), 0.0f);
				}
			}
			for (float sz : {-0.082f, 0.0f, 0.082f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.018f, bed_zc + sz), Vector3(0.162f, 0.016f, 0.044f), MatColor(0.92f, 0.76f, 0.18f), 0.0f);
				m.add_box(Vector3(0.0f, deck_y + 0.028f, bed_zc + sz - 0.032f), Vector3(0.132f, 0.016f, 0.012f), chock_wood, 4.0f);
				m.add_box(Vector3(0.0f, deck_y + 0.028f, bed_zc + sz + 0.032f), Vector3(0.132f, 0.016f, 0.012f), chock_wood, 4.0f);
			}
			if (loaded) {
				Color coil_metal(0.72f, 0.76f, 0.83f, 0.0f);
				Color coil_core(0.18f, 0.20f, 0.24f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float cz = bed_zc - 0.082f + static_cast<float>(i) * 0.082f;
					m.add_cylinder_h(Vector3(-0.072f, deck_y + 0.068f, cz), Vector3(0.072f, deck_y + 0.068f, cz),
						0.052f, 16, coil_metal, 1.0f, 0.3f, &coil_metal, 1.0f, 0.5f);
					m.add_cylinder_h(Vector3(-0.074f, deck_y + 0.068f, cz), Vector3(0.074f, deck_y + 0.068f, cz),
						0.036f, 12, ShadeCol(coil_metal, 0.84f), 1.0f, 0.1f);
					m.add_cylinder_h(Vector3(-0.076f, deck_y + 0.068f, cz), Vector3(0.076f, deck_y + 0.068f, cz),
						0.019f, 12, coil_core, 3.0f, 0.0f, &coil_core, 3.0f, 0.0f);
					for (float bx : {-0.036f, 0.036f}) {
						m.add_cylinder_h(Vector3(bx - 0.006f, deck_y + 0.068f, cz), Vector3(bx + 0.006f, deck_y + 0.068f, cz),
							0.0545f, 16, iron, 1.0f, 0.0f);
					}
				}
			}
			break;
		}

		case Godot3DWagonKind::Paper: {
			AddTruckChassisAndCab(m, 2, LiveryColor(0.95f));
			float deck_y = 0.070f;
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.192f, 0.014f, 0.270f), MatColor(0.58f, 0.60f, 0.64f), 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.068f, bed_zc + 0.130f), Vector3(0.188f, 0.120f, 0.016f), steel, 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.092f, deck_y + 0.034f, bed_zc), Vector3(0.010f, 0.016f, 0.260f), steel, 1.0f);
			}
			if (loaded) {
				Color paper_white(0.96f, 0.95f, 0.92f, 0.0f);
				Color kraft_band(0.76f, 0.62f, 0.42f, 0.0f);
				Color core_brown(0.32f, 0.22f, 0.14f, 0.0f);
				static constexpr float kRollPos[4][2] = {
					{-0.038f, -0.056f}, { 0.038f, -0.056f},
					{-0.038f,  0.056f}, { 0.038f,  0.056f},
				};
				for (int i = 0; i < 4; i++) {
					Vector3 base(kRollPos[i][0], deck_y + 0.014f, bed_zc + kRollPos[i][1]);
					m.add_prism_cone(base, 0.036f, 0.036f, 0.125f, 14, paper_white, 0.0f, 0.1f);
					m.add_prism_cone(base + Vector3(0.0f, 0.048f, 0.0f), 0.0375f, 0.0375f, 0.022f, 14, kraft_band, 4.0f, 0.0f);
					m.add_prism_cone(base + Vector3(0.0f, 0.124f, 0.0f), 0.013f, 0.013f, 0.005f, 10, core_brown, 3.0f, 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Armoured: {
			Color armor(0.28f, 0.31f, 0.36f, 0.0f);
			Color armor_dark(0.20f, 0.22f, 0.26f, 0.0f);
			Color gold_trim(0.94f, 0.78f, 0.22f, 0.0f);
			AddTruckChassisAndCab(m, 3, armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.148f, bed_zc), Vector3(0.188f, 0.156f, 0.268f), armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.145f, bed_zc), Vector3(0.194f, 0.024f, 0.270f), gold_trim, 0.0f);
			// Reinforced side & corner pilasters + side vault door + brass wheel handle
			for (float sz : {-0.130f, 0.130f}) {
				m.add_box(Vector3(0.0f, 0.148f, bed_zc + sz), Vector3(0.194f, 0.158f, 0.012f), armor_dark, 1.0f);
			}
			m.add_box(Vector3(0.0f, 0.140f, bed_zc), Vector3(0.198f, 0.118f, 0.085f), armor_dark, 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.101f, 0.142f, bed_zc), Vector3(0.006f, 0.028f, 0.028f), gold_trim, 1.0f);
			}
			// Rear vault door + hinges
			m.add_box(Vector3(0.0f, 0.148f, bed_zc + 0.136f), Vector3(0.138f, 0.128f, 0.010f), armor_dark, 1.0f);
			m.add_box(Vector3(0.0f, 0.148f, bed_zc + 0.142f), Vector3(0.028f, 0.028f, 0.006f), gold_trim, 1.0f);
			// Armored observation slits + roof ventilation turrets & escape hatch
			for (float vz : {-0.062f, 0.062f}) {
				m.add_box(Vector3(0.0f, 0.196f, bed_zc + vz), Vector3(0.192f, 0.016f, 0.046f), iron, 3.0f);
				m.add_prism_cone(Vector3(0.0f, 0.238f, bed_zc + vz), 0.018f, 0.016f, 0.012f, 5, steel, 1.0f);
			}
			m.add_box(Vector3(0.0f, 0.230f, bed_zc), Vector3(0.180f, 0.016f, 0.262f), armor_dark, 1.0f);
			m.add_box(Vector3(0.0f, 0.240f, bed_zc), Vector3(0.088f, 0.008f, 0.072f), armor, 1.0f);
			break;
		}

		case Godot3DWagonKind::Food: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			Color white_panel(0.95f, 0.96f, 0.98f, 0.0f);
			Color ice_blue(0.16f, 0.58f, 0.90f, 0.0f);
			m.add_box(Vector3(0.0f, 0.156f, bed_zc), Vector3(0.190f, 0.160f, 0.265f), white_panel, 0.0f);
			m.add_box(Vector3(0.0f, 0.132f, bed_zc), Vector3(0.194f, 0.030f, 0.268f), ice_blue, 0.0f);
			m.add_box(Vector3(0.0f, 0.165f, bed_zc), Vector3(0.194f, 0.018f, 0.268f), LiveryColor(0.92f), 0.0f);
			// Rear insulated double doors + twin chrome locking bars & hinges
			m.add_box(Vector3(0.0f, 0.156f, bed_zc + 0.134f), Vector3(0.164f, 0.138f, 0.010f), MatColor(0.90f, 0.92f, 0.96f), 0.0f);
			for (float lx : {-0.024f, 0.024f}) {
				m.add_box(Vector3(lx, 0.156f, bed_zc + 0.141f), Vector3(0.005f, 0.124f, 0.005f), steel, 1.0f);
			}
			// Prominent over-cab diesel refrigeration unit w/ louvered condenser grille
			m.add_box(Vector3(0.0f, 0.214f, -0.068f), Vector3(0.134f, 0.056f, 0.058f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.214f, -0.098f), Vector3(0.096f, 0.042f, 0.010f), iron, 3.0f);
			for (int g = 0; g < 3; g++) {
				m.add_box(Vector3(0.0f, 0.200f + static_cast<float>(g) * 0.014f, -0.103f), Vector3(0.092f, 0.004f, 0.004f), steel, 1.0f);
			}
			AddTruckCamberedRoof(m, 0.236f, 0.194f, bed_zc, 0.268f, 0.018f, white_panel, 0.0f);
			break;
		}

		case Godot3DWagonKind::Fruit: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.072f, MatColor(0.68f, 0.46f, 0.24f), 4.0f, MatColor(0.50f, 0.34f, 0.18f), 0.015f);
			if (loaded) {
				static constexpr float kCrateZ[2] = {-0.058f, 0.058f};
				static constexpr Color kFruitCols[4] = {
					Color(0.95f, 0.52f, 0.12f, 0.0f), Color(0.86f, 0.18f, 0.16f, 0.0f),
					Color(0.42f, 0.76f, 0.20f, 0.0f), Color(0.96f, 0.84f, 0.16f, 0.0f),
				};
				Color crate_wood(0.76f, 0.58f, 0.34f, 0.0f);
				Color crate_trim(0.58f, 0.41f, 0.22f, 0.0f);
				int idx = 0;
				for (int r = 0; r < 2; r++) {
					for (float sx : {-0.038f, 0.038f}) {
						m.add_box(Vector3(sx, 0.122f, bed_zc + kCrateZ[r]), Vector3(0.068f, 0.062f, 0.098f), crate_wood, 4.0f);
						m.add_box(Vector3(sx, 0.150f, bed_zc + kCrateZ[r]), Vector3(0.072f, 0.008f, 0.102f), crate_trim, 4.0f);
						m.add_foliage_cluster(Vector3(sx, 0.156f, bed_zc + kCrateZ[r]), 0.030f, 0.024f, 0.042f, 12, kFruitCols[idx++], 3.0f);
					}
				}
			}
			break;
		}

		case Godot3DWagonKind::Sugar: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.110f, MatColor(0.46f, 0.74f, 0.90f), 0.0f, MatColor(0.30f, 0.56f, 0.74f));
			if (loaded) {
				AddTruckHeap(m, 0.162f, 0.062f, MatColor(0.93f, 0.94f, 0.97f), 0.0f, 505u);
			}
			break;
		}

		case Godot3DWagonKind::Toffee: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.105f, MatColor(0.88f, 0.76f, 0.54f), 0.0f, MatColor(0.60f, 0.42f, 0.22f));
			if (loaded) {
				AddTruckHeap(m, 0.158f, 0.060f, MatColor(0.70f, 0.36f, 0.09f), 2.0f, 606u);
			}
			break;
		}

		case Godot3DWagonKind::CottonCandy: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.090f, MatColor(0.94f, 0.88f, 0.94f), 0.0f, MatColor(0.82f, 0.50f, 0.72f), 0.015f);
			if (loaded) {
				Color pink(0.98f, 0.56f, 0.78f, 0.0f);
				Color lavender(0.82f, 0.64f, 0.96f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float pz = bed_zc - 0.070f + static_cast<float>(i) * 0.070f;
					m.add_sphere_tank(Vector3((i & 1) ? 0.016f : -0.016f, 0.175f, pz), 0.056f, 0.052f, 0.058f, 12, (i & 1) ? lavender : pink, 3.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Cola: {
			Color cola_red(0.84f, 0.12f, 0.15f, 0.0f);
			Color crisp_white(0.96f, 0.96f, 0.98f, 0.0f);
			AddTruckChassisAndCab(m, 0, cola_red);
			AddTruckTankerBody(m, cola_red, 0.0f, cola_red, steel, 1.0f, crisp_white, true, false);
			break;
		}

		case Godot3DWagonKind::Plastic: {
			Color cyan_tank(0.16f, 0.70f, 0.84f, 0.0f);
			Color yellow_band(0.96f, 0.84f, 0.18f, 0.0f);
			AddTruckChassisAndCab(m, 0, cyan_tank);
			AddTruckTankerBody(m, cyan_tank, 0.0f, cyan_tank, yellow_band, 0.0f, yellow_band, true, false);
			break;
		}

		case Godot3DWagonKind::Toys: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.190f, 0.155f, 0.265f), MatColor(0.90f, 0.22f, 0.24f), 0.0f);
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.196f, 0.048f, 0.268f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, bed_zc), Vector3(0.200f, 0.130f, 0.085f), MatColor(0.96f, 0.82f, 0.18f), 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, bed_zc + 0.134f), Vector3(0.154f, 0.128f, 0.008f), MatColor(0.96f, 0.82f, 0.18f), 0.0f);
			AddTruckCamberedRoof(m, 0.232f, 0.196f, bed_zc, 0.268f, 0.024f, MatColor(0.20f, 0.56f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Batteries: {
			AddTruckChassisAndCab(m, 2, LiveryColor(0.95f));
			float deck_y = 0.070f;
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.192f, 0.014f, 0.270f), iron, 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.020f, bed_zc), Vector3(0.196f, 0.018f, 0.264f), MatColor(0.84f, 0.52f, 0.16f), 1.0f);
			if (loaded) {
				Color copper_top(0.86f, 0.48f, 0.18f, 0.0f);
				Color cell_black(0.14f, 0.14f, 0.16f, 0.0f);
				Color gold_band(0.96f, 0.78f, 0.20f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float bz = bed_zc - 0.080f + static_cast<float>(i) * 0.080f;
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.014f, bz), 0.036f, 0.036f, 0.105f, 12, cell_black, 0.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.056f, bz), 0.0375f, 0.0375f, 0.016f, 12, gold_band, 0.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.119f, bz), 0.036f, 0.036f, 0.038f, 12, copper_top, 1.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.157f, bz), 0.014f, 0.014f, 0.014f, 8, steel, 1.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Sweets: {
			AddTruckChassisAndCab(m, 0, MatColor(0.94f, 0.34f, 0.52f));
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.190f, 0.155f, 0.265f), MatColor(0.98f, 0.78f, 0.86f), 0.0f);
			for (int i = -1; i <= 1; i++) {
				float cz = bed_zc + static_cast<float>(i) * 0.082f;
				m.add_box(Vector3(0.0f, 0.155f, cz), Vector3(0.196f, 0.156f, 0.034f), MatColor(0.92f, 0.24f, 0.42f), 0.0f);
			}
			m.add_box(Vector3(0.0f, 0.152f, bed_zc + 0.134f), Vector3(0.152f, 0.128f, 0.008f), MatColor(0.98f, 0.96f, 0.92f), 0.0f);
			AddTruckCamberedRoof(m, 0.232f, 0.196f, bed_zc, 0.268f, 0.022f, MatColor(0.98f, 0.96f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Bubbles: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.062f, MatColor(0.42f, 0.78f, 0.92f), 1.0f, steel, 0.014f);
			if (loaded) {
				Color bubble(0.58f, 0.92f, 1.00f, 0.0f);
				for (float bz : {-0.075f, 0.075f}) {
					m.add_sphere_tank(Vector3(0.0f, 0.152f, bed_zc + bz), 0.056f, 0.056f, 0.056f, 14, bubble, 2.0f);
				}
				m.add_sphere_tank(Vector3(0.032f, 0.200f, bed_zc), 0.024f, 0.024f, 0.024f, 12, bubble, 2.0f);
			}
			break;
		}

		case Godot3DWagonKind::FizzyDrinks: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.072f, MatColor(0.96f, 0.80f, 0.20f), 0.0f, steel, 0.015f);
			if (loaded) {
				Color green_glass(0.18f, 0.74f, 0.36f, 0.0f);
				Color amber_glass(0.88f, 0.46f, 0.12f, 0.0f);
				Color label_white(0.96f, 0.94f, 0.88f, 0.0f);
				for (int r = 0; r < 2; r++) {
					float bz = bed_zc - 0.062f + static_cast<float>(r) * 0.124f;
					for (float bx : {-0.036f, 0.036f}) {
						Color gc = ((r + (bx > 0.0f ? 1 : 0)) & 1) ? amber_glass : green_glass;
						Vector3 base(bx, 0.084f, bz);
						m.add_prism_cone(base, 0.026f, 0.026f, 0.088f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.030f, 0.0f), 0.0275f, 0.0275f, 0.022f, 10, label_white, 0.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.088f, 0.0f), 0.026f, 0.012f, 0.034f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.122f, 0.0f), 0.014f, 0.014f, 0.012f, 8, steel, 1.0f);
					}
				}
			}
			break;
		}

		default:
			break;
	}

	out_mesh = m.build_mesh();
}

} // namespace

void BuildRoadTruckMeshes(
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &empty_meshes,
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &loaded_meshes)
{
	constexpr size_t kCount = static_cast<size_t>(Godot3DWagonKind::Count);
	for (size_t i = 0; i < kCount; i++) {
		Godot3DWagonKind kind = static_cast<Godot3DWagonKind>(i);
		BuildSingleRoadTruckMesh(kind, false, empty_meshes[i]);
		if (Godot3DWagonHasOpenCargo(kind)) {
			BuildSingleRoadTruckMesh(kind, true, loaded_meshes[i]);
		} else {
			loaded_meshes[i] = empty_meshes[i];
		}
	}
}
