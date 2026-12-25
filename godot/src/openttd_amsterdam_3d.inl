// Included inside anonymous namespace of godot/src/openttd_world_3d.cpp (right after openttd_houses_3d.inl)

namespace Amsterdam3D {

using HouseDetail3D::AddClosedBeam;
using HouseDetail3D::AddRotBox;
using HouseDetail3D::RotVecY;

inline Vector3 RPos(const Vector3 &origin, int rot, float lx, float ly, float lz)
{
	return origin + RotVecY(lx, ly, lz, rot);
}

inline void RBox(MeshData &b, const Vector3 &origin, int rot, float lx, float ly, float lz,
	float sx, float sy, float sz, const Color &col, float mat = 0.0f, float det = 0.0f)
{
	AddRotBox(b, origin, rot, lx, ly, lz, sx, sy, sz, col, mat, det);
}

inline void RRoof(MeshData &b, const Vector3 &origin, int rot, float lx, float ly, float lz,
	float sx, float sy, float height, bool along_x, const Color &col, float mat = 2.0f, float det = 0.25f,
	const Color *gable_col = nullptr, float g_mat = 0.0f, float g_det = 0.45f)
{
	float wx = (rot & 1) ? sy : sx;
	float wz = (rot & 1) ? sx : sy;
	bool w_along_x = (rot & 1) ? !along_x : along_x;
	b.add_pitched_roof(RPos(origin, rot, lx, ly, lz), wx, wz, height, w_along_x, col, mat, det, gable_col, g_mat, g_det);
}

// Crisp decorative Dutch gable facade facing +Z in local coordinates (rot applied).
inline void AddDutchGable(MeshData &b, const Vector3 &origin, int rot, float x, float base_y, float z_front,
	float w, float h, int gable_type, const Color &wall_c, const Color &trim_c, const Color &roof_c, bool add_beam)
{
	const float ft = 0.030f;
	const float zc = z_front - ft * 0.5f;
	if (gable_type == 0) {
		// Trapgevel (Stepped gable)
		RBox(b, origin, rot, x, base_y + h * 0.17f, zc, w, h * 0.34f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.35f, z_front, w + 0.012f, 0.020f, 0.018f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x, base_y + h * 0.50f, zc, w * 0.72f, h * 0.32f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.67f, z_front, w * 0.76f, 0.018f, 0.018f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x, base_y + h * 0.80f, zc, w * 0.42f, h * 0.28f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.96f, z_front, w * 0.46f, 0.022f, 0.020f, trim_c, 7.0f, 0.0f);
	} else if (gable_type == 1) {
		// Klokgevel (Bell gable)
		RBox(b, origin, rot, x, base_y + h * 0.24f, zc, w * 0.96f, h * 0.48f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.56f, zc, w * 0.64f, h * 0.30f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.80f, zc, w * 0.42f, h * 0.24f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.94f, z_front, w * 0.48f, 0.028f, 0.022f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x - w * 0.38f, base_y + h * 0.48f, z_front, w * 0.16f, 0.042f, 0.018f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x + w * 0.38f, base_y + h * 0.48f, z_front, w * 0.16f, 0.042f, 0.018f, trim_c, 7.0f, 0.0f);
	} else if (gable_type == 2) {
		// Halsgevel (Neck gable with sandstone scrolls)
		RBox(b, origin, rot, x, base_y + h * 0.48f, zc, w * 0.54f, h * 0.96f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.97f, z_front, w * 0.62f, 0.032f, 0.024f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x - w * 0.34f, base_y + h * 0.20f, z_front, w * 0.20f, h * 0.38f, 0.022f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x + w * 0.34f, base_y + h * 0.20f, z_front, w * 0.20f, h * 0.38f, 0.022f, trim_c, 7.0f, 0.0f);
	} else if (gable_type == 3) {
		// Tuitgevel (Spout gable)
		RBox(b, origin, rot, x, base_y + h * 0.18f, zc, w * 0.96f, h * 0.36f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.48f, zc, w * 0.58f, h * 0.28f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.78f, zc, w * 0.28f, h * 0.34f, ft, wall_c, 0.0f, 0.42f);
		RBox(b, origin, rot, x, base_y + h * 0.96f, z_front, w * 0.34f, 0.024f, 0.020f, trim_c, 7.0f, 0.0f);
	} else {
		// Lijstgevel (Grand cornice gable)
		RBox(b, origin, rot, x, base_y + 0.036f, z_front + 0.008f, w + 0.024f, 0.056f, 0.056f, trim_c, 7.0f, 0.0f);
		RBox(b, origin, rot, x, base_y + 0.068f, z_front + 0.014f, w + 0.034f, 0.020f, 0.066f, ShadeCol(roof_c, 0.95f), 2.0f, 0.25f);
	}
	// Attic hoist shutter window
	RBox(b, origin, rot, x, base_y + h * 0.36f, z_front + 0.004f, w * 0.24f, h * 0.34f, 0.012f, Color(0.14f, 0.18f, 0.24f), 6.0f, 0.15f);
	if (add_beam) {
		// Iconic Dutch rooftop hoisting beam (hijsbalk)
		RBox(b, origin, rot, x, base_y + h * 0.78f, z_front + 0.034f, 0.022f, 0.020f, 0.072f, Color(0.94f, 0.93f, 0.89f), 4.0f, 0.72f);
	}
}

// Whimsical horizontal shear along local X so Amsterdam's Damrak "Dancing Houses" lean playfully
// while keeping their timber-piling base locked cleanly at pivot.y.
inline void TiltRangeX(MeshData &b, size_t start_vert, const Vector3 &pivot, int rot, float lean_slope)
{
	if (std::abs(lean_slope) < 1e-4f) return;
	const Vector3 axis_x = RotVecY(1.0f, 0.0f, 0.0f, rot);
	for (size_t i = start_vert; i < b.verts.size(); i++) {
		float dy = std::max(0.0f, b.verts[i].y - pivot.y);
		b.verts[i] += axis_x * (dy * lean_slope);
	}
}

// =============================================================================
// Magere Brug (Skinny Bridge) iconic white double-leaf wooden drawbridge
// =============================================================================
inline void AddMagereBrugSpan(MeshData &b, const Vector3 &p_start, const Vector3 &p_end, const Vector3 &fwd, const Vector3 &side, float by)
{
	const Color white_wood(0.94f, 0.93f, 0.89f);
	const Color white_shade(0.84f, 0.84f, 0.80f);
	const Color deck_c(0.46f, 0.42f, 0.38f);
	const Color iron_c(0.18f, 0.20f, 0.24f);
	const Color lamp_warm(1.0f, 0.88f, 0.56f);

	float span_len = (p_end - p_start).length();
	Vector3 mid = (p_start + p_end) * 0.5f;
	mid.y = by;

	// Slender white wooden deck with dark planked roadway & low railings
	AddClosedBeam(b, Vector3(p_start.x, by - 0.02f, p_start.z), Vector3(p_end.x, by - 0.02f, p_end.z), 0.48f, 0.075f, white_wood, 4.0f, 0.65f);
	AddClosedBeam(b, Vector3(p_start.x, by + 0.022f, p_start.z), Vector3(p_end.x, by + 0.022f, p_end.z), 0.36f, 0.018f, deck_c, 5.0f, 0.15f);
	for (float s : {-0.23f, 0.23f}) {
		Vector3 rs = side * s;
		AddClosedBeam(b, Vector3(p_start.x, by + 0.12f, p_start.z) + rs, Vector3(p_end.x, by + 0.12f, p_end.z) + rs, 0.026f, 0.022f, white_wood, 4.0f, 0.65f);
		// White trestle balusters
		int np = std::max(2, static_cast<int>(span_len * 2.5f));
		for (int i = 0; i <= np; i++) {
			float t = static_cast<float>(i) / static_cast<float>(np);
			Vector3 pp = p_start.lerp(p_end, t) + rs;
			pp.y = by + 0.02f;
			AddClosedBeam(b, pp, pp + Vector3(0, 0.10f, 0), 0.020f, 0.020f, white_shade, 4.0f, 0.65f);
		}
	}

	// Twin white bascule portal frames & overhead balance beams (hondebrug / ophaalbrug silhouette!)
	for (float dir_s : {-1.0f, 1.0f}) {
		Vector3 base_p = mid + fwd * (dir_s * std::min(0.42f, span_len * 0.26f));
		for (float s : {-0.22f, 0.22f}) {
			Vector3 post_b = base_p + side * s;
			post_b.y = by - 0.10f;
			Vector3 post_t = post_b + Vector3(0, 0.72f, 0);
			AddClosedBeam(b, post_b, post_t, 0.048f, 0.048f, white_wood, 4.0f, 0.65f);
			// Angled overhead balance beam (wip) extending back from portal top
			Vector3 beam_back = post_t + fwd * (dir_s * 0.44f) + Vector3(0, 0.14f, 0);
			Vector3 beam_front = post_t - fwd * (dir_s * 0.30f) - Vector3(0, 0.06f, 0);
			AddClosedBeam(b, beam_back, beam_front, 0.042f, 0.042f, white_wood, 4.0f, 0.65f);
			// Hanging chain rod down to bascule leaf
			Vector3 leaf_pt = base_p - fwd * (dir_s * 0.24f) + side * s;
			leaf_pt.y = by + 0.04f;
			AddClosedBeam(b, beam_front, leaf_pt, 0.010f, 0.010f, iron_c, 5.0f, 0.85f);
			// Warm Amsterdam bridge lantern at post mid-height
			b.add_sphere_tank(post_b + Vector3(0, 0.34f, 0) + side * (s > 0 ? 0.03f : -0.03f), 0.022f, 0.026f, 0.022f, 6, lamp_warm, 6.0f, 0.96f);
		}
		// Ornate white crossbar header connecting twin portal posts
		Vector3 h0 = base_p - side * 0.24f; h0.y = by + 0.62f;
		Vector3 h1 = base_p + side * 0.24f; h1.y = by + 0.62f;
		AddClosedBeam(b, h0, h1, 0.056f, 0.042f, white_wood, 4.0f, 0.65f);
		AddClosedBeam(b, h0 + Vector3(0, -0.09f, 0), h1 + Vector3(0, -0.09f, 0), 0.030f, 0.028f, white_shade, 4.0f, 0.65f);
	}
}

inline bool AddOverhoeksWaterfrontHouse(MeshData &b, const Godot3DTileData &td, const Vector3 &origin, int tx, int ty, int rot, bool is_diag);

// =============================================================================
// 6 Authentic Dutch Building Styles (100% facing arch_facing toward canal/street)
// =============================================================================
template <typename NeighborFn>
inline bool TryAddDutchHouse(MeshData &b, const Godot3DTileData &td, const Vector3 &origin, int tx, int ty, const NeighborFn &get_neighbor)
{
	if (td.arch_style == 0 || td.landmark_id != 0) return false;
	const uint32_t h = HashTileCoord(tx, ty, td.house_style + 131U);
	int rot = (td.arch_facing & 0x80) ? static_cast<int>(td.arch_facing & 3) : static_cast<int>(h & 3);
	bool is_diag = false;
	if ((td.arch_facing & 0x80U) != 0) {
		is_diag = (td.arch_facing & 0x04U) != 0;
	} else {
		int diag_rot = rot;
		if (HouseDetail3D::DetectDiagonalFacing(get_neighbor, diag_rot)) {
			rot = diag_rot;
			is_diag = true;
		}
	}

	const Color white_trim(0.94f, 0.93f, 0.89f);
	const Color stone_plinth(0.46f, 0.45f, 0.44f);
	const Color slate_roof(0.22f, 0.23f, 0.26f);
	const Color clay_roof(0.58f, 0.24f, 0.16f);
	const Color glass_c(0.24f, 0.42f, 0.56f);
	const Color glass_mod(0.30f, 0.50f, 0.66f);
	const Color leaf_c(0.20f, 0.44f, 0.18f);

	const uint8_t style = td.arch_style;
	if (style == static_cast<uint8_t>(Godot3DArchStyle::CanalHouseGable)) {
		HouseDetail3D::DiagRotGuard diag_guard{ b, b.verts.size(), origin, is_diag, 1.0f };
		// 2-3 narrow attached gabled Amsterdam merchant houses per tile!
		static const Color kBrick[] = {
			Color(0.22f, 0.16f, 0.14f), // Classic Amsterdam dark brown-black
			Color(0.46f, 0.20f, 0.15f), // Warm Amsterdam red brick
			Color(0.14f, 0.22f, 0.17f), // Canal-house deep green-black
			Color(0.68f, 0.58f, 0.42f), // Ochre sandstone facade
			Color(0.30f, 0.21f, 0.18f), // Plum-brown brick
			Color(0.54f, 0.26f, 0.18f), // Terracotta brick
			Color(0.20f, 0.21f, 0.23f), // Charcoal painted brick
			Color(0.76f, 0.72f, 0.64f), // Cream stucco merchant house
		};
		int count = ((h & 3) == 0) ? 2 : 3;
		float total_w = is_diag ? 0.86f : 0.90f;
		float bay_w = total_w / static_cast<float>(count);
		float depth = is_diag ? 0.54f : 0.68f;
		// Stone canal pavement stoop plinth (compact rotated plinth on 45° diagonals so corners stay clear of roads/canals)
		if (is_diag) {
			RBox(b, origin, rot, 0.0f, 0.025f, 0.06f, 0.88f, 0.05f, 0.58f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
		} else {
			RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 1.00f, 0.05f, 1.00f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
		}
		for (int i = 0; i < count; i++) {
			uint32_t rh = HashTileCoord(tx * 7 + i, ty * 13 + i, td.house_style + 29U);
			float cx = -total_w * 0.5f + bay_w * (static_cast<float>(i) + 0.5f);
			float bh = 0.56f + static_cast<float>(rh % 5) * 0.068f;
			float bd = depth - static_cast<float>((rh >> 4) % 3) * 0.04f;
			float zf = 0.06f + bd * 0.5f;
			Color wc = kBrick[(rh >> 6) % 8];
			Color rc = ((rh >> 10) & 1) ? slate_roof : clay_roof;
			int gtype = static_cast<int>((rh >> 12) % 5);

			// Basement sandstone base (sousterain) + brick main body
			RBox(b, origin, rot, cx, 0.085f, 0.06f, bay_w - 0.01f, 0.08f, bd, stone_plinth, 7.0f, 0.0f);
			RBox(b, origin, rot, cx, 0.125f + bh * 0.5f, 0.06f, bay_w - 0.01f, bh, bd, wc, 0.0f, 0.42f);
			// Crisp white-framed tall vertical Dutch window bands
			int rows = (bh > 0.72f) ? 4 : 3;
			for (int r = 0; r < rows; r++) {
				float wy = 0.21f + static_cast<float>(r) * (bh - 0.12f) / static_cast<float>(rows);
				for (float wx : {-bay_w * 0.22f, bay_w * 0.22f}) {
					RBox(b, origin, rot, cx + wx, wy, zf + 0.006f, bay_w * 0.26f, 0.092f, 0.014f, white_trim, 4.0f, 0.72f);
					RBox(b, origin, rot, cx + wx, wy, zf + 0.011f, bay_w * 0.20f, 0.074f, 0.010f, glass_c, 6.0f, 0.20f);
				}
			}
			// Classic Dutch front stoop (stoep) + dark green painted front door
			RBox(b, origin, rot, cx, 0.085f, zf + 0.042f, bay_w * 0.42f, 0.075f, 0.08f, stone_plinth, 7.0f, 0.0f);
			RBox(b, origin, rot, cx, 0.165f, zf + 0.008f, bay_w * 0.30f, 0.11f, 0.014f, Color(0.10f, 0.24f, 0.16f), 4.0f, 0.72f);
			// Pitched dark tile roof behind gable
			RRoof(b, origin, rot, cx, 0.125f + bh, 0.06f, bay_w - 0.01f, bd + 0.02f, 0.16f, false, rc, 2.0f, 0.35f, &wc, 0.0f, 0.42f);
			// Iconic Dutch gable + hoisting beam facing the canal!
			AddDutchGable(b, origin, rot, cx, 0.125f + bh, zf, bay_w - 0.008f, 0.18f, gtype, wc, white_trim, rc, gtype != 4);
		}
		return true;
	}

	HouseDetail3D::DiagRotGuard diag_guard{ b, b.verts.size(), origin, is_diag, 0.74f };
	if (style == static_cast<uint8_t>(Godot3DArchStyle::AmsterdamSchool)) {
		// 1920s-30s expressive warm orange-red brick blocks w/ curved corner bays & horizontal cream window ribbons
		Color brick_as = ((h & 1) == 0) ? Color(0.56f, 0.23f, 0.15f) : Color(0.48f, 0.20f, 0.14f);
		Color mortar_cream(0.88f, 0.85f, 0.78f);
		float bh = 0.62f + static_cast<float>((h >> 4) % 3) * 0.14f;
		RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 0.96f, 0.05f, 0.96f, Color(0.50f, 0.49f, 0.46f), 7.0f, 0.0f);
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.5f, 0.0f, 0.86f, bh, 0.78f, brick_as, 0.0f, 0.45f);
		// Signature expressive corner cylindrical brick bay turret
		float side_s = ((h >> 2) & 1) ? 0.39f : -0.39f;
		b.add_prism_cone(RPos(origin, rot, side_s, 0.05f, 0.35f), 0.14f, 0.14f, bh + 0.08f, 10, brick_as, 0.0f, 0.45f);
		b.add_prism_cone(RPos(origin, rot, side_s, 0.05f + bh + 0.08f, 0.35f), 0.16f, 0.03f, 0.14f, 10, slate_roof, 2.0f, 0.45f);
		// Horizontal white/cream sculpted window bands
		int floors = (bh > 0.75f) ? 4 : 3;
		for (int f = 0; f < floors; f++) {
			float fy = 0.16f + static_cast<float>(f) * (bh - 0.10f) / static_cast<float>(floors);
			RBox(b, origin, rot, 0.0f, fy, 0.395f, 0.78f, 0.064f, 0.014f, mortar_cream, 4.0f, 0.72f);
			RBox(b, origin, rot, 0.0f, fy, 0.400f, 0.74f, 0.044f, 0.010f, glass_c, 6.0f, 0.18f);
		}
		// Sculpted Amsterdam School arched entrance portal
		RBox(b, origin, rot, -side_s * 0.35f, 0.14f, 0.402f, 0.18f, 0.18f, 0.035f, mortar_cream, 7.0f, 0.0f);
		RBox(b, origin, rot, -side_s * 0.35f, 0.125f, 0.418f, 0.12f, 0.14f, 0.015f, Color(0.16f, 0.24f, 0.20f), 4.0f, 0.72f);
		// Steep Dutch mansard tile roof
		RRoof(b, origin, rot, 0.0f, 0.05f + bh, 0.0f, 0.90f, 0.82f, 0.18f, true, ((h >> 6) & 1) ? clay_roof : slate_roof, 2.0f, 0.35f, &brick_as, 0.0f, 0.45f);
		return true;
	}

