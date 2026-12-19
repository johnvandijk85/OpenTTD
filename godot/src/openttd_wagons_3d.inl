// Detailed 3D Procedural Train Wagon Meshes for OpenTTD Godot Port
// Included by godot/src/openttd_world_3d.cpp inside the anonymous namespace after MeshData.

namespace {

void AddWagonEndLadder(MeshData &m, float side_x, float z_face, float z_out_sign, float y_bot, float y_top, const Color &col)
{
	float h = y_top - y_bot;
	if (h < 0.03f) return;
	float cy = (y_bot + y_top) * 0.5f;
	float lz = z_face + z_out_sign * 0.008f;
	for (float dx : {-0.022f, 0.022f}) {
		m.add_box(Vector3(side_x + dx, cy, lz), Vector3(0.005f, h, 0.005f), col, 1.0f);
	}
	int rungs = std::max(3, static_cast<int>(h / 0.036f));
	for (int i = 0; i <= rungs; i++) {
		float ry = y_bot + 0.010f + (h - 0.020f) * (static_cast<float>(i) / static_cast<float>(rungs));
		m.add_box(Vector3(side_x, ry, lz), Vector3(0.044f, 0.004f, 0.004f), col, 1.0f);
	}
}

void AddWagonGrabIrons(MeshData &m, float half_w, float half_l, float y_lo, float y_hi, const Color &col)
{
	float cy = (y_lo + y_hi) * 0.5f;
	float h = y_hi - y_lo;
	for (float sx : {-1.0f, 1.0f}) {
		for (float sz : {-1.0f, 1.0f}) {
			float gx = sx * (half_w + 0.005f);
			float gz = sz * (half_l - 0.018f);
			m.add_box(Vector3(gx, cy, gz), Vector3(0.004f, h, 0.004f), col, 1.0f);
			m.add_box(Vector3(gx - sx * 0.003f, y_lo, gz), Vector3(0.008f, 0.004f, 0.004f), col, 1.0f);
			m.add_box(Vector3(gx - sx * 0.003f, y_hi, gz), Vector3(0.008f, 0.004f, 0.004f), col, 1.0f);
		}
	}
}

void AddWagonBrakeWheel(MeshData &m, float z_face, float z_out_sign, float y_center, const Color &col)
{
	float wz = z_face + z_out_sign * 0.016f;
	m.add_box(Vector3(0.068f, y_center - 0.022f, z_face + z_out_sign * 0.008f), Vector3(0.006f, 0.056f, 0.006f), col, 1.0f);
	m.add_cylinder_h(Vector3(0.068f, y_center, z_face + z_out_sign * 0.004f), Vector3(0.068f, y_center, wz + z_out_sign * 0.004f),
		0.005f, 6, col, 1.0f, 0.0f);
	// Octagonal wheel rim ring built from 6 perimeter bars + hub boss + ratchet pawl
	const float r = 0.020f;
	for (int i = 0; i < 6; i++) {
		float a0 = (2.0f * kPi * static_cast<float>(i)) / 6.0f;
		float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / 6.0f;
		Vector3 p0(0.068f + std::cos(a0) * r, y_center + std::sin(a0) * r, wz);
		Vector3 p1(0.068f + std::cos(a1) * r, y_center + std::sin(a1) * r, wz);
		m.add_beam(p0, p1, 0.005f, 0.004f, col, 1.0f);
	}
	m.add_box(Vector3(0.068f, y_center, wz), Vector3(r * 1.9f, 0.004f, 0.004f), col, 1.0f);
	m.add_box(Vector3(0.068f, y_center, wz), Vector3(0.004f, r * 1.9f, 0.004f), col, 1.0f);
	m.add_box(Vector3(0.068f, y_center, wz + z_out_sign * 0.003f), Vector3(0.008f, 0.008f, 0.005f), ShadeCol(col, 0.72f), 3.0f);
	m.add_box(Vector3(0.068f + 0.011f, y_center - 0.013f, wz - z_out_sign * 0.002f), Vector3(0.005f, 0.010f, 0.005f), ShadeCol(col, 0.65f), 3.0f);
}

// Low-poly faceted heightfield pile seated inside hopper walls — crisp angular ore/coal/grain facets
void AddWagonFacetedPile(MeshData &m, float base_y, float w, float d, float ridge_h,
	const Color &col, float mat_id, uint32_t seed, float jaggedness)
{
	constexpr int kNx = 5;
	constexpr int kNz = 7;
	float hgrid[kNx][kNz];
	for (int ix = 0; ix < kNx; ix++) {
		float u = static_cast<float>(ix) / static_cast<float>(kNx - 1);
		float ux = u * 2.0f - 1.0f;
		float ex = std::max(0.0f, 1.0f - ux * ux);
		for (int iz = 0; iz < kNz; iz++) {
			float v = static_cast<float>(iz) / static_cast<float>(kNz - 1);
			float vz = v * 2.0f - 1.0f;
			float ez = std::max(0.0f, 1.0f - vz * vz * 0.88f);
			uint32_t h = seed * 747796405u + static_cast<uint32_t>(ix * 31 + iz * 17) * 2891336453u;
			h ^= h >> 13;
			float n = (static_cast<float>(h & 255u) / 255.0f) * 2.0f - 1.0f;
			float profile = std::pow(ex, 0.72f) * std::pow(ez, 0.52f);
			float bump = (ix == 0 || ix == kNx - 1 || iz == 0 || iz == kNz - 1) ? 0.0f : n * jaggedness * 0.28f;
			hgrid[ix][iz] = base_y + std::max(0.0f, ridge_h * (profile + bump));
		}
	}

	auto pt = [&](int ix, int iz) -> Vector3 {
		float u = static_cast<float>(ix) / static_cast<float>(kNx - 1) - 0.5f;
		float v = static_cast<float>(iz) / static_cast<float>(kNz - 1) - 0.5f;
		return Vector3(u * w, hgrid[ix][iz], v * d);
	};

	for (int ix = 0; ix < kNx - 1; ix++) {
		for (int iz = 0; iz < kNz - 1; iz++) {
			Vector3 p00 = pt(ix, iz);
			Vector3 p10 = pt(ix + 1, iz);
			Vector3 p11 = pt(ix + 1, iz + 1);
			Vector3 p01 = pt(ix, iz + 1);
			uint32_t h = seed * 1664525u + static_cast<uint32_t>(ix * 13 + iz * 37) * 1013904223u;
			float s0 = 0.80f + static_cast<float>((h >> 4) & 31u) * (0.36f / 31.0f);
			float s1 = 0.80f + static_cast<float>((h >> 12) & 31u) * (0.36f / 31.0f);
			float u0 = static_cast<float>(ix) * 0.14f, u1 = static_cast<float>(ix + 1) * 0.14f;
			float v0 = static_cast<float>(iz) * 0.14f, v1 = static_cast<float>(iz + 1) * 0.14f;
			m.add_tri_facing(p00, p10, p11, Vector3(0.0f, 1.0f, 0.0f), ShadeCol(col, s0),
				Vector2(u0, v0), Vector2(u1, v0), Vector2(u1, v1), mat_id, 0.3f);
			m.add_tri_facing(p00, p11, p01, Vector3(0.0f, 1.0f, 0.0f), ShadeCol(col, s1),
				Vector2(u0, v0), Vector2(u1, v1), Vector2(u0, v1), mat_id, 0.3f);
		}
	}
	// Outer skirt edges drop down into hopper interior so no gap shows from low angles
	float skirt_y = base_y - 0.025f;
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
}

void AddWagonOreChunk(MeshData &m, const Vector3 &center, float sx, float sy, float sz, const Color &col, float mat_id, uint32_t seed)
{
	// Crisp low-poly octahedral mineral boulder (8 tris)
	auto j = [&](uint32_t k) -> float {
		uint32_t h = (seed ^ (k * 2654435761u)) * 1597334677u;
		return 0.78f + static_cast<float>((h >> 16) & 63u) * (0.44f / 63.0f);
	};
	Vector3 top(center.x + (j(1) - 1.0f) * sx * 0.6f, center.y + sy * j(2), center.z + (j(3) - 1.0f) * sz * 0.6f);
	Vector3 bot(center.x, center.y - sy * 0.55f, center.z);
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

// Curved waist stripe wrapped tightly along cylinder left/right equator (no protruding box corners!)
void AddTankerWaistStripe(MeshData &m, float cy, float cyl_r, float cyl_len, const Color &col, float mat_id = 0.0f)
{
	float r = cyl_r + 0.0028f;
	float z0 = -cyl_len * 0.46f;
	float z1 = cyl_len * 0.46f;
	constexpr float kHalfArc = 0.24f; // ~±14 deg band around equator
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

// Curved cambered roof shell along Z so passenger/mail/boxcars look sleek instead of sharp slabs
void AddCamberedWagonRoof(MeshData &m, float base_y, float width, float length, float arch_h,
	const Color &col, float mat_id, float detail_var = 0.0f)
{
	constexpr int kSegs = 6;
	float z0 = -length * 0.5f;
	float z1 = length * 0.5f;
	float hw = width * 0.5f;
	auto surf_pt = [&](int i, float z) -> Vector3 {
		float f = static_cast<float>(i) / static_cast<float>(kSegs);
		float x = -hw + width * f;
		float t = f * 2.0f - 1.0f;
		float y = base_y + arch_h * std::max(0.0f, 1.0f - t * t);
		return Vector3(x, y, z);
	};
	auto surf_n = [&](int i) -> Vector3 {
		float f = static_cast<float>(i) / static_cast<float>(kSegs);
		float t = f * 2.0f - 1.0f;
		float dy_dx = -2.0f * arch_h * t / std::max(hw, 0.01f);
		return Vector3(-dy_dx, 1.0f, 0.0f).normalized();
	};
	for (int i = 0; i < kSegs; i++) {
		Vector3 a0 = surf_pt(i, z0), a1 = surf_pt(i + 1, z0);
		Vector3 b0 = surf_pt(i, z1), b1 = surf_pt(i + 1, z1);
		Vector3 na = surf_n(i), nb = surf_n(i + 1);
		m.add_quad_smooth(a0, a1, b1, b0, na, nb, nb, na, (na + nb).normalized(), col,
			Vector2(static_cast<float>(i) * 0.06f, 0.0f), Vector2(static_cast<float>(i + 1) * 0.06f, 0.0f),
			Vector2(static_cast<float>(i + 1) * 0.06f, length), Vector2(static_cast<float>(i) * 0.06f, length), mat_id, detail_var);
		// End gable caps
		Vector3 mid_f(0.0f, base_y, z0);
		Vector3 mid_b(0.0f, base_y, z1);
		m.add_tri_facing(mid_f, a1, a0, Vector3(0.0f, 0.0f, -1.0f), ShadeCol(col, 0.86f),
			Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.05f), mat_id, detail_var);
		m.add_tri_facing(mid_b, b0, b1, Vector3(0.0f, 0.0f, 1.0f), ShadeCol(col, 0.84f),
			Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.05f), mat_id, detail_var);
	}
}

void AddWagonGangwayEnd(MeshData &m, float z_end, float z_sign, const Color &rubber_col, const Color &steel_col, const Color &marker_col)
{
	float gz = z_end + z_sign * 0.014f;
	m.add_box(Vector3(0.0f, 0.178f, gz), Vector3(0.132f, 0.192f, 0.024f), rubber_col, 3.0f);
	// Accordion bellows ribs
	for (float dz : {-0.007f, 0.004f}) {
		m.add_box(Vector3(0.0f, 0.178f, gz + z_sign * dz), Vector3(0.138f, 0.196f, 0.005f), ShadeCol(rubber_col, 0.78f), 3.0f);
	}
	// Steel diaphragm end faceplate + tiny unlit ruby end-marker roundels
	m.add_box(Vector3(0.0f, 0.178f, gz + z_sign * 0.012f), Vector3(0.120f, 0.184f, 0.005f), steel_col, 1.0f);
	m.add_box(Vector3(0.0f, 0.058f, z_end + z_sign * 0.018f), Vector3(0.030f, 0.020f, 0.020f), steel_col, 1.0f);
	for (float sx : {-0.088f, 0.088f}) {
		m.add_box(Vector3(sx, 0.122f, z_end + z_sign * 0.004f), Vector3(0.016f, 0.016f, 0.010f), steel_col, 1.0f);
		m.add_box(Vector3(sx, 0.122f, z_end + z_sign * 0.008f), Vector3(0.010f, 0.010f, 0.006f), marker_col, 0.0f);
	}
}

void AddWagonWoodenChock(MeshData &m, float cx, float base_y, float cz, float half_z, float h, const Color &wood_col)
{
	m.add_box(Vector3(cx, base_y + h * 0.5f, cz - half_z), Vector3(0.165f, h, 0.016f), wood_col, 4.0f);
	m.add_box(Vector3(cx, base_y + h * 0.5f, cz + half_z), Vector3(0.165f, h, 0.016f), wood_col, 4.0f);
}

void AddBogieTruck(MeshData &m, float bz, float width, const Color &iron, const Color &steel, const Color &spring_col)
{
	float wheel_r = 0.032f;
	float axle_spread = 0.040f;
	float track_w = width - 0.010f;
	float half_tw = track_w * 0.5f;

	// Twin steel flanged wheelsets (bottom seated at y = 0.0)
	for (float dz : {-axle_spread, axle_spread}) {
		m.add_wheel_axle(Vector3(0.0f, wheel_r, bz + dz), track_w, wheel_r, 0.018f, iron, steel, 1.0f, 1.0f);
		// Subtle inner wheel flanges for crisp rail silhouette
		for (float sx : {-1.0f, 1.0f}) {
			m.add_cylinder_h(
				Vector3(sx * (half_tw - 0.021f), wheel_r, bz + dz),
				Vector3(sx * (half_tw - 0.017f), wheel_r, bz + dz),
				wheel_r + 0.005f, 12, steel, 1.0f, 0.0f);
		}
	}

	// Transverse bolster beam + center pivot pin
	m.add_box(Vector3(0.0f, 0.046f, bz), Vector3(width - 0.012f, 0.020f, 0.034f), iron, 3.0f);
	// Cast-iron side frames, journal axle boxes, coil spring nests, and brake beams
	for (float sx : {-1.0f, 1.0f}) {
		float fx = sx * (half_tw + 0.005f);
		m.add_box(Vector3(fx, 0.044f, bz), Vector3(0.012f, 0.018f, axle_spread * 2.0f + 0.056f), iron, 3.0f);
		m.add_box(Vector3(fx, 0.024f, bz), Vector3(0.010f, 0.010f, axle_spread * 1.4f + 0.016f), ShadeCol(iron, 0.85f), 3.0f);
		// Diagonal sideframe cheek trusses
		m.add_beam(Vector3(fx, 0.024f, bz - 0.018f), Vector3(fx, 0.046f, bz - axle_spread), 0.008f, 0.008f, iron, 3.0f);
		m.add_beam(Vector3(fx, 0.024f, bz + 0.018f), Vector3(fx, 0.046f, bz + axle_spread), 0.008f, 0.008f, iron, 3.0f);
		// Twin coil spring pack in central bolster pocket
		for (float sz : {-0.010f, 0.010f}) {
			m.add_prism_cone(Vector3(fx + sx * 0.002f, 0.026f, bz + sz), 0.007f, 0.007f, 0.020f, 5, spring_col, 3.0f);
		}
		// Journal axle boxes protruding over wheel hubs w/ bolted grease-lid caps
		for (float dz : {-axle_spread, axle_spread}) {
			float abx = fx + sx * 0.005f;
			m.add_box(Vector3(abx, wheel_r, bz + dz), Vector3(0.012f, 0.022f, 0.022f), ShadeCol(iron, 1.18f), 3.0f);
			m.add_box(Vector3(abx + sx * 0.007f, wheel_r, bz + dz), Vector3(0.004f, 0.014f, 0.014f), ShadeCol(spring_col, 0.90f), 3.0f);
			m.add_box(Vector3(abx + sx * 0.009f, wheel_r + 0.004f, bz + dz), Vector3(0.003f, 0.004f, 0.008f), steel, 1.0f);
		}
	}
	// Brake shoe beams tucked between axles
	m.add_box(Vector3(0.0f, 0.030f, bz - 0.010f), Vector3(track_w - 0.008f, 0.008f, 0.008f), ShadeCol(iron, 0.9f), 3.0f);
	m.add_box(Vector3(0.0f, 0.030f, bz + 0.010f), Vector3(track_w - 0.008f, 0.008f, 0.008f), ShadeCol(iron, 0.9f), 3.0f);
}

} // namespace

