// Detailed 3D Procedural Aircraft Meshes for OpenTTD Godot Port
// Included by godot/src/openttd_world_3d.cpp inside the anonymous namespace after MeshData.

namespace {

inline Color AirLivery(float shade = 0.96f)
{
	return LiveryColor(shade);
}

// Smooth tapered circular or elliptical cone along Z (from z0 at center y0 with radii (rx0, ry0) to z1 at y1 with (rx1, ry1)).
// Nose points toward -Z; pass desired cap normals automatically via add_quad_smooth / add_tri_facing.
void AddTaperedFuselageZ(MeshData &m, float z0, float z1, float y0, float y1,
	float rx0, float ry0, float rx1, float ry1, int sides, const Color &col, float mat_id = 0.0f)
{
	int segs = std::max(sides, 10);
	float dz = z1 - z0;
	if (std::abs(dz) < 1e-5f) return;
	float dir_sign = (dz > 0.0f) ? 1.0f : -1.0f;
	float circ = 2.0f * kPi * std::max({ rx0, ry0, rx1, ry1, 0.04f });

	for (int i = 0; i < segs; i++) {
		float f0 = static_cast<float>(i) / static_cast<float>(segs);
		float f1 = static_cast<float>(i + 1) / static_cast<float>(segs);
		float a0 = 2.0f * kPi * f0;
		float a1 = 2.0f * kPi * f1;
		float c0 = std::cos(a0), s0 = std::sin(a0);
		float c1 = std::cos(a1), s1 = std::sin(a1);

		Vector3 p00(c0 * rx0, y0 + s0 * ry0, z0);
		Vector3 p01(c1 * rx0, y0 + s1 * ry0, z0);
		Vector3 p10(c0 * rx1, y1 + s0 * ry1, z1);
		Vector3 p11(c1 * rx1, y1 + s1 * ry1, z1);

		Vector3 radial0(c0, s0, 0.0f);
		Vector3 radial1(c1, s1, 0.0f);
		float dr = ((rx0 + ry0) - (rx1 + ry1)) * 0.5f;
		float slope_z = dir_sign * (dr / std::max(std::abs(dz), 0.02f));
		Vector3 n0 = Vector3(radial0.x, radial0.y, slope_z).normalized();
		Vector3 n1 = Vector3(radial1.x, radial1.y, slope_z).normalized();
		Vector3 out = ((n0 + n1) * 0.5f).normalized();

		if (rx1 <= 0.004f && ry1 <= 0.004f) {
			Vector3 tip(0.0f, y1, z1);
			Vector3 nt(0.0f, 0.0f, dir_sign);
			m.add_tri_smooth(p00, p01, tip, n0, n1, nt, out, col,
				Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2((f0 + f1) * 0.5f * circ, std::abs(dz)), mat_id, 0.0f);
		} else if (rx0 <= 0.004f && ry0 <= 0.004f) {
			Vector3 tip(0.0f, y0, z0);
			Vector3 nt(0.0f, 0.0f, -dir_sign);
			m.add_tri_smooth(tip, p10, p11, nt, n0, n1, out, col,
				Vector2((f0 + f1) * 0.5f * circ, 0), Vector2(f0 * circ, std::abs(dz)), Vector2(f1 * circ, std::abs(dz)), mat_id, 0.0f);
		} else {
			m.add_quad_smooth(p00, p01, p11, p10, n0, n1, n1, n0, out, col,
				Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2(f1 * circ, std::abs(dz)), Vector2(f0 * circ, std::abs(dz)), mat_id, 0.0f);
		}
	}

	if (rx0 > 0.004f || ry0 > 0.004f) {
		Vector3 c_start(0.0f, y0, z0);
		Vector3 cap_n0(0.0f, 0.0f, -dir_sign);
		for (int i = 0; i < segs; i++) {
			float a0 = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(segs);
			float a1 = 2.0f * kPi * static_cast<float>(i + 1) / static_cast<float>(segs);
			Vector3 p0(std::cos(a0) * rx0, y0 + std::sin(a0) * ry0, z0);
			Vector3 p1(std::cos(a1) * rx0, y0 + std::sin(a1) * ry0, z0);
			m.add_tri_facing(c_start, p0, p1, cap_n0, ShadeCol(col, 0.90f),
				Vector2(0.5f, 0.5f), Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), mat_id, 0.0f);
		}
	}
	if (rx1 > 0.004f || ry1 > 0.004f) {
		Vector3 c_end(0.0f, y1, z1);
		Vector3 cap_n1(0.0f, 0.0f, dir_sign);
		for (int i = 0; i < segs; i++) {
			float a0 = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(segs);
			float a1 = 2.0f * kPi * static_cast<float>(i + 1) / static_cast<float>(segs);
			Vector3 p0(std::cos(a0) * rx1, y1 + std::sin(a0) * ry1, z1);
			Vector3 p1(std::cos(a1) * rx1, y1 + std::sin(a1) * ry1, z1);
			m.add_tri_facing(c_end, p0, p1, cap_n1, ShadeCol(col, 0.90f),
				Vector2(0.5f, 0.5f), Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), mat_id, 0.0f);
		}
	}
}

void AddSweptVerticalFin(MeshData &m, float z_base_f, float z_base_b, float z_top_f, float z_top_b,
	float y_base, float y_top, float half_w_base, float half_w_top, const Color &col, float mat_id = 0.0f)
{
	Vector3 lf_b(-half_w_base, y_base, z_base_f);
	Vector3 lb_b(-half_w_base, y_base, z_base_b);
	Vector3 lf_t(-half_w_top,  y_top,  z_top_f);
	Vector3 lb_t(-half_w_top,  y_top,  z_top_b);

	Vector3 rf_b( half_w_base, y_base, z_base_f);
	Vector3 rb_b( half_w_base, y_base, z_base_b);
	Vector3 rf_t( half_w_top,  y_top,  z_top_f);
	Vector3 rb_t( half_w_top,  y_top,  z_top_b);

	// Left, right, top, leading edge, trailing edge
	m.add_quad_facing(lf_b, lb_b, lb_t, lf_t, Vector3(-1, 0, 0), ShadeCol(col, 0.95f),
		Vector2(0, 0), Vector2(0.3f, 0), Vector2(0.3f, 0.4f), Vector2(0, 0.4f), mat_id, 0.0f);
	m.add_quad_facing(rf_b, rf_t, rb_t, rb_b, Vector3( 1, 0, 0), col,
		Vector2(0, 0), Vector2(0, 0.4f), Vector2(0.3f, 0.4f), Vector2(0.3f, 0), mat_id, 0.0f);
	m.add_quad_facing(lf_t, lb_t, rb_t, rf_t, Vector3( 0, 1, 0), ShadeCol(col, 1.05f),
		Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.1f), Vector2(0, 0.1f), mat_id, 0.0f);
	m.add_quad_facing(lf_b, lf_t, rf_t, rf_b, Vector3( 0, 0, -1), ShadeCol(col, 0.88f),
		Vector2(0, 0), Vector2(0, 0.4f), Vector2(0.1f, 0.4f), Vector2(0.1f, 0), mat_id, 0.0f);
	m.add_quad_facing(lb_b, rb_b, rb_t, lb_t, Vector3( 0, 0,  1), ShadeCol(col, 0.82f),
		Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.4f), Vector2(0, 0.4f), mat_id, 0.0f);
}