	if (style == static_cast<uint8_t>(Godot3DArchStyle::DutchTownhouse)) {
		// 19th-century Oud-Zuid / Haarlem brick mansions w/ white sandstone lintels & bay windows
		Color wc = ((h & 3) == 0) ? Color(0.42f, 0.24f, 0.20f) : (((h & 3) == 1) ? Color(0.76f, 0.70f, 0.60f) : Color(0.52f, 0.30f, 0.22f));
		float bh = 0.56f + static_cast<float>((h >> 3) % 3) * 0.10f;
		RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 0.94f, 0.05f, 0.94f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.5f, 0.0f, 0.78f, bh, 0.72f, wc, 0.0f, 0.42f);
		// White horizontal sandstone stringcourses
		RBox(b, origin, rot, 0.0f, 0.22f, 0.365f, 0.80f, 0.026f, 0.024f, white_trim, 7.0f, 0.0f);
		RBox(b, origin, rot, 0.0f, 0.05f + bh - 0.02f, 0.0f, 0.82f, 0.036f, 0.76f, white_trim, 7.0f, 0.0f);
		// Projecting bay window (erker) + dark roof
		RBox(b, origin, rot, -0.18f, 0.20f, 0.39f, 0.22f, 0.24f, 0.09f, white_trim, 7.0f, 0.0f);
		RBox(b, origin, rot, -0.18f, 0.21f, 0.437f, 0.16f, 0.14f, 0.012f, glass_c, 6.0f, 0.18f);
		RRoof(b, origin, rot, 0.0f, 0.05f + bh, 0.0f, 0.84f, 0.78f, 0.20f, true, slate_roof, 2.0f, 0.40f, &wc, 0.0f, 0.42f);
		AddDutchGable(b, origin, rot, 0.18f, 0.05f + bh, 0.36f, 0.28f, 0.18f, 1, wc, white_trim, slate_roof, false);
		return true;
	}

	if (style == static_cast<uint8_t>(Godot3DArchStyle::ZuidasModern)) {
		// Contemporary Dutch glass, steel & warm limestone/bronze high-rises & terraced offices
		// (kept subordinate to the 2.25..3.65 hero Zuidas landmarks so the skyline reads crisply)
		int var = static_cast<int>(h % 5);
		bool is_tall = (td.variant == static_cast<uint8_t>(Godot3DHouseKind::OfficeTall) || td.variant == static_cast<uint8_t>(Godot3DHouseKind::OfficeMedium));
		float bh = is_tall
			? (0.82f + static_cast<float>((h >> 4) % 5) * 0.15f)
			: (0.56f + static_cast<float>((h >> 4) % 4) * 0.14f);
		const Color alu_s(0.82f, 0.85f, 0.89f);
		const Color dark_steel(0.24f, 0.27f, 0.32f);
		const Color deep_indigo(0.16f, 0.26f, 0.42f);
		const Color warm_lime(0.80f, 0.76f, 0.69f);
		const Color warm_amber(0.86f, 0.66f, 0.36f);
		RBox(b, origin, rot, 0.0f, 0.03f, 0.0f, 0.96f, 0.06f, 0.96f, Color(0.50f, 0.52f, 0.56f), 5.0f, 0.08f);
		if (var == 0) {
			// Sleek sky-blue glass & silver-aluminum gridded tower with setback penthouse & rooftop steel frame
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.43f, 0.0f, 0.74f, bh * 0.86f, 0.68f, glass_mod, 6.0f, 0.24f);
			for (int f = 1; f <= 4; f++) {
				RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.19f * f, 0.0f, 0.77f, 0.024f, 0.71f, alu_s, 5.0f, 0.82f);
			}
			RBox(b, origin, rot, 0.05f, 0.06f + bh * 0.94f, -0.04f, 0.56f, bh * 0.20f, 0.50f, alu_s, 5.0f, 0.78f);
			RBox(b, origin, rot, 0.05f, 0.06f + bh * 1.07f, -0.04f, 0.42f, 0.05f, 0.36f, dark_steel, 5.0f, 0.82f);
		} else if (var == 1) {
			// Warm pale-limestone & bronze curtain-wall corporate slab with rooftop solar panel strips
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.50f, 0.0f, 0.78f, bh, 0.66f, warm_lime, 7.0f, 0.0f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.50f, 0.336f, 0.64f, bh * 0.82f, 0.018f, Color(0.20f, 0.34f, 0.46f), 6.0f, 0.24f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.50f, -0.336f, 0.64f, bh * 0.82f, 0.018f, Color(0.20f, 0.34f, 0.46f), 6.0f, 0.24f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh + 0.022f, 0.0f, 0.82f, 0.044f, 0.70f, Color(0.42f, 0.34f, 0.28f), 5.0f, 0.60f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh + 0.056f, 0.0f, 0.56f, 0.024f, 0.44f, Color(0.14f, 0.22f, 0.36f), 6.0f, 0.28f);
		} else if (var == 2) {
			// Contemporary charcoal-slate & warm-amber recessed-balcony residential high-rise
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.46f, 0.0f, 0.72f, bh * 0.92f, 0.64f, Color(0.28f, 0.30f, 0.34f), 5.0f, 0.16f);
			for (int f = 1; f <= 4; f++) {
				RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.20f * f, 0.330f, 0.60f, 0.042f, 0.026f, warm_amber, 6.0f, 0.72f);
			}
			RBox(b, origin, rot, -0.06f, 0.06f + bh * 0.98f, 0.0f, 0.54f, bh * 0.16f, 0.50f, glass_mod, 6.0f, 0.24f);
		} else if (var == 3) {
			// Bright white-aluminum & deep-indigo glass terraced modern office with cantilevered overhang
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.36f, 0.0f, 0.68f, bh * 0.72f, 0.60f, deep_indigo, 6.0f, 0.24f);
			RBox(b, origin, rot, 0.04f, 0.06f + bh * 0.84f, 0.04f, 0.80f, bh * 0.28f, 0.70f, alu_s, 5.0f, 0.80f);
			RBox(b, origin, rot, 0.04f, 0.06f + bh * 0.84f, 0.396f, 0.68f, bh * 0.20f, 0.018f, deep_indigo, 6.0f, 0.24f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh + 0.02f, 0.0f, 0.56f, 0.04f, 0.48f, dark_steel, 5.0f, 0.78f);
		} else {
			// Twin slim pale-stone & blue-glass stepped residential towers
			RBox(b, origin, rot, -0.20f, 0.06f + bh * 0.50f, 0.06f, 0.34f, bh, 0.54f, warm_lime, 7.0f, 0.0f);
			RBox(b, origin, rot,  0.22f, 0.06f + bh * 0.39f, -0.06f, 0.32f, bh * 0.78f, 0.52f, glass_mod, 6.0f, 0.24f);
			RBox(b, origin, rot, -0.20f, 0.06f + bh + 0.025f, 0.06f, 0.28f, 0.05f, 0.44f, alu_s, 5.0f, 0.82f);
		}
		return true;
	}

	if (style == static_cast<uint8_t>(Godot3DArchStyle::DutchSuburbRow)) {
		// Classic Dutch attached brick rowhouses (rijtjeshuizen) or 1970s gallery flats
		if (((h >> 5) % 4) == 0 && (td.variant == static_cast<uint8_t>(Godot3DHouseKind::Flats))) {
			Color conc(0.78f, 0.77f, 0.74f);
			RBox(b, origin, rot, 0.0f, 0.02f, 0.0f, 0.90f, 0.04f, 0.90f, Color(0.50f, 0.52f, 0.48f), 5.0f, 0.1f);
			RBox(b, origin, rot, 0.0f, 0.36f, 0.0f, 0.84f, 0.64f, 0.48f, conc, 5.0f, 0.14f);
			for (int g = 0; g < 3; g++) {
				RBox(b, origin, rot, 0.0f, 0.20f + g * 0.16f, 0.26f, 0.84f, 0.028f, 0.07f, white_trim, 5.0f, 0.12f);
			}
		} else {
			Color brick_r = ((h & 1) == 0) ? Color(0.58f, 0.28f, 0.20f) : Color(0.46f, 0.26f, 0.20f);
			Color rcol = ((h >> 3) & 1) ? clay_roof : slate_roof;
			RBox(b, origin, rot, 0.0f, 0.02f, 0.0f, 0.88f, 0.04f, 0.86f, Color(0.52f, 0.50f, 0.46f), 7.0f, 0.0f);
			RBox(b, origin, rot, 0.0f, 0.22f, 0.0f, 0.84f, 0.36f, 0.50f, brick_r, 0.0f, 0.42f);
			RRoof(b, origin, rot, 0.0f, 0.40f, 0.0f, 0.86f, 0.56f, 0.20f, true, rcol, 2.0f, 0.28f, &brick_r, 0.0f, 0.42f);
			// Individual rowhouse party-wall front doors & crisp white window bays
			for (float rx : {-0.26f, 0.0f, 0.26f}) {
				RBox(b, origin, rot, rx - 0.05f, 0.13f, 0.258f, 0.075f, 0.12f, 0.014f, white_trim, 4.0f, 0.72f);
				RBox(b, origin, rot, rx + 0.05f, 0.22f, 0.258f, 0.085f, 0.12f, 0.014f, glass_c, 6.0f, 0.20f);
			}
			// Tiny Dutch front garden hedge
			b.add_foliage_cluster(RPos(origin, rot, -0.32f, 0.05f, 0.38f), 0.08f, 0.06f, 0.06f, 6, leaf_c, 3.0f);
		}
		return true;
	}

	if (style == static_cast<uint8_t>(Godot3DArchStyle::ZaanTimber)) {
		// Authentic Zaanstreek green wooden clapboard cottage with bright white gable trim & orange clay roof
		Color zaan_green = ((h & 1) == 0) ? Color(0.16f, 0.38f, 0.22f) : Color(0.20f, 0.44f, 0.25f);
		RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 0.82f, 0.05f, 0.80f, Color(0.50f, 0.48f, 0.44f), 7.0f, 0.0f);
		RBox(b, origin, rot, 0.0f, 0.21f, 0.0f, 0.62f, 0.32f, 0.56f, zaan_green, 4.0f, 0.72f);
		RBox(b, origin, rot, 0.0f, 0.085f, 0.285f, 0.64f, 0.06f, 0.018f, Color(0.52f, 0.28f, 0.20f), 7.0f, 0.0f);
		RBox(b, origin, rot, 0.0f, 0.20f, 0.288f, 0.14f, 0.14f, 0.016f, white_trim, 4.0f, 0.72f);
		RBox(b, origin, rot, 0.0f, 0.20f, 0.294f, 0.10f, 0.10f, 0.012f, glass_c, 6.0f, 0.20f);
		RRoof(b, origin, rot, 0.0f, 0.37f, 0.0f, 0.68f, 0.62f, 0.26f, false, clay_roof, 2.0f, 0.25f, &zaan_green, 4.0f, 0.72f);
		// Bright white Zaan bargeboards & tiny finial spike
		RBox(b, origin, rot, 0.0f, 0.635f, 0.315f, 0.045f, 0.08f, 0.025f, white_trim, 4.0f, 0.72f);
		b.add_foliage_cluster(RPos(origin, rot, 0.33f, 0.06f, 0.30f), 0.075f, 0.065f, 0.075f, 6, leaf_c, 3.0f);
		return true;
	}

	if (style == static_cast<uint8_t>(Godot3DArchStyle::DamrakDancingHouses)) {
		// Iconic East-Damrak waterfront row ("De Dansende Huisjes aan het Damrak"):
		// 3 ultra-narrow tall 17th-c merchant houses leaning playfully on timber piles straight out of the quay!
		HouseDetail3D::DiagRotGuard dance_guard{ b, b.verts.size(), origin, is_diag, 1.0f };
		static const Color kDamrakDance[8] = {
			Color(0.58f, 0.17f, 0.14f), // Rich Dutch oxblood red
			Color(0.36f, 0.21f, 0.14f), // Warm gingerbread brown
			Color(0.12f, 0.28f, 0.18f), // Deep Amsterdam bottle green
			Color(0.76f, 0.60f, 0.28f), // Warm mustard ochre
			Color(0.64f, 0.28f, 0.16f), // Rich terracotta
			Color(0.18f, 0.19f, 0.22f), // Dark charcoal-slate
			Color(0.38f, 0.15f, 0.17f), // Deep burgundy-plum
			Color(0.80f, 0.75f, 0.65f), // Warm sandstone cream
		};
		static const float kLeanPattern[8] = { -0.078f, 0.068f, -0.056f, 0.082f, -0.064f, 0.054f, -0.086f, 0.072f };
		const Color quay_wood(0.28f, 0.19f, 0.12f);
		const Color piling_wood(0.20f, 0.13f, 0.08f);
		const Color shutter_green(0.10f, 0.26f, 0.16f);

		// Continuous dark weathered timber waterfront quay & mooring piles along the +Z canal edge
		RBox(b, origin, rot, 0.0f, 0.028f, 0.06f, 1.24f, 0.056f, 0.86f, quay_wood, 4.0f, 0.72f);
		for (int pi = 0; pi < 5; pi++) {
			float px = -0.48f + pi * 0.24f;
			b.add_prism_cone(RPos(origin, rot, px, -0.02f, 0.44f), 0.026f, 0.022f, 0.15f, 6, piling_wood, 4.0f, 0.72f);
		}

		// Slightly wider row width (1.08) seals diagonal tile seams into one unbroken Amsterdam postcard facade!
		const float total_w = 1.08f;
		const float bay_w = total_w / 3.0f;
		const float depth = 0.62f;
		for (int i = 0; i < 3; i++) {
			const uint32_t rh = HashTileCoord(tx * 11 + i, ty * 17 + i, td.house_style + 73U);
			const int cidx = (tx * 3 + ty * 5 + i * 2) & 7;
			const float cx = -total_w * 0.5f + bay_w * (static_cast<float>(i) + 0.5f);
			const float bh = 0.76f + static_cast<float>((rh + i * 2) % 5) * 0.070f; // 0.76..1.04
			const float bd = depth - static_cast<float>((rh >> 3) % 2) * 0.04f;
			const float zf = 0.04f + bd * 0.5f;
			const Color wc = kDamrakDance[cidx];
			const Color rc = ((cidx + i) & 1) ? slate_roof : clay_roof;
			const int gtype = static_cast<int>((tx + ty + i) % 4); // stepped(0), bell(1), neck(2), spout(3)
			const float lean = kLeanPattern[(tx * 2 + ty * 3 + i * 3) & 7];

			const size_t hv0 = b.verts.size();
			// Low stone souterrain base on timber pilings
			RBox(b, origin, rot, cx, 0.088f, 0.04f, bay_w - 0.008f, 0.076f, bd, stone_plinth, 7.0f, 0.0f);
			// Tall ultra-narrow painted brick facade
			RBox(b, origin, rot, cx, 0.126f + bh * 0.5f, 0.04f, bay_w - 0.008f, bh, bd, wc, 0.0f, 0.42f);
			// 4-5 rows of crisp bright-white Dutch multi-pane sash windows
			const int rows = (bh >= 0.90f) ? 5 : 4;
			for (int r = 0; r < rows; r++) {
				float wy = 0.22f + static_cast<float>(r) * (bh - 0.14f) / static_cast<float>(rows);
				for (float wx : {-bay_w * 0.22f, bay_w * 0.22f}) {
					RBox(b, origin, rot, cx + wx, wy, zf + 0.006f, bay_w * 0.28f, 0.098f, 0.014f, white_trim, 4.0f, 0.72f);
					RBox(b, origin, rot, cx + wx, wy, zf + 0.011f, bay_w * 0.21f, 0.078f, 0.010f, glass_c, 6.0f, 0.20f);
					if (r == 0 && ((cidx + i) & 1) == 0) {
						// Classic dark-green wooden shutters on ground/parlor windows
						RBox(b, origin, rot, cx + wx - bay_w * 0.16f, wy, zf + 0.009f, bay_w * 0.07f, 0.092f, 0.010f, shutter_green, 4.0f, 0.65f);
						RBox(b, origin, rot, cx + wx + bay_w * 0.16f, wy, zf + 0.009f, bay_w * 0.07f, 0.092f, 0.010f, shutter_green, 4.0f, 0.65f);
					}
				}
			}
			// Warm front entrance door & small waterfront window
			RBox(b, origin, rot, cx, 0.155f, zf + 0.009f, bay_w * 0.30f, 0.11f, 0.014f, shutter_green, 4.0f, 0.72f);
			// Steep dark pitched tile roof + iconic stepped/bell/neck/spout gable + hoisting beam
			RRoof(b, origin, rot, cx, 0.126f + bh, 0.04f, bay_w - 0.008f, bd + 0.02f, 0.19f, false, rc, 2.0f, 0.35f, &wc, 0.0f, 0.42f);
			AddDutchGable(b, origin, rot, cx, 0.126f + bh, zf, bay_w - 0.006f, 0.22f, gtype, wc, white_trim, rc, true);
			// Whimsical real-world timber-pile lean!
			TiltRangeX(b, hv0, origin + Vector3(0.0f, 0.056f, 0.0f), rot, lean);
		}
		return true;
	}

	if (style == static_cast<uint8_t>(Godot3DArchStyle::DamrakBoulevard)) {
		// West Damrak Grand Boulevard (Damrak 6-98): 19th-c Dutch Neo-Renaissance & Eclectic commercial townhouses
		// featuring golden-lit ground-floor shopfronts, colorful striped awnings, bay windows, mansards & gables!
		HouseDetail3D::DiagRotGuard blvd_guard{ b, b.verts.size(), origin, is_diag, 1.0f };
		static const Color kBlvdWall[5] = {
			Color(0.58f, 0.22f, 0.16f), // Warm Neo-Renaissance red brick
			Color(0.86f, 0.82f, 0.72f), // Cream Dutch sandstone
			Color(0.72f, 0.56f, 0.34f), // Golden-ochre Jugendstil brick
			Color(0.40f, 0.18f, 0.15f), // Dark burgundy-brown brick
			Color(0.88f, 0.85f, 0.78f), // Pale limestone facade
		};
		static const Color kAwnings[4] = {
			Color(0.80f, 0.18f, 0.16f), // Crimson cafe awning
			Color(0.14f, 0.38f, 0.24f), // Bottle green awning
			Color(0.16f, 0.34f, 0.62f), // Royal navy awning
			Color(0.86f, 0.64f, 0.18f), // Golden ochre awning
		};
		const Color sandstone_trim(0.90f, 0.86f, 0.76f);
		const Color shop_glow(1.0f, 0.88f, 0.58f);
		const Color brass_dark(0.24f, 0.20f, 0.14f);
		const Color copper_c(0.28f, 0.62f, 0.50f);

		// Wide pale sandstone boulevard pavement base
		RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 1.16f, 0.05f, 0.84f, Color(0.62f, 0.59f, 0.55f), 7.0f, 0.0f);

		const float total_w = 1.06f;
		const float bay_w = 0.53f;
		const float depth = 0.64f;
		const float zf = depth * 0.5f;
		for (int i = 0; i < 2; i++) {
			const uint32_t rh = HashTileCoord(tx * 7 + i, ty * 13 + i, td.house_style + 41U);
			const float cx = -total_w * 0.5f + bay_w * (static_cast<float>(i) + 0.5f);
			const float bh = 0.82f + static_cast<float>((rh + i) % 5) * 0.075f; // 0.82..1.12
			const Color wc = kBlvdWall[(tx * 2 + ty * 3 + i) % 5];
			const Color awn_c = kAwnings[(tx + ty * 2 + i) & 3];

			// Ground-floor illuminated shopfront & cafe terrace base
			RBox(b, origin, rot, cx, 0.16f, 0.0f, bay_w - 0.008f, 0.22f, depth, brass_dark, 5.0f, 0.25f);
			RBox(b, origin, rot, cx, 0.155f, zf + 0.006f, bay_w * 0.82f, 0.17f, 0.014f, shop_glow, 6.0f, 0.78f);
			// Vertical shop pilasters
			RBox(b, origin, rot, cx - bay_w * 0.44f, 0.16f, zf + 0.010f, 0.032f, 0.22f, 0.022f, sandstone_trim, 7.0f, 0.0f);
			RBox(b, origin, rot, cx + bay_w * 0.44f, 0.16f, zf + 0.010f, 0.032f, 0.22f, 0.022f, sandstone_trim, 7.0f, 0.0f);
			// Projecting colorful striped street awning
			RRoof(b, origin, rot, cx, 0.25f, zf + 0.068f, bay_w * 0.90f, 0.14f, 0.048f, true, awn_c, 4.0f, 0.65f, &white_trim, 4.0f, 0.65f);
			RBox(b, origin, rot, cx, 0.238f, zf + 0.132f, bay_w * 0.90f, 0.026f, 0.012f, white_trim, 4.0f, 0.65f);

			// Upper 19th-century masonry stories + sandstone horizontal stringcourses (speklagen)
			const float upper_h = bh - 0.22f;
			RBox(b, origin, rot, cx, 0.27f + upper_h * 0.5f, 0.0f, bay_w - 0.008f, upper_h, depth, wc, 0.0f, 0.42f);
			for (int band = 0; band < 3; band++) {
				float by = 0.28f + static_cast<float>(band) * (upper_h * 0.48f);
				RBox(b, origin, rot, cx, by, 0.0f, bay_w + 0.004f, 0.032f, depth + 0.018f, sandstone_trim, 7.0f, 0.0f);
			}
			// 3 upper rows of tall white-framed Dutch boulevard windows
			for (int r = 0; r < 3; r++) {
				float wy = 0.38f + static_cast<float>(r) * (upper_h - 0.12f) / 3.0f;
				for (float wx : {-bay_w * 0.24f, bay_w * 0.24f}) {
					RBox(b, origin, rot, cx + wx, wy, zf + 0.006f, bay_w * 0.28f, 0.11f, 0.014f, sandstone_trim, 7.0f, 0.0f);
					RBox(b, origin, rot, cx + wx, wy, zf + 0.011f, bay_w * 0.21f, 0.088f, 0.010f, glass_c, 6.0f, 0.22f);
				}
			}
			// Projecting bay window (erker) or wrought-iron balcony on alternating bays
			if (((rh + i) & 1) == 0) {
				RBox(b, origin, rot, cx, 0.40f, zf + 0.038f, bay_w * 0.48f, 0.20f, 0.075f, sandstone_trim, 7.0f, 0.0f);
				RBox(b, origin, rot, cx, 0.41f, zf + 0.078f, bay_w * 0.36f, 0.12f, 0.010f, glass_c, 6.0f, 0.24f);
			} else {
				RBox(b, origin, rot, cx, 0.33f, zf + 0.042f, bay_w * 0.72f, 0.022f, 0.085f, sandstone_trim, 7.0f, 0.0f);
				RBox(b, origin, rot, cx, 0.365f, zf + 0.080f, bay_w * 0.72f, 0.048f, 0.014f, Color(0.14f, 0.16f, 0.18f), 5.0f, 0.80f);
			}
			// Steep slate mansard roof + dormer + ornate Neo-Renaissance gable
			RRoof(b, origin, rot, cx, 0.27f + upper_h, 0.0f, bay_w, depth + 0.02f, 0.22f, true, slate_roof, 2.0f, 0.42f, &wc, 0.0f, 0.42f);
			AddDutchGable(b, origin, rot, cx, 0.27f + upper_h, zf, bay_w - 0.01f, 0.22f, (rh >> 3) % 3, wc, sandstone_trim, slate_roof, false);
			if ((rh % 5u) == 0u) {
				b.add_prism_cone(RPos(origin, rot, cx, 0.49f + upper_h, zf - 0.04f), 0.055f, 0.010f, 0.20f, 8, copper_c, 5.0f, 0.55f);
			}
		}
		return true;
	}
	if (style == static_cast<uint8_t>(Godot3DArchStyle::OverhoeksWaterfront)) {
		return AddOverhoeksWaterfrontHouse(b, td, origin, tx, ty, rot, is_diag);
	}
	return false;
}

#include "openttd_amsterdam_100_ext.inl"
#include "openttd_overhoeks_3d.inl"