void AddWagonChassis(MeshData &m, float length = 0.56f, float width = 0.23f, float bed_h = 0.024f, bool end_buffers = true)
{
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color dark_iron(0.11f, 0.11f, 0.13f, 0.0f);
	Color steel(0.60f, 0.62f, 0.67f, 0.0f);
	Color spring_col(0.28f, 0.23f, 0.20f, 0.0f);
	Color buffer_red(0.72f, 0.17f, 0.14f, 0.0f);

	float deck_top = 0.052f + bed_h;
	float sill_bot = 0.064f;
	float sill_h = std::max(0.008f, deck_top - sill_bot);
	float sill_cy = sill_bot + sill_h * 0.5f;

	// Twin-axle detailed freight/passenger bogies (wheel bottom y = 0.0, top y = 0.064)
	float bog_z = length * 0.315f;
	AddBogieTruck(m, -bog_z, width, iron, steel, spring_col);
	AddBogieTruck(m,  bog_z, width, iron, steel, spring_col);

	// Upper chassis deck sill (sits cleanly above y=0.064 wheel tops)
	m.add_box(Vector3(0.0f, sill_cy, 0.0f), Vector3(width, sill_h, length), iron, 3.0f);
	// Narrow center fishbelly spine between wheels & truss rod tie bar
	m.add_box(Vector3(0.0f, 0.052f, 0.0f), Vector3(0.088f, 0.024f, length * 0.90f), dark_iron, 3.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.062f, 0.044f, 0.0f), Vector3(0.005f, 0.005f, length * 0.36f), steel, 1.0f);
	}
	// Underframe air-brake cylinder & auxiliary reservoir between bogies
	m.add_cylinder_h(Vector3(-0.072f, 0.050f, -0.024f), Vector3(-0.072f, 0.050f, 0.036f), 0.014f, 12, dark_iron, 3.0f);
	m.add_cylinder_h(Vector3( 0.068f, 0.050f, -0.020f), Vector3( 0.068f, 0.050f, 0.032f), 0.012f, 12, ShadeCol(iron, 1.15f), 3.0f);

	// Side sill rub-rails + subtle lower rust/brake-dust weathering band
	Color rust_dust(0.28f, 0.21f, 0.16f, 0.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (width * 0.5f + 0.002f), sill_cy, 0.0f), Vector3(0.005f, sill_h * 0.72f, length * 0.96f), ShadeCol(iron, 1.25f), 3.0f);
		m.add_box(Vector3(sx * (width * 0.5f + 0.003f), sill_bot + 0.003f, 0.0f), Vector3(0.004f, 0.005f, length * 0.94f), rust_dust, 3.0f);
	}

	if (end_buffers) {
		float bz = length * 0.5f + 0.009f;
		Color refl_amber(0.92f, 0.62f, 0.14f, 0.0f);
		Color refl_white(0.90f, 0.90f, 0.88f, 0.0f);
		for (float sz : {-1.0f, 1.0f}) {
			// Crimson end buffer beam w/ painted hazard corner end-stripes & reflector tabs
			m.add_box(Vector3(0.0f, 0.062f, sz * bz), Vector3(width + 0.008f, 0.026f, 0.016f), buffer_red, 0.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * (width * 0.5f - 0.006f), 0.062f, sz * (bz + 0.0085f)), Vector3(0.014f, 0.022f, 0.003f), refl_white, 0.0f);
				m.add_box(Vector3(sx * (width * 0.5f + 0.0045f), 0.062f, sz * bz), Vector3(0.003f, 0.009f, 0.012f), refl_amber, 0.0f);
			}
			// Twin cylindrical sprung buffers w/ round contact plates
			for (float bx : {-0.078f, 0.078f}) {
				m.add_cylinder_h(Vector3(bx, 0.062f, sz * (bz + 0.006f)), Vector3(bx, 0.062f, sz * (bz + 0.022f)), 0.009f, 12, dark_iron, 3.0f);
				m.add_cylinder_h(Vector3(bx, 0.062f, sz * (bz + 0.021f)), Vector3(bx, 0.062f, sz * (bz + 0.025f)), 0.015f, 12, steel, 1.0f);
			}
			// Central knuckle/hook coupler w/ locking pin cap + dangling rubber air hose & gladhand
			m.add_box(Vector3(0.0f, 0.058f, sz * (bz + 0.014f)), Vector3(0.026f, 0.018f, 0.020f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.058f, sz * (bz + 0.024f)), Vector3(0.018f, 0.022f, 0.010f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.072f, sz * (bz + 0.022f)), Vector3(0.007f, 0.010f, 0.007f), refl_amber, 1.0f);
			m.add_beam(Vector3(-0.032f, 0.054f, sz * (bz + 0.008f)), Vector3(-0.026f, 0.028f, sz * (bz + 0.018f)), 0.006f, 0.006f, dark_iron, 3.0f);
			m.add_box(Vector3(-0.026f, 0.026f, sz * (bz + 0.020f)), Vector3(0.010f, 0.008f, 0.008f), steel, 1.0f);
			// Corner grab steps
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * (width * 0.5f - 0.010f), 0.044f, sz * (length * 0.5f - 0.004f)), Vector3(0.020f, 0.005f, 0.010f), iron, 3.0f);
			}
		}
	}
}