void AddCantedVerticalFin(MeshData &m, float x_sign, float x_base, float x_top,
	float z_base_f, float z_base_b, float z_top_f, float z_top_b, float y_base, float y_top,
	float half_thick, const Color &col, float mat_id = 0.0f)
{
	Vector3 out_n(x_sign, 0.35f, 0.0f);
	out_n.normalize();
	float dx = half_thick;
	Vector3 ob_f(x_base + x_sign * dx, y_base, z_base_f);
	Vector3 ob_b(x_base + x_sign * dx, y_base, z_base_b);
	Vector3 ot_f(x_top  + x_sign * dx, y_top,  z_top_f);
	Vector3 ot_b(x_top  + x_sign * dx, y_top,  z_top_b);

	Vector3 ib_f(x_base - x_sign * dx, y_base, z_base_f);
	Vector3 ib_b(x_base - x_sign * dx, y_base, z_base_b);
	Vector3 it_f(x_top  - x_sign * dx, y_top,  z_top_f);
	Vector3 it_b(x_top  - x_sign * dx, y_top,  z_top_b);

	m.add_quad_facing(ob_f, ob_b, ot_b, ot_f, out_n, col,
		Vector2(0, 0), Vector2(0.3f, 0), Vector2(0.3f, 0.3f), Vector2(0, 0.3f), mat_id, 0.0f);
	m.add_quad_facing(ib_f, it_f, it_b, ib_b, -out_n, ShadeCol(col, 0.88f),
		Vector2(0, 0), Vector2(0, 0.3f), Vector2(0.3f, 0.3f), Vector2(0.3f, 0), mat_id, 0.0f);
	m.add_quad_facing(ot_f, ot_b, it_b, it_f, Vector3(0, 1, 0), ShadeCol(col, 1.04f),
		Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.05f), Vector2(0, 0.05f), mat_id, 0.0f);
	m.add_quad_facing(ob_f, ot_f, it_f, ib_f, Vector3(0, 0, -1), ShadeCol(col, 0.90f),
		Vector2(0, 0), Vector2(0, 0.3f), Vector2(0.05f, 0.3f), Vector2(0.05f, 0), mat_id, 0.0f);
	m.add_quad_facing(ob_b, ib_b, it_b, ot_b, Vector3(0, 0, 1), ShadeCol(col, 0.82f),
		Vector2(0, 0), Vector2(0.05f, 0), Vector2(0.05f, 0.3f), Vector2(0, 0.3f), mat_id, 0.0f);
}

void AddTurbofanPod(MeshData &m, const Vector3 &center, float radius, float len, const Color &cowling_col, float cowling_mat = 1.0f)
{
	Color intake_lip(0.84f, 0.86f, 0.90f, 0.0f);
	Color dark_fan(0.14f, 0.15f, 0.18f, 0.0f);
	Color exhaust(0.24f, 0.25f, 0.28f, 0.0f);

	float z_front = center.z - len * 0.5f;
	float z_back = center.z + len * 0.5f;
	AddTaperedFuselageZ(m, z_front, z_back, center.y, center.y, radius, radius, radius * 0.84f, radius * 0.84f, 12, cowling_col, cowling_mat);
	// Bright inlet lip + recessed dark fan core + nozzle core
	AddTaperedFuselageZ(m, z_front - 0.012f, z_front + 0.010f, center.y, center.y, radius * 0.95f, radius * 0.95f, radius * 1.01f, radius * 1.01f, 12, intake_lip, 1.0f);
	m.add_box(Vector3(center.x, center.y, z_front - 0.008f), Vector3(radius * 1.40f, radius * 1.40f, 0.010f), dark_fan, 3.0f);
	m.add_box(Vector3(center.x, center.y, z_back + 0.008f), Vector3(radius * 1.15f, radius * 1.15f, 0.022f), exhaust, 3.0f);
}

void AddPropEnginePod(MeshData &m, const Vector3 &center, float radius, float len, float prop_r, const Color &cowling_col)
{
	Color chrome(0.80f, 0.82f, 0.86f, 0.0f);
	Color dark_hub(0.16f, 0.17f, 0.20f, 0.0f);
	Color disc_col(0.58f, 0.62f, 0.68f, 0.0f);

	float z_front = center.z - len * 0.5f;
	float z_back = center.z + len * 0.5f;
	AddTaperedFuselageZ(m, z_front, z_back, center.y, center.y, radius * 0.88f, radius * 0.88f, radius, radius, 10, cowling_col, 1.0f);
	// Propeller spinner + radial prop blades + blurred disc
	AddTaperedFuselageZ(m, z_front - 0.030f, z_front, center.y, center.y, 0.004f, 0.004f, radius * 0.45f, radius * 0.45f, 8, chrome, 1.0f);
	float z_prop = z_front - 0.014f;
	m.add_box(Vector3(center.x, center.y, z_prop), Vector3(prop_r * 2.0f, 0.016f, 0.008f), dark_hub, 3.0f);
	m.add_box(Vector3(center.x, center.y, z_prop), Vector3(0.016f, prop_r * 2.0f, 0.008f), dark_hub, 3.0f);
	m.add_box(Vector3(center.x, center.y, z_prop - 0.002f), Vector3(prop_r * 1.65f, prop_r * 1.65f, 0.004f), disc_col, 2.0f);
}

void AddAircraftNavLights(MeshData &m, float x_span, float y_tip, float z_tip, bool nose_beacon = true, float y_nose = 0.08f, float z_nose = -0.35f)
{
	m.add_box(Vector3(-x_span, y_tip, z_tip), Vector3(0.020f, 0.018f, 0.020f), MatColor(0.98f, 0.16f, 0.12f), 5.0f);
	m.add_box(Vector3( x_span, y_tip, z_tip), Vector3(0.020f, 0.018f, 0.020f), MatColor(0.16f, 0.96f, 0.28f), 5.0f);
	if (nose_beacon) {
		m.add_box(Vector3(0.0f, y_nose, z_nose), Vector3(0.018f, 0.016f, 0.014f), MatColor(1.0f, 0.94f, 0.72f), 5.0f);
	}
}

