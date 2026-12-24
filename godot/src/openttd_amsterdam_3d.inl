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

// =============================================================================
// 6 Authentic Dutch Building Styles (100% facing arch_facing toward canal/street)
// =============================================================================
inline bool TryAddDutchHouse(MeshData &b, const Godot3DTileData &td, const Vector3 &origin, int tx, int ty)
{
	if (td.arch_style == 0 || td.landmark_id != 0) return false;
	const uint32_t h = HashTileCoord(tx, ty, td.house_style + 131U);
	const int rot = (td.arch_facing & 0x80) ? static_cast<int>(td.arch_facing & 3) : static_cast<int>(h & 3);

	const Color white_trim(0.94f, 0.93f, 0.89f);
	const Color stone_plinth(0.46f, 0.45f, 0.44f);
	const Color slate_roof(0.22f, 0.23f, 0.26f);
	const Color clay_roof(0.58f, 0.24f, 0.16f);
	const Color glass_c(0.24f, 0.42f, 0.56f);
	const Color glass_mod(0.30f, 0.50f, 0.66f);
	const Color leaf_c(0.20f, 0.44f, 0.18f);

	const uint8_t style = td.arch_style;
	if (style == static_cast<uint8_t>(Godot3DArchStyle::CanalHouseGable)) {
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
		float total_w = 0.90f;
		float bay_w = total_w / static_cast<float>(count);
		float depth = 0.68f;
		// Stone canal pavement stoop plinth (edge-to-edge Dutch klinkers so canal blocks knit seamlessly!)
		RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 1.00f, 0.05f, 1.00f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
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
		int var = static_cast<int>(h % 5);
		float bh = (td.variant == static_cast<uint8_t>(Godot3DHouseKind::OfficeTall) || td.variant == static_cast<uint8_t>(Godot3DHouseKind::OfficeMedium))
			? (0.92f + static_cast<float>((h >> 4) % 4) * 0.22f)
			: (0.58f + static_cast<float>((h >> 4) % 3) * 0.16f);
		RBox(b, origin, rot, 0.0f, 0.03f, 0.0f, 0.96f, 0.06f, 0.96f, Color(0.56f, 0.58f, 0.60f), 5.0f, 0.08f);
		if (var == 0 || var == 2) {
			// Sleek blue-glass stepped cantilever tower with dark steel mullions & penthouse crown
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.40f, 0.0f, 0.74f, bh * 0.80f, 0.70f, glass_mod, 6.0f, 0.22f);
			RBox(b, origin, rot, 0.06f, 0.06f + bh * 0.86f, -0.04f, 0.56f, bh * 0.30f, 0.54f, Color(0.76f, 0.80f, 0.86f), 5.0f, 0.40f);
			RBox(b, origin, rot, 0.06f, 0.06f + bh * 1.03f, -0.04f, 0.36f, 0.06f, 0.34f, Color(0.32f, 0.36f, 0.42f), 5.0f, 0.75f);
			for (int f = 1; f <= 3; f++) {
				RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.20f * f, 0.0f, 0.76f, 0.022f, 0.72f, Color(0.30f, 0.34f, 0.40f), 5.0f, 0.82f);
			}
		} else if (var == 1 || var == 3) {
			// Muted warm bronze-brick & curtain-wall Dutch office slab with parapet roof
			Color facade_c = (var == 1) ? Color(0.48f, 0.38f, 0.32f) : Color(0.56f, 0.54f, 0.50f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.50f, 0.0f, 0.78f, bh, 0.64f, facade_c, 5.0f, 0.16f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.50f, 0.325f, 0.66f, bh * 0.78f, 0.018f, glass_mod, 6.0f, 0.22f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh * 0.50f, -0.325f, 0.66f, bh * 0.78f, 0.018f, glass_mod, 6.0f, 0.22f);
			// Dark architectural roof parapet & recessed mechanical unit
			RBox(b, origin, rot, 0.0f, 0.06f + bh + 0.020f, 0.0f, 0.80f, 0.04f, 0.66f, Color(0.28f, 0.30f, 0.34f), 5.0f, 0.60f);
			RBox(b, origin, rot, 0.0f, 0.06f + bh + 0.06f, 0.0f, 0.42f, 0.05f, 0.36f, Color(0.68f, 0.70f, 0.72f), 5.0f, 0.35f);
		} else {
			// Twin slim pale-concrete & glass residential towers
			RBox(b, origin, rot, -0.20f, 0.06f + bh * 0.48f, 0.06f, 0.34f, bh * 0.96f, 0.54f, Color(0.84f, 0.85f, 0.86f), 5.0f, 0.14f);
			RBox(b, origin, rot,  0.22f, 0.06f + bh * 0.36f, -0.06f, 0.32f, bh * 0.72f, 0.52f, glass_mod, 6.0f, 0.22f);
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
	return false;
}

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
	const Vector3 c2x2 = tile_center + Vector3(0.5f, 0.0f, 0.5f);
	const Vector3 c2x1 = tile_center + Vector3(0.5f, 0.0f, 0.0f);
	const Vector3 c1x2 = tile_center + Vector3(0.0f, 0.0f, 0.5f);
	const Vector3 c1x1 = tile_center;

	switch (kind) {
		case Godot3DLandmarkKind::CentraalStation: { // 2x2 Cuypers Neo-Renaissance palace + curved iron/glass trainshed
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, sandstone, 7.0f, 0.0f);
			// Front palace wing (red brick + sandstone bands)
			RBox(b, c2x2, rot, 0.0f, 0.34f, 0.42f, 1.84f, 0.56f, 0.56f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 0.22f, 0.42f, 1.88f, 0.05f, 0.60f, sandstone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.44f, 0.42f, 1.88f, 0.05f, 0.60f, sandstone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 0.62f, 0.42f, 1.88f, 0.62f, 0.24f, true, slate, 2.0f, 0.40f, &brick_red, 0.0f, 0.42f);
			// Central entrance gable
			RBox(b, c2x2, rot, 0.0f, 0.46f, 0.66f, 0.46f, 0.78f, 0.24f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 0.22f, 0.79f, 0.22f, 0.26f, 0.04f, iron_c, 6.0f, 0.15f);
			RRoof(b, c2x2, rot, 0.0f, 0.85f, 0.66f, 0.50f, 0.28f, 0.22f, false, slate, 2.0f, 0.40f, &sandstone, 7.0f, 0.0f);
			// Twin iconic clock & wind-vane towers
			for (float sx : {-0.54f, 0.54f}) {
				RBox(b, c2x2, rot, sx, 0.56f, 0.56f, 0.28f, 1.00f, 0.28f, brick_red, 0.0f, 0.42f);
				RBox(b, c2x2, rot, sx, 0.92f, 0.71f, 0.13f, 0.13f, 0.02f, white_c, 6.0f, 0.90f);
				b.add_prism_cone(RPos(c2x2, rot, sx, 1.06f, 0.56f), 0.17f, 0.02f, 0.42f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
				b.add_prism_cone(RPos(c2x2, rot, sx, 1.48f, 0.56f), 0.02f, 0.008f, 0.14f, 6, gold, 5.0f, 0.85f);
			}
			// Rear sweeping iron-and-glass trainshed vault
			b.add_cylinder_h(RPos(c2x2, rot, -0.88f, 0.36f, -0.34f), RPos(c2x2, rot, 0.88f, 0.36f, -0.34f), 0.44f, 12, glass_blue, 6.0f, 0.22f);
			for (float rx : {-0.84f, -0.28f, 0.28f, 0.84f}) {
				RBox(b, c2x2, rot, rx, 0.42f, -0.34f, 0.045f, 0.72f, 0.90f, iron_c, 5.0f, 0.85f);
			}
			return true;
		}
		case Godot3DLandmarkKind::RoyalPalaceDam: { // 2x2 Bentheim sandstone Dutch Classical palace + cupola
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.62f, 0.60f, 0.56f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.38f, 0.0f, 1.72f, 0.64f, 1.38f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.72f, 0.0f, 1.78f, 0.06f, 1.44f, sandstone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 0.75f, 0.0f, 1.72f, 1.38f, 0.20f, true, slate, 2.0f, 0.45f);
			// Central sculpted pediment front & back
			RBox(b, c2x2, rot, 0.0f, 0.44f, 0.70f, 0.62f, 0.68f, 0.12f, sandstone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 0.78f, 0.70f, 0.68f, 0.16f, 0.20f, false, pale_stone, 7.0f, 0.0f);
			// Iconic octagonal domed clock cupola
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 0.86f, 0.05f), 0.24f, 0.22f, 0.28f, 8, sandstone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.14f, 0.05f), 0.25f, 0.10f, 0.22f, 8, slate, 2.0f, 0.45f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.36f, 0.05f), 0.04f, 0.008f, 0.18f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::NationalMonument: { // 1x1 Dam Square white travertine obelisk on paved stone plinth
			RBox(b, c1x1, rot, 0.0f, 0.04f, 0.0f, 0.98f, 0.08f, 0.98f, Color(0.70f, 0.68f, 0.64f), 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.08f, 0), 0.34f, 0.24f, 0.12f, 10, travertine, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 0.20f, 0), 0.12f, 0.06f, 1.08f, 8, travertine, 7.0f, 0.0f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.28f, 0), 0.06f, 0.01f, 0.10f, 8, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::Rijksmuseum: { // 2x2 Neo-Gothic red brick w/ twin spires & central bicycle arch
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.56f, 0.52f), 7.0f, 0.0f);
			// Twin flanking museum wings leaving central open passage illusion
			RBox(b, c2x2, rot, -0.58f, 0.34f, 0.0f, 0.68f, 0.56f, 1.28f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot,  0.58f, 0.34f, 0.0f, 0.68f, 0.56f, 1.28f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 0.48f, 0.0f, 0.52f, 0.34f, 1.18f, brick_red, 0.0f, 0.42f); // Elevated gallery over arch
			RBox(b, c2x2, rot, 0.0f, 0.18f, 0.0f, 0.32f, 0.24f, 1.22f, Color(0.14f, 0.15f, 0.18f), 7.0f, 0.0f); // Dark passage tunnel
			RRoof(b, c2x2, rot, 0.0f, 0.62f, 0.0f, 1.88f, 1.32f, 0.26f, true, slate, 2.0f, 0.45f, &sandstone, 7.0f, 0.0f);
			// Twin tall pointed Gothic towers flanking central arch
			for (float sx : {-0.34f, 0.34f}) {
				RBox(b, c2x2, rot, sx, 0.60f, 0.42f, 0.28f, 1.08f, 0.28f, brick_dark, 0.0f, 0.42f);
				RBox(b, c2x2, rot, sx, 0.96f, 0.42f, 0.32f, 0.06f, 0.32f, sandstone, 7.0f, 0.0f);
				b.add_prism_cone(RPos(c2x2, rot, sx, 1.14f, 0.42f), 0.18f, 0.015f, 0.52f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
				b.add_prism_cone(RPos(c2x2, rot, sx, 1.66f, 0.42f), 0.02f, 0.008f, 0.10f, 4, gold, 5.0f, 0.85f);
			}
			// Corner pavilions
			for (float sx : {-0.84f, 0.84f}) {
				for (float sz : {-0.54f, 0.54f}) {
					RBox(b, c2x2, rot, sx, 0.42f, sz, 0.26f, 0.72f, 0.26f, brick_red, 0.0f, 0.42f);
					b.add_prism_cone(RPos(c2x2, rot, sx, 0.78f, sz), 0.17f, 0.02f, 0.28f, 4, slate, 2.0f, 0.45f, kPi * 0.25f);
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
		case Godot3DLandmarkKind::OudeKerk: { // 1x2 Gothic brick hall church + octagonal white lantern spire
			RBox(b, c1x2, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 1.92f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			RBox(b, c1x2, rot, 0.0f, 0.32f, -0.18f, 0.82f, 0.52f, 1.32f, brick_dark, 0.0f, 0.42f);
			RRoof(b, c1x2, rot, 0.0f, 0.58f, -0.18f, 0.86f, 1.36f, 0.28f, false, slate, 2.0f, 0.45f, &brick_dark, 0.0f, 0.42f);
			RBox(b, c1x2, rot, 0.0f, 0.52f, 0.62f, 0.36f, 0.92f, 0.36f, brick_red, 0.0f, 0.42f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 0.98f, 0.62f), 0.18f, 0.14f, 0.34f, 8, pale_stone, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 1.32f, 0.62f), 0.16f, 0.015f, 0.48f, 8, slate, 2.0f, 0.45f);
			return true;
		}
		case Godot3DLandmarkKind::AdamTower: { // 1x1 ribbed tower w/ cantilevered observation crown & red swing!
			RBox(b, c1x1, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 0.94f, Color(0.58f, 0.59f, 0.61f), 5.0f, 0.1f);
			RBox(b, c1x1, rot, 0.0f, 0.92f, 0.0f, 0.56f, 1.72f, 0.44f, Color(0.84f, 0.85f, 0.86f), 5.0f, 0.14f);
			RBox(b, c1x1, rot, 0.0f, 0.92f, 0.228f, 0.44f, 1.56f, 0.016f, glass_blue, 6.0f, 0.22f);
			// Cantilevered dramatic white observation crown + red Over-the-Edge swing
			RBox(b, c1x1, rot, 0.0f, 1.88f, 0.04f, 0.72f, 0.22f, 0.60f, white_c, 5.0f, 0.12f);
			RBox(b, c1x1, rot, 0.0f, 1.84f, 0.346f, 0.62f, 0.10f, 0.016f, glass_blue, 6.0f, 0.22f);
			RBox(b, c1x1, rot, 0.0f, 2.10f, 0.26f, 0.24f, 0.18f, 0.04f, Color(0.88f, 0.20f, 0.18f), 5.0f, 0.80f);
			b.add_prism_cone(c1x1 + Vector3(0, 1.99f, 0), 0.025f, 0.008f, 0.42f, 6, iron_c, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::EyeFilmMuseum: { // 2x1 bright-white faceted geometric wedge overlooking the IJ
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.62f, 0.64f, 0.66f), 5.0f, 0.1f);
			RBox(b, c2x1, rot, -0.10f, 0.26f, 0.0f, 1.48f, 0.40f, 0.56f, white_c, 5.0f, 0.12f);
			// Sweeping angled white faceted cantilever wedge
			b.add_prism_cone(RPos(c2x1, rot, 0.18f, 0.22f, 0.02f), 0.62f, 0.18f, 0.48f, 4, white_c, 5.0f, 0.10f, kPi * 0.15f);
			RBox(b, c2x1, rot, 0.34f, 0.18f, 0.26f, 0.58f, 0.24f, 0.04f, glass_blue, 6.0f, 0.24f);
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
		case Godot3DLandmarkKind::Concertgebouw: { // 2x1 Neoclassical pale-brick hall w/ colonnaded portico & golden lyre
			RBox(b, c2x1, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.94f, Color(0.66f, 0.64f, 0.60f), 7.0f, 0.0f);
			RBox(b, c2x1, rot, 0.0f, 0.34f, -0.04f, 1.66f, 0.56f, 0.72f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x1, rot, 0.0f, 0.62f, -0.04f, 1.72f, 0.76f, 0.22f, true, slate, 2.0f, 0.45f);
			// Classical portico columns + triangular pediment
			for (float cx : {-0.44f, -0.22f, 0.0f, 0.22f, 0.44f}) {
				RBox(b, c2x1, rot, cx, 0.30f, 0.38f, 0.06f, 0.48f, 0.06f, travertine, 7.0f, 0.0f);
			}
			RBox(b, c2x1, rot, 0.0f, 0.56f, 0.38f, 1.06f, 0.06f, 0.14f, travertine, 7.0f, 0.0f);
			RRoof(b, c2x1, rot, 0.0f, 0.59f, 0.38f, 1.06f, 0.14f, 0.20f, false, travertine, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c2x1, rot, 0.0f, 0.80f, 0.38f), 0.055f, 0.015f, 0.14f, 6, gold, 5.0f, 0.85f);
			return true;
		}
		case Godot3DLandmarkKind::VanGoghMuseum: { // 1x2 Rietveld geometric sandstone/glass volumes + glass atrium
			RBox(b, c1x2, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 1.92f, Color(0.62f, 0.62f, 0.58f), 5.0f, 0.1f);
			RBox(b, c1x2, rot, -0.06f, 0.32f, -0.26f, 0.72f, 0.52f, 1.06f, Color(0.84f, 0.83f, 0.78f), 5.0f, 0.12f);
			RBox(b, c1x2, rot,  0.10f, 0.48f, -0.52f, 0.48f, 0.34f, 0.52f, Color(0.90f, 0.89f, 0.84f), 5.0f, 0.12f);
			b.add_prism_cone(RPos(c1x2, rot, 0.0f, 0.06f, 0.56f), 0.38f, 0.38f, 0.36f, 12, glass_blue, 6.0f, 0.25f);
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
		case Godot3DLandmarkKind::BeursVanBerlage: { // 1x2 Monumental red-brick exchange hall + copper roof + clock tower
			RBox(b, c1x2, rot, 0.0f, 0.03f, 0.0f, 0.94f, 0.06f, 1.92f, Color(0.54f, 0.52f, 0.48f), 7.0f, 0.0f);
			RBox(b, c1x2, rot, 0.0f, 0.34f, -0.06f, 0.82f, 0.56f, 1.56f, brick_red, 0.0f, 0.42f);
			RRoof(b, c1x2, rot, 0.0f, 0.62f, -0.06f, 0.84f, 1.58f, 0.22f, false, copper_green, 5.0f, 0.55f, &brick_red, 0.0f, 0.42f);
			RBox(b, c1x2, rot, -0.22f, 0.62f, 0.68f, 0.32f, 1.12f, 0.32f, brick_red, 0.0f, 0.42f);
			RBox(b, c1x2, rot, -0.22f, 1.06f, 0.848f, 0.14f, 0.14f, 0.018f, white_c, 6.0f, 0.90f);
			b.add_prism_cone(RPos(c1x2, rot, -0.22f, 1.18f, 0.68f), 0.18f, 0.02f, 0.24f, 4, copper_green, 5.0f, 0.55f, kPi * 0.25f);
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
		case Godot3DLandmarkKind::ZuidasValleyTower: { // 2x2 Jagged terraced stone-and-glass towers w/ vertical gardens
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.58f, 0.60f), 5.0f, 0.1f);
			RBox(b, c2x2, rot, -0.44f, 0.78f, -0.26f, 0.68f, 1.44f, 0.68f, glass_blue, 6.0f, 0.22f);
			RBox(b, c2x2, rot,  0.42f, 1.02f,  0.14f, 0.64f, 1.92f, 0.66f, Color(0.84f, 0.82f, 0.78f), 5.0f, 0.14f);
			RBox(b, c2x2, rot,  0.04f, 0.36f,  0.34f, 0.92f, 0.60f, 0.56f, glass_blue, 6.0f, 0.22f);
			// Signature green cascading terrace planters
			for (int k = 0; k < 5; k++) {
				RBox(b, c2x2, rot, -0.36f + k * 0.20f, 0.52f + (k % 3) * 0.34f, 0.14f, 0.34f, 0.07f, 0.30f, leaf_c, 3.0f, 0.0f);
			}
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
		default:
			break;
	}
	return false;
}

} // namespace Amsterdam3D
