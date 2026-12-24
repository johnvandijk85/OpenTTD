// Included inside anonymous namespace of godot/src/openttd_world_3d.cpp

namespace HouseDetail3D {

inline Vector3 RotVecY(float lx, float ly, float lz, int rot)
{
	switch (rot & 3) {
		case 1:  return Vector3(-lz, ly,  lx); // +Z -> -X
		case 2:  return Vector3(-lx, ly, -lz); // +Z -> -Z
		case 3:  return Vector3( lz, ly, -lx); // +Z -> +X
		default: return Vector3( lx, ly,  lz); // +Z -> +Z
	}
}

struct DiagRotGuard {
	MeshData &b;
	size_t v0;
	Vector3 pivot;
	bool active;
	float scale_xz;
	~DiagRotGuard()
	{
		if (active) b.rotate_range_y(v0, pivot, kPi * 0.25f, scale_xz);
	}
};

template <typename NeighborFn>
inline bool DetectDiagonalFacing(const NeighborFn &get_neighbor, int &out_rot)
{
	auto is_diag_bits = [](uint8_t rb) -> bool {
		rb &= 0x0FU;
		return rb == 3U || rb == 6U || rb == 9U || rb == 12U;
	};
	auto is_road = [](const Godot3DTileData &t) -> bool {
		return t.tile_class == Godot3DTileClass::Road || t.tile_class == Godot3DTileClass::RoadRailCrossing;
	};
	auto is_diag_road = [&](const Godot3DTileData &t) -> bool {
		return t.has_road && is_diag_bits(t.road_bits);
	};
	auto is_water = [](const Godot3DTileData &t) -> bool {
		return t.tile_class == Godot3DTileClass::Water;
	};

	const Godot3DTileData &s = get_neighbor(0, 1);
	const Godot3DTileData &w = get_neighbor(-1, 0);
	const Godot3DTileData &n = get_neighbor(0, -1);
	const Godot3DTileData &e = get_neighbor(1, 0);

	// 1. Diagonal canal corner pair (water on two adjacent orthogonal sides, not opposite corner)
	if (is_water(s) && is_water(w) && !(is_water(n) && is_water(e))) { out_rot = 0; return true; } // SW (-X,+Z)
	if (is_water(w) && is_water(n) && !(is_water(e) && is_water(s))) { out_rot = 1; return true; } // NW (-X,-Z)
	if (is_water(n) && is_water(e) && !(is_water(s) && is_water(w))) { out_rot = 2; return true; } // NE (+X,-Z)
	if (is_water(e) && is_water(s) && !(is_water(w) && is_water(n))) { out_rot = 3; return true; } // SE (+X,+Z)

	// 2. Diagonal road corner pair (two adjacent orthogonal roads, at least one pure diagonal corner)
	if (is_road(s) && is_road(w) && (is_diag_road(s) || is_diag_road(w)) && !(is_road(n) && is_road(e))) { out_rot = 0; return true; }
	if (is_road(w) && is_road(n) && (is_diag_road(w) || is_diag_road(n)) && !(is_road(e) && is_road(s))) { out_rot = 1; return true; }
	if (is_road(n) && is_road(e) && (is_diag_road(n) || is_diag_road(e)) && !(is_road(s) && is_road(w))) { out_rot = 2; return true; }
	if (is_road(e) && is_road(s) && (is_diag_road(e) || is_diag_road(s)) && !(is_road(w) && is_road(n))) { out_rot = 3; return true; }

	// 3. Single-neighbor diagonal staircase run (verify connected road continues the diagonal pair)
	// rb=12 connects (-1,0) & (0,+1) -> partner rb=3
	auto has_staircase = [&](int rx, int ry, uint8_t rb_want, int p0x, int p0y, int p1x, int p1y, uint8_t rb_pair) -> bool {
		const Godot3DTileData &rt = get_neighbor(rx, ry);
		if (!rt.has_road || (rt.road_bits & 0x0FU) != rb_want) return false;
		const Godot3DTileData &p0 = get_neighbor(rx + p0x, ry + p0y);
		const Godot3DTileData &p1 = get_neighbor(rx + p1x, ry + p1y);
		return (p0.has_road && (p0.road_bits & 0x0FU) == rb_pair) || (p1.has_road && (p1.road_bits & 0x0FU) == rb_pair);
	};
	if (has_staircase(-1, 0, 12U, -1, 0, 0, 1, 3U) || has_staircase(0, 1, 12U, -1, 0, 0, 1, 3U)) { out_rot = 0; return true; }
	if (has_staircase(-1, 0,  9U, -1, 0, 0, -1, 6U) || has_staircase(0, -1, 9U, -1, 0, 0, -1, 6U)) { out_rot = 1; return true; }
	if (has_staircase(1, 0,   3U, 1, 0, 0, -1, 12U) || has_staircase(0, -1, 3U, 1, 0, 0, -1, 12U)) { out_rot = 2; return true; }
	if (has_staircase(1, 0,   6U, 1, 0, 0, 1, 9U) || has_staircase(0, 1, 6U, 1, 0, 0, 1, 9U)) { out_rot = 3; return true; }
	return false;
}

// Closed 6-face symmetric rectangular beam (unlike MeshData::add_beam, which omits the -up face
// and causes leaning masts pointing toward the camera to turn invisible from 3/4 views).
inline void AddClosedBeam(MeshData &b, const Vector3 &p0, const Vector3 &p1, float width, float thickness,
	const Color &col, float mat_id = 5.0f, float detail_var = 0.8f)
{
	Vector3 delta = p1 - p0;
	float len = delta.length();
	if (len < 1e-4f) return;
	Vector3 dir = delta / len;
	Vector3 ref = (std::abs(dir.y) > 0.95f) ? Vector3(1.0f, 0.0f, 0.0f) : Vector3(0.0f, 1.0f, 0.0f);
	Vector3 side = dir.cross(ref).normalized();
	Vector3 up = side.cross(dir).normalized();
	Vector3 hs = side * (width * 0.5f);
	Vector3 hu = up * (thickness * 0.5f);

	Vector3 a0b = p0 - hs - hu, b0b = p0 + hs - hu, a1b = p1 - hs - hu, b1b = p1 + hs - hu;
	Vector3 a0t = p0 - hs + hu, b0t = p0 + hs + hu, a1t = p1 - hs + hu, b1t = p1 + hs + hu;

	b.add_quad_facing(a0t, b0t, b1t, a1t,  up,   col, Vector2(0, 0), Vector2(width, 0), Vector2(width, len), Vector2(0, len), mat_id, detail_var);
	b.add_quad_facing(b0b, a0b, a1b, b1b, -up,   ShadeCol(col, 0.84f), Vector2(0, 0), Vector2(width, 0), Vector2(width, len), Vector2(0, len), mat_id, detail_var);
	b.add_quad_facing(a0b, a0t, a1t, a1b, -side, ShadeCol(col, 0.88f), Vector2(0, 0), Vector2(thickness, 0), Vector2(thickness, len), Vector2(0, len), mat_id, detail_var);
	b.add_quad_facing(b0t, b0b, b1b, b1t,  side, ShadeCol(col, 0.92f), Vector2(0, 0), Vector2(thickness, 0), Vector2(thickness, len), Vector2(0, len), mat_id, detail_var);
	b.add_quad_facing(a0b, b0b, b0t, a0t, -dir,  ShadeCol(col, 0.80f), Vector2(0, 0), Vector2(width, 0), Vector2(width, thickness), Vector2(0, thickness), mat_id, detail_var);
	b.add_quad_facing(b1b, a1b, a1t, b1t,  dir,  ShadeCol(col, 0.80f), Vector2(0, 0), Vector2(width, 0), Vector2(width, thickness), Vector2(0, thickness), mat_id, detail_var);
}

inline void AddRotBox(MeshData &b, const Vector3 &origin, int rot,
	float lx, float ly, float lz, float sx, float sy, float sz,
	const Color &col, float mat = 0.0f, float det = 0.0f)
{
	float wx = (rot & 1) ? sz : sx;
	float wz = (rot & 1) ? sx : sz;
	b.add_box(origin + RotVecY(lx, ly, lz, rot), Vector3(wx, sy, wz), col, mat, det);
}

inline void AddChimneyStack(MeshData &b, const Vector3 &base_pos, int rot,
	float sx, float sy, float sz, const Color &brick_col, const Color &cap_col,
	int pots = 2, bool pots_along_x = true)
{
	// Use mat=7 (ashlar masonry courses) so the building shader never paints windows onto thin chimney shafts.
	AddRotBox(b, base_pos, rot, 0.0f, sy * 0.5f, 0.0f, sx, sy, sz, brick_col, 7.0f, 0.0f);
	AddRotBox(b, base_pos, rot, 0.0f, sy + 0.012f, 0.0f, sx + 0.022f, 0.024f, sz + 0.022f, cap_col, 7.0f, 0.0f);
	Color pot_col(0.68f, 0.34f, 0.22f);
	Color flue_dark(0.14f, 0.12f, 0.12f);
	int count = std::max(1, std::min(pots, 3));
	float span = (pots_along_x ? sx : sz) * 0.56f;
	for (int i = 0; i < count; i++) {
		float off = (count == 1) ? 0.0f : (-0.5f * span + span * static_cast<float>(i) / static_cast<float>(count - 1));
		float px = pots_along_x ? off : 0.0f;
		float pz = pots_along_x ? 0.0f : off;
		Vector3 ppos = base_pos + RotVecY(px, sy + 0.024f, pz, rot);
		b.add_prism_cone(ppos, 0.016f, 0.012f, 0.042f, 4, pot_col, 7.0f, 0.0f, kPi * 0.25f);
		b.add_box(ppos + Vector3(0.0f, 0.043f, 0.0f), Vector3(0.014f, 0.008f, 0.014f), flue_dark, 5.0f, 0.1f);
	}
}

inline void AddSlopedAwning(MeshData &b, const Vector3 &wall_anchor, int rot,
	float width, float depth, float drop, const Color &col_a, const Color &col_b,
	int stripes = 5, bool with_brackets = true)
{
	int n = std::max(1, stripes);
	float sw = width / static_cast<float>(n);
	float thick = 0.012f;
	Vector3 n_top = RotVecY(0.0f, depth, drop, rot).normalized();
	Vector3 n_bot = -n_top;
	Vector3 n_front = RotVecY(0.0f, 0.0f, 1.0f, rot);
	Vector3 n_back = -n_front;
	Vector3 n_side_l = RotVecY(-1.0f, 0.0f, 0.0f, rot);
	Vector3 n_side_r = -n_side_l;

	for (int i = 0; i < n; i++) {
		float x0 = -width * 0.5f + static_cast<float>(i) * sw;
		float x1 = x0 + sw;
		const Color &c = (i & 1) ? col_b : col_a;

		Vector3 t00 = wall_anchor + RotVecY(x0, 0.0f, 0.0f, rot);
		Vector3 t10 = wall_anchor + RotVecY(x1, 0.0f, 0.0f, rot);
		Vector3 t11 = wall_anchor + RotVecY(x1, -drop, depth, rot);
		Vector3 t01 = wall_anchor + RotVecY(x0, -drop, depth, rot);

		Vector3 b00 = t00 - Vector3(0.0f, thick, 0.0f);
		Vector3 b10 = t10 - Vector3(0.0f, thick, 0.0f);
		Vector3 b11 = t11 - Vector3(0.0f, thick, 0.0f);
		Vector3 b01 = t01 - Vector3(0.0f, thick, 0.0f);

		b.add_quad_facing(t00, t10, t11, t01, n_top, c,
			Vector2(0, 0), Vector2(sw, 0), Vector2(sw, depth), Vector2(0, depth), 2.0f, 0.20f);
		b.add_quad_facing(b01, b11, b10, b00, n_bot, ShadeCol(c, 0.72f),
			Vector2(0, 0), Vector2(sw, 0), Vector2(sw, depth), Vector2(0, depth), 2.0f, 0.20f);

		// Crisp vertical valance flap along the front lip
		float vh = 0.024f;
		Vector3 v0 = t01 - Vector3(0.0f, vh, 0.0f);
		Vector3 v1 = t11 - Vector3(0.0f, vh, 0.0f);
		b.add_quad_facing(v0, v1, t11, t01, n_front, ShadeCol(c, 0.94f),
			Vector2(0, 0), Vector2(sw, 0), Vector2(sw, vh), Vector2(0, vh), 2.0f, 0.20f);
		b.add_quad_facing(t01, t11, v1, v0, n_back, ShadeCol(c, 0.70f),
			Vector2(0, 0), Vector2(sw, 0), Vector2(sw, vh), Vector2(0, vh), 2.0f, 0.20f);
	}

	// Triangular end cheeks close the awning sides cleanly
	Vector3 lc0 = wall_anchor + RotVecY(-width * 0.5f, 0.0f, 0.0f, rot);
	Vector3 lc1 = wall_anchor + RotVecY(-width * 0.5f, -drop, depth, rot);
	Vector3 lc2 = wall_anchor + RotVecY(-width * 0.5f, -drop, 0.0f, rot);
	b.add_tri_facing(lc0, lc2, lc1, n_side_l, ShadeCol(col_a, 0.86f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.1f), 2.0f, 0.20f);
	Vector3 rc0 = wall_anchor + RotVecY(width * 0.5f, 0.0f, 0.0f, rot);
	Vector3 rc1 = wall_anchor + RotVecY(width * 0.5f, -drop, depth, rot);
	Vector3 rc2 = wall_anchor + RotVecY(width * 0.5f, -drop, 0.0f, rot);
	b.add_tri_facing(rc0, rc1, rc2, n_side_r, ShadeCol(col_a, 0.86f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.1f), 2.0f, 0.20f);

	if (with_brackets) {
		Color iron(0.24f, 0.26f, 0.30f);
		for (float s : {-1.0f, 1.0f}) {
			Vector3 p0 = wall_anchor + RotVecY(s * width * 0.44f, -drop - 0.045f, 0.005f, rot);
			Vector3 p1 = wall_anchor + RotVecY(s * width * 0.44f, -drop - 0.006f, depth * 0.82f, rot);
			HouseDetail3D::AddClosedBeam(b, p0, p1, 0.012f, 0.012f, iron, 5.0f, 0.8f);
		}
	}
}

inline void AddRoofUnitHVAC(MeshData &b, const Vector3 &base_pos, int rot,
	float sx, float sy, float sz, const Color &body, const Color &steel)
{
	AddRotBox(b, base_pos, rot, 0.0f, sy * 0.5f, 0.0f, sx, sy, sz, body, 5.0f, 0.12f);
	AddRotBox(b, base_pos, rot, 0.0f, sy + 0.008f, 0.0f, sx * 0.72f, 0.016f, sz * 0.72f, Color(0.16f, 0.18f, 0.22f), 5.0f, 0.85f);
	AddRotBox(b, base_pos, rot, 0.0f, sy + 0.017f, 0.0f, sx * 0.42f, 0.010f, sz * 0.10f, steel, 5.0f, 0.85f);
	AddRotBox(b, base_pos, rot, 0.0f, sy + 0.017f, 0.0f, sx * 0.10f, 0.010f, sz * 0.42f, steel, 5.0f, 0.85f);
	// Side louver plate
	AddRotBox(b, base_pos, rot, 0.0f, sy * 0.52f, sz * 0.5f + 0.004f, sx * 0.68f, sy * 0.52f, 0.010f, ShadeCol(steel, 0.72f), 2.0f, 0.82f);
}

inline void AddRoofWaterTower(MeshData &b, const Vector3 &base_pos,
	float radius, float leg_h, float tank_h, const Color &steel, const Color &wood, const Color &cap)
{
	float leg_o = radius * 0.68f;
	for (int sx = -1; sx <= 1; sx += 2) {
		for (int sz = -1; sz <= 1; sz += 2) {
			Vector3 lb = base_pos + Vector3(sx * leg_o * 1.12f, 0.0f, sz * leg_o * 1.12f);
			Vector3 lt = base_pos + Vector3(sx * leg_o, leg_h, sz * leg_o);
			HouseDetail3D::AddClosedBeam(b, lb, lt, 0.016f, 0.016f, steel, 5.0f, 0.8f);
		}
	}
	// Cross-brace collar
	b.add_box(base_pos + Vector3(0.0f, leg_h * 0.96f, 0.0f), Vector3(radius * 2.05f, 0.018f, radius * 2.05f), steel, 5.0f, 0.8f);
	// Wooden stave drum + hoop bands
	b.add_prism_cone(base_pos + Vector3(0.0f, leg_h, 0.0f), radius, radius * 0.96f, tank_h, 8, wood, 4.0f, 0.75f);
	b.add_prism_cone(base_pos + Vector3(0.0f, leg_h + tank_h * 0.25f, 0.0f), radius * 1.03f, radius * 1.03f, 0.012f, 8, steel, 5.0f, 0.8f);
	b.add_prism_cone(base_pos + Vector3(0.0f, leg_h + tank_h * 0.70f, 0.0f), radius * 1.01f, radius * 1.01f, 0.012f, 8, steel, 5.0f, 0.8f);
	// Conical cap + finial
	b.add_prism_cone(base_pos + Vector3(0.0f, leg_h + tank_h, 0.0f), radius * 1.12f, 0.008f, tank_h * 0.48f, 8, cap, 2.0f, 0.82f);
}

inline void AddRoofSolarArray(MeshData &b, const Vector3 &base_pos, int rot,
	float w, float d, int cols, const Color &frame_col)
{
	int n = std::max(1, cols);
	float gap = 0.02f;
	float pw = (w - gap * static_cast<float>(n - 1)) / static_cast<float>(n);
	float tilt_h = d * 0.34f;
	Color pv_col(0.08f, 0.16f, 0.32f);
	Vector3 n_top = RotVecY(0.0f, d, tilt_h, rot).normalized();
	Vector3 n_bot = -n_top;

	for (int i = 0; i < n; i++) {
		float cx = -w * 0.5f + pw * 0.5f + static_cast<float>(i) * (pw + gap);
		float x0 = cx - pw * 0.5f;
		float x1 = cx + pw * 0.5f;
		// Rear & front mounting legs
		b.add_box(base_pos + RotVecY(cx, tilt_h * 0.5f, -d * 0.35f, rot), Vector3(0.014f, tilt_h, 0.014f), frame_col, 5.0f, 0.8f);
		b.add_box(base_pos + RotVecY(cx, 0.012f, d * 0.35f, rot), Vector3(0.014f, 0.024f, 0.014f), frame_col, 5.0f, 0.8f);

		Vector3 p00 = base_pos + RotVecY(x0, tilt_h + 0.018f, -d * 0.45f, rot);
		Vector3 p10 = base_pos + RotVecY(x1, tilt_h + 0.018f, -d * 0.45f, rot);
		Vector3 p11 = base_pos + RotVecY(x1, 0.022f, d * 0.45f, rot);
		Vector3 p01 = base_pos + RotVecY(x0, 0.022f, d * 0.45f, rot);
		b.add_quad_facing(p00, p10, p11, p01, n_top, pv_col,
			Vector2(0, 0), Vector2(0.42f, 0), Vector2(0.42f, 0.42f), Vector2(0, 0.42f), 6.0f, 0.22f);
		Vector3 off(0.0f, -0.010f, 0.0f);
		b.add_quad_facing(p01 + off, p11 + off, p10 + off, p00 + off, n_bot, frame_col,
			Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, p00, p10, 0.012f, 0.012f, frame_col, 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, p01, p11, 0.012f, 0.012f, frame_col, 5.0f, 0.8f);
	}
}

inline void AddRoofTVAntenna(MeshData &b, const Vector3 &base_pos, int rot, float height, const Color &metal)
{
	b.add_box(base_pos + Vector3(0.0f, height * 0.5f, 0.0f), Vector3(0.012f, height, 0.012f), metal, 5.0f, 0.85f);
	Vector3 boom0 = base_pos + RotVecY(0.0f, height * 0.90f, -0.055f, rot);
	Vector3 boom1 = base_pos + RotVecY(0.0f, height * 0.90f,  0.055f, rot);
	HouseDetail3D::AddClosedBeam(b, boom0, boom1, 0.010f, 0.010f, metal, 5.0f, 0.85f);
	static constexpr float kZOff[3] = { -0.042f, 0.0f, 0.042f };
	static constexpr float kSpan[3] = {  0.052f, 0.040f, 0.028f };
	for (int i = 0; i < 3; i++) {
		Vector3 e0 = base_pos + RotVecY(-kSpan[i], height * 0.90f, kZOff[i], rot);
		Vector3 e1 = base_pos + RotVecY( kSpan[i], height * 0.90f, kZOff[i], rot);
		HouseDetail3D::AddClosedBeam(b, e0, e1, 0.008f, 0.008f, metal, 5.0f, 0.85f);
	}
}

inline void AddRoofSatDish(MeshData &b, const Vector3 &base_pos, int rot, float scale, const Color &dish_col, const Color &metal)
{
	b.add_box(base_pos + Vector3(0.0f, 0.026f * scale, 0.0f), Vector3(0.016f * scale, 0.052f * scale, 0.016f * scale), metal, 5.0f, 0.85f);
	Vector3 dc = base_pos + Vector3(0.0f, 0.068f * scale, 0.0f);
	float hw = 0.052f * scale;
	float hh = 0.044f * scale;
	Vector3 p00 = dc + RotVecY(-hw, -hh * 0.6f, 0.015f * scale, rot);
	Vector3 p10 = dc + RotVecY( hw, -hh * 0.6f, 0.015f * scale, rot);
	Vector3 p11 = dc + RotVecY( hw,  hh, -0.018f * scale, rot);
	Vector3 p01 = dc + RotVecY(-hw,  hh, -0.018f * scale, rot);
	Vector3 nf = RotVecY(0.0f, 0.45f, 0.88f, rot).normalized();
	b.add_quad_facing(p00, p10, p11, p01, nf, dish_col, Vector2(0, 0), Vector2(0.15f, 0), Vector2(0.15f, 0.15f), Vector2(0, 0.15f), 5.0f, 0.12f);
	Vector3 bo = RotVecY(0.0f, -0.004f * scale, -0.008f * scale, rot);
	b.add_quad_facing(p01 + bo, p11 + bo, p10 + bo, p00 + bo, -nf, ShadeCol(dish_col, 0.78f), Vector2(0, 0), Vector2(0.15f, 0), Vector2(0.15f, 0.15f), Vector2(0, 0.15f), 5.0f, 0.12f);
	Vector3 horn = dc + RotVecY(0.0f, 0.018f * scale, 0.048f * scale, rot);
	HouseDetail3D::AddClosedBeam(b, dc, horn, 0.008f * scale, 0.008f * scale, metal, 5.0f, 0.85f);
	b.add_box(horn, Vector3(0.014f * scale, 0.014f * scale, 0.014f * scale), metal, 5.0f, 0.85f);
}

inline void AddLampPost(MeshData &b, const Vector3 &base_pos, float height, const Color &iron, const Color &glow)
{
	b.add_box(base_pos + Vector3(0.0f, 0.014f, 0.0f), Vector3(0.028f, 0.028f, 0.028f), iron, 5.0f, 0.8f);
	b.add_box(base_pos + Vector3(0.0f, height * 0.5f, 0.0f), Vector3(0.014f, height, 0.014f), iron, 5.0f, 0.85f);
	b.add_box(base_pos + Vector3(0.0f, height + 0.016f, 0.0f), Vector3(0.032f, 0.030f, 0.032f), glow, 6.0f, 0.90f);
	b.add_prism_cone(base_pos + Vector3(0.0f, height + 0.031f, 0.0f), 0.028f, 0.004f, 0.020f, 4, iron, 5.0f, 0.8f, kPi * 0.25f);
}

inline void AddParkBench(MeshData &b, const Vector3 &base_pos, int rot, const Color &wood, const Color &iron)
{
	AddRotBox(b, base_pos, rot, -0.046f, 0.022f, 0.0f, 0.014f, 0.044f, 0.040f, iron, 5.0f, 0.85f);
	AddRotBox(b, base_pos, rot,  0.046f, 0.022f, 0.0f, 0.014f, 0.044f, 0.040f, iron, 5.0f, 0.85f);
	AddRotBox(b, base_pos, rot, 0.0f, 0.038f, 0.002f, 0.120f, 0.014f, 0.042f, wood, 4.0f, 0.72f);
	AddRotBox(b, base_pos, rot, 0.0f, 0.064f, -0.016f, 0.120f, 0.028f, 0.012f, ShadeCol(wood, 0.92f), 4.0f, 0.72f);
}

inline void AddPatioUmbrella(MeshData &b, const Vector3 &base_pos, float pole_h, float radius,
	const Color &col_a, const Color &col_b, const Color &iron, const Color &table_col)
{
	b.add_box(base_pos + Vector3(0.0f, 0.030f, 0.0f), Vector3(0.016f, 0.060f, 0.016f), iron, 5.0f, 0.85f);
	b.add_prism_cone(base_pos + Vector3(0.0f, 0.056f, 0.0f), radius * 0.58f, radius * 0.58f, 0.012f, 6, table_col, 4.0f, 0.7f);
	// Two small chairs tucked beneath table
	b.add_box(base_pos + Vector3(-radius * 0.62f, 0.024f, 0.0f), Vector3(0.026f, 0.048f, 0.026f), ShadeCol(table_col, 0.85f), 4.0f, 0.7f);
	b.add_box(base_pos + Vector3( radius * 0.62f, 0.024f, 0.0f), Vector3(0.026f, 0.048f, 0.026f), ShadeCol(table_col, 0.85f), 4.0f, 0.7f);
	// Pole + alternating umbrella canopy wedges
	b.add_box(base_pos + Vector3(0.0f, pole_h * 0.5f, 0.0f), Vector3(0.010f, pole_h, 0.010f), iron, 5.0f, 0.85f);
	Vector3 tip = base_pos + Vector3(0.0f, pole_h + radius * 0.34f, 0.0f);
	constexpr int kSegs = 6;
	for (int i = 0; i < kSegs; i++) {
		float a0 = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(kSegs);
		float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(kSegs);
		Vector3 p0 = base_pos + Vector3(std::cos(a0) * radius, pole_h, std::sin(a0) * radius);
		Vector3 p1 = base_pos + Vector3(std::cos(a1) * radius, pole_h, std::sin(a1) * radius);
		Vector3 out(std::cos(0.5f * (a0 + a1)), 0.75f, std::sin(0.5f * (a0 + a1)));
		const Color &wc = (i & 1) ? col_b : col_a;
		b.add_tri_facing(p0, p1, tip, out, wc, Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), 2.0f, 0.20f);
		b.add_tri_facing(p1, p0, tip - Vector3(0.0f, 0.008f, 0.0f), -out, ShadeCol(wc, 0.72f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.05f, 0.1f), 2.0f, 0.20f);
	}
}

inline void AddPlanterBox(MeshData &b, const Vector3 &base_pos, int rot,
	float sx, float sy, float sz, const Color &box_col, const Color &leaf_col,
	bool flowers = false, const Color &flower_col = Color(0.90f, 0.28f, 0.34f))
{
	AddRotBox(b, base_pos, rot, 0.0f, sy * 0.5f, 0.0f, sx, sy, sz, box_col, 7.0f, 0.0f);
	AddRotBox(b, base_pos, rot, 0.0f, sy + 0.016f, 0.0f, sx * 0.84f, 0.036f, sz * 0.80f, leaf_col, 3.0f, 0.0f);
	if (flowers) {
		int cnt = std::max(2, static_cast<int>(std::max(sx, sz) / 0.045f));
		float span = std::max(sx, sz) * 0.62f;
		bool along_x = (sx >= sz);
		for (int i = 0; i < cnt; i++) {
			float o = (cnt == 1) ? 0.0f : (-0.5f * span + span * static_cast<float>(i) / static_cast<float>(cnt - 1));
			Color fc = (i & 1) ? flower_col : Color(0.96f, 0.82f, 0.26f);
			AddRotBox(b, base_pos, rot, along_x ? o : 0.0f, sy + 0.040f, along_x ? 0.0f : o, 0.022f, 0.020f, 0.022f, fc, 3.0f, 0.0f);
		}
	}
}

inline void AddFenceSpan(MeshData &b, const Vector3 &base_pos, int rot,
	float length, float height, const Color &col, bool wrought_iron, int posts = 5)
{
	float mat = wrought_iron ? 5.0f : 4.0f;
	float det = wrought_iron ? 0.85f : 0.72f;
	int cnt = std::max(2, posts);
	float post_w = wrought_iron ? 0.012f : 0.018f;
	for (int i = 0; i < cnt; i++) {
		float lx = -length * 0.5f + length * static_cast<float>(i) / static_cast<float>(cnt - 1);
		AddRotBox(b, base_pos, rot, lx, height * 0.5f, 0.0f, post_w, height, post_w, col, mat, det);
	}
	AddRotBox(b, base_pos, rot, 0.0f, height * 0.78f, 0.0f, length, 0.012f, 0.012f, col, mat, det);
	if (!wrought_iron) {
		AddRotBox(b, base_pos, rot, 0.0f, height * 0.34f, 0.0f, length, 0.012f, 0.012f, col, mat, det);
	}
}

inline void AddDormerWindow(MeshData &b, const Vector3 &base_pos, int rot,
	float w, float h, float d, const Color &wall_col, const Color &roof_col, float roof_det)
{
	AddRotBox(b, base_pos, rot, 0.0f, h * 0.5f, 0.0f, w, h, d, wall_col, 7.0f, 0.0f);
	// Dark/warm recessed window pane + white frame sill
	AddRotBox(b, base_pos, rot, 0.0f, h * 0.52f, d * 0.5f + 0.004f, w * 0.58f, h * 0.54f, 0.010f, Color(0.14f, 0.22f, 0.34f), 6.0f, 0.2f);
	AddRotBox(b, base_pos, rot, 0.0f, h * 0.22f, d * 0.5f + 0.010f, w * 0.72f, 0.016f, 0.020f, Color(0.86f, 0.84f, 0.78f), 7.0f, 0.0f);
	bool r_x = (rot & 1) != 0;
	float ww = r_x ? (d + 0.03f) : (w + 0.03f);
	float wd = r_x ? (w + 0.03f) : (d + 0.03f);
	b.add_pitched_roof(base_pos + Vector3(0.0f, h, 0.0f), ww, wd, h * 0.52f, r_x, roof_col, 2.0f, roof_det, &wall_col, 7.0f, 0.0f);
}