void BuildAircraftMesh_LightProp(MeshData &m)
{
	// Compact high-wing vintage prop plane (Sampson U52 / Cotswald / Ploddyphut 100)
	Color alum(0.76f, 0.79f, 0.83f, 0.0f);
	Color trim_col = AirLivery(0.95f);
	Color glass(0.12f, 0.22f, 0.34f, 0.0f);
	Color tire(0.14f, 0.14f, 0.16f, 0.0f);

	// Tapered vintage fuselage
	AddTaperedFuselageZ(m, -0.22f, 0.08f, 0.095f, 0.095f, 0.048f, 0.046f, 0.052f, 0.052f, 12, alum, 1.0f);
	AddTaperedFuselageZ(m,  0.08f, 0.31f, 0.095f, 0.105f, 0.052f, 0.052f, 0.016f, 0.022f, 10, alum, 1.0f);
	m.add_box(Vector3(0.0f, 0.095f, -0.02f), Vector3(0.108f, 0.022f, 0.36f), trim_col, 0.0f);
	m.add_box(Vector3(0.0f, 0.130f, -0.145f), Vector3(0.082f, 0.036f, 0.065f), glass, 2.0f); // raised cockpit canopy
	m.add_box(Vector3(0.0f, 0.105f, -0.02f), Vector3(0.106f, 0.018f, 0.18f), glass, 2.0f);   // square vintage cabin windows

	// High straight broad wing + wing struts
	m.add_tapered_wing(-0.12f, 0.04f, 0.36f, -0.09f, 0.03f, 0.148f, 0.155f, 0.024f, 0.014f, alum, 1.0f);
	m.add_box(Vector3(-0.34f, 0.155f, -0.03f), Vector3(0.04f, 0.020f, 0.11f), trim_col, 0.0f);
	m.add_box(Vector3( 0.34f, 0.155f, -0.03f), Vector3(0.04f, 0.020f, 0.11f), trim_col, 0.0f);
	m.add_beam(Vector3(-0.05f, 0.065f, -0.04f), Vector3(-0.20f, 0.145f, -0.04f), 0.012f, 0.012f, alum, 1.0f);
	m.add_beam(Vector3( 0.05f, 0.065f, -0.04f), Vector3( 0.20f, 0.145f, -0.04f), 0.012f, 0.012f, alum, 1.0f);

	// Classic trimotor/twin props (nose + twin wing-mounted engines)
	AddPropEnginePod(m, Vector3(0.0f, 0.095f, -0.245f), 0.036f, 0.07f, 0.072f, alum);
	AddPropEnginePod(m, Vector3(-0.15f, 0.130f, -0.105f), 0.028f, 0.08f, 0.058f, alum);
	AddPropEnginePod(m, Vector3( 0.15f, 0.130f, -0.105f), 0.028f, 0.08f, 0.058f, alum);

	// Fixed landing gear wheels
	m.add_box(Vector3(-0.075f, 0.030f, -0.10f), Vector3(0.022f, 0.038f, 0.042f), tire, 3.0f);
	m.add_box(Vector3( 0.075f, 0.030f, -0.10f), Vector3(0.022f, 0.038f, 0.042f), tire, 3.0f);

	// Horizontal stabilizer + rounded vintage fin
	m.add_tapered_wing(0.22f, 0.30f, 0.14f, 0.24f, 0.30f, 0.105f, 0.108f, 0.016f, 0.010f, alum, 1.0f);
	AddSweptVerticalFin(m, 0.19f, 0.30f, 0.24f, 0.31f, 0.11f, 0.235f, 0.013f, 0.008f, trim_col, 0.0f);
	AddAircraftNavLights(m, 0.365f, 0.155f, -0.03f, true, 0.065f, -0.23f);
}

void BuildAircraftMesh_HeavyPropliner(MeshData &m)
{
	// Classic 4-engine propliner (DC-4/Constellation style: Coleman Count, Ploddyphut 500)
	Color fuse(0.84f, 0.86f, 0.90f, 0.0f);
	Color alum(0.68f, 0.72f, 0.77f, 0.0f);
	Color glass(0.11f, 0.20f, 0.32f, 0.0f);
	Color liv = AirLivery(0.96f);

	AddTaperedFuselageZ(m, -0.37f, -0.24f, 0.095f, 0.115f, 0.016f, 0.016f, 0.062f, 0.062f, 12, fuse, 0.0f);
	AddTaperedFuselageZ(m, -0.24f,  0.20f, 0.115f, 0.115f, 0.062f, 0.062f, 0.062f, 0.062f, 12, fuse, 0.0f);
	AddTaperedFuselageZ(m,  0.20f,  0.39f, 0.115f, 0.130f, 0.062f, 0.062f, 0.016f, 0.018f, 12, fuse, 0.0f);
	m.add_box(Vector3(0.0f, 0.068f, -0.02f), Vector3(0.115f, 0.025f, 0.44f), alum, 1.0f);
	m.add_box(Vector3(0.0f, 0.112f, -0.02f), Vector3(0.128f, 0.024f, 0.48f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.145f, -0.27f), Vector3(0.078f, 0.030f, 0.055f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.132f, -0.02f), Vector3(0.126f, 0.018f, 0.36f), glass, 2.0f);

	// Broad straight wings with 4 radial prop engines + discs
	m.add_tapered_wing(-0.12f, 0.07f, 0.45f, -0.03f, 0.08f, 0.095f, 0.112f, 0.030f, 0.014f, alum, 1.0f);
	AddPropEnginePod(m, Vector3(-0.15f, 0.095f, -0.145f), 0.028f, 0.095f, 0.062f, alum);
	AddPropEnginePod(m, Vector3( 0.15f, 0.095f, -0.145f), 0.028f, 0.095f, 0.062f, alum);
	AddPropEnginePod(m, Vector3(-0.29f, 0.102f, -0.110f), 0.026f, 0.090f, 0.058f, alum);
	AddPropEnginePod(m, Vector3( 0.29f, 0.102f, -0.110f), 0.026f, 0.090f, 0.058f, alum);

	// Swept tailplane + tall Constellation dorsal/vertical fin
	m.add_tapered_wing(0.27f, 0.36f, 0.17f, 0.31f, 0.38f, 0.132f, 0.138f, 0.018f, 0.010f, fuse, 0.0f);
	AddSweptVerticalFin(m, 0.22f, 0.37f, 0.31f, 0.39f, 0.135f, 0.290f, 0.014f, 0.008f, liv, 0.0f);
	AddAircraftNavLights(m, 0.455f, 0.112f, 0.02f, true, 0.090f, -0.37f);
}

void BuildAircraftMesh_RegionalJet(MeshData &m)
{
	// Compact T-tail rear-engine regional jet (CRJ / ERJ / F28 / FFP Dart)
	Color white(0.86f, 0.88f, 0.91f, 0.0f);
	Color alum(0.68f, 0.71f, 0.76f, 0.0f);
	Color glass(0.10f, 0.18f, 0.30f, 0.0f);
	Color liv = AirLivery(0.96f);

	AddTaperedFuselageZ(m, -0.35f, -0.22f, 0.088f, 0.110f, 0.012f, 0.012f, 0.054f, 0.056f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.22f,  0.19f, 0.110f, 0.110f, 0.054f, 0.056f, 0.054f, 0.056f, 12, white, 0.0f);
	AddTaperedFuselageZ(m,  0.19f,  0.35f, 0.110f, 0.122f, 0.054f, 0.056f, 0.014f, 0.016f, 12, white, 0.0f);
	m.add_box(Vector3(0.0f, 0.106f, -0.02f), Vector3(0.112f, 0.022f, 0.40f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.135f, -0.245f), Vector3(0.070f, 0.028f, 0.052f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.128f, -0.02f), Vector3(0.110f, 0.018f, 0.30f), glass, 2.0f);

	// Clean swept wings (NO underwing engines!) + upturned winglets
	m.add_tapered_wing(-0.04f, 0.10f, 0.38f, 0.09f, 0.16f, 0.084f, 0.102f, 0.024f, 0.012f, alum, 1.0f);
	m.add_box(Vector3(-0.38f, 0.126f, 0.125f), Vector3(0.012f, 0.042f, 0.048f), liv, 0.0f);
	m.add_box(Vector3( 0.38f, 0.126f, 0.125f), Vector3(0.012f, 0.042f, 0.048f), liv, 0.0f);

	// Rear fuselage-mounted twin jet pods
	m.add_box(Vector3(-0.068f, 0.128f, 0.21f), Vector3(0.042f, 0.022f, 0.05f), alum, 1.0f);
	m.add_box(Vector3( 0.068f, 0.128f, 0.21f), Vector3(0.042f, 0.022f, 0.05f), alum, 1.0f);
	AddTurbofanPod(m, Vector3(-0.092f, 0.132f, 0.21f), 0.028f, 0.135f, liv, 0.0f);
	AddTurbofanPod(m, Vector3( 0.092f, 0.132f, 0.21f), 0.028f, 0.135f, liv, 0.0f);

	// High T-tail horizontal stabilizer perched on top of swept vertical fin!
	AddSweptVerticalFin(m, 0.20f, 0.32f, 0.29f, 0.38f, 0.125f, 0.275f, 0.014f, 0.010f, liv, 0.0f);
	m.add_tapered_wing(0.29f, 0.37f, 0.16f, 0.34f, 0.40f, 0.272f, 0.270f, 0.016f, 0.010f, white, 0.0f);
	AddAircraftNavLights(m, 0.385f, 0.102f, 0.115f, true, 0.088f, -0.35f);
}