void AddOpenHopperShell(MeshData &m, float length, float width, float wall_h, const Color &wall_col, float wall_mat,
	const Color &rib_col, float rim_thick = 0.020f, bool add_discharge_chutes = true)
{
	float deck_y = 0.076f;
	float cy = deck_y + wall_h * 0.5f;
	float inner_col_mul = 0.56f;
	Color dark_floor = ShadeCol(wall_col, 0.40f);
	Color steel(0.62f, 0.65f, 0.70f, 0.0f);
	Color iron(0.14f, 0.14f, 0.16f, 0.0f);

	// Sloped under-belly discharge hopper chutes between twin bogies (clear of [-0.095..+0.095])
	if (add_discharge_chutes) {
		for (float cz : {-0.048f, 0.048f}) {
			m.add_box(Vector3(0.0f, 0.056f, cz), Vector3(width * 0.70f, 0.026f, 0.068f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.038f, cz), Vector3(width * 0.44f, 0.014f, 0.046f), ShadeCol(iron, 0.80f), 3.0f);
			// Side discharge latch lever
			m.add_box(Vector3(width * 0.36f, 0.044f, cz), Vector3(0.018f, 0.008f, 0.012f), steel, 1.0f);
		}
	}

	// Hollow interior floor so empty hoppers show unmistakable depth
	m.add_box(Vector3(0.0f, deck_y + 0.007f, 0.0f), Vector3(width - rim_thick * 1.3f, 0.014f, length - rim_thick * 1.3f), dark_floor, 3.0f);

	// Four distinct walls leaving top open
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (width * 0.5f - rim_thick * 0.5f), cy, 0.0f), Vector3(rim_thick, wall_h, length), wall_col, wall_mat);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, cy, sz * (length * 0.5f - rim_thick * 0.5f)), Vector3(width, wall_h, rim_thick), ShadeCol(wall_col, 0.94f), wall_mat);
	}

	// Inner floor liner highlight strip & angled end slope plates
	m.add_box(Vector3(0.0f, deck_y + 0.017f, 0.0f), Vector3(width - rim_thick * 2.2f, 0.006f, length - rim_thick * 2.2f), ShadeCol(wall_col, inner_col_mul), 3.0f);

	// Top rolled rim collar + company livery stripe + stencil numberplate + lower weathering band
	float top_y = deck_y + wall_h;
	Color rust_patina = wall_col.lerp(Color(0.24f, 0.16f, 0.12f, 0.0f), 0.45f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (width * 0.5f - rim_thick * 0.5f), top_y + 0.007f, 0.0f), Vector3(rim_thick + 0.010f, 0.014f, length + 0.010f), rib_col, 1.0f);
		m.add_box(Vector3(sx * (width * 0.5f + 0.002f), deck_y + wall_h * 0.36f, 0.0f), Vector3(0.006f, wall_h * 0.24f, length * 0.94f), LiveryColor(0.92f), 0.0f);
		// Subtle lower sill rust/dust band
		m.add_box(Vector3(sx * (width * 0.5f + 0.0025f), deck_y + 0.020f, 0.0f), Vector3(0.004f, 0.020f, length * 0.96f), rust_patina, 3.0f);
		// Framed reporting numberplate stencil
		m.add_box(Vector3(sx * (width * 0.5f + 0.0045f), deck_y + wall_h * 0.36f, sx * length * 0.28f), Vector3(0.004f, 0.024f, 0.052f), iron, 3.0f);
		m.add_box(Vector3(sx * (width * 0.5f + 0.0060f), deck_y + wall_h * 0.36f, sx * length * 0.28f), Vector3(0.003f, 0.016f, 0.044f), MatColor(0.92f, 0.89f, 0.81f), 0.0f);
		// Small red/amber corner reflector tabs along lower side sill
		for (float sz : {-1.0f, 1.0f}) {
			m.add_box(Vector3(sx * (width * 0.5f + 0.006f), deck_y + 0.012f, sz * (length * 0.44f)), Vector3(0.003f, 0.008f, 0.018f), MatColor(0.94f, 0.66f, 0.14f), 0.0f);
		}
		// Exterior-only vertical stanchion ribs (keeps empty interior cleanly hollow!)
		for (int i = 0; i < 5; i++) {
			float rz = -length * 0.40f + static_cast<float>(i) * (length * 0.20f);
			m.add_box(Vector3(sx * (width * 0.5f + 0.005f), cy, rz), Vector3(0.012f, wall_h + 0.006f, 0.014f), rib_col, 1.0f);
		}
		// Lower rivet flange rail
		m.add_box(Vector3(sx * (width * 0.5f + 0.004f), deck_y + 0.012f, 0.0f), Vector3(0.008f, 0.014f, length + 0.004f), rib_col, 1.0f);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, top_y + 0.007f, sz * (length * 0.5f - rim_thick * 0.5f)), Vector3(width + 0.010f, 0.014f, rim_thick + 0.010f), rib_col, 1.0f);
		// End wall vertical stiffeners
		for (float ex : {-0.055f, 0.055f}) {
			m.add_box(Vector3(ex, cy, sz * (length * 0.5f + 0.004f)), Vector3(0.012f, wall_h, 0.008f), rib_col, 1.0f);
		}
	}

	// End climbing ladders & brake handwheel on diagonally opposite corners
	AddWagonEndLadder(m, -0.058f, length * 0.5f, 1.0f, deck_y + 0.006f, top_y + 0.004f, steel);
	AddWagonEndLadder(m,  0.058f, -length * 0.5f, -1.0f, deck_y + 0.006f, top_y + 0.004f, steel);
	AddWagonGrabIrons(m, width * 0.5f, length * 0.5f, deck_y + 0.020f, top_y - 0.010f, steel);
	AddWagonBrakeWheel(m, length * 0.5f, 1.0f, deck_y + wall_h * 0.56f, steel);
}

void AddBulkHeapMound(MeshData &m, float base_y, float w, float d, float ridge_h, const Color &col, float mat_id, uint32_t seed)
{
	// Faceted irregular heightfield pile matching natural bulk mineral angle of repose
	bool smooth_grain = (seed == 404u || seed == 505u || seed == 606u);
	AddWagonFacetedPile(m, base_y, w, d, ridge_h, col, mat_id, seed, smooth_grain ? 0.38f : 0.92f);

	// Extra angular lumps on coarse ores/coal for jagged high-relief silhouettes
	if (!smooth_grain) {
		static constexpr float kLumps[5][3] = {
			{-0.032f, 0.32f, -0.115f},
			{ 0.028f, 0.44f, -0.035f},
			{-0.018f, 0.50f,  0.045f},
			{ 0.030f, 0.36f,  0.115f},
			{ 0.004f, 0.40f, -0.145f},
		};
		for (int i = 0; i < 5; i++) {
			uint32_t h = seed * 1103515245u + static_cast<uint32_t>(i) * 12345u;
			float shade = 0.78f + static_cast<float>((h >> 6) & 31u) * (0.40f / 31.0f);
			Vector3 c(kLumps[i][0], base_y + ridge_h * kLumps[i][1], kLumps[i][2]);
			AddWagonOreChunk(m, c, w * 0.16f, ridge_h * 0.32f, d * 0.085f, ShadeCol(col, shade), mat_id, h);
		}
	}
}