// =============================================================================
// 20 Bespoke 3D Amsterdam Landmarks
// =============================================================================
inline bool TryAddLandmark(MeshData &b, const Godot3DTileData &td, const Vector3 &tile_center)
{
	if (td.landmark_id == 0 || td.landmark_id == static_cast<uint8_t>(Godot3DLandmarkKind::MagereBrugMarker)) {
		return false;
	}
	// Multi-tile sub-tiles: suppress default OpenTTD house without duplicating landmark!
	if ((td.arch_facing & 0x40) != 0 || td.dir != 0) {
		return true;
	}

	const int rot = (td.arch_facing & 0x80) ? static_cast<int>(td.arch_facing & 3) : 0;
	const auto kind = static_cast<Godot3DLandmarkKind>(td.landmark_id);

	// Shared architectural palette
	const Color brick_red(0.56f, 0.22f, 0.16f);
	const Color brick_dark(0.42f, 0.18f, 0.14f);
	const Color sandstone(0.84f, 0.79f, 0.68f);
	const Color pale_stone(0.88f, 0.85f, 0.78f);
	const Color travertine(0.92f, 0.90f, 0.84f);
	const Color slate(0.20f, 0.22f, 0.26f);
	const Color copper_green(0.28f, 0.62f, 0.50f);
	const Color gold(0.92f, 0.74f, 0.24f);
	const Color white_c(0.95f, 0.95f, 0.93f);
	const Color iron_c(0.18f, 0.20f, 0.24f);
	const Color glass_blue(0.28f, 0.50f, 0.68f);
	const Color zaan_green(0.16f, 0.39f, 0.22f);
	const Color leaf_c(0.20f, 0.46f, 0.18f);

	// Footprints centered cleanly relative to north tile (tile_center is center of (0,0) tile)
	const Vector3 c6x2 = tile_center + Vector3(2.5f, 0.0f, 0.5f);
	const Vector3 c4x2 = tile_center + Vector3(1.5f, 0.0f, 0.5f);
	const Vector3 c4x1 = tile_center + Vector3(1.5f, 0.0f, 0.0f);
	const Vector3 c3x4 = tile_center + Vector3(1.0f, 0.0f, 1.5f);
	const Vector3 c3x3 = tile_center + Vector3(1.0f, 0.0f, 1.0f);
	const Vector3 c3x2 = tile_center + Vector3(1.0f, 0.0f, 0.5f);
	const Vector3 c3x1 = tile_center + Vector3(1.0f, 0.0f, 0.0f);
	const Vector3 c2x3 = tile_center + Vector3(0.5f, 0.0f, 1.0f);
	const Vector3 c2x2 = tile_center + Vector3(0.5f, 0.0f, 0.5f);
	const Vector3 c2x1 = tile_center + Vector3(0.5f, 0.0f, 0.0f);
	const Vector3 c1x2 = tile_center + Vector3(0.0f, 0.0f, 0.5f);
	const Vector3 c1x1 = tile_center;

	switch (kind) {
		case Godot3DLandmarkKind::CentraalStation: { // Monumental 6x2 Cuypers Neo-Renaissance palace + twin vaulted glass trainsheds!
			RBox(b, c6x2, rot, 0.0f, 0.03f, 0.0f, 5.92f, 0.06f, 1.94f, sandstone, 7.0f, 0.0f);
			// Sweeping red-brick Neo-Renaissance front palace wing facing south (+Z) onto Stationsplein
			RBox(b, c6x2, rot, 0.0f, 0.42f, 0.46f, 5.76f, 0.72f, 0.62f, brick_red, 0.0f, 0.42f);
			RBox(b, c6x2, rot, 0.0f, 0.24f, 0.46f, 5.80f, 0.055f, 0.66f, sandstone, 7.0f, 0.0f);
			RBox(b, c6x2, rot, 0.0f, 0.48f, 0.46f, 5.80f, 0.055f, 0.66f, sandstone, 7.0f, 0.0f);
			RBox(b, c6x2, rot, 0.0f, 0.75f, 0.46f, 5.82f, 0.055f, 0.68f, sandstone, 7.0f, 0.0f);
			// Repeating dark-glass arched window bays across the front facade
			for (int i = -11; i <= 11; i++) {
				if (std::abs(i) <= 2) continue;
				float wx = static_cast<float>(i) * 0.23f;
				RBox(b, c6x2, rot, wx, 0.36f, 0.778f, 0.11f, 0.16f, 0.018f, glass_blue, 6.0f, 0.22f);
				RBox(b, c6x2, rot, wx, 0.61f, 0.778f, 0.11f, 0.16f, 0.018f, glass_blue, 6.0f, 0.22f);
			}
			RRoof(b, c6x2, rot, 0.0f, 0.78f, 0.46f, 5.78f, 0.68f, 0.28f, true, slate, 2.0f, 0.40f, &brick_red, 0.0f, 0.42f);
			// Grand central projecting Royal Entrance Pavilion
			RBox(b, c6x2, rot, 0.0f, 0.54f, 0.58f, 1.16f, 0.96f, 0.54f, brick_red, 0.0f, 0.42f);
			RBox(b, c6x2, rot, 0.0f, 0.54f, 0.855f, 0.98f, 0.84f, 0.04f, sandstone, 7.0f, 0.0f);
			RBox(b, c6x2, rot, 0.0f, 0.24f, 0.875f, 0.46f, 0.36f, 0.04f, iron_c, 6.0f, 0.15f);
			b.add_prism_cone(RPos(c6x2, rot, 0.0f, 0.68f, 0.875f), 0.14f, 0.14f, 0.04f, 10, Color(0.95f, 0.84f, 0.46f), 6.0f, 0.90f);
			RRoof(b, c6x2, rot, 0.0f, 1.02f, 0.58f, 1.22f, 0.58f, 0.32f, false, slate, 2.0f, 0.40f, &sandstone, 7.0f, 0.0f);
			// Twin iconic Clock & Wind-Vane Towers rising to y=2.10!
			for (float sx : {-1.12f, 1.12f}) {
				RBox(b, c6x2, rot, sx, 0.78f, 0.56f, 0.48f, 1.44f, 0.48f, brick_red, 0.0f, 0.42f);
				RBox(b, c6x2, rot, sx, 0.78f, 0.56f, 0.52f, 0.08f, 0.52f, sandstone, 7.0f, 0.0f);
				RBox(b, c6x2, rot, sx, 1.42f, 0.56f, 0.52f, 0.08f, 0.52f, sandstone, 7.0f, 0.0f);
				RBox(b, c6x2, rot, sx, 1.18f, 0.808f, 0.24f, 0.24f, 0.024f, white_c, 6.0f, 0.92f);
				b.add_prism_cone(RPos(c6x2, rot, sx, 1.50f, 0.56f), 0.30f, 0.03f, 0.48f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
				b.add_prism_cone(RPos(c6x2, rot, sx, 1.98f, 0.56f), 0.03f, 0.008f, 0.14f, 6, gold, 5.0f, 0.85f);
			}
			// Twin Eastern & Western Royal Corner Pavilions (y=1.44)
			for (float sx : {-2.56f, 2.56f}) {
				RBox(b, c6x2, rot, sx, 0.54f, 0.48f, 0.62f, 0.96f, 0.66f, brick_red, 0.0f, 0.42f);
				RBox(b, c6x2, rot, sx, 0.98f, 0.48f, 0.66f, 0.07f, 0.70f, sandstone, 7.0f, 0.0f);
				b.add_prism_cone(RPos(c6x2, rot, sx, 1.02f, 0.48f), 0.42f, 0.04f, 0.34f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
				b.add_prism_cone(RPos(c6x2, rot, sx, 1.36f, 0.48f), 0.025f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
			}
			// Twin sweeping vaulted blue-glass & iron arched train sheds braced by 9 arch ribs
			b.add_cylinder_h(RPos(c6x2, rot, -2.78f, 0.28f, -0.18f), RPos(c6x2, rot, 2.78f, 0.28f, -0.18f), 0.34f, 12, glass_blue, 6.0f, 0.22f);
			b.add_cylinder_h(RPos(c6x2, rot, -2.78f, 0.24f, -0.68f), RPos(c6x2, rot, 2.78f, 0.24f, -0.68f), 0.30f, 12, glass_blue, 6.0f, 0.22f);
			for (int ri = -4; ri <= 4; ri++) {
				float rx = static_cast<float>(ri) * 0.68f;
				RBox(b, c6x2, rot, rx, 0.34f, -0.18f, 0.045f, 0.60f, 0.68f, iron_c, 5.0f, 0.85f);
				RBox(b, c6x2, rot, rx, 0.29f, -0.68f, 0.045f, 0.52f, 0.60f, iron_c, 5.0f, 0.85f);
			}
			return true;
		}
		case Godot3DLandmarkKind::RoyalPalaceDam: { // Monumental 3x4 Bentheim sandstone Dutch Classical palace facing east onto Dam Square
			// Full Bentheim sandstone terrace plinth (local X=4 tiles N-S, local Z=3 tiles E-W, +Z = east facade onto Dam Square)
			RBox(b, c3x4, rot, 0.0f, 0.035f, 0.0f, 3.92f, 0.07f, 2.88f, Color(0.60f, 0.58f, 0.54f), 7.0f, 0.0f);
			// Grand pale Bentheim sandstone classical main block
			RBox(b, c3x4, rot, 0.0f, 0.49f, 0.0f, 3.68f, 0.84f, 2.52f, pale_stone, 7.0f, 0.0f);
			// Rusticated ground-floor base plinth & 7 arched Dam Square entrance portals
			RBox(b, c3x4, rot, 0.0f, 0.16f, 0.0f, 3.74f, 0.18f, 2.58f, sandstone, 7.0f, 0.0f);
			// Projecting central 5-bay pavilion + flanking north/south corner pavilions
			RBox(b, c3x4, rot, 0.0f, 0.52f, 0.0f, 1.24f, 0.90f, 2.66f, pale_stone, 7.0f, 0.0f);
			for (float px : {-1.48f, 1.48f}) {
				RBox(b, c3x4, rot, px, 0.51f, 0.0f, 0.72f, 0.88f, 2.64f, pale_stone, 7.0f, 0.0f);
			}
			// 7 dark arched entrance portals along the east (+Z) central arcade facing Dam Square
			for (int a = -3; a <= 3; a++) {
				RBox(b, c3x4, rot, static_cast<float>(a) * 0.155f, 0.165f, 1.335f, 0.095f, 0.165f, 0.025f, Color(0.11f, 0.12f, 0.15f), 6.0f, 0.15f);
			}
			// Rhythmic Corinthian pilasters & two tiers of tall recessed classical windows (front + back)
			for (float sx : {-1.72f, -1.52f, -1.32f, -1.12f, -0.88f, -0.68f, -0.44f, -0.22f, 0.0f, 0.22f, 0.44f, 0.68f, 0.88f, 1.12f, 1.32f, 1.52f, 1.72f}) {
				bool in_center = (std::abs(sx) <= 0.62f);
				bool in_corner = (std::abs(sx) >= 1.12f);
				float z_off = in_center ? 1.345f : (in_corner ? 1.335f : 1.275f);
				for (float sgn : {-1.0f, 1.0f}) {
					RBox(b, c3x4, rot, sx, 0.56f, sgn * z_off, 0.048f, 0.72f, 0.032f, sandstone, 7.0f, 0.0f);
				}
			}
			for (int wi = -7; wi <= 7; wi++) {
				float wx = static_cast<float>(wi) * 0.22f;
				if (std::abs(std::abs(wx) - 0.88f) < 0.06f) continue;
				bool in_center = (std::abs(wx) <= 0.58f);
				bool in_corner = (std::abs(wx) >= 1.12f);
				float z_off = in_center ? 1.338f : (in_corner ? 1.328f : 1.268f);
				for (float sgn : {-1.0f, 1.0f}) {
					for (float wy : {0.43f, 0.69f}) {
						RBox(b, c3x4, rot, wx, wy, sgn * z_off, 0.115f, 0.175f, 0.018f, Color(0.18f, 0.24f, 0.32f), 6.0f, 0.20f);
					}
				}
			}
			// Carved sandstone cornice, frieze & rooftop balustrade
			RBox(b, c3x4, rot, 0.0f, 0.94f, 0.0f, 3.80f, 0.07f, 2.72f, sandstone, 7.0f, 0.0f);
			RBox(b, c3x4, rot, 0.0f, 0.995f, 0.0f, 3.74f, 0.045f, 2.66f, travertine, 7.0f, 0.0f);
			// Steep dark-slate hipped roof covering the entire palace wing
			RRoof(b, c3x4, rot, 0.0f, 0.975f, 0.0f, 3.72f, 2.56f, 0.28f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			// Sculpted triangular classical tympanum pediments (front & back)
			for (float sgn : {-1.0f, 1.0f}) {
				RRoof(b, c3x4, rot, 0.0f, 0.975f, sgn * 1.26f, 1.28f, 0.26f, 0.28f, false, pale_stone, 7.0f, 0.0f, &travertine, 7.0f, 0.0f);
				// Corner pavilion low slate pyramidal caps
				for (float px : {-1.48f, 1.48f}) {
					b.add_prism_cone(RPos(c3x4, rot, px, 1.015f, sgn * 1.26f), 0.11f, 0.02f, 0.18f, 6, slate, 2.0f, 0.45f);
				}
			}
			// Iconic octagonal Bentheim sandstone & dark-slate domed clock cupola + gilded Atlas spire (y ≈ 2.05)
			b.add_prism_cone(RPos(c3x4, rot, 0.0f, 1.18f, 0.18f), 0.36f, 0.34f, 0.34f, 8, sandstone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c3x4, rot, 0.0f, 1.52f, 0.18f), 0.37f, 0.16f, 0.26f, 8, slate, 2.0f, 0.45f);
			b.add_prism_cone(RPos(c3x4, rot, 0.0f, 1.78f, 0.18f), 0.15f, 0.08f, 0.12f, 8, travertine, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c3x4, rot, 0.0f, 1.90f, 0.18f), 0.055f, 0.010f, 0.18f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::NationalMonument: { // 1x1 Dam Square white travertine obelisk on paved stone plinth
			RBox(b, c1x1, rot, 0.0f, 0.04f, 0.0f, 0.98f, 0.08f, 0.98f, Color(0.70f, 0.68f, 0.64f), 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.08f, 0), 0.34f, 0.24f, 0.12f, 10, travertine, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.20f, 0), 0.12f, 0.06f, 1.08f, 8, travertine, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.28f, 0), 0.06f, 0.01f, 0.10f, 8, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::Rijksmuseum: { // Monumental 6x2 Cuypers Neo-Gothic palace facing SOUTH (+Z) onto Museumplein!
			RBox(b, c6x2, rot, 0.0f, 0.03f, 0.0f, 5.92f, 0.06f, 1.94f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Twin sweeping Neo-Gothic red-brick & sandstone gallery wings
			for (float sx : {-1.68f, 1.68f}) {
				RBox(b, c6x2, rot, sx, 0.42f, 0.0f, 2.16f, 0.72f, 1.54f, brick_red, 0.0f, 0.42f);
				// Horizontal sandstone stringcourses & tall Gothic gallery windows
				for (float sy : {0.26f, 0.52f, 0.76f}) {
					RBox(b, c6x2, rot, sx, sy, 0.0f, 2.20f, 0.042f, 1.58f, sandstone, 7.0f, 0.0f);
				}
				for (int wi = -3; wi <= 3; wi++) {
					float wx = sx + static_cast<float>(wi) * 0.26f;
					RBox(b, c6x2, rot, wx, 0.44f,  0.778f, 0.13f, 0.34f, 0.020f, glass_blue, 6.0f, 0.24f);
					RBox(b, c6x2, rot, wx, 0.44f, -0.778f, 0.13f, 0.34f, 0.020f, glass_blue, 6.0f, 0.24f);
				}
				RRoof(b, c6x2, rot, sx, 0.78f, 0.0f, 2.22f, 1.60f, 0.28f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
				// Glowing glazed interior atrium skylight
				RBox(b, c6x2, rot, sx * 0.88f, 0.96f, 0.0f, 0.92f, 0.06f, 0.62f, Color(0.56f, 0.76f, 0.90f), 6.0f, 0.30f);
			}
			// Iconic central elevated Gallery of Honour bridge over the open dark-vaulted Passage tunnel!
			RBox(b, c6x2, rot, 0.0f, 0.64f, 0.0f, 1.34f, 0.56f, 1.48f, brick_red, 0.0f, 0.42f);
			RBox(b, c6x2, rot, 0.0f, 0.21f, 0.0f, 0.54f, 0.30f, 1.56f, Color(0.11f, 0.12f, 0.15f), 7.0f, 0.0f);
			for (float px : {-0.38f, 0.38f}) {
				RBox(b, c6x2, rot, px, 0.21f, 0.0f, 0.24f, 0.30f, 1.54f, sandstone, 7.0f, 0.0f);
			}
			RRoof(b, c6x2, rot, 0.0f, 0.92f, 0.0f, 1.40f, 1.54f, 0.30f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// Sculpted central south gable with gilded reliefs facing Museumplein & reflection pond
			RBox(b, c6x2, rot, 0.0f, 0.72f, 0.76f, 0.76f, 0.48f, 0.08f, sandstone, 7.0f, 0.0f);
			RBox(b, c6x2, rot, 0.0f, 0.72f, 0.805f, 0.48f, 0.18f, 0.024f, gold, 5.0f, 0.85f);
			// Twin soaring pointed Neo-Gothic central towers (y ≈ 2.38!)
			for (float sx : {-0.76f, 0.76f}) {
				RBox(b, c6x2, rot, sx, 0.79f, 0.58f, 0.42f, 1.46f, 0.42f, brick_dark, 0.0f, 0.42f);
				for (float gy : {0.72f, 1.18f, 1.52f}) {
					RBox(b, c6x2, rot, sx, gy, 0.58f, 0.48f, 0.065f, 0.48f, sandstone, 7.0f, 0.0f);
				}
				b.add_prism_cone(RPos(c6x2, rot, sx, 1.55f, 0.58f), 0.27f, 0.020f, 0.76f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
				b.add_prism_cone(RPos(c6x2, rot, sx, 2.31f, 0.58f), 0.028f, 0.008f, 0.14f, 4, gold, 5.0f, 0.85f);
			}
			// 4 grand corner pavilions with steep hipped slate spires & golden ridge crests
			for (float sx : {-2.64f, 2.64f}) {
				for (float sz : {-0.66f, 0.66f}) {
					RBox(b, c6x2, rot, sx, 0.52f, sz, 0.46f, 0.92f, 0.46f, brick_red, 0.0f, 0.42f);
					RBox(b, c6x2, rot, sx, 0.96f, sz, 0.52f, 0.06f, 0.52f, sandstone, 7.0f, 0.0f);
					b.add_prism_cone(RPos(c6x2, rot, sx, 0.99f, sz), 0.30f, 0.024f, 0.42f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
					b.add_prism_cone(RPos(c6x2, rot, sx, 1.41f, sz), 0.022f, 0.008f, 0.10f, 4, gold, 5.0f, 0.85f);
				}
			}
			return true;
		}
		case Godot3DLandmarkKind::Westerkerk: { // 1x2 Renaissance church + towering Westertoren w/ Imperial Crown
			RBox(b, c1x2, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 1.92f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Nave
			RBox(b, c1x2, rot, 0.0f, 0.34f, -0.22f, 0.76f, 0.56f, 1.24f, brick_red, 0.0f, 0.42f);
			RRoof(b, c1x2, rot, 0.0f, 0.62f, -0.22f, 0.82f, 1.28f, 0.28f, false, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// Iconic tiered Westertoren!
			RBox(b, c1x2, rot, 0.0f, 0.56f, 0.60f, 0.38f, 1.00f, 0.38f, brick_red, 0.0f, 0.42f);
			RBox(b, c1x2, rot, 0.0f, 1.26f, 0.60f, 0.30f, 0.44f, 0.30f, sandstone, 7.0f, 0.0f);
			RBox(b, c1x2, rot, 0.0f, 1.62f, 0.60f, 0.22f, 0.30f, 0.22f, pale_stone, 7.0f, 0.0f);
			// Blue & gold Imperial Crown of Emperor Maximilian!
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 1.77f, 0.60f), 0.14f, 0.10f, 0.16f, 8, Color(0.16f, 0.36f, 0.72f), 5.0f, 0.80f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 1.93f, 0.60f), 0.07f, 0.01f, 0.14f, 8, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::OudeKerk: { // Monumental 3x3 Gothic brick hall church + 67m tiered white lantern belfry spire
			// Full weathered cobblestone & sandstone church terrace plinth
			RBox(b, c3x3, rot, 0.0f, 0.03f, 0.0f, 2.88f, 0.06f, 2.88f, Color(0.52f, 0.49f, 0.45f), 7.0f, 0.0f);
			// Broad triple-aisle Gothic brick hall nave + projecting transepts & side chapels
			RBox(b, c3x3, rot, 0.0f, 0.38f, -0.18f, 1.88f, 0.64f, 2.08f, brick_dark, 0.0f, 0.42f);
			RBox(b, c3x3, rot, 0.0f, 0.34f, -0.10f, 2.56f, 0.56f, 1.12f, brick_red, 0.0f, 0.42f);
			// Gothic sandstone buttresses & tall pointed lancet windows along flanks
			for (float bz : {-0.96f, -0.52f, -0.08f, 0.36f, 0.78f}) {
				for (float sgn : {-1.0f, 1.0f}) {
					RBox(b, c3x3, rot, sgn * 0.98f, 0.34f, bz, 0.14f, 0.56f, 0.12f, sandstone, 7.0f, 0.0f);
					if (bz < 0.70f && std::abs(bz + 0.10f) > 0.25f) {
						RBox(b, c3x3, rot, sgn * 0.945f, 0.40f, bz + 0.22f, 0.025f, 0.34f, 0.16f, Color(0.20f, 0.28f, 0.40f), 6.0f, 0.24f);
					}
				}
			}
			// Steep multi-gabled dark-slate cruciform roofs
			RRoof(b, c3x3, rot, 0.0f, 0.70f, -0.18f, 1.94f, 2.14f, 0.32f, false, slate, 2.0f, 0.45f, &brick_dark, 0.0f, 0.42f);
			RRoof(b, c3x3, rot, 0.0f, 0.62f, -0.10f, 2.62f, 1.18f, 0.30f, true, slate, 2.0f, 0.45f, &brick_red, 0.0f, 0.42f);
			// Slender eastern crossing ridge turret (vieringtorentje) with gilded vane
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 0.96f, -0.44f), 0.11f, 0.085f, 0.24f, 8, slate, 2.0f, 0.45f);
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 1.20f, -0.44f), 0.10f, 0.012f, 0.34f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 1.54f, -0.44f), 0.018f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
			// Iconic 67m Oude Kerk West Tower (lz=+1.00f facing Oudekerksplein West!)
			RBox(b, c3x3, rot, 0.0f, 0.65f, 1.00f, 0.64f, 1.18f, 0.64f, brick_red, 0.0f, 0.42f);
			// Gothic louvered belfry arches & gilded clock faces
			for (float sgn : {-1.0f, 1.0f}) {
				RBox(b, c3x3, rot, 0.0f, 0.94f, 1.00f + sgn * 0.326f, 0.26f, 0.30f, 0.022f, Color(0.14f, 0.15f, 0.18f), 5.0f, 0.60f);
				RBox(b, c3x3, rot, sgn * 0.326f, 0.94f, 1.00f, 0.022f, 0.30f, 0.26f, Color(0.14f, 0.15f, 0.18f), 5.0f, 0.60f);
				RBox(b, c3x3, rot, 0.0f, 0.64f, 1.00f + sgn * 0.326f, 0.18f, 0.18f, 0.020f, gold, 5.0f, 0.85f);
			}
			// Overhanging sandstone gallery cornice
			RBox(b, c3x3, rot, 0.0f, 1.24f, 1.00f, 0.72f, 0.06f, 0.72f, sandstone, 7.0f, 0.0f);
			// Double-tiered white octagonal Renaissance lantern belfry (y = 1.27..1.88)
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 1.27f, 1.00f), 0.30f, 0.28f, 0.34f, 8, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 1.61f, 1.00f), 0.24f, 0.20f, 0.27f, 8, travertine, 7.0f, 0.0f);
			// Bulbous dark-slate/copper cupola + gilded crown & weathervane spire (y ≈ 2.40)
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 1.88f, 1.00f), 0.25f, 0.11f, 0.20f, 8, slate, 2.0f, 0.45f);
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 2.08f, 1.00f), 0.11f, 0.014f, 0.26f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c3x3, rot, 0.0f, 2.34f, 1.00f), 0.028f, 0.008f, 0.12f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::AdamTower: { // 1x1 ribbed tower w/ cantilevered observation crown & red swing!
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 0.94f, Color(0.58f, 0.59f, 0.61f), 5.0f, 0.1f);
			RBox(b, c1x1, rot, 0.0f, 0.92f, 0.0f, 0.56f, 1.72f, 0.44f, Color(0.84f, 0.85f, 0.86f), 5.0f, 0.14f);
			for (int f = 0; f < 4; f++) {
				const float dist = (f & 1) ? 0.288f : 0.228f;
				const float gw = (f & 1) ? 0.34f : 0.44f;
				RBox(b, c1x1, f, 0.0f, 0.92f, dist, gw, 1.56f, 0.016f, glass_blue, 6.0f, 0.24f);
				for (float rx : {-gw * 0.52f, gw * 0.52f}) {
					RBox(b, c1x1, f, rx, 0.92f, dist + 0.006f, 0.032f, 1.68f, 0.024f, white_c, 5.0f, 0.78f);
				}
			}
			// Cantilevered dramatic white observation crown + panoramic glowing glass + red Over-the-Edge swing
			RBox(b, c1x1, rot, 0.0f, 1.88f, 0.04f, 0.72f, 0.22f, 0.60f, white_c, 5.0f, 0.12f);
			RBox(b, c1x1, rot, 0.0f, 1.85f, 0.04f, 0.74f, 0.10f, 0.62f, Color(0.28f, 0.56f, 0.78f), 6.0f, 0.32f);
			RBox(b, c1x1, rot, 0.0f, 2.10f, 0.26f, 0.24f, 0.18f, 0.04f, Color(0.88f, 0.20f, 0.18f), 5.0f, 0.80f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.99f, 0.0f), 0.025f, 0.008f, 0.42f, 6, iron_c, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::EyeFilmMuseum: { // 2x1 bright-white faceted geometric wedge overlooking Het IJ
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.46f, 0.48f, 0.52f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, -0.08f, 0.28f, 0.0f, 1.54f, 0.42f, 0.58f, white_c, 5.0f, 0.16f);
			// Sweeping bright-white faceted aluminum cantilever wings + panoramic IJ foyer glazing
			b.add_prism_cone(RPos(c2x1, rot, 0.22f, 0.24f, 0.02f), 0.64f, 0.16f, 0.52f, 4, white_c, 5.0f, 0.14f, kPi * 0.15f);
			b.add_prism_cone(RPos(c2x1, rot, -0.34f, 0.18f, -0.04f), 0.48f, 0.14f, 0.36f, 4, Color(0.90f, 0.91f, 0.93f), 5.0f, 0.14f, -kPi * 0.18f);
			RBox(b, c2x1, rot, 0.34f, 0.19f, 0.28f, 0.62f, 0.24f, 0.04f, glass_blue, 6.0f, 0.28f);
			RBox(b, c2x1, rot, -0.24f, 0.19f, -0.29f, 0.58f, 0.22f, 0.04f, glass_blue, 6.0f, 0.28f);
			return true;
		}
		case Godot3DLandmarkKind::NemoMuseum: { // 2x1 Renzo Piano inclined verdigris-copper ship hull
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 0.94f, Color(0.46f, 0.48f, 0.50f), 7.0f, 0.0f);
			// Stepped sweeping green-copper ship hull rising smoothly from low deck to prow
			for (int s = 0; s < 6; s++) {
				float fx = -0.72f + static_cast<float>(s) * 0.28f;
				float fh = 0.22f + static_cast<float>(s) * 0.14f;
				float fw = 0.32f;
				float fz = 0.68f - static_cast<float>(s) * 0.04f;
				RBox(b, c2x1, rot, fx, 0.06f + fh * 0.5f, 0.0f, fw, fh, fz, copper_green, 5.0f, 0.55f);
			}
			// Recessed dark deck window strips & upper rooftop terrace balustrade
			RBox(b, c2x1, rot, 0.48f, 0.44f, 0.28f, 0.52f, 0.14f, 0.02f, glass_blue, 6.0f, 0.22f);
			RBox(b, c2x1, rot, -0.32f, 0.38f, 0.0f, 0.72f, 0.03f, 0.48f, Color(0.76f, 0.78f, 0.80f), 5.0f, 0.12f);
			return true;
		}
		case Godot3DLandmarkKind::JohanCruijffArena: { // 2x2 Oval stadium bowl w/ twin white sweeping roof arch trusses
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.96f, 0.06f, 1.96f, Color(0.56f, 0.58f, 0.60f), 5.0f, 0.1f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.06f, 0), 0.90f, 0.96f, 0.46f, 16, Color(0.76f, 0.79f, 0.83f), 5.0f, 0.45f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.52f, 0), 0.98f, 0.68f, 0.12f, 16, Color(0.84f, 0.87f, 0.90f), 5.0f, 0.45f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.54f, 0), 0.56f, 0.56f, 0.11f, 16, Color(0.18f, 0.46f, 0.22f), 3.0f, 0.0f); // Pitch glow inside
			// Iconic twin sweeping white arch trusses!
			for (float sz : {-0.38f, 0.38f}) {
				Vector3 a0 = RPos(c2x2, rot, -0.92f, 0.56f, sz);
				Vector3 a1 = RPos(c2x2, rot,  0.00f, 0.96f, sz);
				Vector3 a2 = RPos(c2x2, rot,  0.92f, 0.56f, sz);
				AddClosedBeam(b, a0, a1, 0.055f, 0.060f, white_c, 5.0f, 0.82f);
				AddClosedBeam(b, a1, a2, 0.055f, 0.060f, white_c, 5.0f, 0.82f);
			}
			return true;
		}
		case Godot3DLandmarkKind::Concertgebouw: { // Monumental 3x2 Neoclassical concert hall facing NORTH onto Museumplein!
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.66f, 0.64f, 0.60f), 7.0f, 0.0f);
			// Grand pale-sandstone & cream-brick main concert hall
			RBox(b, c3x2, rot, 0.0f, 0.43f, -0.10f, 2.66f, 0.74f, 1.32f, pale_stone, 7.0f, 0.0f);
			// Rhythmic tall classical arched windows & pilasters
			for (int i = -4; i <= 4; i++) {
				float wx = static_cast<float>(i) * 0.28f;
				RBox(b, c3x2, rot, wx, 0.44f,  0.568f, 0.13f, 0.36f, 0.020f, glass_blue, 6.0f, 0.22f);
				RBox(b, c3x2, rot, wx, 0.44f, -0.768f, 0.13f, 0.36f, 0.020f, glass_blue, 6.0f, 0.22f);
			}
			RBox(b, c3x2, rot, 0.0f, 0.80f, -0.10f, 2.74f, 0.06f, 1.38f, sandstone, 7.0f, 0.0f);
			// Steep dark-slate hipped roof + raised central Grote Zaal clerestory
			RRoof(b, c3x2, rot, 0.0f, 0.83f, -0.10f, 2.70f, 1.36f, 0.26f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			RBox(b, c3x2, rot, 0.0f, 0.98f, -0.10f, 1.56f, 0.32f, 0.72f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 1.14f, -0.10f, 1.60f, 0.76f, 0.14f, true, slate, 2.0f, 0.45f);
			// Iconic 6-column travertine Corinthian portico + triangular tympanum pediment + golden lyre!
			for (float cx : {-0.62f, -0.37f, -0.12f, 0.12f, 0.37f, 0.62f}) {
				RBox(b, c3x2, rot, cx, 0.39f, 0.76f, 0.08f, 0.66f, 0.08f, travertine, 7.0f, 0.0f);
			}
			RBox(b, c3x2, rot, 0.0f, 0.75f, 0.76f, 1.56f, 0.08f, 0.20f, travertine, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.79f, 0.76f, 1.56f, 0.22f, 0.28f, false, travertine, 7.0f, 0.0f, &travertine, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c3x2, rot, 0.0f, 1.07f, 0.76f), 0.075f, 0.018f, 0.22f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::VanGoghMuseum: { // Monumental 2x3 Rietveld + Kurokawa ellipse + curved glass atrium facing EAST onto Museumplein!
			RBox(b, c2x3, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.62f, 0.62f, 0.58f), 5.0f, 0.1f);
			// Gerrit Rietveld modernist main building (north-west interlocking geometric sandstone/white volumes)
			RBox(b, c2x3, rot, -0.58f, 0.39f, -0.26f, 1.48f, 0.66f, 1.12f, Color(0.86f, 0.84f, 0.78f), 5.0f, 0.12f);
			RBox(b, c2x3, rot, -0.46f, 0.74f, -0.32f, 0.94f, 0.36f, 0.72f, Color(0.92f, 0.90f, 0.85f), 5.0f, 0.12f);
			// Crisp horizontal ribbon glass bands & rooftop skylights
			RBox(b, c2x3, rot, -0.58f, 0.44f, 0.308f, 1.24f, 0.11f, 0.020f, glass_blue, 6.0f, 0.24f);
			RBox(b, c2x3, rot, -0.46f, 0.93f, -0.32f, 0.74f, 0.04f, 0.46f, Color(0.56f, 0.76f, 0.90f), 6.0f, 0.28f);
			// Kisho Kurokawa signature dark-titanium/slate elliptical Exhibition Wing (south-right)
			b.add_prism_cone(RPos(c2x3, rot, 0.86f, 0.06f, -0.14f), 0.54f, 0.54f, 0.56f, 16, Color(0.30f, 0.32f, 0.36f), 5.0f, 0.42f);
			b.add_prism_cone(RPos(c2x3, rot, 0.86f, 0.62f, -0.14f), 0.56f, 0.56f, 0.05f, 16, pale_stone, 7.0f, 0.0f);
			// Sweeping curved all-glass entrance hall atrium opening directly onto Museumplein (+Z = east)!
			RBox(b, c2x3, rot, 0.16f, 0.27f, 0.56f, 1.68f, 0.42f, 0.72f, glass_blue, 6.0f, 0.28f);
			b.add_prism_cone(RPos(c2x3, rot, 0.32f, 0.06f, 0.56f), 0.48f, 0.48f, 0.48f, 16, Color(0.36f, 0.62f, 0.80f), 6.0f, 0.28f);
			for (float rx : {-0.52f, -0.12f, 0.28f, 0.68f}) {
				RBox(b, c2x3, rot, rx, 0.49f, 0.56f, 0.045f, 0.04f, 0.76f, white_c, 5.0f, 0.82f);
			}
			return true;
		}
		case Godot3DLandmarkKind::RembrandtTower: { // 1x1 Tall glazed blue-grey stepped skyscraper
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 0.94f, Color(0.56f, 0.58f, 0.60f), 5.0f, 0.1f);
			RBox(b, c1x1, rot, 0.0f, 0.94f, 0.0f, 0.64f, 1.76f, 0.58f, glass_blue, 6.0f, 0.22f);
			RBox(b, c1x1, rot, 0.0f, 1.98f, 0.0f, 0.46f, 0.36f, 0.42f, Color(0.42f, 0.56f, 0.70f), 5.0f, 0.80f);
			RBox(b, c1x1, rot, 0.0f, 2.26f, 0.0f, 0.24f, 0.22f, 0.22f, Color(0.76f, 0.80f, 0.86f), 5.0f, 0.82f);
			b.add_prism_cone(c1x1 + Vector3(0, 2.37f, 0), 0.025f, 0.008f, 0.44f, 6, white_c, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::BeursVanBerlage: { // Monumental 3x4 Hendrik Petrus Berlage brick exchange hall + 3 copper/glass roofs + SW clock tower!
			RBox(b, c3x4, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 3.92f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Warm red-brick monumental main hall fronting Damrak (west -X) & Beursplein (south +Z)
			RBox(b, c3x4, rot, 0.0f, 0.50f, 0.0f, 2.68f, 0.88f, 3.68f, brick_red, 0.0f, 0.42f);
			// Horizontal sandstone stringcourses & cornice bands
			for (float sy : {0.26f, 0.58f, 0.90f}) {
				RBox(b, c3x4, rot, 0.0f, sy, 0.0f, 2.74f, 0.055f, 3.74f, sandstone, 7.0f, 0.0f);
			}
			// Rhythmic tall recessed dark-glass arched windows + brick buttress piers along Damrak (west) and east facades
			for (int i = -4; i <= 4; i++) {
				float wz = static_cast<float>(i) * 0.36f;
				if (wz > 1.10f) continue; // Keep SW tower corner solid
				RBox(b, c3x4, rot, -1.348f, 0.44f, wz, 0.020f, 0.36f, 0.14f, glass_blue, 6.0f, 0.22f);
				RBox(b, c3x4, rot,  1.348f, 0.44f, wz, 0.020f, 0.36f, 0.14f, glass_blue, 6.0f, 0.22f);
				RBox(b, c3x4, rot, -1.352f, 0.50f, wz + 0.18f, 0.065f, 0.86f, 0.065f, brick_dark, 0.0f, 0.42f);
				RBox(b, c3x4, rot,  1.352f, 0.50f, wz + 0.18f, 0.065f, 0.86f, 0.065f, brick_dark, 0.0f, 0.42f);
			}
			// South facade (Beursplein) tall arched hall windows & recessed entrance loggia
			for (float wx : {-0.26f, 0.14f, 0.54f, 0.94f}) {
				RBox(b, c3x4, rot, wx, 0.50f, 1.848f, 0.20f, 0.44f, 0.020f, glass_blue, 6.0f, 0.22f);
			}
			RBox(b, c3x4, rot, -0.52f, 0.22f, 1.855f, 0.44f, 0.32f, 0.04f, iron_c, 6.0f, 0.15f);
			// Three parallel verdigris-green copper & glazed exchange-hall roofs (Grote Zaal, Graanbeurs, Effectenbeurs)
			for (float rx : {-0.68f, 0.0f, 0.68f}) {
				RRoof(b, c3x4, rot, rx, 0.94f, 0.0f, 0.64f, 3.60f, 0.28f, false, copper_green, 5.0f, 0.55f, &brick_red, 0.0f, 0.42f);
				RBox(b, c3x4, rot, rx, 1.18f, 0.0f, 0.18f, 0.06f, 3.32f, glass_blue, 6.0f, 0.24f);
			}
			// Iconic 40m Square Red-Brick Clock Tower on the SW corner overlooking Damrak & Beursplein (y=2.05!)
			const float tx = -0.96f, tz = 1.42f;
			RBox(b, c3x4, rot, tx, 0.86f, tz, 0.62f, 1.60f, 0.62f, brick_red, 0.0f, 0.42f);
			for (float ty_b : {0.92f, 1.32f, 1.62f}) {
				RBox(b, c3x4, rot, tx, ty_b, tz, 0.68f, 0.065f, 0.68f, sandstone, 7.0f, 0.0f);
			}
			// Glowing white clock faces on all 4 sides
			RBox(b, c3x4, rot, tx, 1.46f, tz + 0.318f, 0.26f, 0.26f, 0.022f, white_c, 6.0f, 0.92f);
			RBox(b, c3x4, rot, tx, 1.46f, tz - 0.318f, 0.26f, 0.26f, 0.022f, white_c, 6.0f, 0.92f);
			RBox(b, c3x4, rot, tx - 0.318f, 1.46f, tz, 0.022f, 0.26f, 0.26f, white_c, 6.0f, 0.92f);
			RBox(b, c3x4, rot, tx + 0.318f, 1.46f, tz, 0.022f, 0.26f, 0.26f, white_c, 6.0f, 0.92f);
			// Open pale-stone belfry crown + steep green-copper pyramidal spire + golden finial
			RBox(b, c3x4, rot, tx, 1.72f, tz, 0.48f, 0.16f, 0.48f, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c3x4, rot, tx, 1.80f, tz), 0.36f, 0.03f, 0.36f, 4, copper_green, 5.0f, 0.55f, kPi * 0.25f);
			b.add_prism_cone(RPos(c3x4, rot, tx, 2.16f, tz), 0.026f, 0.008f, 0.14f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::Scheepvaartmuseum: { // 2x2 Classical square courtyard museum + moored 3-masted VOC ship!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 1.92f, Color(0.56f, 0.56f, 0.54f), 7.0f, 0.0f);
			// Square classical naval arsenal courtyard
			RBox(b, c2x2, rot, -0.26f, 0.28f, -0.58f, 1.12f, 0.44f, 0.28f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, -0.26f, 0.28f,  0.26f, 1.12f, 0.44f, 0.28f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, -0.68f, 0.28f, -0.16f, 0.28f, 0.44f, 0.84f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot,  0.16f, 0.28f, -0.16f, 0.28f, 0.44f, 0.84f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, -0.26f, 0.52f, -0.16f, 0.72f, 0.04f, 0.72f, glass_blue, 6.0f, 0.22f); // Glass courtyard dome
			// Moored wooden 3-masted VOC East Indiaman silhouette alongside!
			Color hull(0.36f, 0.22f, 0.14f);
			RBox(b, c2x2, rot, 0.22f, 0.14f, 0.74f, 0.96f, 0.16f, 0.22f, hull, 4.0f, 0.72f);
			for (float mx : {-0.12f, 0.22f, 0.54f}) {
				b.add_prism_cone(RPos(c2x2, rot, mx, 0.22f, 0.74f), 0.018f, 0.010f, 0.52f, 6, hull, 4.0f, 0.72f);
				RBox(b, c2x2, rot, mx, 0.52f, 0.74f, 0.018f, 0.20f, 0.22f, white_c, 4.0f, 0.65f);
			}
			return true;
		}
		case Godot3DLandmarkKind::TheatreCarre: { // 2x1 Riverside domed Neo-Renaissance theatre
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, 0.0f, 0.34f, 0.0f, 1.48f, 0.56f, 0.74f, sandstone, 7.0f, 0.0f);
			b.add_prism_cone(c2x1 + Vector3(0, 0.62f, 0), 0.44f, 0.12f, 0.28f, 12, copper_green, 5.0f, 0.55f);
			RBox(b, c2x1, rot, 0.0f, 0.30f, 0.38f, 0.72f, 0.42f, 0.08f, brick_red, 0.0f, 0.42f);
			return true;
		}
		case Godot3DLandmarkKind::HeinekenBrewery: { // 2x1 Historic red-brick brewery w/ green mansard roof
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, 0.0f, 0.38f, 0.0f, 1.72f, 0.64f, 0.78f, brick_red, 0.0f, 0.42f);
			RRoof(b, c2x1, rot, 0.0f, 0.70f, 0.0f, 1.78f, 0.84f, 0.22f, true, Color(0.18f, 0.38f, 0.22f), 2.0f, 0.35f, &brick_red, 0.0f, 0.42f);
			AddDutchGable(b, c2x1, rot, 0.0f, 0.70f, 0.40f, 0.48f, 0.28f, 1, brick_red, white_c, slate, false);
			b.add_prism_cone(RPos(c2x1, rot, -0.58f, 0.72f, -0.18f), 0.075f, 0.055f, 0.56f, 8, brick_dark, 7.0f, 0.0f);
			return true;
		}
		case Godot3DLandmarkKind::ZuidasValleyTower: { // 3x3 MVRDV "The Valley": mirror-glass outer walls, 3 jagged terraced stone peaks & vertical forest!
			RBox(b, c3x3, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 2.92f, Color(0.54f, 0.56f, 0.58f), 5.0f, 0.1f);
			const Color mirror_gl(0.14f, 0.25f, 0.38f);
			const Color cliff_a(0.86f, 0.82f, 0.74f);
			const Color cliff_b(0.78f, 0.74f, 0.65f);
			const Color leaf_a(0.18f, 0.48f, 0.18f);
			const Color leaf_b(0.24f, 0.56f, 0.22f);

			// Elevated 4-story green public canyon podium spanning the 3x3 base with central carved grotto opening
			RBox(b, c3x3, rot, 0.0f, 0.32f, -0.82f, 2.68f, 0.52f, 0.96f, cliff_b, 7.0f, 0.0f);
			RBox(b, c3x3, rot, -0.86f, 0.32f, 0.24f, 0.96f, 0.52f, 1.72f, cliff_b, 7.0f, 0.0f);
			RBox(b, c3x3, rot,  0.86f, 0.26f, 0.32f, 0.88f, 0.40f, 1.48f, cliff_a, 7.0f, 0.0f);
			// Mirror-glass outer podium apron
			RBox(b, c3x3, rot, 0.0f, 0.28f, -1.31f, 2.60f, 0.44f, 0.025f, mirror_gl, 6.0f, 0.26f);
			RBox(b, c3x3, rot, -1.35f, 0.28f, 0.0f, 0.025f, 0.44f, 2.52f, mirror_gl, 6.0f, 0.26f);

			// Central Valley canyon terraced green floor & stone steps
			RBox(b, c3x3, rot, 0.0f, 0.14f, 0.18f, 0.94f, 0.16f, 1.24f, leaf_a, 3.0f, 0.0f);
			b.add_foliage_cluster(RPos(c3x3, rot, -0.18f, 0.32f,  0.22f), 0.19f, 0.15f, 0.18f, 6, leaf_b, 3.0f);
			b.add_foliage_cluster(RPos(c3x3, rot,  0.22f, 0.30f, -0.02f), 0.17f, 0.14f, 0.17f, 6, leaf_a, 3.0f);
			b.add_foliage_cluster(RPos(c3x3, rot,  0.04f, 0.28f,  0.64f), 0.16f, 0.13f, 0.16f, 6, leaf_b, 3.0f);

			// Peak 1: North Tower (100m, h=3.45) — slick mirror-glass outer L-shell + 6 jagged cascading stone canyon balconies
			RBox(b, c3x3, rot, -0.78f, 1.76f, -0.76f, 0.96f, 3.40f, 0.96f, mirror_gl, 6.0f, 0.26f);
			for (int k = 0; k < 6; k++) {
				float ty_b = 0.72f + k * 0.44f;
				float span = 0.88f - k * 0.07f;
				float ox = -0.34f - k * 0.03f;
				float oz = -0.28f - k * 0.04f;
				RBox(b, c3x3, rot, ox, ty_b, oz, span * 0.86f, 0.24f, span * 0.78f, (k & 1) ? cliff_a : cliff_b, 7.0f, 0.0f);
				RBox(b, c3x3, rot, ox + 0.12f, ty_b + 0.13f, oz + 0.14f, span * 0.62f, 0.045f, span * 0.46f, (k & 1) ? leaf_a : leaf_b, 3.0f, 0.0f);
				b.add_foliage_cluster(RPos(c3x3, rot, ox + 0.16f, ty_b + 0.22f, oz + 0.16f), 0.14f, 0.11f, 0.14f, 6, (k & 1) ? leaf_b : leaf_a, 3.0f);
			}
			RBox(b, c3x3, rot, -0.78f, 3.49f, -0.76f, 0.72f, 0.14f, 0.68f, cliff_a, 7.0f, 0.0f);

			// Peak 2: West/South-West Tower (81m, h=2.85)
			RBox(b, c3x3, rot, 0.78f, 1.46f, -0.72f, 0.90f, 2.80f, 0.90f, mirror_gl, 6.0f, 0.26f);
			for (int k = 0; k < 5; k++) {
				float ty_b = 0.66f + k * 0.42f;
				float span = 0.82f - k * 0.07f;
				float ox = 0.38f + k * 0.03f;
				float oz = -0.32f - k * 0.04f;
				RBox(b, c3x3, rot, ox, ty_b, oz, span * 0.84f, 0.22f, span * 0.74f, (k & 1) ? cliff_b : cliff_a, 7.0f, 0.0f);
				RBox(b, c3x3, rot, ox - 0.10f, ty_b + 0.12f, oz + 0.14f, span * 0.58f, 0.045f, span * 0.44f, leaf_a, 3.0f, 0.0f);
				b.add_foliage_cluster(RPos(c3x3, rot, ox - 0.10f, ty_b + 0.21f, oz + 0.18f), 0.13f, 0.10f, 0.13f, 6, (k & 1) ? leaf_a : leaf_b, 3.0f);
			}
			RBox(b, c3x3, rot, 0.78f, 2.89f, -0.72f, 0.66f, 0.12f, 0.64f, cliff_a, 7.0f, 0.0f);

			// Peak 3: South-East Tower (67m, h=2.30)
			RBox(b, c3x3, rot, -0.74f, 1.18f, 0.76f, 0.86f, 2.24f, 0.84f, mirror_gl, 6.0f, 0.26f);
			for (int k = 0; k < 4; k++) {
				float ty_b = 0.64f + k * 0.38f;
				float span = 0.78f - k * 0.07f;
				float ox = -0.36f - k * 0.03f;
				float oz = 0.44f + k * 0.03f;
				RBox(b, c3x3, rot, ox, ty_b, oz, span * 0.82f, 0.21f, span * 0.72f, cliff_a, 7.0f, 0.0f);
				RBox(b, c3x3, rot, ox + 0.14f, ty_b + 0.12f, oz - 0.10f, span * 0.56f, 0.045f, span * 0.46f, leaf_b, 3.0f, 0.0f);
				b.add_foliage_cluster(RPos(c3x3, rot, ox + 0.15f, ty_b + 0.20f, oz - 0.10f), 0.12f, 0.10f, 0.12f, 6, leaf_b, 3.0f);
			}
			// Lush podium-edge greenery facing Gustav Mahlerplein (+Z)
			for (float gx : {-1.12f, -0.44f, 0.44f, 1.06f}) {
				b.add_foliage_cluster(RPos(c3x3, rot, gx, 0.62f, 1.08f), 0.16f, 0.13f, 0.16f, 6, leaf_a, 3.0f);
			}
			return true;
		}
		case Godot3DLandmarkKind::ItoTower: { // 2x2 Toyo Ito stepped silver-aluminum staggered grid & sapphire glass icon (h=3.45)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.50f, 0.53f, 0.57f), 5.0f, 0.1f);
			const Color alu(0.88f, 0.90f, 0.93f);
			const Color deep_gl(0.14f, 0.28f, 0.46f);
			// Deep sapphire-glass glazed core
			RBox(b, c2x2, rot, -0.10f, 1.66f, 0.0f, 1.24f, 3.20f, 1.12f, deep_gl, 6.0f, 0.26f);
			RBox(b, c2x2, rot,  0.40f, 1.26f, -0.04f, 0.66f, 2.40f, 0.94f, deep_gl, 6.0f, 0.26f);
			// Crisp white/silver aluminum 2-story staggered structural frame bands
			for (int k = 0; k <= 7; k++) {
				float fy = 0.24f + k * 0.42f;
				RBox(b, c2x2, rot, -0.10f, fy, 0.0f, 1.30f, 0.065f, 1.18f, alu, 5.0f, 0.82f);
				if (k <= 5) {
					RBox(b, c2x2, rot, 0.40f, fy + 0.12f, -0.04f, 0.72f, 0.055f, 1.00f, alu, 5.0f, 0.82f);
				}
			}
			for (float fx : {-0.72f, -0.32f, 0.08f, 0.50f}) {
				RBox(b, c2x2, rot, fx, 1.66f,  0.575f, 0.06f, 3.24f, 0.045f, alu, 5.0f, 0.82f);
				RBox(b, c2x2, rot, fx, 1.66f, -0.575f, 0.06f, 3.24f, 0.045f, alu, 5.0f, 0.82f);
			}
			// Luminous stepped penthouse crown
			RBox(b, c2x2, rot, -0.10f, 3.36f, 0.0f, 0.94f, 0.24f, 0.86f, alu, 5.0f, 0.82f);
			RBox(b, c2x2, rot, -0.10f, 3.38f, 0.436f, 0.76f, 0.16f, 0.020f, glass_blue, 6.0f, 0.28f);
			return true;
		}
		case Godot3DLandmarkKind::SymphonyTowers: { // 2x2 Twin warm orange-terracotta brick skyscrapers (h=3.55 & 3.15)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.52f, 0.50f, 0.48f), 7.0f, 0.0f);
			const Color terra(0.68f, 0.30f, 0.18f);
			const Color terra_dark(0.54f, 0.23f, 0.14f);
			const Color dark_gl(0.14f, 0.22f, 0.32f);
			// Connecting low stone retail podium
			RBox(b, c2x2, rot, 0.0f, 0.24f, 0.0f, 1.82f, 0.36f, 1.56f, pale_stone, 7.0f, 0.0f);
			// Tall North/West terracotta tower (h=3.55) + slightly shorter East tower (h=3.15)
			struct SymSpec { float x, z, h; };
			const SymSpec specs[2] = { { -0.44f, -0.14f, 3.49f }, { 0.46f, 0.16f, 3.09f } };
			for (int i = 0; i < 2; i++) {
				const auto &sp = specs[i];
				RBox(b, c2x2, rot, sp.x, 0.06f + sp.h * 0.5f, sp.z, 0.80f, sp.h, 0.88f, (i == 0) ? terra : terra_dark, 0.0f, 0.42f);
				// Dark glass vertical curtain-wall insets
				for (float sgn : {-1.0f, 1.0f}) {
					RBox(b, c2x2, rot, sp.x, 0.06f + sp.h * 0.5f, sp.z + sgn * 0.446f, 0.56f, sp.h * 0.90f, 0.020f, dark_gl, 6.0f, 0.24f);
					RBox(b, c2x2, rot, sp.x + sgn * 0.406f, 0.06f + sp.h * 0.5f, sp.z, 0.020f, sp.h * 0.90f, 0.58f, dark_gl, 6.0f, 0.24f);
				}
				// Crisp horizontal pale-limestone setback bands
				for (int fy = 1; fy <= 7; fy++) {
					RBox(b, c2x2, rot, sp.x, 0.06f + sp.h * (static_cast<float>(fy) / 8.0f), sp.z, 0.85f, 0.06f, 0.93f, pale_stone, 7.0f, 0.0f);
				}
				// Stepped upper crown
				RBox(b, c2x2, rot, sp.x, 0.06f + sp.h + 0.10f, sp.z, 0.58f, 0.20f, 0.64f, pale_stone, 7.0f, 0.0f);
			}
			return true;
		}
		case Godot3DLandmarkKind::VinolyTower: { // 1x2 Sleek dark-indigo curtain-wall slab w/ silver brise-soleil louvers (h=3.35)
			RBox(b, c1x2, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 1.94f, Color(0.46f, 0.48f, 0.52f), 5.0f, 0.1f);
			const Color indigo(0.16f, 0.26f, 0.42f);
			const Color silver(0.84f, 0.87f, 0.91f);
			RBox(b, c1x2, rot, 0.0f, 1.66f, 0.0f, 0.72f, 3.20f, 1.48f, indigo, 6.0f, 0.26f);
			for (int k = 1; k <= 10; k++) {
				RBox(b, c1x2, rot, 0.0f, 0.06f + static_cast<float>(k) * 0.29f, 0.0f, 0.78f, 0.038f, 1.54f, silver, 5.0f, 0.82f);
			}
			for (float fz : {-0.62f, -0.22f, 0.22f, 0.62f}) {
				RBox(b, c1x2, rot, 0.365f, 1.66f, fz, 0.045f, 3.22f, 0.045f, silver, 5.0f, 0.82f);
				RBox(b, c1x2, rot, -0.365f, 1.66f, fz, 0.045f, 3.22f, 0.045f, silver, 5.0f, 0.82f);
			}
			RBox(b, c1x2, rot, 0.0f, 3.36f, -0.22f, 0.54f, 0.24f, 0.82f, silver, 5.0f, 0.82f);
			return true;
		}
		case Godot3DLandmarkKind::AbnAmroHQ: { // 3x3 Pei Cobb Freed ABN AMRO HQ: warm cream limestone, stepped wings, glazed atrium, Circl pavilion & emerald-gold logo!
			RBox(b, c3x3, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 2.92f, Color(0.46f, 0.48f, 0.52f), 5.0f, 0.1f);
			const Color limestone_abn(0.85f, 0.80f, 0.72f);
			const Color trav_abn(0.76f, 0.71f, 0.63f);
			const Color teal_gl(0.20f, 0.44f, 0.52f);
			const Color abn_green(0.00f, 0.45f, 0.36f);
			const Color abn_gold(0.96f, 0.78f, 0.08f);
			const Color alu_abn(0.84f, 0.87f, 0.90f);

			// 1. Tall 105m Main Tower (h=3.65) — teal-glass core wrapped in horizontal cream-limestone spandrels & vertical piers
			const float mx = -0.46f, mz = -0.34f;
			RBox(b, c3x3, rot, mx, 1.64f, mz, 1.12f, 3.16f, 1.06f, teal_gl, 6.0f, 0.26f);
			// 11 crisp horizontal cream-limestone spandrel bands wrapping all 4 sides
			for (int k = 0; k <= 10; k++) {
				float fy = 0.22f + k * 0.295f;
				RBox(b, c3x3, rot, mx, fy, mz, 1.20f, 0.088f, 1.14f, (k & 1) ? limestone_abn : trav_abn, 7.0f, 0.0f);
			}
			// Rhythmic vertical cream-limestone corner & bay piers
			for (float px : {-0.56f, -0.18f, 0.18f, 0.56f}) {
				RBox(b, c3x3, rot, mx + px, 1.64f, mz + 0.545f, 0.075f, 3.18f, 0.055f, limestone_abn, 7.0f, 0.0f);
				RBox(b, c3x3, rot, mx + px, 1.64f, mz - 0.545f, 0.075f, 3.18f, 0.055f, limestone_abn, 7.0f, 0.0f);
			}
			for (float pz : {-0.52f, -0.18f, 0.18f, 0.52f}) {
				RBox(b, c3x3, rot, mx + 0.575f, 1.64f, mz + pz, 0.055f, 3.18f, 0.075f, limestone_abn, 7.0f, 0.0f);
				RBox(b, c3x3, rot, mx - 0.575f, 1.64f, mz + pz, 0.055f, 3.18f, 0.075f, limestone_abn, 7.0f, 0.0f);
			}
			// Distinctive stepped upper setback tier (y=3.22..3.65) + silver crown cap
			RBox(b, c3x3, rot, mx, 3.43f, mz, 0.86f, 0.42f, 0.84f, limestone_abn, 7.0f, 0.0f);
			RBox(b, c3x3, rot, mx, 3.43f, mz + 0.426f, 0.68f, 0.28f, 0.020f, teal_gl, 6.0f, 0.26f);
			RBox(b, c3x3, rot, mx, 3.66f, mz, 0.72f, 0.05f, 0.70f, alu_abn, 5.0f, 0.84f);

			// Signature ABN AMRO Emerald-Green & Golden-Yellow Shield Emblem on front (+Z = west Mahlerplein), south (+X) & north (-X)!
			const float ly = 3.04f;
			// Front (+Z toward Gustav Mahlerplein)
			RBox(b, c3x3, rot, mx, ly, mz + 0.585f, 0.30f, 0.34f, 0.032f, abn_green, 5.0f, 0.65f);
			RBox(b, c3x3, rot, mx, ly - 0.08f, mz + 0.606f, 0.22f, 0.14f, 0.022f, abn_gold, 6.0f, 0.88f);
			// South (+X)
			RBox(b, c3x3, rot, mx + 0.615f, ly, mz, 0.032f, 0.34f, 0.30f, abn_green, 5.0f, 0.65f);
			RBox(b, c3x3, rot, mx + 0.636f, ly - 0.08f, mz, 0.022f, 0.14f, 0.22f, abn_gold, 6.0f, 0.88f);
			// North (-X)
			RBox(b, c3x3, rot, mx - 0.615f, ly, mz, 0.032f, 0.34f, 0.30f, abn_green, 5.0f, 0.65f);
			RBox(b, c3x3, rot, mx - 0.636f, ly - 0.08f, mz, 0.022f, 0.14f, 0.22f, abn_gold, 6.0f, 0.88f);

			// 2. Stepped Cascading Mid-Rise Wing (h=2.08) + horizontal cream-limestone spandrels
			const float wx = 0.62f, wz = 0.16f;
			RBox(b, c3x3, rot, wx, 1.06f, wz, 0.98f, 2.00f, 1.18f, teal_gl, 6.0f, 0.26f);
			for (int k = 0; k <= 6; k++) {
				RBox(b, c3x3, rot, wx, 0.20f + k * 0.30f, wz, 1.06f, 0.082f, 1.26f, limestone_abn, 7.0f, 0.0f);
			}
			// Lower east terrace wing (h=1.18)
			RBox(b, c3x3, rot, 0.64f, 0.61f, -0.82f, 0.94f, 1.10f, 0.78f, teal_gl, 6.0f, 0.26f);
			for (int k = 0; k <= 3; k++) {
				RBox(b, c3x3, rot, 0.64f, 0.20f + k * 0.30f, -0.82f, 1.02f, 0.078f, 0.84f, trav_abn, 7.0f, 0.0f);
			}

			// 3. Luminous Central Glazed Atrium Hall (h=0.78) opening directly onto Gustav Mahlerplein (+Z)
			RBox(b, c3x3, rot, -0.10f, 0.41f, 0.66f, 1.62f, 0.70f, 0.76f, Color(0.36f, 0.62f, 0.76f), 6.0f, 0.28f);
			for (float rx : {-0.72f, -0.36f, 0.0f, 0.36f, 0.72f}) {
				RBox(b, c3x3, rot, rx, 0.77f, 0.66f, 0.055f, 0.045f, 0.80f, alu_abn, 5.0f, 0.84f);
			}
			RBox(b, c3x3, rot, -0.10f, 0.19f, 1.05f, 1.12f, 0.26f, 0.024f, Color(0.96f, 0.88f, 0.68f), 6.0f, 0.90f);

			// 4. Iconic Circl Circular Sustainability Pavilion (warm timber & glass drum + green roof garden!)
			b.add_prism_cone(RPos(c3x3, rot, -0.96f, 0.06f, 0.96f), 0.34f, 0.34f, 0.32f, 14, Color(0.56f, 0.38f, 0.22f), 4.0f, 0.72f);
			b.add_prism_cone(RPos(c3x3, rot, -0.96f, 0.38f, 0.96f), 0.36f, 0.36f, 0.05f, 14, Color(0.20f, 0.50f, 0.20f), 3.0f, 0.0f);
			b.add_foliage_cluster(RPos(c3x3, rot, -0.96f, 0.46f, 0.96f), 0.18f, 0.10f, 0.18f, 6, Color(0.24f, 0.56f, 0.22f), 3.0f);
			return true;
		}
		case Godot3DLandmarkKind::TheRockTower: { // 2x2 Erick van Egeraat "The Rock" (90.7m): cantilevered basalt monoliths over narrow glazed waist!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.44f, 0.46f, 0.48f), 7.0f, 0.0f);
			const Color rock_a(0.32f, 0.33f, 0.36f);
			const Color rock_b(0.25f, 0.26f, 0.29f);
			const Color rock_c(0.39f, 0.40f, 0.42f);
			const Color dark_gl(0.14f, 0.24f, 0.36f);
			const Color amber_gl(0.86f, 0.72f, 0.44f);
			// Narrow recessed dark-glass & steel lower waist (y=0.06..1.18) creating dramatic overhang!
			RBox(b, c2x2, rot, 0.0f, 0.62f, 0.0f, 1.04f, 1.12f, 0.98f, dark_gl, 6.0f, 0.26f);
			RBox(b, c2x2, rot, 0.0f, 0.22f, 0.498f, 0.78f, 0.28f, 0.020f, amber_gl, 6.0f, 0.88f);
			for (float cx : {-0.54f, 0.54f}) {
				for (float cz : {-0.50f, 0.50f}) {
					RBox(b, c2x2, rot, cx, 0.62f, cz, 0.09f, 1.12f, 0.09f, rock_b, 5.0f, 0.80f);
				}
			}
			// 4 dramatic cantilevered shifting basalt-granite monolith blocks separated by glowing fissures!
			// Tier 1: Wide cantilever east/south
			RBox(b, c2x2, rot,  0.14f, 1.44f,  0.12f, 1.62f, 0.48f, 1.52f, rock_a, 7.0f, 0.0f);
			RBox(b, c2x2, rot,  0.00f, 1.71f,  0.00f, 1.38f, 0.08f, 1.28f, dark_gl, 6.0f, 0.28f); // luminous glass fissure
			// Tier 2: Widest shifting overhang west/south
			RBox(b, c2x2, rot, -0.10f, 2.04f,  0.06f, 1.74f, 0.56f, 1.66f, rock_b, 7.0f, 0.0f);
			RBox(b, c2x2, rot, -0.10f, 2.04f,  0.896f, 1.10f, 0.28f, 0.022f, glass_blue, 6.0f, 0.26f);
			RBox(b, c2x2, rot,  0.04f, 2.36f, -0.06f, 1.42f, 0.09f, 1.34f, amber_gl, 6.0f, 0.80f); // warm amber fissure
			// Tier 3: Angular basalt mass north/east
			RBox(b, c2x2, rot,  0.08f, 2.66f, -0.10f, 1.48f, 0.52f, 1.40f, rock_c, 7.0f, 0.0f);
			// Tier 4: Sculpted jagged stepped crown rising to y=3.22
			RBox(b, c2x2, rot, -0.12f, 3.04f,  0.04f, 1.10f, 0.28f, 1.04f, rock_a, 7.0f, 0.0f);
			RBox(b, c2x2, rot,  0.18f, 3.16f, -0.16f, 0.62f, 0.14f, 0.58f, dark_gl, 6.0f, 0.26f);
			return true;
		}
		case Godot3DLandmarkKind::WtcAmsterdam: { // 3x2 Iconic WTC Strawinskylaan complex: Tower H (3.60), Tower Ten (3.05), skybridge & glazed atrium!
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.94f, Color(0.56f, 0.58f, 0.62f), 5.0f, 0.1f);
			const Color wtc_s(0.88f, 0.90f, 0.93f);
			// Central glazed entrance atrium hall linking both main towers
			RBox(b, c3x2, rot, 0.0f, 0.36f, 0.18f, 1.24f, 0.60f, 1.08f, glass_blue, 6.0f, 0.28f);
			// Towering Tower H (west, h=3.60) & Tower Ten (east, h=3.05)
			RBox(b, c3x2, rot, -0.82f, 1.83f, -0.12f, 0.92f, 3.54f, 1.18f, wtc_s, 5.0f, 0.80f);
			RBox(b, c3x2, rot,  0.82f, 1.56f,  0.10f, 0.92f, 2.99f, 1.16f, wtc_s, 5.0f, 0.80f);
			RBox(b, c3x2, rot, -0.82f, 1.83f,  0.478f, 0.72f, 3.34f, 0.020f, glass_blue, 6.0f, 0.26f);
			RBox(b, c3x2, rot,  0.82f, 1.56f,  0.688f, 0.72f, 2.80f, 0.020f, glass_blue, 6.0f, 0.26f);
			// Elevated 2-story glass skybridge linking Tower H & Tower Ten
			RBox(b, c3x2, rot, 0.0f, 1.48f, -0.02f, 0.88f, 0.34f, 0.56f, glass_blue, 6.0f, 0.28f);
			RBox(b, c3x2, rot, 0.0f, 1.66f, -0.02f, 0.90f, 0.04f, 0.58f, white_c, 5.0f, 0.82f);
			// Crisp white vertical structural fins
			for (float fx : {-1.22f, -0.44f, 0.44f, 1.22f}) {
				float fh = (fx < 0.0f) ? 3.58f : 3.04f;
				float fz = (fx < 0.0f) ? -0.12f : 0.10f;
				RBox(b, c3x2, rot, fx, 0.06f + fh * 0.5f, fz + 0.59f, 0.055f, fh, 0.055f, white_c, 5.0f, 0.82f);
			}
			// Roof crowns
			RBox(b, c3x2, rot, -0.82f, 3.63f, -0.12f, 0.72f, 0.10f, 0.92f, Color(0.76f, 0.80f, 0.86f), 5.0f, 0.82f);
			RBox(b, c3x2, rot,  0.82f, 3.08f,  0.10f, 0.72f, 0.10f, 0.92f, Color(0.76f, 0.80f, 0.86f), 5.0f, 0.82f);
			return true;
		}
		case Godot3DLandmarkKind::UnStudioTower: { // 2x2 Bright white sculpted spiraling-ribbon tower over deep dark-blue glass (h=3.10)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.58f, 0.62f), 5.0f, 0.1f);
			const Color deep_gl(0.14f, 0.28f, 0.48f);
			RBox(b, c2x2, rot, 0.0f, 1.56f, 0.0f, 1.24f, 3.00f, 1.18f, deep_gl, 6.0f, 0.26f);
			// Crisp white spiraling aluminum ribbon bands wrapping all 4 faces
			for (int k = 0; k < 6; k++) {
				float ry = 0.34f + k * 0.46f;
				float shift = (k & 1) ? 0.14f : -0.14f;
				RBox(b, c2x2, rot, shift, ry, 0.0f, 1.38f, 0.09f, 1.30f, white_c, 5.0f, 0.82f);
				RBox(b, c2x2, rot, -shift * 0.8f, ry + 0.20f, 0.61f, 0.86f, 0.08f, 0.06f, Color(0.88f, 0.91f, 0.95f), 5.0f, 0.84f);
			}
			// Luminous glass rooftop lantern
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 3.06f, 0.0f), 0.48f, 0.34f, 0.24f, 6, glass_blue, 6.0f, 0.28f);
			return true;
		}
		case Godot3DLandmarkKind::NewAmsterdamTower: { // 2x1 Charcoal-black & champagne-bronze Manhattan-style residential tower (h=3.05)
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 0.94f, Color(0.42f, 0.42f, 0.46f), 5.0f, 0.1f);
			const Color charc(0.18f, 0.19f, 0.22f);
			const Color bronze(0.74f, 0.60f, 0.40f);
			const Color warm_loggia(0.92f, 0.78f, 0.50f);
			RBox(b, c2x1, rot, 0.0f, 1.44f, 0.0f, 1.56f, 2.76f, 0.76f, charc, 5.0f, 0.20f);
			for (int k = 1; k <= 6; k++) {
				RBox(b, c2x1, rot, 0.0f, 0.06f + k * 0.42f, 0.0f, 1.62f, 0.05f, 0.80f, bronze, 5.0f, 0.82f);
				RBox(b, c2x1, rot, (k & 1) ? -0.34f : 0.34f, 0.06f + k * 0.42f - 0.16f, 0.388f, 0.46f, 0.22f, 0.022f, warm_loggia, 6.0f, 0.86f);
			}
			RBox(b, c2x1, rot, 0.0f, 2.94f, 0.0f, 1.06f, 0.24f, 0.62f, bronze, 5.0f, 0.82f);
			return true;
		}
		case Godot3DLandmarkKind::GershwinTowers: { // 2x2 Twin warm white-brick & champagne-bronze balcony residential towers (h=2.95 & 2.45)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			const Color wbrick(0.90f, 0.88f, 0.84f);
			const Color bronze(0.70f, 0.56f, 0.38f);
			RBox(b, c2x2, rot, -0.46f, 1.50f, -0.22f, 0.78f, 2.88f, 0.78f, wbrick, 0.0f, 0.42f);
			RBox(b, c2x2, rot,  0.44f, 1.25f,  0.24f, 0.76f, 2.38f, 0.76f, wbrick, 0.0f, 0.42f);
			for (int k = 1; k <= 6; k++) {
				RBox(b, c2x2, rot, -0.46f, 0.16f + k * 0.42f, -0.22f, 0.90f, 0.055f, 0.90f, bronze, 5.0f, 0.80f);
				if (k <= 5) {
					RBox(b, c2x2, rot, 0.44f, 0.16f + k * 0.42f, 0.24f, 0.88f, 0.055f, 0.88f, bronze, 5.0f, 0.80f);
				}
			}
			// Lush rooftop gardens
			b.add_foliage_cluster(RPos(c2x2, rot, -0.46f, 3.00f, -0.22f), 0.22f, 0.12f, 0.22f, 6, leaf_c, 3.0f);
			b.add_foliage_cluster(RPos(c2x2, rot,  0.44f, 2.50f,  0.24f), 0.20f, 0.12f, 0.20f, 6, leaf_c, 3.0f);
			return true;
		}
		case Godot3DLandmarkKind::AkzoNobelHQ: { // 2x2 Sculptural white cantilevered double-frame glass cube over recessed lobby (h=2.25)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.58f, 0.60f, 0.62f), 5.0f, 0.1f);
			// Deeply recessed transparent blue-glass lobby & warm wood soffit
			RBox(b, c2x2, rot, 0.0f, 0.30f, 0.0f, 1.18f, 0.48f, 1.12f, Color(0.32f, 0.56f, 0.72f), 6.0f, 0.28f);
			RBox(b, c2x2, rot, 0.0f, 0.56f, 0.0f, 1.72f, 0.06f, 1.62f, Color(0.62f, 0.42f, 0.24f), 4.0f, 0.72f);
			// Floating white cantilevered double-frame glass & aluminum cube
			RBox(b, c2x2, rot, 0.0f, 1.38f, 0.0f, 1.56f, 1.58f, 1.44f, glass_blue, 6.0f, 0.26f);
			RBox(b, c2x2, rot, 0.0f, 2.20f, 0.0f, 1.78f, 0.12f, 1.68f, white_c, 5.0f, 0.82f);
			RBox(b, c2x2, rot, 0.0f, 0.63f, 0.0f, 1.78f, 0.10f, 1.68f, white_c, 5.0f, 0.82f);
			for (float fx : {-0.84f, 0.84f}) {
				for (float fz : {-0.78f, 0.78f}) {
					RBox(b, c2x2, rot, fx, 1.42f, fz, 0.12f, 1.66f, 0.12f, white_c, 5.0f, 0.82f);
				}
			}
			return true;
		}
		case Godot3DLandmarkKind::TheEdgeZuidas: { // 2x2 Diagonally stepped sunlit glass atrium, white diagrid & solar roof (h=2.35)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.52f, 0.54f, 0.58f), 5.0f, 0.1f);
			// Terraced interior floors rising from low south-west atrium to tall north-east peak
			for (int k = 0; k < 5; k++) {
				float fh = 0.56f + k * 0.42f;
				float oz = -0.58f + k * 0.28f;
				RBox(b, c2x2, rot, 0.0f, 0.06f + fh * 0.5f, oz, 1.64f, fh, 0.44f, Color(0.24f, 0.46f, 0.64f), 6.0f, 0.28f);
				RBox(b, c2x2, rot, 0.0f, 0.06f + fh + 0.03f, oz, 1.68f, 0.06f, 0.46f, (k == 4) ? Color(0.10f, 0.14f, 0.24f) : white_c, 5.0f, 0.82f);
				if (k < 4) {
					b.add_foliage_cluster(RPos(c2x2, rot, (k & 1) ? -0.44f : 0.44f, 0.14f + fh, oz), 0.12f, 0.09f, 0.12f, 6, leaf_c, 3.0f);
				}
			}
			// Crisp white diagrid exoskeleton mullions on flanks
			for (float fx : {-0.84f, 0.84f}) {
				for (float fz : {-0.60f, 0.0f, 0.60f}) {
					RBox(b, c2x2, rot, fx, 1.18f, fz, 0.06f, 2.24f, 0.06f, white_c, 5.0f, 0.82f);
				}
			}
			return true;
		}
		case Godot3DLandmarkKind::Beethoven400Tower: { // 2x2 Warm sandy-limestone & dark-bronze gridded tower over colonnade podium (h=2.70)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			const Color sandy(0.80f, 0.72f, 0.60f);
			const Color bronze_d(0.32f, 0.26f, 0.22f);
			// Double-height colonnade podium
			RBox(b, c2x2, rot, 0.0f, 0.28f, 0.0f, 1.66f, 0.44f, 1.56f, bronze_d, 5.0f, 0.20f);
			for (float cx : {-0.72f, -0.36f, 0.0f, 0.36f, 0.72f}) {
				RBox(b, c2x2, rot, cx, 0.28f,  0.80f, 0.09f, 0.46f, 0.09f, sandy, 7.0f, 0.0f);
				RBox(b, c2x2, rot, cx, 0.28f, -0.80f, 0.09f, 0.46f, 0.09f, sandy, 7.0f, 0.0f);
			}
			// Gridded sandy-limestone tower shaft
			RBox(b, c2x2, rot, 0.0f, 1.56f, 0.0f, 1.38f, 2.12f, 1.24f, Color(0.18f, 0.30f, 0.40f), 6.0f, 0.24f);
			for (int k = 0; k <= 6; k++) {
				RBox(b, c2x2, rot, 0.0f, 0.54f + k * 0.34f, 0.0f, 1.46f, 0.08f, 1.32f, sandy, 7.0f, 0.0f);
			}
			for (float px : {-0.68f, -0.22f, 0.22f, 0.68f}) {
				RBox(b, c2x2, rot, px, 1.56f,  0.635f, 0.08f, 2.16f, 0.05f, sandy, 7.0f, 0.0f);
				RBox(b, c2x2, rot, px, 1.56f, -0.635f, 0.08f, 2.16f, 0.05f, sandy, 7.0f, 0.0f);
			}
			RBox(b, c2x2, rot, 0.0f, 2.66f, 0.0f, 1.12f, 0.12f, 0.98f, bronze_d, 5.0f, 0.78f);
			return true;
		}
		case Godot3DLandmarkKind::StationZuidHall: { // 4x1 Sleek modern white-steel & arched blue-glass transit canopy hall (h=0.88)
			RBox(b, c4x1, rot, 0.0f, 0.03f, 0.0f, 3.92f, 0.06f, 0.96f, Color(0.54f, 0.56f, 0.60f), 5.0f, 0.1f);
			// Glowing concourse platforms
			RBox(b, c4x1, rot, 0.0f, 0.18f, 0.0f, 3.68f, 0.24f, 0.66f, Color(0.94f, 0.90f, 0.74f), 6.0f, 0.88f);
			// Arched blue-glass transit canopy & white steel structural ribs
			RBox(b, c4x1, rot, 0.0f, 0.60f, 0.0f, 3.76f, 0.22f, 0.86f, glass_blue, 6.0f, 0.28f);
			RBox(b, c4x1, rot, 0.0f, 0.78f, 0.0f, 3.84f, 0.10f, 0.60f, white_c, 5.0f, 0.82f);
			for (int i = -4; i <= 4; i++) {
				float rx = static_cast<float>(i) * 0.44f;
				RBox(b, c4x1, rot, rx, 0.48f,  0.42f, 0.065f, 0.82f, 0.065f, white_c, 5.0f, 0.82f);
				RBox(b, c4x1, rot, rx, 0.48f, -0.42f, 0.065f, 0.82f, 0.065f, white_c, 5.0f, 0.82f);
			}
			return true;
		}
		case Godot3DLandmarkKind::MondriaanTower: { // 1x1 Tall pale-limestone & glass tower w/ open rooftop cube frame (h=2.55)
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 0.94f, Color(0.54f, 0.56f, 0.58f), 5.0f, 0.1f);
			RBox(b, c1x1, rot, 0.0f, 1.18f, 0.0f, 0.66f, 2.24f, 0.62f, pale_stone, 7.0f, 0.0f);
			RBox(b, c1x1, rot, 0.0f, 1.18f, 0.316f, 0.50f, 2.08f, 0.018f, Color(0.16f, 0.28f, 0.46f), 6.0f, 0.24f);
			// Signature open glowing rooftop frame cube
			for (float fx : {-0.26f, 0.26f}) {
				for (float fz : {-0.24f, 0.24f}) {
					RBox(b, c1x1, rot, fx, 2.44f, fz, 0.05f, 0.28f, 0.05f, white_c, 5.0f, 0.82f);
				}
			}
			RBox(b, c1x1, rot, 0.0f, 2.58f, 0.0f, 0.58f, 0.05f, 0.54f, Color(0.96f, 0.94f, 0.82f), 6.0f, 0.90f);
			return true;
		}
		case Godot3DLandmarkKind::BreitnerTower: { // 1x1 Metallic blue-silver glass tower w/ tall angled sail fin (h=2.25)
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 0.94f, Color(0.52f, 0.54f, 0.58f), 5.0f, 0.1f);
			RBox(b, c1x1, rot, 0.0f, 1.08f, 0.0f, 0.64f, 2.04f, 0.58f, Color(0.32f, 0.48f, 0.64f), 6.0f, 0.26f);
			RBox(b, c1x1, rot, 0.26f, 1.32f, 0.0f, 0.06f, 2.25f, 0.62f, Color(0.84f, 0.87f, 0.91f), 5.0f, 0.84f);
			return true;
		}
		case Godot3DLandmarkKind::Stopera: { // 2x2 White-marble semicircular opera drum + warm red-brick civic wings
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Warm red-brick City Hall wings
			RBox(b, c2x2, rot, -0.34f, 0.34f, -0.30f, 1.12f, 0.56f, 1.06f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, -0.34f, 0.63f, -0.30f, 1.16f, 0.06f, 1.10f, pale_stone, 7.0f, 0.0f);
			// Sweeping white-marble semicircular Opera drum overlooking the Amstel
			b.add_prism_cone(RPos(c2x2, rot, 0.30f, 0.06f, 0.26f), 0.58f, 0.58f, 0.54f, 16, travertine, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x2, rot, 0.30f, 0.22f, 0.26f), 0.60f, 0.60f, 0.16f, 16, glass_blue, 6.0f, 0.22f);
			b.add_prism_cone(RPos(c2x2, rot, 0.30f, 0.60f, 0.26f), 0.44f, 0.40f, 0.14f, 12, slate, 2.0f, 0.45f);
			return true;
		}
		case Godot3DLandmarkKind::Munttoren: { // Monumental 2x2 De Munt: 1480 octagonal bastion, 1885 guardhouse & Hendrick de Keyser carillon spire!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			const float tx = -0.26f, tz = 0.18f;
			// 1480 Medieval red-brick octagonal Regulierspoort bastion base
			b.add_prism_cone(RPos(c2x2, rot, tx, 0.06f, tz), 0.56f, 0.54f, 0.74f, 8, brick_red, 0.0f, 0.42f);
			b.add_prism_cone(RPos(c2x2, rot, tx, 0.76f, tz), 0.58f, 0.58f, 0.06f, 8, sandstone, 7.0f, 0.0f);
			// Dark recessed Gothic gateway arch on bastion
			RBox(b, c2x2, rot, tx, 0.24f, tz + 0.53f, 0.26f, 0.34f, 0.06f, Color(0.12f, 0.13f, 0.16f), 7.0f, 0.0f);
			// Attached 1885 Willem Springer Neo-Renaissance Guardhouse (Wachthuisje) w/ stepped Dutch gable
			const float gx = 0.46f, gz = -0.26f;
			RBox(b, c2x2, rot, gx, 0.34f, gz, 0.86f, 0.56f, 0.94f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, gx, 0.62f, gz, 0.90f, 0.045f, 0.98f, sandstone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, gx, 0.64f, gz, 0.90f, 0.98f, 0.26f, false, slate, 2.0f, 0.45f, &brick_red, 0.0f, 0.42f);
			AddDutchGable(b, c2x2, rot, gx, 0.64f, gz + 0.47f, 0.56f, 0.28f, 0, brick_red, white_c, slate, false);
			for (float wx : {-0.22f, 0.22f}) {
				RBox(b, c2x2, rot, gx + wx, 0.38f, gz + 0.48f, 0.16f, 0.22f, 0.02f, white_c, 4.0f, 0.72f);
				RBox(b, c2x2, rot, gx + wx, 0.38f, gz + 0.49f, 0.11f, 0.16f, 0.015f, glass_blue, 6.0f, 0.22f);
			}
			// Hendrick de Keyser 1620 octagonal Bentheim sandstone clock drum + 4 glowing clock faces
			b.add_prism_cone(RPos(c2x2, rot, tx, 0.82f, tz), 0.40f, 0.38f, 0.48f, 8, pale_stone, 7.0f, 0.0f);
			for (float sgn : {-1.0f, 1.0f}) {
				RBox(b, c2x2, rot, tx, 1.10f, tz + sgn * 0.385f, 0.20f, 0.20f, 0.024f, white_c, 6.0f, 0.92f);
				RBox(b, c2x2, rot, tx + sgn * 0.385f, 1.10f, tz, 0.024f, 0.20f, 0.20f, white_c, 6.0f, 0.92f);
			}
			// Overhanging sandstone gallery balustrade
			b.add_prism_cone(RPos(c2x2, rot, tx, 1.30f, tz), 0.46f, 0.46f, 0.055f, 8, sandstone, 7.0f, 0.0f);
			// Open white Renaissance carillon belfry lantern with gilded Hemony bells gleaming inside!
			for (float bx : {-0.18f, 0.18f}) {
				for (float bz : {-0.18f, 0.18f}) {
					RBox(b, c2x2, rot, tx + bx, 1.54f, tz + bz, 0.07f, 0.38f, 0.07f, white_c, 7.0f, 0.0f);
				}
			}
			b.add_prism_cone(RPos(c2x2, rot, tx, 1.44f, tz), 0.11f, 0.06f, 0.14f, 8, gold, 5.0f, 0.88f);
			// Bulbous verdigris-green copper pear cupola + slender dark-slate spire + golden globe & vane (y ≈ 2.42)
			b.add_prism_cone(RPos(c2x2, rot, tx, 1.72f, tz), 0.34f, 0.14f, 0.22f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x2, rot, tx, 1.94f, tz), 0.16f, 0.018f, 0.36f, 8, slate, 2.0f, 0.45f);
			b.add_sphere_tank(RPos(c2x2, rot, tx, 2.33f, tz), 0.036f, 0.036f, 0.036f, 8, gold, 5.0f, 0.88f);
			b.add_prism_cone(RPos(c2x2, rot, tx, 2.36f, tz), 0.016f, 0.008f, 0.10f, 6, gold, 5.0f, 0.88f);
			return true;
		}
		case Godot3DLandmarkKind::Zuiderkerk: { // 1x2 Renaissance brick hall church + tiered sandstone belfry + green copper spire (h=1.95)
			RBox(b, c1x2, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 1.92f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			RBox(b, c1x2, rot, 0.0f, 0.34f, -0.22f, 0.78f, 0.56f, 1.20f, brick_red, 0.0f, 0.42f);
			RRoof(b, c1x2, rot, 0.0f, 0.62f, -0.22f, 0.82f, 1.24f, 0.24f, false, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			RBox(b, c1x2, rot, 0.0f, 0.58f, 0.58f, 0.36f, 1.04f, 0.36f, brick_red, 0.0f, 0.42f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 1.10f, 0.58f), 0.19f, 0.17f, 0.38f, 8, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 1.48f, 0.58f), 0.18f, 0.02f, 0.40f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 1.88f, 0.58f), 0.02f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::StNicholasBasilica: { // 2x1 Neo-Baroque twin-towered church + octagonal green copper dome (h=1.75)
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 0.94f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, 0.0f, 0.36f, -0.04f, 1.62f, 0.60f, 0.72f, brick_dark, 0.0f, 0.42f);
			RRoof(b, c2x1, rot, 0.0f, 0.66f, -0.04f, 1.66f, 0.76f, 0.22f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			for (float sx : {-0.48f, 0.48f}) {
				RBox(b, c2x1, rot, sx, 0.58f, 0.24f, 0.28f, 1.04f, 0.28f, brick_red, 0.0f, 0.42f);
				b.add_prism_cone(RPos(c2x1, rot, sx, 1.10f, 0.24f), 0.16f, 0.02f, 0.34f, 8, copper_green, 5.0f, 0.55f);
			}
			// Soaring octagonal verdigris-green copper crossing dome
			b.add_prism_cone(RPos(c2x1, rot, 0.0f, 0.66f, -0.06f), 0.36f, 0.34f, 0.36f, 8, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x1, rot, 0.0f, 1.02f, -0.06f), 0.38f, 0.08f, 0.52f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x1, rot, 0.0f, 1.54f, -0.06f), 0.06f, 0.01f, 0.22f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::StedelijkMuseum: { // Monumental 3x2 1895 Neo-Renaissance red-brick wing + gleaming white cantilevered "Bathtub"!
			// Note: c3x2 rotated by rot=3 (east) swaps local X (2 tiles N-S) and local Z (3 tiles E-W)
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 2.92f, Color(0.64f, 0.64f, 0.62f), 5.0f, 0.1f);
			// Historic 1895 Weissman Neo-Renaissance red-brick wing (west/back along Paulus Potterstraat)
			RBox(b, c3x2, rot, 0.0f, 0.40f, -0.68f, 1.74f, 0.68f, 1.24f, brick_red, 0.0f, 0.42f);
			RBox(b, c3x2, rot, 0.0f, 0.52f, -0.68f, 1.78f, 0.05f, 1.28f, sandstone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.74f, -0.68f, 1.78f, 1.28f, 0.24f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			for (float tx : {-0.72f, 0.72f}) {
				b.add_prism_cone(RPos(c3x2, rot, tx, 0.74f, -1.16f), 0.14f, 0.02f, 0.30f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
			}
			// Benthem Crouwel's iconic gleaming white cantilevered "Bathtub" (Badkuip) overlooking Museumplein (+Z = east)!
			RBox(b, c3x2, rot, 0.0f, 0.21f, 0.52f, 1.46f, 0.30f, 1.16f, glass_blue, 6.0f, 0.26f);
			RBox(b, c3x2, rot, 0.0f, 0.16f, 1.11f, 0.96f, 0.20f, 0.024f, Color(0.96f, 0.90f, 0.72f), 6.0f, 0.90f);
			// Dramatic pure-white overhanging monolithic volume + shadow reveal + rooftop skylight
			RBox(b, c3x2, rot, 0.0f, 0.55f, 0.60f, 1.82f, 0.38f, 1.54f, white_c, 5.0f, 0.10f);
			RBox(b, c3x2, rot, 0.0f, 0.76f, 0.60f, 1.22f, 0.04f, 0.94f, Color(0.24f, 0.28f, 0.34f), 6.0f, 0.26f);
			return true;
		}
		case Godot3DLandmarkKind::MocoMuseum: { // 2x1 Villa Alsberg (1904 heritage townhouse + vibrant modern magenta-pink accent!)
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.66f, 0.64f, 0.60f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, 0.0f, 0.38f, -0.04f, 1.72f, 0.64f, 0.76f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x1, rot, 0.0f, 0.70f, -0.04f, 1.78f, 0.80f, 0.20f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// Signature modern Moco magenta-pink banner/awning accent facing Museumplein (+Z)
			RBox(b, c2x1, rot, 0.0f, 0.24f, 0.37f, 0.82f, 0.08f, 0.10f, Color(0.88f, 0.20f, 0.52f), 5.0f, 0.80f);
			RBox(b, c2x1, rot, -0.48f, 0.42f, 0.35f, 0.22f, 0.34f, 0.025f, Color(0.88f, 0.20f, 0.52f), 5.0f, 0.80f);
			RBox(b, c2x1, rot, 0.48f, 0.44f, 0.35f, 0.18f, 0.26f, 0.020f, glass_blue, 6.0f, 0.24f);
			// Small sculptural garden accent on front terrace
			b.add_sphere_tank(RPos(c2x1, rot, 0.62f, 0.14f, 0.42f), 0.085f, 0.085f, 0.085f, 8, Color(0.92f, 0.34f, 0.56f), 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::AnneFrankHouse: { // 1x1 Historic Prinsengracht dark-brown gable house + modern glass entrance wing
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.96f, 0.06f, 0.96f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			const Color dark_b(0.24f, 0.16f, 0.13f);
			RBox(b, c1x1, rot, -0.18f, 0.42f, 0.0f, 0.46f, 0.72f, 0.74f, dark_b, 0.0f, 0.42f);
			RRoof(b, c1x1, rot, -0.18f, 0.78f, 0.0f, 0.48f, 0.78f, 0.22f, false, slate, 2.0f, 0.45f, &dark_b, 0.0f, 0.42f);
			AddDutchGable(b, c1x1, rot, -0.18f, 0.78f, 0.37f, 0.46f, 0.22f, 0, dark_b, white_c, slate, true);
			// Crisp white canal-house window rows
			for (float wy : {0.26f, 0.46f, 0.66f}) {
				for (float wx : {-0.28f, -0.08f}) {
					RBox(b, c1x1, rot, wx, wy, 0.378f, 0.11f, 0.12f, 0.016f, white_c, 4.0f, 0.72f);
					RBox(b, c1x1, rot, wx, wy, 0.386f, 0.075f, 0.088f, 0.012f, glass_blue, 6.0f, 0.22f);
				}
			}
			// Modern glass-and-limestone corner museum entrance wing
			RBox(b, c1x1, rot, 0.24f, 0.38f, 0.0f, 0.36f, 0.64f, 0.72f, pale_stone, 7.0f, 0.0f);
			RBox(b, c1x1, rot, 0.24f, 0.38f, 0.368f, 0.28f, 0.56f, 0.018f, glass_blue, 6.0f, 0.26f);
			return true;
		}
		case Godot3DLandmarkKind::DeBijenkorf: { // 2x2 Monumental 1914 pale Bentheim-sandstone department store + copper cupola
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.88f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.48f, 0.0f, 1.84f, 0.84f, 1.72f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.92f, 0.0f, 1.88f, 0.06f, 1.76f, sandstone, 7.0f, 0.0f);
			// Warm illuminated ground display arcades
			for (float wx : {-0.62f, -0.20f, 0.22f, 0.64f}) {
				RBox(b, c2x2, rot, wx, 0.22f, 0.868f, 0.28f, 0.28f, 0.020f, Color(0.96f, 0.86f, 0.62f), 6.0f, 0.88f);
				RBox(b, c2x2, rot, wx, 0.60f, 0.868f, 0.24f, 0.30f, 0.018f, glass_blue, 6.0f, 0.24f);
			}
			RRoof(b, c2x2, rot, 0.0f, 0.95f, 0.0f, 1.84f, 1.72f, 0.22f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			for (float sx : {-0.82f, 0.82f}) {
				for (float sz : {-0.74f, 0.74f}) {
					b.add_prism_cone(RPos(c2x2, rot, sx, 0.95f, sz), 0.14f, 0.02f, 0.30f, 6, copper_green, 5.0f, 0.55f);
				}
			}
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.06f, 0.0f), 0.34f, 0.12f, 0.32f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.38f, 0.0f), 0.03f, 0.008f, 0.12f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::MagnaPlaza: { // 2x2 Ornate 1899 Neo-Gothic red-brick & sandstone palace w/ 5 fairy-tale slate spires!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.88f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.45f, 0.0f, 1.82f, 0.78f, 1.70f, brick_red, 0.0f, 0.42f);
			for (float sy : {0.28f, 0.56f, 0.84f}) {
				RBox(b, c2x2, rot, 0.0f, sy, 0.0f, 1.86f, 0.05f, 1.74f, pale_stone, 7.0f, 0.0f);
			}
			RRoof(b, c2x2, rot, 0.0f, 0.84f, 0.0f, 1.82f, 1.70f, 0.28f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// 4 corner fairy-tale spire turrets + central tower spire
			for (float sx : {-0.82f, 0.82f}) {
				for (float sz : {-0.76f, 0.76f}) {
					RBox(b, c2x2, rot, sx, 0.68f, sz, 0.24f, 0.52f, 0.24f, brick_dark, 0.0f, 0.42f);
					b.add_prism_cone(RPos(c2x2, rot, sx, 0.94f, sz), 0.17f, 0.015f, 0.58f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
					b.add_prism_cone(RPos(c2x2, rot, sx, 1.52f, sz), 0.02f, 0.008f, 0.10f, 4, gold, 5.0f, 0.85f);
				}
			}
			RBox(b, c2x2, rot, 0.0f, 1.00f, 0.0f, 0.36f, 0.34f, 0.36f, brick_red, 0.0f, 0.42f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.17f, 0.0f), 0.22f, 0.018f, 0.48f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
			return true;
		}
		case Godot3DLandmarkKind::PatheTuschinski: { // 2x1 1921 Art Deco terracotta cinema + twin turquoise-copper onion domes + marquee!
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 0.94f, Color(0.54f, 0.50f, 0.46f), 7.0f, 0.0f);
			const Color ochre(0.84f, 0.68f, 0.42f);
			RBox(b, c2x1, rot, 0.0f, 0.42f, 0.0f, 1.78f, 0.72f, 0.80f, ochre, 0.0f, 0.42f);
			// Glowing golden Art Deco marquee + stained-glass central loggia
			RBox(b, c2x1, rot, 0.0f, 0.18f, 0.45f, 1.04f, 0.08f, 0.14f, Color(1.0f, 0.82f, 0.30f), 6.0f, 0.92f);
			RBox(b, c2x1, rot, 0.0f, 0.48f, 0.408f, 0.62f, 0.36f, 0.024f, Color(0.92f, 0.54f, 0.24f), 6.0f, 0.86f);
			// Twin sculpted turquoise-copper onion-domed corner towers!
			for (float sx : {-0.72f, 0.72f}) {
				RBox(b, c2x1, rot, sx, 0.56f, 0.24f, 0.34f, 1.00f, 0.34f, ochre, 7.0f, 0.0f);
				b.add_prism_cone(RPos(c2x1, rot, sx, 1.06f, 0.24f), 0.22f, 0.18f, 0.18f, 8, copper_green, 5.0f, 0.55f);
				b.add_prism_cone(RPos(c2x1, rot, sx, 1.24f, 0.24f), 0.18f, 0.018f, 0.24f, 8, copper_green, 5.0f, 0.55f);
				b.add_prism_cone(RPos(c2x1, rot, sx, 1.48f, 0.24f), 0.02f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
			}
			return true;
		}
		case Godot3DLandmarkKind::HermitageAmsterdam: { // 3x2 Grand 1681 classical white & warm-brick courtyard palace (H'ART)
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.58f, 0.58f, 0.54f), 7.0f, 0.0f);
			// Manicured green inner courtyard lawn
			RBox(b, c3x2, rot, 0.0f, 0.075f, 0.0f, 1.56f, 0.04f, 1.12f, leaf_c, 3.0f, 0.0f);
			// Symmetrical U/square classical wings in crisp pale white-stone & dark-slate hipped roofs
			RBox(b, c3x2, rot, 0.0f, 0.39f, -0.68f, 2.76f, 0.66f, 0.44f, pale_stone, 7.0f, 0.0f);
			RBox(b, c3x2, rot, 0.0f, 0.39f,  0.68f, 2.76f, 0.66f, 0.44f, pale_stone, 7.0f, 0.0f);
			RBox(b, c3x2, rot, -1.16f, 0.39f, 0.0f, 0.46f, 0.66f, 1.00f, pale_stone, 7.0f, 0.0f);
			RBox(b, c3x2, rot,  1.16f, 0.39f, 0.0f, 0.46f, 0.66f, 1.00f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.72f, -0.68f, 2.80f, 0.48f, 0.22f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.72f,  0.68f, 2.80f, 0.48f, 0.22f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, -1.16f, 0.72f, 0.0f, 0.50f, 1.02f, 0.22f, false, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot,  1.16f, 0.72f, 0.0f, 0.50f, 1.02f, 0.22f, false, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.72f, 0.90f, 0.96f, 0.16f, 0.24f, false, travertine, 7.0f, 0.0f, &travertine, 7.0f, 0.0f);
			return true;
		}
		case Godot3DLandmarkKind::AmstelHotel: { // 2x2 Grand 1867 French-château cream-sandstone palace hotel + slate mansards
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.84f, Color(0.60f, 0.58f, 0.54f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.44f, 0.0f, 1.76f, 0.76f, 1.24f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.48f, 0.0f, 0.64f, 0.84f, 1.44f, travertine, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 0.82f, 0.0f, 1.80f, 1.28f, 0.28f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			for (float sx : {-0.76f, 0.76f}) {
				RBox(b, c2x2, rot, sx, 0.52f, 0.0f, 0.34f, 0.92f, 1.40f, pale_stone, 7.0f, 0.0f);
				RRoof(b, c2x2, rot, sx, 0.98f, 0.0f, 0.38f, 1.44f, 0.22f, false, slate, 2.0f, 0.45f, &travertine, 7.0f, 0.0f);
			}
			RBox(b, c2x2, rot, 0.0f, 0.20f, 0.78f, 0.52f, 0.24f, 0.18f, travertine, 7.0f, 0.0f);
			return true;
		}
		case Godot3DLandmarkKind::Montelbaanstoren: { // 1x1 1516 medieval red-brick tower + De Keyser white wooden octagon spire
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.92f, 0.06f, 0.92f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.06f, 0), 0.38f, 0.36f, 0.66f, 10, brick_dark, 0.0f, 0.42f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.72f, 0), 0.42f, 0.42f, 0.055f, 8, sandstone, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.775f, 0), 0.28f, 0.26f, 0.40f, 8, white_c, 4.0f, 0.72f);
			RBox(b, c1x1, rot, 0.0f, 1.00f, 0.27f, 0.14f, 0.14f, 0.02f, gold, 5.0f, 0.85f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.175f, 0), 0.29f, 0.14f, 0.22f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.395f, 0), 0.14f, 0.015f, 0.42f, 8, slate, 2.0f, 0.45f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.815f, 0), 0.02f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::Schreierstoren: { // 1x1 1487 stout medieval dark-brick defense bastion + conical slate roof
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.92f, 0.06f, 0.92f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.06f, 0), 0.42f, 0.40f, 0.62f, 10, brick_dark, 0.0f, 0.42f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.64f, 0), 0.44f, 0.44f, 0.05f, 10, sandstone, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.69f, 0), 0.45f, 0.02f, 0.48f, 10, slate, 2.0f, 0.45f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.17f, 0), 0.02f, 0.008f, 0.12f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::Noorderkerk: { // 2x2 Hendrick de Keyser 1623 Greek-cross Renaissance brick church + central spire
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.38f, 0.0f, 1.74f, 0.64f, 0.78f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 0.38f, 0.0f, 0.78f, 0.64f, 1.74f, brick_red, 0.0f, 0.42f);
			RRoof(b, c2x2, rot, 0.0f, 0.70f, 0.0f, 1.78f, 0.82f, 0.28f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 0.70f, 0.0f, 0.82f, 1.78f, 0.28f, false, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 0.96f, 0.0f), 0.15f, 0.12f, 0.30f, 8, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.26f, 0.0f), 0.14f, 0.015f, 0.42f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.68f, 0.0f), 0.02f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::MolenDeGooyer: { // 1x1 Tallest wooden octagonal smock windmill w/ elevated stage & 4 lattice sails
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.92f, 0.06f, 0.92f, Color(0.52f, 0.50f, 0.46f), 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.06f, 0), 0.36f, 0.32f, 0.36f, 8, brick_red, 0.0f, 0.42f);
			// Elevated wooden stelling gallery deck
			b.add_prism_cone(c1x1 + Vector3(0, 0.40f, 0), 0.48f, 0.48f, 0.05f, 8, Color(0.42f, 0.28f, 0.16f), 4.0f, 0.72f);
			// Tall dark-timber thatched octagonal smock body
			b.add_prism_cone(c1x1 + Vector3(0, 0.45f, 0), 0.30f, 0.18f, 0.72f, 8, Color(0.28f, 0.22f, 0.16f), 4.0f, 0.72f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.17f, 0), 0.22f, 0.06f, 0.18f, 8, Color(0.18f, 0.16f, 0.14f), 2.0f, 0.45f);
			// 4 classic windmill lattice sails
			Vector3 hub = RPos(c1x1, rot, 0.0f, 1.18f, 0.26f);
			for (int s = 0; s < 4; s++) {
				float ang = 0.40f + static_cast<float>(s) * (kPi * 0.5f);
				Vector3 tip = RPos(c1x1, rot, std::cos(ang) * 0.62f, 1.18f + std::sin(ang) * 0.62f, 0.26f);
				AddClosedBeam(b, hub, tip, 0.036f, 0.024f, white_c, 4.0f, 0.72f);
			}
			return true;
		}
		case Godot3DLandmarkKind::Tropenmuseum: { // 3x2 Monumental 1926 red-brick & pale-limestone palace + clock tower & copper dome!
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			RBox(b, c3x2, rot, 0.0f, 0.43f, 0.0f, 2.82f, 0.74f, 1.66f, brick_red, 0.0f, 0.42f);
			RBox(b, c3x2, rot, 0.0f, 0.56f, 0.0f, 2.86f, 0.06f, 1.70f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.80f, 0.0f, 2.86f, 1.70f, 0.28f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			// Central octagonal verdigris-copper dome
			b.add_prism_cone(RPos(c3x2, rot, 0.0f, 0.96f, 0.0f), 0.42f, 0.16f, 0.40f, 8, copper_green, 5.0f, 0.55f);
			// Tall corner brick-and-stone clock tower (y ≈ 1.88)
			RBox(b, c3x2, rot, -1.04f, 0.84f, 0.52f, 0.46f, 1.56f, 0.46f, brick_red, 0.0f, 0.42f);
			RBox(b, c3x2, rot, -1.04f, 1.44f, 0.76f, 0.20f, 0.20f, 0.02f, white_c, 6.0f, 0.92f);
			b.add_prism_cone(RPos(c3x2, rot, -1.04f, 1.62f, 0.52f), 0.28f, 0.02f, 0.28f, 8, copper_green, 5.0f, 0.55f);
			return true;
		}
		case Godot3DLandmarkKind::HetSchip: { // 2x2 Michel de Klerk 1919 Amsterdam School expressionist block + surreal spire!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.86f, Color(0.52f, 0.50f, 0.46f), 7.0f, 0.0f);
			const Color ams_red(0.62f, 0.22f, 0.13f);
			RBox(b, c2x2, rot, 0.0f, 0.40f, 0.0f, 1.80f, 0.68f, 1.46f, ams_red, 0.0f, 0.45f);
			// Curved ship-prow corner bay
			b.add_prism_cone(RPos(c2x2, rot, 0.82f, 0.06f, 0.52f), 0.28f, 0.26f, 0.74f, 10, ams_red, 0.0f, 0.45f);
			for (float fy : {0.26f, 0.46f, 0.64f}) {
				RBox(b, c2x2, rot, 0.0f, fy, 0.738f, 1.56f, 0.06f, 0.020f, white_c, 4.0f, 0.72f);
			}
			RRoof(b, c2x2, rot, 0.0f, 0.74f, 0.0f, 1.84f, 1.50f, 0.24f, true, slate, 2.0f, 0.45f, &ams_red, 0.0f, 0.45f);
			// Unmistakable surreal vertical brick-and-slate needle spire (y ≈ 1.82!)
			RBox(b, c2x2, rot, -0.34f, 1.06f, 0.30f, 0.22f, 0.74f, 0.22f, ams_red, 0.0f, 0.45f);
			b.add_prism_cone(RPos(c2x2, rot, -0.34f, 1.43f, 0.30f), 0.14f, 0.015f, 0.42f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
			return true;
		}
		case Godot3DLandmarkKind::ObaLibrary: { // 2x2 Contemporary Jo Coenen pale-limestone & curved-glass library + wide canopy
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.88f, Color(0.56f, 0.58f, 0.60f), 5.0f, 0.1f);
			RBox(b, c2x2, rot, 0.0f, 0.60f, -0.08f, 1.72f, 1.08f, 1.48f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.60f,  0.668f, 1.46f, 0.96f, 0.022f, glass_blue, 6.0f, 0.26f);
			// Signature wide overhanging pale-silver roof canopy & rooftop terrace
			RBox(b, c2x2, rot, 0.0f, 1.18f, 0.04f, 1.90f, 0.08f, 1.76f, Color(0.86f, 0.88f, 0.91f), 5.0f, 0.82f);
			RBox(b, c2x2, rot, -0.24f, 1.28f, -0.18f, 0.94f, 0.12f, 0.78f, glass_blue, 6.0f, 0.26f);
			return true;
		}
		case Godot3DLandmarkKind::DeHallen: { // 3x2 Historic 1902 5-bay sawtooth red-brick tram depot + clerestory bays
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			for (int i = -2; i <= 2; i++) {
				float bx = static_cast<float>(i) * 0.56f;
				RBox(b, c3x2, rot, bx, 0.34f, 0.0f, 0.52f, 0.56f, 1.76f, brick_red, 0.0f, 0.42f);
				RRoof(b, c3x2, rot, bx, 0.62f, 0.0f, 0.54f, 1.78f, 0.22f, false, slate, 2.0f, 0.45f, &brick_dark, 0.0f, 0.42f);
				RBox(b, c3x2, rot, bx, 0.22f, 0.888f, 0.32f, 0.28f, 0.020f, Color(0.96f, 0.84f, 0.54f), 6.0f, 0.86f);
			}
			return true;
		}
		case Godot3DLandmarkKind::GashouderWestergas: { // 2x2 Iconic 1902 massive circular red-brick & iron-truss gas holder
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.48f, 0.48f, 0.46f), 7.0f, 0.0f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.06f, 0), 0.88f, 0.88f, 0.72f, 20, brick_dark, 0.0f, 0.42f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.78f, 0), 0.90f, 0.32f, 0.22f, 20, iron_c, 5.0f, 0.82f);
			// Exposed dark-steel exterior vertical guide-frame columns
			for (int i = 0; i < 12; i++) {
				float a = static_cast<float>(i) * (2.0f * kPi / 12.0f);
				RBox(b, c2x2, rot, std::cos(a) * 0.90f, 0.46f, std::sin(a) * 0.90f, 0.055f, 0.80f, 0.055f, iron_c, 5.0f, 0.84f);
			}
			return true;
		}
		case Godot3DLandmarkKind::RaiAmsterdam: { // 4x2 Europacomplex silver-vaulted exhibition hall + iconic blue-white RAI pylon!
			RBox(b, c4x2, rot, 0.0f, 0.03f, 0.0f, 3.92f, 0.06f, 1.92f, Color(0.56f, 0.58f, 0.62f), 5.0f, 0.1f);
			RBox(b, c4x2, rot, 0.0f, 0.40f, 0.0f, 3.72f, 0.68f, 1.62f, Color(0.82f, 0.85f, 0.89f), 5.0f, 0.80f);
			RBox(b, c4x2, rot, 0.0f, 0.36f, 0.818f, 3.44f, 0.52f, 0.022f, glass_blue, 6.0f, 0.28f);
			RRoof(b, c4x2, rot, 0.0f, 0.74f, 0.0f, 3.76f, 1.66f, 0.26f, true, Color(0.76f, 0.80f, 0.86f), 5.0f, 0.82f);
			// Iconic tall blue-and-white RAI landmark pylon tower (y ≈ 1.92!)
			RBox(b, c4x2, rot, -1.56f, 0.98f, 0.66f, 0.22f, 1.84f, 0.22f, white_c, 5.0f, 0.82f);
			RBox(b, c4x2, rot, -1.56f, 1.54f, 0.78f, 0.36f, 0.24f, 0.08f, Color(0.10f, 0.34f, 0.72f), 6.0f, 0.88f);
			return true;
		}
		case Godot3DLandmarkKind::Pontsteiger: { // 3x2 Iconic 90m golden-bronze Houthavens giant "chair/arch" bridge-tower (h≈2.95)!
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.88f, Color(0.46f, 0.48f, 0.52f), 5.0f, 0.1f);
			const Color p_bronze(0.74f, 0.54f, 0.28f);
			const Color p_dark(0.24f, 0.26f, 0.30f);
			// Two soaring 18-story bronze-and-glass legs spanning an open monumental portal!
			for (float sx : {-0.92f, 0.92f}) {
				RBox(b, c3x2, rot, sx, 1.48f, 0.0f, 0.82f, 2.84f, 1.38f, p_bronze, 5.0f, 0.72f);
				RBox(b, c3x2, rot, sx, 1.48f, 0.698f, 0.62f, 2.66f, 0.022f, glass_blue, 6.0f, 0.26f);
			}
			// Dramatic high-level cantilevered golden-bronze sky-bridge bar hovering over the portal (y=1.90..2.92)
			RBox(b, c3x2, rot, 0.0f, 2.41f, 0.0f, 2.74f, 1.02f, 1.44f, p_bronze, 5.0f, 0.74f);
			RBox(b, c3x2, rot, 0.0f, 2.41f, 0.728f, 2.48f, 0.82f, 0.022f, p_dark, 6.0f, 0.24f);
			RBox(b, c3x2, rot, 0.0f, 2.95f, 0.0f, 2.52f, 0.06f, 1.24f, p_dark, 5.0f, 0.80f);
			return true;
		}
		case Godot3DLandmarkKind::Bimhuis: { // 2x1 Iconic cantilevered jet-black jazz concert box overlooking the IJ
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.46f, 0.48f, 0.52f), 5.0f, 0.1f);
			// Angled dark-steel support piers
			for (float px : {-0.54f, 0.54f}) {
				RBox(b, c2x1, rot, px, 0.22f, -0.10f, 0.14f, 0.34f, 0.46f, iron_c, 5.0f, 0.82f);
			}
			// Dramatic overhanging jet-black concert box + panoramic IJ jazz-hall window
			RBox(b, c2x1, rot, 0.0f, 0.58f, 0.08f, 1.74f, 0.56f, 0.86f, Color(0.10f, 0.11f, 0.14f), 5.0f, 0.65f);
			RBox(b, c2x1, rot, 0.0f, 0.58f, 0.518f, 1.54f, 0.42f, 0.024f, Color(0.96f, 0.84f, 0.52f), 6.0f, 0.88f);
			return true;
		}
		case Godot3DLandmarkKind::DeNederlandscheBank: { // 2x2 Pale-sandstone modernist central bank HQ + circular glass atrium
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.88f, Color(0.56f, 0.56f, 0.54f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.54f, 0.0f, 1.84f, 0.96f, 1.66f, pale_stone, 7.0f, 0.0f);
			for (float lx : {-0.72f, -0.36f, 0.0f, 0.36f, 0.72f}) {
				RBox(b, c2x2, rot, lx, 0.54f,  0.838f, 0.06f, 0.88f, 0.04f, sandstone, 7.0f, 0.0f);
				RBox(b, c2x2, rot, lx, 0.54f, -0.838f, 0.06f, 0.88f, 0.04f, sandstone, 7.0f, 0.0f);
			}
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 0.06f, 0.0f), 0.52f, 0.52f, 1.02f, 16, glass_blue, 6.0f, 0.26f);
			return true;
		}
		case Godot3DLandmarkKind::HotelOkura: { // 2x2 Iconic 78m 1971 sleek white-concrete 23-story tower + glowing rooftop crown (h≈2.58)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.88f, Color(0.56f, 0.58f, 0.60f), 5.0f, 0.1f);
			RBox(b, c2x2, rot, 0.0f, 0.24f, 0.0f, 1.76f, 0.36f, 1.56f, white_c, 5.0f, 0.14f);
			RBox(b, c2x2, rot, 0.0f, 1.44f, 0.0f, 1.56f, 2.04f, 0.82f, Color(0.18f, 0.26f, 0.36f), 6.0f, 0.24f);
			for (int k = 0; k <= 8; k++) {
				RBox(b, c2x2, rot, 0.0f, 0.46f + k * 0.24f, 0.0f, 1.64f, 0.055f, 0.88f, white_c, 5.0f, 0.14f);
			}
			RBox(b, c2x2, rot, 0.0f, 2.52f, 0.0f, 1.18f, 0.14f, 0.64f, Color(0.96f, 0.86f, 0.56f), 6.0f, 0.88f);
			return true;
		}
		case Godot3DLandmarkKind::SiloDam: { // 3x1 MVRDV multicolored Mondrian-stacked waterfront residential pier
			RBox(b, c3x1, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 0.94f, Color(0.46f, 0.48f, 0.52f), 5.0f, 0.1f);
			static const Color kSilo[6] = {
				Color(0.76f, 0.22f, 0.16f), Color(0.16f, 0.38f, 0.68f), Color(0.86f, 0.66f, 0.18f),
				Color(0.20f, 0.22f, 0.26f), Color(0.88f, 0.86f, 0.80f), Color(0.24f, 0.54f, 0.50f),
			};
			for (int row = 0; row < 3; row++) {
				for (int col = 0; col < 5; col++) {
					float bx = -1.12f + col * 0.56f;
					float by = 0.24f + row * 0.36f;
					RBox(b, c3x1, rot, bx, by, 0.0f, 0.54f, 0.34f, 0.84f, kSilo[(row * 5 + col) % 6], 5.0f, 0.32f);
					RBox(b, c3x1, rot, bx, by, 0.428f, 0.38f, 0.18f, 0.018f, glass_blue, 6.0f, 0.24f);
				}
			}
			return true;
		}
		case Godot3DLandmarkKind::ArtisAquarium: { // 3x2 1882 classical Aquarium + iconic white/blue geodesic Planetarium dome
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.56f, 0.58f, 0.54f), 7.0f, 0.0f);
			// Classical 1882 pale-sandstone & brick Aquarium colonnade wing
			RBox(b, c3x2, rot, -0.56f, 0.37f, -0.06f, 1.62f, 0.62f, 1.48f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, -0.56f, 0.68f, -0.06f, 1.66f, 1.52f, 0.22f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// Iconic Artis Planetarium geodesic dome + lush botanical garden entrance
			b.add_prism_cone(RPos(c3x2, rot, 0.78f, 0.06f, -0.06f), 0.56f, 0.56f, 0.34f, 16, white_c, 5.0f, 0.16f);
			b.add_sphere_tank(RPos(c3x2, rot, 0.78f, 0.40f, -0.06f), 0.54f, 0.50f, 0.54f, 12, Color(0.32f, 0.56f, 0.78f), 6.0f, 0.26f);
			b.add_foliage_cluster(RPos(c3x2, rot, 0.78f, 0.20f, 0.68f), 0.22f, 0.16f, 0.20f, 6, leaf_c, 3.0f);
			return true;
		}
		case Godot3DLandmarkKind::NieuweKerkDam: { // Monumental 3x2 Late-Gothic brick basilica directly on Dam Square
			// Full weathered sandstone church terrace plinth (local X=3 E-W, local Z=2 N-S, +Z = grand south transept portal onto Dam Square)
			RBox(b, c3x2, rot, 0.0f, 0.03f, 0.0f, 2.92f, 0.06f, 1.92f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Dark red-brown late-Gothic brick basilica nave + broad lower side aisles
			RBox(b, c3x2, rot, 0.0f, 0.42f, 0.0f, 2.66f, 0.72f, 1.02f, brick_dark, 0.0f, 0.42f);
			RBox(b, c3x2, rot, 0.0f, 0.27f, 0.0f, 2.56f, 0.42f, 1.38f, brick_red, 0.0f, 0.42f);
			// Prominent crossing transept opening directly onto Dam Square (+Z)
			RBox(b, c3x2, rot, 0.0f, 0.44f, 0.0f, 0.84f, 0.76f, 1.78f, brick_dark, 0.0f, 0.42f);
			// Exterior Gothic sandstone buttresses & stone pinnacles along nave flanks
			for (float bx : {-1.18f, -0.78f, 0.78f, 1.18f}) {
				for (float sgn : {-1.0f, 1.0f}) {
					RBox(b, c3x2, rot, bx, 0.36f, sgn * 0.68f, 0.12f, 0.60f, 0.14f, sandstone, 7.0f, 0.0f);
					b.add_prism_cone(RPos(c3x2, rot, bx, 0.66f, sgn * 0.68f), 0.065f, 0.012f, 0.18f, 4, pale_stone, 7.0f, 0.0f, kPi * 0.25f);
				}
			}
			// Grand recessed south transept Gothic portal & tall stained-glass lancet/rose window facing Dam Square
			RBox(b, c3x2, rot, 0.0f, 0.19f, 0.895f, 0.32f, 0.28f, 0.04f, sandstone, 7.0f, 0.0f);
			RBox(b, c3x2, rot, 0.0f, 0.17f, 0.912f, 0.20f, 0.22f, 0.02f, Color(0.11f, 0.12f, 0.16f), 6.0f, 0.16f);
			RBox(b, c3x2, rot, 0.0f, 0.56f, 0.898f, 0.36f, 0.34f, 0.028f, Color(0.22f, 0.32f, 0.48f), 6.0f, 0.26f);
			// Steep dark-slate cruciform roofs + sandstone-trimmed south transept gable
			RRoof(b, c3x2, rot, 0.0f, 0.78f, 0.0f, 2.72f, 1.08f, 0.34f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			RRoof(b, c3x2, rot, 0.0f, 0.82f, 0.0f, 0.90f, 1.84f, 0.34f, false, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// Soaring tiered verdigris green-copper Gothic crossing flèche spire (y ≈ 2.05)
			b.add_prism_cone(RPos(c3x2, rot, 0.0f, 1.08f, 0.0f), 0.16f, 0.13f, 0.28f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c3x2, rot, 0.0f, 1.36f, 0.0f), 0.14f, 0.015f, 0.62f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c3x2, rot, 0.0f, 1.98f, 0.0f), 0.022f, 0.008f, 0.12f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::OlympicStadium: { // 2x2 Amsterdam School red-brick oval bowl + Marathon Tower w/ flame (h=1.65)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.06f, 0), 0.88f, 0.92f, 0.34f, 16, brick_red, 0.0f, 0.42f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.40f, 0), 0.94f, 0.66f, 0.08f, 16, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.42f, 0), 0.56f, 0.56f, 0.08f, 16, Color(0.18f, 0.48f, 0.22f), 3.0f, 0.0f);
			// Slender red-brick Marathon Tower + glowing Olympic flame cauldron
			RBox(b, c2x2, rot, -0.78f, 0.78f, 0.72f, 0.20f, 1.44f, 0.20f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, -0.78f, 1.52f, 0.72f, 0.28f, 0.08f, 0.28f, pale_stone, 7.0f, 0.0f);
			b.add_sphere_tank(RPos(c2x2, rot, -0.78f, 1.62f, 0.72f), 0.065f, 0.085f, 0.065f, 8, Color(1.0f, 0.56f, 0.14f), 6.0f, 0.95f);
			return true;
		}
		case Godot3DLandmarkKind::ZiggoDome: { // 2x2 Jet-black beveled cube arena w/ glowing cyan horizontal LED bands
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.32f, 0.34f, 0.38f), 5.0f, 0.1f);
			RBox(b, c2x2, rot, 0.0f, 0.44f, 0.0f, 1.80f, 0.76f, 1.80f, Color(0.08f, 0.09f, 0.12f), 5.0f, 0.30f);
			for (float ly : {0.22f, 0.42f, 0.62f}) {
				RBox(b, c2x2, rot, 0.0f, ly, 0.0f, 1.83f, 0.045f, 1.83f, Color(0.18f, 0.78f, 1.0f), 6.0f, 0.94f);
			}
			RBox(b, c2x2, rot, 0.0f, 0.84f, 0.0f, 1.56f, 0.05f, 1.56f, Color(0.18f, 0.20f, 0.24f), 5.0f, 0.80f);
			return true;
		}
		case Godot3DLandmarkKind::Muziekgebouw: { // 2x1 Glazed waterfront concert hall under cantilevered dark-metal roof
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 0.94f, Color(0.46f, 0.48f, 0.52f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, 0.0f, 0.34f, 0.0f, 1.48f, 0.56f, 0.68f, glass_blue, 6.0f, 0.28f);
			RBox(b, c2x1, rot, 0.0f, 0.66f, 0.06f, 1.90f, 0.10f, 0.90f, Color(0.20f, 0.22f, 0.26f), 5.0f, 0.82f);
			RBox(b, c2x1, rot, -0.34f, 0.38f, -0.06f, 0.68f, 0.64f, 0.54f, Color(0.32f, 0.34f, 0.38f), 5.0f, 0.20f);
			return true;
		}
		case Godot3DLandmarkKind::GroteKerkHaarlem: { // 2x2 Gothic cruciform cathedral w/ soaring dark crossing spire
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.62f, 0.60f, 0.56f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.42f, 0.0f, 1.72f, 0.72f, 0.62f, pale_stone, 7.0f, 0.0f); // Nave
			RBox(b, c2x2, rot, 0.0f, 0.42f, 0.0f, 0.58f, 0.72f, 1.48f, pale_stone, 7.0f, 0.0f); // Transept
			RRoof(b, c2x2, rot, 0.0f, 0.78f, 0.0f, 1.76f, 0.66f, 0.32f, true, slate, 2.0f, 0.45f);
			RRoof(b, c2x2, rot, 0.0f, 0.78f, 0.0f, 0.62f, 1.52f, 0.32f, false, slate, 2.0f, 0.45f);
			b.add_prism_cone(c2x2 + Vector3(0, 0.96f, 0), 0.22f, 0.16f, 0.52f, 8, Color(0.28f, 0.30f, 0.34f), 5.0f, 0.80f);
			b.add_prism_cone(c2x2 + Vector3(0, 1.48f, 0), 0.18f, 0.015f, 0.58f, 8, slate, 2.0f, 0.45f);
			return true;
		}
		case Godot3DLandmarkKind::ZaanseWindmill: { // 1x1 Classic green-timber Dutch smock windmill + deck + 4 lattice sails!
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.86f, 0.06f, 0.86f, Color(0.46f, 0.54f, 0.38f), 7.0f, 0.0f);
			// Brick base + octagonal green timber smock tower + wooden stelling gallery
			b.add_prism_cone(c1x1 + Vector3(0, 0.06f, 0), 0.30f, 0.26f, 0.24f, 8, brick_red, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.30f, 0), 0.38f, 0.38f, 0.03f, 8, Color(0.48f, 0.34f, 0.20f), 4.0f, 0.72f); // Stelling deck
			b.add_prism_cone(c1x1 + Vector3(0, 0.33f, 0), 0.25f, 0.15f, 0.52f, 8, zaan_green, 4.0f, 0.72f);
			// Thatched cap dome
			b.add_prism_cone(c1x1 + Vector3(0, 0.85f, 0), 0.18f, 0.08f, 0.16f, 8, Color(0.36f, 0.30f, 0.22f), 2.0f, 0.65f);
			// Angled 4-blade Dutch windmill sails facing +Z
			Vector3 hub = RPos(c1x1, rot, 0.0f, 0.88f, 0.21f);
			RBox(b, c1x1, rot, 0.0f, 0.88f, 0.16f, 0.06f, 0.06f, 0.14f, iron_c, 5.0f, 0.85f);
			const float ang0 = 0.55f;
			for (int si = 0; si < 4; si++) {
				float a = ang0 + si * (kPi * 0.5f);
				Vector3 dir_local(std::cos(a), std::sin(a), 0.0f);
				Vector3 tip = hub + RotVecY(dir_local.x * 0.52f, dir_local.y * 0.52f, 0.0f, rot);
				AddClosedBeam(b, hub, tip, 0.024f, 0.020f, Color(0.30f, 0.20f, 0.14f), 4.0f, 0.72f);
				// Sailcloth lattice vane
				Vector3 perp_l(-dir_local.y * 0.075f, dir_local.x * 0.075f, 0.01f);
				Vector3 s0 = hub + RotVecY(dir_local.x * 0.12f, dir_local.y * 0.12f, 0.01f, rot);
				Vector3 s1 = hub + RotVecY(dir_local.x * 0.50f, dir_local.y * 0.50f, 0.01f, rot);
				Vector3 s_off = RotVecY(perp_l.x, perp_l.y, perp_l.z, rot);
				b.add_quad_facing(s0, s1, s1 + s_off, s0 + s_off, RotVecY(0, 0, 1, rot), white_c, Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), 4.0f, 0.65f);
				b.add_quad_facing(s0 + s_off, s1 + s_off, s1, s0, RotVecY(0, 0, -1, rot), ShadeCol(white_c, 0.86f), Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), 4.0f, 0.65f);
			}
			return true;
		}
		case Godot3DLandmarkKind::GebouwDeUtrecht: { // 2x2 Damrak 28-30: Staal & Kropholler 1905 Jugendstil cream-sandstone & emerald-brick landmark!
			const Color emerald_glaze(0.10f, 0.34f, 0.25f);
			const Color terra_roof(0.60f, 0.24f, 0.16f);
			const Color shop_glow(1.0f, 0.88f, 0.56f);
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.58f, 0.55f, 0.50f), 7.0f, 0.0f);
			// Warm cream sandstone Art Nouveau massing + dark emerald-green glazed masonry spandrels
			RBox(b, c2x2, rot, 0.0f, 0.68f, 0.0f, 1.82f, 1.24f, 1.82f, pale_stone, 7.0f, 0.0f);
			// Wrap illuminated arched ground-floor shopfront arcade & emerald belt course around all 4 street sides!
			for (int f = 0; f < 4; f++) {
				RBox(b, c2x2, f, 0.0f, 0.19f, 0.918f, 1.56f, 0.24f, 0.022f, shop_glow, 6.0f, 0.80f);
				RBox(b, c2x2, f, 0.0f, 0.31f, 0.924f, 1.86f, 0.06f, 0.045f, emerald_glaze, 6.0f, 0.34f);
				// Rhythmic vertical sandstone bay ribs & emerald spandrel bands across every facade
				for (int i = -2; i <= 2; i++) {
					float rx = static_cast<float>(i) * 0.36f;
					RBox(b, c2x2, f, rx, 0.78f, 0.918f, 0.11f, 0.92f, 0.055f, sandstone, 7.0f, 0.0f);
					if (i < 2) {
						for (int fy = 0; fy < 3; fy++) {
							float wy = 0.48f + fy * 0.26f;
							RBox(b, c2x2, f, rx + 0.18f, wy, 0.916f, 0.22f, 0.18f, 0.022f, glass_blue, 6.0f, 0.26f);
							RBox(b, c2x2, f, rx + 0.18f, wy - 0.105f, 0.920f, 0.23f, 0.042f, 0.024f, emerald_glaze, 6.0f, 0.36f);
						}
					}
				}
			}
			// Steep terracotta-tiled Art Nouveau mansard roof + sculpted gables on both East and South street faces
			RRoof(b, c2x2, rot, 0.0f, 1.30f, 0.0f, 1.86f, 1.86f, 0.34f, true, terra_roof, 2.0f, 0.36f, &sandstone, 7.0f, 0.0f);
			AddDutchGable(b, c2x2, rot, -0.36f, 1.30f, 0.91f, 0.62f, 0.28f, 0, pale_stone, emerald_glaze, terra_roof, false);
			AddDutchGable(b, c2x2, 0, 0.36f, 1.30f, 0.91f, 0.62f, 0.28f, 0, pale_stone, emerald_glaze, terra_roof, false);
			// Signature tall Jugendstil verdigris-copper corner spire turret (y ≈ 2.40!)
			RBox(b, c2x2, rot, 0.74f, 0.88f, 0.74f, 0.40f, 1.64f, 0.40f, sandstone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x2, rot, 0.74f, 1.70f, 0.74f), 0.26f, 0.18f, 0.24f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x2, rot, 0.74f, 1.94f, 0.74f), 0.20f, 0.016f, 0.46f, 8, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x2, rot, 0.74f, 2.40f, 0.74f), 0.022f, 0.008f, 0.12f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::DamrakBeurspassageCA: { // 2x3 Damrak 70 C&A / Beurspassage (world-aligned, detailed +X East & +Z/-Z side facades!)
			const Color bronze_dark(0.28f, 0.24f, 0.18f);
			const Color shop_glow(1.0f, 0.88f, 0.56f);
			// Full stone plinth (1.94 E-W x 2.94 N-S)
			RBox(b, c2x3, 0, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 2.94f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Monumental cream-limestone early-20th-c department store block
			RBox(b, c2x3, 0, 0.0f, 0.65f, 0.0f, 1.84f, 1.18f, 2.84f, travertine, 7.0f, 0.0f);
			// Double-height illuminated golden display arcade on +X (Damrak / Beurspassage) & +Z/-Z side streets
			RBox(b, c2x3, 0, 0.928f, 0.22f, 0.0f, 0.024f, 0.30f, 2.58f, shop_glow, 6.0f, 0.82f);
			RBox(b, c2x3, 0, 0.938f, 0.38f, 0.0f, 0.065f, 0.055f, 2.88f, bronze_dark, 5.0f, 0.68f);
			for (float sz : {-1.428f, 1.428f}) {
				RBox(b, c2x3, 0, 0.0f, 0.22f, sz, 1.62f, 0.30f, 0.024f, shop_glow, 6.0f, 0.82f);
				RBox(b, c2x3, 0, 0.0f, 0.38f, sz, 1.88f, 0.055f, 0.065f, bronze_dark, 5.0f, 0.68f);
				for (int ix = -2; ix <= 2; ix++) {
					float px = static_cast<float>(ix) * 0.40f;
					RBox(b, c2x3, 0, px, 0.80f, sz, 0.10f, 0.82f, 0.052f, sandstone, 7.0f, 0.0f);
					if (ix < 2) {
						for (int fy = 0; fy < 3; fy++) {
							RBox(b, c2x3, 0, px + 0.20f, 0.56f + fy * 0.24f, sz, 0.26f, 0.16f, 0.022f, glass_blue, 6.0f, 0.26f);
						}
					}
				}
			}
			// Grand central arched Beurspassage shopping portal
			RBox(b, c2x3, 0, 0.946f, 0.32f, 0.0f, 0.08f, 0.50f, 0.68f, sandstone, 7.0f, 0.0f);
			RBox(b, c2x3, 0, 0.958f, 0.28f, 0.0f, 0.06f, 0.40f, 0.48f, Color(1.0f, 0.84f, 0.42f), 6.0f, 0.90f);
			// 7 monumental full-height limestone pilasters & dark bronze window bays across 5 floors
			for (int i = -3; i <= 3; i++) {
				float pz = static_cast<float>(i) * 0.42f;
				RBox(b, c2x3, 0, 0.934f, 0.80f, pz, 0.052f, 0.82f, 0.11f, sandstone, 7.0f, 0.0f);
				if (i < 3) {
					for (int fy = 0; fy < 3; fy++) {
						float wy = 0.56f + fy * 0.24f;
						RBox(b, c2x3, 0, 0.926f, wy, pz + 0.21f, 0.022f, 0.16f, 0.28f, glass_blue, 6.0f, 0.26f);
					}
				}
			}
			// Deep bronze horizontal cornice + steep slate mansard roof + 5 East dormers + glazed skylight crown
			RBox(b, c2x3, 0, 0.0f, 1.24f, 0.0f, 1.90f, 0.06f, 2.90f, bronze_dark, 5.0f, 0.66f);
			RRoof(b, c2x3, 0, 0.0f, 1.27f, 0.0f, 1.84f, 2.84f, 0.34f, false, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			for (int di = -2; di <= 2; di++) {
				RBox(b, c2x3, 0, 0.72f, 1.40f, static_cast<float>(di) * 0.52f, 0.18f, 0.18f, 0.20f, sandstone, 7.0f, 0.0f);
				RBox(b, c2x3, 0, 0.815f, 1.40f, static_cast<float>(di) * 0.52f, 0.10f, 0.12f, 0.02f, glass_blue, 6.0f, 0.24f);
			}
			RBox(b, c2x3, 0, 0.0f, 1.56f, 0.0f, 0.68f, 0.12f, 1.68f, Color(0.50f, 0.76f, 0.90f), 6.0f, 0.34f);
			return true;
		}
		case Godot3DLandmarkKind::DamrakGrandArcade: { // 2x2 Damrak 74-80 Beaux-Arts commercial palace + copper dome overlooking Beursplein!
			const Color shop_glow(1.0f, 0.88f, 0.56f);
			const Color awning_red(0.80f, 0.18f, 0.16f);
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.60f, 0.58f, 0.54f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.59f, 0.0f, 1.80f, 1.06f, 1.80f, brick_red, 0.0f, 0.42f);
			// Cream sandstone ground-floor arcade & horizontal banding on all 4 facades
			RBox(b, c2x2, rot, 0.0f, 0.20f, 0.0f, 1.84f, 0.28f, 1.84f, pale_stone, 7.0f, 0.0f);
			for (int f = 0; f < 4; f++) {
				RBox(b, c2x2, f, 0.0f, 0.19f, 0.928f, 1.56f, 0.20f, 0.020f, shop_glow, 6.0f, 0.80f);
				RRoof(b, c2x2, f, 0.0f, 0.30f, 0.99f, 1.72f, 0.16f, 0.055f, true, awning_red, 4.0f, 0.65f, &white_c, 4.0f, 0.65f);
				// Wrought-iron balconies & crisp sandstone window frames
				RBox(b, c2x2, f, 0.0f, 0.42f, 0.945f, 1.66f, 0.03f, 0.09f, pale_stone, 7.0f, 0.0f);
				RBox(b, c2x2, f, 0.0f, 0.46f, 0.985f, 1.66f, 0.055f, 0.016f, iron_c, 5.0f, 0.82f);
				for (int ix = -2; ix <= 2; ix++) {
					for (int iy = 0; iy < 3; iy++) {
						RBox(b, c2x2, f, ix * 0.34f, 0.56f + iy * 0.21f, 0.908f, 0.19f, 0.14f, 0.020f, glass_blue, 6.0f, 0.24f);
					}
				}
			}
			// Steep slate mansard roof + central pediment + gilded copper corner cupola dome (y ≈ 1.82!)
			RRoof(b, c2x2, rot, 0.0f, 1.12f, 0.0f, 1.84f, 1.84f, 0.30f, true, slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 1.14f, 0.84f, 0.82f, 0.22f, 0.24f, false, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x2, rot, -0.72f, 1.12f, 0.72f), 0.26f, 0.22f, 0.28f, 12, pale_stone, 7.0f, 0.0f);
			b.add_sphere_tank(RPos(c2x2, rot, -0.72f, 1.40f, 0.72f), 0.24f, 0.26f, 0.24f, 12, copper_green, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c2x2, rot, -0.72f, 1.66f, 0.72f), 0.024f, 0.008f, 0.14f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::DamrakNorthHotelBlock: { // 2x2 Damrak 18-26: Neo-Renaissance red-brick hotel & cafe block facing the Damrak piers!
			const Color shop_glow(1.0f, 0.88f, 0.56f);
			const Color awning_green(0.14f, 0.38f, 0.24f);
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.60f, 0.0f, 1.82f, 1.08f, 1.82f, brick_red, 0.0f, 0.42f);
			// Crisp white sandstone horizontal banding (speklagen)
			for (float sy : {0.32f, 0.56f, 0.80f, 1.08f}) {
				RBox(b, c2x2, rot, 0.0f, sy, 0.0f, 1.86f, 0.042f, 1.86f, pale_stone, 7.0f, 0.0f);
			}
			// Wrap illuminated cafe storefronts, striped bottle-green awnings & bay windows around all street faces
			for (int f = 0; f < 4; f++) {
				RBox(b, c2x2, f, 0.0f, 0.19f, 0.918f, 1.62f, 0.22f, 0.022f, shop_glow, 6.0f, 0.80f);
				RRoof(b, c2x2, f, 0.0f, 0.30f, 0.985f, 1.72f, 0.15f, 0.052f, true, awning_green, 4.0f, 0.65f, &white_c, 4.0f, 0.65f);
				for (float bx : {-0.48f, 0.48f}) {
					RBox(b, c2x2, f, bx, 0.66f, 0.955f, 0.36f, 0.46f, 0.09f, pale_stone, 7.0f, 0.0f);
					RBox(b, c2x2, f, bx, 0.67f, 1.005f, 0.24f, 0.32f, 0.014f, glass_blue, 6.0f, 0.24f);
				}
			}
			// Twin Neo-Renaissance stepped gables on East (+X) facing the Damrak canal piers
			for (float bx : {-0.48f, 0.48f}) {
				AddDutchGable(b, c2x2, rot, bx, 1.14f, 0.91f, 0.68f, 0.32f, 0, brick_red, pale_stone, slate, true);
			}
			RRoof(b, c2x2, rot, 0.0f, 1.14f, 0.0f, 1.86f, 1.86f, 0.28f, true, slate, 2.0f, 0.45f, &brick_red, 0.0f, 0.42f);
			// Slender copper corner clock turret facing the Damrak canal
			RBox(b, c2x2, rot, 0.78f, 0.92f, 0.78f, 0.30f, 0.44f, 0.30f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.78f, 1.24f, 0.935f, 0.14f, 0.14f, 0.02f, gold, 5.0f, 0.85f);
			b.add_prism_cone(RPos(c2x2, rot, 0.78f, 1.14f, 0.78f), 0.19f, 0.018f, 0.56f, 8, copper_green, 5.0f, 0.55f);
			return true;
		}
		default:
			if (td.landmark_id >= 106 && td.landmark_id <= 205) {
				return TryAddExtendedAmsterdam100(b, td, tile_center, rot);
			}
			if (td.landmark_id >= 210 && td.landmark_id <= 225) {
				return TryAddOverhoeksLandmark(b, td, tile_center, rot);
			}
			break;
	}
	return false;
}