void BuildAircraftMesh_NarrowbodyJet(MeshData &m)
{
	// Classic twin-engine medium airliner (737 / A320 class)
	Color white(0.85f, 0.87f, 0.90f, 0.0f);
	Color alu(0.64f, 0.67f, 0.72f, 0.0f);
	Color glass(0.10f, 0.18f, 0.30f, 0.0f);
	Color liv = AirLivery(0.96f);

	AddTaperedFuselageZ(m, -0.42f, -0.27f, 0.092f, 0.115f, 0.014f, 0.014f, 0.068f, 0.068f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.27f,  0.23f, 0.115f, 0.115f, 0.068f, 0.068f, 0.068f, 0.068f, 12, white, 0.0f);
	AddTaperedFuselageZ(m,  0.23f,  0.42f, 0.115f, 0.130f, 0.068f, 0.068f, 0.014f, 0.016f, 12, white, 0.0f);
	m.add_box(Vector3(0.0f, 0.062f, -0.02f), Vector3(0.122f, 0.026f, 0.48f), alu, 1.0f);
	m.add_box(Vector3(0.0f, 0.108f, -0.02f), Vector3(0.140f, 0.026f, 0.50f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.144f, -0.295f), Vector3(0.088f, 0.034f, 0.062f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.136f, -0.02f), Vector3(0.138f, 0.020f, 0.40f), glass, 2.0f);

	// Swept main wings + winglets + 2 underwing turbofans
	m.add_tapered_wing(-0.08f, 0.11f, 0.46f, 0.08f, 0.17f, 0.085f, 0.105f, 0.032f, 0.014f, Color(0.70f, 0.73f, 0.78f), 1.0f);
	m.add_box(Vector3(-0.46f, 0.134f, 0.135f), Vector3(0.014f, 0.052f, 0.058f), liv, 0.0f);
	m.add_box(Vector3( 0.46f, 0.134f, 0.135f), Vector3(0.014f, 0.052f, 0.058f), liv, 0.0f);
	AddTurbofanPod(m, Vector3(-0.19f, 0.060f, -0.025f), 0.034f, 0.145f, alu, 1.0f);
	AddTurbofanPod(m, Vector3( 0.19f, 0.060f, -0.025f), 0.034f, 0.145f, alu, 1.0f);

	// Swept horizontal tail + vertical fin
	m.add_tapered_wing(0.28f, 0.38f, 0.18f, 0.35f, 0.42f, 0.125f, 0.135f, 0.020f, 0.010f, Color(0.84f, 0.86f, 0.90f), 1.0f);
	AddSweptVerticalFin(m, 0.25f, 0.39f, 0.33f, 0.42f, 0.130f, 0.310f, 0.015f, 0.008f, liv, 0.0f);
	AddAircraftNavLights(m, 0.465f, 0.105f, 0.12f, true, 0.090f, -0.42f);
}

void BuildAircraftMesh_WidebodyTrijet(MeshData &m)
{
	// Widebody 3-engine airliner (DC-10 / MD-11 / L-1011 class)
	Color white(0.85f, 0.87f, 0.90f, 0.0f);
	Color alu(0.64f, 0.67f, 0.72f, 0.0f);
	Color glass(0.10f, 0.18f, 0.30f, 0.0f);
	Color liv = AirLivery(0.96f);

	AddTaperedFuselageZ(m, -0.47f, -0.30f, 0.100f, 0.126f, 0.015f, 0.015f, 0.084f, 0.084f, 14, white, 0.0f);
	AddTaperedFuselageZ(m, -0.30f,  0.26f, 0.126f, 0.126f, 0.084f, 0.084f, 0.084f, 0.084f, 14, white, 0.0f);
	AddTaperedFuselageZ(m,  0.26f,  0.47f, 0.126f, 0.142f, 0.084f, 0.084f, 0.016f, 0.018f, 14, white, 0.0f);
	m.add_box(Vector3(0.0f, 0.068f, -0.02f), Vector3(0.152f, 0.028f, 0.54f), alu, 1.0f);
	m.add_box(Vector3(0.0f, 0.118f, -0.02f), Vector3(0.172f, 0.028f, 0.56f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.160f, -0.33f), Vector3(0.105f, 0.036f, 0.068f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.150f, -0.02f), Vector3(0.170f, 0.022f, 0.44f), glass, 2.0f);

	// Broad widebody swept wings + 2 underwing turbofans
	m.add_tapered_wing(-0.10f, 0.12f, 0.52f, 0.09f, 0.19f, 0.090f, 0.114f, 0.036f, 0.015f, Color(0.70f, 0.73f, 0.78f), 1.0f);
	m.add_box(Vector3(-0.52f, 0.148f, 0.145f), Vector3(0.015f, 0.056f, 0.062f), liv, 0.0f);
	m.add_box(Vector3( 0.52f, 0.148f, 0.145f), Vector3(0.015f, 0.056f, 0.062f), liv, 0.0f);
	AddTurbofanPod(m, Vector3(-0.22f, 0.062f, -0.035f), 0.040f, 0.165f, alu, 1.0f);
	AddTurbofanPod(m, Vector3( 0.22f, 0.062f, -0.035f), 0.040f, 0.165f, alu, 1.0f);

	// 3rd jet engine integrated prominently into the vertical tail fin!
	m.add_tapered_wing(0.32f, 0.43f, 0.21f, 0.40f, 0.48f, 0.138f, 0.146f, 0.022f, 0.011f, Color(0.84f, 0.86f, 0.90f), 1.0f);
	AddSweptVerticalFin(m, 0.27f, 0.43f, 0.36f, 0.47f, 0.140f, 0.345f, 0.018f, 0.010f, liv, 0.0f);
	AddTurbofanPod(m, Vector3(0.0f, 0.228f, 0.345f), 0.040f, 0.195f, alu, 1.0f);
	AddAircraftNavLights(m, 0.525f, 0.114f, 0.135f, true, 0.100f, -0.47f);
}

