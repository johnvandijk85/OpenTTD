// Included inside anonymous namespace of godot/src/openttd_world_3d.cpp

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
	const Color silver(0.84f, 0.86f, 0.90f);
	const Color lamp_glow(1.00f, 0.96f, 0.80f);

	static constexpr Color kTeamColors[4] = {
		Color(0.16f, 0.36f, 0.72f),
		Color(0.72f, 0.18f, 0.18f),
		Color(0.16f, 0.48f, 0.28f),
		Color(0.74f, 0.52f, 0.14f),
	};
	Color team_col = kTeamColors[(m_rnd >> 2) & 3U];

	auto add_striped_pitch = [&](float px, float pz, bool draw_goals) {
		for (int s = 0; s < 3; s++) {
			float sx0 = static_cast<float>(s) * (px / 3.0f);
			float sx1 = static_cast<float>(s + 1) * (px / 3.0f);
			add_qbox(sx0, sx1, 0.005f, 0.024f, 0.0f, pz, ((s + sub_x) & 1) ? pitch_a : pitch_b, 0.0f, 0.55f);
		}
		add_qbox(0.0f, px, 0.024f, 0.030f, pz - 0.022f, pz, chalk, 5.0f, 0.0f);
		add_qbox(px - 0.022f, px, 0.024f, 0.030f, 0.0f, pz, chalk, 5.0f, 0.0f);
		add_qbox(0.0f, 0.016f, 0.024f, 0.030f, 0.0f, pz - 0.022f, chalk, 5.0f, 0.0f);
		add_qbox(0.09f, 0.11f, 0.024f, 0.030f, 0.0f, 0.10f, chalk, 5.0f, 0.0f);
		add_qbox(0.0f, 0.09f, 0.024f, 0.030f, 0.09f, 0.11f, chalk, 5.0f, 0.0f);
		add_qbox(px - 0.16f, px - 0.14f, 0.024f, 0.030f, 0.0f, pz * 0.52f, chalk, 5.0f, 0.0f);
		add_qbox(px - 0.16f, px - 0.022f, 0.024f, 0.030f, pz * 0.50f, pz * 0.525f, chalk, 5.0f, 0.0f);
		if (draw_goals && sub_y == 0) {
			Vector3 g_l = c22 + Vector3(qx * (px - 0.025f), 0.025f, -0.10f);
			Vector3 g_r = c22 + Vector3(qx * (px - 0.025f), 0.025f,  0.10f);
			Vector3 gt_l = g_l + Vector3(0, 0.09f, 0);
			Vector3 gt_r = g_r + Vector3(0, 0.09f, 0);
			b.add_beam(g_l, gt_l, 0.016f, 0.016f, chalk, 5.0f, 0.8f);
			b.add_beam(g_r, gt_r, 0.016f, 0.016f, chalk, 5.0f, 0.8f);
			b.add_beam(gt_l, gt_r, 0.016f, 0.016f, chalk, 5.0f, 0.8f);
		}
	};

	if (design == 0) {
		// Design 0: Classic Brick Football Ground (brick perimeter, stepped terraces, gabled roofs, 4 lattice floodlights, scoreboard)
		add_striped_pitch(0.54f, 0.43f, true);
		Color brick(0.60f, 0.31f, 0.23f);
		Color terrace_bench(0.56f, 0.42f, 0.28f);
		Color roof_slate(0.28f, 0.31f, 0.36f);

		for (int t = 0; t < 3; t++) {
			float h = 0.08f + static_cast<float>(t) * 0.085f;
			float zo0 = 0.45f + static_cast<float>(t) * 0.13f;
			float zo1 = zo0 + 0.13f;
			float xo0 = 0.56f + static_cast<float>(t) * 0.11f;
			float xo1 = xo0 + 0.11f;
			add_qbox(0.0f, 0.56f + static_cast<float>(t) * 0.11f, 0.0f, h, zo0, zo1, (t & 1) ? terrace_bench : conc, (t & 1) ? 4.0f : 5.0f, (t & 1) ? 0.7f : 0.1f);
			add_qbox(xo0, xo1, 0.0f, h, 0.0f, zo0, (t & 1) ? terrace_bench : conc, (t & 1) ? 4.0f : 5.0f, (t & 1) ? 0.7f : 0.1f);
		}

		add_qbox(0.0f, 0.90f, 0.0f, 0.28f, 0.84f, 0.92f, brick, 0.0f, 0.15f);
		add_qbox(0.86f, 0.94f, 0.0f, 0.28f, 0.0f, 0.84f, brick, 0.0f, 0.15f);
		add_qbox(0.84f, 0.96f, 0.0f, 0.33f, 0.82f, 0.94f, Color(0.76f, 0.73f, 0.68f), 7.0f, 0.0f);

		for (float px : {0.15f, 0.52f}) {
			add_qbox(px - 0.025f, px + 0.025f, 0.08f, 0.41f, 0.47f, 0.52f, steel, 5.0f, 0.8f);
		}
		b.add_pitched_roof(c22 + Vector3(qx * 0.38f, 0.40f, qz * 0.68f), 0.76f, 0.46f, 0.14f, true, roof_slate, 2.0f, 0.78f, &team_col, 0.0f, 0.4f);

		if (sub_x == 0 && sub_y == 0) {
			Vector3 sb_c = c22 + Vector3(qx * 0.82f, 0.44f, 0.0f);
			b.add_box(sb_c + Vector3(0, -0.10f, -0.22f), Vector3(0.05f, 0.22f, 0.05f), steel, 5.0f, 0.8f);
			b.add_box(sb_c + Vector3(0, -0.10f,  0.22f), Vector3(0.05f, 0.22f, 0.05f), steel, 5.0f, 0.8f);
			b.add_box(sb_c, Vector3(0.06f, 0.22f, 0.64f), Color(0.14f, 0.24f, 0.18f), 5.0f, 0.2f);
			b.add_box(sb_c + Vector3(0.036f, 0.02f, -0.14f), Vector3(0.015f, 0.09f, 0.18f), lamp_glow, 6.0f, 0.9f);
			b.add_box(sb_c + Vector3(0.036f, 0.02f,  0.14f), Vector3(0.015f, 0.09f, 0.18f), lamp_glow, 6.0f, 0.9f);
		}

		Vector3 tower_base = qpt(0.84f, 0.28f, 0.82f);
		Vector3 tower_top = qpt(0.76f, 0.96f, 0.74f);
		b.add_beam(tower_base + Vector3(-0.04f, 0, -0.04f), tower_top, 0.035f, 0.035f, steel, 5.0f, 0.8f);
		b.add_beam(tower_base + Vector3( 0.04f, 0,  0.04f), tower_top, 0.035f, 0.035f, steel, 5.0f, 0.8f);
		b.add_box(tower_top, Vector3(0.16f, 0.12f, 0.16f), steel, 5.0f, 0.8f);
		b.add_box(tower_top + Vector3(-qx * 0.05f, -0.02f, -qz * 0.05f), Vector3(0.11f, 0.09f, 0.11f), lamp_glow, 6.0f, 0.9f);

	} else if (design == 1) {
		// Design 1: Classic Stone Athletics & Olympic Oval
		Color track_red(0.68f, 0.30f, 0.22f);
		Color limestone(0.82f, 0.77f, 0.66f);
		Color stone_dark(0.66f, 0.61f, 0.52f);

		add_qbox(0.0f, 0.42f, 0.005f, 0.024f, 0.0f, 0.34f, pitch_a, 0.0f, 0.55f);
		add_qbox(0.42f, 0.58f, 0.008f, 0.026f, 0.0f, 0.46f, track_red, 0.0f, 0.42f);
		add_qbox(0.0f, 0.42f, 0.008f, 0.026f, 0.34f, 0.48f, track_red, 0.0f, 0.42f);
		add_qbox(0.42f, 0.435f, 0.026f, 0.031f, 0.0f, 0.35f, chalk, 5.0f, 0.0f);
		add_qbox(0.0f, 0.435f, 0.026f, 0.031f, 0.34f, 0.355f, chalk, 5.0f, 0.0f);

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
			}
			Vector3 pier = qpt(ca * 0.90f, 0.21f, sa * 0.84f);
			b.add_box(pier, Vector3(0.11f, 0.42f, 0.11f), limestone, 7.0f, 0.0f);
			b.add_box(pier + Vector3(0, 0.22f, 0), Vector3(0.17f, 0.05f, 0.17f), ShadeCol(limestone, 1.05f), 7.0f, 0.0f);
		}
		if (sub_y == 0) {
			add_qbox(0.02f, 0.56f, 0.32f, 0.49f, 0.66f, 0.84f, limestone, 7.0f, 0.0f);
			b.add_pitched_roof(qpt(0.29f, 0.49f, 0.75f), 0.58f, 0.24f, 0.09f, true, Color(0.28f, 0.46f, 0.40f), 2.0f, 0.52f);
		}
		Vector3 fp = qpt(0.84f, 0.42f, 0.80f);
		b.add_box(fp + Vector3(0, 0.18f, 0), Vector3(0.022f, 0.36f, 0.022f), silver, 5.0f, 0.8f);
		b.add_box(fp + Vector3(-qx * 0.06f, 0.32f, 0), Vector3(0.11f, 0.06f, 0.015f), team_col, 0.0f, 0.4f);

	} else if (design == 2) {
		// Design 2: Mid-Century Concrete Cantilevered Bowl
		add_striped_pitch(0.53f, 0.42f, true);

		add_qbox(0.0f, 0.62f, 0.0f, 0.13f, 0.44f, 0.60f, conc, 5.0f, 0.1f);
		add_qbox(0.55f, 0.68f, 0.0f, 0.13f, 0.0f, 0.46f, conc, 5.0f, 0.1f);
		add_qbox(0.0f, 0.64f, 0.13f, 0.16f, 0.47f, 0.60f, team_col, 0.0f, 0.45f);
		add_qbox(0.57f, 0.68f, 0.13f, 0.16f, 0.0f, 0.49f, team_col, 0.0f, 0.45f);

		add_qbox(0.0f, 0.88f, 0.0f, 0.30f, 0.60f, 0.88f, dark_conc, 5.0f, 0.1f);
		add_qbox(0.68f, 0.90f, 0.0f, 0.30f, 0.0f, 0.64f, dark_conc, 5.0f, 0.1f);
		add_qbox(0.0f, 0.86f, 0.30f, 0.34f, 0.62f, 0.86f, ShadeCol(team_col, 1.08f), 0.0f, 0.45f);
		add_qbox(0.68f, 0.88f, 0.30f, 0.34f, 0.0f, 0.64f, ShadeCol(team_col, 1.08f), 0.0f, 0.45f);
		add_qbox(0.84f, 0.93f, 0.0f, 0.38f, 0.82f, 0.91f, conc, 5.0f, 0.1f);

		b.add_beam(qpt(0.0f, 0.56f, 0.91f), qpt(0.72f, 0.56f, 0.91f), 0.10f, 0.04f, silver, 5.0f, 0.8f);
		b.add_beam(qpt(0.91f, 0.56f, 0.0f), qpt(0.91f, 0.56f, 0.72f), 0.10f, 0.04f, silver, 5.0f, 0.8f);
		b.add_beam(qpt(0.36f, 0.56f, 0.91f), qpt(0.36f, 0.48f, 0.42f), 0.72f, 0.04f, silver, 2.0f, 0.8f);
		b.add_beam(qpt(0.91f, 0.56f, 0.36f), qpt(0.52f, 0.48f, 0.36f), 0.72f, 0.04f, silver, 2.0f, 0.8f);
		for (float rpos : {0.18f, 0.54f}) {
			b.add_beam(qpt(rpos, 0.36f, 0.90f), qpt(rpos, 0.59f, 0.90f), 0.05f, 0.05f, conc, 5.0f, 0.2f);
			b.add_beam(qpt(rpos, 0.59f, 0.90f), qpt(rpos, 0.50f, 0.44f), 0.04f, 0.04f, team_col, 5.0f, 0.8f);
		}
		Vector3 py_b = qpt(0.88f, 0.38f, 0.86f);
		Vector3 py_t = qpt(0.80f, 1.02f, 0.78f);
		b.add_beam(py_b, py_t, 0.09f, 0.09f, conc, 5.0f, 0.1f);
		b.add_box(py_t, Vector3(0.20f, 0.11f, 0.14f), lamp_glow, 6.0f, 0.9f);
		if (sub_x == 1 && sub_y == 0) {
			Vector3 sb = c22 + Vector3(qx * 0.86f, 0.62f, 0.0f);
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

		constexpr int kArcs = 8;
		for (int i = 0; i < kArcs; i++) {
			float a = (0.5f * kPi) * (static_cast<float>(i) + 0.5f) / static_cast<float>(kArcs);
			float ca = std::cos(a), sa = std::sin(a);
			Vector3 rim_b = qpt(ca * 0.86f, 0.22f, sa * 0.82f);
			Vector3 inner_r = qpt(ca * 0.52f, 0.48f, sa * 0.46f);
			Vector3 outer_t = qpt(ca * 0.88f, 0.43f, sa * 0.84f);
			b.add_box(rim_b, Vector3(0.26f, 0.44f, 0.26f), shell, 5.0f, 0.2f);
			b.add_box(qpt(ca * 0.90f, 0.30f, sa * 0.86f), Vector3(0.24f, 0.07f, 0.24f), team_col, 6.0f, 0.8f);
			b.add_beam(outer_t, inner_r, 0.24f, 0.045f, Color(0.84f, 0.90f, 0.96f), 6.0f, 0.18f);
			b.add_box(inner_r + Vector3(0, -0.02f, 0), Vector3(0.18f, 0.035f, 0.18f), lamp_glow, 6.0f, 0.9f);
		}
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
	const uint8_t design = Godot3DSelectHouseDesign(Godot3DHouseKind::ShoppingMall, td.extra_id, td.house_era, td.house_style, ntx, nty);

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
	static constexpr Color kAwnings[4] = {
		Color(0.82f, 0.22f, 0.20f), Color(0.18f, 0.48f, 0.78f),
		Color(0.88f, 0.58f, 0.14f), Color(0.20f, 0.58f, 0.38f),
	};

	if (design == 0) {
		// Design 0: Central Glass Pyramid Atrium Shopping Center
		add_qbox(0.0f, 0.88f, 0.0f, 0.34f, 0.0f, 0.88f, mall_wall, 0.0f, 0.48f);
		add_qbox(0.0f, 0.90f, 0.34f, 0.39f, 0.0f, 0.90f, trim, 5.0f, 0.8f);
		add_qbox(0.0f, 0.44f, 0.39f, 0.50f, 0.0f, 0.44f, trim, 5.0f, 0.8f);
		add_qbox(0.0f, 0.38f, 0.50f, 0.66f, 0.0f, 0.38f, glass, 6.0f, 0.2f);
		add_qbox(0.0f, 0.20f, 0.66f, 0.76f, 0.0f, 0.20f, ShadeCol(glass, 1.08f), 6.0f, 0.2f);
		add_qbox(0.15f, 0.80f, 0.04f, 0.20f, 0.87f, 0.90f, glass, 6.0f, 0.25f);
		add_qbox(0.87f, 0.90f, 0.04f, 0.20f, 0.15f, 0.80f, glass, 6.0f, 0.25f);
		add_qbox(0.20f, 0.72f, 0.21f, 0.26f, 0.88f, 0.96f, kAwnings[(sub_x * 2 + sub_y) & 3], 2.0f, 0.75f);
		add_qbox(0.88f, 0.96f, 0.21f, 0.26f, 0.20f, 0.72f, kAwnings[(sub_x + sub_y * 2 + 1) & 3], 2.0f, 0.75f);
		add_qbox(0.56f, 0.76f, 0.39f, 0.47f, 0.56f, 0.76f, Color(0.68f, 0.70f, 0.72f), 5.0f, 0.5f);
	} else if (design == 1) {
		// Design 1: Twin Cross-Axis Barrel-Vault Glass Galleria Mall
		add_qbox(0.0f, 0.86f, 0.0f, 0.30f, 0.0f, 0.86f, Color(0.76f, 0.78f, 0.82f), 5.0f, 0.2f);
		add_qbox(0.0f, 0.88f, 0.30f, 0.35f, 0.0f, 0.88f, Color(0.22f, 0.46f, 0.72f), 5.0f, 0.8f);
		// Glazed cross-galleria vaults running along X and Z axes
		add_qbox(0.0f, 0.84f, 0.35f, 0.50f, 0.0f, 0.22f, glass, 6.0f, 0.2f);
		add_qbox(0.0f, 0.22f, 0.35f, 0.50f, 0.0f, 0.84f, glass, 6.0f, 0.2f);
		add_qbox(0.0f, 0.28f, 0.50f, 0.62f, 0.0f, 0.28f, ShadeCol(glass, 1.1f), 6.0f, 0.2f);
		// Corner anchor pavilions
		add_qbox(0.46f, 0.84f, 0.35f, 0.46f, 0.46f, 0.84f, Color(0.58f, 0.60f, 0.64f), 5.0f, 0.8f);
		add_qbox(0.06f, 0.38f, 0.04f, 0.26f, 0.84f, 0.93f, Color(1.0f, 0.88f, 0.46f), 6.0f, 0.9f); // Lit grand entrance portals
		add_qbox(0.84f, 0.93f, 0.04f, 0.26f, 0.06f, 0.38f, Color(1.0f, 0.88f, 0.46f), 6.0f, 0.9f);
	} else {
		// Design 2: Open-Air Lifestyle Courtyard Mall with Fountain Plaza & 2-Story Boutiques
		add_qbox(0.0f, 0.88f, 0.0f, 0.04f, 0.0f, 0.88f, Color(0.76f, 0.73f, 0.66f), 7.0f, 0.0f);
		// Inner plaza water pool centered across the 2x2 quad
		add_qbox(0.0f, 0.26f, 0.04f, 0.07f, 0.0f, 0.26f, Color(0.24f, 0.64f, 0.88f), 6.0f, 0.2f);
		// L-shaped outer boutique wing per quadrant
		add_qbox(0.38f, 0.88f, 0.04f, 0.36f, 0.24f, 0.88f, mall_wall, 0.0f, 0.45f);
		add_qbox(0.24f, 0.88f, 0.04f, 0.36f, 0.38f, 0.88f, mall_wall, 0.0f, 0.45f);
		b.add_pitched_roof(qpt(0.63f, 0.36f, 0.63f), 0.54f, 0.54f, 0.14f, (sub_x == sub_y), Color(0.62f, 0.30f, 0.22f), 2.0f, 0.15f);
		add_qbox(0.32f, 0.40f, 0.18f, 0.23f, 0.40f, 0.80f, kAwnings[(sub_x + sub_y) & 3], 2.0f, 0.75f);
		add_qbox(0.40f, 0.80f, 0.18f, 0.23f, 0.32f, 0.40f, kAwnings[(sub_x + sub_y + 2) & 3], 2.0f, 0.75f);
		b.add_foliage_cluster(qpt(0.30f, 0.15f, 0.30f), 0.09f, 0.08f, 0.09f, 6, Color(0.20f, 0.50f, 0.18f), 3.0f);
	}
}

template <typename NeighborFn>
inline void AddHouseArchitecture(MeshData &b, MeshData &terrain, const Godot3DTileData &td, Godot3DClimate climate,
	const Vector3 &tile_center, int tx, int ty, float x0, float z0, const NeighborFn &get_neighbor)
{
	(void)terrain;

	// Construction stages: concrete pad + timber/steel scaffolding frame
	if (td.construction_stage < 3) {
		float h = 0.24f + 0.18f * static_cast<float>(td.construction_stage);
		b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.68f, 0.06f, 0.68f), Color(0.55f, 0.55f, 0.54f), 5.0f, 0.1f);
		if (td.construction_stage >= 1) {
			Color core_col(0.66f, 0.58f, 0.46f);
			b.add_box(tile_center + Vector3(0, h * 0.5f, 0), Vector3(0.46f, h, 0.46f), core_col, 0.0f, 0.4f);
			Color scaf(0.76f, 0.62f, 0.28f);
			for (int cx = -1; cx <= 1; cx += 2) {
				for (int cz = -1; cz <= 1; cz += 2) {
					b.add_box(tile_center + Vector3(cx * 0.28f, (h + 0.16f) * 0.5f, cz * 0.28f), Vector3(0.03f, h + 0.16f, 0.03f), scaf, 5.0f, 0.8f);
				}
			}
			b.add_beam(tile_center + Vector3(-0.28f, h + 0.14f, -0.28f), tile_center + Vector3(0.28f, h + 0.14f, -0.28f), 0.025f, 0.025f, scaf, 5.0f, 0.8f);
			b.add_beam(tile_center + Vector3(-0.28f, h + 0.14f,  0.28f), tile_center + Vector3(0.28f, h + 0.14f,  0.28f), 0.025f, 0.025f, scaf, 5.0f, 0.8f);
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

	// Orient 1x1 buildings toward an adjacent road neighbor so facades/marquees/docks face the street
	int rot = static_cast<int>((m_rnd >> 5) & 3U);
	{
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

	auto rpos = [&](float lx, float ly, float lz) -> Vector3 {
		switch (rot & 3) {
			case 1:  return tile_center + Vector3(-lz, ly,  lx); // +Z -> -X
			case 2:  return tile_center + Vector3(-lx, ly, -lz); // +Z -> -Z
			case 3:  return tile_center + Vector3( lz, ly, -lx); // +Z -> +X
			default: return tile_center + Vector3( lx, ly,  lz); // +Z -> +Z
		}
	};
	auto rbox = [&](float lx, float ly, float lz, float sx, float sy, float sz,
		const Color &col, float mat = 0.0f, float det = 0.0f)
	{
		float wx = (rot & 1) ? sz : sx;
		float wz = (rot & 1) ? sx : sz;
		b.add_box(rpos(lx, ly, lz), Vector3(wx, sy, wz), col, mat, det);
	};
	auto rroof = [&](float lx, float ly, float lz, float w, float d, float rh, bool ridge_along_x,
		const Color &col, float mat = 2.0f, float det = 0.52f, const Color *gc = nullptr, float gmat = 0.0f, float gdet = 0.45f)
	{
		bool r_x = (rot & 1) ? !ridge_along_x : ridge_along_x;
		float ww = (rot & 1) ? d : w;
		float wd = (rot & 1) ? w : d;
		b.add_pitched_roof(rpos(lx, ly, lz), ww, wd, rh, r_x, col, mat, det, gc, gmat, gdet);
	};
	auto rbeam = [&](const Vector3 &p0, const Vector3 &p1, float w, float t, const Color &col, float mat = 5.0f, float det = 0.8f) {
		b.add_beam(rpos(p0.x, p0.y, p0.z), rpos(p1.x, p1.y, p1.z), w, t, col, mat, det);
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
	const Color silver(0.84f, 0.86f, 0.90f);
	const Color slate(0.27f, 0.30f, 0.36f);
	const Color terra(0.60f, 0.28f, 0.20f);
	const Color roof_brown(0.40f, 0.28f, 0.20f);
	const Color copper(0.28f, 0.50f, 0.44f);
	const Color gold(0.95f, 0.78f, 0.26f);
	const Color timber(0.36f, 0.22f, 0.13f);
	const Color glass_blue(0.26f, 0.46f, 0.62f);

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

	Color wall_pal = (era == 0) ? kHeritageWalls[(m_rnd >> 2) % 5] : kModernWalls[(m_rnd >> 2) % 5];
	bool is_brick_pal = (era == 0) && (((m_rnd >> 2) % 5) == 0 || ((m_rnd >> 2) % 5) == 4);
	Color roof_pal = ((m_rnd >> 8) & 1) ? terra : slate;
	float roof_det = (roof_pal == terra) ? 0.15f : 0.52f;
	float wall_det = is_brick_pal ? 0.15f : 0.46f;

	switch (kind) {
		case Godot3DHouseKind::Stadium:
			AddStadium2x2Quadrant(b, td, tile_center, tx, ty);
			return;

		case Godot3DHouseKind::ShoppingMall:
			AddShoppingMall2x2Quadrant(b, td, tile_center, tx, ty);
			return;

		case Godot3DHouseKind::Church: {
			if (td.extra_id == 0x53) {
				// Tropic Mission Adobe Church (bell-gable facade + courtyard)
				Color wall(0.91f, 0.87f, 0.79f);
				rbox(0, 0.04f, 0, 0.76f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
				rbox(0, 0.26f, -0.04f, 0.50f, 0.36f, 0.56f, wall, 0.0f, 0.45f);
				rroof(0, 0.44f, -0.04f, 0.54f, 0.60f, 0.16f, false, terra, 2.0f, 0.15f, &wall, 0.0f, 0.45f);
				rbox(0, 0.38f, 0.24f, 0.30f, 0.68f, 0.14f, wall, 0.0f, 0.45f);
				rbox(0, 0.56f, 0.25f, 0.12f, 0.10f, 0.16f, Color(0.20f, 0.16f, 0.12f), 5.0f, 0.8f);
				rbox(0, 0.82f, 0.24f, 0.03f, 0.16f, 0.03f, gold, 5.0f, 0.8f);
				rbox(0, 0.85f, 0.24f, 0.10f, 0.03f, 0.03f, gold, 5.0f, 0.8f);
				return;
			}
			Color stone = (climate == Godot3DClimate::Arctic) ? Color(0.68f, 0.54f, 0.38f)
				: (design == 2 ? brick_red : Color(0.76f, 0.72f, 0.63f));
			float s_mat = (design == 2 || climate == Godot3DClimate::Arctic) ? 0.0f : 7.0f;
			float s_det = (design == 2) ? 0.15f : (climate == Godot3DClimate::Arctic ? 0.45f : 0.0f);
			Color spire_col = (climate == Godot3DClimate::Arctic || design == 3) ? copper : slate;

			rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.76f, plinth, 7.0f, 0.0f);
			if (design == 0) {
				// Design 0: Gothic Cruciform Church with Single Steeple & Cross
				rbox(0, 0.25f, -0.04f, 0.36f, 0.34f, 0.54f, stone, s_mat, s_det);
				rbox(0, 0.24f, -0.06f, 0.58f, 0.32f, 0.22f, stone, s_mat, s_det);
				rroof(0, 0.42f, -0.04f, 0.40f, 0.58f, 0.22f, false, slate, 2.0f, 0.50f, &stone, s_mat, s_det);
				Vector3 tw = rpos(0, 0, 0.22f);
				b.add_box(tw + Vector3(0, 0.43f, 0), Vector3(0.24f, 0.70f, 0.24f), stone, s_mat, s_det);
				rbox(0, 0.46f, 0.345f, 0.12f, 0.12f, 0.02f, Color(0.28f, 0.48f, 0.84f), 6.0f, 0.8f);
				b.add_prism_cone(tw + Vector3(0, 0.78f, 0), 0.16f, 0.008f, 0.44f, 4, spire_col, 2.0f, 0.52f, kPi * 0.25f);
				b.add_box(tw + Vector3(0, 1.27f, 0), Vector3(0.025f, 0.13f, 0.025f), gold, 5.0f, 0.8f);
				b.add_box(tw + Vector3(0, 1.29f, 0), Vector3(0.09f, 0.025f, 0.025f), gold, 5.0f, 0.8f);
			} else if (design == 1) {
				// Design 1: Twin-Spire Abbey / Cathedral with Rose Window
				rbox(0, 0.28f, -0.04f, 0.52f, 0.40f, 0.56f, stone, s_mat, s_det);
				rroof(0, 0.48f, -0.04f, 0.56f, 0.60f, 0.20f, false, slate, 2.0f, 0.50f, &stone, s_mat, s_det);
				rbox(0, 0.36f, 0.25f, 0.14f, 0.14f, 0.02f, Color(0.32f, 0.52f, 0.90f), 6.0f, 0.8f);
				for (float sx : {-0.17f, 0.17f}) {
					Vector3 tw = rpos(sx, 0, 0.20f);
					b.add_box(tw + Vector3(0, 0.42f, 0), Vector3(0.17f, 0.68f, 0.17f), stone, s_mat, s_det);
					b.add_prism_cone(tw + Vector3(0, 0.76f, 0), 0.12f, 0.006f, 0.38f, 4, slate, 2.0f, 0.52f, kPi * 0.25f);
					b.add_box(tw + Vector3(0, 1.18f, 0), Vector3(0.02f, 0.09f, 0.02f), gold, 5.0f, 0.8f);
				}
			} else if (design == 2) {
				// Design 2: Georgian Brick Parish Church with White Wooden Lantern Cupola & Tall White Spire
				rbox(0, 0.26f, -0.04f, 0.48f, 0.36f, 0.58f, stone, s_mat, s_det);
				rroof(0, 0.44f, -0.04f, 0.52f, 0.62f, 0.18f, false, slate, 2.0f, 0.50f, &stone, s_mat, s_det);
				rbox(0, 0.20f, 0.30f, 0.24f, 0.24f, 0.12f, cream, 0.0f, 0.45f);
				Vector3 tw = rpos(0, 0, 0.18f);
				b.add_box(tw + Vector3(0, 0.56f, 0), Vector3(0.20f, 0.24f, 0.20f), cream, 0.0f, 0.45f);
				b.add_prism_cone(tw + Vector3(0, 0.68f, 0), 0.12f, 0.08f, 0.16f, 8, cream, 0.0f, 0.45f);
				b.add_prism_cone(tw + Vector3(0, 0.84f, 0), 0.09f, 0.006f, 0.36f, 8, gold, 5.0f, 0.8f);
			} else {
				// Design 3: Romanesque Copper-Domed Church + Slender Bell Campanile
				rbox(0, 0.28f, 0.0f, 0.52f, 0.40f, 0.52f, limestone, 7.0f, 0.0f);
				b.add_prism_cone(rpos(0, 0.48f, 0.0f), 0.24f, 0.08f, 0.24f, 10, copper, 2.0f, 0.52f);
				b.add_prism_cone(rpos(0, 0.72f, 0.0f), 0.06f, 0.01f, 0.12f, 8, gold, 5.0f, 0.8f);
				Vector3 camp = rpos(0.27f, 0.0f, 0.22f);
				b.add_box(camp + Vector3(0, 0.48f, 0), Vector3(0.15f, 0.80f, 0.15f), limestone, 7.0f, 0.0f);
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
			Color neon(1.00f, 0.88f, 0.42f);
			Color marquee_glow(1.00f, 0.94f, 0.74f);

			rbox(0, 0.04f, 0, 0.84f, 0.08f, 0.84f, plinth, 7.0f, 0.0f);
			if (design == 0) {
				// Design 0: Tall Vertical Glowing Blade-Fin Cinema
				rbox(0, 0.36f, -0.05f, 0.74f, 0.56f, 0.66f, facade, modern_mux ? 5.0f : 0.0f, modern_mux ? 0.25f : wall_det);
				rbox(0, 0.67f, 0.24f, 0.68f, 0.12f, 0.12f, accent, modern_mux ? 6.0f : 0.0f, 0.45f);
				rbox(0, 0.27f, 0.36f, 0.62f, 0.09f, 0.22f, accent, 5.0f, 0.8f);
				rbox(0, 0.27f, 0.472f, 0.56f, 0.06f, 0.015f, marquee_glow, 6.0f, 0.9f);
				rbox(0, 0.58f, 0.39f, 0.08f, 0.50f, 0.14f, accent, 5.0f, 0.8f);
				rbox(-0.044f, 0.58f, 0.39f, 0.012f, 0.42f, 0.10f, neon, 6.0f, 0.9f);
				rbox( 0.044f, 0.58f, 0.39f, 0.012f, 0.42f, 0.10f, neon, 6.0f, 0.9f);
				rbox(0, 0.14f, 0.33f, 0.14f, 0.16f, 0.10f, Color(0.82f, 0.24f, 0.20f), 6.0f, 0.6f);
			} else if (design == 1) {
				// Design 1: Curved Rotunda Drum Lobby Cinema with Wrap Marquee
				rbox(0, 0.34f, -0.08f, 0.72f, 0.52f, 0.52f, facade, modern_mux ? 5.0f : 0.0f, 0.45f);
				b.add_prism_cone(rpos(0, 0.08f, 0.20f), 0.26f, 0.26f, 0.56f, 10, facade, 0.0f, 0.45f);
				b.add_prism_cone(rpos(0, 0.23f, 0.20f), 0.33f, 0.33f, 0.09f, 10, accent, 5.0f, 0.8f);
				b.add_prism_cone(rpos(0, 0.245f, 0.21f), 0.335f, 0.335f, 0.05f, 10, marquee_glow, 6.0f, 0.9f);
				b.add_prism_cone(rpos(0, 0.64f, 0.20f), 0.22f, 0.14f, 0.16f, 10, accent, 6.0f, 0.7f);
			} else if (design == 2) {
				// Design 2: Twin Art-Deco Pylon Movie Palace / Dual-Screen Multiplex
				rbox(0, 0.36f, -0.04f, 0.74f, 0.56f, 0.64f, facade, 0.0f, 0.45f);
				for (float sx : {-0.26f, 0.26f}) {
					rbox(sx, 0.48f, 0.27f, 0.14f, 0.80f, 0.14f, accent, 5.0f, 0.8f);
					rbox(sx, 0.62f, 0.345f, 0.07f, 0.44f, 0.015f, neon, 6.0f, 0.9f);
				}
				rbox(0, 0.25f, 0.34f, 0.68f, 0.09f, 0.18f, accent, 5.0f, 0.8f);
				rbox(0, 0.25f, 0.435f, 0.60f, 0.06f, 0.015f, marquee_glow, 6.0f, 0.9f);
			} else {
				// Design 3: Brick Bijou Theatre (Era 0-1) or Giant Neon Billboard Glass Multiplex (Era 2-3)
				if (!modern_mux) {
					rbox(0, 0.32f, -0.02f, 0.66f, 0.48f, 0.66f, brick_red, 0.0f, 0.15f);
					rroof(0, 0.56f, -0.02f, 0.70f, 0.70f, 0.18f, false, slate, 2.0f, 0.52f, &brick_red, 0.0f, 0.15f);
					rbox(0, 0.24f, 0.35f, 0.52f, 0.08f, 0.16f, accent, 5.0f, 0.8f);
					rbox(0, 0.24f, 0.435f, 0.46f, 0.055f, 0.015f, marquee_glow, 6.0f, 0.9f);
				} else {
					rbox(0, 0.38f, -0.06f, 0.76f, 0.60f, 0.60f, facade, 5.0f, 0.2f);
					rbox(0, 0.32f, 0.26f, 0.68f, 0.46f, 0.08f, glass_blue, 6.0f, 0.2f);
					rbox(0, 0.54f, 0.31f, 0.64f, 0.20f, 0.04f, accent, 5.0f, 0.8f);
					rbox(0, 0.54f, 0.335f, 0.58f, 0.14f, 0.015f, marquee_glow, 6.0f, 0.9f);
					rbox(0, 0.22f, 0.34f, 0.56f, 0.07f, 0.14f, Color(0.92f, 0.24f, 0.30f), 6.0f, 0.8f);
				}
			}
			return;
		}

		case Godot3DHouseKind::Theatre: {
			Color velvet(0.70f, 0.14f, 0.16f);
			rbox(0, 0.04f, 0, 0.84f, 0.08f, 0.84f, plinth, 7.0f, 0.0f);
			if (design == 0) {
				// Design 0: Beaux-Arts Copper-Dome Portico Theatre + Fly-Tower
				rbox(0, 0.34f, 0.02f, 0.76f, 0.52f, 0.64f, cream, 7.0f, 0.0f);
				for (float cx : {-0.26f, -0.10f, 0.10f, 0.26f}) {
					b.add_prism_cone(rpos(cx, 0.08f, 0.36f), 0.032f, 0.026f, 0.34f, 8, Color(0.92f, 0.90f, 0.86f), 7.0f, 0.0f);
				}
				rbox(0, 0.44f, 0.36f, 0.66f, 0.06f, 0.14f, cream, 7.0f, 0.0f);
				rbox(0, 0.21f, 0.40f, 0.28f, 0.04f, 0.14f, velvet, 2.0f, 0.3f);
				b.add_box(rpos(-0.18f, 0.26f, 0.41f), Vector3(0.045f, 0.045f, 0.045f), Color(1.0f, 0.90f, 0.55f), 6.0f, 0.9f);
				b.add_box(rpos( 0.18f, 0.26f, 0.41f), Vector3(0.045f, 0.045f, 0.045f), Color(1.0f, 0.90f, 0.55f), 6.0f, 0.9f);
				b.add_prism_cone(rpos(0, 0.60f, 0.04f), 0.26f, 0.10f, 0.20f, 8, copper, 2.0f, 0.52f);
				rbox(0, 0.56f, -0.20f, 0.56f, 0.66f, 0.26f, ShadeCol(cream, 0.92f), 0.0f, 0.45f);
				rroof(0, 0.89f, -0.20f, 0.60f, 0.30f, 0.12f, true, copper, 2.0f, 0.52f);
			} else if (design == 1) {
				// Design 1: Victorian Red-Brick & Limestone Opera House
				rbox(0, 0.36f, 0.0f, 0.76f, 0.56f, 0.68f, brick_red, 0.0f, 0.15f);
				rbox(0, 0.22f, 0.35f, 0.56f, 0.28f, 0.10f, limestone, 7.0f, 0.0f);
				rbox(0, 0.18f, 0.41f, 0.30f, 0.04f, 0.12f, velvet, 2.0f, 0.4f);
				rroof(0, 0.64f, 0.0f, 0.80f, 0.72f, 0.20f, false, slate, 2.0f, 0.52f, &brick_red, 0.0f, 0.15f);
				rbox(0, 0.62f, -0.22f, 0.52f, 0.66f, 0.22f, brick_dark, 0.0f, 0.15f);
			} else if (design == 2) {
				// Design 2: Neo-Classical Temple-Front Playhouse w/ Twin Copper Cupolas
				rbox(0, 0.34f, 0.0f, 0.76f, 0.52f, 0.70f, limestone, 7.0f, 0.0f);
				rroof(0, 0.60f, 0.10f, 0.72f, 0.48f, 0.16f, false, terra, 2.0f, 0.15f, &limestone, 7.0f, 0.0f);
				rbox(0, 0.22f, 0.38f, 0.34f, 0.04f, 0.14f, velvet, 2.0f, 0.3f);
				b.add_prism_cone(rpos(-0.24f, 0.60f, 0.20f), 0.10f, 0.02f, 0.16f, 8, copper, 2.0f, 0.52f);
				b.add_prism_cone(rpos( 0.24f, 0.60f, 0.20f), 0.10f, 0.02f, 0.16f, 8, copper, 2.0f, 0.52f);
			} else {
				// Design 3: Round Rotunda Playhouse (Era 0-1) / White Sculpted Performing Arts Hall (Era 2-3)
				Color hall = (era >= 2) ? Color(0.92f, 0.93f, 0.95f) : sandstone;
				b.add_prism_cone(rpos(0, 0.08f, 0.0f), 0.36f, 0.34f, 0.50f, 12, hall, (era >= 2) ? 5.0f : 7.0f, 0.2f);
				b.add_prism_cone(rpos(0, 0.58f, 0.0f), 0.36f, 0.06f, 0.22f, 12, (era >= 2) ? copper : roof_brown, 2.0f, 0.52f);
				rbox(0, 0.22f, 0.36f, 0.32f, 0.12f, 0.14f, velvet, 2.0f, 0.4f);
				rbox(0, 0.26f, 0.43f, 0.26f, 0.05f, 0.015f, Color(1.0f, 0.92f, 0.65f), 6.0f, 0.9f);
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
			b.add_box(tile_center + Vector3(0, 0.16f, zc), Vector3(bw + 0.03f, 0.18f, outer_len), Color(0.42f, 0.44f, 0.48f), 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.25f + (roof_y - 0.25f) * 0.5f, zc), Vector3(bw - 0.04f, roof_y - 0.25f, outer_len), wall, wall_m, wall_d);

			// Continuous guestroom balconies along side facades
			int floors = (roof_y > 1.0f) ? 3 : 2;
			for (int f = 0; f < floors; f++) {
				float fy = 0.38f + static_cast<float>(f) * 0.22f;
				if (fy > roof_y - 0.06f) break;
				b.add_box(tile_center + Vector3(-bw * 0.5f + 0.01f, fy, zc), Vector3(0.06f, 0.035f, outer_len * 0.90f), limestone, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( bw * 0.5f - 0.01f, fy, zc), Vector3(0.06f, 0.035f, outer_len * 0.90f), limestone, 5.0f, 0.1f);
			}

			if (sub_y == 0) {
				b.add_box(tile_center + Vector3(0, 0.19f, -0.36f), Vector3(0.38f, 0.045f, 0.22f), Color(0.72f, 0.18f, 0.18f), 2.0f, 0.5f);
				b.add_box(tile_center + Vector3(0, 0.14f, -0.34f), Vector3(0.28f, 0.12f, 0.06f), Color(1.0f, 0.88f, 0.52f), 6.0f, 0.9f);
				if (is_modern) {
					b.add_box(tile_center + Vector3(0, roof_y + 0.08f, zc), Vector3(0.46f, 0.16f, outer_len * 0.66f), steel, 5.0f, 0.8f);
					b.add_box(tile_center + Vector3(0, roof_y + 0.20f, -0.08f), Vector3(0.42f, 0.08f, 0.05f), Color(1.0f, 0.86f, 0.32f), 6.0f, 0.9f);
				} else {
					b.add_pitched_roof(tile_center + Vector3(0, roof_y, zc), bw, outer_len, 0.20f, false, r_c, 2.0f, 0.52f, &wall, 0.0f, wall_d);
				}
			} else {
				if (design == 1 || design == 3) {
					// Turquoise resort pool deck alongside south wing
					b.add_box(tile_center + Vector3(0, 0.09f, 0.34f), Vector3(0.56f, 0.03f, 0.22f), Color(0.22f, 0.62f, 0.86f), 6.0f, 0.2f);
				}
				if (is_modern) {
					b.add_box(tile_center + Vector3(0, roof_y + 0.06f, zc), Vector3(0.42f, 0.12f, outer_len * 0.60f), concrete, 5.0f, 0.1f);
				} else {
					b.add_pitched_roof(tile_center + Vector3(0, roof_y, zc), bw, outer_len, 0.20f, false, r_c, 2.0f, 0.52f, &wall, 0.0f, wall_d);
				}
			}
			return;
		}

		case Godot3DHouseKind::OfficeTall: {
			float bw = 0.68f, bd = 0.68f;
			b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(bw + 0.06f, 0.08f, bd + 0.06f), plinth, 7.0f, 0.0f);

			if (era <= 1) {
				// Era 0 (<1955 Art Deco) & Era 1 (1955-1974 Precast Concrete/Travertine) — NO modern curtain-wall glass!
				Color w = (era == 0) ? ((design & 1) ? limestone : sandstone) : ((design & 1) ? Color(0.74f, 0.72f, 0.68f) : Color(0.60f, 0.62f, 0.64f));
				float m = (era == 1 && (design & 2)) ? 5.0f : 0.0f;
				float d = (era == 0) ? 0.45f : 0.20f;
				float bh = 1.05f + static_cast<float>(era) * 0.18f + (design & 1) * 0.14f;
				rbox(0, 0.18f, 0, bw + 0.02f, 0.20f, bd + 0.02f, Color(0.52f, 0.50f, 0.46f), 7.0f, 0.0f);

				if (design == 1) {
					// Twin limestone/concrete stepped shafts bridged at mid-height
					rbox(-0.18f, 0.28f + bh * 0.45f, 0, 0.28f, bh * 0.90f, 0.56f, w, m, d);
					rbox( 0.18f, 0.28f + bh * 0.45f, 0, 0.28f, bh * 0.90f, 0.56f, w, m, d);
					rbox(0, 0.28f + bh * 0.50f, 0, 0.12f, 0.26f, 0.34f, steel, 5.0f, 0.8f);
				} else if (design == 4) {
					// Cylindrical Art-Deco Rotunda / Mid-Century Drum Tower
					b.add_prism_cone(tile_center + Vector3(0, 0.28f, 0), 0.31f, 0.29f, bh * 0.78f, 12, w, m, d);
					b.add_prism_cone(tile_center + Vector3(0, 0.28f + bh * 0.78f, 0), 0.23f, 0.18f, bh * 0.24f, 12, limestone, 7.0f, 0.0f);
				} else if (design == 3) {
					// Cruciform Cross-Plan Tower
					rbox(0, 0.28f + bh * 0.5f, 0, 0.64f, bh, 0.32f, w, m, d);
					rbox(0, 0.28f + bh * 0.5f, 0, 0.32f, bh, 0.64f, w, m, d);
					rbox(0, 0.28f + bh + 0.08f, 0, 0.24f, 0.16f, 0.24f, limestone, 7.0f, 0.0f);
				} else {
					// Setback Step-Tower + Vertical Pilasters / Pyramidal Crown / Flagpole
					rbox(0, 0.28f + bh * 0.38f, 0, bw * 0.90f, bh * 0.76f, bd * 0.90f, w, m, d);
					float y2 = 0.28f + bh * 0.76f;
					rbox(0, y2 + bh * 0.15f, 0, bw * 0.64f, bh * 0.30f, bd * 0.64f, ShadeCol(w, 1.04f), m, d);
					float y3 = y2 + bh * 0.30f;
					if (design == 2) {
						b.add_prism_cone(tile_center + Vector3(0, y3, 0), 0.24f, 0.02f, 0.26f, 4, limestone, 7.0f, 0.0f, kPi * 0.25f);
					} else {
						rbox(0, y3 + 0.08f, 0, bw * 0.38f, 0.16f, bd * 0.38f, limestone, 7.0f, 0.0f);
						b.add_prism_cone(tile_center + Vector3(0, y3 + 0.16f, 0), 0.020f, 0.004f, 0.26f, 6, (era == 0) ? gold : steel, 5.0f, 0.8f);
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

			if (design == 0 || design == 7) {
				// 0: Classic Setback Glass Skyscraper | 7: Cathedral Spire Skyscraper w/ Lit Crown
				rbox(0, 0.30f + bh * 0.34f, 0, bw * 0.92f, bh * 0.68f, bd * 0.92f, gcol, 1.0f, 0.2f);
				float y2 = 0.30f + bh * 0.68f;
				rbox(0, y2 + 0.025f, 0, bw * 0.96f, 0.05f, bd * 0.96f, silver, 5.0f, 0.8f);
				rbox(0, y2 + 0.05f + bh * 0.15f, 0, bw * 0.70f, bh * 0.30f, bd * 0.70f, ShadeCol(gcol, 1.08f), 1.0f, 0.2f);
				float y3 = y2 + 0.05f + bh * 0.30f;
				rbox(0, y3 + 0.07f, 0, bw * 0.38f, 0.14f, bd * 0.38f, (design == 7) ? Color(0.96f, 0.92f, 0.70f) : silver, (design == 7) ? 6.0f : 5.0f, 0.9f);
				b.add_prism_cone(tile_center + Vector3(0, y3 + 0.14f, 0), 0.02f, 0.004f, design == 7 ? 0.38f : 0.26f, 6, silver, 5.0f, 0.8f);
			} else if (design == 1) {
				// 1: Twin Glass Towers Joined by Mid-Air Skybridge
				rbox(-0.18f, 0.30f + bh * 0.48f, 0, 0.28f, bh * 0.96f, 0.56f, gcol, 1.0f, 0.2f);
				rbox( 0.18f, 0.30f + bh * 0.42f, 0, 0.28f, bh * 0.84f, 0.56f, ShadeCol(gcol, 1.05f), 1.0f, 0.2f);
				rbox(0, 0.30f + bh * 0.54f, 0, 0.12f, 0.24f, 0.30f, glass_blue, 6.0f, 0.2f);
			} else if (design == 2) {
				// 2: Slanted Asymmetric Sculpted Crown Skyscraper
				rbox(-0.08f, 0.30f + bh * 0.44f, 0, 0.44f, bh * 0.88f, 0.58f, gcol, 1.0f, 0.15f);
				rbox( 0.14f, 0.30f + bh * 0.54f, 0, 0.28f, bh * 1.08f, 0.54f, ShadeCol(gcol, 1.12f), 1.0f, 0.15f);
				b.add_prism_cone(rpos(0.14f, 0.30f + bh * 1.08f, 0), 0.018f, 0.004f, 0.32f, 6, silver, 5.0f, 0.8f);
			} else if (design == 3) {
				// 3: Cruciform Fin-Core Glass Skyscraper
				rbox(0, 0.30f + bh * 0.48f, 0, 0.64f, bh * 0.96f, 0.32f, gcol, 1.0f, 0.2f);
				rbox(0, 0.30f + bh * 0.48f, 0, 0.32f, bh * 0.96f, 0.64f, ShadeCol(gcol, 1.05f), 1.0f, 0.2f);
				rbox(0, 0.30f + bh * 0.96f + 0.07f, 0, 0.26f, 0.14f, 0.26f, silver, 5.0f, 0.8f);
			} else if (design == 4) {
				// 4: Cylindrical Glass Drum Skyscraper w/ Helipad Crown
				b.add_prism_cone(tile_center + Vector3(0, 0.30f, 0), 0.31f, 0.29f, bh * 0.92f, 12, gcol, 1.0f, 0.2f);
				b.add_prism_cone(tile_center + Vector3(0, 0.30f + bh * 0.92f, 0), 0.26f, 0.26f, 0.05f, 12, silver, 5.0f, 0.8f);
			} else if (design == 5) {
				// 5: Landmark Exterior Panoramic Glass Elevator Skyscraper
				rbox(0, 0.30f + bh * 0.48f, -0.02f, 0.64f, bh * 0.96f, 0.54f, gcol, 1.0f, 0.25f);
				rbox(0, 0.30f + bh * 0.48f,  0.29f, 0.14f, bh * 0.92f, 0.08f, silver, 5.0f, 0.8f);
				rbox(0, 0.30f + bh * 0.48f,  0.335f, 0.09f, 0.12f, 0.03f, Color(1.0f, 0.86f, 0.40f), 6.0f, 0.9f);
				rbox(0, 0.30f + bh * 0.96f + 0.06f, 0, 0.40f, 0.12f, 0.36f, steel, 5.0f, 0.8f);
			} else {
				// 6: Cantilevered Mid-Rise Sky-Garden Notch Tower
				rbox(0, 0.30f + bh * 0.26f, 0, 0.62f, bh * 0.52f, 0.62f, gcol, 1.0f, 0.2f);
				float ym = 0.30f + bh * 0.52f;
				rbox(-0.08f, ym + 0.12f, -0.08f, 0.42f, 0.24f, 0.42f, steel, 5.0f, 0.8f);
				b.add_foliage_cluster(rpos(0.18f, ym + 0.08f, 0.18f), 0.09f, 0.07f, 0.09f, 6, Color(0.20f, 0.52f, 0.18f), 3.0f);
				rbox(0, ym + 0.24f + bh * 0.22f, 0, 0.58f, bh * 0.44f, 0.58f, ShadeCol(gcol, 1.08f), 1.0f, 0.2f);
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
				b.add_box(tile_center + Vector3(xc, 0.26f + bh + 0.05f, 0), Vector3(0.76f, 0.10f, 0.42f), silver, 5.0f, 0.8f);
			} else if (design == 2) {
				// 2: Asymmetric West Tower + East Low Terraced Atrium Wing
				b.add_box(tile_center + Vector3(seam_x + (sub_x ? 0.42f : -0.42f), 0.04f, 0), Vector3(0.84f, 0.08f, 0.72f), plinth, 7.0f, 0.0f);
				if (sub_x == 0) {
					b.add_box(tile_center + Vector3(0.08f, 0.08f + bh * 0.55f, 0), Vector3(0.84f, bh * 1.10f, 0.64f), wall, mat, det);
					b.add_box(tile_center + Vector3(0.08f, 0.08f + bh * 1.10f + 0.05f, 0), Vector3(0.46f, 0.10f, 0.40f), steel, 5.0f, 0.8f);
				} else {
					b.add_box(tile_center + Vector3(-0.08f, 0.34f, 0), Vector3(0.84f, 0.52f, 0.64f), wall, mat, det);
					b.add_box(tile_center + Vector3(-0.08f, 0.64f, 0), Vector3(0.62f, 0.08f, 0.42f), glass_blue, 6.0f, 0.2f);
				}
			} else {
				// 0 & 3: Twin-Wing Corporate HQ Linked Seamlessly Across Center Skybridge
				b.add_box(tile_center + Vector3(seam_x + (sub_x ? 0.44f : -0.44f), 0.04f, 0), Vector3(0.88f, 0.08f, 0.74f), plinth, 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(seam_x + (sub_x ? 0.42f : -0.42f), 0.17f, 0), Vector3(0.84f, 0.18f, 0.68f), steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(sub_x ? -0.34f : 0.34f, design == 3 ? 0.52f : 0.68f, 0), Vector3(0.32f, 0.36f, 0.36f), glass_blue, 6.0f, 0.2f);
				b.add_box(tile_center + Vector3(sub_x ? 0.06f : -0.06f, 0.26f + bh * 0.5f, 0), Vector3(0.68f, bh, 0.62f), wall, mat, det);
				b.add_box(tile_center + Vector3(sub_x ? 0.06f : -0.06f, 0.26f + bh + 0.04f, 0), Vector3(0.50f, 0.08f, 0.44f), steel, 5.0f, 0.8f);
			}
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
			rbox(0, 0.16f, 0, 0.74f, 0.16f, 0.74f, Color(0.40f, 0.42f, 0.46f), 5.0f, 0.8f);
			rbox(0, 0.17f, 0.40f, 0.36f, 0.03f, 0.12f, steel, 5.0f, 0.8f);

			if (design == 1) {
				// 1: L-shaped Executive Office w/ Corner Plaza Tree
				rbox(-0.14f, 0.24f + bh * 0.5f, 0, 0.42f, bh, 0.68f, mcol, mmat, mdet);
				rbox( 0.12f, 0.24f + bh * 0.5f, -0.14f, 0.40f, bh, 0.40f, mcol, mmat, mdet);
				b.add_foliage_cluster(rpos(0.20f, 0.34f, 0.20f), 0.10f, 0.09f, 0.10f, 6, Color(0.20f, 0.50f, 0.18f), 3.0f);
			} else if (design == 2) {
				// 2: Stepped-Podium Mid-Rise w/ Recessed Top Floor
				rbox(0, 0.24f + bh * 0.35f, 0, 0.70f, bh * 0.70f, 0.70f, mcol, mmat, mdet);
				rbox(0, 0.24f + bh * 0.86f, 0, 0.50f, bh * 0.32f, 0.50f, ShadeCol(mcol, 1.06f), mmat, mdet);
			} else if (design == 3) {
				// 3: Twin-Wing Bridged Office Pavilion
				rbox(-0.20f, 0.24f + bh * 0.5f, 0, 0.28f, bh, 0.64f, mcol, mmat, mdet);
				rbox( 0.20f, 0.24f + bh * 0.5f, 0, 0.28f, bh, 0.64f, mcol, mmat, mdet);
				rbox(0, 0.24f + bh * 0.55f, 0, 0.14f, bh * 0.40f, 0.34f, glass_blue, 6.0f, 0.2f);
			} else if (design == 4) {
				// 4: Horizontal Sunshade-Louver Ribbon-Window Office
				rbox(0, 0.24f + bh * 0.5f, 0, 0.68f, bh, 0.66f, mcol, mmat, mdet);
				for (int lv = 1; lv <= 3; lv++) {
					rbox(0, 0.24f + static_cast<float>(lv) * (bh * 0.25f), 0, 0.73f, 0.03f, 0.71f, concrete, 5.0f, 0.1f);
				}
			} else if (design == 5) {
				// 5: Corner-Rotunda Office Block
				rbox(0, 0.24f + bh * 0.46f, -0.05f, 0.66f, bh * 0.92f, 0.56f, mcol, mmat, mdet);
				b.add_prism_cone(rpos(0, 0.24f, 0.20f), 0.22f, 0.20f, bh * 1.06f, 10, (era >= 2 ? glass_blue : limestone), (era >= 2 ? 6.0f : 7.0f), 0.2f);
			} else {
				// 0: Classic Symmetrical Commercial Office w/ HVAC Units
				rbox(0, 0.24f + bh * 0.5f, 0, 0.68f, bh, 0.66f, mcol, mmat, mdet);
				rbox(0, 0.24f + bh + 0.02f, 0, 0.72f, 0.04f, 0.70f, concrete, 5.0f, 0.1f);
				rbox(-0.12f, 0.28f + bh, -0.10f, 0.18f, 0.08f, 0.18f, concrete, 5.0f, 0.1f);
				rbox( 0.14f, 0.28f + bh,  0.12f, 0.14f, 0.07f, 0.14f, steel, 5.0f, 0.8f);
			}
			return;
		}

		case Godot3DHouseKind::ShopsAndOffices: {
			// 8 Distinct Commercial High-Street Designs
			Color awn = kAwnings[m_rnd & 3U];
			Color awn2 = kAwnings[(m_rnd + 1U) & 3U];
			Color wall = (era == 0) ? wall_pal : ((era == 1) ? sandstone : Color(0.76f, 0.78f, 0.80f));
			float wall_m = (era >= 3 && (design & 1)) ? 1.0f : 0.0f;
			float wall_d = (wall_m > 0.5f) ? 0.22f : ((wall == brick_red) ? 0.15f : 0.45f);
			float up_h = 0.44f + static_cast<float>(era) * 0.05f;

			rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.78f, plinth, 7.0f, 0.0f);
			rbox(0, 0.18f, 0, 0.70f, 0.20f, 0.70f, Color(0.30f, 0.32f, 0.36f), 5.0f, 0.8f);
			rbox(0, 0.17f, 0.36f, 0.56f, 0.13f, 0.03f, Color(0.96f, 0.90f, 0.64f), 6.0f, 0.75f);

			if (design == 1) {
				// 1: Corner Emporium w/ Wrap Awnings & Corner Clock Cupola
				rbox(0, 0.26f, 0.41f, 0.64f, 0.045f, 0.14f, awn, 2.0f, 0.6f);
				rbox(0.41f, 0.26f, 0, 0.14f, 0.045f, 0.64f, awn, 2.0f, 0.6f);
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.68f, up_h, 0.68f, wall, wall_m, wall_d);
				b.add_prism_cone(rpos(0.24f, 0.28f + up_h, 0.24f), 0.12f, 0.02f, 0.20f, 8, copper, 2.0f, 0.52f);
			} else if (design == 2) {
				// 2: Twin Boutique Shops Side-by-Side
				rbox(-0.17f, 0.26f, 0.41f, 0.30f, 0.045f, 0.14f, awn, 2.0f, 0.6f);
				rbox( 0.17f, 0.26f, 0.41f, 0.30f, 0.045f, 0.14f, awn2, 2.0f, 0.6f);
				rbox(-0.17f, 0.28f + up_h * 0.5f, 0, 0.32f, up_h, 0.66f, brick_red, 0.0f, 0.15f);
				rbox( 0.17f, 0.28f + (up_h + 0.12f) * 0.5f, 0, 0.32f, up_h + 0.12f, 0.66f, cream, 0.0f, 0.45f);
				rroof(-0.17f, 0.28f + up_h, 0, 0.34f, 0.68f, 0.15f, false, slate, 2.0f, 0.52f);
				rroof( 0.17f, 0.40f + up_h, 0, 0.34f, 0.68f, 0.15f, false, terra, 2.0f, 0.15f);
			} else if (design == 3) {
				// 3: Arcade Department Store w/ Front Columns
				for (float cx : {-0.26f, -0.09f, 0.09f, 0.26f}) {
					rbox(cx, 0.18f, 0.39f, 0.04f, 0.20f, 0.04f, limestone, 7.0f, 0.0f);
				}
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.70f, up_h, 0.70f, limestone, 7.0f, 0.0f);
				rbox(0, 0.28f + up_h + 0.03f, 0, 0.74f, 0.06f, 0.74f, ShadeCol(awn, 0.9f), 2.0f, 0.6f);
			} else if (design == 4) {
				// 4: Street-Side Café & Bakery w/ Sidewalk Umbrellas
				rbox(0, 0.26f, 0.41f, 0.64f, 0.045f, 0.14f, awn, 2.0f, 0.6f);
				rbox(0, 0.28f + up_h * 0.5f, -0.04f, 0.66f, up_h, 0.60f, wall, wall_m, wall_d);
				for (float ux : {-0.20f, 0.20f}) {
					b.add_prism_cone(rpos(ux, 0.16f, 0.41f), 0.10f, 0.01f, 0.07f, 6, awn2, 2.0f, 0.5f);
				}
				rroof(0, 0.28f + up_h, -0.04f, 0.70f, 0.64f, 0.16f, true, terra, 2.0f, 0.15f, &wall, 0.0f, wall_d);
			} else if (design == 5) {
				// 5: Classical Bank / Guildhall w/ Pediment
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.68f, up_h, 0.66f, limestone, 7.0f, 0.0f);
				rroof(0, 0.28f + up_h, 0, 0.72f, 0.70f, 0.18f, false, copper, 2.0f, 0.52f, &limestone, 7.0f, 0.0f);
				rbox(0, 0.27f, 0.37f, 0.34f, 0.04f, 0.12f, limestone, 7.0f, 0.0f);
			} else if (design == 6) {
				// 6: Stepped Merchant Gable (Era 0) / Cantilevered Shop (Era 1-3)
				rbox(0, 0.26f, 0.42f, 0.68f, 0.04f, 0.16f, steel, 5.0f, 0.8f);
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.66f, up_h, 0.66f, wall, wall_m, wall_d);
				rroof(0, 0.28f + up_h, 0, 0.70f, 0.70f, 0.22f, false, roof_pal, 2.0f, roof_det, &wall, 0.0f, wall_d);
			} else {
				// 0 & 7: Classic Street Shopfront w/ Fascia Sign & Upper Office Stories
				rbox(0, 0.26f, 0.41f, 0.64f, 0.045f, 0.14f, awn, 2.0f, 0.6f);
				rbox(0, 0.31f, 0.36f, 0.62f, 0.055f, 0.03f, ShadeCol(awn, 1.15f), 0.0f, 0.4f);
				rbox(0, 0.28f + up_h * 0.5f, 0, 0.68f, up_h, 0.68f, wall, wall_m, wall_d);
				if (era == 0 || design == 7) {
					rroof(0, 0.28f + up_h, 0, 0.72f, 0.72f, 0.18f, true, slate, 2.0f, 0.52f, &wall, 0.0f, wall_d);
				} else {
					rbox(0, 0.28f + up_h + 0.02f, 0, 0.72f, 0.04f, 0.72f, concrete, 5.0f, 0.1f);
				}
			}
			return;
		}

		case Godot3DHouseKind::Flats: {
			// 8 Distinct Apartment Block Designs
			float bh = 0.72f + ((m_rnd >> 4) & 1) * 0.16f;
			Color wall = (era == 0) ? ((design & 1) ? brick_red : cream) : kModernWalls[(m_rnd >> 2) % 5];
			float det = (wall == brick_red) ? 0.15f : 0.48f;
			rbox(0, 0.04f, 0, 0.76f, 0.08f, 0.76f, plinth, 7.0f, 0.0f);

			if (design == 1) {
				// 1: U-Shaped Courtyard Apartments Opening onto Front Garden
				rbox(0, 0.08f + bh * 0.5f, -0.18f, 0.70f, bh, 0.30f, wall, 0.0f, det);
				rbox(-0.24f, 0.08f + bh * 0.5f, 0.12f, 0.22f, bh, 0.38f, wall, 0.0f, det);
				rbox( 0.24f, 0.08f + bh * 0.5f, 0.12f, 0.22f, bh, 0.38f, wall, 0.0f, det);
				b.add_foliage_cluster(rpos(0, 0.16f, 0.18f), 0.10f, 0.08f, 0.10f, 6, Color(0.20f, 0.48f, 0.18f), 3.0f);
			} else if (design == 2) {
				// 2: H-Shaped Walk-Up w/ Central Stair Core
				rbox(-0.22f, 0.08f + bh * 0.5f, 0, 0.24f, bh, 0.66f, wall, 0.0f, det);
				rbox( 0.22f, 0.08f + bh * 0.5f, 0, 0.24f, bh, 0.66f, wall, 0.0f, det);
				rbox(0, 0.08f + bh * 0.52f, 0, 0.20f, bh * 1.04f, 0.24f, ShadeCol(wall, 0.92f), 0.0f, det);
			} else if (design == 4) {
				// 4: Stepped-Terrace Balcony Flats
				rbox(0, 0.08f + bh * 0.32f, 0, 0.68f, bh * 0.64f, 0.68f, wall, 0.0f, det);
				rbox(0, 0.08f + bh * 0.82f, -0.08f, 0.52f, bh * 0.36f, 0.50f, ShadeCol(wall, 1.05f), 0.0f, det);
			} else {
				// 0, 3, 5, 6, 7: Standard, Mansard, Brick Tenement, Point-Block or Colonnade Flats
				rbox(0, 0.08f + bh * 0.5f, 0, 0.66f, bh, 0.62f, wall, 0.0f, det);
				for (int f = 0; f < 3; f++) {
					float fy = 0.26f + static_cast<float>(f) * 0.22f;
					if (fy > bh + 0.02f) break;
					rbox(-0.16f, fy, 0.34f, 0.18f, 0.055f, 0.09f, concrete, 5.0f, 0.1f);
					rbox( 0.16f, fy, 0.34f, 0.18f, 0.055f, 0.09f, concrete, 5.0f, 0.1f);
				}
				if (era == 0 || design == 3) {
					rroof(0, 0.08f + bh, 0, 0.70f, 0.66f, 0.18f, true, terra, 2.0f, 0.15f, &wall, 0.0f, det);
					rbox(0.18f, 0.08f + bh + 0.14f, -0.14f, 0.08f, 0.20f, 0.08f, brick_red, 0.0f, 0.15f);
				} else {
					rbox(0, 0.08f + bh + 0.02f, 0, 0.70f, 0.04f, 0.66f, concrete, 5.0f, 0.1f);
					rbox(-0.14f, 0.08f + bh + 0.09f, -0.10f, 0.18f, 0.10f, 0.18f, concrete, 5.0f, 0.1f);
				}
			}
			return;
		}

		case Godot3DHouseKind::TownHouse: {
			// 10 Distinct Terraced Rowhouse Designs (no clones!)
			rbox(0, 0.04f, 0, 0.80f, 0.08f, 0.70f, plinth, 7.0f, 0.0f);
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
				if (design == 2 || (era >= 2 && design == 6)) {
					rbox(ux, 0.08f + uh + 0.02f, 0, uw + 0.02f, 0.04f, ud + 0.02f, limestone, 7.0f, 0.0f);
				} else {
					Color rc = ((u + design) & 1) ? terra : slate;
					rroof(ux, 0.08f + uh, 0, uw + 0.02f, ud + 0.04f, 0.17f, false, rc, 2.0f, (rc == terra ? 0.15f : 0.52f), &wc, 0.0f, wd);
				}
				if (design != 2 && (u == 0 || (design % 3) == 0)) {
					rbox(ux + 0.04f, 0.08f + uh + 0.14f, -0.14f, 0.065f, 0.16f, 0.065f, brick_red, 0.0f, 0.15f);
				}
				if (design == 3 || design == 8) {
					rbox(ux, 0.22f, ud * 0.5f + 0.03f, uw * 0.56f, 0.04f, 0.08f, limestone, 7.0f, 0.0f);
				}
			}
			return;
		}

		case Godot3DHouseKind::OldHouse: {
			// 10 Distinct Historic Cottages (always pre-1955 heritage styling!)
			Color w = (design == 1) ? cream : ((design == 2 || design == 5 || design == 8) ? stone_warm : kHeritageWalls[design % 5]);
			float wm = (design == 2 || design == 5 || design == 8) ? 7.0f : 0.0f;
			float wd = (w == brick_red) ? 0.15f : 0.45f;
			float r_mat = (design == 4) ? 2.0f : 2.0f;
			Color rc = (design == 4) ? Color(0.68f, 0.56f, 0.34f) : ((design & 1) ? slate : terra);
			float rd = (rc == terra) ? 0.15f : 0.52f;

			rbox(0, 0.04f, 0, 0.68f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
			if (design == 1) {
				// 1: Half-Timbered Tudor Cottage
				rbox(0, 0.28f, 0, 0.56f, 0.40f, 0.52f, cream, 0.0f, 0.45f);
				for (float tx_b : {-0.26f, 0.0f, 0.26f}) {
					rbox(tx_b, 0.28f, 0.262f, 0.04f, 0.40f, 0.02f, timber, 4.0f, 0.7f);
				}
				rbox(0, 0.30f, 0.262f, 0.56f, 0.04f, 0.02f, timber, 4.0f, 0.7f);
				rroof(0, 0.48f, 0, 0.64f, 0.60f, 0.26f, true, slate, 2.0f, 0.52f, &cream, 0.0f, 0.45f);
			} else if (design == 5) {
				// 5: L-Shaped Stone Rectory
				rbox(-0.10f, 0.29f, 0.0f, 0.40f, 0.42f, 0.58f, w, wm, wd);
				rbox( 0.14f, 0.27f, -0.10f, 0.34f, 0.38f, 0.38f, w, wm, wd);
				rroof(-0.10f, 0.50f, 0.0f, 0.44f, 0.62f, 0.22f, false, rc, r_mat, rd, &w, wm, wd);
				rroof( 0.14f, 0.46f, -0.10f, 0.38f, 0.42f, 0.18f, true, rc, r_mat, rd, &w, wm, wd);
			} else if (design == 3) {
				// 3: Twin Miners' Cottages w/ Central Chimney
				rbox(-0.15f, 0.26f, 0, 0.28f, 0.36f, 0.50f, brick_red, 0.0f, 0.15f);
				rbox( 0.15f, 0.26f, 0, 0.28f, 0.36f, 0.50f, brick_dark, 0.0f, 0.15f);
				rroof(0, 0.44f, 0, 0.64f, 0.56f, 0.20f, true, slate, 2.0f, 0.52f);
				rbox(0, 0.58f, 0, 0.09f, 0.22f, 0.09f, brick_red, 0.0f, 0.15f);
			} else {
				// 0,2,4,6,7,8,9: Steep Heritage Cottages w/ Distinct Roofs, Chimneys & Gardens
				float bh = (design == 7) ? 0.50f : 0.40f;
				float bw = (design == 7) ? 0.44f : 0.58f;
				rbox(0, 0.08f + bh * 0.5f, 0, bw, bh, 0.54f, w, wm, wd);
				rroof(0, 0.08f + bh, 0, bw + 0.08f, 0.62f, (design == 9) ? 0.28f : 0.23f, (design & 1) == 0, rc, r_mat, rd, &w, wm, wd);
				rbox(0.16f, 0.08f + bh + 0.14f, -0.12f, 0.08f, 0.20f, 0.08f, brick_red, 0.0f, 0.15f);
				if (design == 6 || design == 9) {
					rbox(0, 0.24f, 0.30f, 0.34f, 0.04f, 0.10f, timber, 4.0f, 0.7f);
				}
			}
			b.add_foliage_cluster(Vector3(x0 + 0.14f, BilinearHeight(td, 0.14f, 0.14f, true) + 0.08f, z0 + 0.14f), 0.10f, 0.09f, 0.10f, 6, Color(0.20f, 0.48f, 0.18f), 3.0f);
			return;
		}

		case Godot3DHouseKind::Warehouse: {
			// 4 Distinct Warehouse Designs
			rbox(0, 0.06f, 0.06f, 0.84f, 0.12f, 0.80f, concrete, 5.0f, 0.1f);
			if (design == 1) {
				// 1: Corrugated Steel Barrel-Vault Logistics Shed
				rbox(0, 0.28f, -0.04f, 0.78f, 0.32f, 0.64f, steel, 5.0f, 0.8f);
				b.add_cylinder_h(rpos(-0.39f, 0.44f, -0.04f), rpos(0.39f, 0.44f, -0.04f), 0.30f, 10, silver, 2.0f, 0.8f);
				rbox(0, 0.22f, 0.30f, 0.44f, 0.04f, 0.12f, Color(0.20f, 0.50f, 0.78f), 5.0f, 0.8f);
			} else if (design == 2) {
				// 2: Timber-Clad Rail/Freight House w/ Clerestory & Crates
				rbox(0, 0.28f, -0.04f, 0.78f, 0.32f, 0.62f, Color(0.56f, 0.40f, 0.24f), 4.0f, 0.7f);
				rroof(0, 0.44f, -0.04f, 0.84f, 0.68f, 0.18f, true, roof_brown, 2.0f, 0.52f);
				rbox(0, 0.20f, 0.29f, 0.28f, 0.20f, 0.03f, timber, 4.0f, 0.7f);
			} else if (design == 3 && era >= 2) {
				// 3 (Modern): Tilt-Up Concrete Distribution Center w/ Blue Dock Doors & Skylights
				rbox(0, 0.32f, -0.04f, 0.80f, 0.40f, 0.66f, concrete, 5.0f, 0.1f);
				for (float bx : {-0.22f, 0.0f, 0.22f}) {
					rbox(bx, 0.20f, 0.30f, 0.14f, 0.20f, 0.03f, Color(0.18f, 0.46f, 0.74f), 5.0f, 0.8f);
				}
				rbox(-0.18f, 0.54f, -0.04f, 0.24f, 0.06f, 0.42f, glass_blue, 6.0f, 0.2f);
				rbox( 0.18f, 0.54f, -0.04f, 0.24f, 0.06f, 0.42f, glass_blue, 6.0f, 0.2f);
			} else {
				// 0 (& early 3): Sawtooth-Roof Brick Warehouse w/ Dual Shutters & Pallets
				rbox(0, 0.29f, -0.04f, 0.78f, 0.34f, 0.64f, brick_dark, 0.0f, 0.15f);
				for (float bx : {-0.18f, 0.18f}) {
					rbox(bx, 0.22f, 0.29f, 0.22f, 0.22f, 0.03f, Color(0.22f, 0.24f, 0.28f), 2.0f, 0.8f);
				}
				rroof(0, 0.46f, -0.20f, 0.82f, 0.32f, 0.14f, true, Color(0.46f, 0.48f, 0.52f), 2.0f, 0.8f);
				rroof(0, 0.46f,  0.12f, 0.82f, 0.32f, 0.14f, true, Color(0.46f, 0.48f, 0.52f), 2.0f, 0.8f);
			}
			rbox(-0.24f, 0.17f, 0.38f, 0.11f, 0.10f, 0.11f, Color(0.72f, 0.56f, 0.32f), 4.0f, 0.7f);
			rbox( 0.22f, 0.17f, 0.37f, 0.12f, 0.10f, 0.10f, Color(0.68f, 0.50f, 0.28f), 4.0f, 0.7f);
			return;
		}

		case Godot3DHouseKind::Park: {
			// 4 Distinct Urban Park Designs
			Color gravel(0.76f, 0.72f, 0.62f);
			Color bench(0.46f, 0.30f, 0.18f);
			if (design == 1 || td.extra_id == 0x0C) {
				// 1: Serene Duck Pond & Wooden Footbridge
				rbox(0, 0.01f, 0, 0.90f, 0.02f, 0.14f, gravel, 7.0f, 0.0f);
				rbox(0, 0.015f, 0, 0.44f, 0.025f, 0.44f, Color(0.20f, 0.56f, 0.80f), 6.0f, 0.2f);
				rbox(0, 0.045f, 0, 0.50f, 0.03f, 0.14f, bench, 4.0f, 0.7f);
			} else if (design == 2) {
				// 2: Central Octagonal Bandstand Gazebo Park
				rbox(0, 0.01f, 0, 0.90f, 0.02f, 0.14f, gravel, 7.0f, 0.0f);
				rbox(0, 0.01f, 0, 0.14f, 0.02f, 0.90f, gravel, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.02f, 0), 0.20f, 0.20f, 0.06f, 8, stone_warm, 7.0f, 0.0f);
				for (int i = 0; i < 4; i++) {
					float a = i * (kPi * 0.5f) + 0.4f;
					b.add_box(tile_center + Vector3(std::cos(a) * 0.15f, 0.15f, std::sin(a) * 0.15f), Vector3(0.025f, 0.14f, 0.025f), cream, 4.0f, 0.7f);
				}
				b.add_prism_cone(tile_center + Vector3(0, 0.22f, 0), 0.22f, 0.01f, 0.14f, 8, terra, 2.0f, 0.15f);
			} else if (design == 3) {
				// 3: Botanical Grove w/ Curved Lawn Planters & 3 Varied Trees
				for (float p : {-0.24f, 0.24f}) {
					b.add_foliage_cluster(tile_center + Vector3(p, 0.12f, -p), 0.14f, 0.12f, 0.14f, 7, Color(0.18f, 0.50f, 0.16f), 3.0f);
				}
				b.add_box(tile_center + Vector3(0, 0.03f, 0.28f), Vector3(0.28f, 0.06f, 0.14f), Color(0.86f, 0.30f, 0.36f), 3.0f);
			} else {
				// 0: Formal Cross-Path Flowerbed Park
				rbox(0, 0.01f, 0, 0.92f, 0.02f, 0.16f, gravel, 7.0f, 0.0f);
				rbox(0, 0.01f, 0, 0.16f, 0.02f, 0.92f, gravel, 7.0f, 0.0f);
				rbox( 0.24f, 0.03f, -0.24f, 0.22f, 0.05f, 0.22f, Color(0.86f, 0.30f, 0.36f), 3.0f);
				rbox(-0.24f, 0.03f,  0.24f, 0.22f, 0.05f, 0.22f, Color(0.92f, 0.74f, 0.22f), 3.0f);
				rbox(-0.14f, 0.045f, -0.14f, 0.12f, 0.05f, 0.05f, bench, 4.0f, 0.7f);
			}
			Vector3 tpos = Vector3(x0 + 0.24f, BilinearHeight(td, 0.24f, 0.24f, false), z0 + 0.24f);
			b.add_prism_cone(tpos, 0.035f, 0.02f, 0.22f, 6, bench, 4.0f, 0.2f);
			b.add_foliage_cluster(tpos + Vector3(0, 0.28f, 0), 0.17f, 0.14f, 0.17f, 7, Color(0.18f, 0.48f, 0.16f), 3.0f);
			return;
		}

		case Godot3DHouseKind::Fountain: {
			// 3 Distinct Civic Fountain Plaza Designs
			b.add_box(tile_center + Vector3(0, 0.025f, 0), Vector3(0.84f, 0.05f, 0.84f), Color(0.74f, 0.72f, 0.68f), 7.0f, 0.0f);
			if (design == 1) {
				// 1: Colonnade Circular Basin w/ Stone Arches
				b.add_prism_cone(tile_center + Vector3(0, 0.05f, 0), 0.34f, 0.34f, 0.08f, 12, limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.125f, 0), 0.28f, 0.28f, 0.02f, 12, Color(0.24f, 0.64f, 0.88f), 6.0f, 0.2f);
				for (int i = 0; i < 4; i++) {
					float a = i * (kPi * 0.5f) + 0.78f;
					b.add_box(tile_center + Vector3(std::cos(a) * 0.26f, 0.24f, std::sin(a) * 0.26f), Vector3(0.05f, 0.24f, 0.05f), limestone, 7.0f, 0.0f);
				}
				b.add_prism_cone(tile_center + Vector3(0, 0.14f, 0), 0.05f, 0.01f, 0.26f, 6, Color(0.92f, 0.96f, 1.0f), 6.0f, 0.9f);
			} else if (design == 2 && era >= 1) {
				// 2: Modernist Rectangular Reflecting Pool + Twin Steel Jets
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
					b.add_foliage_cluster(tile_center + Vector3(cx * 0.32f, 0.10f, cz * 0.32f), 0.08f, 0.07f, 0.08f, 6, Color(0.18f, 0.48f, 0.18f), 3.0f);
				}
			}
			return;
		}

		case Godot3DHouseKind::Statue: {
			// 3 Distinct Monument Statue Designs
			Color bronze(0.46f, 0.38f, 0.22f);
			b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.84f, 0.06f, 0.84f), Color(0.72f, 0.70f, 0.66f), 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.09f, 0), Vector3(0.42f, 0.08f, 0.42f), concrete, 7.0f, 0.0f);
			if (design == 1) {
				// 1: Tall Stone Obelisk Monument
				b.add_prism_cone(tile_center + Vector3(0, 0.13f, 0), 0.12f, 0.06f, 0.66f, 4, limestone, 7.0f, 0.0f, kPi * 0.25f);
				b.add_prism_cone(tile_center + Vector3(0, 0.79f, 0), 0.06f, 0.004f, 0.12f, 4, gold, 5.0f, 0.8f, kPi * 0.25f);
			} else if (design == 2) {
				// 2: Classical Memorial Pavilion / Triumphal Arch
				rbox(-0.14f, 0.31f, 0, 0.12f, 0.36f, 0.20f, limestone, 7.0f, 0.0f);
				rbox( 0.14f, 0.31f, 0, 0.12f, 0.36f, 0.20f, limestone, 7.0f, 0.0f);
				rbox(0, 0.54f, 0, 0.44f, 0.12f, 0.22f, limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.13f, 0), 0.06f, 0.04f, 0.24f, 8, bronze, 5.0f, 0.8f);
			} else {
				// 0: Bronze Hero Statue on Classical Pedestal
				b.add_box(tile_center + Vector3(0, 0.25f, 0), Vector3(0.24f, 0.26f, 0.24f), limestone, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.38f, 0), 0.085f, 0.06f, 0.30f, 8, bronze, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.68f, 0), 0.055f, 0.035f, 0.09f, 8, bronze, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3(0.05f, 0.56f, 0), tile_center + Vector3(0.12f, 0.76f, 0), 0.03f, 0.03f, bronze, 5.0f, 0.8f);
			}
			for (int s = -1; s <= 1; s += 2) {
				b.add_foliage_cluster(tile_center + Vector3(s * 0.30f, 0.11f,  0.30f), 0.08f, 0.07f, 0.08f, 6, Color(0.18f, 0.46f, 0.16f), 3.0f);
				b.add_foliage_cluster(tile_center + Vector3(s * 0.30f, 0.11f, -0.30f), 0.08f, 0.07f, 0.08f, 6, Color(0.18f, 0.46f, 0.16f), 3.0f);
			}
			return;
		}

		case Godot3DHouseKind::ToylandSpecial: {
			if (design == 0) {
				Color snow(0.92f, 0.95f, 0.98f);
				b.add_prism_cone(tile_center, 0.34f, 0.26f, 0.16f, 10, snow, 0.0f, 0.45f);
				b.add_prism_cone(tile_center + Vector3(0, 0.16f, 0), 0.26f, 0.04f, 0.16f, 10, snow, 0.0f, 0.45f);
				rbox(0, 0.10f, 0.34f, 0.20f, 0.18f, 0.20f, ShadeCol(snow, 0.94f), 0.0f, 0.45f);
			} else if (design == 1) {
				b.add_prism_cone(rpos(-0.14f, 0, -0.10f), 0.22f, 0.02f, 0.50f, 8, Color(0.92f, 0.78f, 0.54f), 0.0f, 0.4f);
				b.add_prism_cone(rpos( 0.18f, 0,  0.14f), 0.18f, 0.02f, 0.42f, 8, Color(0.86f, 0.36f, 0.24f), 0.0f, 0.4f);
			} else if (design == 2) {
				Color pot = (m_rnd & 1) ? Color(0.88f, 0.30f, 0.36f) : Color(0.32f, 0.62f, 0.86f);
				b.add_prism_cone(tile_center, 0.32f, 0.34f, 0.26f, 10, pot, 0.0f, 0.4f);
				b.add_prism_cone(tile_center + Vector3(0, 0.26f, 0), 0.34f, 0.16f, 0.18f, 10, pot, 0.0f, 0.4f);
				b.add_prism_cone(tile_center + Vector3(0, 0.44f, 0), 0.07f, 0.07f, 0.08f, 8, gold, 5.0f, 0.8f);
				rbeam(Vector3(0.26f, 0.18f, 0), Vector3(0.44f, 0.34f, 0), 0.07f, 0.07f, pot, 0.0f, 0.4f);
				rbeam(Vector3(-0.28f, 0.30f, 0), Vector3(-0.42f, 0.22f, 0), 0.05f, 0.05f, gold, 5.0f, 0.8f);
				rbeam(Vector3(-0.42f, 0.22f, 0), Vector3(-0.28f, 0.12f, 0), 0.05f, 0.05f, gold, 5.0f, 0.8f);
			} else {
				Color pink = (m_rnd & 1) ? Color(0.96f, 0.60f, 0.68f) : Color(0.96f, 0.78f, 0.42f);
				rbox(0, 0.22f, 0, 0.64f, 0.38f, 0.48f, pink, 0.0f, 0.4f);
				rbox(0.35f, 0.20f, 0, 0.10f, 0.16f, 0.20f, ShadeCol(pink, 0.90f), 0.0f, 0.4f);
				rbox(0.18f, 0.45f, -0.14f, 0.08f, 0.10f, 0.08f, pink, 0.0f, 0.4f);
				rbox(0.18f, 0.45f,  0.14f, 0.08f, 0.10f, 0.08f, pink, 0.0f, 0.4f);
				rbox(0, 0.42f, 0, 0.24f, 0.04f, 0.05f, Color(0.16f, 0.12f, 0.12f), 5.0f, 0.8f);
			}
			return;
		}

		case Godot3DHouseKind::SuburbanHouse:
		default: {
			// 12 Distinct Detached Houses scaled by Era (0..3) & Climate
			Color wcol = (climate == Godot3DClimate::Tropic) ? Color(0.90f, 0.84f, 0.72f)
				: (climate == Godot3DClimate::Toyland ? Color(0.84f, 0.64f, 0.78f) : wall_pal);
			Color rcol = (climate == Godot3DClimate::Tropic) ? terra : ((era >= 2) ? slate : roof_pal);
			float wdet = (climate == Godot3DClimate::Temperate && is_brick_pal) ? 0.15f : 0.45f;
			float rdet = (rcol == terra) ? 0.15f : 0.52f;
			float roof_h = (climate == Godot3DClimate::Arctic) ? 0.28f : 0.20f;

			if (design == 1) {
				// 1: L-Shaped Cross-Gable House
				rbox(0, 0.04f, 0, 0.74f, 0.08f, 0.74f, plinth, 7.0f, 0.0f);
				rbox(-0.10f, 0.28f, -0.06f, 0.42f, 0.40f, 0.56f, wcol, 0.0f, wdet);
				rbox( 0.14f, 0.27f,  0.10f, 0.34f, 0.38f, 0.36f, wcol, 0.0f, wdet);
				rroof(-0.10f, 0.48f, -0.06f, 0.46f, 0.60f, roof_h, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				rroof( 0.14f, 0.46f,  0.10f, 0.38f, 0.40f, roof_h * 0.9f, true, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
			} else if (design == 2) {
				// 2: Square Hipped/Pyramidal Villa w/ Wrap Veranda Porch
				rbox(0, 0.04f, 0, 0.70f, 0.08f, 0.70f, plinth, 7.0f, 0.0f);
				rbox(0, 0.28f, 0, 0.54f, 0.40f, 0.54f, wcol, 0.0f, wdet);
				rbox(0, 0.23f, 0, 0.68f, 0.035f, 0.68f, rcol, 2.0f, rdet);
				b.add_prism_cone(tile_center + Vector3(0, 0.48f, 0), 0.36f, 0.04f, roof_h, 4, rcol, 2.0f, rdet, kPi * 0.25f);
			} else if (design == 3) {
				// 3: Cape Cod House w/ Twin Front Dormers
				rbox(0, 0.04f, 0, 0.68f, 0.08f, 0.58f, plinth, 7.0f, 0.0f);
				rbox(0, 0.26f, 0, 0.62f, 0.36f, 0.50f, wcol, 0.0f, wdet);
				rroof(0, 0.44f, 0, 0.68f, 0.58f, roof_h + 0.04f, true, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				rbox(-0.15f, 0.52f, 0.16f, 0.12f, 0.12f, 0.12f, wcol, 0.0f, wdet);
				rbox( 0.15f, 0.52f, 0.16f, 0.12f, 0.12f, 0.12f, wcol, 0.0f, wdet);
			} else if (design == 4) {
				// 4: Farmhouse Barn-Gambrel House w/ Side Lean-To Shed
				rbox(0, 0.04f, 0, 0.72f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
				rbox(-0.06f, 0.30f, 0, 0.48f, 0.44f, 0.56f, wcol, 0.0f, wdet);
				rbox( 0.24f, 0.21f, 0, 0.20f, 0.26f, 0.42f, ShadeCol(wcol, 0.92f), 0.0f, wdet);
				rroof(-0.06f, 0.52f, 0, 0.54f, 0.62f, 0.22f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
			} else if (design == 5) {
				// 5: Twin Semi-Detached Bungalows on One Lot
				rbox(0, 0.04f, 0, 0.78f, 0.08f, 0.58f, plinth, 7.0f, 0.0f);
				rbox(-0.18f, 0.24f, 0, 0.34f, 0.32f, 0.50f, wcol, 0.0f, wdet);
				rbox( 0.18f, 0.24f, 0, 0.34f, 0.32f, 0.50f, ShadeCol(wcol, 0.95f), 0.0f, wdet);
				rroof(-0.18f, 0.40f, 0, 0.38f, 0.56f, 0.17f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				rroof( 0.18f, 0.40f, 0, 0.38f, 0.56f, 0.17f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
			} else if (design == 6) {
				// 6: Split-Level Residence w/ Stepped Wing
				rbox(0, 0.04f, 0, 0.76f, 0.08f, 0.64f, plinth, 7.0f, 0.0f);
				rbox(-0.15f, 0.22f, 0, 0.36f, 0.28f, 0.54f, wcol, 0.0f, wdet);
				rbox( 0.16f, 0.32f, 0, 0.34f, 0.48f, 0.54f, ShadeCol(wcol, 1.04f), 0.0f, wdet);
				rroof(-0.15f, 0.36f, 0, 0.40f, 0.58f, 0.12f, true, rcol, 2.0f, rdet);
				rroof( 0.16f, 0.56f, 0, 0.38f, 0.58f, 0.14f, true, rcol, 2.0f, rdet);
			} else if (design == 7) {
				// 7: U-Courtyard Villa w/ Garden Entry
				rbox(0, 0.04f, 0, 0.74f, 0.08f, 0.70f, plinth, 7.0f, 0.0f);
				rbox(0, 0.26f, -0.16f, 0.66f, 0.36f, 0.28f, wcol, 0.0f, wdet);
				rbox(-0.22f, 0.25f, 0.12f, 0.22f, 0.34f, 0.34f, wcol, 0.0f, wdet);
				rbox( 0.22f, 0.25f, 0.12f, 0.22f, 0.34f, 0.34f, wcol, 0.0f, wdet);
				rroof(0, 0.44f, -0.16f, 0.70f, 0.32f, 0.16f, true, rcol, 2.0f, rdet);
			} else if (design == 8) {
				// 8: Tall Narrow 2.5-Story Craftsman / Bay-Window Home
				rbox(0, 0.04f, 0, 0.56f, 0.08f, 0.66f, plinth, 7.0f, 0.0f);
				rbox(0, 0.33f, 0, 0.48f, 0.50f, 0.58f, wcol, 0.0f, wdet);
				rbox(0, 0.20f, 0.32f, 0.26f, 0.24f, 0.08f, limestone, 7.0f, 0.0f);
				rroof(0, 0.58f, 0, 0.54f, 0.64f, 0.22f, false, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
			} else if (design == 9) {
				// 9: Steep Alpine / Mansard Residence w/ Timber Front Balcony
				rbox(0, 0.04f, 0, 0.66f, 0.08f, 0.62f, plinth, 7.0f, 0.0f);
				rbox(0, 0.28f, 0, 0.58f, 0.40f, 0.54f, wcol, 0.0f, wdet);
				rbox(0, 0.34f, 0.30f, 0.42f, 0.06f, 0.09f, timber, 4.0f, 0.7f);
				rroof(0, 0.48f, 0, 0.66f, 0.62f, 0.26f, true, roof_brown, 2.0f, 0.52f, &wcol, 0.0f, wdet);
			} else if (design == 10) {
				// 10: Corner-Turret Villa (Era 0-1) or Modern Cantilever Home (Era 2-3)
				rbox(0, 0.04f, 0, 0.72f, 0.08f, 0.68f, plinth, 7.0f, 0.0f);
				if (era <= 1) {
					rbox(-0.06f, 0.28f, 0, 0.54f, 0.40f, 0.54f, wcol, 0.0f, wdet);
					rroof(-0.06f, 0.48f, 0, 0.60f, 0.60f, 0.20f, true, rcol, 2.0f, rdet);
					b.add_prism_cone(rpos(0.24f, 0.08f, 0.22f), 0.14f, 0.14f, 0.50f, 8, ShadeCol(wcol, 1.05f), 0.0f, wdet);
					b.add_prism_cone(rpos(0.24f, 0.58f, 0.22f), 0.16f, 0.01f, 0.22f, 8, slate, 2.0f, 0.52f);
				} else {
					rbox(0, 0.22f, 0, 0.64f, 0.28f, 0.58f, wcol, 0.0f, 0.45f);
					rbox(0.06f, 0.46f, -0.04f, 0.54f, 0.24f, 0.46f, concrete, 5.0f, 0.1f);
					rbox(0.06f, 0.59f, -0.04f, 0.60f, 0.04f, 0.52f, steel, 5.0f, 0.8f);
				}
			} else {
				// 0 & 11: Classic Detached House w/ Porch + Chimney (Era 0-1) or Side Garage (Era 2-3 / Design 11)
				float bw = (design == 11) ? 0.62f : 0.54f;
				float bd = (design == 11) ? 0.54f : 0.56f;
				float bh = (era >= 2) ? 0.46f : 0.40f;
				rbox(0, 0.04f, 0, bw + 0.06f, 0.08f, bd + 0.06f, plinth, 7.0f, 0.0f);
				rbox(0, 0.08f + bh * 0.5f, 0, bw, bh, bd, wcol, 0.0f, wdet);
				rroof(0, 0.08f + bh, 0, bw + 0.08f, bd + 0.08f, (era == 1 || design == 11) ? 0.15f : roof_h, true, rcol, 2.0f, rdet, &wcol, 0.0f, wdet);
				if (era <= 1 && design != 11) {
					rbox(bw * 0.24f, 0.08f + bh + 0.14f, -bd * 0.18f, 0.08f, 0.22f, 0.08f, brick_red, 0.0f, 0.15f);
					rbox(0, 0.24f, bd * 0.5f + 0.04f, bw * 0.42f, 0.035f, 0.09f, rcol, 2.0f, rdet);
				} else {
					rbox(bw * 0.5f + 0.11f, 0.18f, 0.06f, 0.22f, 0.26f, 0.34f, ShadeCol(wcol, 0.94f), 0.0f, 0.45f);
					rbox(bw * 0.5f + 0.11f, 0.14f, 0.232f, 0.16f, 0.16f, 0.015f, silver, 5.0f, 0.8f);
				}
			}

			Color bush = (climate == Godot3DClimate::Tropic) ? Color(0.18f, 0.52f, 0.18f) : Color(0.20f, 0.46f, 0.18f);
			b.add_foliage_cluster(Vector3(x0 + 0.14f, BilinearHeight(td, 0.14f, 0.14f, true) + 0.08f, z0 + 0.14f), 0.10f, 0.08f, 0.10f, 6, bush, 3.0f);
			return;
		}
	}
}
