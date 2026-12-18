// 3D Underground Metro Architecture, Surface Entrances & 4 Era Trainset Models
// Included inside anonymous namespace in godot/src/openttd_world_3d.cpp

inline Color MetroLinePaletteColor(uint8_t color_idx)
{
	static const Color kPalette[10] = {
		Color(0.92f, 0.20f, 0.22f, 1.0f), // M1 Crimson Red
		Color(0.16f, 0.50f, 0.96f, 1.0f), // M2 Cobalt Blue
		Color(0.14f, 0.78f, 0.42f, 1.0f), // M3 Emerald Green
		Color(0.96f, 0.70f, 0.14f, 1.0f), // M4 Amber Gold
		Color(0.64f, 0.34f, 0.94f, 1.0f), // M5 Royal Purple
		Color(0.12f, 0.80f, 0.86f, 1.0f), // M6 Cyan Teal
		Color(0.96f, 0.45f, 0.18f, 1.0f), // M7 Coral Orange
		Color(0.90f, 0.26f, 0.68f, 1.0f), // M8 Magenta
		Color(0.56f, 0.86f, 0.22f, 1.0f), // M9 Lime
		Color(0.72f, 0.78f, 0.86f, 1.0f), // M10 Slate Silver
	};
	return kPalette[color_idx % 10U];
}

inline Color MetroCellAccentColor(const Godot3DMetroCellData &mc)
{
	if (mc.line_color > 0) {
		return MetroLinePaletteColor(static_cast<uint8_t>(mc.line_color - 1));
	}
	return Color(0.24f, 0.78f, 0.96f, 1.0f);
}

inline float MetroLevelDepth(uint8_t level)
{
	return (level == 0) ? 1.35f : 2.65f;
}