// =============================================================================
// 16 Dedicated Real-World Amsterdam Squares (Pleinen)
// =============================================================================

inline uint8_t DecodeSquareId(const Godot3DTileData &td)
{
	if (td.landmark_id >= 33 && td.landmark_id <= 48) return static_cast<uint8_t>(td.landmark_id - 32);
	if (td.landmark_id == 67) return static_cast<uint8_t>(Godot3DSquareKind::Rokin);
	if (td.landmark_id == 68) return static_cast<uint8_t>(Godot3DSquareKind::Damrak);
	if (td.landmark_id == 69) return static_cast<uint8_t>(Godot3DSquareKind::Oudekerksplein);
	if (td.landmark_id == 77) return static_cast<uint8_t>(Godot3DSquareKind::Muntplein);
	if (td.landmark_id >= 100 && td.landmark_id <= 105) return static_cast<uint8_t>(td.landmark_id - 79);
	return 0;
}

inline bool GetSquareGroundStyle(const Godot3DTileData &td, Color &surf_col, float &t_mat, float &t_det)
{
	const uint8_t sq_id = DecodeSquareId(td);
	if (sq_id == 0) return false;
	const uint8_t role = td.arch_facing & 0x0FU;

	// Manicured museum / square garden lawns
	if ((role & 0x04U) != 0) {
		t_mat = 0.0f;
		t_det = 0.0f;
		surf_col = (sq_id == static_cast<uint8_t>(Godot3DSquareKind::Museumplein))
			? Color(0.24f, 0.50f, 0.20f, 1.0f)
			: Color(0.22f, 0.46f, 0.18f, 1.0f);
		return true;
	}
	// Museumplein shallow reflection pond coping base
	if ((role & 0x08U) != 0) {
		t_mat = 10.0f;
		t_det = 0.88f;
		surf_col = Color(0.72f, 0.72f, 0.70f, 1.0f);
		return true;
	}

	t_mat = 10.0f;
	switch (static_cast<Godot3DSquareKind>(sq_id)) {
		case Godot3DSquareKind::DamSquare:
			t_det = 0.12f; surf_col = Color(0.58f, 0.56f, 0.54f, 1.0f); return true; // Royal Belgian bluestone & mosaic
		case Godot3DSquareKind::Beursplein:
			t_det = 0.12f; surf_col = Color(0.52f, 0.51f, 0.52f, 1.0f); return true;
		case Godot3DSquareKind::Spui:
			t_det = 0.12f; surf_col = Color(0.57f, 0.54f, 0.50f, 1.0f); return true;
		case Godot3DSquareKind::Rokin:
			t_det = 0.12f; surf_col = Color(0.60f, 0.57f, 0.54f, 1.0f); return true; // Rode Loper Belgian bluestone mosaic
		case Godot3DSquareKind::Damrak:
			t_det = 0.12f; surf_col = Color(0.59f, 0.56f, 0.53f, 1.0f); return true; // Rode Loper Belgian bluestone mosaic
		case Godot3DSquareKind::Muntplein:
			t_det = 0.12f; surf_col = Color(0.58f, 0.55f, 0.52f, 1.0f); return true; // Rode Loper Belgian bluestone mosaic at De Munt
		case Godot3DSquareKind::Vondelpark:
		case Godot3DSquareKind::Oosterpark:
		case Godot3DSquareKind::Westerpark:
			t_det = 0.88f; surf_col = Color(0.66f, 0.63f, 0.56f, 1.0f); return true; // Pale park promenade paths
		case Godot3DSquareKind::AlbertCuypmarkt:
			t_det = 0.62f; surf_col = Color(0.58f, 0.34f, 0.26f, 1.0f); return true; // Warm De Pijp market klinkers
		case Godot3DSquareKind::Begijnhof:
			t_det = 0.36f; surf_col = Color(0.52f, 0.48f, 0.44f, 1.0f); return true; // Quiet historic courtyard cobbles
		case Godot3DSquareKind::NdsmWerf:
			t_det = 0.88f; surf_col = Color(0.50f, 0.52f, 0.55f, 1.0f); return true; // Raw industrial shipyard concrete pier

		case Godot3DSquareKind::Nieuwmarkt:
			t_det = 0.36f; surf_col = Color(0.49f, 0.46f, 0.44f, 1.0f); return true; // Historic kinderkopjes cobbles
		case Godot3DSquareKind::Waterlooplein:
			t_det = 0.36f; surf_col = Color(0.54f, 0.50f, 0.45f, 1.0f); return true;
		case Godot3DSquareKind::Noordermarkt:
			t_det = 0.36f; surf_col = Color(0.52f, 0.48f, 0.43f, 1.0f); return true;
		case Godot3DSquareKind::GroteMarktHaarlem:
			t_det = 0.36f; surf_col = Color(0.56f, 0.51f, 0.46f, 1.0f); return true;
		case Godot3DSquareKind::Oudekerksplein:
			t_det = 0.36f; surf_col = Color(0.50f, 0.47f, 0.44f, 1.0f); return true; // Historic kinderkopjes cobbles around Oude Kerk

		case Godot3DSquareKind::Rembrandtplein:
			t_det = 0.62f; surf_col = Color(0.62f, 0.36f, 0.27f, 1.0f); return true; // Warm terracotta plein klinkers
		case Godot3DSquareKind::Leidseplein:
			t_det = 0.62f; surf_col = Color(0.58f, 0.35f, 0.28f, 1.0f); return true;
		case Godot3DSquareKind::MarieHeinekenplein:
			t_det = 0.62f; surf_col = Color(0.64f, 0.42f, 0.30f, 1.0f); return true;
		case Godot3DSquareKind::Mercatorplein:
			t_det = 0.62f; surf_col = Color(0.56f, 0.33f, 0.26f, 1.0f); return true;

		case Godot3DSquareKind::Museumplein:
			t_det = 0.88f; surf_col = Color(0.68f, 0.66f, 0.62f, 1.0f); return true; // Pale granite promenade
		case Godot3DSquareKind::Stationsplein:
			t_det = 0.88f; surf_col = Color(0.56f, 0.57f, 0.59f, 1.0f); return true;
		case Godot3DSquareKind::Frederiksplein:
			t_det = 0.88f; surf_col = Color(0.63f, 0.61f, 0.58f, 1.0f); return true;
		case Godot3DSquareKind::ArenaBoulevard:
			t_det = 0.88f; surf_col = Color(0.62f, 0.64f, 0.67f, 1.0f); return true;
		case Godot3DSquareKind::GustavMahlerplein:
			t_det = 0.88f; surf_col = Color(0.48f, 0.50f, 0.54f, 1.0f); return true;
		default:
			return false;
	}
}