inline void AddBalconyWithRail(MeshData &b, const Vector3 &wall_anchor, int rot,
	float w, float d, const Color &slab_col, const Color &rail_col, bool glass_rail, bool with_planter, const Color &leaf_col)
{
	float slab_h = 0.022f;
	float rail_h = 0.048f;
	AddRotBox(b, wall_anchor, rot, 0.0f, 0.0f, d * 0.5f, w, slab_h, d, slab_col, 5.0f, 0.12f);
	if (glass_rail) {
		AddRotBox(b, wall_anchor, rot, 0.0f, slab_h * 0.5f + rail_h * 0.45f, d - 0.008f, w * 0.96f, rail_h * 0.86f, 0.010f, Color(0.46f, 0.72f, 0.86f), 6.0f, 0.22f);
		AddRotBox(b, wall_anchor, rot, 0.0f, slab_h * 0.5f + rail_h, d - 0.008f, w, 0.010f, 0.014f, rail_col, 5.0f, 0.85f);
	} else {
		AddRotBox(b, wall_anchor, rot, 0.0f, slab_h * 0.5f + rail_h, d - 0.008f, w, 0.010f, 0.012f, rail_col, 5.0f, 0.85f);
		AddRotBox(b, wall_anchor, rot, -w * 0.48f, slab_h * 0.5f + rail_h, d * 0.5f, 0.010f, 0.010f, d, rail_col, 5.0f, 0.85f);
		AddRotBox(b, wall_anchor, rot,  w * 0.48f, slab_h * 0.5f + rail_h, d * 0.5f, 0.010f, 0.010f, d, rail_col, 5.0f, 0.85f);
		for (float px : {-w * 0.48f, 0.0f, w * 0.48f}) {
			AddRotBox(b, wall_anchor, rot, px, slab_h * 0.5f + rail_h * 0.5f, d - 0.008f, 0.010f, rail_h, 0.010f, rail_col, 5.0f, 0.85f);
		}
	}
	if (with_planter) {
		AddRotBox(b, wall_anchor, rot, 0.0f, slab_h * 0.5f + rail_h * 0.65f, d + 0.004f, w * 0.54f, 0.020f, 0.020f, Color(0.66f, 0.34f, 0.22f), 7.0f, 0.0f);
		AddRotBox(b, wall_anchor, rot, 0.0f, slab_h * 0.5f + rail_h * 0.90f, d + 0.004f, w * 0.48f, 0.018f, 0.020f, leaf_col, 3.0f, 0.0f);
	}
}

inline void AddCornerQuoins(MeshData &b, const Vector3 &base_pos, int rot,
	float bw, float bd, float bh, const Color &quoin_col, int tiers = 5)
{
	float step = bh / static_cast<float>(tiers);
	float qw = 0.036f;
	for (int t = 0; t < tiers; t++) {
		float ly = (static_cast<float>(t) + 0.5f) * step;
		float qh = step * 0.56f;
		float lx_ext = (t & 1) ? (qw * 1.35f) : qw;
		float lz_ext = (t & 1) ? qw : (qw * 1.35f);
		for (int sx = -1; sx <= 1; sx += 2) {
			for (int sz = -1; sz <= 1; sz += 2) {
				AddRotBox(b, base_pos, rot, sx * (bw * 0.5f + 0.002f - lx_ext * 0.38f), ly, sz * (bd * 0.5f + 0.002f - lz_ext * 0.38f),
					lx_ext, qh, lz_ext, quoin_col, 7.0f, 0.0f);
			}
		}
	}
}

inline void AddEntrancePorch(MeshData &b, const Vector3 &base_pos, int rot,
	float door_w, float door_h, const Color &door_col, const Color &step_col, const Color &canopy_col,
	bool pitched = false, float canopy_mat = 2.0f, float canopy_det = 0.52f)
{
	// Steps + recessed door leaf + stone lintel + canopy + warm sconce
	AddRotBox(b, base_pos, rot, 0.0f, 0.016f, 0.036f, door_w + 0.08f, 0.032f, 0.072f, step_col, 7.0f, 0.0f);
	AddRotBox(b, base_pos, rot, 0.0f, door_h * 0.5f + 0.02f, 0.006f, door_w, door_h, 0.016f, door_col, 4.0f, 0.72f);
	AddRotBox(b, base_pos, rot, 0.0f, door_h + 0.032f, 0.010f, door_w + 0.04f, 0.022f, 0.024f, step_col, 7.0f, 0.0f);
	// Warm doorway lantern
	AddRotBox(b, base_pos, rot, door_w * 0.66f, door_h * 0.78f, 0.016f, 0.018f, 0.026f, 0.018f, Color(1.0f, 0.90f, 0.58f), 6.0f, 0.90f);
	// Canopy overhang + flanking slim posts
	float cw = door_w + 0.12f;
	float cd = 0.095f;
	float cy = door_h + 0.055f;
	if (pitched) {
		bool r_x = (rot & 1) != 0;
		b.add_pitched_roof(base_pos + RotVecY(0.0f, cy, cd * 0.45f, rot), r_x ? cd : cw, r_x ? cw : cd, 0.052f, r_x, canopy_col, canopy_mat, canopy_det, &step_col, 7.0f, 0.0f);
	} else {
		AddRotBox(b, base_pos, rot, 0.0f, cy + 0.012f, cd * 0.45f, cw, 0.024f, cd, canopy_col, canopy_mat, canopy_det);
	}
	for (float s : {-1.0f, 1.0f}) {
		AddRotBox(b, base_pos, rot, s * (cw * 0.42f), cy * 0.5f + 0.016f, cd * 0.78f, 0.018f, cy - 0.032f, 0.018f, step_col, 7.0f, 0.0f);
	}
}

inline void AddClockMedallion(MeshData &b, const Vector3 &pos, int rot, float size, const Color &frame_col)
{
	AddRotBox(b, pos, rot, 0.0f, 0.0f, 0.0f, size, size, 0.014f, frame_col, 5.0f, 0.85f);
	AddRotBox(b, pos, rot, 0.0f, 0.0f, 0.005f, size * 0.78f, size * 0.78f, 0.010f, Color(0.84f, 0.78f, 0.62f), 6.0f, 0.74f);
	AddRotBox(b, pos, rot, 0.0f, size * 0.14f, 0.011f, 0.008f, size * 0.28f, 0.006f, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.85f);
	AddRotBox(b, pos, rot, size * 0.11f, 0.0f, 0.011f, size * 0.22f, 0.008f, 0.006f, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.85f);
}

inline void AddCrowdDots(MeshData &b, const Vector3 &p0, const Vector3 &p1, float y, int count, uint32_t seed, const Color &team_col)
{
	static constexpr Color kCasual[5] = {
		Color(0.88f, 0.86f, 0.82f), Color(0.24f, 0.30f, 0.42f),
		Color(0.76f, 0.62f, 0.36f), Color(0.58f, 0.22f, 0.28f),
		Color(0.32f, 0.56f, 0.44f),
	};
	int n = std::max(1, count);
	for (int i = 0; i < n; i++) {
		uint32_t h = seed ^ (static_cast<uint32_t>(i) * 2654435761u);
		if ((h & 7U) == 0U) continue; // natural sparse gaps
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
		Vector3 pos = p0.lerp(p1, t);
		pos.y = y + 0.018f;
		Color c = ((h >> 3) % 5U < 2U) ? team_col : kCasual[(h >> 6) % 5U];
		b.add_box(pos, Vector3(0.026f, 0.036f, 0.026f), ShadeCol(c, 0.90f + 0.16f * static_cast<float>(h & 1U)), 0.0f, 0.5f);
	}
}

inline void AddAviationBeacon(MeshData &b, const Vector3 &pos, float size = 0.032f)
{
	float r = size * 0.58f;
	b.add_sphere_tank(pos, r, r, r, 10, Color(1.00f, 0.16f, 0.12f), 6.0f, 0.92f);
}

inline void AddParapetCoping(MeshData &b, const Vector3 &center_top, int rot,
	float w, float d, float wall_h, float wall_t, const Color &col, float mat = 7.0f, float det = 0.0f)
{
	AddRotBox(b, center_top, rot, 0.0f, wall_h * 0.5f,  d * 0.5f - wall_t * 0.5f, w, wall_h, wall_t, col, mat, det);
	AddRotBox(b, center_top, rot, 0.0f, wall_h * 0.5f, -d * 0.5f + wall_t * 0.5f, w, wall_h, wall_t, col, mat, det);
	AddRotBox(b, center_top, rot, -w * 0.5f + wall_t * 0.5f, wall_h * 0.5f, 0.0f, wall_t, wall_h, d - wall_t * 2.0f, col, mat, det);
	AddRotBox(b, center_top, rot,  w * 0.5f - wall_t * 0.5f, wall_h * 0.5f, 0.0f, wall_t, wall_h, d - wall_t * 2.0f, col, mat, det);
}

inline void AddRidgeCap(MeshData &b, const Vector3 &center_base, float w, float d, float ridge_h,
	bool ridge_along_x, int rot, const Color &col)
{
	float len = ridge_along_x ? (w + 0.01f) : (d + 0.01f);
	float sx = ridge_along_x ? len : 0.028f;
	float sz = ridge_along_x ? 0.028f : len;
	AddRotBox(b, center_base, rot, 0.0f, ridge_h + 0.008f, 0.0f, sx, 0.020f, sz, ShadeCol(col, 0.88f), 2.0f, 0.52f);
}

inline void AddDownspout(MeshData &b, const Vector3 &base_pos, int rot, float lx, float lz, float h, const Color &col)
{
	AddRotBox(b, base_pos, rot, lx, h * 0.5f, lz, 0.014f, h, 0.014f, col, 5.0f, 0.85f);
	AddRotBox(b, base_pos, rot, lx, h - 0.012f, lz, 0.026f, 0.018f, 0.026f, ShadeCol(col, 0.82f), 5.0f, 0.85f);
}

inline void AddWindowFlowerBox(MeshData &b, const Vector3 &wall_pos, int rot, float w,
	const Color &box_col, const Color &leaf_col, const Color &bloom_col)
{
	AddRotBox(b, wall_pos, rot, 0.0f, 0.0f, 0.016f, w, 0.022f, 0.030f, box_col, 4.0f, 0.72f);
	AddRotBox(b, wall_pos, rot, 0.0f, 0.016f, 0.018f, w * 0.90f, 0.020f, 0.026f, leaf_col, 3.0f, 0.0f);
	AddRotBox(b, wall_pos, rot, -w * 0.28f, 0.028f, 0.020f, 0.018f, 0.016f, 0.018f, bloom_col, 3.0f, 0.0f);
	AddRotBox(b, wall_pos, rot,  w * 0.28f, 0.028f, 0.020f, 0.018f, 0.016f, 0.018f, Color(0.95f, 0.82f, 0.26f), 3.0f, 0.0f);
}

inline void AddCourtyardPaving(MeshData &b, const Vector3 &origin, int rot, float w, float d,
	const Color &pave_col, const Color &curb_col)
{
	AddRotBox(b, origin, rot, 0.0f, 0.011f, 0.0f, w, 0.022f, d, pave_col, 7.0f, 0.0f);
	AddRotBox(b, origin, rot, 0.0f, 0.016f, d * 0.5f - 0.012f, w, 0.026f, 0.024f, curb_col, 5.0f, 0.12f);
}

inline void AddStreetFurniture(MeshData &b, const Vector3 &base_pos, int rot, int kind,
	const Color &accent, const Color &iron)
{
	if (kind == 0) {
		// Classic postal pillar box
		b.add_box(base_pos + Vector3(0.0f, 0.036f, 0.0f), Vector3(0.028f, 0.072f, 0.028f), accent, 5.0f, 0.25f);
		b.add_box(base_pos + Vector3(0.0f, 0.076f, 0.0f), Vector3(0.034f, 0.012f, 0.034f), ShadeCol(accent, 0.82f), 5.0f, 0.80f);
	} else if (kind == 1) {
		// Twin-hoop steel bicycle rack
		for (float hx : {-0.024f, 0.024f}) {
			AddRotBox(b, base_pos, rot, hx, 0.022f, 0.0f, 0.009f, 0.044f, 0.036f, iron, 5.0f, 0.85f);
		}
		AddRotBox(b, base_pos, rot, 0.0f, 0.008f, 0.0f, 0.076f, 0.012f, 0.042f, Color(0.56f, 0.56f, 0.54f), 5.0f, 0.12f);
	} else {
		// Compact street newsstand / kiosk box
		AddRotBox(b, base_pos, rot, 0.0f, 0.042f, 0.0f, 0.068f, 0.084f, 0.044f, accent, 5.0f, 0.25f);
		AddRotBox(b, base_pos, rot, 0.0f, 0.048f, 0.023f, 0.048f, 0.044f, 0.008f, Color(0.84f, 0.78f, 0.62f), 6.0f, 0.70f);
		AddRotBox(b, base_pos, rot, 0.0f, 0.088f, 0.0f, 0.078f, 0.012f, 0.056f, iron, 5.0f, 0.85f);
	}
}

inline void AddMechanicalBand(MeshData &b, const Vector3 &center, int rot, float w, float d, float h, const Color &col)
{
	AddRotBox(b, center, rot, 0.0f, 0.0f, 0.0f, w + 0.018f, h, d + 0.018f, col, 2.0f, 0.82f);
	AddRotBox(b, center, rot, 0.0f,  h * 0.5f + 0.006f, 0.0f, w + 0.028f, 0.012f, d + 0.028f, ShadeCol(col, 1.18f), 5.0f, 0.85f);
	AddRotBox(b, center, rot, 0.0f, -h * 0.5f - 0.006f, 0.0f, w + 0.028f, 0.012f, d + 0.028f, ShadeCol(col, 0.88f), 5.0f, 0.85f);
}

inline void AddTowerCoolingUnit(MeshData &b, const Vector3 &base_pos, int rot, float sx, float sy, float sz,
	const Color &shell, const Color &steel)
{
	AddRotBox(b, base_pos, rot, 0.0f, sy * 0.5f, 0.0f, sx, sy, sz, shell, 5.0f, 0.12f);
	AddRotBox(b, base_pos, rot, 0.0f, sy * 0.52f, sz * 0.5f + 0.004f, sx * 0.82f, sy * 0.54f, 0.008f, ShadeCol(steel, 0.68f), 2.0f, 0.82f);
	b.add_prism_cone(base_pos + Vector3(0.0f, sy, 0.0f), std::min(sx, sz) * 0.34f, std::min(sx, sz) * 0.28f, 0.032f, 8, steel, 5.0f, 0.85f);
}

inline void AddRoofPergola(MeshData &b, const Vector3 &base_pos, int rot, float w, float d, float h,
	const Color &wood, const Color &leaf_col)
{
	for (float sx : {-w * 0.44f, w * 0.44f}) {
		for (float sz : {-d * 0.44f, d * 0.44f}) {
			AddRotBox(b, base_pos, rot, sx, h * 0.5f, sz, 0.016f, h, 0.016f, wood, 4.0f, 0.72f);
		}
	}
	for (int i = 0; i < 3; i++) {
		float lz = -d * 0.34f + d * 0.34f * static_cast<float>(i);
		AddRotBox(b, base_pos, rot, 0.0f, h + 0.008f, lz, w, 0.014f, 0.022f, ShadeCol(wood, 1.08f), 4.0f, 0.72f);
	}
	AddRotBox(b, base_pos, rot, w * 0.20f, h + 0.018f, 0.0f, w * 0.36f, 0.020f, d * 0.72f, leaf_col, 3.0f, 0.0f);
}

} // namespace HouseDetail3D

inline void AddStadium2x2Quadrant(MeshData &b, const Godot3DTileData &td, const Vector3 &tile_center, int tx, int ty)
{
	const int sub_x = td.dir & 1;
	const int sub_y = (td.dir >> 1) & 1;
	const float qx = sub_x ? 1.0f : -1.0f;
	const float qz = sub_y ? 1.0f : -1.0f;
	const int ntx = tx - sub_x;
	const int nty = ty - sub_y;
	const Vector3 c22 = tile_center + Vector3(-qx * 0.5f, 0.0f, -qz * 0.5f);
	const uint32_t m_rnd = HashTileCoord(ntx, nty, td.house_style);
	const uint32_t q_rnd = HashTileCoord(tx, ty, td.house_style + 17U);
	const uint8_t design = Godot3DSelectHouseDesign(Godot3DHouseKind::Stadium, td.extra_id, td.house_era, td.house_style, ntx, nty);

	auto qpt = [&](float lx, float ly, float lz) -> Vector3 {
		return c22 + Vector3(qx * lx, ly, qz * lz);
	};
	auto add_qbox = [&](float lx0, float lx1, float ly0, float ly1, float lz0, float lz1,
		const Color &col, float mat = 0.0f, float det = 0.0f)
	{
		float x0 = std::min(qx * lx0, qx * lx1);
		float x1 = std::max(qx * lx0, qx * lx1);
		float z0 = std::min(qz * lz0, qz * lz1);
		float z1 = std::max(qz * lz0, qz * lz1);
		float y0 = std::min(ly0, ly1);
		float y1 = std::max(ly0, ly1);
		if (x1 - x0 < 0.002f || y1 - y0 < 0.002f || z1 - z0 < 0.002f) return;
		b.add_box(c22 + Vector3(0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * (z0 + z1)),
			Vector3(x1 - x0, y1 - y0, z1 - z0), col, mat, det);
	};

	const Color pitch_a(0.16f, 0.52f, 0.18f);
	const Color pitch_b(0.20f, 0.58f, 0.21f);
	const Color chalk(0.95f, 0.96f, 0.94f);
	const Color conc(0.68f, 0.68f, 0.67f);
	const Color dark_conc(0.46f, 0.47f, 0.48f);
	const Color steel(0.40f, 0.43f, 0.48f);
	const Color silver(0.68f, 0.72f, 0.78f);
	const Color lamp_glow(0.80f, 0.74f, 0.50f);
	const Color banner_gold(0.86f, 0.66f, 0.16f);

	static constexpr Color kTeamColors[4] = {
		Color(0.16f, 0.36f, 0.72f),
		Color(0.72f, 0.18f, 0.18f),
		Color(0.16f, 0.48f, 0.28f),
		Color(0.74f, 0.52f, 0.14f),
	};
	Color team_col = kTeamColors[(m_rnd >> 2) & 3U];
	Color ad_alt = (team_col.r > 0.5f) ? Color(0.92f, 0.78f, 0.20f) : Color(0.88f, 0.28f, 0.22f);

	auto add_striped_pitch = [&](float px, float pz, bool draw_goals) {
		for (int s = 0; s < 3; s++) {
			float sx0 = static_cast<float>(s) * (px / 3.0f);
			float sx1 = static_cast<float>(s + 1) * (px / 3.0f);
			add_qbox(sx0, sx1, 0.005f, 0.024f, 0.0f, pz, ((s + sub_x) & 1) ? pitch_a : pitch_b, 0.0f, 0.55f);
		}
		// Touchline, goal line, halfway line, center circle quadrant arc, penalty box
		add_qbox(0.0f, px, 0.024f, 0.030f, pz - 0.022f, pz, chalk, 5.0f, 0.0f);
		add_qbox(px - 0.022f, px, 0.024f, 0.030f, 0.0f, pz, chalk, 5.0f, 0.0f);
		add_qbox(0.0f, 0.016f, 0.024f, 0.030f, 0.0f, pz - 0.022f, chalk, 5.0f, 0.0f);
		for (int k = 0; k < 3; k++) {
			float a = (0.5f * kPi) * (static_cast<float>(k) + 0.5f) / 3.0f;
			add_qbox(std::cos(a) * 0.11f - 0.014f, std::cos(a) * 0.11f + 0.014f,
				0.024f, 0.030f, std::sin(a) * 0.11f - 0.014f, std::sin(a) * 0.11f + 0.014f, chalk, 5.0f, 0.0f);
		}
		add_qbox(px - 0.16f, px - 0.14f, 0.024f, 0.030f, 0.0f, pz * 0.52f, chalk, 5.0f, 0.0f);
		add_qbox(px - 0.16f, px - 0.022f, 0.024f, 0.030f, pz * 0.50f, pz * 0.525f, chalk, 5.0f, 0.0f);
		// Small advertising hoarding boards along touchline
		for (int k = 0; k < 3; k++) {
			float ax0 = static_cast<float>(k) * (px / 3.0f) + 0.01f;
			float ax1 = ax0 + (px / 3.0f) - 0.02f;
			add_qbox(ax0, ax1, 0.024f, 0.056f, pz + 0.008f, pz + 0.024f, (k & 1) ? ad_alt : team_col, 5.0f, 0.25f);
		}
		// Corner flag post
		Vector3 cf = qpt(px - 0.012f, 0.026f, pz - 0.012f);
		b.add_box(cf + Vector3(0.0f, 0.032f, 0.0f), Vector3(0.008f, 0.064f, 0.008f), silver, 5.0f, 0.85f);
		b.add_box(cf + Vector3(-qx * 0.014f, 0.054f, 0.0f), Vector3(0.026f, 0.016f, 0.006f), banner_gold, 2.0f, 0.20f);
		if (draw_goals && sub_y == 0) {
			Vector3 g_l = c22 + Vector3(qx * (px - 0.025f), 0.025f, -0.10f);
			Vector3 g_r = c22 + Vector3(qx * (px - 0.025f), 0.025f,  0.10f);
			Vector3 gt_l = g_l + Vector3(0, 0.09f, 0);
			Vector3 gt_r = g_r + Vector3(0, 0.09f, 0);
			Vector3 gb_l = g_l + Vector3(qx * 0.050f, 0.0f, 0.0f);
			Vector3 gb_r = g_r + Vector3(qx * 0.050f, 0.0f, 0.0f);
			HouseDetail3D::AddClosedBeam(b, g_l, gt_l, 0.016f, 0.016f, chalk, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, g_r, gt_r, 0.016f, 0.016f, chalk, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, gt_l, gt_r, 0.016f, 0.016f, chalk, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, gt_l, gb_l, 0.010f, 0.010f, silver, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, gt_r, gb_r, 0.010f, 0.010f, silver, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, gb_l, gb_r, 0.010f, 0.010f, silver, 5.0f, 0.8f);
		}
	};

	if (design == 0) {
		// Design 0: Classic Brick Football Ground (brick perimeter, stepped terraces, crowd dots, gabled roofs, 4 lattice floodlights, scoreboard)
		add_striped_pitch(0.54f, 0.43f, true);
		Color brick(0.60f, 0.31f, 0.23f);
		Color terrace_bench(0.56f, 0.42f, 0.28f);
		Color roof_slate(0.28f, 0.31f, 0.36f);

		// Team dugout canopy on north touchline
		if (sub_y == 0) {
			add_qbox(0.08f, 0.26f, 0.024f, 0.068f, 0.435f, 0.470f, Color(0.24f, 0.28f, 0.34f), 5.0f, 0.8f);
			add_qbox(0.08f, 0.26f, 0.068f, 0.076f, 0.432f, 0.474f, team_col, 2.0f, 0.20f);
		}

		for (int t = 0; t < 3; t++) {
			float h = 0.08f + static_cast<float>(t) * 0.085f;
			float zo0 = 0.45f + static_cast<float>(t) * 0.13f;
			float zo1 = zo0 + 0.13f;
			float xo0 = 0.56f + static_cast<float>(t) * 0.11f;
			float xo1 = xo0 + 0.11f;
			add_qbox(0.0f, 0.56f + static_cast<float>(t) * 0.11f, 0.0f, h, zo0, zo1, (t & 1) ? terrace_bench : conc, (t & 1) ? 4.0f : 5.0f, (t & 1) ? 0.7f : 0.1f);
			add_qbox(xo0, xo1, 0.0f, h, 0.0f, zo0, (t & 1) ? terrace_bench : conc, (t & 1) ? 4.0f : 5.0f, (t & 1) ? 0.7f : 0.1f);
			// Lively spectator crowd dots along terrace tiers
			HouseDetail3D::AddCrowdDots(b, qpt(0.06f, h, zo0 + 0.065f), qpt(0.52f, h, zo0 + 0.065f), h, 7, q_rnd + t * 31U, team_col);
			HouseDetail3D::AddCrowdDots(b, qpt(xo0 + 0.055f, h, 0.06f), qpt(xo0 + 0.055f, h, zo0 - 0.05f), h, 5, q_rnd + 99U + t * 17U, team_col);
		}

		add_qbox(0.0f, 0.90f, 0.0f, 0.28f, 0.84f, 0.92f, brick, 0.0f, 0.15f);
		add_qbox(0.86f, 0.94f, 0.0f, 0.28f, 0.0f, 0.84f, brick, 0.0f, 0.15f);
		// Stone coping cap along top of perimeter brick walls
		add_qbox(0.0f, 0.91f, 0.28f, 0.305f, 0.83f, 0.93f, Color(0.76f, 0.73f, 0.68f), 7.0f, 0.0f);
		add_qbox(0.85f, 0.95f, 0.28f, 0.305f, 0.0f, 0.85f, Color(0.76f, 0.73f, 0.68f), 7.0f, 0.0f);
		add_qbox(0.84f, 0.96f, 0.0f, 0.33f, 0.82f, 0.94f, Color(0.76f, 0.73f, 0.68f), 7.0f, 0.0f);
		// Exterior turnstile booth + club pennant
		add_qbox(0.18f, 0.34f, 0.0f, 0.14f, 0.91f, 0.96f, Color(0.26f, 0.28f, 0.32f), 5.0f, 0.8f);
		add_qbox(0.21f, 0.31f, 0.05f, 0.11f, 0.955f, 0.968f, Color(0.68f, 0.54f, 0.26f), 6.0f, 0.78f);

		for (float px : {0.15f, 0.52f}) {
			add_qbox(px - 0.025f, px + 0.025f, 0.08f, 0.41f, 0.47f, 0.52f, steel, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, qpt(px, 0.39f, 0.495f), qpt(px, 0.41f, 0.86f), 0.022f, 0.022f, steel, 5.0f, 0.8f);
		}
		b.add_pitched_roof(c22 + Vector3(qx * 0.38f, 0.40f, qz * 0.68f), 0.76f, 0.46f, 0.14f, true, roof_slate, 2.0f, 0.78f, &team_col, 0.0f, 0.4f);
		// Roof ridge team banner cap
		add_qbox(0.0f, 0.75f, 0.53f, 0.555f, 0.665f, 0.695f, team_col, 5.0f, 0.25f);

		if (sub_x == 0 && sub_y == 0) {
			Vector3 sb_c = c22 + Vector3(qx * 0.82f, 0.44f, 0.0f);
			b.add_box(sb_c + Vector3(0, -0.10f, -0.22f), Vector3(0.05f, 0.22f, 0.05f), steel, 5.0f, 0.8f);
			b.add_box(sb_c + Vector3(0, -0.10f,  0.22f), Vector3(0.05f, 0.22f, 0.05f), steel, 5.0f, 0.8f);
			b.add_box(sb_c, Vector3(0.06f, 0.22f, 0.64f), Color(0.14f, 0.24f, 0.18f), 5.0f, 0.2f);
			b.add_box(sb_c + Vector3(0.0f, 0.125f, 0.0f), Vector3(0.075f, 0.03f, 0.68f), steel, 5.0f, 0.8f);
			b.add_box(sb_c + Vector3(0.036f, 0.02f, -0.14f), Vector3(0.015f, 0.09f, 0.18f), Color(0.76f, 0.66f, 0.36f), 6.0f, 0.78f);
			b.add_box(sb_c + Vector3(0.036f, 0.02f,  0.14f), Vector3(0.015f, 0.09f, 0.18f), Color(0.76f, 0.66f, 0.36f), 6.0f, 0.78f);
			b.add_box(sb_c + Vector3(0.038f, -0.05f, 0.0f), Vector3(0.012f, 0.025f, 0.44f), banner_gold, 6.0f, 0.78f);
		}

		// 4-corner lattice floodlight tower with closed 6-face beams, X-bracing, multi-lamp head & aviation beacon
		Vector3 tower_base = qpt(0.84f, 0.28f, 0.82f);
		Vector3 tower_top = qpt(0.76f, 0.96f, 0.74f);
		HouseDetail3D::AddClosedBeam(b, tower_base + Vector3(-0.04f, 0, -0.04f), tower_top + Vector3(-0.02f, 0, -0.02f), 0.028f, 0.028f, steel, 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, tower_base + Vector3( 0.04f, 0,  0.04f), tower_top + Vector3( 0.02f, 0,  0.02f), 0.028f, 0.028f, steel, 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, tower_base + Vector3(-0.04f, 0,  0.04f), tower_top + Vector3(-0.02f, 0,  0.02f), 0.022f, 0.022f, steel, 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, tower_base + Vector3( 0.04f, 0, -0.04f), tower_top + Vector3( 0.02f, 0, -0.02f), 0.022f, 0.022f, steel, 5.0f, 0.8f);
		for (int br = 1; br <= 2; br++) {
			float f = static_cast<float>(br) / 3.0f;
			Vector3 m = tower_base.lerp(tower_top, f);
			b.add_box(m, Vector3(0.08f, 0.016f, 0.08f), steel, 5.0f, 0.8f);
		}
		b.add_box(tower_top, Vector3(0.18f, 0.13f, 0.18f), steel, 5.0f, 0.8f);
		b.add_box(tower_top + Vector3(-qx * 0.06f, 0.025f, -qz * 0.06f), Vector3(0.13f, 0.042f, 0.13f), lamp_glow, 6.0f, 0.92f);
		b.add_box(tower_top + Vector3(-qx * 0.06f, -0.032f, -qz * 0.06f), Vector3(0.13f, 0.042f, 0.13f), lamp_glow, 6.0f, 0.92f);
		HouseDetail3D::AddAviationBeacon(b, tower_top + Vector3(0.0f, 0.085f, 0.0f), 0.028f);

	} else if (design == 1) {
		// Design 1: Classic Stone Athletics & Olympic Oval
		Color track_red(0.68f, 0.30f, 0.22f);
		Color limestone(0.82f, 0.77f, 0.66f);
		Color stone_dark(0.66f, 0.61f, 0.52f);

		add_qbox(0.0f, 0.42f, 0.005f, 0.024f, 0.0f, 0.34f, pitch_a, 0.0f, 0.55f);
		add_qbox(0.42f, 0.58f, 0.008f, 0.026f, 0.0f, 0.46f, track_red, 0.0f, 0.42f);
		add_qbox(0.0f, 0.42f, 0.008f, 0.026f, 0.34f, 0.48f, track_red, 0.0f, 0.42f);
		// Running lane stripes
		add_qbox(0.42f, 0.435f, 0.026f, 0.031f, 0.0f, 0.35f, chalk, 5.0f, 0.0f);
		add_qbox(0.50f, 0.512f, 0.026f, 0.031f, 0.0f, 0.40f, chalk, 5.0f, 0.0f);
		add_qbox(0.0f, 0.435f, 0.026f, 0.031f, 0.34f, 0.355f, chalk, 5.0f, 0.0f);
		add_qbox(0.0f, 0.50f, 0.026f, 0.031f, 0.405f, 0.417f, chalk, 5.0f, 0.0f);

		constexpr int kSegs = 6;
		for (int i = 0; i < kSegs; i++) {
			float a = (0.5f * kPi) * (static_cast<float>(i) + 0.5f) / static_cast<float>(kSegs);
			float ca = std::cos(a), sa = std::sin(a);
			for (int r = 0; r < 3; r++) {
				float rx = 0.63f + static_cast<float>(r) * 0.11f;
				float rz = 0.53f + static_cast<float>(r) * 0.12f;
				float h = 0.09f + static_cast<float>(r) * 0.09f;
				b.add_box(qpt(ca * rx, h * 0.5f, sa * rz), Vector3(0.24f, h, 0.24f),
					(r == 1) ? team_col.lerp(stone_dark, 0.55f) : stone_dark, (r == 1) ? 0.0f : 7.0f, 0.2f);
				if (r == 2) {
					HouseDetail3D::AddCrowdDots(b, qpt(ca * (rx - 0.05f), h, sa * (rz - 0.05f)),
						qpt(ca * (rx + 0.05f), h, sa * (rz + 0.05f)), h, 3, q_rnd + i * 29U, team_col);
				}
			}
			Vector3 pier = qpt(ca * 0.90f, 0.21f, sa * 0.84f);
			b.add_box(pier, Vector3(0.11f, 0.42f, 0.11f), limestone, 7.0f, 0.0f);
			b.add_box(pier + Vector3(0, 0.22f, 0), Vector3(0.17f, 0.05f, 0.17f), ShadeCol(limestone, 1.05f), 7.0f, 0.0f);
			b.add_box(pier + Vector3(0, 0.26f, 0), Vector3(0.06f, 0.04f, 0.06f), banner_gold, 5.0f, 0.85f);
		}
		if (sub_y == 0) {
			add_qbox(0.02f, 0.56f, 0.32f, 0.49f, 0.66f, 0.84f, limestone, 7.0f, 0.0f);
			b.add_pitched_roof(qpt(0.29f, 0.49f, 0.75f), 0.58f, 0.24f, 0.09f, true, Color(0.28f, 0.46f, 0.40f), 2.0f, 0.52f);
		}
		// Olympic cauldron brazier at one corner, flagpoles on others
		if (sub_x == 1 && sub_y == 0) {
			Vector3 br = qpt(0.84f, 0.42f, 0.80f);
			b.add_prism_cone(br, 0.07f, 0.05f, 0.14f, 8, limestone, 7.0f, 0.0f);
			b.add_prism_cone(br + Vector3(0.0f, 0.14f, 0.0f), 0.08f, 0.03f, 0.06f, 8, Color(0.28f, 0.26f, 0.24f), 5.0f, 0.85f);
			b.add_box(br + Vector3(0.0f, 0.22f, 0.0f), Vector3(0.06f, 0.08f, 0.06f), Color(1.00f, 0.62f, 0.16f), 6.0f, 0.92f);
		} else {
			Vector3 fp = qpt(0.84f, 0.42f, 0.80f);
			b.add_box(fp + Vector3(0, 0.18f, 0), Vector3(0.022f, 0.36f, 0.022f), silver, 5.0f, 0.8f);
			b.add_box(fp + Vector3(-qx * 0.06f, 0.32f, 0), Vector3(0.11f, 0.06f, 0.015f), team_col, 2.0f, 0.20f);
			b.add_box(fp + Vector3(-qx * 0.06f, 0.24f, 0), Vector3(0.09f, 0.05f, 0.015f), ad_alt, 2.0f, 0.20f);
		}

	} else if (design == 2) {
		// Design 2: Mid-Century Concrete Cantilevered Bowl
		add_striped_pitch(0.53f, 0.42f, true);

		add_qbox(0.0f, 0.62f, 0.0f, 0.13f, 0.44f, 0.60f, conc, 5.0f, 0.1f);
		add_qbox(0.55f, 0.68f, 0.0f, 0.13f, 0.0f, 0.46f, conc, 5.0f, 0.1f);
		add_qbox(0.0f, 0.64f, 0.13f, 0.16f, 0.47f, 0.60f, team_col, 0.0f, 0.45f);
		add_qbox(0.57f, 0.68f, 0.13f, 0.16f, 0.0f, 0.49f, team_col, 0.0f, 0.45f);
		HouseDetail3D::AddCrowdDots(b, qpt(0.06f, 0.16f, 0.54f), qpt(0.56f, 0.16f, 0.54f), 0.16f, 8, q_rnd + 11U, team_col);
		HouseDetail3D::AddCrowdDots(b, qpt(0.62f, 0.16f, 0.06f), qpt(0.62f, 0.16f, 0.42f), 0.16f, 5, q_rnd + 23U, team_col);

		add_qbox(0.0f, 0.88f, 0.0f, 0.30f, 0.60f, 0.88f, dark_conc, 5.0f, 0.1f);
		add_qbox(0.68f, 0.90f, 0.0f, 0.30f, 0.0f, 0.64f, dark_conc, 5.0f, 0.1f);
		add_qbox(0.0f, 0.86f, 0.30f, 0.34f, 0.62f, 0.86f, ShadeCol(team_col, 1.08f), 0.0f, 0.45f);
		add_qbox(0.68f, 0.88f, 0.30f, 0.34f, 0.0f, 0.64f, ShadeCol(team_col, 1.08f), 0.0f, 0.45f);
		HouseDetail3D::AddCrowdDots(b, qpt(0.06f, 0.34f, 0.72f), qpt(0.76f, 0.34f, 0.72f), 0.34f, 9, q_rnd + 41U, team_col);
		HouseDetail3D::AddCrowdDots(b, qpt(0.78f, 0.34f, 0.06f), qpt(0.78f, 0.34f, 0.56f), 0.34f, 6, q_rnd + 53U, team_col);
		add_qbox(0.84f, 0.93f, 0.0f, 0.38f, 0.82f, 0.91f, conc, 5.0f, 0.1f);

		HouseDetail3D::AddClosedBeam(b, qpt(0.0f, 0.56f, 0.91f), qpt(0.72f, 0.56f, 0.91f), 0.10f, 0.04f, silver, 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, qpt(0.91f, 0.56f, 0.0f), qpt(0.91f, 0.56f, 0.72f), 0.10f, 0.04f, silver, 5.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, qpt(0.36f, 0.56f, 0.91f), qpt(0.36f, 0.48f, 0.42f), 0.72f, 0.04f, silver, 2.0f, 0.8f);
		HouseDetail3D::AddClosedBeam(b, qpt(0.91f, 0.56f, 0.36f), qpt(0.52f, 0.48f, 0.36f), 0.72f, 0.04f, silver, 2.0f, 0.8f);
		// Mid-century angled steel fascia lights & cable stays
		for (float rpos : {0.18f, 0.54f}) {
			HouseDetail3D::AddClosedBeam(b, qpt(rpos, 0.36f, 0.90f), qpt(rpos, 0.59f, 0.90f), 0.05f, 0.05f, conc, 5.0f, 0.2f);
			HouseDetail3D::AddClosedBeam(b, qpt(rpos, 0.59f, 0.90f), qpt(rpos, 0.50f, 0.44f), 0.04f, 0.04f, team_col, 5.0f, 0.8f);
			HouseDetail3D::AddClosedBeam(b, qpt(rpos, 0.59f, 0.90f), qpt(rpos, 0.48f, 0.62f), 0.015f, 0.015f, silver, 5.0f, 0.85f);
		}
		// Concrete cantilever floodlight pylon (closed 6-face beam!) + bank + red beacon
		Vector3 py_b = qpt(0.88f, 0.36f, 0.86f);
		Vector3 py_t = qpt(0.80f, 1.02f, 0.78f);
		HouseDetail3D::AddClosedBeam(b, py_b, py_t, 0.095f, 0.095f, conc, 5.0f, 0.1f);
		b.add_box(py_t + Vector3(0.0f, 0.04f, 0.0f), Vector3(0.24f, 0.14f, 0.16f), steel, 5.0f, 0.85f);
		b.add_box(py_t + Vector3(-qx * 0.02f, 0.04f, -qz * 0.03f), Vector3(0.20f, 0.11f, 0.14f), lamp_glow, 6.0f, 0.82f);
		HouseDetail3D::AddAviationBeacon(b, py_t + Vector3(0.0f, 0.13f, 0.0f), 0.030f);
		if (sub_x == 1 && sub_y == 0) {
			Vector3 sb = c22 + Vector3(qx * 0.86f, 0.62f, 0.0f);
			b.add_box(sb + Vector3(0, -0.15f, -0.20f), Vector3(0.05f, 0.18f, 0.05f), steel, 5.0f, 0.8f);
			b.add_box(sb + Vector3(0, -0.15f,  0.20f), Vector3(0.05f, 0.18f, 0.05f), steel, 5.0f, 0.8f);
			b.add_box(sb, Vector3(0.08f, 0.22f, 0.58f), Color(0.12f, 0.13f, 0.16f), 5.0f, 0.8f);
			b.add_box(sb + Vector3(-qx * 0.046f, 0.02f, 0.0f), Vector3(0.015f, 0.12f, 0.46f), Color(0.95f, 0.58f, 0.16f), 6.0f, 0.9f);
		}

	} else {
		// Design 3: Contemporary Sculpted Ring Arena
		add_striped_pitch(0.52f, 0.42f, true);
		Color shell(0.90f, 0.91f, 0.93f);
		Color seat_navy(0.18f, 0.28f, 0.48f);

		add_qbox(0.0f, 0.74f, 0.0f, 0.18f, 0.43f, 0.68f, seat_navy, 0.0f, 0.45f);
		add_qbox(0.54f, 0.76f, 0.0f, 0.18f, 0.0f, 0.46f, seat_navy, 0.0f, 0.45f);
		HouseDetail3D::AddCrowdDots(b, qpt(0.06f, 0.18f, 0.52f), qpt(0.64f, 0.18f, 0.52f), 0.18f, 9, q_rnd + 7U, team_col);
		HouseDetail3D::AddCrowdDots(b, qpt(0.62f, 0.18f, 0.06f), qpt(0.62f, 0.18f, 0.40f), 0.18f, 6, q_rnd + 19U, team_col);

		constexpr int kArcs = 8;
		for (int i = 0; i < kArcs; i++) {
			float a = (0.5f * kPi) * (static_cast<float>(i) + 0.5f) / static_cast<float>(kArcs);
			float ca = std::cos(a), sa = std::sin(a);
			Vector3 rim_b = qpt(ca * 0.86f, 0.22f, sa * 0.82f);
			Vector3 inner_r = qpt(ca * 0.52f, 0.48f, sa * 0.46f);
			Vector3 outer_t = qpt(ca * 0.88f, 0.43f, sa * 0.84f);
			b.add_box(rim_b, Vector3(0.26f, 0.44f, 0.26f), shell, 5.0f, 0.2f);
			b.add_box(qpt(ca * 0.90f, 0.30f, sa * 0.86f), Vector3(0.24f, 0.07f, 0.24f), team_col, 6.0f, 0.8f);
			b.add_box(qpt(ca * 0.88f, 0.12f, sa * 0.84f), Vector3(0.20f, 0.06f, 0.20f), Color(0.24f, 0.36f, 0.50f), 6.0f, 0.22f);
			HouseDetail3D::AddClosedBeam(b, outer_t, inner_r, 0.24f, 0.045f, Color(0.84f, 0.90f, 0.96f), 6.0f, 0.18f);
			HouseDetail3D::AddClosedBeam(b, outer_t + Vector3(0.0f, 0.03f, 0.0f), inner_r + Vector3(0.0f, 0.03f, 0.0f), 0.030f, 0.030f, silver, 5.0f, 0.85f);
			b.add_box(inner_r + Vector3(0, -0.02f, 0), Vector3(0.18f, 0.035f, 0.18f), lamp_glow, 6.0f, 0.9f);
		}
		// Modern arena plaza lamp & team banner on outer corner
		HouseDetail3D::AddLampPost(b, qpt(0.92f, 0.0f, 0.92f), 0.16f, steel, lamp_glow);
		b.add_box(qpt(0.82f, 0.44f, 0.80f), Vector3(0.022f, 0.18f, 0.022f), silver, 5.0f, 0.85f);
		b.add_box(qpt(0.76f, 0.50f, 0.80f), Vector3(0.10f, 0.055f, 0.012f), team_col, 2.0f, 0.20f);
		if (sub_x == 0) {
			b.add_box(qpt(0.18f, 0.41f, 0.42f), Vector3(0.26f, 0.08f, 0.05f), Color(0.10f, 0.12f, 0.16f), 5.0f, 0.8f);
			b.add_box(qpt(0.18f, 0.41f, 0.39f), Vector3(0.22f, 0.05f, 0.015f), lamp_glow, 6.0f, 0.9f);
		}
	}
}