void BuildAircraftMesh_WidebodyTwin(MeshData &m)
{
	// Long-haul high-bypass widebody twinjet (Boeing 777 / A330 / A350 class)
	Color white(0.86f, 0.88f, 0.92f, 0.0f);
	Color alu(0.66f, 0.70f, 0.75f, 0.0f);
	Color mask(0.09f, 0.14f, 0.22f, 0.0f);
	Color liv = AirLivery(0.96f);

	AddTaperedFuselageZ(m, -0.51f, -0.33f, 0.102f, 0.132f, 0.014f, 0.014f, 0.088f, 0.090f, 14, white, 0.0f);
	AddTaperedFuselageZ(m, -0.33f,  0.30f, 0.132f, 0.132f, 0.088f, 0.090f, 0.088f, 0.090f, 14, white, 0.0f);
	AddTaperedFuselageZ(m,  0.30f,  0.51f, 0.132f, 0.148f, 0.088f, 0.090f, 0.015f, 0.016f, 14, white, 0.0f);
	m.add_box(Vector3(0.0f, 0.070f, -0.02f), Vector3(0.160f, 0.028f, 0.60f), alu, 1.0f);
	m.add_box(Vector3(0.0f, 0.122f, -0.02f), Vector3(0.180f, 0.026f, 0.62f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.164f, -0.37f), Vector3(0.114f, 0.036f, 0.074f), mask, 2.0f);
	m.add_box(Vector3(0.0f, 0.156f, -0.02f), Vector3(0.178f, 0.022f, 0.50f), mask, 2.0f);

	// High-aspect swept raked wings + 2 oversized high-bypass turbofans
	m.add_tapered_wing(-0.11f, 0.13f, 0.56f, 0.12f, 0.22f, 0.092f, 0.120f, 0.036f, 0.014f, Color(0.72f, 0.75f, 0.80f), 1.0f);
	AddTurbofanPod(m, Vector3(-0.23f, 0.068f, -0.045f), 0.052f, 0.185f, liv, 0.0f);
	AddTurbofanPod(m, Vector3( 0.23f, 0.068f, -0.045f), 0.052f, 0.185f, liv, 0.0f);

	m.add_tapered_wing(0.35f, 0.46f, 0.22f, 0.43f, 0.51f, 0.144f, 0.154f, 0.022f, 0.011f, Color(0.84f, 0.86f, 0.90f), 1.0f);
	AddSweptVerticalFin(m, 0.30f, 0.47f, 0.40f, 0.51f, 0.145f, 0.365f, 0.017f, 0.009f, liv, 0.0f);
	AddAircraftNavLights(m, 0.565f, 0.120f, 0.165f, true, 0.100f, -0.51f);
}

void BuildAircraftMesh_JumboJet(MeshData &m)
{
	// Iconic Boeing 747 humped upper-deck 4-engine jumbo
	Color white(0.86f, 0.88f, 0.91f, 0.0f);
	Color alu(0.64f, 0.68f, 0.74f, 0.0f);
	Color glass(0.10f, 0.18f, 0.30f, 0.0f);
	Color liv = AirLivery(0.96f);

	// Wide lower deck
	AddTaperedFuselageZ(m, -0.54f, -0.35f, 0.102f, 0.132f, 0.015f, 0.015f, 0.092f, 0.088f, 14, white, 0.0f);
	AddTaperedFuselageZ(m, -0.35f,  0.32f, 0.132f, 0.132f, 0.092f, 0.088f, 0.092f, 0.088f, 14, white, 0.0f);
	AddTaperedFuselageZ(m,  0.32f,  0.54f, 0.132f, 0.148f, 0.092f, 0.088f, 0.015f, 0.016f, 14, white, 0.0f);

	// Unmistakable raised 747 upper-deck hump over the forward fuselage!
	AddTaperedFuselageZ(m, -0.40f, -0.26f, 0.175f, 0.212f, 0.028f, 0.022f, 0.072f, 0.056f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.26f, -0.02f, 0.212f, 0.212f, 0.072f, 0.056f, 0.072f, 0.056f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.02f,  0.10f, 0.212f, 0.165f, 0.072f, 0.056f, 0.052f, 0.032f, 10, white, 0.0f);
	m.add_box(Vector3(0.0f, 0.228f, -0.325f), Vector3(0.096f, 0.030f, 0.068f), glass, 2.0f); // upper-deck cockpit
	m.add_box(Vector3(0.0f, 0.222f, -0.16f), Vector3(0.148f, 0.018f, 0.20f), glass, 2.0f);   // upper cabin windows
	m.add_box(Vector3(0.0f, 0.125f, -0.02f), Vector3(0.188f, 0.028f, 0.66f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.155f,  0.00f), Vector3(0.186f, 0.020f, 0.54f), glass, 2.0f);   // lower cabin windows

	// Huge swept wings + 4 underwing turbofan pods
	m.add_tapered_wing(-0.12f, 0.14f, 0.60f, 0.15f, 0.26f, 0.090f, 0.116f, 0.038f, 0.015f, alu, 1.0f);
	m.add_box(Vector3(-0.60f, 0.148f, 0.20f), Vector3(0.015f, 0.054f, 0.060f), liv, 0.0f);
	m.add_box(Vector3( 0.60f, 0.148f, 0.20f), Vector3(0.015f, 0.054f, 0.060f), liv, 0.0f);
	AddTurbofanPod(m, Vector3(-0.22f, 0.062f, -0.055f), 0.042f, 0.165f, alu, 1.0f);
	AddTurbofanPod(m, Vector3( 0.22f, 0.062f, -0.055f), 0.042f, 0.165f, alu, 1.0f);
	AddTurbofanPod(m, Vector3(-0.40f, 0.072f,  0.055f), 0.038f, 0.150f, alu, 1.0f);
	AddTurbofanPod(m, Vector3( 0.40f, 0.072f,  0.055f), 0.038f, 0.150f, alu, 1.0f);

	m.add_tapered_wing(0.37f, 0.49f, 0.24f, 0.46f, 0.55f, 0.142f, 0.152f, 0.024f, 0.012f, white, 0.0f);
	AddSweptVerticalFin(m, 0.32f, 0.50f, 0.43f, 0.55f, 0.145f, 0.385f, 0.018f, 0.010f, liv, 0.0f);
	AddAircraftNavLights(m, 0.605f, 0.116f, 0.20f, true, 0.102f, -0.54f);
}

void BuildAircraftMesh_SuperJumbo(MeshData &m)
{
	// Full-length double-decker 4-engine A380 class (>=350 pax)
	Color white(0.87f, 0.89f, 0.92f, 0.0f);
	Color alu(0.66f, 0.70f, 0.75f, 0.0f);
	Color glass(0.10f, 0.18f, 0.30f, 0.0f);
	Color liv = AirLivery(0.96f);

	// Tall oval full-length double-deck fuselage!
	AddTaperedFuselageZ(m, -0.57f, -0.35f, 0.125f, 0.165f, 0.016f, 0.018f, 0.098f, 0.120f, 14, white, 0.0f);
	AddTaperedFuselageZ(m, -0.35f,  0.34f, 0.165f, 0.165f, 0.098f, 0.120f, 0.098f, 0.120f, 14, white, 0.0f);
	AddTaperedFuselageZ(m,  0.34f,  0.57f, 0.165f, 0.182f, 0.098f, 0.120f, 0.016f, 0.018f, 14, white, 0.0f);
	// Two full-length decks of cabin windows + lower-nose cockpit
	m.add_box(Vector3(0.0f, 0.135f, -0.01f), Vector3(0.200f, 0.022f, 0.64f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.168f, -0.01f), Vector3(0.200f, 0.018f, 0.62f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.215f, -0.01f), Vector3(0.194f, 0.018f, 0.60f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.162f, -0.43f), Vector3(0.118f, 0.038f, 0.075f), glass, 2.0f);

	// Massive broad wings + wingtip fences + 4 huge turbofans
	m.add_tapered_wing(-0.14f, 0.15f, 0.64f, 0.15f, 0.27f, 0.095f, 0.125f, 0.042f, 0.016f, alu, 1.0f);
	m.add_box(Vector3(-0.64f, 0.128f, 0.21f), Vector3(0.015f, 0.068f, 0.064f), liv, 0.0f);
	m.add_box(Vector3( 0.64f, 0.128f, 0.21f), Vector3(0.015f, 0.068f, 0.064f), liv, 0.0f);
	AddTurbofanPod(m, Vector3(-0.23f, 0.064f, -0.060f), 0.048f, 0.180f, alu, 1.0f);
	AddTurbofanPod(m, Vector3( 0.23f, 0.064f, -0.060f), 0.048f, 0.180f, alu, 1.0f);
	AddTurbofanPod(m, Vector3(-0.42f, 0.076f,  0.055f), 0.044f, 0.165f, alu, 1.0f);
	AddTurbofanPod(m, Vector3( 0.42f, 0.076f,  0.055f), 0.044f, 0.165f, alu, 1.0f);

	m.add_tapered_wing(0.40f, 0.52f, 0.26f, 0.48f, 0.58f, 0.172f, 0.182f, 0.025f, 0.012f, white, 0.0f);
	AddSweptVerticalFin(m, 0.34f, 0.53f, 0.46f, 0.58f, 0.175f, 0.425f, 0.020f, 0.011f, liv, 0.0f);
	AddAircraftNavLights(m, 0.645f, 0.125f, 0.21f, true, 0.125f, -0.57f);
}