inline void AddSquareLantern(MeshData &b, const Vector3 &p, bool modern = false)
{
	const Color pole_c = modern ? Color(0.28f, 0.31f, 0.35f) : Color(0.11f, 0.20f, 0.14f);
	const Color lamp_c(1.0f, 0.92f, 0.68f);
	b.add_box(p + Vector3(0.0f, 0.17f, 0.0f), Vector3(0.024f, 0.34f, 0.024f), pole_c, 5.0f, 0.82f);
	if (modern) {
		b.add_box(p + Vector3(0.0f, 0.35f, 0.0f), Vector3(0.14f, 0.022f, 0.045f), pole_c, 5.0f, 0.82f);
		b.add_box(p + Vector3(-0.045f, 0.335f, 0.0f), Vector3(0.036f, 0.016f, 0.036f), lamp_c, 6.0f, 0.92f);
		b.add_box(p + Vector3( 0.045f, 0.335f, 0.0f), Vector3(0.036f, 0.016f, 0.036f), lamp_c, 6.0f, 0.92f);
	} else {
		b.add_prism_cone(p + Vector3(0.0f, 0.33f, 0.0f), 0.044f, 0.044f, 0.056f, 8, lamp_c, 6.0f, 0.92f);
		b.add_prism_cone(p + Vector3(0.0f, 0.386f, 0.0f), 0.050f, 0.010f, 0.032f, 8, pole_c, 5.0f, 0.82f);
	}
}