void AddCylindricalTankerCar(MeshData &m, float cyl_r, float cyl_len, const Color &tank_col, float tank_mat,
	const Color &cap_col, const Color &band_col, float band_mat, const Color &stripe_col, bool twin_domes, bool fill_livery_stripe)
{
	AddWagonChassis(m, 0.56f, 0.23f, 0.020f, true);

	Color steel(0.62f, 0.65f, 0.70f, 0.0f);
	Color dark_iron(0.16f, 0.16f, 0.18f, 0.0f);
	Color hazard_orange(0.95f, 0.54f, 0.12f, 0.0f);
	float deck_y = 0.072f;
	float cy = deck_y + cyl_r + 0.016f;

	// V-shaped bolster cradle saddles resting on chassis + mounting flange pads
	for (float sz : {-cyl_len * 0.33f, 0.0f, cyl_len * 0.33f}) {
		m.add_box(Vector3(0.0f, deck_y + 0.008f, sz), Vector3(cyl_r * 1.92f, 0.014f, 0.042f), dark_iron, 3.0f);
		m.add_box(Vector3(0.0f, deck_y + 0.028f, sz), Vector3(cyl_r * 1.50f, 0.040f, 0.030f), dark_iron, 3.0f);
		for (float sx : {-1.0f, 1.0f}) {
			m.add_beam(Vector3(sx * cyl_r * 0.88f, deck_y + 0.012f, sz), Vector3(sx * cyl_r * 0.60f, cy - cyl_r * 0.48f, sz), 0.018f, 0.010f, dark_iron, 3.0f);
		}
	}

	// Bottom discharge valve housing & pipe stub under center belly
	m.add_box(Vector3(0.0f, deck_y - 0.012f, 0.0f), Vector3(0.048f, 0.028f, 0.048f), dark_iron, 3.0f);
	m.add_cylinder_h(Vector3(-0.042f, deck_y - 0.016f, 0.0f), Vector3(0.042f, deck_y - 0.016f, 0.0f), 0.009f, 12, steel, 1.0f);

	// Main horizontal cylindrical tank barrel along Z
	m.add_cylinder_h(Vector3(0.0f, cy, -cyl_len * 0.5f), Vector3(0.0f, cy, cyl_len * 0.5f),
		cyl_r, 16, tank_col, tank_mat, 0.2f, &cap_col, tank_mat, 0.2f);

	// Rounded hemispherical tank dome ends
	m.add_sphere_tank(Vector3(0.0f, cy, -cyl_len * 0.5f), cyl_r * 0.99f, cyl_r * 0.99f, 0.038f, 14, cap_col, tank_mat, 0.2f);
	m.add_sphere_tank(Vector3(0.0f, cy,  cyl_len * 0.5f), cyl_r * 0.99f, cyl_r * 0.99f, 0.038f, 14, cap_col, tank_mat, 0.2f);

	// 4 circumferential tension strap rings w/ bottom turnbuckle lugs
	for (float bz : {-cyl_len * 0.36f, -cyl_len * 0.12f, cyl_len * 0.12f, cyl_len * 0.36f}) {
		m.add_cylinder_h(Vector3(0.0f, cy, bz - 0.008f), Vector3(0.0f, cy, bz + 0.008f),
			cyl_r + 0.0045f, 16, band_col, band_mat, 0.1f, &band_col, band_mat, 0.1f);
		m.add_box(Vector3(0.0f, cy - cyl_r - 0.004f, bz), Vector3(0.034f, 0.010f, 0.016f), dark_iron, 3.0f);
	}

	// Curved wrapped mid-waist livery or contrast stripe (no protruding box corners!)
	Color sc = fill_livery_stripe ? LiveryColor(0.95f) : stripe_col;
	AddTankerWaistStripe(m, cy, cyl_r, cyl_len, sc, 0.0f);

	// Side hazmat/cargo identification placard diamond plates + framed reporting numberplate
	Color placard_col = fill_livery_stripe ? hazard_orange : MatColor(0.94f, 0.94f, 0.96f);
	for (float sx : {-1.0f, 1.0f}) {
		float px = sx * (cyl_r + 0.006f);
		m.add_box(Vector3(px, cy - 0.004f, sx * cyl_len * 0.24f), Vector3(0.004f, 0.026f, 0.032f), placard_col, 0.0f);
		m.add_box(Vector3(px + sx * 0.001f, cy + 0.002f, sx * cyl_len * 0.24f), Vector3(0.004f, 0.008f, 0.026f), dark_iron, 3.0f);
		// Opposite-end reporting numberplate
		m.add_box(Vector3(px, cy - 0.002f, -sx * cyl_len * 0.24f), Vector3(0.004f, 0.018f, 0.044f), dark_iron, 3.0f);
		m.add_box(Vector3(px + sx * 0.001f, cy - 0.002f, -sx * cyl_len * 0.24f), Vector3(0.003f, 0.011f, 0.036f), MatColor(0.91f, 0.89f, 0.83f), 0.0f);
	}
	// Subtle lower saddle-spill grime band along chassis tank skirts
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (cyl_r * 0.82f), deck_y + 0.006f, 0.0f), Vector3(0.010f, 0.010f, cyl_len * 0.80f), MatColor(0.22f, 0.17f, 0.14f), 3.0f);
	}

	// Top cylindrical loading dome(s) w/ bolted collar ring, hinged hatch & relief valves
	if (twin_domes) {
		for (float dz : {-0.105f, 0.105f}) {
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.012f, dz), 0.044f, 0.040f, 0.016f, 12, band_col, band_mat);
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.004f, dz), 0.039f, 0.037f, 0.032f, 12, steel, 1.0f);
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.036f, dz), 0.024f, 0.020f, 0.012f, 12, band_col, band_mat);
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.048f, dz + 0.012f), 0.007f, 0.006f, 0.016f, 5, steel, 1.0f);
		}
	} else {
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.012f, 0.0f), 0.050f, 0.046f, 0.018f, 12, band_col, band_mat);
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.006f, 0.0f), 0.044f, 0.042f, 0.034f, 12, band_col, band_mat);
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.040f, 0.0f), 0.026f, 0.022f, 0.014f, 12, steel, 1.0f);
		for (float vx : {-0.016f, 0.016f}) {
			m.add_prism_cone(Vector3(vx, cy + cyl_r + 0.040f, 0.014f), 0.007f, 0.006f, 0.016f, 5, steel, 1.0f);
		}
	}

	// Top catwalk deck + side safety handrails & vertical stanchions
	float cw_y = cy + cyl_r + 0.007f;
	float cw_len = cyl_len * 0.84f;
	m.add_box(Vector3(0.0f, cw_y, 0.0f), Vector3(0.068f, 0.006f, cw_len), steel, 1.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.036f, cw_y + 0.028f, 0.0f), Vector3(0.004f, 0.004f, cw_len), steel, 1.0f);
		for (int p = 0; p < 4; p++) {
			float pz = -cw_len * 0.45f + static_cast<float>(p) * (cw_len * 0.30f);
			m.add_box(Vector3(sx * 0.036f, cw_y + 0.014f, pz), Vector3(0.004f, 0.028f, 0.004f), steel, 1.0f);
		}
		// Side climbing ladders (center)
		float lx = sx * (cyl_r + 0.010f);
		for (float lz : {-0.020f, 0.020f}) {
			m.add_box(Vector3(lx, deck_y + cyl_r * 0.72f, lz), Vector3(0.005f, cyl_r * 1.44f, 0.005f), steel, 1.0f);
		}
		for (int r = 0; r < 5; r++) {
			float ry = deck_y + 0.022f + static_cast<float>(r) * (cyl_r * 0.28f);
			m.add_box(Vector3(lx, ry, 0.0f), Vector3(0.004f, 0.004f, 0.042f), steel, 1.0f);
		}
	}

	// End sill handrail & brake handwheel
	m.add_box(Vector3(0.0f, deck_y + 0.046f, cyl_len * 0.5f + 0.032f), Vector3(0.180f, 0.004f, 0.004f), steel, 1.0f);
	for (float sx : {-0.088f, 0.088f}) {
		m.add_box(Vector3(sx, deck_y + 0.023f, cyl_len * 0.5f + 0.032f), Vector3(0.004f, 0.046f, 0.004f), steel, 1.0f);
	}
	AddWagonBrakeWheel(m, cyl_len * 0.5f + 0.028f, 1.0f, deck_y + 0.068f, steel);
}