template <typename NeighborFn>
void BuildSurfaceMetroEntrance(MeshData &buildings, int tx, int ty, const Godot3DTileData &td, NeighborFn &&get_neighbor)
{
	bool s0 = (td.metro[0].kind == 2);
	bool s1 = (td.metro[1].kind == 2);
	if (!s0 && !s1) return;

	const Godot3DMetroCellData &primary = s0 ? td.metro[0] : td.metro[1];
	uint16_t sid = primary.station_id;
	uint8_t axis = primary.dir; // 0 = X (NE-SW), 1 = Y (NW-SE)

	/* Only emit one entrance kiosk at the anchor end of a multi-tile underground station */
	int prev_dx = (axis == 0) ? -1 : 0;
	int prev_dy = (axis == 1) ? -1 : 0;
	const Godot3DTileData &prev_td = get_neighbor(prev_dx, prev_dy);
	uint8_t lv_idx = s0 ? 0 : 1;
	if (prev_td.metro[lv_idx].kind == 2 && prev_td.metro[lv_idx].station_id == sid) {
		return;
	}

	float u = 0.17f;
	float v = 0.17f;
	float y0 = TerrainSurfaceHeight(td, u, v, true);
	Vector3 base(static_cast<float>(tx) + u, y0, static_cast<float>(ty) + v);

	Color stone(0.62f, 0.64f, 0.67f);
	Color steel(0.18f, 0.21f, 0.26f);
	Color glass(0.56f, 0.80f, 0.95f);
	Color stair_glow(1.0f, 0.78f, 0.42f);
	Color badge = MetroCellAccentColor(primary);

	/* Compact plaza pad & recessed warm stairwell */
	buildings.add_box(base + Vector3(0.0f, 0.02f, 0.0f), Vector3(0.28f, 0.04f, 0.28f), stone, 5.0f, 0.1f);
	buildings.add_box(base + Vector3(0.02f, 0.045f, 0.0f), Vector3(0.18f, 0.03f, 0.16f), Color(0.10f, 0.11f, 0.13f), 5.0f, 0.1f);
	buildings.add_box(base + Vector3(0.03f, 0.06f, 0.0f), Vector3(0.12f, 0.02f, 0.11f), stair_glow, 6.0f, 0.85f);

	/* Glass & steel entrance canopy */
	buildings.add_box(base + Vector3(-0.10f, 0.14f, -0.09f), Vector3(0.025f, 0.20f, 0.025f), steel, 5.0f, 0.8f);
	buildings.add_box(base + Vector3(-0.10f, 0.14f,  0.09f), Vector3(0.025f, 0.20f, 0.025f), steel, 5.0f, 0.8f);
	buildings.add_box(base + Vector3( 0.10f, 0.16f, -0.09f), Vector3(0.025f, 0.24f, 0.025f), steel, 5.0f, 0.8f);
	buildings.add_box(base + Vector3( 0.10f, 0.16f,  0.09f), Vector3(0.025f, 0.24f, 0.025f), steel, 5.0f, 0.8f);
	buildings.add_box(base + Vector3(0.0f, 0.27f, 0.0f), Vector3(0.27f, 0.03f, 0.24f), glass, 6.0f, 0.2f);
	buildings.add_box(base + Vector3(0.0f, 0.29f, 0.0f), Vector3(0.28f, 0.015f, 0.035f), badge, 6.0f, 0.9f);

	/* Iconic illuminated M transit totem pole (dual ring if L-1 + L-2 interchange) */
	Vector3 pole_pos = base + Vector3(-0.11f, 0.04f, -0.11f);
	buildings.add_box(pole_pos + Vector3(0.0f, 0.24f, 0.0f), Vector3(0.028f, 0.48f, 0.028f), steel, 5.0f, 0.8f);
	buildings.add_box(pole_pos + Vector3(0.0f, 0.51f, 0.0f), Vector3(0.16f, 0.15f, 0.04f), badge, 6.0f, 0.95f);
	buildings.add_box(pole_pos + Vector3(0.0f, 0.51f, 0.0f), Vector3(0.095f, 0.095f, 0.046f), Color(0.96f, 0.98f, 1.0f), 6.0f, 0.95f);
	/* Stylized 'M' bars on front & back */
	buildings.add_box(pole_pos + Vector3(-0.026f, 0.51f, 0.0f), Vector3(0.018f, 0.068f, 0.052f), steel, 5.0f, 0.8f);
	buildings.add_box(pole_pos + Vector3( 0.026f, 0.51f, 0.0f), Vector3(0.018f, 0.068f, 0.052f), steel, 5.0f, 0.8f);
	buildings.add_box(pole_pos + Vector3(0.0f, 0.525f, 0.0f), Vector3(0.024f, 0.028f, 0.052f), steel, 5.0f, 0.8f);

	if (td.metro[0].has_interchange_shaft) {
		Color badge2 = MetroCellAccentColor(td.metro[1]);
		buildings.add_box(pole_pos + Vector3(0.0f, 0.39f, 0.0f), Vector3(0.11f, 0.06f, 0.042f), badge2, 6.0f, 0.9f);
	}
}