inline void AddSquareBench(MeshData &b, const Vector3 &p, bool along_x)
{
	const Color wood_c(0.46f, 0.29f, 0.16f);
	const Color iron_c(0.16f, 0.18f, 0.20f);
	float sx = along_x ? 0.24f : 0.075f;
	float sz = along_x ? 0.075f : 0.24f;
	b.add_box(p + Vector3(0.0f, 0.045f, 0.0f), Vector3(sx, 0.022f, sz), wood_c, 4.0f, 0.72f);
	float bsx = along_x ? 0.24f : 0.020f;
	float bsz = along_x ? 0.020f : 0.24f;
	b.add_box(p + Vector3(along_x ? 0.0f : -0.030f, 0.088f, along_x ? -0.030f : 0.0f), Vector3(bsx, 0.052f, bsz), wood_c, 4.0f, 0.72f);
	for (float s : {-0.085f, 0.085f}) {
		Vector3 leg = along_x ? Vector3(s, 0.024f, 0.0f) : Vector3(0.0f, 0.024f, s);
		b.add_box(p + leg, Vector3(0.022f, 0.048f, 0.068f), iron_c, 5.0f, 0.82f);
	}
}

inline void AddSquareTreePlanter(MeshData &b, const Vector3 &p, bool modern = false, bool small = false)
{
	const Color rim_c = modern ? Color(0.32f, 0.34f, 0.38f) : Color(0.56f, 0.54f, 0.50f);
	const Color leaf_c = small ? Color(0.24f, 0.49f, 0.20f) : Color(0.20f, 0.43f, 0.17f);
	float ps = small ? 0.24f : 0.30f;
	b.add_box(p + Vector3(0.0f, 0.038f, 0.0f), Vector3(ps, 0.076f, ps), rim_c, 7.0f, 0.0f);
	b.add_box(p + Vector3(0.0f, 0.072f, 0.0f), Vector3(ps - 0.05f, 0.016f, ps - 0.05f), Color(0.28f, 0.20f, 0.12f), 0.0f, 0.5f);
	b.add_box(p + Vector3(0.0f, small ? 0.18f : 0.22f, 0.0f), Vector3(0.036f, small ? 0.22f : 0.30f, 0.036f), Color(0.34f, 0.23f, 0.14f), 4.0f, 0.72f);
	b.add_foliage_cluster(p + Vector3(0.0f, small ? 0.31f : 0.39f, 0.0f), small ? 0.14f : 0.19f, small ? 0.13f : 0.18f, small ? 0.14f : 0.19f, 7, leaf_c, 3.0f, 0.0f);
}