void BuildSingleTrainWagonMesh(Godot3DWagonKind kind, bool loaded, Ref<ArrayMesh> &out_mesh)
{
	MeshData m;
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color dark_iron(0.10f, 0.10f, 0.12f, 0.0f);
	Color steel(0.64f, 0.66f, 0.72f, 0.0f);
	Color glass(0.11f, 0.21f, 0.34f, 0.0f);
	Color marker_ruby(0.76f, 0.14f, 0.12f, 0.0f);
	Color warm_glow(0.54f, 0.44f, 0.24f, 0.0f);

	switch (kind) {
		case Godot3DWagonKind::Passenger: {
			AddWagonChassis(m, 0.56f, 0.22f, 0.024f, false);
			Color cream(0.90f, 0.85f, 0.74f, 0.0f);
			Color gold_pin(0.88f, 0.71f, 0.24f, 0.0f);
			Color roof_col(0.62f, 0.65f, 0.71f, 0.0f);
			// Lower livery coachwork + pinstripe belt + cream upper window band + cantrail
			m.add_box(Vector3(0.0f, 0.132f, 0.0f), Vector3(0.230f, 0.106f, 0.548f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.235f, 0.010f, 0.552f), gold_pin, 0.0f);
			m.add_box(Vector3(0.0f, 0.232f, 0.0f), Vector3(0.228f, 0.092f, 0.546f), cream, 0.0f);
			m.add_box(Vector3(0.0f, 0.276f, 0.0f), Vector3(0.232f, 0.010f, 0.550f), LiveryColor(0.92f), 0.0f);
			// Recessed framed passenger windows w/ subtle warm lit sill strip & mullions
			for (int w = 0; w < 5; w++) {
				float wz = -0.172f + static_cast<float>(w) * 0.086f;
				m.add_box(Vector3(0.0f, 0.230f, wz), Vector3(0.234f, 0.056f, 0.068f), iron, 3.0f);
				m.add_box(Vector3(0.0f, 0.230f, wz), Vector3(0.237f, 0.048f, 0.060f), glass, 2.0f);
				m.add_box(Vector3(0.0f, 0.214f, wz), Vector3(0.239f, 0.011f, 0.054f), warm_glow, 5.0f);
				m.add_box(Vector3(0.0f, 0.230f, wz), Vector3(0.240f, 0.048f, 0.005f), steel, 1.0f);
			}
			// End vestibule doors + step wells + brass grab handrails
			for (float dz : {-0.242f, 0.242f}) {
				m.add_box(Vector3(0.0f, 0.168f, dz), Vector3(0.233f, 0.180f, 0.046f), LiveryColor(0.84f), 0.0f);
				m.add_box(Vector3(0.0f, 0.230f, dz), Vector3(0.236f, 0.042f, 0.022f), glass, 2.0f);
				m.add_box(Vector3(0.0f, 0.068f, dz), Vector3(0.240f, 0.012f, 0.044f), steel, 1.0f);
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.120f, 0.155f, dz + (dz < 0 ? -0.024f : 0.024f)), Vector3(0.005f, 0.110f, 0.005f), gold_pin, 1.0f);
				}
			}
			// Corrugated gangway diaphragms & marker lamps
			AddWagonGangwayEnd(m, -0.274f, -1.0f, dark_iron, steel, marker_ruby);
			AddWagonGangwayEnd(m,  0.274f,  1.0f, dark_iron, steel, marker_ruby);
			// Cambered roof + twin HVAC pods + torpedo roof ventilators
			AddCamberedWagonRoof(m, 0.281f, 0.234f, 0.548f, 0.028f, roof_col, 1.0f, 0.0f);
			for (float hz : {-0.12f, 0.12f}) {
				m.add_box(Vector3(0.0f, 0.312f, hz), Vector3(0.128f, 0.020f, 0.105f), MatColor(0.78f, 0.80f, 0.84f), 1.0f);
				m.add_box(Vector3(0.0f, 0.323f, hz), Vector3(0.088f, 0.006f, 0.065f), iron, 3.0f);
			}
			for (float vz : {-0.22f, 0.0f, 0.22f}) {
				m.add_prism_cone(Vector3(0.0f, 0.306f, vz), 0.015f, 0.010f, 0.014f, 5, steel, 1.0f);
			}
			break;
		}

		case Godot3DWagonKind::Mail: {
			AddWagonChassis(m, 0.56f, 0.22f, 0.024f, false);
			Color postal_yellow(0.96f, 0.78f, 0.14f, 0.0f);
			Color postal_door(0.84f, 0.66f, 0.12f, 0.0f);
			// Full-height postal van w/ bright yellow Royal Mail belt & steel frame ribs
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.230f, 0.204f, 0.548f), LiveryColor(0.92f), 0.0f);
			m.add_box(Vector3(0.0f, 0.186f, 0.0f), Vector3(0.236f, 0.044f, 0.552f), postal_yellow, 0.0f);
			// Double sliding baggage doors + recessed seam + top/bottom roller tracks + vertical handles
			m.add_box(Vector3(0.0f, 0.174f, 0.0f), Vector3(0.238f, 0.162f, 0.148f), postal_door, 4.0f);
			m.add_box(Vector3(0.0f, 0.174f, 0.0f), Vector3(0.242f, 0.158f, 0.010f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.262f, 0.0f), Vector3(0.242f, 0.010f, 0.28f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.088f, 0.0f), Vector3(0.242f, 0.010f, 0.28f), steel, 1.0f);
			for (float hx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(hx * 0.122f, 0.158f, -0.018f), Vector3(0.005f, 0.048f, 0.006f), steel, 1.0f);
				m.add_box(Vector3(hx * 0.122f, 0.158f,  0.018f), Vector3(0.005f, 0.048f, 0.006f), steel, 1.0f);
			}
			// High barred postal sorting windows near ends
			for (float wz : {-0.178f, 0.178f}) {
				m.add_box(Vector3(0.0f, 0.244f, wz), Vector3(0.235f, 0.036f, 0.068f), iron, 3.0f);
				m.add_box(Vector3(0.0f, 0.244f, wz), Vector3(0.238f, 0.028f, 0.060f), glass, 2.0f);
				m.add_box(Vector3(0.0f, 0.244f, wz), Vector3(0.240f, 0.028f, 0.005f), steel, 1.0f);
				m.add_box(Vector3(0.0f, 0.244f, wz), Vector3(0.240f, 0.005f, 0.060f), steel, 1.0f);
			}
			AddWagonGrabIrons(m, 0.115f, 0.274f, 0.095f, 0.245f, postal_yellow);
			AddWagonGangwayEnd(m, -0.274f, -1.0f, dark_iron, steel, marker_ruby);
			AddWagonGangwayEnd(m,  0.274f,  1.0f, dark_iron, steel, marker_ruby);
			AddCamberedWagonRoof(m, 0.282f, 0.234f, 0.548f, 0.028f, MatColor(0.60f, 0.63f, 0.68f), 1.0f);
			for (float vz : {-0.16f, 0.0f, 0.16f}) {
				m.add_prism_cone(Vector3(0.0f, 0.307f, vz), 0.016f, 0.010f, 0.016f, 5, steel, 1.0f);
			}
			break;
		}

		case Godot3DWagonKind::Coal: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.235f, 0.145f, MatColor(0.27f, 0.26f, 0.28f), 4.0f, MatColor(0.21f, 0.21f, 0.23f));
			if (loaded) {
				AddBulkHeapMound(m, 0.185f, 0.194f, 0.47f, 0.088f, MatColor(0.09f, 0.09f, 0.10f), 3.0f, 101u);
				// Occasional sharp anthracite glint chunks for crisp readability
				AddWagonOreChunk(m, Vector3( 0.036f, 0.238f, -0.08f), 0.030f, 0.026f, 0.034f, MatColor(0.19f, 0.20f, 0.23f), 1.0f, 117u);
				AddWagonOreChunk(m, Vector3(-0.032f, 0.242f,  0.07f), 0.028f, 0.024f, 0.030f, MatColor(0.17f, 0.18f, 0.21f), 1.0f, 129u);
			}
			break;
		}

		case Godot3DWagonKind::IronOre: {
			AddWagonChassis(m, 0.54f, 0.23f, 0.024f, true);
			// Heavy steel-grey short mineral ore jenny w/ deep rust-crimson hematite load
			AddOpenHopperShell(m, 0.48f, 0.242f, 0.135f, MatColor(0.44f, 0.46f, 0.50f), 1.0f, MatColor(0.29f, 0.31f, 0.35f));
			if (loaded) {
				AddBulkHeapMound(m, 0.175f, 0.200f, 0.43f, 0.092f, MatColor(0.66f, 0.20f, 0.11f), 3.0f, 202u);
				AddWagonOreChunk(m, Vector3(-0.030f, 0.232f, -0.06f), 0.032f, 0.026f, 0.034f, MatColor(0.32f, 0.13f, 0.10f), 3.0f, 211u);
				AddWagonOreChunk(m, Vector3( 0.030f, 0.228f,  0.08f), 0.030f, 0.025f, 0.032f, MatColor(0.76f, 0.27f, 0.13f), 3.0f, 223u);
			}
			break;
		}

		case Godot3DWagonKind::CopperOre: {
			AddWagonChassis(m, 0.54f, 0.23f, 0.024f, true);
			// Weathered bronze-slate hopper + vivid malachite/verdigris teal copper ore mound
			AddOpenHopperShell(m, 0.48f, 0.240f, 0.135f, MatColor(0.42f, 0.34f, 0.26f), 4.0f, MatColor(0.27f, 0.24f, 0.21f));
			if (loaded) {
				AddBulkHeapMound(m, 0.175f, 0.198f, 0.43f, 0.090f, MatColor(0.16f, 0.62f, 0.46f), 3.0f, 303u);
				// Raw copper-bronze mineral boulders peeking out of the malachite/verdigris heap
				AddWagonOreChunk(m, Vector3(-0.030f, 0.234f, -0.065f), 0.036f, 0.028f, 0.040f, MatColor(0.72f, 0.34f, 0.14f), 3.0f, 311u);
				AddWagonOreChunk(m, Vector3( 0.032f, 0.228f,  0.075f), 0.034f, 0.028f, 0.038f, MatColor(0.74f, 0.38f, 0.16f), 3.0f, 329u);
				AddWagonOreChunk(m, Vector3( 0.008f, 0.246f, -0.015f), 0.028f, 0.024f, 0.030f, MatColor(0.22f, 0.72f, 0.54f), 3.0f, 347u);
			}
			break;
		}

		case Godot3DWagonKind::Oil: {
			AddCylindricalTankerCar(m, 0.098f, 0.47f, MatColor(0.14f, 0.14f, 0.16f), 0.0f,
				MatColor(0.18f, 0.18f, 0.20f), steel, 1.0f, LiveryColor(0.95f), false, true);
			break;
		}

		case Godot3DWagonKind::Water: {
			Color sky_blue = MatColor(0.16f, 0.56f, 0.88f);
			AddCylindricalTankerCar(m, 0.096f, 0.47f, MatColor(0.76f, 0.82f, 0.88f), 1.0f,
				sky_blue, sky_blue, 0.0f, sky_blue, false, false);
			break;
		}

		case Godot3DWagonKind::Rubber: {
			AddCylindricalTankerCar(m, 0.095f, 0.46f, MatColor(0.84f, 0.78f, 0.64f), 0.0f,
				MatColor(0.76f, 0.70f, 0.56f), MatColor(0.14f, 0.14f, 0.16f), 3.0f, LiveryColor(0.90f), true, true);
			break;
		}

		case Godot3DWagonKind::Livestock: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			Color oak(0.58f, 0.39f, 0.22f, 0.0f);
			Color frame(0.42f, 0.26f, 0.14f, 0.0f);
			Color interior(0.08f, 0.06f, 0.05f, 0.0f);
			Color cow_brown(0.48f, 0.30f, 0.18f, 0.0f);
			Color cow_cream(0.86f, 0.82f, 0.74f, 0.0f);

			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.200f, 0.194f, 0.496f), interior, 3.0f);
			// Subtle livestock silhouettes visible behind ventilated side air gaps
			for (int c = 0; c < 4; c++) {
				float cz = -0.175f + static_cast<float>(c) * 0.116f;
				m.add_box(Vector3(0.0f, 0.196f, cz), Vector3(0.206f, 0.044f, 0.062f), (c & 1) ? cow_cream : cow_brown, 3.0f);
			}
			// Solid lower timber belly + livery stripe + end solid bulkheads
			m.add_box(Vector3(0.0f, 0.116f, 0.0f), Vector3(0.232f, 0.080f, 0.525f), frame, 4.0f);
			m.add_box(Vector3(0.0f, 0.116f, 0.0f), Vector3(0.236f, 0.024f, 0.528f), LiveryColor(0.92f), 0.0f);
			for (float sz : {-0.256f, 0.256f}) {
				m.add_box(Vector3(0.0f, 0.180f, sz), Vector3(0.234f, 0.204f, 0.016f), frame, 4.0f);
			}
			// Vertical timber corner & bay posts
			for (float sz : {-0.248f, -0.092f, 0.092f, 0.248f}) {
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.112f, 0.180f, sz), Vector3(0.016f, 0.204f, 0.020f), frame, 4.0f);
				}
			}
			// 3 horizontal timber slats leaving crisp open ventilation air gaps
			for (int s = 0; s < 3; s++) {
				float sy = 0.176f + static_cast<float>(s) * 0.042f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.113f, sy, 0.0f), Vector3(0.012f, 0.018f, 0.515f), oak, 4.0f);
				}
			}
			// Cross-braced center sliding cattle gate w/ steel strap hinges & roller rail
			m.add_box(Vector3(0.0f, 0.178f, 0.0f), Vector3(0.238f, 0.188f, 0.144f), oak, 4.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_beam(Vector3(sx * 0.120f, 0.096f, -0.062f), Vector3(sx * 0.120f, 0.260f, 0.062f), 0.010f, 0.005f, frame, 4.0f);
				m.add_box(Vector3(sx * 0.121f, 0.230f, 0.0f), Vector3(0.005f, 0.016f, 0.148f), steel, 1.0f);
				m.add_box(Vector3(sx * 0.121f, 0.130f, 0.0f), Vector3(0.005f, 0.014f, 0.148f), steel, 1.0f);
			}
			m.add_box(Vector3(0.0f, 0.276f, 0.0f), Vector3(0.240f, 0.010f, 0.30f), steel, 1.0f);
			AddWagonEndLadder(m, -0.062f, 0.264f, 1.0f, 0.082f, 0.282f, steel);
			AddWagonBrakeWheel(m, 0.264f, 1.0f, 0.148f, steel);
			AddCamberedWagonRoof(m, 0.282f, 0.244f, 0.535f, 0.032f, MatColor(0.36f, 0.26f, 0.20f), 4.0f);
			for (float vz : {-0.14f, 0.14f}) {
				m.add_prism_cone(Vector3(0.0f, 0.312f, vz), 0.016f, 0.010f, 0.014f, 5, iron, 3.0f);
			}
			break;
		}

		case Godot3DWagonKind::Goods: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Corrugated freight boxcar w/ exterior steel ribs, sliding door hardware, roofwalk & end ladders
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.232f, 0.214f, 0.530f), LiveryColor(0.95f), 4.0f);
			// Exterior structural vertical corner & bay posts
			for (float sz : {-0.262f, -0.175f, 0.175f, 0.262f}) {
				m.add_box(Vector3(0.0f, 0.184f, sz), Vector3(0.238f, 0.216f, 0.012f), ShadeCol(steel, 0.85f), 1.0f);
			}
			// Sliding corrugated cargo door + recessed seam + twin lock bars w/ latch cams + logo/manifest plaques
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.240f, 0.186f, 0.162f), MatColor(0.72f, 0.75f, 0.80f), 4.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.244f, 0.182f, 0.010f), iron, 3.0f);
			for (float lx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(lx * 0.123f, 0.172f, -0.024f), Vector3(0.005f, 0.145f, 0.005f), steel, 1.0f);
				m.add_box(Vector3(lx * 0.123f, 0.172f,  0.024f), Vector3(0.005f, 0.145f, 0.005f), steel, 1.0f);
				// Locking bar latch cam handles
				m.add_box(Vector3(lx * 0.125f, 0.128f, -0.024f), Vector3(0.004f, 0.014f, 0.018f), iron, 3.0f);
				m.add_box(Vector3(lx * 0.125f, 0.128f,  0.024f), Vector3(0.004f, 0.014f, 0.018f), iron, 3.0f);
				// Lower weathered rust/grime skirt band + corner reflector dots
				m.add_box(Vector3(lx * 0.118f, 0.090f, 0.0f), Vector3(0.004f, 0.022f, 0.520f), MatColor(0.28f, 0.21f, 0.16f), 3.0f);
				for (float sz : {-0.232f, 0.232f}) {
					m.add_box(Vector3(lx * 0.121f, 0.090f, sz), Vector3(0.003f, 0.009f, 0.020f), MatColor(0.95f, 0.68f, 0.14f), 0.0f);
				}
				// Company logo badge + cargo manifest stencil placard
				m.add_box(Vector3(lx * 0.119f, 0.212f, -lx * 0.214f), Vector3(0.004f, 0.036f, 0.056f), MatColor(0.94f, 0.92f, 0.86f), 0.0f);
				m.add_box(Vector3(lx * 0.1205f, 0.212f, -lx * 0.214f), Vector3(0.003f, 0.014f, 0.044f), LiveryColor(0.75f), 0.0f);
				m.add_box(Vector3(lx * 0.119f, 0.164f, lx * 0.218f), Vector3(0.004f, 0.026f, 0.048f), MatColor(0.95f, 0.93f, 0.86f), 0.0f);
			}
			m.add_box(Vector3(0.0f, 0.278f, 0.0f), Vector3(0.243f, 0.012f, 0.34f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.088f, 0.0f), Vector3(0.243f, 0.012f, 0.34f), steel, 1.0f);
			AddWagonEndLadder(m, -0.062f, 0.266f, 1.0f, 0.082f, 0.292f, steel);
			AddWagonEndLadder(m,  0.062f, -0.266f, -1.0f, 0.082f, 0.292f, steel);
			AddWagonGrabIrons(m, 0.116f, 0.265f, 0.095f, 0.265f, steel);
			AddWagonBrakeWheel(m, 0.266f, 1.0f, 0.155f, steel);
			AddCamberedWagonRoof(m, 0.291f, 0.242f, 0.536f, 0.026f, steel, 1.0f);
			// Elevated slatted wooden roofwalk
			m.add_box(Vector3(0.0f, 0.320f, 0.0f), Vector3(0.058f, 0.006f, 0.520f), MatColor(0.56f, 0.42f, 0.26f), 4.0f);
			break;
		}

		case Godot3DWagonKind::Grain: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.140f, MatColor(0.74f, 0.62f, 0.40f), 4.0f, MatColor(0.56f, 0.46f, 0.28f));
			if (loaded) {
				// Rich warm golden-amber wheat heap
				AddBulkHeapMound(m, 0.180f, 0.194f, 0.47f, 0.076f, MatColor(0.88f, 0.66f, 0.14f), 3.0f, 404u);
			}
			break;
		}

		case Godot3DWagonKind::Wood: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			float deck_y = 0.076f;
			Color timber_deck(0.46f, 0.34f, 0.22f, 0.0f);
			Color stake_col(0.76f, 0.24f, 0.16f, 0.0f);
			// Plank-seamed timber deck w/ alternating weathered wood plank tones + outer livery side sill bands
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.235f, 0.016f, 0.53f), timber_deck, 4.0f);
			for (int p = 0; p < 3; p++) {
				float px = -0.068f + static_cast<float>(p) * 0.068f;
				Color pcol = (p == 1) ? MatColor(0.51f, 0.37f, 0.24f) : MatColor(0.40f, 0.29f, 0.18f);
				m.add_box(Vector3(px, deck_y + 0.0175f, 0.0f), Vector3(0.056f, 0.003f, 0.510f), pcol, 4.0f);
			}
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.1165f, deck_y + 0.012f, 0.0f), Vector3(0.007f, 0.014f, 0.50f), LiveryColor(0.90f), 0.0f);
			}
			// Steel braced end bulkheads
			for (float sz : {-0.262f, 0.262f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.095f, sz), Vector3(0.232f, 0.175f, 0.016f), iron, 1.0f);
				for (float bx : {-0.072f, 0.0f, 0.072f}) {
					m.add_box(Vector3(bx, deck_y + 0.095f, sz * 1.03f), Vector3(0.012f, 0.176f, 0.008f), steel, 1.0f);
				}
			}
			// 4 pairs of tapered orange-red steel log stakes seated in socket pockets
			for (int i = 0; i < 4; i++) {
				float pz = -0.185f + static_cast<float>(i) * 0.123f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.114f, deck_y + 0.022f, pz), Vector3(0.022f, 0.028f, 0.022f), iron, 3.0f);
					m.add_box(Vector3(sx * 0.112f, deck_y + 0.098f, pz), Vector3(0.014f, 0.180f, 0.014f), stake_col, 0.0f);
				}
			}
			AddWagonBrakeWheel(m, 0.270f, 1.0f, deck_y + 0.056f, steel);
			if (loaded) {
				// 6 stacked natural logs w/ bark variation, pale cut ends + heartwood rings + steel ratchet straps
				Color bark(0.32f, 0.19f, 0.10f, 0.0f);
				Color cut_wood(0.82f, 0.68f, 0.44f, 0.0f);
				Color heartwood(0.54f, 0.35f, 0.19f, 0.0f);
				static constexpr float kLogPos[6][3] = {
					{-0.062f, 0.120f, 0.030f}, { 0.000f, 0.120f, 0.031f}, { 0.062f, 0.120f, 0.029f},
					{-0.032f, 0.172f, 0.030f}, { 0.032f, 0.172f, 0.029f}, { 0.000f, 0.222f, 0.031f},
				};
				for (int i = 0; i < 6; i++) {
					float lx = kLogPos[i][0], ly = kLogPos[i][1], lr = kLogPos[i][2];
					float sh = (i % 3 == 0) ? 0.88f : ((i % 3 == 1) ? 1.06f : 0.96f);
					m.add_cylinder_h(Vector3(lx, ly, -0.236f), Vector3(lx, ly, 0.236f), lr, 12,
						ShadeCol(bark, sh), 3.0f, 0.3f, &cut_wood, 4.0f, 0.6f);
					// Heartwood inner ring accent on both cut ends
					m.add_cylinder_h(Vector3(lx, ly, -0.238f), Vector3(lx, ly, 0.238f), lr * 0.36f, 12,
						heartwood, 4.0f, 0.2f, &heartwood, 4.0f, 0.2f);
				}
				// Twin lashing straps + tension ratchet blocks
				for (float sz : {-0.12f, 0.12f}) {
					m.add_box(Vector3(0.0f, 0.170f, sz), Vector3(0.194f, 0.156f, 0.009f), iron, 3.0f);
					m.add_box(Vector3(0.098f, 0.145f, sz), Vector3(0.012f, 0.022f, 0.018f), MatColor(0.92f, 0.72f, 0.16f), 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Steel: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.026f, true);
			float deck_y = 0.078f;
			Color hazard_yellow(0.92f, 0.76f, 0.18f, 0.0f);
			Color timber_chock(0.58f, 0.42f, 0.24f, 0.0f);
			// Heavy checkered steel deck + livery side curbs + stake pockets
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.240f, 0.016f, 0.54f), MatColor(0.32f, 0.34f, 0.38f), 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.114f, deck_y + 0.024f, 0.0f), Vector3(0.016f, 0.024f, 0.54f), LiveryColor(0.92f), 0.0f);
				for (int p = 0; p < 5; p++) {
					float pz = -0.20f + static_cast<float>(p) * 0.10f;
					m.add_box(Vector3(sx * 0.123f, deck_y + 0.024f, pz), Vector3(0.006f, 0.020f, 0.016f), iron, 3.0f);
				}
			}
			for (float sz : {-0.16f, 0.0f, 0.16f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.020f, sz), Vector3(0.188f, 0.018f, 0.068f), hazard_yellow, 0.0f);
				AddWagonWoodenChock(m, 0.0f, deck_y + 0.026f, sz, 0.044f, 0.024f, timber_chock);
			}
			AddWagonBrakeWheel(m, 0.270f, 1.0f, deck_y + 0.048f, steel);
			if (loaded) {
				// 3 gleaming brushed-metallic rolled steel coils oriented transverse across X
				Color coil_metal(0.72f, 0.76f, 0.83f, 0.0f);
				Color coil_core(0.18f, 0.20f, 0.24f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float cz = -0.16f + static_cast<float>(i) * 0.16f;
					float cy = deck_y + 0.088f;
					m.add_cylinder_h(Vector3(-0.088f, cy, cz), Vector3(0.088f, cy, cz),
						0.066f, 16, coil_metal, 1.0f, 0.3f, &coil_metal, 1.0f, 0.5f);
					// Subtle spiral seam groove ring on both faces
					m.add_cylinder_h(Vector3(-0.090f, cy, cz), Vector3(0.090f, cy, cz),
						0.046f, 12, ShadeCol(coil_metal, 0.84f), 1.0f, 0.1f);
					// Dark hollow center eye
					m.add_cylinder_h(Vector3(-0.092f, cy, cz), Vector3(0.092f, cy, cz),
						0.024f, 12, coil_core, 3.0f, 0.0f, &coil_core, 3.0f, 0.0f);
					// Twin dark circumferential steel binding bands
					for (float bx : {-0.046f, 0.046f}) {
						m.add_cylinder_h(Vector3(bx - 0.006f, cy, cz), Vector3(bx + 0.006f, cy, cz),
							0.0685f, 16, iron, 1.0f, 0.0f);
					}
				}
			}
			break;
		}

		case Godot3DWagonKind::Paper: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			float deck_y = 0.076f;
			// Clean silver-grey bulkhead flatcar w/ ribbed tall end shields & side rails
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.232f, 0.016f, 0.53f), MatColor(0.58f, 0.60f, 0.64f), 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.010f, 0.0f), Vector3(0.236f, 0.012f, 0.48f), LiveryColor(0.92f), 0.0f);
			for (float sz : {-0.260f, 0.260f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.092f, sz), Vector3(0.230f, 0.168f, 0.018f), steel, 1.0f);
				for (float rx : {-0.075f, 0.0f, 0.075f}) {
					m.add_box(Vector3(rx, deck_y + 0.092f, sz * 1.03f), Vector3(0.012f, 0.168f, 0.008f), ShadeCol(steel, 0.80f), 1.0f);
				}
			}
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.112f, deck_y + 0.044f, 0.0f), Vector3(0.010f, 0.016f, 0.51f), steel, 1.0f);
				for (float rz : {-0.14f, 0.0f, 0.14f}) {
					m.add_box(Vector3(sx * 0.112f, deck_y + 0.028f, rz), Vector3(0.010f, 0.032f, 0.012f), iron, 3.0f);
				}
			}
			AddWagonBrakeWheel(m, 0.268f, 1.0f, deck_y + 0.056f, steel);
			if (loaded) {
				// 4 tall upright snow-white newsprint rolls w/ kraft-brown protective belly straps & cardboard cores
				Color paper_white(0.96f, 0.95f, 0.92f, 0.0f);
				Color kraft_band(0.76f, 0.62f, 0.42f, 0.0f);
				Color core_brown(0.32f, 0.22f, 0.14f, 0.0f);
				static constexpr float kRollPos[4][2] = {
					{-0.048f, -0.11f}, { 0.048f, -0.11f},
					{-0.048f,  0.11f}, { 0.048f,  0.11f},
				};
				for (int i = 0; i < 4; i++) {
					Vector3 base(kRollPos[i][0], deck_y + 0.016f, kRollPos[i][1]);
					m.add_prism_cone(base, 0.044f, 0.044f, 0.155f, 14, paper_white, 0.0f, 0.1f);
					m.add_prism_cone(base + Vector3(0.0f, 0.062f, 0.0f), 0.0455f, 0.0455f, 0.026f, 14, kraft_band, 4.0f, 0.0f);
					m.add_prism_cone(base + Vector3(0.0f, 0.154f, 0.0f), 0.016f, 0.016f, 0.006f, 10, core_brown, 3.0f, 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Armoured: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.026f, true);
			Color armor(0.30f, 0.33f, 0.38f, 0.0f);
			Color armor_dark(0.21f, 0.23f, 0.27f, 0.0f);
			Color gold_trim(0.94f, 0.78f, 0.22f, 0.0f);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.234f, 0.205f, 0.530f), armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.190f, 0.0f), Vector3(0.240f, 0.030f, 0.534f), gold_trim, 0.0f);
			// Riveted armored corner & bay pilasters
			for (float sz : {-0.260f, -0.10f, 0.10f, 0.260f}) {
				m.add_box(Vector3(0.0f, 0.184f, sz), Vector3(0.240f, 0.208f, 0.014f), armor_dark, 1.0f);
			}
			// Heavy recessed vault door w/ hinges + brass spoke locking wheel
			m.add_box(Vector3(0.0f, 0.175f, 0.0f), Vector3(0.243f, 0.158f, 0.122f), armor_dark, 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.124f, 0.178f, 0.0f), Vector3(0.008f, 0.042f, 0.042f), gold_trim, 1.0f);
				m.add_box(Vector3(sx * 0.124f, 0.222f, -0.056f), Vector3(0.006f, 0.016f, 0.014f), steel, 1.0f);
				m.add_box(Vector3(sx * 0.124f, 0.132f, -0.056f), Vector3(0.006f, 0.016f, 0.014f), steel, 1.0f);
			}
			// Barred observation slits
			for (float wz : {-0.175f, 0.175f}) {
				m.add_box(Vector3(0.0f, 0.248f, wz), Vector3(0.239f, 0.020f, 0.068f), iron, 3.0f);
				m.add_box(Vector3(0.0f, 0.248f, wz), Vector3(0.241f, 0.012f, 0.058f), glass, 2.0f);
				m.add_box(Vector3(0.0f, 0.248f, wz), Vector3(0.243f, 0.016f, 0.005f), steel, 1.0f);
			}
			AddWagonEndLadder(m, -0.062f, 0.266f, 1.0f, 0.082f, 0.296f, steel);
			AddWagonGrabIrons(m, 0.117f, 0.265f, 0.095f, 0.265f, gold_trim);
			// Heavy roof + raised guard lookout cupola + vents + subtle blue strobe lens
			m.add_box(Vector3(0.0f, 0.298f, 0.0f), Vector3(0.230f, 0.024f, 0.534f), armor_dark, 1.0f);
			m.add_box(Vector3(0.0f, 0.330f, 0.0f), Vector3(0.148f, 0.044f, 0.156f), armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.332f, 0.0f), Vector3(0.154f, 0.016f, 0.092f), glass, 2.0f);
			m.add_box(Vector3(0.0f, 0.356f, 0.0f), Vector3(0.158f, 0.010f, 0.166f), armor_dark, 1.0f);
			m.add_box(Vector3(0.0f, 0.368f, 0.0f), Vector3(0.028f, 0.016f, 0.028f), MatColor(0.24f, 0.62f, 0.98f), 5.0f);
			for (float vz : {-0.18f, 0.18f}) {
				m.add_prism_cone(Vector3(0.0f, 0.310f, vz), 0.022f, 0.020f, 0.012f, 5, steel, 1.0f);
			}
			break;
		}

		case Godot3DWagonKind::Food: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			Color white_panel(0.95f, 0.96f, 0.98f, 0.0f);
			Color ice_blue(0.16f, 0.56f, 0.88f, 0.0f);
			m.add_box(Vector3(0.0f, 0.186f, 0.015f), Vector3(0.232f, 0.210f, 0.500f), white_panel, 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, 0.015f), Vector3(0.236f, 0.036f, 0.504f), ice_blue, 0.0f);
			m.add_box(Vector3(0.0f, 0.195f, 0.015f), Vector3(0.236f, 0.020f, 0.504f), LiveryColor(0.92f), 0.0f);
			// Heavy insulated plug door + twin vertical chrome lock rods + 4 hinges
			m.add_box(Vector3(0.0f, 0.175f, 0.015f), Vector3(0.240f, 0.162f, 0.128f), MatColor(0.88f, 0.91f, 0.95f), 0.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.122f, 0.178f, -0.015f), Vector3(0.005f, 0.145f, 0.006f), steel, 1.0f);
				m.add_box(Vector3(sx * 0.122f, 0.178f,  0.045f), Vector3(0.005f, 0.145f, 0.006f), steel, 1.0f);
				m.add_box(Vector3(sx * 0.122f, 0.222f,  0.072f), Vector3(0.006f, 0.014f, 0.016f), iron, 3.0f);
				m.add_box(Vector3(sx * 0.122f, 0.130f,  0.072f), Vector3(0.006f, 0.014f, 0.016f), iron, 3.0f);
			}
			// Detailed front-mounted diesel refrigeration unit (-Z nose) w/ fan grille & condenser vents
			m.add_box(Vector3(0.0f, 0.205f, -0.252f), Vector3(0.168f, 0.148f, 0.046f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.228f, -0.276f), Vector3(0.116f, 0.078f, 0.010f), iron, 3.0f);
			for (int s = 0; s < 3; s++) {
				m.add_box(Vector3(0.0f, 0.202f + static_cast<float>(s) * 0.025f, -0.281f), Vector3(0.112f, 0.005f, 0.004f), steel, 1.0f);
			}
			m.add_box(Vector3(0.056f, 0.155f, -0.276f), Vector3(0.036f, 0.036f, 0.010f), MatColor(0.24f, 0.26f, 0.30f), 1.0f);
			AddWagonEndLadder(m, -0.062f, 0.266f, 1.0f, 0.082f, 0.292f, steel);
			AddWagonGrabIrons(m, 0.116f, 0.265f, 0.095f, 0.265f, ice_blue);
			AddCamberedWagonRoof(m, 0.291f, 0.238f, 0.506f, 0.024f, white_panel, 0.0f);
			for (float vz : {-0.14f, 0.16f}) {
				m.add_box(Vector3(0.0f, 0.316f, vz), Vector3(0.072f, 0.010f, 0.056f), steel, 1.0f);
			}
			break;
		}

		case Godot3DWagonKind::Fruit: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.095f, MatColor(0.68f, 0.46f, 0.24f), 4.0f, MatColor(0.50f, 0.34f, 0.18f), 0.018f, false);
			if (loaded) {
				static constexpr float kCrateZ[3] = {-0.145f, 0.0f, 0.145f};
				static constexpr Color kFruitCols[6] = {
					Color(0.95f, 0.52f, 0.12f, 0.0f), Color(0.86f, 0.18f, 0.16f, 0.0f),
					Color(0.42f, 0.76f, 0.20f, 0.0f), Color(0.96f, 0.84f, 0.16f, 0.0f),
					Color(0.94f, 0.46f, 0.14f, 0.0f), Color(0.56f, 0.80f, 0.24f, 0.0f),
				};
				Color crate_wood(0.76f, 0.58f, 0.34f, 0.0f);
				Color crate_trim(0.58f, 0.41f, 0.22f, 0.0f);
				int idx = 0;
				for (int r = 0; r < 3; r++) {
					for (float sx : {-0.046f, 0.046f}) {
						m.add_box(Vector3(sx, 0.145f, kCrateZ[r]), Vector3(0.082f, 0.075f, 0.125f), crate_wood, 4.0f);
						m.add_box(Vector3(sx, 0.180f, kCrateZ[r]), Vector3(0.086f, 0.010f, 0.129f), crate_trim, 4.0f);
						m.add_foliage_cluster(Vector3(sx, 0.186f, kCrateZ[r]), 0.036f, 0.026f, 0.054f, 12, kFruitCols[idx++], 3.0f);
					}
				}
			}
			break;
		}

		case Godot3DWagonKind::Sugar: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.140f, MatColor(0.46f, 0.74f, 0.90f), 0.0f, MatColor(0.30f, 0.56f, 0.74f));
			if (loaded) {
				AddBulkHeapMound(m, 0.180f, 0.194f, 0.47f, 0.078f, MatColor(0.93f, 0.94f, 0.97f), 0.0f, 505u);
			}
			break;
		}

		case Godot3DWagonKind::Toffee: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.135f, MatColor(0.88f, 0.76f, 0.54f), 0.0f, MatColor(0.60f, 0.42f, 0.22f));
			if (loaded) {
				AddBulkHeapMound(m, 0.175f, 0.194f, 0.47f, 0.072f, MatColor(0.70f, 0.36f, 0.09f), 2.0f, 606u);
			}
			break;
		}

		case Godot3DWagonKind::CottonCandy: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.115f, MatColor(0.94f, 0.88f, 0.94f), 0.0f, MatColor(0.82f, 0.50f, 0.72f), 0.018f, false);
			if (loaded) {
				Color pink(0.98f, 0.56f, 0.78f, 0.0f);
				Color lavender(0.82f, 0.64f, 0.96f, 0.0f);
				for (int i = 0; i < 4; i++) {
					float pz = -0.15f + static_cast<float>(i) * 0.10f;
					m.add_sphere_tank(Vector3((i & 1) ? 0.02f : -0.02f, 0.205f, pz), 0.072f, 0.068f, 0.074f, 12, (i & 1) ? lavender : pink, 3.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Cola: {
			Color cola_red(0.84f, 0.12f, 0.15f, 0.0f);
			Color crisp_white(0.96f, 0.96f, 0.98f, 0.0f);
			AddCylindricalTankerCar(m, 0.096f, 0.47f, cola_red, 0.0f, cola_red, steel, 1.0f, crisp_white, true, false);
			break;
		}

		case Godot3DWagonKind::Plastic: {
			Color cyan_tank(0.16f, 0.70f, 0.84f, 0.0f);
			Color yellow_band(0.96f, 0.84f, 0.18f, 0.0f);
			AddCylindricalTankerCar(m, 0.095f, 0.47f, cyan_tank, 0.0f, cyan_tank, yellow_band, 0.0f, yellow_band, true, false);
			break;
		}

		case Godot3DWagonKind::Toys: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.232f, 0.205f, 0.53f), MatColor(0.90f, 0.22f, 0.24f), 0.0f);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.238f, 0.064f, 0.534f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.242f, 0.175f, 0.14f), MatColor(0.96f, 0.82f, 0.18f), 0.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.245f, 0.170f, 0.010f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.272f, 0.0f), Vector3(0.244f, 0.010f, 0.30f), steel, 1.0f);
			AddWagonEndLadder(m, -0.060f, 0.266f, 1.0f, 0.082f, 0.286f, steel);
			AddCamberedWagonRoof(m, 0.286f, 0.242f, 0.536f, 0.032f, MatColor(0.20f, 0.56f, 0.92f), 0.0f);
			m.add_box(Vector3(0.0f, 0.320f, 0.0f), Vector3(0.056f, 0.008f, 0.515f), MatColor(0.96f, 0.82f, 0.18f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Batteries: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			float deck_y = 0.076f;
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.232f, 0.016f, 0.53f), iron, 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.026f, 0.0f), Vector3(0.236f, 0.022f, 0.52f), MatColor(0.84f, 0.52f, 0.16f), 1.0f);
			AddWagonBrakeWheel(m, 0.268f, 1.0f, deck_y + 0.050f, steel);
			if (loaded) {
				Color copper_top(0.86f, 0.48f, 0.18f, 0.0f);
				Color cell_black(0.14f, 0.14f, 0.16f, 0.0f);
				Color gold_band(0.96f, 0.78f, 0.20f, 0.0f);
				for (int i = 0; i < 4; i++) {
					float bz = -0.17f + static_cast<float>(i) * 0.113f;
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.016f, bz), 0.046f, 0.046f, 0.125f, 12, cell_black, 0.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.068f, bz), 0.0475f, 0.0475f, 0.018f, 12, gold_band, 0.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.141f, bz), 0.046f, 0.046f, 0.048f, 12, copper_top, 1.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.189f, bz), 0.018f, 0.018f, 0.016f, 10, steel, 1.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Sweets: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.232f, 0.205f, 0.53f), MatColor(0.98f, 0.78f, 0.86f), 0.0f);
			for (int i = -2; i <= 2; i++) {
				float cz = static_cast<float>(i) * 0.10f;
				m.add_box(Vector3(0.0f, 0.184f, cz), Vector3(0.238f, 0.206f, 0.042f), MatColor(0.92f, 0.24f, 0.42f), 0.0f);
			}
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.242f, 0.168f, 0.130f), MatColor(0.98f, 0.96f, 0.92f), 0.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.245f, 0.164f, 0.010f), iron, 3.0f);
			AddWagonEndLadder(m, -0.060f, 0.266f, 1.0f, 0.082f, 0.286f, steel);
			AddCamberedWagonRoof(m, 0.286f, 0.242f, 0.536f, 0.030f, MatColor(0.98f, 0.96f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Bubbles: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.070f, MatColor(0.42f, 0.78f, 0.92f), 1.0f, steel, 0.016f, false);
			if (loaded) {
				Color bubble(0.58f, 0.92f, 1.00f, 0.0f);
				for (float bz : {-0.14f, 0.0f, 0.14f}) {
					m.add_sphere_tank(Vector3(0.0f, 0.175f, bz), 0.068f, 0.068f, 0.068f, 14, bubble, 2.0f);
				}
				m.add_sphere_tank(Vector3( 0.044f, 0.232f, -0.07f), 0.030f, 0.030f, 0.030f, 12, bubble, 2.0f);
				m.add_sphere_tank(Vector3(-0.044f, 0.228f,  0.07f), 0.028f, 0.028f, 0.028f, 12, bubble, 2.0f);
			}
			break;
		}

		case Godot3DWagonKind::FizzyDrinks: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.085f, MatColor(0.96f, 0.80f, 0.20f), 0.0f, steel, 0.018f, false);
			if (loaded) {
				Color green_glass(0.18f, 0.74f, 0.36f, 0.0f);
				Color amber_glass(0.88f, 0.46f, 0.12f, 0.0f);
				Color label_white(0.96f, 0.94f, 0.88f, 0.0f);
				for (int r = 0; r < 3; r++) {
					float bz = -0.135f + static_cast<float>(r) * 0.135f;
					for (float bx : {-0.044f, 0.044f}) {
						Color gc = ((r + (bx > 0.0f ? 1 : 0)) & 1) ? amber_glass : green_glass;
						Vector3 base(bx, 0.095f, bz);
						m.add_prism_cone(base, 0.030f, 0.030f, 0.105f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.036f, 0.0f), 0.0315f, 0.0315f, 0.026f, 10, label_white, 0.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.105f, 0.0f), 0.030f, 0.014f, 0.040f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.145f, 0.0f), 0.016f, 0.016f, 0.014f, 8, steel, 1.0f);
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

void BuildTrainWagonMeshes(
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &empty_meshes,
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &loaded_meshes)
{
	constexpr size_t kCount = static_cast<size_t>(Godot3DWagonKind::Count);
	for (size_t i = 0; i < kCount; i++) {
		Godot3DWagonKind kind = static_cast<Godot3DWagonKind>(i);
		BuildSingleTrainWagonMesh(kind, false, empty_meshes[i]);
		if (Godot3DWagonHasOpenCargo(kind)) {
			BuildSingleTrainWagonMesh(kind, true, loaded_meshes[i]);
		} else {
			loaded_meshes[i] = empty_meshes[i];
		}
	}
}