inline void BuildMetroCell3D(MeshData &m_l1, MeshData &m_l2, int tx, int ty, const Godot3DTileData &td)
{
	auto pt_uv = [&](uint8_t lv, float u, float v, float dy) {
		float surf = TerrainSurfaceHeight(td, u, v, false);
		return Vector3(static_cast<float>(tx) + u, surf - MetroLevelDepth(lv) + dy, static_cast<float>(ty) + v);
	};

	auto pt_ramp = [&](float u, float v, float u_dir, float v_dir, float y_start_depth, float y_end_depth, float dy) {
		float prog = 0.5f + u_dir * (u - 0.5f) + v_dir * (v - 0.5f);
		prog = std::clamp(prog, 0.0f, 1.0f);
		float depth = y_start_depth + (y_end_depth - y_start_depth) * prog;
		float surf = TerrainSurfaceHeight(td, u, v, false);
		return Vector3(static_cast<float>(tx) + u, surf - depth + dy, static_cast<float>(ty) + v);
	};

	Color concrete_dark(0.28f, 0.31f, 0.36f);
	Color concrete_wall(0.46f, 0.50f, 0.56f);
	Color ballast(0.18f, 0.20f, 0.24f);
	Color rail_steel(0.84f, 0.88f, 0.94f);
	Color third_rail(0.96f, 0.78f, 0.16f);
	Color platform_col(0.82f, 0.80f, 0.74f);
	Color safety_yellow(0.98f, 0.82f, 0.14f);
	Color ceiling_led(0.95f, 0.97f, 1.0f);

	for (uint8_t lv = 0; lv < 2; lv++) {
		const Godot3DMetroCellData &mc = td.metro[lv];
		if (mc.kind == 0 && mc.track_bits == 0) continue;

		MeshData &out = (lv == 0) ? m_l1 : m_l2;
		Color accent = MetroCellAccentColor(mc);

		auto emit_box_rel = [&](float u, float v, float dy, const Vector3 &sz, const Color &col, float mat_id = 5.0f, float det = 0.2f) {
			out.add_box(pt_uv(lv, u, v, dy), sz, col, mat_id, det);
		};

		/* 1. Ramps bridging Level -1 (depth 1.35) and Level -2 (depth 2.65) */
		if (mc.kind == 4 || mc.kind == 5) {
			// DiagDir vectors in (u,v): 0=NE(-1,0), 1=SE(0,1), 2=SW(1,0), 3=NW(0,-1)
			static constexpr float kDx[4] = {-1.0f, 0.0f, 1.0f, 0.0f};
			static constexpr float kDz[4] = {0.0f, 1.0f, 0.0f, -1.0f};
			uint8_t d = mc.dir & 3U;
			float ud = kDx[d];
			float vd = kDz[d];
			float us = -vd; // perpendicular unit vector in XZ
			float vs = ud;

			float d_a = (mc.kind == 4) ? 1.35f : 2.00f;
			float d_b = (mc.kind == 4) ? 2.00f : 2.65f;

			constexpr int kSteps = 6;
			std::vector<Vector3> pts, sides, rail_l, rail_r, rail_3;
			for (int i = 0; i <= kSteps; i++) {
				float f = static_cast<float>(i) / static_cast<float>(kSteps);
				float cu = 0.5f + ud * (f - 0.5f);
				float cv = 0.5f + vd * (f - 0.5f);
				pts.push_back(pt_ramp(cu, cv, ud, vd, d_a, d_b, 0.0f));
				Vector3 svec(us, 0.0f, vs);
				sides.push_back(svec);
				rail_l.push_back(pts.back() - svec * 0.085f);
				rail_r.push_back(pts.back() + svec * 0.085f);
				rail_3.push_back(pts.back() + svec * 0.145f);
			}
			AddExtrudedRibbon(out, pts, sides, 0.25f, 0.25f, -0.05f, 0.04f, concrete_dark, concrete_wall, 5.0f, 0.2f, false, false);
			AddExtrudedRibbon(out, rail_l, sides, 0.015f, 0.012f, 0.04f, 0.075f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.8f);
			AddExtrudedRibbon(out, rail_r, sides, 0.015f, 0.012f, 0.04f, 0.075f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.8f);
			AddExtrudedRibbon(out, rail_3, sides, 0.012f, 0.010f, 0.04f, 0.068f, third_rail, ShadeCol(third_rail, 0.88f), 6.0f, 0.6f);

			/* Sloped concrete trough walls & LED rim stripes */
			std::vector<Vector3> wl(pts.size()), wr(pts.size());
			for (size_t i = 0; i < pts.size(); i++) {
				wl[i] = pts[i] - sides[i] * 0.23f;
				wr[i] = pts[i] + sides[i] * 0.23f;
			}
			AddExtrudedRibbon(out, wl, sides, 0.032f, 0.032f, 0.03f, 0.28f, concrete_wall, concrete_dark, 5.0f, 0.2f);
			AddExtrudedRibbon(out, wr, sides, 0.032f, 0.032f, 0.03f, 0.28f, concrete_wall, concrete_dark, 5.0f, 0.2f);
			AddExtrudedRibbon(out, wl, sides, 0.020f, 0.020f, 0.28f, 0.31f, accent, accent, 6.0f, 0.9f);
			AddExtrudedRibbon(out, wr, sides, 0.020f, 0.020f, 0.28f, 0.31f, accent, accent, 6.0f, 0.9f);
			continue;
		}

		/* 2. Underground Station Cavern */
		if (mc.kind == 2) {
			bool along_x = (mc.dir == 0);
			// Floor slab spanning width of cavern
			emit_box_rel(0.5f, 0.5f, 0.0f, Vector3(0.98f, 0.07f, 0.98f), concrete_dark);
			if (along_x) {
				// Twin side cream tiled platforms + safety yellow edge strips + outer cavern walls + colored frieze + ceiling light strip
				emit_box_rel(0.5f, 0.18f, 0.11f, Vector3(0.96f, 0.16f, 0.30f), platform_col);
				emit_box_rel(0.5f, 0.82f, 0.11f, Vector3(0.96f, 0.16f, 0.30f), platform_col);
				emit_box_rel(0.5f, 0.31f, 0.195f, Vector3(0.96f, 0.015f, 0.045f), safety_yellow, 6.0f, 0.7f);
				emit_box_rel(0.5f, 0.69f, 0.195f, Vector3(0.96f, 0.015f, 0.045f), safety_yellow, 6.0f, 0.7f);

				// Cavern outer walls & glowing line-color frieze strip
				emit_box_rel(0.5f, 0.04f, 0.34f, Vector3(0.96f, 0.36f, 0.055f), Color(0.76f, 0.80f, 0.86f));
				emit_box_rel(0.5f, 0.96f, 0.34f, Vector3(0.96f, 0.36f, 0.055f), Color(0.76f, 0.80f, 0.86f));
				emit_box_rel(0.5f, 0.045f, 0.39f, Vector3(0.96f, 0.06f, 0.065f), accent, 6.0f, 0.9f);
				emit_box_rel(0.5f, 0.955f, 0.39f, Vector3(0.96f, 0.06f, 0.065f), accent, 6.0f, 0.9f);

				// Platform overhead light diffusers & trackbed + rails
				emit_box_rel(0.5f, 0.18f, 0.49f, Vector3(0.74f, 0.03f, 0.06f), ceiling_led, 6.0f, 0.95f);
				emit_box_rel(0.5f, 0.82f, 0.49f, Vector3(0.74f, 0.03f, 0.06f), ceiling_led, 6.0f, 0.95f);
				emit_box_rel(0.5f, 0.50f, 0.05f, Vector3(0.98f, 0.03f, 0.32f), ballast);
				emit_box_rel(0.5f, 0.415f, 0.075f, Vector3(0.98f, 0.03f, 0.025f), rail_steel, 5.0f, 0.8f);
				emit_box_rel(0.5f, 0.585f, 0.075f, Vector3(0.98f, 0.03f, 0.025f), rail_steel, 5.0f, 0.8f);
				emit_box_rel(0.5f, 0.645f, 0.070f, Vector3(0.98f, 0.022f, 0.020f), third_rail, 6.0f, 0.6f);
			} else {
				emit_box_rel(0.18f, 0.5f, 0.11f, Vector3(0.30f, 0.16f, 0.96f), platform_col);
				emit_box_rel(0.82f, 0.5f, 0.11f, Vector3(0.30f, 0.16f, 0.96f), platform_col);
				emit_box_rel(0.31f, 0.5f, 0.195f, Vector3(0.045f, 0.015f, 0.96f), safety_yellow, 6.0f, 0.7f);
				emit_box_rel(0.69f, 0.5f, 0.195f, Vector3(0.045f, 0.015f, 0.96f), safety_yellow, 6.0f, 0.7f);

				emit_box_rel(0.04f, 0.5f, 0.34f, Vector3(0.055f, 0.36f, 0.96f), Color(0.76f, 0.80f, 0.86f));
				emit_box_rel(0.96f, 0.5f, 0.34f, Vector3(0.055f, 0.36f, 0.96f), Color(0.76f, 0.80f, 0.86f));
				emit_box_rel(0.045f, 0.5f, 0.39f, Vector3(0.065f, 0.06f, 0.96f), accent, 6.0f, 0.9f);
				emit_box_rel(0.955f, 0.5f, 0.39f, Vector3(0.065f, 0.06f, 0.96f), accent, 6.0f, 0.9f);

				emit_box_rel(0.18f, 0.5f, 0.49f, Vector3(0.06f, 0.03f, 0.74f), ceiling_led, 6.0f, 0.95f);
				emit_box_rel(0.82f, 0.5f, 0.49f, Vector3(0.06f, 0.03f, 0.74f), ceiling_led, 6.0f, 0.95f);
				emit_box_rel(0.50f, 0.5f, 0.05f, Vector3(0.32f, 0.03f, 0.98f), ballast);
				emit_box_rel(0.415f, 0.5f, 0.075f, Vector3(0.025f, 0.03f, 0.98f), rail_steel, 5.0f, 0.8f);
				emit_box_rel(0.585f, 0.5f, 0.075f, Vector3(0.025f, 0.03f, 0.98f), rail_steel, 5.0f, 0.8f);
				emit_box_rel(0.645f, 0.5f, 0.070f, Vector3(0.020f, 0.022f, 0.98f), third_rail, 6.0f, 0.6f);
			}

			/* Vertical illuminated interchange transfer shaft between L-1 and L-2! */
			if (lv == 0 && mc.has_interchange_shaft) {
				emit_box_rel(0.14f, 0.14f, -0.58f, Vector3(0.18f, 1.32f, 0.18f), Color(0.52f, 0.84f, 0.98f), 6.0f, 0.2f);
				emit_box_rel(0.14f, 0.14f, -0.58f, Vector3(0.20f, 0.12f, 0.20f), safety_yellow, 6.0f, 0.9f);
			}
			continue;
		}

		/* 3. Underground Maintenance Depot */
		if (mc.kind == 3) {
			emit_box_rel(0.5f, 0.5f, 0.0f, Vector3(0.92f, 0.08f, 0.92f), concrete_dark);
			emit_box_rel(0.5f, 0.5f, 0.28f, Vector3(0.84f, 0.44f, 0.84f), Color(0.36f, 0.40f, 0.46f));
			emit_box_rel(0.5f, 0.5f, 0.52f, Vector3(0.88f, 0.06f, 0.88f), Color(0.90f, 0.56f, 0.16f), 5.0f, 0.8f);
			emit_box_rel(0.5f, 0.5f, 0.56f, Vector3(0.50f, 0.04f, 0.50f), ceiling_led, 6.0f, 0.95f);
			continue;
		}

		/* 4. Underground Tunnels (straight, 90-degree smooth curve, or T/4-way junction) */
		uint8_t tb = mc.track_bits;
		bool m_nw = (tb & 1U) != 0;
		bool m_sw = (tb & 2U) != 0;
		bool m_se = (tb & 4U) != 0;
		bool m_ne = (tb & 8U) != 0;
		int m_cnt = (m_nw ? 1 : 0) + (m_sw ? 1 : 0) + (m_se ? 1 : 0) + (m_ne ? 1 : 0);

		if (m_cnt == 2 && !((m_ne && m_sw) || (m_nw && m_se))) {
			float cu = 0.0f, cv = 0.0f, a0 = 0.0f, a1 = 0.0f;
			if (m_ne && m_nw) { cu = 0.0f; cv = 0.0f; a0 = 0.0f;        a1 = 0.5f * kPi; }
			else if (m_nw && m_sw) { cu = 1.0f; cv = 0.0f; a0 = 0.5f * kPi; a1 = kPi; }
			else if (m_sw && m_se) { cu = 1.0f; cv = 1.0f; a0 = kPi;        a1 = 1.5f * kPi; }
			else /* m_se && m_ne */ { cu = 0.0f; cv = 1.0f; a0 = 1.5f * kPi; a1 = 2.0f * kPi; }

			constexpr int kSegs = 8;
			std::vector<Vector3> pts, sides, wl, wr, rl, rr, r3;
			for (int i = 0; i <= kSegs; i++) {
				float ang = a0 + (a1 - a0) * (static_cast<float>(i) / static_cast<float>(kSegs));
				Vector3 p = pt_uv(lv, cu + std::cos(ang) * 0.5f, cv + std::sin(ang) * 0.5f, 0.0f);
				Vector3 tang(-std::sin(ang), 0.0f, std::cos(ang));
				Vector3 s = tang.cross(Vector3(0, 1, 0)).normalized();
				pts.push_back(p);
				sides.push_back(s);
				wl.push_back(p - s * 0.22f);
				wr.push_back(p + s * 0.22f);
				rl.push_back(p - s * 0.085f);
				rr.push_back(p + s * 0.085f);
				r3.push_back(p + s * 0.14f);
			}
			AddExtrudedRibbon(out, pts, sides, 0.25f, 0.25f, -0.04f, 0.04f, concrete_dark, concrete_wall, 5.0f, 0.2f);
			AddExtrudedRibbon(out, wl, sides, 0.032f, 0.032f, 0.03f, 0.24f, concrete_wall, concrete_dark, 5.0f, 0.2f);
			AddExtrudedRibbon(out, wr, sides, 0.032f, 0.032f, 0.03f, 0.24f, concrete_wall, concrete_dark, 5.0f, 0.2f);
			AddExtrudedRibbon(out, wl, sides, 0.020f, 0.020f, 0.24f, 0.27f, accent, accent, 6.0f, 0.9f);
			AddExtrudedRibbon(out, wr, sides, 0.020f, 0.020f, 0.24f, 0.27f, accent, accent, 6.0f, 0.9f);
			AddExtrudedRibbon(out, rl, sides, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.8f);
			AddExtrudedRibbon(out, rr, sides, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.8f);
			AddExtrudedRibbon(out, r3, sides, 0.011f, 0.009f, 0.04f, 0.065f, third_rail, third_rail, 6.0f, 0.6f);
		} else {
			auto emit_tun_span = [&](float u0, float v0, float u1, float v1, const Vector3 &s) {
				float um = 0.5f * (u0 + u1);
				float vm = 0.5f * (v0 + v1);
				std::vector<Vector3> pts = {pt_uv(lv, u0, v0, 0.0f), pt_uv(lv, um, vm, 0.0f), pt_uv(lv, u1, v1, 0.0f)};
				std::vector<Vector3> ss = {s, s, s};
				std::vector<Vector3> wl = {pts[0] - s * 0.22f, pts[1] - s * 0.22f, pts[2] - s * 0.22f};
				std::vector<Vector3> wr = {pts[0] + s * 0.22f, pts[1] + s * 0.22f, pts[2] + s * 0.22f};
				std::vector<Vector3> rl = {pts[0] - s * 0.085f, pts[1] - s * 0.085f, pts[2] - s * 0.085f};
				std::vector<Vector3> rr = {pts[0] + s * 0.085f, pts[1] + s * 0.085f, pts[2] + s * 0.085f};
				std::vector<Vector3> r3 = {pts[0] + s * 0.14f, pts[1] + s * 0.14f, pts[2] + s * 0.14f};
				AddExtrudedRibbon(out, pts, ss, 0.24f, 0.24f, -0.04f, 0.04f, concrete_dark, concrete_wall, 5.0f, 0.2f);
				if (m_cnt <= 2) {
					AddExtrudedRibbon(out, wl, ss, 0.030f, 0.030f, 0.03f, 0.24f, concrete_wall, concrete_dark, 5.0f, 0.2f);
					AddExtrudedRibbon(out, wr, ss, 0.030f, 0.030f, 0.03f, 0.24f, concrete_wall, concrete_dark, 5.0f, 0.2f);
					AddExtrudedRibbon(out, wl, ss, 0.020f, 0.020f, 0.24f, 0.27f, accent, accent, 6.0f, 0.9f);
					AddExtrudedRibbon(out, wr, ss, 0.020f, 0.020f, 0.24f, 0.27f, accent, accent, 6.0f, 0.9f);
				}
				AddExtrudedRibbon(out, rl, ss, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.8f);
				AddExtrudedRibbon(out, rr, ss, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.8f);
				AddExtrudedRibbon(out, r3, ss, 0.011f, 0.009f, 0.04f, 0.065f, third_rail, third_rail, 6.0f, 0.6f);
			};

			if (m_cnt >= 3) {
				/* Junction cavern floor pad + corner pillars */
				emit_box_rel(0.5f, 0.5f, 0.0f, Vector3(0.56f, 0.08f, 0.56f), concrete_dark);
				for (float cx : {0.22f, 0.78f}) {
					for (float cz : {0.22f, 0.78f}) {
						emit_box_rel(cx, cz, 0.14f, Vector3(0.08f, 0.26f, 0.08f), concrete_wall);
						emit_box_rel(cx, cz, 0.27f, Vector3(0.09f, 0.04f, 0.09f), accent, 6.0f, 0.9f);
					}
				}
			}
			if (m_ne || m_sw) {
				float u0 = m_ne ? 0.0f : 0.35f;
				float u1 = m_sw ? 1.0f : 0.65f;
				emit_tun_span(u0, 0.5f, u1, 0.5f, Vector3(0, 0, 1));
			}
			if (m_nw || m_se) {
				float v0 = m_nw ? 0.0f : 0.35f;
				float v1 = m_se ? 1.0f : 0.65f;
				emit_tun_span(0.5f, v0, 0.5f, v1, Vector3(-1, 0, 0));
			}
		}
	}
}