inline void AddMarketStall(MeshData &b, const Vector3 &p, const Color &awning_c, bool along_x)
{
	const Color wood_c(0.46f, 0.30f, 0.17f);
	const Color white_c(0.95f, 0.93f, 0.89f);
	float sx = along_x ? 0.34f : 0.20f;
	float sz = along_x ? 0.20f : 0.34f;
	b.add_box(p + Vector3(0.0f, 0.068f, 0.0f), Vector3(sx, 0.092f, sz), wood_c, 4.0f, 0.72f);
	for (float u : {-0.42f, 0.42f}) {
		for (float v : {-0.38f, 0.38f}) {
			b.add_box(p + Vector3(sx * u, 0.155f, sz * v), Vector3(0.020f, 0.22f, 0.020f), wood_c, 4.0f, 0.72f);
		}
	}
	b.add_pitched_roof(p + Vector3(0.0f, 0.25f, 0.0f), sx + 0.06f, sz + 0.06f, 0.085f, along_x, awning_c, 4.0f, 0.65f, &white_c, 4.0f, 0.65f);
}

inline void AddCafeUmbrella(MeshData &b, const Vector3 &p, const Color &canopy_c)
{
	const Color pole_c(0.24f, 0.24f, 0.26f);
	const Color table_c(0.92f, 0.90f, 0.86f);
	b.add_box(p + Vector3(0.0f, 0.046f, 0.0f), Vector3(0.09f, 0.018f, 0.09f), table_c, 5.0f, 0.1f);
	b.add_box(p + Vector3(0.0f, 0.11f, 0.0f), Vector3(0.018f, 0.22f, 0.018f), pole_c, 5.0f, 0.82f);
	b.add_prism_cone(p + Vector3(0.0f, 0.21f, 0.0f), 0.14f, 0.018f, 0.072f, 6, canopy_c, 4.0f, 0.65f);
}

inline void AddBollard(MeshData &b, const Vector3 &p)
{
	// Classic dark-red Amsterdammer bollard
	b.add_prism_cone(p, 0.020f, 0.016f, 0.105f, 6, Color(0.28f, 0.11f, 0.10f), 5.0f, 0.82f);
	b.add_prism_cone(p + Vector3(0.0f, 0.105f, 0.0f), 0.020f, 0.008f, 0.016f, 6, Color(0.86f, 0.84f, 0.80f), 5.0f, 0.82f);
}