inline void AddShoppingMall2x2Quadrant(MeshData &b, const Godot3DTileData &td, const Vector3 &tile_center, int tx, int ty)
{
	const int sub_x = td.dir & 1;
	const int sub_y = (td.dir >> 1) & 1;
	const float qx = sub_x ? 1.0f : -1.0f;
	const float qz = sub_y ? 1.0f : -1.0f;
	const int ntx = tx - sub_x;
	const int nty = ty - sub_y;
	const Vector3 c22 = tile_center + Vector3(-qx * 0.5f, 0.0f, -qz * 0.5f);
	const uint8_t era = td.house_era;
	const uint8_t design = Godot3DSelectHouseDesign(Godot3DHouseKind::ShoppingMall, td.extra_id, era, td.house_style, ntx, nty);

	auto qpt = [&](float lx, float ly, float lz) -> Vector3 {
		return c22 + Vector3(qx * lx, ly, qz * lz);
	};
	auto add_qbox = [&](float lx0, float lx1, float ly0, float ly1, float lz0, float lz1,
		const Color &col, float mat = 0.0f, float det = 0.0f)
	{
		float x0 = std::min(qx * lx0, qx * lx1);
		float x1 = std::max(qx * lx0, qx * lx1);
		float z0 = std::min(qz * lz0, qz * lz1);
		float z1 = std::max(qz * lz0, qz * lz1);
		b.add_box(c22 + Vector3(0.5f * (x0 + x1), 0.5f * (ly0 + ly1), 0.5f * (z0 + z1)),
			Vector3(x1 - x0, ly1 - ly0, z1 - z0), col, mat, det);
	};

	const Color mall_wall = (design == 2) ? Color(0.88f, 0.80f, 0.68f) : Color(0.84f, 0.81f, 0.75f);
	const Color trim(0.32f, 0.36f, 0.42f);
	const Color glass(0.34f, 0.62f, 0.80f);
	const Color silver(0.82f, 0.84f, 0.88f);
	const Color cream_stripe(0.95f, 0.92f, 0.86f);
	const Color warm_glow(0.76f, 0.64f, 0.36f);
	static constexpr Color kAwnings[4] = {
		Color(0.82f, 0.22f, 0.20f), Color(0.18f, 0.48f, 0.78f),
		Color(0.88f, 0.58f, 0.14f), Color(0.20f, 0.58f, 0.38f),
	};

	if (design == 0) {
		// Design 0: Central Glass Pyramid Atrium Shopping Center
		add_qbox(0.0f, 0.88f, 0.0f, 0.34f, 0.0f, 0.88f, mall_wall, 0.0f, 0.48f);
		add_qbox(0.0f, 0.90f, 0.34f, 0.39f, 0.0f, 0.90f, trim, 5.0f, 0.8f);
		// Perimeter roof parapet wall coping
		add_qbox(0.0f, 0.89f, 0.39f, 0.43f, 0.85f, 0.89f, Color(0.76f, 0.74f, 0.70f), 7.0f, 0.0f);
		add_qbox(0.85f, 0.89f, 0.39f, 0.43f, 0.0f, 0.85f, Color(0.76f, 0.74f, 0.70f), 7.0f, 0.0f);
		// Corner pilasters
		add_qbox(0.84f, 0.90f, 0.0f, 0.36f, 0.84f, 0.90f, Color(0.74f, 0.71f, 0.65f), 7.0f, 0.0f);
		// Stepped glass atrium pyramid + crisp structural corner rib
		add_qbox(0.0f, 0.44f, 0.39f, 0.50f, 0.0f, 0.44f, trim, 5.0f, 0.8f);
		add_qbox(0.0f, 0.38f, 0.50f, 0.66f, 0.0f, 0.38f, glass, 6.0f, 0.2f);
		add_qbox(0.0f, 0.20f, 0.66f, 0.76f, 0.0f, 0.20f, ShadeCol(glass, 1.08f), 6.0f, 0.2f);
		HouseDetail3D::AddClosedBeam(b, qpt(0.42f, 0.48f, 0.42f), qpt(0.02f, 0.77f, 0.02f), 0.025f, 0.025f, silver, 5.0f, 0.85f);
		// Glowing ground shopfronts + striped awnings + fascia sign band
		add_qbox(0.15f, 0.80f, 0.04f, 0.20f, 0.87f, 0.90f, warm_glow, 6.0f, 0.76f);
		add_qbox(0.87f, 0.90f, 0.04f, 0.20f, 0.15f, 0.80f, warm_glow, 6.0f, 0.76f);
		const Color &aw_z = kAwnings[(sub_x * 2 + sub_y) & 3];
		const Color &aw_x = kAwnings[(sub_x + sub_y * 2 + 1) & 3];
		HouseDetail3D::AddSlopedAwning(b, qpt(0.46f, 0.26f, 0.88f), sub_y ? 0 : 2, 0.54f, 0.085f, 0.036f, aw_z, cream_stripe, 5, false);
		HouseDetail3D::AddSlopedAwning(b, qpt(0.88f, 0.26f, 0.46f), sub_x ? 3 : 1, 0.54f, 0.085f, 0.036f, aw_x, cream_stripe, 5, false);
		// Rooftop HVAC + modern solar array
		HouseDetail3D::AddRoofUnitHVAC(b, qpt(0.64f, 0.39f, 0.64f), 0, 0.20f, 0.08f, 0.18f, Color(0.68f, 0.70f, 0.72f), trim);
		if (era >= 3) {
			HouseDetail3D::AddRoofSolarArray(b, qpt(0.64f, 0.39f, 0.28f), 0, 0.24f, 0.22f, 2, silver);
		}
		// Plaza corner planter & lamp post
		HouseDetail3D::AddPlanterBox(b, qpt(0.92f, 0.0f, 0.92f), 0, 0.09f, 0.04f, 0.09f, Color(0.70f, 0.68f, 0.62f), Color(0.20f, 0.52f, 0.18f), true);
		HouseDetail3D::AddLampPost(b, qpt(0.16f, 0.0f, 0.95f), 0.15f, trim, warm_glow);
	} else if (design == 1) {
		// Design 1: Twin Cross-Axis Barrel-Vault Glass Galleria Mall
		add_qbox(0.0f, 0.86f, 0.0f, 0.30f, 0.0f, 0.86f, Color(0.76f, 0.78f, 0.82f), 5.0f, 0.2f);
		add_qbox(0.0f, 0.88f, 0.30f, 0.35f, 0.0f, 0.88f, Color(0.22f, 0.46f, 0.72f), 5.0f, 0.8f);
		// Glazed cross-galleria vaults running along X and Z axes + structural ribs
		add_qbox(0.0f, 0.84f, 0.35f, 0.50f, 0.0f, 0.22f, glass, 6.0f, 0.2f);
		add_qbox(0.0f, 0.22f, 0.35f, 0.50f, 0.0f, 0.84f, glass, 6.0f, 0.2f);
		add_qbox(0.0f, 0.28f, 0.50f, 0.62f, 0.0f, 0.28f, ShadeCol(glass, 1.1f), 6.0f, 0.2f);
		for (float rx : {0.36f, 0.62f, 0.83f}) {
			add_qbox(rx - 0.015f, rx + 0.015f, 0.35f, 0.515f, 0.0f, 0.235f, silver, 5.0f, 0.85f);
			add_qbox(0.0f, 0.235f, 0.35f, 0.515f, rx - 0.015f, rx + 0.015f, silver, 5.0f, 0.85f);
		}
		// Corner anchor pavilions + HVAC/solar
		add_qbox(0.46f, 0.84f, 0.35f, 0.46f, 0.46f, 0.84f, Color(0.58f, 0.60f, 0.64f), 5.0f, 0.8f);
		HouseDetail3D::AddRoofUnitHVAC(b, qpt(0.65f, 0.46f, 0.65f), 0, 0.16f, 0.06f, 0.16f, Color(0.72f, 0.74f, 0.76f), trim);
		if (era >= 3) {
			HouseDetail3D::AddRoofSolarArray(b, qpt(0.64f, 0.35f, 0.34f), 0, 0.26f, 0.14f, 2, silver);
		}
		// Lit grand entrance portals with steel canopies & bollards
		add_qbox(0.06f, 0.38f, 0.04f, 0.26f, 0.84f, 0.93f, Color(0.78f, 0.66f, 0.34f), 6.0f, 0.78f);
		add_qbox(0.84f, 0.93f, 0.04f, 0.26f, 0.06f, 0.38f, Color(0.78f, 0.66f, 0.34f), 6.0f, 0.78f);
		add_qbox(0.04f, 0.42f, 0.26f, 0.29f, 0.84f, 0.96f, silver, 5.0f, 0.85f);
		add_qbox(0.84f, 0.96f, 0.26f, 0.29f, 0.04f, 0.42f, silver, 5.0f, 0.85f);
		HouseDetail3D::AddLampPost(b, qpt(0.88f, 0.0f, 0.88f), 0.16f, trim, warm_glow);
	} else {
		// Design 2: Open-Air Lifestyle Courtyard Mall with Fountain Plaza & 2-Story Boutiques
		add_qbox(0.0f, 0.88f, 0.0f, 0.04f, 0.0f, 0.88f, Color(0.76f, 0.73f, 0.66f), 7.0f, 0.0f);
		// Inner plaza water pool + stone rim coping + central fountain jet
		add_qbox(0.0f, 0.29f, 0.04f, 0.085f, 0.0f, 0.29f, Color(0.80f, 0.76f, 0.68f), 7.0f, 0.0f);
		add_qbox(0.0f, 0.25f, 0.05f, 0.09f, 0.0f, 0.25f, Color(0.24f, 0.64f, 0.88f), 6.0f, 0.2f);
		if (sub_x == 0 && sub_y == 0) {
			b.add_prism_cone(c22 + Vector3(0.0f, 0.08f, 0.0f), 0.06f, 0.02f, 0.18f, 6, Color(0.92f, 0.97f, 1.0f), 6.0f, 0.90f);
		}
		// L-shaped outer boutique wing per quadrant
		add_qbox(0.38f, 0.88f, 0.04f, 0.36f, 0.24f, 0.88f, mall_wall, 0.0f, 0.45f);
		add_qbox(0.24f, 0.88f, 0.04f, 0.36f, 0.38f, 0.88f, mall_wall, 0.0f, 0.45f);
		b.add_pitched_roof(qpt(0.63f, 0.36f, 0.63f), 0.54f, 0.54f, 0.14f, (sub_x == sub_y), Color(0.62f, 0.30f, 0.22f), 2.0f, 0.15f);
		// Glowing boutique display strips & striped courtyard awnings
		add_qbox(0.36f, 0.39f, 0.06f, 0.18f, 0.42f, 0.78f, warm_glow, 6.0f, 0.78f);
		add_qbox(0.42f, 0.78f, 0.06f, 0.18f, 0.36f, 0.39f, warm_glow, 6.0f, 0.78f);
		const Color &az = kAwnings[(sub_x + sub_y) & 3];
		const Color &ax = kAwnings[(sub_x + sub_y + 2) & 3];
		HouseDetail3D::AddSlopedAwning(b, qpt(0.38f, 0.23f, 0.60f), sub_x ? 1 : 3, 0.38f, 0.08f, 0.032f, az, cream_stripe, 5, false);
		HouseDetail3D::AddSlopedAwning(b, qpt(0.60f, 0.23f, 0.38f), sub_y ? 2 : 0, 0.38f, 0.08f, 0.032f, ax, cream_stripe, 5, false);
		// Courtyard café patio umbrella, bench, lamp & lush planter tree
		HouseDetail3D::AddPatioUmbrella(b, qpt(0.16f, 0.04f, 0.58f), 0.13f, 0.095f, az, cream_stripe, trim, Color(0.68f, 0.50f, 0.30f));
		HouseDetail3D::AddParkBench(b, qpt(0.56f, 0.04f, 0.14f), 0, Color(0.52f, 0.34f, 0.20f), trim);
		HouseDetail3D::AddLampPost(b, qpt(0.30f, 0.04f, 0.10f), 0.14f, trim, warm_glow);
		b.add_foliage_cluster(qpt(0.30f, 0.15f, 0.30f), 0.09f, 0.08f, 0.09f, 6, Color(0.20f, 0.50f, 0.18f), 3.0f);
	}
}