void BuildAircraftMesh_LightCargoFreighter(MeshData &m)
{
	// High-wing boxy cargo plane (C-130 / ATR-F style: small freight or high-mail combi)
	Color cargo_grey(0.56f, 0.59f, 0.62f, 0.0f);
	Color dark_metal(0.32f, 0.35f, 0.39f, 0.0f);
	Color hazard_orange(0.92f, 0.46f, 0.12f, 0.0f);
	Color glass(0.10f, 0.18f, 0.28f, 0.0f);
	Color liv = AirLivery(0.94f);

	// Boxy flat-belly windowless cargo fuselage + upswept rear ramp!
	m.add_box(Vector3(0.0f, 0.100f, -0.02f), Vector3(0.145f, 0.125f, 0.44f), cargo_grey, 1.0f);
	AddTaperedFuselageZ(m, -0.35f, -0.24f, 0.088f, 0.104f, 0.018f, 0.018f, 0.068f, 0.062f, 10, cargo_grey, 1.0f);
	AddTaperedFuselageZ(m,  0.20f,  0.38f, 0.104f, 0.145f, 0.068f, 0.062f, 0.022f, 0.026f, 10, cargo_grey, 1.0f);
	// Reinforced cargo bay side doors & hazard stripe + NO cabin windows
	m.add_box(Vector3(0.0f, 0.095f, -0.02f), Vector3(0.151f, 0.024f, 0.42f), hazard_orange, 0.0f);
	m.add_box(Vector3(0.0f, 0.125f, -0.02f), Vector3(0.150f, 0.022f, 0.42f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.112f,  0.04f), Vector3(0.152f, 0.075f, 0.14f), dark_metal, 3.0f); // cargo door frame
	m.add_box(Vector3(0.0f, 0.132f, -0.265f), Vector3(0.102f, 0.036f, 0.062f), glass, 2.0f); // framed cockpit only
	// Side landing gear sponson pods
	m.add_box(Vector3(-0.080f, 0.048f, 0.01f), Vector3(0.038f, 0.046f, 0.18f), dark_metal, 3.0f);
	m.add_box(Vector3( 0.080f, 0.048f, 0.01f), Vector3(0.038f, 0.046f, 0.18f), dark_metal, 3.0f);

	// High shoulder-mounted wings + twin heavy turboprop engines
	m.add_tapered_wing(-0.12f, 0.05f, 0.45f, -0.07f, 0.05f, 0.162f, 0.166f, 0.030f, 0.016f, dark_metal, 1.0f);
	AddPropEnginePod(m, Vector3(-0.19f, 0.150f, -0.13f), 0.032f, 0.115f, 0.072f, liv);
	AddPropEnginePod(m, Vector3( 0.19f, 0.150f, -0.13f), 0.032f, 0.115f, 0.072f, liv);

	// Tall squared-off cargo tailplane & high vertical fin
	m.add_tapered_wing(0.28f, 0.37f, 0.18f, 0.30f, 0.37f, 0.145f, 0.150f, 0.020f, 0.012f, cargo_grey, 1.0f);
	AddSweptVerticalFin(m, 0.23f, 0.38f, 0.31f, 0.39f, 0.145f, 0.320f, 0.018f, 0.012f, liv, 0.0f);
	AddAircraftNavLights(m, 0.455f, 0.166f, -0.01f, true, 0.088f, -0.35f);
}

void BuildAircraftMesh_HeavyCargoFreighter(MeshData &m)
{
	// 4-engine heavy widebody freighter (747F / An-124 style: large freight refit or heavy combi)
	Color steel_grey(0.68f, 0.71f, 0.75f, 0.0f);
	Color dark_metal(0.30f, 0.33f, 0.38f, 0.0f);
	Color hazard_amber(0.95f, 0.56f, 0.12f, 0.0f);
	Color glass(0.10f, 0.18f, 0.30f, 0.0f);
	Color liv = AirLivery(0.95f);

	// Windowless muscular widebody freight hull
	AddTaperedFuselageZ(m, -0.52f, -0.33f, 0.105f, 0.135f, 0.018f, 0.018f, 0.095f, 0.092f, 14, steel_grey, 1.0f);
	AddTaperedFuselageZ(m, -0.33f,  0.30f, 0.135f, 0.135f, 0.095f, 0.092f, 0.095f, 0.092f, 14, steel_grey, 1.0f);
	AddTaperedFuselageZ(m,  0.30f,  0.52f, 0.135f, 0.155f, 0.095f, 0.092f, 0.018f, 0.020f, 14, steel_grey, 1.0f);
	// Raised forward freighter cockpit dome + hinged nose-visor seam + cargo hazard stripes
	AddTaperedFuselageZ(m, -0.38f, -0.14f, 0.185f, 0.215f, 0.032f, 0.024f, 0.072f, 0.052f, 12, steel_grey, 1.0f);
	m.add_box(Vector3(0.0f, 0.228f, -0.31f), Vector3(0.096f, 0.032f, 0.068f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.128f, -0.375f), Vector3(0.182f, 0.018f, 0.025f), dark_metal, 3.0f); // nose visor hinge
	m.add_box(Vector3(0.0f, 0.105f, -0.02f), Vector3(0.194f, 0.028f, 0.62f), hazard_amber, 0.0f);
	m.add_box(Vector3(0.0f, 0.136f, -0.02f), Vector3(0.192f, 0.026f, 0.62f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.135f,  0.10f), Vector3(0.196f, 0.095f, 0.18f), dark_metal, 3.0f); // aft side cargo door

	// Heavy swept wings + 4 turbofan pods
	m.add_tapered_wing(-0.11f, 0.14f, 0.58f, 0.13f, 0.24f, 0.092f, 0.116f, 0.040f, 0.016f, Color(0.56f, 0.60f, 0.66f), 1.0f);
	AddTurbofanPod(m, Vector3(-0.22f, 0.062f, -0.050f), 0.044f, 0.170f, dark_metal, 1.0f);
	AddTurbofanPod(m, Vector3( 0.22f, 0.062f, -0.050f), 0.044f, 0.170f, dark_metal, 1.0f);
	AddTurbofanPod(m, Vector3(-0.39f, 0.074f,  0.055f), 0.040f, 0.155f, dark_metal, 1.0f);
	AddTurbofanPod(m, Vector3( 0.39f, 0.074f,  0.055f), 0.040f, 0.155f, dark_metal, 1.0f);

	m.add_tapered_wing(0.35f, 0.47f, 0.23f, 0.44f, 0.53f, 0.148f, 0.156f, 0.024f, 0.012f, steel_grey, 1.0f);
	AddSweptVerticalFin(m, 0.30f, 0.48f, 0.41f, 0.53f, 0.150f, 0.380f, 0.020f, 0.012f, liv, 0.0f);
	AddAircraftNavLights(m, 0.585f, 0.116f, 0.185f, true, 0.105f, -0.52f);
}