inline void AddSquareTile(MeshData &b, MeshData &terrain, const Godot3DTileData &td, const Vector3 &origin, int tx, int ty)
{
	const uint8_t sq_id = DecodeSquareId(td);
	if (sq_id == 0) return;
	const uint8_t role = td.arch_facing & 0x0FU;
	const uint32_t h = HashTileCoord(tx, ty, 881u + sq_id * 37u);
	const bool is_perim = (role & 0x01U) != 0;
	const bool is_center = (role & 0x02U) != 0;
	const bool is_lawn = (role & 0x04U) != 0;
	const bool is_pond = (role & 0x08U) != 0;

	const Color stone_light(0.76f, 0.74f, 0.70f);
	const Color stone_dark(0.32f, 0.34f, 0.38f);
	const Color brick_red(0.56f, 0.23f, 0.16f);
	const Color bronze_c(0.26f, 0.30f, 0.24f);
	const Color slate_c(0.20f, 0.22f, 0.26f);
	const Color copper_c(0.26f, 0.56f, 0.44f);
	const Color water_c(0.16f, 0.54f, 0.72f);
	const Color white_c(0.95f, 0.94f, 0.90f);
	const Color glass_c(0.46f, 0.68f, 0.84f);

	// 1. Museumplein shallow reflection pond (Vijver)
	if (is_pond) {
		b.add_box(origin + Vector3(0.0f, 0.018f, 0.0f), Vector3(0.96f, 0.036f, 0.96f), stone_light, 7.0f, 0.0f);
		terrain.add_quad_facing(
			origin + Vector3(-0.43f, 0.040f, -0.43f),
			origin + Vector3( 0.43f, 0.040f, -0.43f),
			origin + Vector3( 0.43f, 0.040f,  0.43f),
			origin + Vector3(-0.43f, 0.040f,  0.43f),
			Vector3(0.0f, 1.0f, 0.0f), water_c,
			Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f), 6.0f, 0.22f);
		return;
	}

	// 2. Square centerpiece monuments & pavilions
	if (is_center) {
		switch (static_cast<Godot3DSquareKind>(sq_id)) {
			case Godot3DSquareKind::DamSquare: {
				// Subtle inlaid granite compass medallion in front of Royal Palace
				b.add_prism_cone(origin + Vector3(0.0f, 0.006f, 0.0f), 0.36f, 0.36f, 0.014f, 12, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.010f, 0.0f), 0.24f, 0.24f, 0.014f, 8, stone_dark, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.014f, 0.0f), 0.10f, 0.10f, 0.014f, 8, Color(0.76f, 0.62f, 0.30f), 5.0f, 0.80f);
				break;
			}
			case Godot3DSquareKind::Museumplein: {
				// Low sculptural red-and-white letters monument ("I amsterdam" homage) on granite plinth
				b.add_box(origin + Vector3(0.0f, 0.022f, 0.0f), Vector3(0.84f, 0.044f, 0.28f), stone_light, 7.0f, 0.0f);
				for (int i = 0; i < 6; i++) {
					float lx = -0.30f + i * 0.12f;
					Color lc = (i < 2) ? Color(0.84f, 0.16f, 0.16f) : white_c;
					b.add_box(origin + Vector3(lx, 0.135f, 0.0f), Vector3(0.080f, 0.18f, 0.068f), lc, 4.0f, 0.65f);
				}
				break;
			}
			case Godot3DSquareKind::Rembrandtplein: {
				// Tiered pedestal + bronze Rembrandt statue + flanking Night Watch silhouettes
				b.add_box(origin + Vector3(0.0f, 0.040f, 0.0f), Vector3(0.42f, 0.080f, 0.42f), stone_light, 7.0f, 0.0f);
				b.add_box(origin + Vector3(0.0f, 0.145f, 0.0f), Vector3(0.20f, 0.16f, 0.20f), stone_dark, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.225f, 0.0f), 0.068f, 0.052f, 0.24f, 8, bronze_c, 5.0f, 0.85f);
				b.add_sphere_tank(origin + Vector3(0.0f, 0.495f, 0.0f), 0.042f, 0.046f, 0.042f, 8, bronze_c, 5.0f, 0.85f);
				for (float fx : {-0.18f, 0.18f}) {
					b.add_prism_cone(origin + Vector3(fx, 0.080f, 0.12f), 0.036f, 0.030f, 0.14f, 6, bronze_c, 5.0f, 0.85f);
				}
				break;
			}
			case Godot3DSquareKind::Leidseplein: {
				// Octagonal iron-and-glass performance kiosk pavilion
				b.add_prism_cone(origin + Vector3(0.0f, 0.025f, 0.0f), 0.34f, 0.32f, 0.05f, 8, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.05f, 0.0f), 0.24f, 0.24f, 0.24f, 8, glass_c, 6.0f, 0.25f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.29f, 0.0f), 0.31f, 0.06f, 0.14f, 8, copper_c, 5.0f, 0.65f);
				break;
			}
			case Godot3DSquareKind::Nieuwmarkt: {
				// Bespoke miniature De Waag (15th-century octagonal red-brick gatehouse w/ 4 corner turrets!)
				b.add_box(origin + Vector3(0.0f, 0.03f, 0.0f), Vector3(0.84f, 0.06f, 0.84f), stone_dark, 7.0f, 0.0f);
				b.add_box(origin + Vector3(0.0f, 0.28f, 0.0f), Vector3(0.54f, 0.44f, 0.42f), brick_red, 0.0f, 0.42f);
				b.add_pitched_roof(origin + Vector3(0.0f, 0.50f, 0.0f), 0.56f, 0.44f, 0.20f, true, slate_c, 2.0f, 0.45f, &brick_red, 0.0f, 0.42f);
				for (float tx_o : {-0.26f, 0.26f}) {
					for (float tz_o : {-0.20f, 0.20f}) {
						b.add_prism_cone(origin + Vector3(tx_o, 0.06f, tz_o), 0.11f, 0.10f, 0.54f, 8, brick_red, 0.0f, 0.42f);
						b.add_prism_cone(origin + Vector3(tx_o, 0.60f, tz_o), 0.125f, 0.015f, 0.28f, 8, slate_c, 2.0f, 0.45f);
					}
				}
				// Central octagonal crossing turret
				b.add_prism_cone(origin + Vector3(0.0f, 0.56f, 0.0f), 0.11f, 0.095f, 0.26f, 8, brick_red, 0.0f, 0.42f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.82f, 0.0f), 0.12f, 0.012f, 0.26f, 8, slate_c, 2.0f, 0.45f);
				break;
			}
			case Godot3DSquareKind::Waterlooplein: {
				AddMarketStall(b, origin + Vector3(-0.18f, 0.0f, -0.14f), Color(0.18f, 0.42f, 0.72f), true);
				AddMarketStall(b, origin + Vector3( 0.18f, 0.0f,  0.14f), Color(0.76f, 0.24f, 0.18f), true);
				break;
			}
			case Godot3DSquareKind::Stationsplein: {
				// Sleek modern glass transit/info canopy framing Centraal Station
				b.add_box(origin + Vector3(0.0f, 0.02f, 0.0f), Vector3(0.76f, 0.04f, 0.44f), stone_light, 7.0f, 0.0f);
				for (float px : {-0.30f, 0.30f}) {
					b.add_box(origin + Vector3(px, 0.18f, 0.0f), Vector3(0.036f, 0.30f, 0.036f), stone_dark, 5.0f, 0.82f);
				}
				b.add_box(origin + Vector3(0.0f, 0.33f, 0.0f), Vector3(0.78f, 0.028f, 0.46f), glass_c, 6.0f, 0.25f);
				AddSquareLantern(b, origin + Vector3(-0.36f, 0.0f, 0.28f), true);
				AddSquareLantern(b, origin + Vector3( 0.36f, 0.0f, 0.28f), true);
				break;
			}
			case Godot3DSquareKind::Beursplein: {
				// Bronze Exchange Bull statue on dark bluestone plinth
				b.add_box(origin + Vector3(0.0f, 0.055f, 0.0f), Vector3(0.38f, 0.11f, 0.28f), stone_dark, 7.0f, 0.0f);
				b.add_box(origin + Vector3(0.0f, 0.165f, 0.0f), Vector3(0.22f, 0.10f, 0.11f), bronze_c, 5.0f, 0.85f);
				b.add_box(origin + Vector3(0.11f, 0.21f, 0.0f), Vector3(0.07f, 0.08f, 0.07f), bronze_c, 5.0f, 0.85f);
				break;
			}
			case Godot3DSquareKind::Spui: {
				// Bronze Het Lieverdje statue on pedestal + book stall beside it
				b.add_box(origin + Vector3(-0.14f, 0.055f, 0.0f), Vector3(0.20f, 0.11f, 0.20f), stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(-0.14f, 0.11f, 0.0f), 0.044f, 0.036f, 0.16f, 8, bronze_c, 5.0f, 0.85f);
				AddMarketStall(b, origin + Vector3(0.20f, 0.0f, 0.0f), Color(0.14f, 0.36f, 0.22f), false);
				break;
			}
			case Godot3DSquareKind::Noordermarkt: {
				AddMarketStall(b, origin + Vector3(-0.16f, 0.0f, 0.0f), Color(0.84f, 0.62f, 0.20f), false);
				AddMarketStall(b, origin + Vector3( 0.18f, 0.0f, 0.0f), Color(0.22f, 0.48f, 0.24f), false);
				break;
			}
			case Godot3DSquareKind::Frederiksplein: {
				// Classic 2-tier limestone fountain with azure basin
				b.add_prism_cone(origin + Vector3(0.0f, 0.035f, 0.0f), 0.34f, 0.32f, 0.07f, 12, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.068f, 0.0f), 0.29f, 0.29f, 0.02f, 12, water_c, 6.0f, 0.22f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.08f, 0.0f), 0.08f, 0.06f, 0.18f, 8, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.24f, 0.0f), 0.16f, 0.14f, 0.04f, 10, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.28f, 0.0f), 0.04f, 0.015f, 0.14f, 8, Color(0.76f, 0.90f, 0.98f), 6.0f, 0.25f);
				break;
			}
			case Godot3DSquareKind::MarieHeinekenplein: {
				// Modern circular water-jet fountain
				b.add_prism_cone(origin + Vector3(0.0f, 0.025f, 0.0f), 0.30f, 0.28f, 0.05f, 12, stone_dark, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.048f, 0.0f), 0.25f, 0.25f, 0.02f, 12, water_c, 6.0f, 0.22f);
				for (float a = 0.0f; a < 6.2f; a += 1.57f) {
					b.add_prism_cone(origin + Vector3(std::cos(a) * 0.12f, 0.06f, std::sin(a) * 0.12f), 0.018f, 0.008f, 0.15f, 6, Color(0.84f, 0.94f, 1.0f), 6.0f, 0.25f);
				}
				break;
			}
			case Godot3DSquareKind::Mercatorplein: {
				// Berlage Amsterdam School octagonal brick & green-copper clock pavilion
				b.add_prism_cone(origin + Vector3(0.0f, 0.03f, 0.0f), 0.34f, 0.32f, 0.06f, 8, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.09f, 0.0f), 0.22f, 0.20f, 0.32f, 8, brick_red, 0.0f, 0.42f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.41f, 0.0f), 0.28f, 0.04f, 0.18f, 8, copper_c, 5.0f, 0.65f);
				b.add_box(origin + Vector3(0.0f, 0.30f, 0.21f), Vector3(0.11f, 0.11f, 0.02f), white_c, 4.0f, 0.65f);
				break;
			}
			case Godot3DSquareKind::ArenaBoulevard: {
				// Contemporary illuminated stadium pylon sculpture
				b.add_prism_cone(origin + Vector3(0.0f, 0.03f, 0.0f), 0.28f, 0.24f, 0.06f, 8, stone_dark, 5.0f, 0.18f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.09f, 0.0f), 0.075f, 0.022f, 0.64f, 6, Color(0.84f, 0.86f, 0.90f), 5.0f, 0.82f);
				b.add_sphere_tank(origin + Vector3(0.0f, 0.74f, 0.0f), 0.055f, 0.055f, 0.055f, 8, Color(0.96f, 0.24f, 0.20f), 6.0f, 0.92f);
				break;
			}
			case Godot3DSquareKind::GustavMahlerplein: {
				// Twisted brushed-steel Zuidas art spire
				b.add_box(origin + Vector3(0.0f, 0.03f, 0.0f), Vector3(0.40f, 0.06f, 0.40f), stone_dark, 7.0f, 0.0f);
				for (int k = 0; k < 4; k++) {
					float ky = 0.06f + k * 0.17f;
					float off = (k & 1) ? 0.05f : -0.05f;
					b.add_box(origin + Vector3(off, ky + 0.085f, -off * 0.5f), Vector3(0.11f - k * 0.015f, 0.18f, 0.06f), Color(0.76f, 0.80f, 0.86f), 5.0f, 0.86f);
				}
				break;
			}
			case Godot3DSquareKind::GroteMarktHaarlem: {
				// Laurens Janszoon Coster bronze statue on sandstone pedestal
				b.add_box(origin + Vector3(0.0f, 0.045f, 0.0f), Vector3(0.32f, 0.09f, 0.32f), stone_light, 7.0f, 0.0f);
				b.add_box(origin + Vector3(0.0f, 0.18f, 0.0f), Vector3(0.18f, 0.19f, 0.18f), Color(0.70f, 0.66f, 0.58f), 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.275f, 0.0f), 0.055f, 0.042f, 0.20f, 8, bronze_c, 5.0f, 0.85f);
				b.add_sphere_tank(origin + Vector3(0.0f, 0.495f, 0.0f), 0.036f, 0.040f, 0.036f, 8, bronze_c, 5.0f, 0.85f);
				break;
			}
			case Godot3DSquareKind::Rokin: {
				if (ty < 540) {
					// Rokin Metro Station Entrance Pavilion (sleek dark-steel & blue-glass escalator canopy + "M" pylon)
					b.add_box(origin + Vector3(0.0f, 0.025f, 0.0f), Vector3(0.84f, 0.05f, 0.56f), stone_dark, 7.0f, 0.0f);
					b.add_box(origin + Vector3(0.0f, 0.075f, 0.0f), Vector3(0.68f, 0.06f, 0.38f), Color(0.14f, 0.16f, 0.20f), 5.0f, 0.20f);
					for (float px : {-0.34f, 0.34f}) {
						b.add_box(origin + Vector3(px, 0.20f, -0.20f), Vector3(0.04f, 0.32f, 0.04f), stone_dark, 5.0f, 0.82f);
						b.add_box(origin + Vector3(px, 0.20f,  0.20f), Vector3(0.04f, 0.32f, 0.04f), stone_dark, 5.0f, 0.82f);
					}
					b.add_box(origin + Vector3(0.0f, 0.37f, 0.0f), Vector3(0.88f, 0.032f, 0.62f), glass_c, 6.0f, 0.26f);
					// Illuminated blue-and-white Metro "M" pylon sign
					b.add_box(origin + Vector3(0.36f, 0.26f, 0.30f), Vector3(0.035f, 0.48f, 0.035f), stone_dark, 5.0f, 0.82f);
					b.add_box(origin + Vector3(0.36f, 0.52f, 0.30f), Vector3(0.14f, 0.14f, 0.045f), Color(0.10f, 0.36f, 0.78f), 6.0f, 0.88f);
					b.add_box(origin + Vector3(0.36f, 0.52f, 0.328f), Vector3(0.08f, 0.08f, 0.012f), white_c, 6.0f, 0.92f);
				} else {
					// Queen Wilhelmina Bronze Equestrian Monument at the head of the Rokin canal
					b.add_box(origin + Vector3(0.0f, 0.04f, 0.0f), Vector3(0.50f, 0.08f, 0.34f), stone_light, 7.0f, 0.0f);
					b.add_box(origin + Vector3(0.0f, 0.17f, 0.0f), Vector3(0.36f, 0.18f, 0.22f), Color(0.74f, 0.70f, 0.62f), 7.0f, 0.0f);
					// Horse body + legs + neck/rider silhouette
					b.add_box(origin + Vector3(0.0f, 0.36f, 0.0f), Vector3(0.24f, 0.11f, 0.10f), bronze_c, 5.0f, 0.85f);
					for (float lx : {-0.08f, 0.08f}) {
						b.add_box(origin + Vector3(lx, 0.285f, -0.03f), Vector3(0.025f, 0.09f, 0.025f), bronze_c, 5.0f, 0.85f);
						b.add_box(origin + Vector3(lx, 0.285f,  0.03f), Vector3(0.025f, 0.09f, 0.025f), bronze_c, 5.0f, 0.85f);
					}
					b.add_prism_cone(origin + Vector3(0.0f, 0.415f, 0.0f), 0.042f, 0.028f, 0.14f, 6, bronze_c, 5.0f, 0.85f);
				}
				break;
			}
			case Godot3DSquareKind::Damrak: {
				// Damrak Canal-Cruise Ticket Pavilion (dark-green Dutch timber kiosk w/ red/cream striped awning & brass bollards)
				b.add_box(origin + Vector3(0.0f, 0.024f, 0.0f), Vector3(0.84f, 0.048f, 0.62f), Color(0.46f, 0.30f, 0.17f), 4.0f, 0.72f);
				b.add_box(origin + Vector3(0.0f, 0.18f, 0.0f), Vector3(0.58f, 0.28f, 0.38f), Color(0.12f, 0.26f, 0.16f), 4.0f, 0.72f);
				b.add_box(origin + Vector3(0.0f, 0.20f, 0.198f), Vector3(0.32f, 0.14f, 0.014f), Color(1.0f, 0.90f, 0.62f), 6.0f, 0.90f);
				b.add_pitched_roof(origin + Vector3(0.0f, 0.32f, 0.0f), 0.70f, 0.52f, 0.14f, true, Color(0.78f, 0.20f, 0.16f), 4.0f, 0.65f, &white_c, 4.0f, 0.65f);
				for (float bx : {-0.34f, 0.34f}) {
					b.add_prism_cone(origin + Vector3(bx, 0.048f, 0.24f), 0.026f, 0.022f, 0.09f, 6, Color(0.78f, 0.62f, 0.24f), 5.0f, 0.85f);
				}
				break;
			}
			case Godot3DSquareKind::Oudekerksplein: {
				// Bronze "Belle" statue on sandstone pedestal + classic Amsterdam street lantern & bollards
				b.add_box(origin + Vector3(0.0f, 0.045f, 0.0f), Vector3(0.28f, 0.09f, 0.28f), stone_light, 7.0f, 0.0f);
				b.add_box(origin + Vector3(0.0f, 0.175f, 0.0f), Vector3(0.16f, 0.18f, 0.16f), Color(0.68f, 0.64f, 0.56f), 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.265f, 0.0f), 0.046f, 0.036f, 0.19f, 8, bronze_c, 5.0f, 0.85f);
				b.add_sphere_tank(origin + Vector3(0.0f, 0.475f, 0.0f), 0.032f, 0.036f, 0.032f, 8, bronze_c, 5.0f, 0.85f);
				AddSquareLantern(b, origin + Vector3(0.28f, 0.0f, -0.24f), false);
				AddBollard(b, origin + Vector3(-0.32f, 0.0f, -0.28f));
				AddBollard(b, origin + Vector3(-0.32f, 0.0f,  0.28f));
				break;
			}
			case Godot3DSquareKind::Muntplein: {
				// Ornate Bloemenmarkt flower-market kiosk & colorful tulip displays beside De Munt!
				AddMarketStall(b, origin + Vector3(-0.16f, 0.0f, -0.10f), Color(0.84f, 0.18f, 0.34f), true);
				b.add_box(origin + Vector3(-0.16f, 0.09f, -0.02f), Vector3(0.32f, 0.055f, 0.10f), Color(0.96f, 0.78f, 0.14f), 4.0f, 0.65f);
				b.add_box(origin + Vector3(-0.16f, 0.09f,  0.08f), Vector3(0.32f, 0.055f, 0.10f), Color(0.90f, 0.24f, 0.44f), 4.0f, 0.65f);
				AddSquareLantern(b, origin + Vector3(0.28f, 0.0f, 0.22f), false);
				AddBollard(b, origin + Vector3(0.32f, 0.0f, -0.26f));
				break;
			}
			case Godot3DSquareKind::Vondelpark: {
				// Iconic modernist round Blauwe Theehuis (Blue Tea House) pavilion
				b.add_prism_cone(origin + Vector3(0.0f, 0.03f, 0.0f), 0.38f, 0.38f, 0.06f, 14, stone_light, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.09f, 0.0f), 0.26f, 0.26f, 0.26f, 14, Color(0.18f, 0.44f, 0.72f), 5.0f, 0.60f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.35f, 0.0f), 0.42f, 0.42f, 0.045f, 14, white_c, 5.0f, 0.16f);
				break;
			}
			case Godot3DSquareKind::AlbertCuypmarkt: {
				AddMarketStall(b, origin + Vector3(-0.20f, 0.0f, 0.0f), Color(0.84f, 0.22f, 0.16f), true);
				AddMarketStall(b, origin + Vector3( 0.20f, 0.0f, 0.0f), Color(0.18f, 0.46f, 0.76f), true);
				break;
			}
			case Godot3DSquareKind::Begijnhof: {
				// Quiet miniature white-gabled English Reformed Church inside the hidden courtyard
				b.add_box(origin + Vector3(0.0f, 0.24f, 0.0f), Vector3(0.54f, 0.42f, 0.38f), Color(0.54f, 0.24f, 0.18f), 0.0f, 0.42f);
				b.add_pitched_roof(origin + Vector3(0.0f, 0.45f, 0.0f), 0.58f, 0.42f, 0.20f, true, slate_c, 2.0f, 0.45f, &white_c, 7.0f, 0.0f);
				b.add_prism_cone(origin + Vector3(-0.18f, 0.45f, 0.0f), 0.075f, 0.015f, 0.34f, 8, slate_c, 2.0f, 0.45f);
				break;
			}
			case Godot3DSquareKind::NdsmWerf: {
				// Towering iconic red-orange steel shipyard gantry crane!
				const Color crane_r(0.82f, 0.24f, 0.14f);
				for (float lx : {-0.28f, 0.28f}) {
					b.add_box(origin + Vector3(lx, 0.64f, 0.0f), Vector3(0.08f, 1.24f, 0.14f), crane_r, 5.0f, 0.84f);
				}
				b.add_box(origin + Vector3(0.0f, 1.26f, 0.0f), Vector3(0.92f, 0.14f, 0.18f), crane_r, 5.0f, 0.84f);
				b.add_box(origin + Vector3(0.28f, 1.40f, 0.0f), Vector3(0.22f, 0.18f, 0.22f), white_c, 5.0f, 0.20f);
				break;
			}
			case Godot3DSquareKind::Oosterpark: {
				// National Slavery Monument bronze sculpture on pale granite plinth
				b.add_prism_cone(origin + Vector3(0.0f, 0.03f, 0.0f), 0.34f, 0.30f, 0.07f, 12, stone_light, 7.0f, 0.0f);
				b.add_box(origin + Vector3(0.0f, 0.22f, 0.0f), Vector3(0.22f, 0.26f, 0.22f), bronze_c, 5.0f, 0.85f);
				b.add_prism_cone(origin + Vector3(0.0f, 0.35f, 0.0f), 0.08f, 0.03f, 0.32f, 8, bronze_c, 5.0f, 0.85f);
				break;
			}
			case Godot3DSquareKind::Westerpark: {
				// Modern open-air park bandstand / cultural pavilion
				b.add_box(origin + Vector3(0.0f, 0.03f, 0.0f), Vector3(0.76f, 0.06f, 0.56f), stone_light, 7.0f, 0.0f);
				for (float px : {-0.30f, 0.30f}) {
					b.add_box(origin + Vector3(px, 0.20f, -0.20f), Vector3(0.04f, 0.30f, 0.04f), stone_dark, 5.0f, 0.82f);
					b.add_box(origin + Vector3(px, 0.20f,  0.20f), Vector3(0.04f, 0.30f, 0.04f), stone_dark, 5.0f, 0.82f);
				}
				b.add_box(origin + Vector3(0.0f, 0.37f, 0.0f), Vector3(0.80f, 0.05f, 0.60f), Color(0.20f, 0.44f, 0.32f), 5.0f, 0.60f);
				break;
			}
			default:
				break;
		}
		return;
	}

	// 3. Inner lawn accents (sparse clipped shrubs / park bench edge)
	if (is_lawn) {
		if ((h & 7u) == 0u) {
			b.add_foliage_cluster(origin + Vector3(((h >> 4) & 1 ? 0.22f : -0.22f), 0.08f, ((h >> 5) & 1 ? 0.22f : -0.22f)), 0.11f, 0.09f, 0.11f, 6, Color(0.20f, 0.45f, 0.18f), 3.0f, 0.0f);
		}
		return;
	}

	// 4. Perimeter & open plaza furnishings (strictly inside +/-0.44, grounded on origin.y)
	if (is_perim) {
		switch (static_cast<Godot3DSquareKind>(sq_id)) {
			case Godot3DSquareKind::DamSquare:
				if ((h % 3u) == 0u) AddSquareLantern(b, origin + Vector3(-0.30f, 0.0f, 0.28f), false);
				if ((h % 2u) == 0u) AddSquareBench(b, origin + Vector3(0.22f, 0.0f, -0.26f), (h & 1u) == 0);
				AddBollard(b, origin + Vector3(-0.38f, 0.0f, -0.36f));
				AddBollard(b, origin + Vector3( 0.38f, 0.0f,  0.36f));
				break;
			case Godot3DSquareKind::Museumplein:
			case Godot3DSquareKind::Frederiksplein:
				if ((h % 2u) == 0u) AddSquareTreePlanter(b, origin + Vector3(-0.24f, 0.0f, -0.20f), false, false);
				else AddSquareBench(b, origin + Vector3(0.18f, 0.0f, 0.24f), (h & 1u) == 0);
				if ((h % 4u) == 1u) AddSquareLantern(b, origin + Vector3(0.30f, 0.0f, -0.28f), false);
				break;
			case Godot3DSquareKind::Rembrandtplein:
			case Godot3DSquareKind::Leidseplein:
			case Godot3DSquareKind::MarieHeinekenplein: {
				static const Color kUmbrellas[4] = {
					Color(0.78f, 0.20f, 0.16f), Color(0.94f, 0.91f, 0.84f),
					Color(0.16f, 0.36f, 0.58f), Color(0.84f, 0.60f, 0.18f),
				};
				if ((h % 2u) == 0u) {
					AddCafeUmbrella(b, origin + Vector3(-0.22f, 0.0f, -0.18f), kUmbrellas[h & 3u]);
					AddCafeUmbrella(b, origin + Vector3( 0.20f, 0.0f,  0.18f), kUmbrellas[(h >> 2) & 3u]);
				} else {
					AddSquareTreePlanter(b, origin + Vector3(-0.24f, 0.0f, 0.22f), false, true);
					AddSquareLantern(b, origin + Vector3(0.28f, 0.0f, -0.26f), false);
				}
				break;
			}
			case Godot3DSquareKind::Nieuwmarkt:
			case Godot3DSquareKind::Waterlooplein:
			case Godot3DSquareKind::Noordermarkt:
			case Godot3DSquareKind::Spui:
			case Godot3DSquareKind::GroteMarktHaarlem: {
				static const Color kStalls[4] = {
					Color(0.78f, 0.24f, 0.18f), Color(0.18f, 0.42f, 0.68f),
					Color(0.20f, 0.48f, 0.24f), Color(0.84f, 0.64f, 0.20f),
				};
				if ((h % 2u) == 0u) {
					AddMarketStall(b, origin + Vector3(0.0f, 0.0f, -0.18f), kStalls[h & 3u], true);
				} else {
					AddSquareLantern(b, origin + Vector3(0.28f, 0.0f, 0.26f), false);
					AddSquareBench(b, origin + Vector3(-0.22f, 0.0f, -0.22f), true);
				}
				break;
			}
			case Godot3DSquareKind::Stationsplein:
				if ((h % 2u) == 0u) {
					// Neat row of Dutch bicycle racks
					for (int k = 0; k < 3; k++) {
						b.add_box(origin + Vector3(-0.20f + k * 0.14f, 0.045f, 0.18f), Vector3(0.022f, 0.088f, 0.14f), stone_dark, 5.0f, 0.82f);
					}
					AddSquareLantern(b, origin + Vector3(0.28f, 0.0f, -0.24f), true);
				} else {
					AddSquareTreePlanter(b, origin + Vector3(-0.24f, 0.0f, -0.22f), true, true);
				}
				break;
			case Godot3DSquareKind::Beursplein:
			case Godot3DSquareKind::Mercatorplein:
				if ((h % 2u) == 0u) AddSquareTreePlanter(b, origin + Vector3(-0.22f, 0.0f, -0.20f), false, true);
				else AddSquareLantern(b, origin + Vector3(0.26f, 0.0f, 0.24f), false);
				break;
			case Godot3DSquareKind::Rokin:
				if ((h % 3u) == 0u) AddSquareTreePlanter(b, origin + Vector3(-0.22f, 0.0f, -0.20f), false, true);
				else if ((h % 3u) == 1u) AddSquareLantern(b, origin + Vector3(0.26f, 0.0f, 0.24f), false);
				else if ((h % 5u) == 0u) AddCafeUmbrella(b, origin + Vector3(-0.18f, 0.0f, 0.18f), ((h & 1u) == 0) ? Color(0.78f, 0.20f, 0.16f) : Color(0.94f, 0.91f, 0.84f));
				else AddSquareBench(b, origin + Vector3(0.18f, 0.0f, -0.22f), (h & 1u) == 0);
				AddBollard(b, origin + Vector3(-0.38f, 0.0f, -0.36f));
				break;
			case Godot3DSquareKind::Damrak: {
				// East waterfront canal-cruise piers & moored glass-topped Amsterdam rondvaartboten!
				const int east_edge_x = 543 - ((ty - 481) * 6) / 9;
				if (ty >= 481 && ty <= 490 && tx >= east_edge_x) {
					const Color pier_wood(0.42f, 0.28f, 0.16f);
					const Color brass_c(0.80f, 0.64f, 0.24f);
					b.add_box(origin + Vector3(0.12f, 0.022f, 0.0f), Vector3(0.72f, 0.044f, 0.92f), pier_wood, 4.0f, 0.72f);
					b.add_prism_cone(origin + Vector3(0.40f, 0.044f, -0.34f), 0.024f, 0.020f, 0.10f, 6, brass_c, 5.0f, 0.85f);
					b.add_prism_cone(origin + Vector3(0.40f, 0.044f,  0.34f), 0.024f, 0.020f, 0.10f, 6, brass_c, 5.0f, 0.85f);
					if ((ty % 3) == 1) {
						// Classic Amsterdam glass-roofed canal tour boat (rondvaartboot) moored right beside the quay!
						const Color hull_c = ((ty & 1) == 0) ? Color(0.14f, 0.26f, 0.48f) : Color(0.68f, 0.16f, 0.14f);
						b.add_box(origin + Vector3(0.56f, 0.015f, 0.0f), Vector3(0.28f, 0.07f, 0.86f), hull_c, 5.0f, 0.35f);
						b.add_box(origin + Vector3(0.56f, 0.068f, 0.0f), Vector3(0.24f, 0.055f, 0.70f), Color(1.0f, 0.90f, 0.62f), 6.0f, 0.82f);
						b.add_box(origin + Vector3(0.56f, 0.112f, 0.0f), Vector3(0.25f, 0.036f, 0.72f), Color(0.56f, 0.80f, 0.94f), 6.0f, 0.36f);
					} else if ((ty % 3) == 0) {
						AddMarketStall(b, origin + Vector3(0.06f, 0.044f, 0.0f), Color(0.12f, 0.34f, 0.22f), false);
					}
					break;
				}
				if ((h % 3u) == 0u) AddSquareTreePlanter(b, origin + Vector3(-0.22f, 0.0f, -0.20f), false, true);
				else if ((h % 3u) == 1u) AddSquareLantern(b, origin + Vector3(0.26f, 0.0f, 0.24f), false);
				else if ((h % 5u) == 0u) AddCafeUmbrella(b, origin + Vector3(-0.18f, 0.0f, 0.18f), ((h & 1u) == 0) ? Color(0.78f, 0.20f, 0.16f) : Color(0.94f, 0.91f, 0.84f));
				else AddSquareBench(b, origin + Vector3(0.18f, 0.0f, -0.22f), (h & 1u) == 0);
				AddBollard(b, origin + Vector3(-0.38f, 0.0f, -0.36f));
				break;
			}
			case Godot3DSquareKind::Oudekerksplein:
			case Godot3DSquareKind::Muntplein:
			case Godot3DSquareKind::Begijnhof:
				if ((h % 3u) == 0u) AddSquareLantern(b, origin + Vector3(-0.26f, 0.0f, 0.24f), false);
				else if ((h % 3u) == 1u) AddSquareTreePlanter(b, origin + Vector3(0.22f, 0.0f, -0.20f), false, false);
				else AddSquareBench(b, origin + Vector3(-0.20f, 0.0f, -0.22f), (h & 1u) == 0);
				AddBollard(b, origin + Vector3(0.36f, 0.0f, 0.34f));
				break;
			case Godot3DSquareKind::Vondelpark:
			case Godot3DSquareKind::Oosterpark:
			case Godot3DSquareKind::Westerpark:
				AddSquareTreePlanter(b, origin + Vector3(-0.22f, 0.0f, -0.20f), false, false);
				if ((h % 3u) == 0u) AddSquareBench(b, origin + Vector3(0.20f, 0.0f, 0.22f), (h & 1u) == 0);
				if ((h % 4u) == 1u) AddSquareLantern(b, origin + Vector3(0.28f, 0.0f, -0.26f), false);
				break;
			case Godot3DSquareKind::AlbertCuypmarkt: {
				static const Color kCuyp[4] = {
					Color(0.84f, 0.22f, 0.16f), Color(0.18f, 0.44f, 0.76f),
					Color(0.86f, 0.66f, 0.18f), Color(0.20f, 0.50f, 0.26f),
				};
				AddMarketStall(b, origin + Vector3(0.0f, 0.0f, 0.0f), kCuyp[h & 3u], true);
				break;
			}
			case Godot3DSquareKind::NdsmWerf: {
				static const Color kCont[4] = {
					Color(0.78f, 0.22f, 0.18f), Color(0.16f, 0.42f, 0.72f),
					Color(0.86f, 0.66f, 0.16f), Color(0.22f, 0.52f, 0.32f),
				};
				if ((h % 2u) == 0u) {
					b.add_box(origin + Vector3(0.0f, 0.14f, 0.0f), Vector3(0.68f, 0.24f, 0.30f), kCont[h & 3u], 5.0f, 0.65f);
					if ((h & 4u) != 0u) {
						b.add_box(origin + Vector3(0.08f, 0.38f, 0.0f), Vector3(0.62f, 0.24f, 0.30f), kCont[(h >> 1) & 3u], 5.0f, 0.65f);
					}
				} else {
					AddSquareLantern(b, origin + Vector3(0.26f, 0.0f, 0.24f), true);
				}
				break;
			}
			case Godot3DSquareKind::ArenaBoulevard:
			case Godot3DSquareKind::GustavMahlerplein:
				if ((h % 2u) == 0u) AddSquareTreePlanter(b, origin + Vector3(-0.24f, 0.0f, -0.22f), true, true);
				if ((h % 3u) == 0u) AddSquareLantern(b, origin + Vector3(0.30f, 0.0f, 0.28f), true);
				else AddSquareBench(b, origin + Vector3(0.20f, 0.0f, -0.22f), (h & 1u) == 0);
				break;
			default:
				break;
		}
	} else if (sq_id == static_cast<uint8_t>(Godot3DSquareKind::Waterlooplein) && (h % 2u) == 0u) {
		static const Color kFlea[3] = { Color(0.20f, 0.44f, 0.72f), Color(0.82f, 0.28f, 0.20f), Color(0.86f, 0.68f, 0.22f) };
		AddMarketStall(b, origin + Vector3(0.0f, 0.0f, 0.0f), kFlea[h % 3u], (h & 4u) == 0);
	}
}

} // namespace Amsterdam3D