template <typename NeighborFn>
inline void AddHouseArchitecture(MeshData &b, MeshData &terrain, const Godot3DTileData &td, Godot3DClimate climate,
	const Vector3 &tile_center, int tx, int ty, float x0, float z0, const NeighborFn &get_neighbor)
{
	(void)terrain;
	(void)x0;
	(void)z0;

	// Construction stages: 4 varied site themes w/ hoarding fences, debris netting, materials, trailer & full tower crane
	if (td.construction_stage < 3) {
		const uint32_t c_rnd = HashTileCoord(tx, ty, td.house_style + 41U);
		const int c_rot = static_cast<int>(c_rnd & 3U);
		const int c_var = static_cast<int>((c_rnd >> 2) & 3U);
		auto cpos = [&](float lx, float ly, float lz) -> Vector3 {
			return tile_center + HouseDetail3D::RotVecY(lx, ly, lz, c_rot);
		};
		auto cbox = [&](float lx, float ly, float lz, float sx, float sy, float sz,
			const Color &col, float mat = 5.0f, float det = 0.12f)
		{
			HouseDetail3D::AddRotBox(b, tile_center, c_rot, lx, ly, lz, sx, sy, sz, col, mat, det);
		};

		float h = 0.24f + 0.18f * static_cast<float>(td.construction_stage);
		Color pad_col = (c_var == 3) ? Color(0.54f, 0.50f, 0.44f) : Color(0.55f, 0.55f, 0.54f);
		cbox(0, 0.025f, 0, 0.84f, 0.05f, 0.84f, pad_col, (c_var == 3) ? 7.0f : 5.0f, 0.1f);

		// Perimeter construction hoarding panels with hazard stripe & gate gap
		Color hoard_col = (c_var == 1) ? Color(0.24f, 0.44f, 0.34f) : ((c_var == 0) ? Color(0.22f, 0.40f, 0.62f) : Color(0.68f, 0.66f, 0.60f));
		Color haz_o(0.92f, 0.52f, 0.12f);
		cbox(-0.22f, 0.08f,  0.40f, 0.36f, 0.075f, 0.018f, hoard_col, 5.0f, 0.2f);
		cbox( 0.22f, 0.08f,  0.40f, 0.36f, 0.075f, 0.018f, hoard_col, 5.0f, 0.2f);
		cbox( 0.00f, 0.118f, -0.40f, 0.82f, 0.020f, 0.018f, haz_o, 5.0f, 0.25f);
		cbox(-0.40f, 0.08f,  0.00f, 0.018f, 0.075f, 0.82f, hoard_col, 5.0f, 0.2f);
		cbox( 0.40f, 0.08f,  0.00f, 0.018f, 0.075f, 0.82f, hoard_col, 5.0f, 0.2f);
		cbox(-0.22f, 0.120f,  0.40f, 0.36f, 0.016f, 0.022f, haz_o, 5.0f, 0.25f);
		cbox( 0.22f, 0.120f,  0.40f, 0.36f, 0.016f, 0.022f, haz_o, 5.0f, 0.25f);

		// Varied material staging props (lumber stack, brick pallet, rebar bundle, site trailer / porta-cabin)
		if (c_var == 0) {
			cbox(-0.24f, 0.10f, -0.28f, 0.24f, 0.10f, 0.12f, Color(0.86f, 0.86f, 0.84f), 5.0f, 0.12f); // Site office trailer
			cbox(-0.24f, 0.155f, -0.28f, 0.25f, 0.014f, 0.13f, Color(0.24f, 0.46f, 0.72f), 5.0f, 0.8f);
			cbox( 0.24f, 0.075f,  0.29f, 0.14f, 0.05f, 0.09f, Color(0.70f, 0.52f, 0.28f), 4.0f, 0.72f);
		} else if (c_var == 1) {
			cbox(-0.26f, 0.08f, -0.26f, 0.12f, 0.06f, 0.12f, Color(0.66f, 0.32f, 0.24f), 7.0f, 0.0f); // Brick pallet
			cbox(-0.26f, 0.13f, -0.26f, 0.10f, 0.04f, 0.10f, Color(0.62f, 0.28f, 0.20f), 7.0f, 0.0f);
			cbox( 0.26f, 0.08f,  0.27f, 0.16f, 0.06f, 0.09f, haz_o, 5.0f, 0.8f); // Concrete pump skid
		} else if (c_var == 2) {
			cbox( 0.30f, 0.105f, -0.30f, 0.08f, 0.11f, 0.08f, Color(0.20f, 0.52f, 0.78f), 5.0f, 0.2f); // Blue cabin
			cbox(-0.22f, 0.072f,  0.30f, 0.20f, 0.036f, 0.06f, Color(0.42f, 0.44f, 0.48f), 5.0f, 0.85f); // Rebar rack
		} else {
			cbox(-0.24f, 0.075f,  0.28f, 0.18f, 0.05f, 0.10f, Color(0.68f, 0.50f, 0.28f), 4.0f, 0.72f); // Timber planks
			b.add_prism_cone(cpos(0.25f, 0.05f, -0.26f), 0.10f, 0.02f, 0.08f, 6, Color(0.64f, 0.60f, 0.52f), 7.0f, 0.0f); // Gravel heap
		}

		if (td.construction_stage >= 1) {
			Color core_col = (c_var == 2) ? Color(0.56f, 0.58f, 0.60f) : ((c_var == 3) ? Color(0.68f, 0.46f, 0.34f) : Color(0.68f, 0.62f, 0.52f));
			float core_mat = (c_var == 2) ? 5.0f : ((c_var == 3) ? 7.0f : 0.0f);
			cbox(0, 0.05f + h * 0.5f, 0, 0.46f, h, 0.46f, core_col, core_mat, (core_mat == 0.0f) ? 0.42f : 0.12f);
			// Floor slab lips (intermediate slab on stage 2!)
			cbox(0, 0.05f + h + 0.01f, 0, 0.50f, 0.025f, 0.50f, Color(0.58f, 0.58f, 0.56f), 5.0f, 0.1f);
			if (td.construction_stage == 2) {
				cbox(0, 0.05f + h * 0.52f, 0, 0.50f, 0.024f, 0.50f, Color(0.58f, 0.58f, 0.56f), 5.0f, 0.1f);
			}
			// Steel scaffolding poles + top rails + cross brace
			Color scaf(0.76f, 0.62f, 0.28f);
			for (int cx = -1; cx <= 1; cx += 2) {
				for (int cz = -1; cz <= 1; cz += 2) {
					cbox(cx * 0.28f, 0.05f + (h + 0.14f) * 0.5f, cz * 0.28f, 0.026f, h + 0.14f, 0.026f, scaf, 5.0f, 0.85f);
				}
			}
			HouseDetail3D::AddClosedBeam(b, cpos(-0.28f, h + 0.18f, -0.28f), cpos(0.28f, h + 0.18f, -0.28f), 0.022f, 0.022f, scaf, 5.0f, 0.85f);
			HouseDetail3D::AddClosedBeam(b, cpos(-0.28f, h + 0.18f,  0.28f), cpos(0.28f, h + 0.18f,  0.28f), 0.022f, 0.022f, scaf, 5.0f, 0.85f);
			HouseDetail3D::AddClosedBeam(b, cpos(-0.28f, h * 0.55f,  0.28f), cpos(0.28f, h + 0.18f,  0.28f), 0.014f, 0.014f, scaf, 5.0f, 0.85f);
			// Safety debris-netting wrap panels on scaffolding (blue/green/cream varied by c_var)
			if (c_var == 0 || c_var == 1 || c_var == 3) {
				Color net_col = (c_var == 0) ? Color(0.18f, 0.44f, 0.72f) : ((c_var == 1) ? Color(0.18f, 0.52f, 0.34f) : Color(0.80f, 0.74f, 0.58f));
				cbox(-0.282f, 0.08f + h * 0.44f, 0.0f, 0.010f, h * 0.68f, 0.52f, net_col, 2.0f, 0.20f);
				cbox( 0.0f,   0.08f + h * 0.44f, -0.282f, 0.52f, h * 0.68f, 0.010f, net_col, 2.0f, 0.20f);
			}
			if (td.construction_stage == 2) {
				// Full compact tower crane w/ operator cab, counter-jib, concrete counterweight & hook cable
				Color cr_col = (c_var == 1) ? Color(0.86f, 0.36f, 0.14f) : Color(0.90f, 0.70f, 0.16f);
				float mast_top = h + 0.34f;
				float jib_len = 0.44f + 0.06f * static_cast<float>(c_var & 1);
				cbox(0.30f, 0.05f + mast_top * 0.5f, -0.22f, 0.036f, mast_top, 0.036f, cr_col, 5.0f, 0.85f);
				cbox(0.30f, mast_top + 0.02f, -0.22f, 0.062f, 0.052f, 0.062f, Color(0.92f, 0.92f, 0.90f), 5.0f, 0.2f);
				HouseDetail3D::AddClosedBeam(b, cpos(0.30f, mast_top + 0.04f, -0.22f), cpos(0.30f - jib_len, mast_top + 0.04f, -0.22f + 0.26f), 0.024f, 0.024f, cr_col, 5.0f, 0.85f);
				HouseDetail3D::AddClosedBeam(b, cpos(0.30f, mast_top + 0.04f, -0.22f), cpos(0.42f, mast_top + 0.04f, -0.32f), 0.022f, 0.022f, cr_col, 5.0f, 0.85f);
				cbox(0.41f, mast_top + 0.025f, -0.31f, 0.048f, 0.050f, 0.048f, Color(0.46f, 0.47f, 0.49f), 5.0f, 0.12f);
				// Stay cable + drop hoist cable
				HouseDetail3D::AddClosedBeam(b, cpos(0.30f, mast_top + 0.10f, -0.22f), cpos(0.30f - jib_len * 0.65f, mast_top + 0.04f, -0.22f + 0.17f), 0.008f, 0.008f, Color(0.24f, 0.26f, 0.30f), 5.0f, 0.85f);
				cbox(0.30f, mast_top + 0.07f, -0.22f, 0.020f, 0.07f, 0.020f, cr_col, 5.0f, 0.85f);
				cbox(0.30f - jib_len * 0.72f, mast_top - 0.05f, -0.22f + 0.19f, 0.008f, 0.16f, 0.008f, Color(0.20f, 0.22f, 0.26f), 5.0f, 0.85f);
			}
		}
		return;
	}

	const Godot3DHouseKind kind = static_cast<Godot3DHouseKind>(td.variant);
	const uint8_t era = td.house_era; // 0: pre-1955, 1: 1955-74, 2: 1975-99, 3: 2000+
	const int sub_x = td.dir & 1;
	const int sub_y = (td.dir >> 1) & 1;
	const int ntx = tx - sub_x;
	const int nty = ty - sub_y;
	const uint32_t m_rnd = HashTileCoord(ntx, nty, td.house_style);
	const uint8_t design = Godot3DSelectHouseDesign(kind, td.extra_id, era, td.house_style, ntx, nty);

	// Orient 1x1 buildings toward an adjacent road neighbor (or 45° diagonal along diagonal roads/canals)
	int rot = static_cast<int>((m_rnd >> 5) & 3U);
	bool is_diag = false;
	const bool allow_diag = (kind != Godot3DHouseKind::Stadium && kind != Godot3DHouseKind::ShoppingMall &&
	                         kind != Godot3DHouseKind::Hotel && kind != Godot3DHouseKind::OfficeWide && td.dir == 0);
	if (allow_diag && (td.arch_facing & 0x80U) != 0 && (td.arch_facing & 0x04U) != 0) {
		rot = static_cast<int>(td.arch_facing & 3U);
		is_diag = true;
	} else {
		int diag_rot = rot;
		if (allow_diag && HouseDetail3D::DetectDiagonalFacing(get_neighbor, diag_rot)) {
			rot = diag_rot;
			is_diag = true;
		} else {
			static constexpr int kRoadOff[4][2] = { {0, 1}, {-1, 0}, {0, -1}, {1, 0} };
			int candidates[4];
			int cand_cnt = 0;
			for (int i = 0; i < 4; i++) {
				const Godot3DTileData &nb = get_neighbor(kRoadOff[i][0], kRoadOff[i][1]);
				if (nb.tile_class == Godot3DTileClass::Road || nb.tile_class == Godot3DTileClass::RoadRailCrossing) {
					candidates[cand_cnt++] = i;
				}
			}
			if (cand_cnt > 0) {
				rot = candidates[m_rnd % static_cast<uint32_t>(cand_cnt)];
			}
		}
	}
	HouseDetail3D::DiagRotGuard diag_guard{ b, b.verts.size(), tile_center, is_diag, 0.74f };

	auto rpos = [&](float lx, float ly, float lz) -> Vector3 {
		return tile_center + HouseDetail3D::RotVecY(lx, ly, lz, rot);
	};
	auto rbox = [&](float lx, float ly, float lz, float sx, float sy, float sz,
		const Color &col, float mat = 0.0f, float det = 0.0f)
	{
		HouseDetail3D::AddRotBox(b, tile_center, rot, lx, ly, lz, sx, sy, sz, col, mat, det);
	};
	auto rroof = [&](float lx, float ly, float lz, float w, float d, float rh, bool ridge_along_x,
		const Color &col, float mat = 2.0f, float det = 0.52f, const Color *gc = nullptr, float gmat = 0.0f, float gdet = 0.45f)
	{
		bool r_x = (rot & 1) ? !ridge_along_x : ridge_along_x;
		float ww = (rot & 1) ? d : w;
		float wd = (rot & 1) ? w : d;
		b.add_pitched_roof(rpos(lx, ly, lz), ww, wd, rh, r_x, col, mat, det, gc, gmat, gdet);
		HouseDetail3D::AddRidgeCap(b, rpos(lx, ly, lz), w, d, rh, ridge_along_x, rot, col);
	};
	auto rbeam = [&](const Vector3 &p0, const Vector3 &p1, float w, float t, const Color &col, float mat = 5.0f, float det = 0.8f) {
		HouseDetail3D::AddClosedBeam(b, rpos(p0.x, p0.y, p0.z), rpos(p1.x, p1.y, p1.z), w, t, col, mat, det);
	};

	const Color plinth(0.46f, 0.45f, 0.43f);
	const Color limestone(0.80f, 0.75f, 0.64f);
	const Color stone_warm(0.74f, 0.68f, 0.56f);
	const Color brick_red(0.64f, 0.34f, 0.26f);
	const Color brick_dark(0.50f, 0.29f, 0.24f);
	const Color sandstone(0.70f, 0.56f, 0.40f);
	const Color cream(0.88f, 0.83f, 0.71f);
	const Color concrete(0.68f, 0.68f, 0.66f);
	const Color steel(0.44f, 0.48f, 0.54f);
	const Color iron(0.22f, 0.24f, 0.28f);
	const Color silver(0.84f, 0.86f, 0.90f);
	const Color slate(0.27f, 0.30f, 0.36f);
	const Color terra(0.60f, 0.28f, 0.20f);
	const Color roof_brown(0.40f, 0.28f, 0.20f);
	const Color copper(0.28f, 0.50f, 0.44f);
	const Color gold(0.95f, 0.78f, 0.26f);
	const Color timber(0.36f, 0.22f, 0.13f);
	const Color glass_blue(0.26f, 0.46f, 0.62f);
	const Color lamp_warm(1.00f, 0.92f, 0.62f);
	const Color leaf_col = (climate == Godot3DClimate::Tropic) ? Color(0.18f, 0.52f, 0.18f) : Color(0.20f, 0.46f, 0.18f);

	static constexpr Color kHeritageWalls[5] = {
		Color(0.64f, 0.34f, 0.26f), Color(0.84f, 0.78f, 0.64f),
		Color(0.72f, 0.56f, 0.40f), Color(0.78f, 0.64f, 0.42f), Color(0.56f, 0.34f, 0.28f),
	};
	static constexpr Color kModernWalls[5] = {
		Color(0.76f, 0.78f, 0.80f), Color(0.84f, 0.82f, 0.76f),
		Color(0.66f, 0.70f, 0.74f), Color(0.78f, 0.68f, 0.58f), Color(0.60f, 0.66f, 0.72f),
	};
	static constexpr Color kAwnings[4] = {
		Color(0.82f, 0.24f, 0.20f), Color(0.18f, 0.52f, 0.76f),
		Color(0.22f, 0.56f, 0.34f), Color(0.84f, 0.56f, 0.16f),
	};
	static constexpr Color kDoors[4] = {
		Color(0.56f, 0.16f, 0.14f), Color(0.16f, 0.32f, 0.22f),
		Color(0.16f, 0.26f, 0.46f), Color(0.36f, 0.22f, 0.13f),
	};

	Color wall_pal = (era == 0) ? kHeritageWalls[(m_rnd >> 2) % 5] : kModernWalls[(m_rnd >> 2) % 5];
	bool is_brick_pal = (era == 0) && (((m_rnd >> 2) % 5) == 0 || ((m_rnd >> 2) % 5) == 4);
	// Subtle per-tile roof hue variation so streets never read as uniform cloned swatches
	float roof_var = 0.90f + 0.16f * (static_cast<float>((m_rnd >> 11) & 15U) / 15.0f);
	Color roof_pal = ShadeCol(((m_rnd >> 8) & 1) ? terra : slate, roof_var);
	float roof_det = (((m_rnd >> 8) & 1) != 0) ? 0.15f : 0.52f;
	float wall_det = is_brick_pal ? 0.15f : 0.46f;
	Color door_pal = kDoors[(m_rnd >> 7) & 3U];
	Color awning_cream(0.95f, 0.92f, 0.86f);

	switch (kind) {
		case Godot3DHouseKind::Stadium:
			AddStadium2x2Quadrant(b, td, tile_center, tx, ty);
			return;

		case Godot3DHouseKind::ShoppingMall:
			AddShoppingMall2x2Quadrant(b, td, tile_center, tx, ty);
			return;

		case Godot3DHouseKind::Church: {
			if (td.extra_id == 0x53) {
				// Tropic Mission Adobe Church (bell-gable facade + bronze bell + courtyard wall & steps)
				Color wall(0.91f, 0.87f, 0.79f);
				rbox(0, 0.04f, 0, 0.76f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
				rbox(0, 0.26f, -0.04f, 0.50f, 0.36f, 0.56f, wall, 0.0f, 0.45f);
				rroof(0, 0.44f, -0.04f, 0.54f, 0.60f, 0.16f, false, terra, 2.0f, 0.15f, &wall, 0.0f, 0.45f);
				rbox(0, 0.38f, 0.24f, 0.30f, 0.68f, 0.14f, wall, 0.0f, 0.45f);
				// Stepped mission gable parapet coping + hanging bronze bell inside opening
				rbox(0, 0.73f, 0.24f, 0.33f, 0.03f, 0.16f, limestone, 7.0f, 0.0f);
				rbox(0, 0.56f, 0.25f, 0.12f, 0.10f, 0.16f, Color(0.18f, 0.14f, 0.12f), 5.0f, 0.8f);
				b.add_prism_cone(rpos(0, 0.525f, 0.28f), 0.028f, 0.012f, 0.055f, 6, Color(0.68f, 0.52f, 0.24f), 5.0f, 0.85f);
				// Arched timber portal + steps + lanterns
				rbox(0, 0.17f, 0.315f, 0.12f, 0.18f, 0.02f, timber, 4.0f, 0.72f);
				rbox(0, 0.095f, 0.35f, 0.20f, 0.03f, 0.07f, limestone, 7.0f, 0.0f);
				rbox(-0.10f, 0.22f, 0.32f, 0.02f, 0.028f, 0.02f, lamp_warm, 6.0f, 0.9f);
				rbox( 0.10f, 0.22f, 0.32f, 0.02f, 0.028f, 0.02f, lamp_warm, 6.0f, 0.9f);
				rbox(0, 0.82f, 0.24f, 0.03f, 0.16f, 0.03f, gold, 5.0f, 0.8f);
				rbox(0, 0.85f, 0.24f, 0.10f, 0.03f, 0.03f, gold, 5.0f, 0.8f);
				// Low front courtyard wall grounded at y=0
				rbox(-0.26f, 0.045f, 0.42f, 0.24f, 0.09f, 0.04f, wall, 7.0f, 0.0f);
				rbox( 0.26f, 0.045f, 0.42f, 0.24f, 0.09f, 0.04f, wall, 7.0f, 0.0f);
				return;
			}
			Color stone = (climate == Godot3DClimate::Arctic) ? Color(0.68f, 0.54f, 0.38f)
				: (design == 2 ? brick_red : Color(0.76f, 0.72f, 0.63f));
			float s_mat = (design == 2 || climate == Godot3DClimate::Arctic) ? 0.0f : 7.0f;
			float s_det = (design == 2) ? 0.15f : (climate == Godot3DClimate::Arctic ? 0.45f : 0.0f);
			Color spire_col = (climate == Godot3DClimate::Arctic || design == 3) ? copper : slate;

			rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.76f, plinth, 7.0f, 0.0f);
			// Front stone walkway & churchyard wrought-iron fence flanking path
			rbox(0, 0.015f, 0.41f, 0.18f, 0.03f, 0.12f, limestone, 7.0f, 0.0f);
			HouseDetail3D::AddFenceSpan(b, rpos(-0.28f, 0.0f, 0.42f), rot, 0.24f, 0.09f, iron, true, 4);
			HouseDetail3D::AddFenceSpan(b, rpos( 0.28f, 0.0f, 0.42f), rot, 0.24f, 0.09f, iron, true, 4);
			HouseDetail3D::AddLampPost(b, rpos(0.14f, 0.08f, 0.35f), 0.14f, iron, lamp_warm);

			if (design == 0) {
				// Design 0: Gothic Cruciform Church with Buttresses, Clock Tower, Single Steeple & Cross
				rbox(0, 0.25f, -0.04f, 0.36f, 0.34f, 0.54f, stone, s_mat, s_det);
				rbox(0, 0.24f, -0.06f, 0.58f, 0.32f, 0.22f, stone, s_mat, s_det);
				// Stone side buttresses along nave
				for (float bz : {-0.26f, 0.08f}) {
					rbox(-0.20f, 0.22f, bz, 0.05f, 0.28f, 0.05f, limestone, 7.0f, 0.0f);
					rbox( 0.20f, 0.22f, bz, 0.05f, 0.28f, 0.05f, limestone, 7.0f, 0.0f);
				}
				// Stained-glass lancet windows on transept ends
				rbox(-0.295f, 0.26f, -0.06f, 0.015f, 0.16f, 0.07f, Color(0.28f, 0.48f, 0.86f), 6.0f, 0.78f);
				rbox( 0.295f, 0.26f, -0.06f, 0.015f, 0.16f, 0.07f, Color(0.28f, 0.48f, 0.86f), 6.0f, 0.78f);
				rroof(0, 0.42f, -0.04f, 0.40f, 0.58f, 0.22f, false, slate, 2.0f, 0.50f, &stone, s_mat, s_det);
				Vector3 tw = rpos(0, 0, 0.22f);
				b.add_box(tw + Vector3(0, 0.43f, 0), Vector3(0.24f, 0.70f, 0.24f), stone, s_mat, s_det);
				b.add_box(tw + Vector3(0, 0.78f, 0), Vector3(0.27f, 0.036f, 0.27f), limestone, 7.0f, 0.0f);
				rbox(0, 0.18f, 0.345f, 0.10f, 0.18f, 0.02f, timber, 4.0f, 0.72f);
				rbox(0, 0.46f, 0.345f, 0.12f, 0.12f, 0.02f, Color(0.28f, 0.48f, 0.84f), 6.0f, 0.8f);
				HouseDetail3D::AddClockMedallion(b, rpos(0, 0.65f, 0.344f), rot, 0.10f, iron);
				b.add_prism_cone(tw + Vector3(0, 0.78f, 0), 0.16f, 0.008f, 0.44f, 4, spire_col, 2.0f, 0.52f, kPi * 0.25f);
				b.add_box(tw + Vector3(0, 1.27f, 0), Vector3(0.025f, 0.13f, 0.025f), gold, 5.0f, 0.8f);
				b.add_box(tw + Vector3(0, 1.29f, 0), Vector3(0.09f, 0.025f, 0.025f), gold, 5.0f, 0.8f);
			} else if (design == 1) {
				// Design 1: Twin-Spire Abbey / Cathedral with Rose Window & Corner Pinnacles
				rbox(0, 0.28f, -0.04f, 0.52f, 0.40f, 0.56f, stone, s_mat, s_det);
				rroof(0, 0.48f, -0.04f, 0.56f, 0.60f, 0.20f, false, slate, 2.0f, 0.50f, &stone, s_mat, s_det);
				rbox(0, 0.17f, 0.245f, 0.12f, 0.18f, 0.025f, timber, 4.0f, 0.72f);
				rbox(0, 0.36f, 0.25f, 0.16f, 0.16f, 0.02f, limestone, 7.0f, 0.0f);
				rbox(0, 0.36f, 0.26f, 0.12f, 0.12f, 0.015f, Color(0.32f, 0.52f, 0.90f), 6.0f, 0.8f);
				for (float sx : {-0.17f, 0.17f}) {
					Vector3 tw = rpos(sx, 0, 0.20f);
					b.add_box(tw + Vector3(0, 0.42f, 0), Vector3(0.17f, 0.68f, 0.17f), stone, s_mat, s_det);
					b.add_box(tw + Vector3(0, 0.76f, 0), Vector3(0.195f, 0.03f, 0.195f), limestone, 7.0f, 0.0f);
					rbox(sx, 0.62f, 0.288f, 0.065f, 0.11f, 0.014f, Color(0.20f, 0.20f, 0.22f), 5.0f, 0.8f);
					b.add_prism_cone(tw + Vector3(0, 0.76f, 0), 0.12f, 0.006f, 0.38f, 4, slate, 2.0f, 0.52f, kPi * 0.25f);
					b.add_box(tw + Vector3(0, 1.18f, 0), Vector3(0.02f, 0.09f, 0.02f), gold, 5.0f, 0.8f);
				}
			} else if (design == 2) {
				// Design 2: Georgian Brick Parish Church with Quoins, Pedimented Portico & Clock Lantern
				rbox(0, 0.26f, -0.04f, 0.48f, 0.36f, 0.58f, stone, s_mat, s_det);
				HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.08f, -0.04f), rot, 0.48f, 0.58f, 0.36f, cream, 4);
				rroof(0, 0.44f, -0.04f, 0.52f, 0.62f, 0.18f, false, slate, 2.0f, 0.50f, &stone, s_mat, s_det);
				// Portico columns + pediment + door
				rbox(0, 0.20f, 0.30f, 0.24f, 0.24f, 0.12f, cream, 7.0f, 0.0f);
				rbox(-0.09f, 0.19f, 0.36f, 0.03f, 0.22f, 0.03f, Color(0.94f, 0.92f, 0.88f), 7.0f, 0.0f);
				rbox( 0.09f, 0.19f, 0.36f, 0.03f, 0.22f, 0.03f, Color(0.94f, 0.92f, 0.88f), 7.0f, 0.0f);
				rbox(0, 0.16f, 0.362f, 0.09f, 0.16f, 0.015f, Color(0.16f, 0.32f, 0.22f), 4.0f, 0.72f);
				rroof(0, 0.32f, 0.31f, 0.28f, 0.15f, 0.075f, false, slate, 2.0f, 0.52f, &cream, 7.0f, 0.0f);
				Vector3 tw = rpos(0, 0, 0.18f);
				b.add_box(tw + Vector3(0, 0.56f, 0), Vector3(0.20f, 0.24f, 0.20f), cream, 7.0f, 0.0f);
				HouseDetail3D::AddClockMedallion(b, rpos(0, 0.58f, 0.285f), rot, 0.095f, gold);
				b.add_prism_cone(tw + Vector3(0, 0.68f, 0), 0.12f, 0.08f, 0.16f, 8, cream, 7.0f, 0.0f);
				b.add_prism_cone(tw + Vector3(0, 0.84f, 0), 0.09f, 0.006f, 0.36f, 8, gold, 5.0f, 0.8f);
			} else {
				// Design 3: Romanesque Copper-Domed Church + Slender Bell Campanile
				rbox(0, 0.28f, 0.0f, 0.52f, 0.40f, 0.52f, limestone, 7.0f, 0.0f);
				rbox(0, 0.49f, 0.0f, 0.56f, 0.03f, 0.56f, ShadeCol(limestone, 1.06f), 7.0f, 0.0f);
				HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, 0.26f), rot, 0.12f, 0.18f, timber, limestone, copper, true, 2.0f, 0.52f);
				b.add_prism_cone(rpos(0, 0.48f, 0.0f), 0.24f, 0.08f, 0.24f, 10, copper, 2.0f, 0.52f);
				b.add_prism_cone(rpos(0, 0.72f, 0.0f), 0.06f, 0.01f, 0.12f, 8, gold, 5.0f, 0.8f);
				Vector3 camp = rpos(0.27f, 0.0f, 0.22f);
				b.add_box(camp + Vector3(0, 0.48f, 0), Vector3(0.15f, 0.80f, 0.15f), limestone, 7.0f, 0.0f);
				b.add_box(camp + Vector3(0, 0.78f, 0), Vector3(0.17f, 0.03f, 0.17f), ShadeCol(limestone, 1.06f), 7.0f, 0.0f);
				rbox(0.27f, 0.70f, 0.298f, 0.06f, 0.09f, 0.015f, Color(0.20f, 0.18f, 0.16f), 5.0f, 0.8f);
				b.add_prism_cone(camp + Vector3(0, 0.88f, 0), 0.11f, 0.008f, 0.22f, 4, terra, 2.0f, 0.15f, kPi * 0.25f);
			}
			b.add_prism_cone(rpos(0.32f, 0.02f, -0.32f), 0.06f, 0.01f, 0.32f, 6, Color(0.14f, 0.34f, 0.16f), 3.0f);
			b.add_prism_cone(rpos(-0.32f, 0.02f, -0.32f), 0.06f, 0.01f, 0.32f, 6, Color(0.14f, 0.34f, 0.16f), 3.0f);
			return;
		}

		case Godot3DHouseKind::Cinema: {
			bool modern_mux = (era >= 2);
			Color facade = modern_mux ? Color(0.24f, 0.28f, 0.36f) : ((design == 3) ? brick_red : Color(0.78f, 0.70f, 0.56f));
			Color accent = modern_mux ? Color(0.16f, 0.56f, 0.86f) : Color(0.76f, 0.16f, 0.18f);
			Color neon(0.74f, 0.60f, 0.26f);
			Color marquee_glow(0.66f, 0.58f, 0.36f);
			Color velvet_red(0.72f, 0.14f, 0.16f);

			rbox(0, 0.04f, 0, 0.84f, 0.08f, 0.84f, plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.94f, 0.94f, Color(0.60f, 0.58f, 0.55f), concrete);
			rbox(0, 0.084f, 0.35f, 0.20f, 0.012f, 0.14f, velvet_red, 2.0f, 0.20f);
			HouseDetail3D::AddLampPost(b, rpos(0.36f, 0.08f, 0.38f), 0.16f, iron, lamp_warm);

			if (design == 0) {
				// Design 0: Tall Vertical Glowing Blade-Fin Cinema
				rbox(0, 0.36f, -0.05f, 0.74f, 0.56f, 0.66f, facade, modern_mux ? 5.0f : 0.0f, modern_mux ? 0.25f : wall_det);
				rbox(0, 0.67f, 0.24f, 0.68f, 0.12f, 0.12f, accent, modern_mux ? 6.0f : 0.0f, 0.45f);
				HouseDetail3D::AddParapetCoping(b, rpos(0, 0.64f, -0.05f), rot, 0.74f, 0.66f, 0.045f, 0.03f, concrete, 5.0f, 0.12f);
				rbox(0, 0.27f, 0.36f, 0.62f, 0.09f, 0.22f, accent, 5.0f, 0.8f);
				rbox(0, 0.27f, 0.472f, 0.56f, 0.06f, 0.015f, marquee_glow, 6.0f, 0.9f);
				rbox(0, 0.58f, 0.39f, 0.08f, 0.50f, 0.14f, accent, 5.0f, 0.8f);
				rbox(-0.044f, 0.58f, 0.39f, 0.012f, 0.42f, 0.10f, neon, 6.0f, 0.9f);
				rbox( 0.044f, 0.58f, 0.39f, 0.012f, 0.42f, 0.10f, neon, 6.0f, 0.9f);
				// Ticket booth + flanking poster lightboxes
				rbox(0, 0.14f, 0.33f, 0.14f, 0.16f, 0.10f, Color(0.82f, 0.24f, 0.20f), 6.0f, 0.6f);
				rbox(-0.24f, 0.16f, 0.29f, 0.09f, 0.11f, 0.018f, Color(0.20f, 0.54f, 0.80f), 6.0f, 0.78f);
				rbox( 0.24f, 0.16f, 0.29f, 0.09f, 0.11f, 0.018f, Color(0.80f, 0.38f, 0.20f), 6.0f, 0.78f);
			} else if (design == 1) {
				// Design 1: Curved Rotunda Drum Lobby Cinema with Wrap Marquee
				rbox(0, 0.34f, -0.08f, 0.72f, 0.52f, 0.52f, facade, modern_mux ? 5.0f : 0.0f, 0.45f);
				b.add_prism_cone(rpos(0, 0.08f, 0.20f), 0.26f, 0.26f, 0.56f, 10, facade, 0.0f, 0.45f);
				b.add_prism_cone(rpos(0, 0.23f, 0.20f), 0.33f, 0.33f, 0.09f, 10, accent, 5.0f, 0.8f);
				b.add_prism_cone(rpos(0, 0.245f, 0.21f), 0.335f, 0.335f, 0.05f, 10, marquee_glow, 6.0f, 0.9f);
				b.add_prism_cone(rpos(0, 0.64f, 0.20f), 0.22f, 0.14f, 0.16f, 10, accent, 6.0f, 0.7f);
				b.add_prism_cone(rpos(0, 0.80f, 0.20f), 0.016f, 0.005f, 0.16f, 6, silver, 5.0f, 0.85f);
				rbox(0, 0.14f, 0.44f, 0.16f, 0.12f, 0.04f, glass_blue, 6.0f, 0.2f);
			} else if (design == 2) {
				// Design 2: Twin Art-Deco Pylon Movie Palace / Dual-Screen Multiplex
				rbox(0, 0.36f, -0.04f, 0.74f, 0.56f, 0.64f, facade, 0.0f, 0.45f);
				for (float sx : {-0.26f, 0.26f}) {
					rbox(sx, 0.48f, 0.27f, 0.14f, 0.80f, 0.14f, accent, 5.0f, 0.8f);
					rbox(sx, 0.895f, 0.27f, 0.17f, 0.03f, 0.17f, silver, 5.0f, 0.85f);
					rbox(sx, 0.62f, 0.345f, 0.07f, 0.44f, 0.015f, neon, 6.0f, 0.9f);
				}
				rbox(0, 0.25f, 0.34f, 0.68f, 0.09f, 0.18f, accent, 5.0f, 0.8f);
				rbox(0, 0.25f, 0.435f, 0.60f, 0.06f, 0.015f, marquee_glow, 6.0f, 0.9f);
				rbox(-0.14f, 0.15f, 0.29f, 0.08f, 0.10f, 0.018f, neon, 6.0f, 0.82f);
				rbox( 0.14f, 0.15f, 0.29f, 0.08f, 0.10f, 0.018f, Color(0.28f, 0.72f, 0.94f), 6.0f, 0.82f);
			} else {
				// Design 3: Brick Bijou Theatre (Era 0-1) or Giant Neon Billboard Glass Multiplex (Era 2-3)
				if (!modern_mux) {
					rbox(0, 0.32f, -0.02f, 0.66f, 0.48f, 0.66f, brick_red, 0.0f, 0.15f);
					HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.08f, -0.02f), rot, 0.66f, 0.66f, 0.48f, limestone, 5);
					rroof(0, 0.56f, -0.02f, 0.70f, 0.70f, 0.18f, false, slate, 2.0f, 0.52f, &brick_red, 0.0f, 0.15f);
					rbox(0, 0.24f, 0.35f, 0.52f, 0.08f, 0.16f, accent, 5.0f, 0.8f);
					rbox(0, 0.24f, 0.435f, 0.46f, 0.055f, 0.015f, marquee_glow, 6.0f, 0.9f);
					rbox(-0.18f, 0.15f, 0.315f, 0.08f, 0.10f, 0.015f, neon, 6.0f, 0.82f);
					rbox( 0.18f, 0.15f, 0.315f, 0.08f, 0.10f, 0.015f, neon, 6.0f, 0.82f);
				} else {
					rbox(0, 0.38f, -0.06f, 0.76f, 0.60f, 0.60f, facade, 5.0f, 0.2f);
					rbox(0, 0.32f, 0.26f, 0.68f, 0.46f, 0.08f, glass_blue, 6.0f, 0.2f);
					rbox(0, 0.54f, 0.31f, 0.64f, 0.20f, 0.04f, accent, 5.0f, 0.8f);
					// Framed multi-poster multiplex marquee (replaces flat blown-out yellow rectangle)
					rbox(0, 0.54f, 0.332f, 0.58f, 0.14f, 0.014f, Color(0.16f, 0.18f, 0.22f), 5.0f, 0.85f);
					rbox(-0.18f, 0.54f, 0.341f, 0.16f, 0.105f, 0.010f, Color(0.70f, 0.28f, 0.20f), 6.0f, 0.72f);
					rbox( 0.00f, 0.54f, 0.341f, 0.16f, 0.105f, 0.010f, Color(0.72f, 0.56f, 0.22f), 6.0f, 0.72f);
					rbox( 0.18f, 0.54f, 0.341f, 0.16f, 0.105f, 0.010f, Color(0.22f, 0.48f, 0.74f), 6.0f, 0.72f);
					rbox(0, 0.22f, 0.34f, 0.56f, 0.07f, 0.14f, Color(0.72f, 0.20f, 0.24f), 6.0f, 0.72f);
				}
			}
			// Era-appropriate rooftop equipment
			if (era >= 1 && design != 1) {
				float cin_ry = (design == 3) ? (modern_mux ? 0.68f : 0.56f) : 0.64f;
				HouseDetail3D::AddRoofUnitHVAC(b, rpos(-0.16f, cin_ry, -0.18f), rot, 0.18f, 0.07f, 0.16f, concrete, steel);
			}
			if (era >= 3 && design != 1) {
				float cin_ry = (design == 3 && modern_mux) ? 0.68f : 0.64f;
				HouseDetail3D::AddRoofSolarArray(b, rpos(0.16f, cin_ry, -0.16f), rot, 0.24f, 0.18f, 2, silver);
			}
			return;
		}

		case Godot3DHouseKind::Theatre: {
			Color velvet(0.70f, 0.14f, 0.16f);
			rbox(0, 0.04f, 0, 0.84f, 0.08f, 0.84f, plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.94f, 0.94f, Color(0.62f, 0.60f, 0.56f), concrete);
			// Grand entry steps + carpet + flanking lamp posts & planters clear of all 4 facades
			rbox(0, 0.088f, 0.37f, 0.30f, 0.016f, 0.10f, velvet, 2.0f, 0.20f);
			HouseDetail3D::AddPlanterBox(b, rpos(-0.35f, 0.08f, 0.34f), rot, 0.08f, 0.042f, 0.08f, limestone, leaf_col, true);
			HouseDetail3D::AddPlanterBox(b, rpos( 0.35f, 0.08f, 0.34f), rot, 0.08f, 0.042f, 0.08f, limestone, leaf_col, true);
			HouseDetail3D::AddLampPost(b, rpos(-0.36f, 0.08f, 0.40f), 0.15f, iron, lamp_warm);
			HouseDetail3D::AddLampPost(b, rpos( 0.36f, 0.08f, 0.40f), 0.15f, iron, lamp_warm);

			if (design == 0) {
				// Design 0: Beaux-Arts Copper-Dome Portico Theatre + Fly-Tower
				rbox(0, 0.34f, 0.02f, 0.76f, 0.52f, 0.64f, cream, 7.0f, 0.0f);
				rbox(0, 0.61f, 0.02f, 0.80f, 0.036f, 0.68f, limestone, 7.0f, 0.0f);
				// Tall framed arched side windows along auditorium walls
				for (float wz : {-0.14f, 0.04f, 0.20f}) {
					rbox(-0.384f, 0.36f, wz, 0.014f, 0.22f, 0.085f, glass_blue, 6.0f, 0.22f);
					rbox( 0.384f, 0.36f, wz, 0.014f, 0.22f, 0.085f, glass_blue, 6.0f, 0.22f);
				}
				for (float cx : {-0.26f, -0.10f, 0.10f, 0.26f}) {
					b.add_prism_cone(rpos(cx, 0.08f, 0.36f), 0.032f, 0.026f, 0.34f, 8, Color(0.92f, 0.90f, 0.86f), 7.0f, 0.0f);
				}
				rbox(0, 0.44f, 0.36f, 0.66f, 0.06f, 0.14f, cream, 7.0f, 0.0f);
				rbox(0, 0.21f, 0.40f, 0.28f, 0.04f, 0.14f, velvet, 2.0f, 0.3f);
				b.add_box(rpos(-0.18f, 0.26f, 0.41f), Vector3(0.045f, 0.045f, 0.045f), Color(0.82f, 0.68f, 0.36f), 6.0f, 0.80f);
				b.add_box(rpos( 0.18f, 0.26f, 0.41f), Vector3(0.045f, 0.045f, 0.045f), Color(0.82f, 0.68f, 0.36f), 6.0f, 0.80f);
				b.add_prism_cone(rpos(0, 0.60f, 0.04f), 0.26f, 0.10f, 0.20f, 8, copper, 2.0f, 0.52f);
				b.add_prism_cone(rpos(0, 0.80f, 0.04f), 0.045f, 0.008f, 0.10f, 6, gold, 5.0f, 0.85f);
				rbox(0, 0.56f, -0.20f, 0.56f, 0.66f, 0.26f, ShadeCol(cream, 0.92f), 0.0f, 0.45f);
				rroof(0, 0.89f, -0.20f, 0.60f, 0.30f, 0.12f, true, copper, 2.0f, 0.52f);
			} else if (design == 1) {
				// Design 1: Victorian Red-Brick & Limestone Opera House
				rbox(0, 0.36f, 0.0f, 0.76f, 0.56f, 0.68f, brick_red, 0.0f, 0.15f);
				HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.08f, 0.0f), rot, 0.76f, 0.68f, 0.56f, limestone, 5);
				rbox(0, 0.22f, 0.35f, 0.56f, 0.28f, 0.10f, limestone, 7.0f, 0.0f);
				rbox(0, 0.18f, 0.41f, 0.30f, 0.04f, 0.12f, velvet, 2.0f, 0.4f);
				rroof(0, 0.64f, 0.0f, 0.80f, 0.72f, 0.20f, false, slate, 2.0f, 0.52f, &brick_red, 0.0f, 0.15f);
				rbox(0, 0.62f, -0.22f, 0.52f, 0.66f, 0.22f, brick_dark, 0.0f, 0.15f);
				rbox(0, 0.965f, -0.22f, 0.56f, 0.03f, 0.26f, limestone, 7.0f, 0.0f);
				HouseDetail3D::AddChimneyStack(b, rpos(0.24f, 0.64f, 0.14f), rot, 0.07f, 0.18f, 0.07f, brick_dark, limestone, 2, true);
			} else if (design == 2) {
				// Design 2: Neo-Classical Temple-Front Playhouse w/ Fluted Portico, Framed Windows & Seated Copper Cupolas
				rbox(0, 0.34f, 0.0f, 0.76f, 0.52f, 0.70f, limestone, 7.0f, 0.0f);
				rbox(0, 0.605f, 0.0f, 0.80f, 0.03f, 0.74f, ShadeCol(limestone, 1.05f), 7.0f, 0.0f);
				// Framed upper glazed windows along side & rear walls
				for (float wz : {-0.18f, 0.0f, 0.18f}) {
					rbox(-0.384f, 0.37f, wz, 0.014f, 0.24f, 0.09f, glass_blue, 6.0f, 0.22f);
					rbox( 0.384f, 0.37f, wz, 0.014f, 0.24f, 0.09f, glass_blue, 6.0f, 0.22f);
				}
				for (float wx : {-0.20f, 0.0f, 0.20f}) {
					rbox(wx, 0.37f, -0.354f, 0.09f, 0.24f, 0.014f, glass_blue, 6.0f, 0.22f);
				}
				for (float cx : {-0.24f, -0.08f, 0.08f, 0.24f}) {
					b.add_prism_cone(rpos(cx, 0.08f, 0.365f), 0.026f, 0.022f, 0.36f, 6, Color(0.92f, 0.90f, 0.84f), 7.0f, 0.0f);
				}
				// Shift pitched roof slightly back & seat corner copper cupolas cleanly on stone turret drums
				rroof(0, 0.62f, -0.08f, 0.72f, 0.44f, 0.16f, false, terra, 2.0f, 0.15f, &limestone, 7.0f, 0.0f);
				rbox(0, 0.22f, 0.38f, 0.34f, 0.04f, 0.14f, velvet, 2.0f, 0.3f);
				for (float sx : {-0.26f, 0.26f}) {
					rbox(sx, 0.66f, 0.24f, 0.16f, 0.08f, 0.16f, limestone, 7.0f, 0.0f);
					b.add_prism_cone(rpos(sx, 0.70f, 0.24f), 0.095f, 0.016f, 0.15f, 8, copper, 2.0f, 0.52f);
				}
			} else {
				// Design 3: Round Rotunda Playhouse (Era 0-1) / White Sculpted Performing Arts Hall (Era 2-3)
				Color hall = (era >= 2) ? Color(0.92f, 0.93f, 0.95f) : sandstone;
				b.add_prism_cone(rpos(0, 0.08f, 0.0f), 0.36f, 0.34f, 0.50f, 12, hall, (era >= 2) ? 5.0f : 7.0f, 0.2f);
				b.add_prism_cone(rpos(0, 0.55f, 0.0f), 0.37f, 0.37f, 0.04f, 12, limestone, 7.0f, 0.0f);
				b.add_prism_cone(rpos(0, 0.58f, 0.0f), 0.36f, 0.06f, 0.22f, 12, (era >= 2) ? copper : roof_brown, 2.0f, 0.52f);
				b.add_prism_cone(rpos(0, 0.80f, 0.0f), 0.06f, 0.01f, 0.09f, 6, gold, 5.0f, 0.85f);
				rbox(0, 0.22f, 0.36f, 0.32f, 0.12f, 0.14f, velvet, 2.0f, 0.4f);
				rbox(0, 0.26f, 0.43f, 0.26f, 0.05f, 0.015f, Color(0.80f, 0.68f, 0.40f), 6.0f, 0.80f);
			}
			return;
		}

		case Godot3DHouseKind::Hotel: {
			// Seamless 1x2 Hotel touching z = ±0.50 with ZERO center seam gap (North sub_y=0, South sub_y=1)
			bool is_modern = (era >= 2);
			Color wall = is_modern ? kModernWalls[design % 5] : ((design & 1) ? limestone : brick_red);
			float wall_m = is_modern ? ((design == 3 || design == 0) ? 1.0f : 0.0f) : 0.0f;
			float wall_d = (wall_m > 0.5f) ? 0.20f : (wall == brick_red ? 0.15f : 0.46f);
			Color r_c = is_modern ? steel : ((design == 1) ? terra : copper);

			// Anchor seamlessly to the shared seam edge at center +/- 0.50
			float seam_edge = sub_y ? -0.50f : 0.50f;
			float outer_len = (design == 3 && sub_y == 1) ? 0.80f : 0.90f;
			float zc = seam_edge + (sub_y ? 0.5f : -0.5f) * outer_len;
			float bw = (design == 2) ? 0.68f : 0.74f;
			float roof_y = (design == 3) ? (sub_y == 0 ? 1.24f : 0.52f) : (is_modern ? 1.02f : 0.88f);

			b.add_box(tile_center + Vector3(0, 0.04f, zc), Vector3(bw + 0.06f, 0.08f, outer_len), plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, tile_center + Vector3(0, 0.0f, seam_edge + (sub_y ? 0.48f : -0.48f)), 0, 0.92f, 0.96f, Color(0.60f, 0.58f, 0.55f), concrete);
			b.add_box(tile_center + Vector3(0, 0.16f, zc), Vector3(bw + 0.03f, 0.18f, outer_len), Color(0.42f, 0.44f, 0.48f), 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.25f + (roof_y - 0.25f) * 0.5f, zc), Vector3(bw - 0.04f, roof_y - 0.25f, outer_len), wall, wall_m, wall_d);
			// Top cornice band along sides
			b.add_box(tile_center + Vector3(0, roof_y - 0.015f, zc), Vector3(bw + 0.02f, 0.03f, outer_len), limestone, 7.0f, 0.0f);

			// Continuous guestroom balconies with safety railings along side facades
			int floors = (roof_y > 1.0f) ? 3 : 2;
			for (int f = 0; f < floors; f++) {
				float fy = 0.38f + static_cast<float>(f) * 0.22f;
				if (fy > roof_y - 0.06f) break;
				b.add_box(tile_center + Vector3(-bw * 0.5f + 0.01f, fy, zc), Vector3(0.06f, 0.032f, outer_len * 0.90f), limestone, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( bw * 0.5f - 0.01f, fy, zc), Vector3(0.06f, 0.032f, outer_len * 0.90f), limestone, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-bw * 0.5f - 0.014f, fy + 0.048f, zc), Vector3(0.010f, 0.012f, outer_len * 0.90f), iron, 5.0f, 0.85f);
				b.add_box(tile_center + Vector3( bw * 0.5f + 0.014f, fy + 0.048f, zc), Vector3(0.010f, 0.012f, outer_len * 0.90f), iron, 5.0f, 0.85f);
				if (era >= 3) {
					b.add_box(tile_center + Vector3(-bw * 0.5f - 0.012f, fy + 0.028f, zc), Vector3(0.008f, 0.032f, outer_len * 0.88f), Color(0.46f, 0.72f, 0.86f), 6.0f, 0.22f);
					b.add_box(tile_center + Vector3( bw * 0.5f + 0.012f, fy + 0.028f, zc), Vector3(0.008f, 0.032f, outer_len * 0.88f), Color(0.46f, 0.72f, 0.86f), 6.0f, 0.22f);
				}
			}

			if (sub_y == 0) {
				// Grand porte-cochère entrance awning, glowing lobby, carpet runner & flanking lamps
				HouseDetail3D::AddSlopedAwning(b, tile_center + Vector3(0, 0.23f, -0.40f), 2, 0.36f, 0.085f, 0.026f,
					Color(0.72f, 0.18f, 0.18f), awning_cream, 5, false);
				b.add_box(tile_center + Vector3(0, 0.14f, -0.402f), Vector3(0.28f, 0.12f, 0.025f), Color(0.76f, 0.64f, 0.34f), 6.0f, 0.78f);
				b.add_box(tile_center + Vector3(0, 0.014f, -0.435f), Vector3(0.16f, 0.024f, 0.075f), Color(0.72f, 0.14f, 0.16f), 2.0f, 0.20f);
				HouseDetail3D::AddLampPost(b, tile_center + Vector3(-0.22f, 0.0f, -0.44f), 0.19f, iron, lamp_warm);
				HouseDetail3D::AddLampPost(b, tile_center + Vector3( 0.22f, 0.0f, -0.44f), 0.19f, iron, lamp_warm);
				if (is_modern) {
					b.add_box(tile_center + Vector3(0, roof_y + 0.08f, zc), Vector3(0.46f, 0.16f, outer_len * 0.66f), steel, 5.0f, 0.8f);
					b.add_box(tile_center + Vector3(0, roof_y + 0.20f, zc - 0.24f), Vector3(0.42f, 0.08f, 0.04f), Color(0.84f, 0.68f, 0.24f), 6.0f, 0.80f);
					if (roof_y >= 1.2f) {
						// Mount beacon cleanly on short corner mast far from solar array & sign
						b.add_box(tile_center + Vector3(0.19f, roof_y + 0.195f, zc + 0.25f), Vector3(0.018f, 0.07f, 0.018f), steel, 5.0f, 0.85f);
						HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0.19f, roof_y + 0.245f, zc + 0.25f), 0.032f);
					}
					if (era >= 3) {
						HouseDetail3D::AddRoofSolarArray(b, tile_center + Vector3(0, roof_y + 0.16f, zc + 0.05f), 0, 0.30f, 0.22f, 2, silver);
					} else {
						HouseDetail3D::AddRoofSatDish(b, tile_center + Vector3(-0.12f, roof_y + 0.16f, zc + 0.08f), 0, 0.9f, silver, steel);
					}
				} else {
					b.add_pitched_roof(tile_center + Vector3(0, roof_y, zc), bw, outer_len, 0.20f, false, r_c, 2.0f, 0.52f, &wall, 0.0f, wall_d);
					HouseDetail3D::AddChimneyStack(b, tile_center + Vector3(0.22f, roof_y + 0.04f, zc - 0.12f), 0, 0.07f, 0.20f, 0.07f, brick_red, limestone, 2, true);
					if (era == 1) {
						HouseDetail3D::AddRoofTVAntenna(b, tile_center + Vector3(-0.16f, roof_y + 0.10f, zc), 0, 0.15f, silver);
					}
				}
			} else {
				if (design == 1 || design == 3) {
					// Turquoise resort pool deck with coping rim & patio umbrella
					b.add_box(tile_center + Vector3(0, 0.088f, 0.34f), Vector3(0.60f, 0.026f, 0.24f), limestone, 7.0f, 0.0f);
					b.add_box(tile_center + Vector3(0, 0.100f, 0.34f), Vector3(0.54f, 0.018f, 0.19f), Color(0.22f, 0.62f, 0.86f), 6.0f, 0.2f);
					HouseDetail3D::AddPatioUmbrella(b, tile_center + Vector3(-0.34f, 0.08f, 0.34f), 0.12f, 0.075f, Color(0.18f, 0.52f, 0.78f), awning_cream, iron, limestone);
				} else {
					HouseDetail3D::AddPlanterBox(b, tile_center + Vector3(-0.18f, 0.0f, 0.435f), 0, 0.22f, 0.055f, 0.06f, limestone, leaf_col, true);
					HouseDetail3D::AddPlanterBox(b, tile_center + Vector3( 0.18f, 0.0f, 0.435f), 0, 0.22f, 0.055f, 0.06f, limestone, leaf_col, true);
				}
				if (is_modern) {
					b.add_box(tile_center + Vector3(0, roof_y + 0.06f, zc), Vector3(0.42f, 0.12f, outer_len * 0.60f), concrete, 5.0f, 0.1f);
					HouseDetail3D::AddRoofUnitHVAC(b, tile_center + Vector3(0.0f, roof_y + 0.12f, zc), 0, 0.18f, 0.07f, 0.16f, concrete, steel);
				} else {
					b.add_pitched_roof(tile_center + Vector3(0, roof_y, zc), bw, outer_len, 0.20f, false, r_c, 2.0f, 0.52f, &wall, 0.0f, wall_d);
				}
			}
			return;
		}

		case Godot3DHouseKind::OfficeTall: {
			float bw = 0.68f, bd = 0.68f;
			b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(bw + 0.06f, 0.08f, bd + 0.06f), plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.92f, 0.92f, Color(0.60f, 0.59f, 0.56f), concrete);
			// Plaza planters, street furniture & lamp along front sidewalk edge
			HouseDetail3D::AddPlanterBox(b, rpos(-0.24f, 0.0f, 0.41f), rot, 0.14f, 0.048f, 0.06f, limestone, leaf_col, false);
			HouseDetail3D::AddPlanterBox(b, rpos( 0.24f, 0.0f, 0.41f), rot, 0.14f, 0.048f, 0.06f, limestone, leaf_col, false);
			HouseDetail3D::AddLampPost(b, rpos(0.38f, 0.0f, 0.40f), 0.18f, iron, lamp_warm);
			HouseDetail3D::AddStreetFurniture(b, rpos(-0.37f, 0.015f, 0.39f), rot, 1, steel, iron);

			if (era <= 1) {
				// Era 0 (<1955 Art Deco) & Era 1 (1955-1974 Precast Concrete/Travertine) — always use windowed mat=0!
				Color w = (era == 0) ? ((design & 1) ? limestone : sandstone) : ((design & 1) ? Color(0.74f, 0.72f, 0.68f) : Color(0.64f, 0.66f, 0.68f));
				float m = 0.0f;
				float d = (era == 0) ? 0.45f : 0.48f;
				float bh = 1.05f + static_cast<float>(era) * 0.18f + (design & 1) * 0.14f;
				rbox(0, 0.18f, 0, bw + 0.02f, 0.20f, bd + 0.02f, Color(0.52f, 0.50f, 0.46f), 7.0f, 0.0f);
				// Lobby canopy & glowing entrance
				rbox(0, 0.22f, bd * 0.5f + 0.045f, 0.28f, 0.032f, 0.09f, (era == 0) ? gold : steel, 5.0f, 0.85f);
				rbox(0, 0.14f, bd * 0.5f + 0.015f, 0.18f, 0.12f, 0.018f, Color(0.60f, 0.50f, 0.30f), 6.0f, 0.72f);
				rbox(0, 0.14f, bd * 0.5f + 0.025f, 0.014f, 0.12f, 0.008f, iron, 5.0f, 0.85f);

				if (design == 1) {
					// Twin limestone/concrete stepped shafts bridged at mid-height
					rbox(-0.18f, 0.28f + bh * 0.45f, 0, 0.28f, bh * 0.90f, 0.56f, w, m, d);
					rbox( 0.18f, 0.28f + bh * 0.45f, 0, 0.28f, bh * 0.90f, 0.56f, w, m, d);
					rbox(0, 0.28f + bh * 0.50f, 0, 0.12f, 0.26f, 0.34f, steel, 5.0f, 0.8f);
					rbox(-0.18f, 0.28f + bh * 0.90f + 0.018f, 0, 0.31f, 0.036f, 0.59f, limestone, 7.0f, 0.0f);
					rbox( 0.18f, 0.28f + bh * 0.90f + 0.018f, 0, 0.31f, 0.036f, 0.59f, limestone, 7.0f, 0.0f);
					HouseDetail3D::AddRoofWaterTower(b, rpos(-0.18f, 0.28f + bh * 0.90f + 0.036f, -0.10f), 0.07f, 0.08f, 0.12f, steel, timber, slate);
					HouseDetail3D::AddAviationBeacon(b, rpos(0.18f, 0.28f + bh * 0.90f + 0.055f, 0.0f), 0.030f);
				} else if (design == 4) {
					// Cylindrical Art-Deco Rotunda / Mid-Century Drum Tower
					b.add_prism_cone(tile_center + Vector3(0, 0.28f, 0), 0.31f, 0.29f, bh * 0.78f, 12, w, m, d);
					b.add_prism_cone(tile_center + Vector3(0, 0.28f + bh * 0.78f, 0), 0.32f, 0.32f, 0.035f, 12, limestone, 7.0f, 0.0f);
					b.add_prism_cone(tile_center + Vector3(0, 0.28f + bh * 0.78f, 0), 0.23f, 0.18f, bh * 0.24f, 12, limestone, 7.0f, 0.0f);
					HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0, 0.28f + bh * 1.02f + 0.025f, 0), 0.030f);
				} else if (design == 3) {
					// Cruciform Cross-Plan Tower
					rbox(0, 0.28f + bh * 0.5f, 0, 0.64f, bh, 0.32f, w, m, d);
					rbox(0, 0.28f + bh * 0.5f, 0, 0.32f, bh, 0.64f, w, m, d);
					rbox(0, 0.28f + bh + 0.08f, 0, 0.24f, 0.16f, 0.24f, limestone, 7.0f, 0.0f);
					HouseDetail3D::AddRoofUnitHVAC(b, rpos(0.0f, 0.28f + bh + 0.16f, 0.0f), rot, 0.14f, 0.06f, 0.14f, concrete, steel);
					HouseDetail3D::AddAviationBeacon(b, rpos(0.0f, 0.28f + bh + 0.24f, 0.0f), 0.030f);
				} else {
					// Setback Step-Tower + Vertical Corner Pilasters + Cornice Bands + Pyramidal Crown / Spire
					rbox(0, 0.28f + bh * 0.38f, 0, bw * 0.90f, bh * 0.76f, bd * 0.90f, w, m, d);
					for (float sx : {-1.0f, 1.0f}) {
						for (float sz : {-1.0f, 1.0f}) {
							rbox(sx * bw * 0.44f, 0.28f + bh * 0.38f, sz * bd * 0.44f, 0.045f, bh * 0.76f, 0.045f, limestone, 7.0f, 0.0f);
						}
					}
					float y2 = 0.28f + bh * 0.76f;
					rbox(0, y2 + 0.015f, 0, bw * 0.95f, 0.03f, bd * 0.95f, limestone, 7.0f, 0.0f);
					rbox(0, y2 + bh * 0.15f, 0, bw * 0.64f, bh * 0.30f, bd * 0.64f, ShadeCol(w, 1.04f), m, d);
					float y3 = y2 + bh * 0.30f;
					if (design == 2) {
						b.add_prism_cone(tile_center + Vector3(0, y3, 0), 0.24f, 0.02f, 0.26f, 4, limestone, 7.0f, 0.0f, kPi * 0.25f);
						HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0, y3 + 0.27f, 0), 0.030f);
					} else {
						rbox(0, y3 + 0.08f, 0, bw * 0.38f, 0.16f, bd * 0.38f, limestone, 7.0f, 0.0f);
						b.add_prism_cone(tile_center + Vector3(0, y3 + 0.16f, 0), 0.020f, 0.004f, 0.26f, 6, (era == 0) ? gold : steel, 5.0f, 0.8f);
						HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0, y3 + 0.43f, 0), 0.030f);
					}
					if (era == 0 && design != 2) {
						HouseDetail3D::AddRoofWaterTower(b, rpos(-0.22f, y2 + 0.03f, -0.22f), 0.055f, 0.06f, 0.095f, steel, timber, slate);
					}
					if (era == 1) {
						HouseDetail3D::AddRoofTVAntenna(b, rpos(0.20f, y2 + 0.03f, -0.18f), rot, 0.16f, silver);
					}
				}
				return;
			}

			// Era 2 (1975-1999) & Era 3 (2000+): 8 distinct glass/steel skyscraper silhouettes
			static constexpr Color kGlass[4] = {
				Color(0.28f, 0.48f, 0.62f), Color(0.32f, 0.56f, 0.76f),
				Color(0.46f, 0.38f, 0.30f), Color(0.22f, 0.44f, 0.42f),
			};
			Color gcol = kGlass[(m_rnd >> 3) & 3U];
			float bh = (era == 3 ? 1.66f : 1.44f) + ((m_rnd >> 9) & 3U) * 0.18f;
			rbox(0, 0.19f, 0, bw + 0.03f, 0.22f, bd + 0.03f, steel, 5.0f, 0.8f);
			rbox(0, 0.24f, bd * 0.5f + 0.055f, 0.34f, 0.03f, 0.10f, silver, 5.0f, 0.85f);
			rbox(0, 0.145f, bd * 0.5f + 0.02f, 0.24f, 0.13f, 0.018f, Color(0.60f, 0.50f, 0.30f), 6.0f, 0.72f);
			rbox(-0.06f, 0.145f, bd * 0.5f + 0.030f, 0.014f, 0.13f, 0.008f, iron, 5.0f, 0.85f);
			rbox( 0.06f, 0.145f, bd * 0.5f + 0.030f, 0.014f, 0.13f, 0.008f, iron, 5.0f, 0.85f);

			if (design == 0 || design == 7) {
				// 0: Classic Setback Glass Skyscraper | 7: Cathedral Spire Skyscraper w/ Lit Crown
				rbox(0, 0.30f + bh * 0.34f, 0, bw * 0.92f, bh * 0.68f, bd * 0.92f, gcol, 1.0f, 0.2f);
				// Mechanical louver belt mid-tower + corner silver pilasters
				HouseDetail3D::AddMechanicalBand(b, rpos(0, 0.30f + bh * 0.34f, 0), rot, bw * 0.92f, bd * 0.92f, 0.055f, steel);
				for (float sx : {-1.0f, 1.0f}) {
					for (float sz : {-1.0f, 1.0f}) {
						rbox(sx * bw * 0.455f, 0.30f + bh * 0.34f, sz * bd * 0.455f, 0.032f, bh * 0.68f, 0.032f, silver, 5.0f, 0.85f);
					}
				}
				float y2 = 0.30f + bh * 0.68f;
				rbox(0, y2 + 0.025f, 0, bw * 0.96f, 0.05f, bd * 0.96f, silver, 5.0f, 0.8f);
				HouseDetail3D::AddParapetCoping(b, rpos(0, y2 + 0.05f, 0), rot, bw * 0.94f, bd * 0.94f, 0.028f, 0.018f, silver, 5.0f, 0.85f);
				rbox(0, y2 + 0.05f + bh * 0.15f, 0, bw * 0.70f, bh * 0.30f, bd * 0.70f, ShadeCol(gcol, 1.08f), 1.0f, 0.2f);
				float y3 = y2 + 0.05f + bh * 0.30f;
				Color crown_col = (design == 7) ? Color(0.80f, 0.72f, 0.44f) : silver;
				rbox(0, y3 + 0.07f, 0, bw * 0.38f, 0.14f, bd * 0.38f, crown_col, (design == 7) ? 6.0f : 5.0f, (design == 7) ? 0.78f : 0.85f);
				HouseDetail3D::AddTowerCoolingUnit(b, rpos(-0.14f, y2 + 0.05f, -0.14f), rot, 0.11f, 0.06f, 0.11f, concrete, steel);
				if (era >= 3) {
					HouseDetail3D::AddRoofSolarArray(b, rpos(0.0f, y3 + 0.14f, 0.0f), rot, 0.22f, 0.18f, 2, silver);
				}
				float sp_h = (design == 7) ? 0.38f : 0.26f;
				b.add_prism_cone(tile_center + Vector3(0, y3 + 0.14f, 0), 0.02f, 0.004f, sp_h, 6, silver, 5.0f, 0.8f);
				HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0, y3 + 0.14f + sp_h + 0.015f, 0), 0.032f);
			} else if (design == 1) {
				// 1: Twin Glass Towers Joined by Mid-Air Skybridge
				rbox(-0.18f, 0.30f + bh * 0.48f, 0, 0.28f, bh * 0.96f, 0.56f, gcol, 1.0f, 0.2f);
				rbox( 0.18f, 0.30f + bh * 0.42f, 0, 0.28f, bh * 0.84f, 0.56f, ShadeCol(gcol, 1.05f), 1.0f, 0.2f);
				HouseDetail3D::AddMechanicalBand(b, rpos(-0.18f, 0.30f + bh * 0.48f, 0), rot, 0.28f, 0.56f, 0.048f, steel);
				HouseDetail3D::AddMechanicalBand(b, rpos( 0.18f, 0.30f + bh * 0.48f, 0), rot, 0.28f, 0.56f, 0.048f, steel);
				rbox(0, 0.30f + bh * 0.54f, 0, 0.12f, 0.24f, 0.30f, glass_blue, 6.0f, 0.2f);
				rbox(0, 0.30f + bh * 0.54f - 0.12f, 0, 0.14f, 0.025f, 0.32f, silver, 5.0f, 0.85f);
				HouseDetail3D::AddParapetCoping(b, rpos(-0.18f, 0.30f + bh * 0.96f, 0), rot, 0.28f, 0.56f, 0.026f, 0.016f, silver, 5.0f, 0.85f);
				HouseDetail3D::AddTowerCoolingUnit(b, rpos(-0.18f, 0.30f + bh * 0.96f, -0.06f), rot, 0.16f, 0.07f, 0.16f, concrete, steel);
				HouseDetail3D::AddAviationBeacon(b, rpos(-0.18f, 0.30f + bh * 0.96f + 0.10f, 0.08f), 0.030f);
				if (era == 2) {
					HouseDetail3D::AddRoofSatDish(b, rpos(0.18f, 0.30f + bh * 0.84f, 0.0f), rot, 0.95f, silver, steel);
				} else if (era >= 3) {
					HouseDetail3D::AddRoofSolarArray(b, rpos(0.18f, 0.30f + bh * 0.84f, 0.0f), rot, 0.20f, 0.24f, 2, silver);
				}
			} else if (design == 2) {
				// 2: Slanted Asymmetric Sculpted Crown Skyscraper w/ Lit Crown Strip
				rbox(-0.08f, 0.30f + bh * 0.44f, 0, 0.44f, bh * 0.88f, 0.58f, gcol, 1.0f, 0.15f);
				rbox( 0.14f, 0.30f + bh * 0.54f, 0, 0.28f, bh * 1.08f, 0.54f, ShadeCol(gcol, 1.12f), 1.0f, 0.15f);
				HouseDetail3D::AddMechanicalBand(b, rpos(-0.08f, 0.30f + bh * 0.44f, 0), rot, 0.44f, 0.58f, 0.048f, steel);
				HouseDetail3D::AddMechanicalBand(b, rpos( 0.14f, 0.30f + bh * 0.62f, 0), rot, 0.28f, 0.54f, 0.048f, steel);
				rbox(0.14f, 0.30f + bh * 1.08f + 0.015f, 0, 0.30f, 0.03f, 0.56f, Color(0.62f, 0.74f, 0.88f), 6.0f, 0.76f);
				b.add_prism_cone(rpos(0.14f, 0.30f + bh * 1.08f, 0), 0.018f, 0.004f, 0.32f, 6, silver, 5.0f, 0.8f);
				HouseDetail3D::AddAviationBeacon(b, rpos(0.14f, 0.30f + bh * 1.08f + 0.335f, 0), 0.032f);
			} else if (design == 3) {
				// 3: Cruciform Fin-Core Glass Skyscraper (offset one wing height by 0.008f to avoid roof z-fighting)
				rbox(0, 0.30f + bh * 0.48f, 0, 0.64f, bh * 0.96f, 0.32f, gcol, 1.0f, 0.2f);
				rbox(0, 0.30f + (bh * 0.96f + 0.008f) * 0.5f, 0, 0.32f, bh * 0.96f + 0.008f, 0.64f, ShadeCol(gcol, 1.05f), 1.0f, 0.2f);
				HouseDetail3D::AddMechanicalBand(b, rpos(0, 0.30f + bh * 0.46f, 0), rot, 0.64f, 0.32f, 0.048f, steel);
				rbox(0, 0.30f + bh * 0.96f + 0.075f, 0, 0.26f, 0.14f, 0.26f, silver, 5.0f, 0.8f);
				HouseDetail3D::AddAviationBeacon(b, rpos(0, 0.30f + bh * 0.96f + 0.16f, 0), 0.032f);
			} else if (design == 4) {
				// 4: Cylindrical Glass Drum Skyscraper w/ Helipad 'H' Crown
				b.add_prism_cone(tile_center + Vector3(0, 0.30f, 0), 0.31f, 0.29f, bh * 0.92f, 12, gcol, 1.0f, 0.2f);
				b.add_prism_cone(tile_center + Vector3(0, 0.30f + bh * 0.46f, 0), 0.312f, 0.312f, 0.042f, 12, steel, 2.0f, 0.82f);
				float ry = 0.30f + bh * 0.92f;
				b.add_prism_cone(tile_center + Vector3(0, ry, 0), 0.28f, 0.28f, 0.05f, 12, silver, 5.0f, 0.8f);
				// Crisp painted yellow helipad 'H' + corner beacons
				b.add_box(tile_center + Vector3(-0.07f, ry + 0.054f, 0.0f), Vector3(0.028f, 0.008f, 0.16f), Color(0.96f, 0.84f, 0.16f), 5.0f, 0.2f);
				b.add_box(tile_center + Vector3( 0.07f, ry + 0.054f, 0.0f), Vector3(0.028f, 0.008f, 0.16f), Color(0.96f, 0.84f, 0.16f), 5.0f, 0.2f);
				b.add_box(tile_center + Vector3( 0.00f, ry + 0.054f, 0.0f), Vector3(0.14f, 0.008f, 0.028f), Color(0.96f, 0.84f, 0.16f), 5.0f, 0.2f);
				HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0.22f, ry + 0.07f, 0.0f), 0.026f);
			} else if (design == 5) {
				// 5: Landmark Exterior Panoramic Glass Elevator Skyscraper
				rbox(0, 0.30f + bh * 0.48f, -0.02f, 0.64f, bh * 0.96f, 0.54f, gcol, 1.0f, 0.25f);
				HouseDetail3D::AddMechanicalBand(b, rpos(0, 0.30f + bh * 0.48f, -0.02f), rot, 0.64f, 0.54f, 0.048f, steel);
				rbox(0, 0.30f + bh * 0.48f,  0.29f, 0.14f, bh * 0.92f, 0.08f, silver, 5.0f, 0.8f);
				rbox(-0.078f, 0.30f + bh * 0.48f, 0.29f, 0.016f, bh * 0.94f, 0.06f, steel, 5.0f, 0.85f);
				rbox( 0.078f, 0.30f + bh * 0.48f, 0.29f, 0.016f, bh * 0.94f, 0.06f, steel, 5.0f, 0.85f);
				rbox(0, 0.30f + bh * 0.48f,  0.335f, 0.09f, 0.12f, 0.03f, Color(0.82f, 0.68f, 0.34f), 6.0f, 0.78f);
				rbox(0, 0.30f + bh * 0.96f + 0.06f, 0, 0.40f, 0.12f, 0.36f, steel, 5.0f, 0.8f);
				HouseDetail3D::AddAviationBeacon(b, rpos(0, 0.30f + bh * 0.96f + 0.14f, 0), 0.030f);
			} else {
				// 6: Cantilevered Mid-Rise Sky-Garden Notch Tower w/ Pergola Terrace
				rbox(0, 0.30f + bh * 0.26f, 0, 0.62f, bh * 0.52f, 0.62f, gcol, 1.0f, 0.2f);
				float ym = 0.30f + bh * 0.52f;
				rbox(-0.08f, ym + 0.12f, -0.08f, 0.42f, 0.24f, 0.42f, steel, 5.0f, 0.8f);
				b.add_foliage_cluster(rpos(0.18f, ym + 0.08f, 0.18f), 0.09f, 0.07f, 0.09f, 6, leaf_col, 3.0f);
				HouseDetail3D::AddRoofPergola(b, rpos(0.18f, ym, -0.14f), rot, 0.16f, 0.18f, 0.11f, timber, leaf_col);
				rbox(0.28f, ym + 0.035f, 0.0f, 0.012f, 0.05f, 0.56f, silver, 5.0f, 0.85f);
				rbox(0, ym + 0.24f + bh * 0.22f, 0, 0.58f, bh * 0.44f, 0.58f, ShadeCol(gcol, 1.08f), 1.0f, 0.2f);
				float yt = ym + 0.24f + bh * 0.44f;
				HouseDetail3D::AddParapetCoping(b, rpos(0, yt, 0), rot, 0.58f, 0.58f, 0.028f, 0.018f, silver, 5.0f, 0.85f);
				if (era >= 3) {
					HouseDetail3D::AddRoofSolarArray(b, rpos(0.0f, yt, 0.0f), rot, 0.36f, 0.24f, 2, silver);
				}
				HouseDetail3D::AddAviationBeacon(b, rpos(0.20f, yt + 0.04f, -0.20f), 0.030f);
			}
			return;
		}

		case Godot3DHouseKind::OfficeWide: {
			// Seamless 2x1 Wide Office joining cleanly at x = ±0.50 (sub_x = 0 West, sub_x = 1 East)
			float seam_x = sub_x ? -0.50f : 0.50f;
			bool modern_g = (era >= 2);
			Color wall = (era == 0) ? limestone : (era == 1 ? concrete : kModernWalls[design % 5]);
			float mat = modern_g ? 1.0f : 0.0f;
			float det = modern_g ? 0.2f : 0.45f;
			float bh = (era >= 3 ? 1.30f : 1.06f) + (design & 1) * 0.14f;

			if (design == 1) {
				// 1: Monolithic Horizontal Slab right across the seam
				float xc = seam_x + (sub_x ? 0.46f : -0.46f);
				b.add_box(tile_center + Vector3(xc, 0.04f, 0), Vector3(0.92f, 0.08f, 0.74f), plinth, 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(xc, 0.17f, 0), Vector3(0.92f, 0.18f, 0.68f), steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(xc, 0.26f + bh * 0.5f, 0), Vector3(0.90f, bh, 0.62f), wall, mat, det);
				// Mid-height architectural spandrel band
				b.add_box(tile_center + Vector3(xc, 0.26f + bh * 0.5f, 0), Vector3(0.90f, 0.04f, 0.65f), silver, 5.0f, 0.85f);
				b.add_box(tile_center + Vector3(xc, 0.26f + bh + 0.05f, 0), Vector3(0.76f, 0.10f, 0.42f), silver, 5.0f, 0.8f);
				HouseDetail3D::AddRoofUnitHVAC(b, tile_center + Vector3(xc + (sub_x == 1 ? 0.18f : 0.0f), 0.26f + bh + 0.10f, 0), 0, 0.22f, 0.07f, 0.18f, concrete, steel);
				if (era >= 3 && sub_x == 1) {
					HouseDetail3D::AddRoofSolarArray(b, tile_center + Vector3(xc - 0.18f, 0.26f + bh + 0.10f, 0.0f), 0, 0.28f, 0.18f, 2, silver);
				}
			} else if (design == 2) {
				// 2: Asymmetric West Tower + East Low Terraced Atrium Wing
				b.add_box(tile_center + Vector3(seam_x + (sub_x ? 0.42f : -0.42f), 0.04f, 0), Vector3(0.84f, 0.08f, 0.72f), plinth, 7.0f, 0.0f);
				if (sub_x == 0) {
					b.add_box(tile_center + Vector3(0.08f, 0.08f + bh * 0.55f, 0), Vector3(0.84f, bh * 1.10f, 0.64f), wall, mat, det);
					b.add_box(tile_center + Vector3(0.08f, 0.08f + bh * 1.10f + 0.05f, 0), Vector3(0.46f, 0.10f, 0.40f), steel, 5.0f, 0.8f);
					HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(0.08f, 0.08f + bh * 1.10f + 0.12f, 0), 0.032f);
				} else {
					b.add_box(tile_center + Vector3(-0.08f, 0.34f, 0), Vector3(0.84f, 0.52f, 0.64f), wall, mat, det);
					b.add_box(tile_center + Vector3(-0.08f, 0.64f, 0), Vector3(0.62f, 0.08f, 0.42f), glass_blue, 6.0f, 0.2f);
					b.add_box(tile_center + Vector3(-0.08f, 0.60f, 0.28f), Vector3(0.74f, 0.035f, 0.03f), silver, 5.0f, 0.85f);
					b.add_foliage_cluster(tile_center + Vector3(0.18f, 0.65f, 0.18f), 0.07f, 0.06f, 0.07f, 6, leaf_col, 3.0f);
				}
			} else {
				// 0 & 3: Twin-Wing Corporate HQ Linked Seamlessly Across Center Skybridge
				b.add_box(tile_center + Vector3(seam_x + (sub_x ? 0.44f : -0.44f), 0.04f, 0), Vector3(0.88f, 0.08f, 0.74f), plinth, 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(seam_x + (sub_x ? 0.42f : -0.42f), 0.17f, 0), Vector3(0.84f, 0.18f, 0.68f), steel, 5.0f, 0.8f);
				float sby = (design == 3) ? 0.52f : 0.68f;
				b.add_box(tile_center + Vector3(sub_x ? -0.34f : 0.34f, sby, 0), Vector3(0.32f, 0.36f, 0.36f), glass_blue, 6.0f, 0.2f);
				b.add_box(tile_center + Vector3(sub_x ? -0.34f : 0.34f, sby - 0.18f, 0), Vector3(0.32f, 0.03f, 0.40f), silver, 5.0f, 0.85f);
				float wx = sub_x ? 0.06f : -0.06f;
				b.add_box(tile_center + Vector3(wx, 0.26f + bh * 0.5f, 0), Vector3(0.68f, bh, 0.62f), wall, mat, det);
				if (modern_g) {
					HouseDetail3D::AddMechanicalBand(b, tile_center + Vector3(wx, 0.26f + bh * 0.50f, 0), 0, 0.68f, 0.62f, 0.048f, steel);
				}
				b.add_box(tile_center + Vector3(wx, 0.26f + bh + 0.04f, 0), Vector3(0.50f, 0.08f, 0.44f), steel, 5.0f, 0.8f);
				if (era <= 1 && sub_x == 0) {
					HouseDetail3D::AddRoofWaterTower(b, tile_center + Vector3(wx - 0.12f, 0.26f + bh + 0.08f, -0.10f), 0.055f, 0.065f, 0.095f, steel, timber, slate);
				} else if (era >= 3 && sub_x == 1) {
					HouseDetail3D::AddRoofSolarArray(b, tile_center + Vector3(wx, 0.26f + bh + 0.08f, 0.0f), 0, 0.34f, 0.22f, 2, silver);
				}
				HouseDetail3D::AddAviationBeacon(b, tile_center + Vector3(wx + 0.19f, 0.26f + bh + 0.10f, -0.16f), 0.028f);
			}
			// Street frontage courtyard paving, planters, bike rack & lamp grounded on sidewalk
			HouseDetail3D::AddCourtyardPaving(b, tile_center + Vector3(seam_x + (sub_x ? 0.47f : -0.47f), 0.0f, 0.0f), 0, 0.94f, 0.92f, Color(0.60f, 0.59f, 0.56f), concrete);
			HouseDetail3D::AddPlanterBox(b, tile_center + Vector3(sub_x ? 0.22f : -0.22f, 0.0f, 0.41f), 0, 0.16f, 0.048f, 0.06f, limestone, leaf_col, false);
			HouseDetail3D::AddLampPost(b, tile_center + Vector3(sub_x ? 0.36f : -0.36f, 0.0f, 0.41f), 0.18f, iron, lamp_warm);
			HouseDetail3D::AddStreetFurniture(b, tile_center + Vector3(sub_x ? -0.18f : 0.18f, 0.015f, 0.42f), 0, 1, steel, iron);
			return;
		}

		case Godot3DHouseKind::OfficeMedium: {
			// 6 Distinct Mid-Rise Office Designs tailored by era
			static constexpr Color kMedGlass[4] = {
				Color(0.28f, 0.48f, 0.62f), Color(0.32f, 0.56f, 0.76f),
				Color(0.46f, 0.38f, 0.30f), Color(0.22f, 0.44f, 0.42f),
			};
			float bh = (era >= 2) ? 0.90f : 0.76f;
			Color mcol = (era == 0) ? ((design & 1) ? limestone : brick_red)
				: (era == 1 ? concrete : kMedGlass[(m_rnd >> 3) & 3U]);
			float mmat = (era >= 2) ? 1.0f : 0.0f;
			float mdet = (era >= 2) ? 0.2f : (mcol == brick_red ? 0.15f : 0.48f);

			rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.78f, plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.94f, 0.94f, Color(0.60f, 0.59f, 0.56f), concrete);
			rbox(0, 0.16f, 0, 0.74f, 0.16f, 0.74f, Color(0.40f, 0.42f, 0.46f), 5.0f, 0.8f);
			rbox(0, 0.17f, 0.40f, 0.36f, 0.03f, 0.12f, steel, 5.0f, 0.8f);
			rbox(0, 0.125f, 0.375f, 0.26f, 0.09f, 0.018f, Color(0.72f, 0.60f, 0.34f), 6.0f, 0.74f);
			HouseDetail3D::AddPlanterBox(b, rpos(-0.28f, 0.0f, 0.42f), rot, 0.12f, 0.048f, 0.06f, limestone, leaf_col, false);
			HouseDetail3D::AddLampPost(b, rpos(0.34f, 0.0f, 0.42f), 0.18f, iron, lamp_warm);
			HouseDetail3D::AddStreetFurniture(b, rpos(0.22f, 0.015f, 0.42f), rot, 1, steel, iron);

			if (design == 1) {
				// 1: L-shaped Executive Office w/ Corner Plaza Tree & Bench
				rbox(-0.14f, 0.24f + bh * 0.5f, 0, 0.42f, bh, 0.68f, mcol, mmat, mdet);
				rbox( 0.12f, 0.24f + bh * 0.5f, -0.14f, 0.40f, bh, 0.40f, mcol, mmat, mdet);
				HouseDetail3D::AddParapetCoping(b, rpos(-0.14f, 0.24f + bh, 0), rot, 0.42f, 0.68f, 0.035f, 0.025f, concrete, 5.0f, 0.12f);
				HouseDetail3D::AddParkBench(b, rpos(0.20f, 0.24f, 0.10f), rot, timber, iron);
				b.add_foliage_cluster(rpos(0.20f, 0.34f, 0.22f), 0.09f, 0.08f, 0.09f, 6, leaf_col, 3.0f);
			} else if (design == 2) {
				// 2: Stepped-Podium Mid-Rise w/ Recessed Top Floor & Terrace Railing
				rbox(0, 0.24f + bh * 0.35f, 0, 0.70f, bh * 0.70f, 0.70f, mcol, mmat, mdet);
				float yp = 0.24f + bh * 0.70f;
				HouseDetail3D::AddParapetCoping(b, rpos(0, yp, 0), rot, 0.70f, 0.70f, 0.042f, 0.022f, silver, 5.0f, 0.85f);
				rbox(0, 0.24f + bh * 0.86f, 0, 0.50f, bh * 0.32f, 0.50f, ShadeCol(mcol, 1.06f), mmat, mdet);
				if (era >= 3) {
					HouseDetail3D::AddPlanterBox(b, rpos(-0.24f, yp, 0.26f), rot, 0.14f, 0.035f, 0.06f, limestone, leaf_col, false);
					HouseDetail3D::AddRoofPergola(b, rpos(0.20f, yp, 0.20f), rot, 0.16f, 0.16f, 0.10f, timber, leaf_col);
					HouseDetail3D::AddRoofSolarArray(b, rpos(0, 0.24f + bh * 1.02f, 0), rot, 0.34f, 0.20f, 2, silver);
				}
			} else if (design == 3) {
				// 3: Twin-Wing Bridged Office Pavilion
				rbox(-0.20f, 0.24f + bh * 0.5f, 0, 0.28f, bh, 0.64f, mcol, mmat, mdet);
				rbox( 0.20f, 0.24f + bh * 0.5f, 0, 0.28f, bh, 0.64f, mcol, mmat, mdet);
				rbox(0, 0.24f + bh * 0.55f, 0, 0.14f, bh * 0.40f, 0.34f, glass_blue, 6.0f, 0.2f);
				HouseDetail3D::AddRoofUnitHVAC(b, rpos(-0.20f, 0.24f + bh, -0.10f), rot, 0.14f, 0.06f, 0.16f, concrete, steel);
				if (era == 2) {
					HouseDetail3D::AddRoofSatDish(b, rpos(0.20f, 0.24f + bh, 0.0f), rot, 0.85f, silver, steel);
				}
			} else if (design == 4) {
				// 4: Horizontal Sunshade-Louver Ribbon-Window Office
				rbox(0, 0.24f + bh * 0.5f, 0, 0.68f, bh, 0.66f, mcol, mmat, mdet);
				for (int lv = 1; lv <= 3; lv++) {
					rbox(0, 0.24f + static_cast<float>(lv) * (bh * 0.25f), 0, 0.73f, 0.03f, 0.71f, concrete, 5.0f, 0.1f);
				}
				HouseDetail3D::AddRoofUnitHVAC(b, rpos(0.14f, 0.24f + bh, -0.10f), rot, 0.16f, 0.065f, 0.16f, concrete, steel);
				if (era >= 3) {
					HouseDetail3D::AddRoofSolarArray(b, rpos(-0.14f, 0.24f + bh, 0.04f), rot, 0.26f, 0.22f, 2, silver);
				}
			} else if (design == 5) {
				// 5: Corner-Rotunda Office Block
				rbox(0, 0.24f + bh * 0.46f, -0.05f, 0.66f, bh * 0.92f, 0.56f, mcol, mmat, mdet);
				b.add_prism_cone(rpos(0, 0.24f, 0.20f), 0.22f, 0.20f, bh * 1.06f, 10, (era >= 2 ? glass_blue : limestone), (era >= 2 ? 6.0f : 7.0f), 0.2f);
				b.add_prism_cone(rpos(0, 0.24f + bh * 1.06f, 0.20f), 0.22f, 0.22f, 0.03f, 10, silver, 5.0f, 0.85f);
			} else {
				// 0: Classic Symmetrical Commercial Office w/ Parapet, Water Tank (Era 0) or HVAC/Solar
				rbox(0, 0.24f + bh * 0.5f, 0, 0.68f, bh, 0.66f, mcol, mmat, mdet);
				rbox(0, 0.24f + bh + 0.02f, 0, 0.72f, 0.04f, 0.70f, concrete, 5.0f, 0.1f);
				HouseDetail3D::AddParapetCoping(b, rpos(0, 0.28f + bh, 0), rot, 0.70f, 0.68f, 0.035f, 0.028f, limestone, 7.0f, 0.0f);
				if (era == 0) {
					HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.24f, 0), rot, 0.68f, 0.66f, bh, limestone, 6);
					HouseDetail3D::AddRoofWaterTower(b, rpos(-0.16f, 0.28f + bh, -0.14f), 0.065f, 0.075f, 0.11f, steel, timber, slate);
					rbox(0.14f, 0.28f + bh + 0.055f, 0.12f, 0.16f, 0.11f, 0.16f, concrete, 5.0f, 0.1f);
				} else {
					HouseDetail3D::AddRoofUnitHVAC(b, rpos(-0.14f, 0.28f + bh, -0.12f), rot, 0.18f, 0.075f, 0.18f, concrete, steel);
					if (era == 1) {
						HouseDetail3D::AddRoofTVAntenna(b, rpos(0.16f, 0.28f + bh, -0.12f), rot, 0.15f, silver);
					} else if (era == 2) {
						HouseDetail3D::AddRoofSatDish(b, rpos(0.16f, 0.28f + bh, -0.12f), rot, 0.9f, silver, steel);
					} else {
						HouseDetail3D::AddRoofSolarArray(b, rpos(0.12f, 0.28f + bh, 0.12f), rot, 0.30f, 0.22f, 2, silver);
					}
				}
			}
			return;
		}

		case Godot3DHouseKind::ShopsAndOffices: {
			// 8 Distinct Commercial High-Street Designs with Striped Awnings, Glowing Displays & Sidewalk Life
			Color awn = kAwnings[m_rnd & 3U];
			Color awn2 = kAwnings[(m_rnd + 1U) & 3U];
			Color wall = (era == 0) ? wall_pal : ((era == 1) ? sandstone : Color(0.76f, 0.78f, 0.80f));
			float wall_m = (era >= 3 && (design & 1)) ? 1.0f : 0.0f;
			float wall_d = (wall_m > 0.5f) ? 0.22f : ((wall == brick_red) ? 0.15f : 0.45f);
			float up_h = 0.44f + static_cast<float>(era) * 0.05f;

			rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.78f, plinth, 7.0f, 0.0f);
			rbox(0, 0.18f, 0, 0.70f, 0.20f, 0.70f, Color(0.30f, 0.32f, 0.36f), 5.0f, 0.8f);
			// Glowing recessed shopfront display with dark vertical mullion dividers (softened to avoid bloom clipping)
			rbox(0, 0.17f, 0.358f, 0.56f, 0.13f, 0.025f, Color(0.72f, 0.60f, 0.34f), 6.0f, 0.72f);
			rbox(-0.14f, 0.17f, 0.372f, 0.014f, 0.13f, 0.012f, iron, 5.0f, 0.85f);
			rbox( 0.14f, 0.17f, 0.372f, 0.014f, 0.13f, 0.012f, iron, 5.0f, 0.85f);
			rbox(0, 0.145f, 0.372f, 0.08f, 0.11f, 0.012f, door_pal, 4.0f, 0.72f);

			// Sidewalk lamp + flower planter on outer curb edge (design 4 adds café umbrellas instead!)
			if (design != 4) {
				HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.94f, 0.94f, Color(0.62f, 0.60f, 0.56f), concrete);
				HouseDetail3D::AddLampPost(b, rpos(0.35f, 0.08f, 0.38f), 0.135f, iron, lamp_warm);
				HouseDetail3D::AddPlanterBox(b, rpos(-0.28f, 0.08f, 0.38f), rot, 0.11f, 0.036f, 0.055f, limestone, leaf_col, true);
				HouseDetail3D::AddStreetFurniture(b, rpos(-0.37f, 0.015f, 0.41f), rot, (m_rnd & 1U) ? 0 : 2, awn, iron);
			} else {
				HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.94f, 0.94f, Color(0.64f, 0.61f, 0.56f), concrete);
			}

			if (design == 1) {
				// 1: Corner Emporium w/ Wrap Striped Awnings & Corner Clock Cupola
				HouseDetail3D::AddSlopedAwning(b, rpos(0, 0.275f, 0.35f), rot, 0.64f, 0.12f, 0.042f, awn, awning_cream, 7, false);
				HouseDetail3D::AddSlopedAwning(b, rpos(0.35f, 0.275f, 0), rot + 3, 0.64f, 0.12f, 0.042f, awn, awning_cream, 7, false);
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.68f, up_h, 0.68f, wall, wall_m, wall_d);
				rbox(0, 0.28f + up_h + 0.015f, 0, 0.72f, 0.03f, 0.72f, limestone, 7.0f, 0.0f);
				b.add_prism_cone(rpos(0.24f, 0.28f + up_h, 0.24f), 0.12f, 0.02f, 0.20f, 8, copper, 2.0f, 0.52f);
				HouseDetail3D::AddClockMedallion(b, rpos(0.24f, 0.28f + up_h - 0.06f, 0.348f), rot, 0.08f, gold);
			} else if (design == 2) {
				// 2: Twin Boutique Shops Side-by-Side w/ Distinct Striped Awnings & Chimneys
				HouseDetail3D::AddSlopedAwning(b, rpos(-0.17f, 0.275f, 0.35f), rot, 0.30f, 0.11f, 0.038f, awn, awning_cream, 5, false);
				HouseDetail3D::AddSlopedAwning(b, rpos( 0.17f, 0.275f, 0.35f), rot, 0.30f, 0.11f, 0.038f, awn2, awning_cream, 5, false);
				rbox(-0.17f, 0.28f + up_h * 0.5f, 0, 0.32f, up_h, 0.66f, brick_red, 0.0f, 0.15f);
				rbox( 0.17f, 0.28f + (up_h + 0.12f) * 0.5f, 0, 0.32f, up_h + 0.12f, 0.66f, cream, 0.0f, 0.45f);
				rroof(-0.17f, 0.28f + up_h, 0, 0.34f, 0.68f, 0.15f, false, slate, 2.0f, 0.52f);
				rroof( 0.17f, 0.40f + up_h, 0, 0.34f, 0.68f, 0.15f, false, terra, 2.0f, 0.15f);
				HouseDetail3D::AddChimneyStack(b, rpos(-0.24f, 0.28f + up_h + 0.06f, -0.18f), rot, 0.055f, 0.14f, 0.055f, brick_dark, limestone, 1);
				HouseDetail3D::AddChimneyStack(b, rpos( 0.24f, 0.40f + up_h + 0.06f, -0.18f), rot, 0.055f, 0.14f, 0.055f, brick_red, limestone, 2);
			} else if (design == 3) {
				// 3: Arcade Department Store w/ Front Columns, Framed Upper Windows & Rooftop Skylight
				for (float cx : {-0.26f, -0.09f, 0.09f, 0.26f}) {
					rbox(cx, 0.18f, 0.39f, 0.042f, 0.20f, 0.042f, limestone, 7.0f, 0.0f);
					rbox(cx, 0.275f, 0.39f, 0.062f, 0.024f, 0.062f, ShadeCol(limestone, 1.06f), 7.0f, 0.0f);
				}
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.70f, up_h, 0.70f, limestone, 7.0f, 0.0f);
				for (float wx : {-0.18f, 0.0f, 0.18f}) {
					rbox(wx, 0.28f + up_h * 0.52f, 0.354f, 0.10f, up_h * 0.52f, 0.014f, glass_blue, 6.0f, 0.22f);
					rbox(wx, 0.28f + up_h * 0.52f, -0.354f, 0.10f, up_h * 0.52f, 0.014f, glass_blue, 6.0f, 0.22f);
					rbox(-0.354f, 0.28f + up_h * 0.52f, wx, 0.014f, up_h * 0.52f, 0.10f, glass_blue, 6.0f, 0.22f);
					rbox( 0.354f, 0.28f + up_h * 0.52f, wx, 0.014f, up_h * 0.52f, 0.10f, glass_blue, 6.0f, 0.22f);
				}
				rbox(0, 0.28f + up_h + 0.03f, 0, 0.74f, 0.06f, 0.74f, ShadeCol(awn, 0.9f), 2.0f, 0.2f);
				rbox(0, 0.34f + up_h + 0.025f, 0, 0.32f, 0.05f, 0.26f, glass_blue, 6.0f, 0.2f);
			} else if (design == 4) {
				// 4: Street-Side Café & Bakery w/ Striped Awning & Sidewalk Patio Tables/Umbrellas
				HouseDetail3D::AddSlopedAwning(b, rpos(0, 0.275f, 0.35f), rot, 0.64f, 0.12f, 0.040f, awn, awning_cream, 7, false);
				rbox(0, 0.28f + up_h * 0.5f, -0.04f, 0.66f, up_h, 0.60f, wall, wall_m, wall_d);
				for (float ux : {-0.21f, 0.21f}) {
					HouseDetail3D::AddPatioUmbrella(b, rpos(ux, 0.0f, 0.415f), 0.14f, 0.068f, awn2, awning_cream, iron, timber);
				}
				rroof(0, 0.28f + up_h, -0.04f, 0.70f, 0.64f, 0.16f, true, terra, 2.0f, 0.15f, &wall, 0.0f, wall_d);
				HouseDetail3D::AddDormerWindow(b, rpos(0, 0.28f + up_h + 0.03f, 0.14f), rot, 0.12f, 0.09f, 0.11f, cream, terra, 0.15f);
			} else if (design == 5) {
				// 5: Classical Bank / Guildhall w/ Pediment, Columns & Tall Framed Windows
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.68f, up_h, 0.66f, limestone, 7.0f, 0.0f);
				for (float wx : {-0.18f, 0.0f, 0.18f}) {
					rbox(wx, 0.28f + up_h * 0.52f, 0.334f, 0.09f, up_h * 0.56f, 0.014f, glass_blue, 6.0f, 0.22f);
					rbox(wx, 0.28f + up_h * 0.52f, -0.334f, 0.09f, up_h * 0.56f, 0.014f, glass_blue, 6.0f, 0.22f);
					rbox(-0.344f, 0.28f + up_h * 0.52f, wx, 0.014f, up_h * 0.56f, 0.09f, glass_blue, 6.0f, 0.22f);
					rbox( 0.344f, 0.28f + up_h * 0.52f, wx, 0.014f, up_h * 0.56f, 0.09f, glass_blue, 6.0f, 0.22f);
				}
				for (float cx : {-0.14f, -0.05f, 0.05f, 0.14f}) {
					rbox(cx, 0.18f, 0.37f, 0.032f, 0.20f, 0.032f, cream, 7.0f, 0.0f);
				}
				rroof(0, 0.28f + up_h, 0, 0.72f, 0.70f, 0.18f, false, copper, 2.0f, 0.52f, &limestone, 7.0f, 0.0f);
				rbox(0, 0.27f, 0.37f, 0.36f, 0.04f, 0.12f, limestone, 7.0f, 0.0f);
				rbox(0, 0.295f, 0.375f, 0.30f, 0.018f, 0.02f, gold, 5.0f, 0.85f);
			} else if (design == 6) {
				// 6: Stepped Merchant Gable (Era 0) / Cantilevered Shop (Era 1-3)
				rbox(0, 0.26f, 0.41f, 0.68f, 0.04f, 0.14f, steel, 5.0f, 0.8f);
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.66f, up_h, 0.66f, wall, wall_m, wall_d);
				rroof(0, 0.28f + up_h, 0, 0.70f, 0.70f, 0.22f, false, roof_pal, 2.0f, roof_det, &wall, 0.0f, wall_d);
				if (era == 0) {
					// Iconic crow-stepped Dutch/merchant front gable blocks
					rbox(0, 0.33f + up_h, 0.33f, 0.44f, 0.09f, 0.055f, limestone, 7.0f, 0.0f);
					rbox(0, 0.41f + up_h, 0.33f, 0.26f, 0.08f, 0.055f, limestone, 7.0f, 0.0f);
					rbox(0, 0.48f + up_h, 0.33f, 0.12f, 0.07f, 0.055f, limestone, 7.0f, 0.0f);
				}
			} else {
				// 0 & 7: Classic Street Shopfront w/ Striped Awning, Fascia Sign & Upper Office Stories
				HouseDetail3D::AddSlopedAwning(b, rpos(0, 0.275f, 0.35f), rot, 0.64f, 0.12f, 0.040f, awn, awning_cream, 7, false);
				rbox(0, 0.31f, 0.36f, 0.62f, 0.055f, 0.03f, ShadeCol(awn, 1.15f), 5.0f, 0.25f);
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.68f, up_h, 0.68f, wall, wall_m, wall_d);
				if (era == 0 || design == 7) {
					rroof(0, 0.28f + up_h, 0, 0.72f, 0.72f, 0.18f, true, slate, 2.0f, 0.52f, &wall, 0.0f, wall_d);
					HouseDetail3D::AddChimneyStack(b, rpos(0.22f, 0.28f + up_h + 0.06f, -0.16f), rot, 0.06f, 0.14f, 0.06f, brick_red, limestone, 2);
				} else {
					rbox(0, 0.28f + up_h + 0.02f, 0, 0.72f, 0.04f, 0.72f, concrete, 5.0f, 0.1f);
					HouseDetail3D::AddParapetCoping(b, rpos(0, 0.32f + up_h, 0), rot, 0.70f, 0.70f, 0.032f, 0.026f, limestone, 7.0f, 0.0f);
					HouseDetail3D::AddRoofUnitHVAC(b, rpos(-0.14f, 0.32f + up_h, -0.14f), rot, 0.16f, 0.06f, 0.16f, concrete, steel);
					if (era >= 3) {
						HouseDetail3D::AddRoofSolarArray(b, rpos(0.14f, 0.32f + up_h, 0.10f), rot, 0.24f, 0.18f, 2, silver);
					}
				}
			}
			return;
		}

		case Godot3DHouseKind::Flats: {
			// 8 Distinct Apartment Block Designs w/ Balconies, Railings, Planters & Era Roof Tech
			float bh = 0.72f + ((m_rnd >> 4) & 1) * 0.16f;
			Color wall = (era == 0) ? ((design & 1) ? brick_red : cream) : kModernWalls[(m_rnd >> 2) % 5];
			float det = (wall == brick_red) ? 0.15f : 0.48f;
			bool glass_bal = (era >= 3);
			rbox(0, 0.04f, 0, 0.76f, 0.08f, 0.76f, plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.92f, 0.92f, Color(0.60f, 0.58f, 0.55f), concrete);

			if (design == 1) {
				// 1: U-Shaped Courtyard Apartments Opening onto Front Garden
				rbox(0, 0.08f + bh * 0.5f, -0.18f, 0.70f, bh, 0.30f, wall, 0.0f, det);
				rbox(-0.24f, 0.08f + bh * 0.5f, 0.12f, 0.22f, bh, 0.38f, wall, 0.0f, det);
				rbox( 0.24f, 0.08f + bh * 0.5f, 0.12f, 0.22f, bh, 0.38f, wall, 0.0f, det);
				HouseDetail3D::AddParapetCoping(b, rpos(0, 0.08f + bh, -0.18f), rot, 0.70f, 0.30f, 0.03f, 0.022f, limestone, 7.0f, 0.0f);
				HouseDetail3D::AddBalconyWithRail(b, rpos(0, 0.42f, -0.03f), rot, 0.22f, 0.075f, concrete, iron, glass_bal, true, leaf_col);
				HouseDetail3D::AddFenceSpan(b, rpos(0, 0.08f, 0.34f), rot, 0.28f, 0.075f, iron, true, 5);
				HouseDetail3D::AddParkBench(b, rpos(0, 0.08f, 0.06f), rot, timber, iron);
				b.add_foliage_cluster(rpos(0, 0.17f, 0.20f), 0.09f, 0.075f, 0.09f, 6, leaf_col, 3.0f);
			} else if (design == 2) {
				// 2: H-Shaped Walk-Up w/ Glazed Central Stair Core & Side Balconies
				rbox(-0.22f, 0.08f + bh * 0.5f, 0, 0.24f, bh, 0.66f, wall, 0.0f, det);
				rbox( 0.22f, 0.08f + bh * 0.5f, 0, 0.24f, bh, 0.66f, wall, 0.0f, det);
				rbox(0, 0.08f + bh * 0.52f, 0, 0.20f, bh * 1.04f, 0.24f, ShadeCol(wall, 0.92f), 0.0f, det);
				rbox(0, 0.08f + bh * 0.52f, 0.125f, 0.08f, bh * 0.86f, 0.015f, Color(0.72f, 0.60f, 0.34f), 6.0f, 0.72f);
				HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, 0.12f), rot, 0.11f, 0.14f, door_pal, concrete, steel, false, 5.0f, 0.8f);
				for (float fy : {0.34f, 0.58f}) {
					if (fy < bh) {
						HouseDetail3D::AddBalconyWithRail(b, rpos(-0.22f, fy, 0.33f), rot, 0.16f, 0.07f, concrete, iron, glass_bal, true, leaf_col);
						HouseDetail3D::AddBalconyWithRail(b, rpos( 0.22f, fy, 0.33f), rot, 0.16f, 0.07f, concrete, iron, glass_bal, false, leaf_col);
					}
				}
			} else if (design == 4) {
				// 4: Stepped-Terrace Balcony Flats w/ Green Setback Planters
				rbox(0, 0.08f + bh * 0.32f, 0, 0.68f, bh * 0.64f, 0.68f, wall, 0.0f, det);
				float yt = 0.08f + bh * 0.64f;
				HouseDetail3D::AddParapetCoping(b, rpos(0, yt, 0), rot, 0.68f, 0.68f, 0.038f, 0.020f, silver, 5.0f, 0.85f);
				HouseDetail3D::AddPlanterBox(b, rpos(0, yt, 0.26f), rot, 0.44f, 0.035f, 0.07f, limestone, leaf_col, true);
				rbox(0, 0.08f + bh * 0.82f, -0.08f, 0.52f, bh * 0.36f, 0.50f, ShadeCol(wall, 1.05f), 0.0f, det);
				if (era >= 3) {
					HouseDetail3D::AddRoofSolarArray(b, rpos(0, 0.08f + bh, -0.08f), rot, 0.32f, 0.20f, 2, silver);
				}
			} else {
				// 0: Standard | 3: Mansard | 5: Brick Tenement | 6: Point-Block | 7: Colonnade Flats
				float eff_bh = (design == 6) ? (bh + 0.14f) : bh;
				float bw = (design == 6) ? 0.56f : 0.66f;
				float bd = (design == 6) ? 0.54f : 0.62f;
				rbox(0, 0.08f + eff_bh * 0.5f, 0, bw, eff_bh, bd, wall, 0.0f, det);
				if (design == 5) {
					HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.08f, 0), rot, bw, bd, eff_bh, limestone, 5);
				}
				if (design == 7) {
					// Ground-floor colonnade pillars + recessed warm lobby
					rbox(0, 0.16f, bd * 0.5f - 0.01f, bw * 0.86f, 0.12f, 0.03f, Color(0.72f, 0.60f, 0.34f), 6.0f, 0.72f);
					for (float cx : {-0.26f, -0.09f, 0.09f, 0.26f}) {
						rbox(cx, 0.16f, bd * 0.5f + 0.028f, 0.036f, 0.16f, 0.036f, concrete, 5.0f, 0.12f);
					}
				} else {
					HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, bd * 0.5f), rot, 0.11f, 0.15f, door_pal, limestone, steel, false, 5.0f, 0.8f);
				}
				for (int f = 0; f < 3; f++) {
					float fy = 0.29f + static_cast<float>(f) * 0.22f;
					if (fy > eff_bh + 0.02f) break;
					HouseDetail3D::AddBalconyWithRail(b, rpos(-0.17f, fy, bd * 0.5f), rot, 0.17f, 0.075f, concrete, iron, glass_bal, (f == 0), leaf_col);
					HouseDetail3D::AddBalconyWithRail(b, rpos( 0.17f, fy, bd * 0.5f), rot, 0.17f, 0.075f, concrete, iron, glass_bal, (f == 1), leaf_col);
				}
				if (era == 0 || design == 3) {
					rroof(0, 0.08f + eff_bh, 0, bw + 0.04f, bd + 0.04f, 0.18f, true, (design == 3) ? slate : terra, 2.0f, (design == 3) ? 0.52f : 0.15f, &wall, 0.0f, det);
					HouseDetail3D::AddChimneyStack(b, rpos(0.18f, 0.08f + eff_bh + 0.05f, -0.14f), rot, 0.075f, 0.18f, 0.075f, brick_red, limestone, 2);
					if (design == 3) {
						HouseDetail3D::AddDormerWindow(b, rpos(-0.14f, 0.08f + eff_bh + 0.03f, 0.15f), rot, 0.11f, 0.09f, 0.10f, cream, slate, 0.52f);
						HouseDetail3D::AddDormerWindow(b, rpos( 0.14f, 0.08f + eff_bh + 0.03f, 0.15f), rot, 0.11f, 0.09f, 0.10f, cream, slate, 0.52f);
					}
				} else {
					rbox(0, 0.08f + eff_bh + 0.02f, 0, bw + 0.04f, 0.04f, bd + 0.04f, concrete, 5.0f, 0.1f);
					HouseDetail3D::AddParapetCoping(b, rpos(0, 0.12f + eff_bh, 0), rot, bw + 0.02f, bd + 0.02f, 0.03f, 0.024f, limestone, 7.0f, 0.0f);
					rbox(-0.14f, 0.08f + eff_bh + 0.09f, -0.10f, 0.18f, 0.10f, 0.18f, concrete, 5.0f, 0.1f);
					if (era == 1) {
						HouseDetail3D::AddRoofTVAntenna(b, rpos(0.16f, 0.12f + eff_bh, -0.12f), rot, 0.14f, silver);
					} else if (era == 2) {
						HouseDetail3D::AddRoofSatDish(b, rpos(0.16f, 0.12f + eff_bh, -0.12f), rot, 0.85f, silver, steel);
					} else {
						HouseDetail3D::AddRoofSolarArray(b, rpos(0.12f, 0.12f + eff_bh, 0.10f), rot, 0.28f, 0.18f, 2, silver);
					}
				}
			}
			return;
		}

		case Godot3DHouseKind::TownHouse: {
			// 10 Distinct Terraced Rowhouse Designs with Doors, Steps, Chimneys, Pots, Dormers & Iron Railings
			rbox(0, 0.04f, 0, 0.80f, 0.08f, 0.70f, plinth, 7.0f, 0.0f);
			HouseDetail3D::AddCourtyardPaving(b, rpos(0, 0.0f, 0), rot, 0.94f, 0.88f, Color(0.62f, 0.60f, 0.56f), limestone);
			int units = (design == 1 || design == 7) ? 3 : 2;
			float uw = (units == 3) ? 0.25f : 0.37f;
			float step_span = (units == 3) ? 0.26f : 0.38f;
			for (int u = 0; u < units; u++) {
				float ux = -0.5f * step_span * static_cast<float>(units - 1) + static_cast<float>(u) * step_span;
				float uh = 0.42f + static_cast<float>((design + u) % 3) * 0.07f;
				float ud = (design == 4 && u == 1) ? 0.66f : 0.56f;
				Color wc = kHeritageWalls[(design + u * 2) % 5];
				if (era >= 2 && design == 6) wc = kModernWalls[(design + u) % 5];
				float wd = (wc == brick_red || wc == brick_dark) ? 0.15f : 0.45f;
				rbox(ux, 0.08f + uh * 0.5f, 0, uw, uh, ud, wc, 0.0f, wd);
				// Distinct colored door, stone entry step & warm sconce lantern per rowhouse unit
				Color u_door = kDoors[(design + u) & 3U];
				rbox(ux - uw * 0.16f, 0.145f, ud * 0.5f + 0.008f, 0.075f, 0.13f, 0.014f, u_door, 4.0f, 0.72f);
				rbox(ux - uw * 0.16f, 0.092f, ud * 0.5f + 0.032f, 0.10f, 0.024f, 0.056f, limestone, 7.0f, 0.0f);
				rbox(ux - uw * 0.16f + 0.052f, 0.195f, ud * 0.5f + 0.014f, 0.016f, 0.022f, 0.016f, lamp_warm, 6.0f, 0.9f);
				// Front low wrought-iron stoop railing & charming upper window flowerbox
				HouseDetail3D::AddFenceSpan(b, rpos(ux + uw * 0.18f, (ud > 0.60f) ? 0.0f : 0.08f, ud * 0.5f + 0.045f), rot, uw * 0.42f, 0.068f, iron, true, 3);
				if ((design + u) & 1) {
					HouseDetail3D::AddWindowFlowerBox(b, rpos(ux + uw * 0.14f, 0.30f, ud * 0.5f), rot, uw * 0.42f, timber, leaf_col, Color(0.88f, 0.28f, 0.36f));
				}
				if (design == 2 || (era >= 2 && design == 6)) {
					rbox(ux, 0.08f + uh + 0.02f, 0, uw + 0.02f, 0.04f, ud + 0.02f, limestone, 7.0f, 0.0f);
					if (era >= 3 && u == 0) {
						HouseDetail3D::AddRoofSolarArray(b, rpos(ux, 0.12f + uh, 0.0f), rot, uw * 0.72f, 0.20f, 1, silver);
					}
				} else {
					Color rc = ((u + design) & 1) ? terra : slate;
					float rdet = (rc == terra) ? 0.15f : 0.52f;
					rroof(ux, 0.08f + uh, 0, uw + 0.02f, ud + 0.04f, 0.17f, false, rc, 2.0f, rdet, &wc, 0.0f, wd);
					if (units == 2 && ((design + u) & 1) == 0) {
						// Crisp attic gable window on the front triangle (ridge runs along Z)
						rbox(ux, 0.08f + uh + 0.062f, ud * 0.5f + 0.020f, 0.072f, 0.078f, 0.014f, Color(0.14f, 0.22f, 0.34f), 6.0f, 0.2f);
						rbox(ux, 0.08f + uh + 0.020f, ud * 0.5f + 0.024f, 0.092f, 0.014f, 0.018f, limestone, 7.0f, 0.0f);
					}
				}
				if (design != 2 && (u == 0 || (design % 3) == 0)) {
					HouseDetail3D::AddChimneyStack(b, rpos(ux + 0.04f, 0.08f + uh + 0.05f, -0.14f), rot, 0.062f, 0.16f, 0.062f, brick_red, limestone, 2);
				}
				if (design == 3 || design == 8) {
					rbox(ux, 0.22f, ud * 0.5f + 0.03f, uw * 0.56f, 0.04f, 0.08f, limestone, 7.0f, 0.0f);
				}
			}
			return;
		}

		case Godot3DHouseKind::OldHouse: {
			// 10 Distinct Historic Cottages (strictly pre-1955 heritage styling — no TV aerials/dishes/solar!)
			Color w = (design == 1) ? cream : ((design == 2 || design == 5 || design == 8) ? stone_warm : kHeritageWalls[design % 5]);
			float wm = (design == 2 || design == 5 || design == 8) ? 7.0f : 0.0f;
			float wd = (w == brick_red) ? 0.15f : 0.45f;
			Color rc = (design == 4) ? Color(0.68f, 0.56f, 0.34f) : ((design & 1) ? slate : terra);
			float rd = (rc == terra) ? 0.15f : 0.52f;

			rbox(0, 0.04f, 0, 0.68f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
			// Charming front picket fence (or low capped dry-stone wall on stone cottages) & stepping-stone walkway
			if (wm == 7.0f) {
				rbox(-0.24f, 0.040f, 0.40f, 0.28f, 0.080f, 0.040f, stone_warm, 7.0f, 0.0f);
				rbox( 0.24f, 0.040f, 0.40f, 0.28f, 0.080f, 0.040f, stone_warm, 7.0f, 0.0f);
				rbox(-0.24f, 0.084f, 0.40f, 0.30f, 0.016f, 0.052f, limestone, 7.0f, 0.0f);
				rbox( 0.24f, 0.084f, 0.40f, 0.30f, 0.016f, 0.052f, limestone, 7.0f, 0.0f);
			} else {
				HouseDetail3D::AddFenceSpan(b, rpos(-0.24f, 0.0f, 0.40f), rot, 0.28f, 0.078f, cream, false, 4);
				HouseDetail3D::AddFenceSpan(b, rpos( 0.24f, 0.0f, 0.40f), rot, 0.28f, 0.078f, cream, false, 4);
			}
			rbox(0, 0.016f, 0.36f, 0.14f, 0.024f, 0.12f, stone_warm, 7.0f, 0.0f);

			if (design == 1) {
				// 1: Half-Timbered Tudor Cottage
				rbox(0, 0.28f, 0, 0.56f, 0.40f, 0.52f, cream, 0.0f, 0.45f);
				for (float tx_b : {-0.26f, 0.0f, 0.26f}) {
					rbox(tx_b, 0.28f, 0.262f, 0.04f, 0.40f, 0.02f, timber, 4.0f, 0.7f);
					rbox(tx_b, 0.28f, -0.262f, 0.04f, 0.40f, 0.02f, timber, 4.0f, 0.7f);
				}
				rbox(0, 0.30f, 0.262f, 0.56f, 0.04f, 0.02f, timber, 4.0f, 0.7f);
				rbox(0, 0.30f, -0.262f, 0.56f, 0.04f, 0.02f, timber, 4.0f, 0.7f);
				HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, 0.26f), rot, 0.10f, 0.14f, timber, stone_warm, slate, true, 2.0f, 0.52f);
				rroof(0, 0.48f, 0, 0.64f, 0.60f, 0.26f, true, slate, 2.0f, 0.52f, &cream, 0.0f, 0.45f);
				HouseDetail3D::AddChimneyStack(b, rpos(0.18f, 0.56f, -0.10f), rot, 0.07f, 0.20f, 0.07f, brick_red, limestone, 2);
			} else if (design == 5) {
				// 5: L-Shaped Stone Rectory w/ Corner Quoins & Entry Porch
				rbox(-0.10f, 0.29f, 0.0f, 0.40f, 0.42f, 0.58f, w, wm, wd);
				rbox( 0.14f, 0.27f, -0.10f, 0.34f, 0.38f, 0.38f, w, wm, wd);
				HouseDetail3D::AddEntrancePorch(b, rpos(0.10f, 0.08f, 0.09f), rot, 0.10f, 0.14f, door_pal, stone_warm, rc, true, 2.0f, rd);
				rroof(-0.10f, 0.50f, 0.0f, 0.44f, 0.62f, 0.22f, false, rc, 2.0f, rd, &w, wm, wd);
				rroof( 0.14f, 0.46f, -0.10f, 0.38f, 0.42f, 0.18f, true, rc, 2.0f, rd, &w, wm, wd);
				HouseDetail3D::AddChimneyStack(b, rpos(-0.18f, 0.58f, -0.16f), rot, 0.07f, 0.18f, 0.07f, stone_warm, limestone, 2);
			} else if (design == 3) {
				// 3: Twin Miners' Cottages w/ Central Chimney & Dual Doors
				rbox(-0.15f, 0.26f, 0, 0.28f, 0.36f, 0.50f, brick_red, 0.0f, 0.15f);
				rbox( 0.15f, 0.26f, 0, 0.28f, 0.36f, 0.50f, brick_dark, 0.0f, 0.15f);
				rbox(-0.15f, 0.145f, 0.258f, 0.08f, 0.13f, 0.015f, door_pal, 4.0f, 0.72f);
				rbox( 0.15f, 0.145f, 0.258f, 0.08f, 0.13f, 0.015f, timber, 4.0f, 0.72f);
				rroof(0, 0.44f, 0, 0.64f, 0.56f, 0.20f, true, slate, 2.0f, 0.52f);
				HouseDetail3D::AddChimneyStack(b, rpos(0, 0.54f, 0), rot, 0.09f, 0.20f, 0.09f, brick_red, limestone, 2);
			} else {
				// 0,2,4,6,7,8,9: Steep Heritage Cottages w/ Dormers, Chimneys w/ Pots, Porch & Flowerboxes
				float bh = (design == 7) ? 0.50f : 0.40f;
				float bw = (design == 7) ? 0.44f : 0.58f;
				rbox(0, 0.08f + bh * 0.5f, 0, bw, bh, 0.54f, w, wm, wd);
				if (wm == 0.0f && w == brick_red) {
					HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.08f, 0), rot, bw, 0.54f, bh, cream, 4);
				}
				rroof(0, 0.08f + bh, 0, bw + 0.08f, 0.62f, (design == 9) ? 0.28f : 0.23f, (design & 1) == 0, rc, 2.0f, rd, &w, wm, wd);
				HouseDetail3D::AddChimneyStack(b, rpos(0.16f, 0.08f + bh + 0.08f, -0.12f), rot, 0.075f, 0.18f, 0.075f, brick_red, limestone, 2);
				HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, 0.27f), rot, 0.10f, 0.14f, door_pal, stone_warm, rc, true, 2.0f, rd);
				if (design == 0 || design == 4 || design == 8) {
					HouseDetail3D::AddDormerWindow(b, rpos(-0.12f, 0.08f + bh + 0.04f, 0.14f), rot, 0.11f, 0.085f, 0.10f, cream, rc, rd);
				}
				if (design == 6 || design == 9) {
					rbox(0, 0.25f, 0.305f, 0.36f, 0.032f, 0.095f, timber, 4.0f, 0.7f);
				}
				// Tiny flowerbed trough beside doorway
				HouseDetail3D::AddPlanterBox(b, rpos(-0.20f, 0.08f, 0.30f), rot, 0.12f, 0.032f, 0.055f, timber, leaf_col, true);
			}
			// Safe corner courtyard bush rotated with building so it never clips into L-shaped wing
			b.add_foliage_cluster(rpos(-0.32f, 0.09f, 0.29f), 0.085f, 0.075f, 0.085f, 6, leaf_col, 3.0f);
			return;
		}

		case Godot3DHouseKind::Warehouse: {
			// 4 Distinct Warehouse Designs w/ Dock Bumpers, Hazard Stripe, Vents, Crates & Drums
			rbox(0, 0.06f, 0.06f, 0.84f, 0.12f, 0.80f, concrete, 5.0f, 0.1f);
			// Yellow/amber loading dock edge stripe
			rbox(0, 0.122f, 0.445f, 0.82f, 0.016f, 0.032f, Color(0.92f, 0.72f, 0.16f), 5.0f, 0.25f);
			// Black rubber dock bumpers
			for (float bx : {-0.26f, 0.0f, 0.26f}) {
				rbox(bx, 0.09f, 0.464f, 0.06f, 0.05f, 0.016f, Color(0.14f, 0.14f, 0.16f), 5.0f, 0.85f);
			}
			// Overhead dock yard light
			rbox(0, 0.33f, 0.31f, 0.07f, 0.025f, 0.035f, lamp_warm, 6.0f, 0.85f);

			if (design == 1) {
				// 1: Corrugated Steel Barrel-Vault Logistics Shed w/ Rib Bands
				rbox(0, 0.28f, -0.04f, 0.78f, 0.32f, 0.64f, steel, 5.0f, 0.8f);
				b.add_cylinder_h(rpos(-0.39f, 0.44f, -0.04f), rpos(0.39f, 0.44f, -0.04f), 0.30f, 10, silver, 2.0f, 0.8f);
				for (float rx : {-0.26f, 0.0f, 0.26f}) {
					b.add_cylinder_h(rpos(rx - 0.015f, 0.44f, -0.04f), rpos(rx + 0.015f, 0.44f, -0.04f), 0.31f, 10, steel, 5.0f, 0.85f);
				}
				rbox(0, 0.22f, 0.30f, 0.44f, 0.04f, 0.12f, Color(0.20f, 0.50f, 0.78f), 5.0f, 0.8f);
			} else if (design == 2) {
				// 2: Timber-Clad Rail/Freight House w/ Clerestory & Sliding Doors
				rbox(0, 0.28f, -0.04f, 0.78f, 0.32f, 0.62f, Color(0.56f, 0.40f, 0.24f), 4.0f, 0.7f);
				rroof(0, 0.44f, -0.04f, 0.84f, 0.68f, 0.18f, true, roof_brown, 2.0f, 0.52f);
				rbox(0, 0.60f, -0.04f, 0.46f, 0.08f, 0.16f, Color(0.56f, 0.40f, 0.24f), 4.0f, 0.7f);
				rbox(0, 0.60f,  0.045f, 0.40f, 0.04f, 0.012f, glass_blue, 6.0f, 0.2f);
				rbox(0, 0.20f, 0.29f, 0.28f, 0.20f, 0.03f, timber, 4.0f, 0.7f);
			} else if (design == 3 && era >= 2) {
				// 3 (Modern): Tilt-Up Concrete Distribution Center w/ Blue Dock Doors, Skylights & Solar
				rbox(0, 0.32f, -0.04f, 0.80f, 0.40f, 0.66f, concrete, 5.0f, 0.1f);
				for (float bx : {-0.22f, 0.0f, 0.22f}) {
					rbox(bx, 0.20f, 0.30f, 0.14f, 0.20f, 0.03f, Color(0.18f, 0.46f, 0.74f), 5.0f, 0.8f);
					rbox(bx, 0.305f, 0.315f, 0.16f, 0.025f, 0.04f, iron, 5.0f, 0.85f);
				}
				rbox(-0.18f, 0.54f, -0.04f, 0.24f, 0.06f, 0.42f, glass_blue, 6.0f, 0.2f);
				rbox( 0.18f, 0.54f, -0.04f, 0.24f, 0.06f, 0.42f, glass_blue, 6.0f, 0.2f);
				HouseDetail3D::AddRoofUnitHVAC(b, rpos(0.0f, 0.52f, -0.22f), rot, 0.16f, 0.07f, 0.14f, concrete, steel);
				if (era >= 3) {
					HouseDetail3D::AddRoofSolarArray(b, rpos(0.0f, 0.52f, 0.14f), rot, 0.30f, 0.18f, 2, silver);
				}
			} else {
				// 0 (& early 3): Sawtooth-Roof Brick Warehouse w/ Dual Shutters, Quoins & Flue
				rbox(0, 0.29f, -0.04f, 0.78f, 0.34f, 0.64f, brick_dark, 0.0f, 0.15f);
				HouseDetail3D::AddCornerQuoins(b, rpos(0, 0.12f, -0.04f), rot, 0.78f, 0.64f, 0.34f, limestone, 3);
				for (float bx : {-0.18f, 0.18f}) {
					rbox(bx, 0.22f, 0.29f, 0.22f, 0.22f, 0.03f, Color(0.22f, 0.24f, 0.28f), 2.0f, 0.8f);
				}
				rroof(0, 0.46f, -0.20f, 0.82f, 0.32f, 0.14f, true, Color(0.46f, 0.48f, 0.52f), 2.0f, 0.8f);
				rroof(0, 0.46f,  0.12f, 0.82f, 0.32f, 0.14f, true, Color(0.46f, 0.48f, 0.52f), 2.0f, 0.8f);
				HouseDetail3D::AddChimneyStack(b, rpos(-0.30f, 0.46f, -0.26f), rot, 0.07f, 0.22f, 0.07f, brick_red, limestone, 1);
			}
			// Crates & stacked pallets + industrial steel drum
			rbox(-0.24f, 0.17f, 0.38f, 0.11f, 0.10f, 0.11f, Color(0.72f, 0.56f, 0.32f), 4.0f, 0.7f);
			rbox(-0.24f, 0.245f, 0.38f, 0.08f, 0.055f, 0.08f, Color(0.62f, 0.46f, 0.26f), 4.0f, 0.7f);
			rbox( 0.22f, 0.17f, 0.37f, 0.12f, 0.10f, 0.10f, Color(0.68f, 0.50f, 0.28f), 4.0f, 0.7f);
			b.add_prism_cone(rpos(0.32f, 0.12f, 0.38f), 0.028f, 0.028f, 0.075f, 8, Color(0.18f, 0.48f, 0.78f), 5.0f, 0.8f);
			return;
		}

		case Godot3DHouseKind::Park: {
			// 4 Distinct Urban Park Designs w/ Lamps, Benches, Bridges, Gazebo Railings & Flowers
			Color gravel(0.76f, 0.72f, 0.62f);
			Color bench(0.46f, 0.30f, 0.18f);
			HouseDetail3D::AddLampPost(b, rpos(-0.34f, 0.01f, 0.34f), 0.15f, iron, lamp_warm);

			if (design == 1 || td.extra_id == 0x0C) {
				// 1: Serene Duck Pond & Arched Wooden Footbridge w/ Handrails
				rbox(0, 0.012f, 0, 0.90f, 0.024f, 0.14f, gravel, 7.0f, 0.0f);
				rbox(0, 0.018f, 0, 0.48f, 0.024f, 0.48f, stone_warm, 7.0f, 0.0f);
				rbox(0, 0.025f, 0, 0.42f, 0.020f, 0.42f, Color(0.20f, 0.56f, 0.80f), 6.0f, 0.2f);
				// Lily pads
				rbox(-0.14f, 0.038f, -0.14f, 0.055f, 0.008f, 0.055f, leaf_col, 3.0f, 0.0f);
				rbox( 0.13f, 0.038f,  0.14f, 0.048f, 0.008f, 0.048f, leaf_col, 3.0f, 0.0f);
				// Wooden bridge + twin handrails
				rbox(0, 0.052f, 0, 0.52f, 0.026f, 0.14f, bench, 4.0f, 0.7f);
				rbox(0, 0.095f, -0.062f, 0.52f, 0.014f, 0.014f, timber, 4.0f, 0.72f);
				rbox(0, 0.095f,  0.062f, 0.52f, 0.014f, 0.014f, timber, 4.0f, 0.72f);
				HouseDetail3D::AddParkBench(b, rpos(0.24f, 0.015f, -0.32f), rot + 2, bench, iron);
			} else if (design == 2) {
				// 2: Central Octagonal Bandstand Gazebo Park w/ Railings & Finial
				rbox(0, 0.012f, 0, 0.90f, 0.024f, 0.14f, gravel, 7.0f, 0.0f);
				rbox(0, 0.012f, 0, 0.14f, 0.024f, 0.90f, gravel, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.02f, 0), 0.20f, 0.20f, 0.06f, 8, stone_warm, 7.0f, 0.0f);
				for (int i = 0; i < 4; i++) {
					float a = i * (kPi * 0.5f) + 0.4f;
					b.add_box(tile_center + Vector3(std::cos(a) * 0.15f, 0.15f, std::sin(a) * 0.15f), Vector3(0.025f, 0.14f, 0.025f), cream, 4.0f, 0.7f);
				}
				b.add_prism_cone(tile_center + Vector3(0, 0.09f, 0), 0.17f, 0.17f, 0.04f, 8, cream, 4.0f, 0.7f);
				b.add_prism_cone(tile_center + Vector3(0, 0.22f, 0), 0.22f, 0.01f, 0.14f, 8, terra, 2.0f, 0.15f);
				b.add_prism_cone(tile_center + Vector3(0, 0.36f, 0), 0.018f, 0.004f, 0.06f, 4, gold, 5.0f, 0.85f);
				HouseDetail3D::AddParkBench(b, rpos(-0.28f, 0.015f, -0.24f), rot, bench, iron);
			} else if (design == 3) {
				// 3: Botanical Grove w/ Planter Border, Varied Trees & Bench
				for (float p : {-0.24f, 0.24f}) {
					b.add_foliage_cluster(tile_center + Vector3(p, 0.12f, -p), 0.14f, 0.12f, 0.14f, 7, leaf_col, 3.0f);
				}
				HouseDetail3D::AddPlanterBox(b, tile_center + Vector3(0, 0.01f, 0.28f), 0, 0.32f, 0.04f, 0.16f, stone_warm, leaf_col, true, Color(0.86f, 0.30f, 0.36f));
				HouseDetail3D::AddParkBench(b, rpos(0.0f, 0.015f, -0.24f), rot, bench, iron);
			} else {
				// 0: Formal Cross-Path Flowerbed Park w/ Low Hedges & Center Urn
				rbox(0, 0.012f, 0, 0.92f, 0.024f, 0.16f, gravel, 7.0f, 0.0f);
				rbox(0, 0.012f, 0, 0.16f, 0.024f, 0.92f, gravel, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.024f, 0), 0.075f, 0.055f, 0.08f, 8, limestone, 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(0, 0.115f, 0), Vector3(0.08f, 0.05f, 0.08f), Color(0.90f, 0.30f, 0.38f), 3.0f);
				HouseDetail3D::AddPlanterBox(b, rpos( 0.24f, 0.01f, -0.24f), rot, 0.22f, 0.036f, 0.22f, stone_warm, leaf_col, true, Color(0.86f, 0.30f, 0.36f));
				HouseDetail3D::AddPlanterBox(b, rpos(-0.24f, 0.01f,  0.24f), rot, 0.22f, 0.036f, 0.22f, stone_warm, leaf_col, true, Color(0.92f, 0.74f, 0.22f));
				HouseDetail3D::AddParkBench(b, rpos(-0.18f, 0.015f, -0.18f), rot, bench, iron);
			}
			// Keep park tree grounded consistently on tile_center height
			Vector3 tpos = rpos(0.24f, 0.0f, 0.24f);
			b.add_prism_cone(tpos, 0.035f, 0.02f, 0.22f, 6, bench, 4.0f, 0.2f);
			b.add_foliage_cluster(tpos + Vector3(0, 0.28f, 0), 0.17f, 0.14f, 0.17f, 7, leaf_col, 3.0f);
			return;
		}

		case Godot3DHouseKind::Fountain: {
			// 3 Distinct Civic Fountain Plaza Designs w/ Lamps, Benches & Flower Planters
			b.add_box(tile_center + Vector3(0, 0.025f, 0), Vector3(0.84f, 0.05f, 0.84f), Color(0.74f, 0.72f, 0.68f), 7.0f, 0.0f);
			HouseDetail3D::AddLampPost(b, tile_center + Vector3(-0.36f, 0.05f, -0.36f), 0.14f, iron, lamp_warm);
			HouseDetail3D::AddLampPost(b, tile_center + Vector3( 0.36f, 0.05f,  0.36f), 0.14f, iron, lamp_warm);
			HouseDetail3D::AddParkBench(b, tile_center + Vector3(0.0f, 0.05f, -0.38f), 0, timber, iron);
			HouseDetail3D::AddParkBench(b, tile_center + Vector3(0.0f, 0.05f,  0.38f), 2, timber, iron);

			if (design == 1) {
				// 1: Colonnade Circular Basin w/ Stone Arches & Entablature Lintels
				b.add_prism_cone(tile_center + Vector3(0, 0.05f, 0), 0.34f, 0.34f, 0.08f, 12, limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.125f, 0), 0.28f, 0.28f, 0.02f, 12, Color(0.24f, 0.64f, 0.88f), 6.0f, 0.2f);
				for (int i = 0; i < 4; i++) {
					float a = i * (kPi * 0.5f) + 0.78f;
					b.add_box(tile_center + Vector3(std::cos(a) * 0.26f, 0.24f, std::sin(a) * 0.26f), Vector3(0.05f, 0.24f, 0.05f), limestone, 7.0f, 0.0f);
				}
				b.add_prism_cone(tile_center + Vector3(0, 0.36f, 0), 0.30f, 0.27f, 0.045f, 12, ShadeCol(limestone, 1.05f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.14f, 0), 0.05f, 0.01f, 0.26f, 6, Color(0.92f, 0.96f, 1.0f), 6.0f, 0.9f);
			} else if (design == 2 && era >= 1) {
				// 2: Modernist Rectangular Reflecting Pool + Twin Steel Jets & Uplights
				rbox(0, 0.08f, 0, 0.66f, 0.07f, 0.48f, concrete, 5.0f, 0.1f);
				rbox(0, 0.11f, 0, 0.58f, 0.02f, 0.40f, Color(0.22f, 0.62f, 0.88f), 6.0f, 0.2f);
				b.add_prism_cone(rpos(-0.15f, 0.12f, 0), 0.04f, 0.01f, 0.22f, 6, Color(0.92f, 0.96f, 1.0f), 6.0f, 0.9f);
				b.add_prism_cone(rpos( 0.15f, 0.12f, 0), 0.04f, 0.01f, 0.22f, 6, Color(0.92f, 0.96f, 1.0f), 6.0f, 0.9f);
			} else {
				// 0: Classic Multi-Tiered Octagonal Stone Fountain
				b.add_prism_cone(tile_center + Vector3(0, 0.05f, 0), 0.32f, 0.32f, 0.10f, 8, limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.145f, 0), 0.26f, 0.26f, 0.02f, 8, Color(0.24f, 0.64f, 0.88f), 6.0f, 0.2f);
				b.add_prism_cone(tile_center + Vector3(0, 0.15f, 0), 0.07f, 0.04f, 0.20f, 8, limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.33f, 0), 0.14f, 0.12f, 0.04f, 8, limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.37f, 0), 0.045f, 0.01f, 0.18f, 6, Color(0.92f, 0.96f, 1.0f), 6.0f, 0.9f);
			}
			for (int cx = -1; cx <= 1; cx += 2) {
				for (int cz = -1; cz <= 1; cz += 2) {
					if ((cx < 0 && cz < 0) || (cx > 0 && cz > 0)) continue;
					b.add_foliage_cluster(tile_center + Vector3(cx * 0.31f, 0.11f, cz * 0.31f), 0.08f, 0.07f, 0.08f, 6, leaf_col, 3.0f);
				}
			}
			return;
		}

		case Godot3DHouseKind::Statue: {
			// 3 Distinct Monument Statue Designs w/ Plaques, Bollards, Lamps & Hedges
			Color bronze(0.46f, 0.38f, 0.22f);
			b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.84f, 0.06f, 0.84f), Color(0.72f, 0.70f, 0.66f), 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.09f, 0), Vector3(0.42f, 0.08f, 0.42f), concrete, 7.0f, 0.0f);
			HouseDetail3D::AddLampPost(b, tile_center + Vector3(-0.35f, 0.06f, 0.35f), 0.14f, iron, lamp_warm);
			HouseDetail3D::AddLampPost(b, tile_center + Vector3( 0.35f, 0.06f, -0.35f), 0.14f, iron, lamp_warm);
			HouseDetail3D::AddParkBench(b, tile_center + Vector3(0.0f, 0.06f, 0.36f), 2, timber, iron);

			if (design == 1) {
				// 1: Tall Stone Obelisk Monument w/ Gold Pyramidion & Bronze Plaque
				b.add_prism_cone(tile_center + Vector3(0, 0.13f, 0), 0.12f, 0.06f, 0.66f, 4, limestone, 7.0f, 0.0f, kPi * 0.25f);
				b.add_prism_cone(tile_center + Vector3(0, 0.79f, 0), 0.06f, 0.004f, 0.12f, 4, gold, 5.0f, 0.8f, kPi * 0.25f);
				rbox(0, 0.10f, 0.214f, 0.14f, 0.045f, 0.012f, gold, 5.0f, 0.85f);
			} else if (design == 2) {
				// 2: Classical Memorial Pavilion / Triumphal Arch w/ Entablature & Cornice
				rbox(-0.14f, 0.31f, 0, 0.12f, 0.36f, 0.20f, limestone, 7.0f, 0.0f);
				rbox( 0.14f, 0.31f, 0, 0.12f, 0.36f, 0.20f, limestone, 7.0f, 0.0f);
				rbox(0, 0.54f, 0, 0.44f, 0.12f, 0.22f, limestone, 7.0f, 0.0f);
				rbox(0, 0.61f, 0, 0.48f, 0.03f, 0.26f, ShadeCol(limestone, 1.06f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.13f, 0), 0.06f, 0.04f, 0.24f, 8, bronze, 5.0f, 0.8f);
			} else {
				// 0: Bronze Hero Statue on Classical Pedestal w/ Cornice & Plaque
				b.add_box(tile_center + Vector3(0, 0.25f, 0), Vector3(0.24f, 0.26f, 0.24f), limestone, 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(0, 0.38f, 0), Vector3(0.28f, 0.03f, 0.28f), ShadeCol(limestone, 1.06f), 7.0f, 0.0f);
				rbox(0, 0.24f, 0.124f, 0.12f, 0.07f, 0.012f, gold, 5.0f, 0.85f);
				b.add_prism_cone(tile_center + Vector3(0, 0.38f, 0), 0.085f, 0.06f, 0.30f, 8, bronze, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.68f, 0), 0.055f, 0.035f, 0.09f, 8, bronze, 5.0f, 0.8f);
				HouseDetail3D::AddClosedBeam(b, tile_center + Vector3(0.05f, 0.56f, 0), tile_center + Vector3(0.12f, 0.76f, 0), 0.03f, 0.03f, bronze, 5.0f, 0.8f);
			}
			b.add_foliage_cluster(tile_center + Vector3( 0.30f, 0.11f,  0.30f), 0.08f, 0.07f, 0.08f, 6, leaf_col, 3.0f);
			b.add_foliage_cluster(tile_center + Vector3(-0.30f, 0.11f, -0.30f), 0.08f, 0.07f, 0.08f, 6, leaf_col, 3.0f);
			return;
		}

		case Godot3DHouseKind::ToylandSpecial: {
			if (design == 0) {
				// Igloo w/ ice-block base rim, glowing warm arch doorway & lantern
				Color snow(0.92f, 0.95f, 0.98f);
				b.add_prism_cone(tile_center, 0.34f, 0.26f, 0.16f, 10, snow, 0.0f, 0.45f);
				b.add_prism_cone(tile_center + Vector3(0, 0.16f, 0), 0.26f, 0.04f, 0.16f, 10, snow, 0.0f, 0.45f);
				rbox(0, 0.10f, 0.34f, 0.20f, 0.18f, 0.20f, ShadeCol(snow, 0.94f), 0.0f, 0.45f);
				rbox(0, 0.08f, 0.442f, 0.11f, 0.12f, 0.015f, Color(0.76f, 0.64f, 0.36f), 6.0f, 0.76f);
			} else if (design == 1) {
				// Twin Candy / Ice-Cream Cones w/ sprinkles & cherries
				b.add_prism_cone(rpos(-0.14f, 0, -0.10f), 0.22f, 0.02f, 0.50f, 8, Color(0.92f, 0.78f, 0.54f), 0.0f, 0.4f);
				b.add_prism_cone(rpos( 0.18f, 0,  0.14f), 0.18f, 0.02f, 0.42f, 8, Color(0.86f, 0.36f, 0.24f), 0.0f, 0.4f);
				b.add_box(rpos(-0.14f, 0.51f, -0.10f), Vector3(0.06f, 0.06f, 0.06f), Color(0.92f, 0.16f, 0.24f), 5.0f, 0.2f);
				b.add_box(rpos( 0.18f, 0.43f,  0.14f), Vector3(0.055f, 0.055f, 0.055f), Color(1.0f, 0.88f, 0.24f), 5.0f, 0.2f);
			} else if (design == 2) {
				// Giant Teapot w/ gold saucer, handle & lid finial
				Color pot = (m_rnd & 1) ? Color(0.88f, 0.30f, 0.36f) : Color(0.32f, 0.62f, 0.86f);
				b.add_prism_cone(tile_center, 0.38f, 0.38f, 0.03f, 10, cream, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.03f, 0), 0.32f, 0.34f, 0.24f, 10, pot, 0.0f, 0.4f);
				b.add_prism_cone(tile_center + Vector3(0, 0.27f, 0), 0.34f, 0.16f, 0.17f, 10, pot, 0.0f, 0.4f);
				b.add_prism_cone(tile_center + Vector3(0, 0.44f, 0), 0.07f, 0.07f, 0.08f, 8, gold, 5.0f, 0.8f);
				rbeam(Vector3(0.26f, 0.18f, 0), Vector3(0.44f, 0.34f, 0), 0.07f, 0.07f, pot, 0.0f, 0.4f);
				rbeam(Vector3(-0.28f, 0.30f, 0), Vector3(-0.42f, 0.22f, 0), 0.05f, 0.05f, gold, 5.0f, 0.8f);
				rbeam(Vector3(-0.42f, 0.22f, 0), Vector3(-0.28f, 0.12f, 0), 0.05f, 0.05f, gold, 5.0f, 0.8f);
			} else {
				// Giant Piggy Bank w/ snout nostrils, ears & gleaming coin
				Color pink = (m_rnd & 1) ? Color(0.96f, 0.60f, 0.68f) : Color(0.96f, 0.78f, 0.42f);
				rbox(0, 0.22f, 0, 0.64f, 0.38f, 0.48f, pink, 0.0f, 0.4f);
				rbox(0.35f, 0.20f, 0, 0.10f, 0.16f, 0.20f, ShadeCol(pink, 0.90f), 0.0f, 0.4f);
				rbox(0.402f, 0.21f, -0.045f, 0.012f, 0.036f, 0.022f, Color(0.22f, 0.14f, 0.16f), 5.0f, 0.2f);
				rbox(0.402f, 0.21f,  0.045f, 0.012f, 0.036f, 0.022f, Color(0.22f, 0.14f, 0.16f), 5.0f, 0.2f);
				rbox(0.18f, 0.45f, -0.14f, 0.08f, 0.10f, 0.08f, pink, 0.0f, 0.4f);
				rbox(0.18f, 0.45f,  0.14f, 0.08f, 0.10f, 0.08f, pink, 0.0f, 0.4f);
				rbox(0, 0.42f, 0, 0.24f, 0.04f, 0.05f, Color(0.16f, 0.12f, 0.12f), 5.0f, 0.8f);
				rbox(0, 0.48f, 0, 0.10f, 0.09f, 0.02f, gold, 5.0f, 0.85f);
			}
			return;
		}

		case Godot3DHouseKind::SuburbanHouse:
		default: {
			// 12 Distinct Detached Houses scaled by Era (0..3) & Climate w/ Gardens, Fences, Chimneys, Dormers & Solar
			Color wcol = (climate == Godot3DClimate::Tropic) ? Color(0.90f, 0.84f, 0.72f)
				: (climate == Godot3DClimate::Toyland ? Color(0.84f, 0.64f, 0.78f) : wall_pal);
			Color rcol = (climate == Godot3DClimate::Tropic) ? terra : ((era >= 2) ? slate : roof_pal);
			float wdet = (climate == Godot3DClimate::Temperate && is_brick_pal) ? 0.15f : 0.45f;
			float rdet = (rcol == terra) ? 0.15f : 0.52f;
			float roof_h = (climate == Godot3DClimate::Arctic) ? 0.28f : 0.20f;

			// Front stepping-stone walkway & garden fence / low clipped hedge
			rbox(0, 0.015f, 0.39f, 0.12f, 0.024f, 0.16f, stone_warm, 7.0f, 0.0f);
			if (era <= 1) {
				HouseDetail3D::AddFenceSpan(b, rpos(-0.26f, 0.0f, 0.42f), rot, 0.24f, 0.072f, cream, false, 4);
				HouseDetail3D::AddFenceSpan(b, rpos( 0.26f, 0.0f, 0.42f), rot, 0.24f, 0.072f, cream, false, 4);
			} else {
				rbox(-0.26f, 0.038f, 0.42f, 0.22f, 0.076f, 0.055f, leaf_col, 3.0f, 0.0f);
				rbox( 0.26f, 0.038f, 0.42f, 0.22f, 0.076f, 0.055f, leaf_col, 3.0f, 0.0f);
			}

			if (design == 1) {
				// 1: L-Shaped Cross-Gable House
				rbox(0, 0.04f, 0, 0.74f, 0.08f, 0.74f, plinth, 7.0f, 0.0f);
				rbox(-0.10f, 0.28f, -0.06f, 0.42f, 0.40f, 0.56f, wcol, 0.0f, wdet);
				rbox( 0.14f, 0.27f,  0.10f, 0.34f, 0.38f, 0.36f, wcol, 0.0f, wdet);
				HouseDetail3D::AddEntrancePorch(b, rpos(-0.12f, 0.08f, 0.22f), rot, 0.095f, 0.14f, door_pal, limestone, rcol, true, 2.0f, rdet);
				rroof(-0.10f, 0.48f, -0.06f, 0.46f, 0.60f, roof_h, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				rroof( 0.14f, 0.46f,  0.10f, 0.38f, 0.40f, roof_h * 0.9f, true, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				HouseDetail3D::AddChimneyStack(b, rpos(-0.22f, 0.54f, -0.18f), rot, 0.065f, 0.16f, 0.065f, brick_red, limestone, 1);
			} else if (design == 2) {
				// 2: Square Hipped/Pyramidal Villa w/ Wrap Veranda Porch & Posts
				rbox(0, 0.04f, 0, 0.70f, 0.08f, 0.70f, plinth, 7.0f, 0.0f);
				rbox(0, 0.28f, 0, 0.54f, 0.40f, 0.54f, wcol, 0.0f, wdet);
				rbox(0, 0.23f, 0, 0.68f, 0.035f, 0.68f, rcol, 2.0f, rdet);
				for (float cx : {-0.31f, 0.31f}) {
					for (float cz : {-0.31f, 0.31f}) {
						rbox(cx, 0.15f, cz, 0.025f, 0.14f, 0.025f, cream, 4.0f, 0.72f);
					}
				}
				rbox(0, 0.15f, 0.275f, 0.095f, 0.14f, 0.015f, door_pal, 4.0f, 0.72f);
				b.add_prism_cone(tile_center + Vector3(0, 0.48f, 0), 0.36f, 0.04f, roof_h, 4, rcol, 2.0f, rdet, kPi * 0.25f);
			} else if (design == 3) {
				// 3: Cape Cod House w/ Twin Front Gabled Dormers, Flowerboxes, Downspout & Chimney
				rbox(0, 0.04f, 0, 0.68f, 0.08f, 0.58f, plinth, 7.0f, 0.0f);
				rbox(0, 0.26f, 0, 0.62f, 0.36f, 0.50f, wcol, 0.0f, wdet);
				HouseDetail3D::AddDownspout(b, rpos(0.312f, 0.08f, 0.252f), rot, 0.0f, 0.0f, 0.36f, iron);
				HouseDetail3D::AddWindowFlowerBox(b, rpos(-0.18f, 0.21f, 0.25f), rot, 0.12f, timber, leaf_col, Color(0.90f, 0.30f, 0.36f));
				HouseDetail3D::AddWindowFlowerBox(b, rpos( 0.18f, 0.21f, 0.25f), rot, 0.12f, timber, leaf_col, Color(0.90f, 0.30f, 0.36f));
				HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, 0.25f), rot, 0.095f, 0.14f, door_pal, limestone, rcol, true, 2.0f, rdet);
				rroof(0, 0.44f, 0, 0.68f, 0.58f, roof_h + 0.04f, true, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				HouseDetail3D::AddDormerWindow(b, rpos(-0.15f, 0.48f, 0.15f), rot, 0.12f, 0.10f, 0.12f, cream, rcol, rdet);
				HouseDetail3D::AddDormerWindow(b, rpos( 0.15f, 0.48f, 0.15f), rot, 0.12f, 0.10f, 0.12f, cream, rcol, rdet);
				HouseDetail3D::AddChimneyStack(b, rpos(0.22f, 0.52f, -0.10f), rot, 0.065f, 0.17f, 0.065f, brick_red, limestone, 1);
			} else if (design == 4) {
				// 4: Farmhouse Barn-Gambrel House w/ Side Lean-To Shed & Porch
				rbox(0, 0.04f, 0, 0.72f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
				rbox(-0.06f, 0.30f, 0, 0.48f, 0.44f, 0.56f, wcol, 0.0f, wdet);
				rbox( 0.24f, 0.21f, 0, 0.20f, 0.26f, 0.42f, ShadeCol(wcol, 0.92f), 0.0f, wdet);
				rbox( 0.24f, 0.35f, 0, 0.23f, 0.025f, 0.45f, rcol, 2.0f, rdet);
				HouseDetail3D::AddEntrancePorch(b, rpos(-0.06f, 0.08f, 0.28f), rot, 0.095f, 0.14f, door_pal, stone_warm, rcol, true, 2.0f, rdet);
				rroof(-0.06f, 0.52f, 0, 0.54f, 0.62f, 0.22f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				HouseDetail3D::AddChimneyStack(b, rpos(-0.18f, 0.58f, -0.12f), rot, 0.065f, 0.16f, 0.065f, brick_red, limestone, 2);
			} else if (design == 5) {
				// 5: Twin Semi-Detached Bungalows on One Lot w/ Dual Doors & Center Chimney
				rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.58f, plinth, 7.0f, 0.0f);
				rbox(-0.18f, 0.24f, 0, 0.34f, 0.32f, 0.50f, wcol, 0.0f, wdet);
				rbox( 0.18f, 0.24f, 0, 0.34f, 0.32f, 0.50f, ShadeCol(wcol, 0.95f), 0.0f, wdet);
				rbox(-0.18f, 0.145f, 0.256f, 0.085f, 0.13f, 0.015f, door_pal, 4.0f, 0.72f);
				rbox( 0.18f, 0.145f, 0.256f, 0.085f, 0.13f, 0.015f, kDoors[(m_rnd + 1U) & 3U], 4.0f, 0.72f);
				rroof(-0.18f, 0.40f, 0, 0.38f, 0.56f, 0.17f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				rroof( 0.18f, 0.40f, 0, 0.38f, 0.56f, 0.17f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				HouseDetail3D::AddChimneyStack(b, rpos(0.0f, 0.44f, -0.10f), rot, 0.075f, 0.14f, 0.075f, brick_red, limestone, 2);
			} else if (design == 6) {
				// 6: Split-Level Residence w/ Stepped Wing & Garage Door
				rbox(0, 0.04f, 0, 0.76f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
				rbox(-0.15f, 0.22f, 0, 0.36f, 0.28f, 0.54f, wcol, 0.0f, wdet);
				rbox(-0.15f, 0.15f, 0.275f, 0.22f, 0.15f, 0.016f, silver, 2.0f, 0.80f);
				rbox( 0.16f, 0.32f, 0, 0.34f, 0.48f, 0.54f, ShadeCol(wcol, 1.04f), 0.0f, wdet);
				rbox( 0.16f, 0.15f, 0.275f, 0.09f, 0.14f, 0.016f, door_pal, 4.0f, 0.72f);
				rroof(-0.15f, 0.36f, 0, 0.40f, 0.58f, 0.12f, true, rcol, 2.0f, rdet);
				rroof( 0.16f, 0.56f, 0, 0.38f, 0.58f, 0.14f, true, rcol, 2.0f, rdet);
			} else if (design == 7) {
				// 7: U-Courtyard Villa w/ Garden Entry & Flower Planter
				rbox(0, 0.04f, 0, 0.74f, 0.08f, 0.70f, plinth, 7.0f, 0.0f);
				rbox(0, 0.26f, -0.16f, 0.66f, 0.36f, 0.28f, wcol, 0.0f, wdet);
				rbox(-0.22f, 0.25f, 0.12f, 0.22f, 0.34f, 0.34f, wcol, 0.0f, wdet);
				rbox( 0.22f, 0.25f, 0.12f, 0.22f, 0.34f, 0.34f, wcol, 0.0f, wdet);
				rbox(0, 0.15f, -0.016f, 0.10f, 0.14f, 0.015f, door_pal, 4.0f, 0.72f);
				HouseDetail3D::AddPlanterBox(b, rpos(0, 0.08f, 0.24f), rot, 0.16f, 0.036f, 0.08f, limestone, leaf_col, true);
				rroof(0, 0.44f, -0.16f, 0.70f, 0.32f, 0.16f, true, rcol, 2.0f, rdet);
			} else if (design == 8) {
				// 8: Tall Narrow 2.5-Story Craftsman / Bay-Window Home
				rbox(0, 0.04f, 0, 0.56f, 0.08f, 0.66f, plinth, 7.0f, 0.0f);
				rbox(0, 0.33f, 0, 0.48f, 0.50f, 0.58f, wcol, 0.0f, wdet);
				rbox(0, 0.20f, 0.32f, 0.26f, 0.24f, 0.08f, limestone, 7.0f, 0.0f);
				rbox(0, 0.33f, 0.32f, 0.28f, 0.024f, 0.10f, rcol, 2.0f, rdet);
				rbox(0, 0.22f, 0.365f, 0.18f, 0.12f, 0.014f, glass_blue, 6.0f, 0.2f);
				rroof(0, 0.58f, 0, 0.54f, 0.64f, 0.22f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				HouseDetail3D::AddChimneyStack(b, rpos(0.16f, 0.62f, -0.14f), rot, 0.065f, 0.16f, 0.065f, brick_red, limestone, 2);
			} else if (design == 9) {
				// 9: Steep Alpine / Mansard Residence w/ Timber Front Balcony & Railing
				rbox(0, 0.04f, 0, 0.66f, 0.08f, 0.62f, plinth, 7.0f, 0.0f);
				rbox(0, 0.28f, 0, 0.58f, 0.40f, 0.54f, wcol, 0.0f, wdet);
				HouseDetail3D::AddBalconyWithRail(b, rpos(0, 0.33f, 0.27f), rot, 0.44f, 0.09f, timber, timber, false, true, leaf_col);
				rbox(0, 0.15f, 0.275f, 0.095f, 0.14f, 0.015f, timber, 4.0f, 0.72f);
				rroof(0, 0.48f, 0, 0.66f, 0.62f, 0.26f, true, roof_brown, 2.0f, 0.52f, &wcol, 0.0f, wdet);
				HouseDetail3D::AddChimneyStack(b, rpos(-0.18f, 0.56f, -0.12f), rot, 0.07f, 0.17f, 0.07f, stone_warm, limestone, 1);
			} else if (design == 10) {
				// 10: Corner-Turret Villa (Era 0-1) or Modern Cantilever Home w/ Solar (Era 2-3)
				rbox(0, 0.04f, 0, 0.72f, 0.08f, 0.68f, plinth, 7.0f, 0.0f);
				if (era <= 1) {
					rbox(-0.06f, 0.28f, 0, 0.54f, 0.40f, 0.54f, wcol, 0.0f, wdet);
					rroof(-0.06f, 0.48f, 0, 0.60f, 0.60f, 0.20f, true, rcol, 2.0f, rdet);
					HouseDetail3D::AddEntrancePorch(b, rpos(-0.12f, 0.08f, 0.27f), rot, 0.095f, 0.14f, door_pal, limestone, rcol, true, 2.0f, rdet);
					b.add_prism_cone(rpos(0.24f, 0.08f, 0.22f), 0.14f, 0.14f, 0.50f, 8, ShadeCol(wcol, 1.05f), 0.0f, wdet);
					b.add_prism_cone(rpos(0.24f, 0.58f, 0.22f), 0.16f, 0.01f, 0.22f, 8, slate, 2.0f, 0.52f);
					b.add_prism_cone(rpos(0.24f, 0.80f, 0.22f), 0.016f, 0.004f, 0.06f, 4, gold, 5.0f, 0.85f);
				} else {
					rbox(0, 0.22f, 0, 0.64f, 0.28f, 0.58f, wcol, 0.0f, 0.45f);
					rbox(0.06f, 0.46f, -0.04f, 0.54f, 0.24f, 0.46f, concrete, 5.0f, 0.1f);
					rbox(0.06f, 0.59f, -0.04f, 0.60f, 0.04f, 0.52f, steel, 5.0f, 0.8f);
					if (era >= 3) {
						HouseDetail3D::AddRoofSolarArray(b, rpos(0.06f, 0.61f, -0.04f), rot, 0.34f, 0.22f, 2, silver);
					}
					rbox(-0.14f, 0.16f, 0.295f, 0.24f, 0.15f, 0.018f, glass_blue, 6.0f, 0.2f);
				}
			} else {
				// 0 & 11: Classic Detached House w/ Porch + Chimney (Era 0-1) or Side Garage (Era 2-3 / Design 11)
				float bw = (design == 11) ? 0.62f : 0.54f;
				float bd = (design == 11) ? 0.54f : 0.56f;
				float bh = (era >= 2) ? 0.46f : 0.40f;
				rbox(0, 0.04f, 0, bw + 0.06f, 0.08f, bd + 0.06f, plinth, 7.0f, 0.0f);
				rbox(0, 0.08f + bh * 0.5f, 0, bw, bh, bd, wcol, 0.0f, wdet);
				HouseDetail3D::AddDownspout(b, rpos(-bw * 0.5f - 0.002f, 0.08f, bd * 0.5f + 0.002f), rot, 0.0f, 0.0f, bh, iron);
				if (era <= 1) {
					HouseDetail3D::AddStreetFurniture(b, rpos(0.11f, 0.0f, 0.42f), rot, 0, Color(0.76f, 0.18f, 0.16f), iron);
				}
				rroof(0, 0.08f + bh, 0, bw + 0.08f, bd + 0.08f, (era == 1 || design == 11) ? 0.15f : roof_h, true, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				if (era <= 1 && design != 11) {
					HouseDetail3D::AddChimneyStack(b, rpos(bw * 0.24f, 0.08f + bh + 0.06f, -bd * 0.18f), rot, 0.075f, 0.20f, 0.075f, brick_red, limestone, 2);
					HouseDetail3D::AddEntrancePorch(b, rpos(0, 0.08f, bd * 0.5f), rot, 0.095f, 0.14f, door_pal, limestone, rcol, true, 2.0f, rdet);
				} else {
					float gar_w = (design == 11) ? 0.18f : 0.20f;
					float gar_x = bw * 0.5f + gar_w * 0.5f;
					rbox(gar_x, 0.18f, 0.06f, gar_w, 0.26f, 0.34f, ShadeCol(wcol, 0.94f), 0.0f, 0.45f);
					rbox(gar_x, 0.14f, 0.232f, gar_w * 0.74f, 0.16f, 0.015f, silver, 2.0f, 0.80f);
					rbox(gar_x, 0.235f, 0.236f, 0.03f, 0.024f, 0.02f, lamp_warm, 6.0f, 0.90f);
					rbox(0, 0.15f, bd * 0.5f + 0.008f, 0.095f, 0.14f, 0.015f, door_pal, 4.0f, 0.72f);
				}
			}

			// Era-appropriate rooftop TV aerial (Era 1) or satellite dish (Era 2) placed cleanly above roof slope
			if (era == 1 && (design == 0 || design == 3 || design == 8)) {
				float ant_y = (design == 8) ? 0.68f : ((design == 3) ? 0.63f : 0.58f);
				HouseDetail3D::AddRoofTVAntenna(b, rpos(-0.14f, ant_y, -0.04f), rot, 0.14f, silver);
			} else if (era == 2 && (design == 0 || design == 5 || design == 11)) {
				float dish_y = (design == 0) ? 0.68f : ((design == 5) ? 0.55f : 0.64f);
				HouseDetail3D::AddRoofSatDish(b, rpos(-0.16f, dish_y, -0.08f), rot, 0.75f, silver, steel);
			}

			// Safe rotated corner courtyard shrub (avoids clipping into house walls or side garage)
			b.add_foliage_cluster(rpos(-0.34f, 0.085f, 0.31f), 0.085f, 0.072f, 0.085f, 6, leaf_col, 3.0f);
			return;
		}
	}
}