inline Ref<ArrayMesh> BuildMetroTrainMesh(int model_idx)
{
	MeshData md;
	// 4 distinct multi-car metro trainset models tinted via INSTANCE_CUSTOM (COLOR.a = 1.0 on livery bands)
	Color steel_silver(0.78f, 0.81f, 0.86f, 0.0f);
	Color cream_body(0.88f, 0.86f, 0.80f, 0.0f);
	Color white_modern(0.92f, 0.94f, 0.97f, 0.0f);
	Color charcoal(0.16f, 0.18f, 0.21f, 0.0f);
	Color dark_glass(0.14f, 0.20f, 0.26f, 0.0f);
	Color warm_win(1.0f, 0.88f, 0.56f, 0.0f);
	Color headlight(1.0f, 0.96f, 0.82f, 0.0f);
	Color taillight(1.0f, 0.22f, 0.20f, 0.0f);
	Color livery_band(0.95f, 0.95f, 0.95f, 1.0f); // Multiplied by line color via shader INSTANCE_CUSTOM!

	int cars = (model_idx == 0) ? 3 : ((model_idx == 3) ? 4 : 3);
	float car_len = (model_idx == 0) ? 0.34f : ((model_idx == 3) ? 0.38f : 0.36f);
	float gap = 0.04f;
	float total_len = cars * car_len + (cars - 1) * gap;
	float start_z = total_len * 0.5f - car_len * 0.5f;

	Color body_col = cream_body;
	float body_mat = 0.0f;
	if (model_idx == 1) { body_col = steel_silver; body_mat = 1.0f; } // Stainless ribbed steel
	else if (model_idx >= 2) { body_col = white_modern; body_mat = 0.0f; }

	for (int c = 0; c < cars; c++) {
		float cz = start_z - c * (car_len + gap);
		float body_w = (model_idx == 0) ? 0.19f : 0.21f;
		float body_h = (model_idx == 0) ? 0.16f : 0.175f;

		/* Underframe & bogies */
		md.add_box(Vector3(0, 0.045f, cz), Vector3(body_w * 0.88f, 0.035f, car_len * 0.94f), charcoal, 3.0f);
		md.add_box(Vector3(0, 0.03f, cz - car_len * 0.28f), Vector3(body_w * 0.82f, 0.035f, 0.08f), charcoal, 3.0f);
		md.add_box(Vector3(0, 0.03f, cz + car_len * 0.28f), Vector3(body_w * 0.82f, 0.035f, 0.08f), charcoal, 3.0f);

		/* Main car body */
		md.add_box(Vector3(0, 0.065f + body_h * 0.5f, cz), Vector3(body_w, body_h, car_len), body_col, body_mat);

		/* Prominent transit line livery stripe on both flanks (COLOR.a = 1.0) */
		float stripe_y = (model_idx == 0) ? 0.115f : ((model_idx == 1) ? 0.105f : 0.095f);
		md.add_box(Vector3(0, stripe_y, cz), Vector3(body_w + 0.008f, 0.042f, car_len + 0.004f), livery_band, 0.0f);

		/* Chamfered roof + HVAC pods */
		float roof_w = (model_idx == 0) ? body_w * 0.78f : body_w * 0.88f;
		md.add_box(Vector3(0, 0.065f + body_h + 0.016f, cz), Vector3(roof_w, 0.032f, car_len * 0.96f),
			(model_idx == 3) ? livery_band : charcoal, (model_idx == 3) ? 0.0f : 1.0f);
		if (model_idx >= 2) {
			md.add_box(Vector3(0, 0.065f + body_h + 0.038f, cz - car_len * 0.18f), Vector3(roof_w * 0.58f, 0.020f, 0.07f), steel_silver, 1.0f);
			md.add_box(Vector3(0, 0.065f + body_h + 0.038f, cz + car_len * 0.18f), Vector3(roof_w * 0.58f, 0.020f, 0.07f), steel_silver, 1.0f);
		}

		/* Glowing warm passenger window bands along sides */
		int n_win = (model_idx == 0) ? 3 : 4;
		for (int w = 0; w < n_win; w++) {
			float fz = -car_len * 0.34f + (car_len * 0.68f) * (static_cast<float>(w) / static_cast<float>(std::max(1, n_win - 1)));
			float ww = (model_idx >= 2) ? 0.062f : 0.048f;
			md.add_box(Vector3(0, 0.165f, cz + fz), Vector3(body_w + 0.006f, 0.044f, ww), warm_win, 5.0f);
		}

		/* Flexible articulated gangway bellows between cars */
		if (c + 1 < cars) {
			md.add_box(Vector3(0, 0.145f, cz - car_len * 0.5f - gap * 0.5f), Vector3(body_w * 0.72f, body_h * 0.80f, gap + 0.015f),
				(model_idx >= 2) ? livery_band : charcoal, 3.0f);
		}

		/* Front & rear cab glazing + bright headlights / tail lights */
		if (c == 0) {
			float fz = cz + car_len * 0.5f;
			md.add_box(Vector3(0, 0.165f, fz + 0.003f), Vector3(body_w * 0.76f, 0.062f, 0.014f), dark_glass, 2.0f);
			md.add_box(Vector3(-body_w * 0.28f, 0.095f, fz + 0.006f), Vector3(0.032f, 0.024f, 0.014f), headlight, 5.0f);
			md.add_box(Vector3( body_w * 0.28f, 0.095f, fz + 0.006f), Vector3(0.032f, 0.024f, 0.014f), headlight, 5.0f);
		}
		if (c + 1 == cars) {
			float bz = cz - car_len * 0.5f;
			md.add_box(Vector3(0, 0.165f, bz - 0.003f), Vector3(body_w * 0.72f, 0.056f, 0.014f), dark_glass, 2.0f);
			md.add_box(Vector3(-body_w * 0.28f, 0.095f, bz - 0.006f), Vector3(0.028f, 0.022f, 0.014f), taillight, 5.0f);
			md.add_box(Vector3( body_w * 0.28f, 0.095f, bz - 0.006f), Vector3(0.028f, 0.022f, 0.014f), taillight, 5.0f);
		}
	}

	return md.build_mesh();
}