void BuildAircraftMesh_SupersonicSST(MeshData &m)
{
	// Concorde-class supersonic airliner (needle droop-nose, ogival delta wing, 4 afterburners)
	Color white(0.90f, 0.91f, 0.93f, 0.0f);
	Color dark_ti(0.24f, 0.26f, 0.30f, 0.0f);
	Color glass(0.08f, 0.15f, 0.26f, 0.0f);
	Color glow(0.98f, 0.52f, 0.18f, 0.0f);
	Color liv = AirLivery(0.96f);

	// Ultra-long razor-slim needle fuselage + drooped Concorde nose!
	AddTaperedFuselageZ(m, -0.59f, -0.44f, 0.068f, 0.102f, 0.006f, 0.006f, 0.036f, 0.038f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.44f, -0.24f, 0.102f, 0.110f, 0.036f, 0.038f, 0.050f, 0.052f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.24f,  0.34f, 0.110f, 0.110f, 0.050f, 0.052f, 0.050f, 0.052f, 12, white, 0.0f);
	AddTaperedFuselageZ(m,  0.34f,  0.57f, 0.110f, 0.114f, 0.050f, 0.052f, 0.006f, 0.006f, 12, white, 0.0f);
	m.add_box(Vector3(0.0f, 0.108f,  0.02f), Vector3(0.104f, 0.018f, 0.62f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.132f, -0.35f), Vector3(0.062f, 0.026f, 0.075f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.128f,  0.02f), Vector3(0.102f, 0.014f, 0.50f), glass, 2.0f);

	// Iconic swept DELTA wing (NO separate horizontal tailplane!)
	m.add_tapered_wing(-0.18f, 0.44f, 0.35f, 0.28f, 0.46f, 0.085f, 0.082f, 0.024f, 0.010f, white, 0.0f);

	// 4 paired rectangular underwing afterburner engine nacelles
	for (float side : { -1.0f, 1.0f }) {
		m.add_box(Vector3(side * 0.125f, 0.065f, 0.31f), Vector3(0.068f, 0.036f, 0.22f), dark_ti, 1.0f);
		m.add_box(Vector3(side * 0.108f, 0.065f, 0.425f), Vector3(0.024f, 0.024f, 0.018f), glow, 5.0f);
		m.add_box(Vector3(side * 0.142f, 0.065f, 0.425f), Vector3(0.024f, 0.024f, 0.018f), glow, 5.0f);
	}

	AddSweptVerticalFin(m, 0.26f, 0.52f, 0.43f, 0.56f, 0.115f, 0.295f, 0.014f, 0.006f, liv, 0.0f);
	AddAircraftNavLights(m, 0.355f, 0.082f, 0.37f, true, 0.068f, -0.59f);
}

void BuildAircraftMesh_SupersonicHeavy(MeshData &m)
{
	// Futuristic heavy/high-cargo supersonic SST (XB-70 / Tu-144 canard + twin canted tail fins!)
	Color off_white(0.84f, 0.85f, 0.88f, 0.0f);
	Color dark_ti(0.20f, 0.22f, 0.26f, 0.0f);
	Color glass(0.08f, 0.16f, 0.28f, 0.0f);
	Color glow(0.32f, 0.82f, 1.0f, 0.0f); // crisp Mach-3 blue-white afterburner core
	Color liv = AirLivery(0.96f);

	AddTaperedFuselageZ(m, -0.60f, -0.34f, 0.076f, 0.118f, 0.007f, 0.007f, 0.056f, 0.058f, 12, off_white, 0.0f);
	AddTaperedFuselageZ(m, -0.34f,  0.34f, 0.118f, 0.118f, 0.056f, 0.058f, 0.062f, 0.058f, 12, off_white, 0.0f);
	AddTaperedFuselageZ(m,  0.34f,  0.58f, 0.118f, 0.120f, 0.062f, 0.058f, 0.018f, 0.016f, 12, dark_ti, 1.0f);
	m.add_box(Vector3(0.0f, 0.082f,  0.04f), Vector3(0.118f, 0.022f, 0.68f), dark_ti, 1.0f);
	m.add_box(Vector3(0.0f, 0.118f, -0.02f), Vector3(0.126f, 0.022f, 0.64f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.146f, -0.36f), Vector3(0.074f, 0.028f, 0.078f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.138f,  0.00f), Vector3(0.122f, 0.016f, 0.44f), glass, 2.0f);

	// Distinctive forward CANARD winglets near the nose!
	m.add_tapered_wing(-0.42f, -0.35f, 0.13f, -0.38f, -0.33f, 0.118f, 0.122f, 0.014f, 0.008f, liv, 0.0f);

	// Broad cranked-arrow supersonic delta wing + downturned wingtip plates
	m.add_tapered_wing(-0.16f, 0.45f, 0.42f, 0.25f, 0.46f, 0.092f, 0.082f, 0.026f, 0.010f, off_white, 0.0f);
	m.add_box(Vector3(-0.42f, 0.068f, 0.355f), Vector3(0.014f, 0.040f, 0.14f), liv, 0.0f);
	m.add_box(Vector3( 0.42f, 0.068f, 0.355f), Vector3(0.014f, 0.040f, 0.14f), liv, 0.0f);

	// Heavy underwing quad-duct afterburners
	for (float side : { -1.0f, 1.0f }) {
		m.add_box(Vector3(side * 0.14f, 0.070f, 0.30f), Vector3(0.082f, 0.042f, 0.25f), dark_ti, 1.0f);
		m.add_box(Vector3(side * 0.120f, 0.070f, 0.43f), Vector3(0.028f, 0.026f, 0.020f), glow, 5.0f);
		m.add_box(Vector3(side * 0.160f, 0.070f, 0.43f), Vector3(0.028f, 0.026f, 0.020f), glow, 5.0f);
	}

	// Twin canted vertical tail fins!
	AddCantedVerticalFin(m, -1.0f, -0.052f, -0.088f, 0.30f, 0.47f, 0.38f, 0.49f, 0.118f, 0.265f, 0.008f, liv, 0.0f);
	AddCantedVerticalFin(m,  1.0f,  0.052f,  0.088f, 0.30f, 0.47f, 0.38f, 0.49f, 0.118f, 0.265f, 0.008f, liv, 0.0f);
	AddAircraftNavLights(m, 0.425f, 0.082f, 0.36f, true, 0.076f, -0.60f);
}

void BuildAircraftMesh_LightHelicopter(MeshData &m)
{
	// Classic skid-mounted light helicopter (Tricario / Powernaut)
	Color metal(0.55f, 0.58f, 0.62f, 0.0f);
	Color skid(0.14f, 0.14f, 0.16f, 0.0f);
	Color glass(0.12f, 0.24f, 0.36f, 0.0f);
	Color liv = AirLivery(0.95f);

	m.add_box(Vector3(-0.085f, 0.018f, -0.03f), Vector3(0.022f, 0.022f, 0.34f), skid, 3.0f);
	m.add_box(Vector3( 0.085f, 0.018f, -0.03f), Vector3(0.022f, 0.022f, 0.34f), skid, 3.0f);
	m.add_beam(Vector3(-0.085f, 0.02f, -0.10f), Vector3(-0.06f, 0.08f, -0.10f), 0.018f, 0.018f, metal, 1.0f);
	m.add_beam(Vector3( 0.085f, 0.02f, -0.10f), Vector3( 0.06f, 0.08f, -0.10f), 0.018f, 0.018f, metal, 1.0f);
	m.add_beam(Vector3(-0.085f, 0.02f,  0.06f), Vector3(-0.06f, 0.08f,  0.06f), 0.018f, 0.018f, metal, 1.0f);
	m.add_beam(Vector3( 0.085f, 0.02f,  0.06f), Vector3( 0.06f, 0.08f,  0.06f), 0.018f, 0.018f, metal, 1.0f);

	AddTaperedFuselageZ(m, -0.21f,  0.11f, 0.125f, 0.125f, 0.065f, 0.062f, 0.095f, 0.082f, 12, liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.145f, -0.165f), Vector3(0.165f, 0.085f, 0.095f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.215f, -0.01f), Vector3(0.11f, 0.045f, 0.18f), metal, 1.0f);
	m.add_box(Vector3(0.0f, 0.135f,  0.24f), Vector3(0.055f, 0.055f, 0.28f), AirLivery(0.90f), 0.0f);
	AddSweptVerticalFin(m, 0.34f, 0.40f, 0.37f, 0.42f, 0.145f, 0.265f, 0.014f, 0.008f, MatColor(0.96f, 0.82f, 0.18f), 0.0f);
	m.add_box(Vector3(0.028f, 0.21f, 0.39f), Vector3(0.018f, 0.09f, 0.018f), metal, 1.0f);
	m.add_box(Vector3(0.0f, 0.085f, -0.215f), Vector3(0.03f, 0.025f, 0.015f), MatColor(1.0f, 0.94f, 0.70f), 5.0f);
}

void BuildAircraftMesh_HeavyHelicopter(MeshData &m)
{
	// Fast twin-turbine sponson/stub-wing heavy helicopter (Guru X2 Helicopter)
	Color dark_metal(0.32f, 0.35f, 0.40f, 0.0f);
	Color white(0.84f, 0.86f, 0.90f, 0.0f);
	Color glass(0.10f, 0.20f, 0.32f, 0.0f);
	Color tire(0.14f, 0.14f, 0.16f, 0.0f);
	Color liv = AirLivery(0.96f);

	// Longer sleek fuselage + dual window band + cockpit glass
	AddTaperedFuselageZ(m, -0.32f, -0.18f, 0.115f, 0.138f, 0.022f, 0.020f, 0.095f, 0.086f, 12, white, 0.0f);
	AddTaperedFuselageZ(m, -0.18f,  0.16f, 0.138f, 0.138f, 0.095f, 0.086f, 0.092f, 0.084f, 12, white, 0.0f);
	AddTaperedFuselageZ(m,  0.16f,  0.34f, 0.138f, 0.155f, 0.092f, 0.084f, 0.032f, 0.036f, 12, liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.125f, -0.02f), Vector3(0.194f, 0.032f, 0.38f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.168f, -0.225f), Vector3(0.145f, 0.056f, 0.095f), glass, 2.0f);
	m.add_box(Vector3(0.0f, 0.160f, -0.01f), Vector3(0.192f, 0.026f, 0.28f), glass, 2.0f);

	// Side sponson fuel pods + stub wings + wheeled gear!
	m.add_box(Vector3(-0.145f, 0.072f, 0.00f), Vector3(0.095f, 0.052f, 0.24f), dark_metal, 1.0f);
	m.add_box(Vector3( 0.145f, 0.072f, 0.00f), Vector3(0.095f, 0.052f, 0.24f), dark_metal, 1.0f);
	m.add_tapered_wing(-0.08f, 0.02f, 0.28f, -0.05f, 0.02f, 0.125f, 0.128f, 0.020f, 0.010f, liv, 0.0f);
	m.add_box(Vector3(-0.135f, 0.028f, 0.04f), Vector3(0.028f, 0.046f, 0.048f), tire, 3.0f);
	m.add_box(Vector3( 0.135f, 0.028f, 0.04f), Vector3(0.028f, 0.046f, 0.048f), tire, 3.0f);
	m.add_box(Vector3( 0.0f, 0.024f, -0.25f), Vector3(0.024f, 0.036f, 0.038f), tire, 3.0f);

	// Twin overhead turbine nacelles + swept shrouded tail fin
	AddTaperedFuselageZ(m, -0.10f, 0.14f, 0.222f, 0.222f, 0.042f, 0.034f, 0.036f, 0.030f, 10, dark_metal, 1.0f);
	m.add_box(Vector3(-0.055f, 0.222f, 0.01f), Vector3(0.042f, 0.046f, 0.21f), dark_metal, 1.0f);
	m.add_box(Vector3( 0.055f, 0.222f, 0.01f), Vector3(0.042f, 0.046f, 0.21f), dark_metal, 1.0f);
	m.add_tapered_wing(0.32f, 0.39f, 0.15f, 0.35f, 0.40f, 0.158f, 0.160f, 0.016f, 0.010f, liv, 0.0f);
	AddSweptVerticalFin(m, 0.31f, 0.41f, 0.36f, 0.45f, 0.155f, 0.305f, 0.018f, 0.010f, liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.235f, 0.40f), Vector3(0.042f, 0.068f, 0.068f), dark_metal, 3.0f); // fenestron ring
	AddAircraftNavLights(m, 0.285f, 0.128f, -0.015f, true, 0.115f, -0.32f);
}

} // namespace

void BuildAircraftMeshes(
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DAircraftKind::Count)> &out_meshes)
{
	auto build_one = [&](Godot3DAircraftKind kind, auto &&builder) {
		MeshData m;
		builder(m);
		out_meshes[static_cast<size_t>(kind)] = m.build_mesh();
	};

	build_one(Godot3DAircraftKind::LightProp,           BuildAircraftMesh_LightProp);
	build_one(Godot3DAircraftKind::HeavyPropliner,      BuildAircraftMesh_HeavyPropliner);
	build_one(Godot3DAircraftKind::RegionalJet,         BuildAircraftMesh_RegionalJet);
	build_one(Godot3DAircraftKind::NarrowbodyJet,       BuildAircraftMesh_NarrowbodyJet);
	build_one(Godot3DAircraftKind::WidebodyTrijet,      BuildAircraftMesh_WidebodyTrijet);
	build_one(Godot3DAircraftKind::WidebodyTwin,        BuildAircraftMesh_WidebodyTwin);
	build_one(Godot3DAircraftKind::JumboJet,            BuildAircraftMesh_JumboJet);
	build_one(Godot3DAircraftKind::SuperJumbo,          BuildAircraftMesh_SuperJumbo);
	build_one(Godot3DAircraftKind::LightCargoFreighter, BuildAircraftMesh_LightCargoFreighter);
	build_one(Godot3DAircraftKind::HeavyCargoFreighter, BuildAircraftMesh_HeavyCargoFreighter);
	build_one(Godot3DAircraftKind::SupersonicSST,       BuildAircraftMesh_SupersonicSST);
	build_one(Godot3DAircraftKind::SupersonicHeavy,     BuildAircraftMesh_SupersonicHeavy);
	build_one(Godot3DAircraftKind::LightHelicopter,     BuildAircraftMesh_LightHelicopter);
	build_one(Godot3DAircraftKind::HeavyHelicopter,     BuildAircraftMesh_HeavyHelicopter);
}
