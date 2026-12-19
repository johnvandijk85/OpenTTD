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

inline Color MetroEmissiveAccent(const Color &c)
{
	/* Keep red line LEDs steady instead of triggering openttd_building_3d.gdshader's red beacon pulse (r>0.72 && g<0.35 && b<0.35) */
	if (c.r > 0.71f && c.g < 0.36f && c.b < 0.36f) {
		float s = 0.70f / c.r;
		return Color(0.70f, std::min(c.g * s * 1.15f, 0.34f), std::min(c.b * s * 1.15f, 0.34f), c.a);
	}
	return c;
}

inline float MetroLevelDepth(uint8_t level)
{
	return (level == 0) ? 1.35f : 2.65f;
}

/* Closed 4-face structural bar quad helper guaranteeing CW winding from every viewing angle */
inline void EmitMetroQuadBar(MeshData &out, const Vector3 &p0, const Vector3 &p1, const Vector3 &side_dir, const Vector3 &tang_dir,
	float half_rad, float half_thick, const Color &col, float mat_id, float detail_var)
{
	Vector3 delta = p1 - p0;
	if (delta.length_squared() < 1e-8f) return;
	Vector3 ax = delta.normalized();
	Vector3 n_in = tang_dir.cross(ax);
	if (n_in.length_squared() < 1e-6f) n_in = side_dir;
	else n_in.normalize();
	if (n_in.dot(side_dir) < 0.0f) n_in = -n_in;

	Vector3 r = n_in * half_rad;
	Vector3 t = tang_dir * half_thick;
	float len = delta.length();
	float w = half_rad * 2.0f;
	float d = half_thick * 2.0f;

	Vector3 a0 = p0 - r - t, b0 = p0 + r - t, c0 = p0 + r + t, d0 = p0 - r + t;
	Vector3 a1 = p1 - r - t, b1 = p1 + r - t, c1 = p1 + r + t, d1 = p1 - r + t;

	out.add_quad_facing(b0, c0, c1, b1, n_in, col, Vector2(0, 0), Vector2(d, 0), Vector2(d, len), Vector2(0, len), mat_id, detail_var);
	out.add_quad_facing(d0, a0, a1, d1, -n_in, ShadeCol(col, 0.84f), Vector2(0, 0), Vector2(d, 0), Vector2(d, len), Vector2(0, len), mat_id, detail_var);
	out.add_quad_facing(c0, d0, d1, c1, tang_dir, ShadeCol(col, 0.94f), Vector2(0, 0), Vector2(w, 0), Vector2(w, len), Vector2(0, len), mat_id, detail_var);
	out.add_quad_facing(a0, b0, b1, a1, -tang_dir, ShadeCol(col, 0.90f), Vector2(0, 0), Vector2(w, 0), Vector2(w, len), Vector2(0, len), mat_id, detail_var);
}

/* Open cutaway architectural tunnel rib: L-1 chamfered concrete box-portal vs L-2 circular deep-bore cast-iron ring */
inline void EmitMetroTunnelArchRib(MeshData &out, const Vector3 &base_p, const Vector3 &side, const Vector3 &tang,
	uint8_t lv, const Color &rib_col, const Color &led_col, bool with_led)
{
	const float half_w = 0.220f;
	const float rib_ht = 0.015f; // half thickness along track
	const float rib_hr = 0.017f; // half thickness radially
	float rib_mat = (lv == 0) ? 5.0f : 5.0f;
	float rib_det = (lv == 0) ? 0.22f : 0.72f;

	if (lv == 0) {
		/* Level -1 Shallow: crisp cut-and-cover concrete box frame with chamfered haunches (crown y=0.385 clears tallest train HVAC) */
		Vector3 lp0 = base_p - side * half_w + Vector3(0.0f, 0.035f, 0.0f);
		Vector3 lp1 = base_p - side * half_w + Vector3(0.0f, 0.275f, 0.0f);
		Vector3 lp2 = base_p - side * 0.145f + Vector3(0.0f, 0.380f, 0.0f);
		Vector3 rp0 = base_p + side * half_w + Vector3(0.0f, 0.035f, 0.0f);
		Vector3 rp1 = base_p + side * half_w + Vector3(0.0f, 0.275f, 0.0f);
		Vector3 rp2 = base_p + side * 0.145f + Vector3(0.0f, 0.380f, 0.0f);

		EmitMetroQuadBar(out, lp0, lp1, -side, tang, rib_hr, rib_ht, rib_col, rib_mat, rib_det);
		EmitMetroQuadBar(out, lp1, lp2, (-side + Vector3(0.0f, 1.0f, 0.0f)).normalized(), tang, rib_hr * 0.92f, rib_ht, ShadeCol(rib_col, 1.04f), rib_mat, rib_det);
		EmitMetroQuadBar(out, rp0, rp1, side, tang, rib_hr, rib_ht, rib_col, rib_mat, rib_det);
		EmitMetroQuadBar(out, rp1, rp2, (side + Vector3(0.0f, 1.0f, 0.0f)).normalized(), tang, rib_hr * 0.92f, rib_ht, ShadeCol(rib_col, 1.04f), rib_mat, rib_det);
		/* Open center slot between lp2 and rp2 keeps moving trains cleanly readable from overhead X-ray angles */
		if (with_led) {
			EmitMetroQuadBar(out, base_p - side * 0.188f + Vector3(0.0f, 0.285f, 0.0f),
				base_p - side * 0.148f + Vector3(0.0f, 0.352f, 0.0f), side, tang, 0.008f, 0.011f, led_col, 6.0f, 0.95f);
			EmitMetroQuadBar(out, base_p + side * 0.188f + Vector3(0.0f, 0.285f, 0.0f),
				base_p + side * 0.148f + Vector3(0.0f, 0.352f, 0.0f), -side, tang, 0.008f, 0.011f, led_col, 6.0f, 0.95f);
		}
	} else {
		/* Level -2 Deep Bore: segmented circular cast-iron tube liner ribs arching cleanly over the track */
		constexpr int kArchSegs = 6;
		const float cy = 0.200f;
		const float rx = 0.228f;
		const float ry = 0.195f;
		// Sweep side haunches up to 52 deg past vertical leaving subtle open viewing window at apex
		for (int side_sign = -1; side_sign <= 1; side_sign += 2) {
			float sgn = static_cast<float>(side_sign);
			float a_start = -0.30f; // lower wall anchor
			float a_end = 1.04f;    // upper shoulder (~60 deg)
			Vector3 prev_p = base_p + side * (sgn * rx * std::cos(a_start)) + Vector3(0.0f, std::max(0.035f, cy + ry * std::sin(a_start)), 0.0f);
			for (int k = 1; k <= kArchSegs / 2; k++) {
				float f = static_cast<float>(k) / static_cast<float>(kArchSegs / 2);
				float ang = a_start + (a_end - a_start) * f;
				Vector3 cur_p = base_p + side * (sgn * rx * std::cos(ang)) + Vector3(0.0f, cy + ry * std::sin(ang), 0.0f);
				Vector3 rad_out = (side * (sgn * std::cos(ang)) + Vector3(0.0f, std::sin(ang), 0.0f)).normalized();
				EmitMetroQuadBar(out, prev_p, cur_p, rad_out, tang, rib_hr * 1.08f, rib_ht * 1.15f,
					ShadeCol(rib_col, 0.94f + 0.08f * f), rib_mat, rib_det);
				prev_p = cur_p;
			}
			if (with_led) {
				Vector3 l0 = base_p + side * (sgn * 0.196f) + Vector3(0.0f, 0.255f, 0.0f);
				Vector3 l1 = base_p + side * (sgn * 0.168f) + Vector3(0.0f, 0.320f, 0.0f);
				EmitMetroQuadBar(out, l0, l1, side * (-sgn), tang, 0.008f, 0.011f, led_col, 6.0f, 0.95f);
			}
		}
	}
}

/* Single cross-tie sleeper embedded cleanly below rails */
inline void EmitMetroSleeper(MeshData &out, const Vector3 &p, const Vector3 &side, const Vector3 &tang, float half_w, float y_bot, float y_top, const Color &col)
{
	Vector3 p0 = p - side * half_w + Vector3(0.0f, 0.5f * (y_bot + y_top), 0.0f);
	Vector3 p1 = p + side * half_w + Vector3(0.0f, 0.5f * (y_bot + y_top), 0.0f);
	EmitMetroQuadBar(out, p0, p1, Vector3(0.0f, 1.0f, 0.0f), tang, 0.5f * (y_top - y_bot), 0.016f, col, 4.0f, 0.65f);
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

	Color stone(0.68f, 0.69f, 0.71f);
	Color stone_dark(0.46f, 0.48f, 0.51f);
	Color steel(0.16f, 0.19f, 0.24f);
	Color brushed(0.76f, 0.80f, 0.85f);
	Color glass(0.50f, 0.78f, 0.94f);
	Color stair_glow(1.0f, 0.80f, 0.46f);
	Color led_white(0.94f, 0.97f, 1.0f);
	Color badge = MetroCellAccentColor(primary);
	Color badge_emit = MetroEmissiveAccent(badge);

	/* Stepped dressed-stone plaza pad with low architectural curb lip */
	buildings.add_box(base + Vector3(0.0f, 0.015f, 0.0f), Vector3(0.305f, 0.030f, 0.305f), stone_dark, 7.0f, 0.2f);
	buildings.add_box(base + Vector3(0.0f, 0.034f, 0.0f), Vector3(0.285f, 0.020f, 0.285f), stone, 5.0f, 0.1f);

	/* Recessed stairwell cavern + descending stone treads (strictly above dark well floor y=0.055) + glowing underground landing */
	buildings.add_box(base + Vector3(0.02f, 0.044f, 0.0f), Vector3(0.195f, 0.022f, 0.168f), Color(0.09f, 0.10f, 0.12f), 5.0f, 0.2f);
	for (int s = 0; s < 4; s++) {
		float sf = static_cast<float>(s);
		float sx = 0.094f - sf * 0.026f;
		float sy = 0.057f - sf * 0.003f;
		buildings.add_box(base + Vector3(sx, sy, 0.0f), Vector3(0.022f, 0.012f, 0.148f),
			(s % 2 == 0) ? stone : ShadeCol(stone, 0.84f), 5.0f, 0.15f);
	}
	buildings.add_box(base + Vector3(-0.042f, 0.054f, 0.0f), Vector3(0.058f, 0.010f, 0.132f), stair_glow, 6.0f, 0.88f);

	/* Center escalator divider + brushed steel sloped handrails & low glazed balustrade guardrails */
	buildings.add_beam(base + Vector3(0.098f, 0.092f, 0.0f), base + Vector3(-0.055f, 0.056f, 0.0f), 0.010f, 0.010f, brushed, 5.0f, 0.85f);
	for (float z_sign : {-1.0f, 1.0f}) {
		float gz = z_sign * 0.082f;
		buildings.add_box(base + Vector3(0.02f, 0.072f, gz), Vector3(0.198f, 0.048f, 0.009f), glass, 6.0f, 0.18f);
		buildings.add_beam(base + Vector3(0.118f, 0.096f, gz), base + Vector3(-0.078f, 0.096f, gz), 0.013f, 0.008f, brushed, 5.0f, 0.85f);
		buildings.add_box(base + Vector3(0.02f, 0.047f, gz), Vector3(0.204f, 0.012f, 0.018f), steel, 5.0f, 0.80f);
	}
	buildings.add_box(base + Vector3(-0.078f, 0.072f, 0.0f), Vector3(0.010f, 0.048f, 0.172f), glass, 6.0f, 0.18f);
	buildings.add_box(base + Vector3(-0.078f, 0.099f, 0.0f), Vector3(0.014f, 0.009f, 0.176f), brushed, 5.0f, 0.85f);

	/* Sloped cantilevered steel & glass canopy with structural mullions & line-color fascia trim */
	for (float cx : {-0.100f, 0.100f}) {
		float col_h = (cx > 0.0f) ? 0.252f : 0.208f;
		for (float cz : {-0.092f, 0.092f}) {
			buildings.add_box(base + Vector3(cx, 0.048f, cz), Vector3(0.034f, 0.014f, 0.034f), brushed, 5.0f, 0.82f);
			buildings.add_box(base + Vector3(cx, 0.044f + col_h * 0.5f, cz), Vector3(0.022f, col_h, 0.022f), steel, 5.0f, 0.84f);
		}
	}
	Vector3 r_back = base + Vector3(-0.130f, 0.254f, 0.0f);
	Vector3 r_front = base + Vector3(0.132f, 0.298f, 0.0f);
	/* Perimeter steel frame + sloped glass skylight panes + transverse mullions */
	buildings.add_beam(r_back, r_front, 0.252f, 0.016f, glass, 6.0f, 0.16f);
	for (float mz : {-0.122f, -0.041f, 0.041f, 0.122f}) {
		buildings.add_beam(r_back + Vector3(0.0f, 0.002f, mz), r_front + Vector3(0.0f, 0.002f, mz),
			(std::abs(mz) > 0.10f) ? 0.018f : 0.009f, 0.022f, steel, 5.0f, 0.84f);
	}
	buildings.add_box(r_front + Vector3(0.006f, 0.014f, 0.0f), Vector3(0.022f, 0.028f, 0.268f), steel, 5.0f, 0.84f);
	buildings.add_box(r_back + Vector3(-0.004f, 0.012f, 0.0f), Vector3(0.018f, 0.024f, 0.266f), steel, 5.0f, 0.84f);

	/* Crisp enameled line-color fascia ribbon wrapping front brow + steady illuminated under-lip & side accent bars */
	buildings.add_box(r_front + Vector3(0.015f, 0.018f, 0.0f), Vector3(0.014f, 0.020f, 0.272f), badge, 5.0f, 0.78f);
	buildings.add_box(r_front + Vector3(0.016f, 0.002f, 0.0f), Vector3(0.012f, 0.010f, 0.256f), badge_emit, 6.0f, 0.92f);
	buildings.add_box(r_front + Vector3(0.012f, -0.008f, 0.0f), Vector3(0.012f, 0.008f, 0.220f), led_white, 6.0f, 0.95f);

	/* Iconic illuminated cylindrical 'M' Roundel transit totem pole (dual roundel if L-1 + L-2 interchange) */
	Vector3 pole_pos = base + Vector3(-0.114f, 0.040f, -0.114f);
	buildings.add_box(pole_pos + Vector3(0.0f, 0.015f, 0.0f), Vector3(0.048f, 0.030f, 0.048f), stone_dark, 5.0f, 0.2f);
	buildings.add_cylinder_h(pole_pos + Vector3(0.0f, 0.025f, 0.0f), pole_pos + Vector3(0.0f, 0.455f, 0.0f), 0.014f, 12, steel, 5.0f, 0.85f);

	Vector3 rc = pole_pos + Vector3(0.0f, 0.515f, 0.0f);
	/* Outer glowing colored roundel torus-disc + white porcelain center + dark anodized collar */
	Color rim_col = steel;
	buildings.add_cylinder_h(rc + Vector3(0.0f, 0.0f, -0.022f), rc + Vector3(0.0f, 0.0f, 0.022f), 0.088f, 14, rim_col, 5.0f, 0.85f, &rim_col, 5.0f, 0.85f);
	buildings.add_cylinder_h(rc + Vector3(0.0f, 0.0f, -0.025f), rc + Vector3(0.0f, 0.0f, 0.025f), 0.080f, 14, badge_emit, 6.0f, 0.92f, &badge_emit, 6.0f, 0.92f);
	Color disc_white(0.96f, 0.98f, 1.0f);
	buildings.add_cylinder_h(rc + Vector3(0.0f, 0.0f, -0.029f), rc + Vector3(0.0f, 0.0f, 0.029f), 0.056f, 14, disc_white, 6.0f, 0.95f, &disc_white, 6.0f, 0.95f);

	/* Crisp architectural crossbar + real diagonal-V 'M' glyph protruding cleanly beyond crossbar on both front & back */
	buildings.add_box(rc + Vector3(0.0f, -0.002f, 0.0f), Vector3(0.184f, 0.024f, 0.062f), steel, 5.0f, 0.84f);
	buildings.add_box(rc + Vector3(0.0f, -0.002f, 0.0f), Vector3(0.168f, 0.011f, 0.065f), badge_emit, 6.0f, 0.92f);
	buildings.add_box(rc + Vector3(-0.028f, 0.002f, 0.0f), Vector3(0.014f, 0.064f, 0.069f), steel, 5.0f, 0.86f);
	buildings.add_box(rc + Vector3( 0.028f, 0.002f, 0.0f), Vector3(0.014f, 0.064f, 0.069f), steel, 5.0f, 0.86f);
	buildings.add_beam(rc + Vector3(-0.028f, 0.022f, 0.0f), rc + Vector3(0.0f, -0.014f, 0.0f), 0.069f, 0.011f, steel, 5.0f, 0.86f);
	buildings.add_beam(rc + Vector3( 0.028f, 0.022f, 0.0f), rc + Vector3(0.0f, -0.014f, 0.0f), 0.069f, 0.011f, steel, 5.0f, 0.86f);

	if (td.metro[0].has_interchange_shaft) {
		Color badge2 = MetroCellAccentColor(td.metro[1]);
		Color badge2_emit = MetroEmissiveAccent(badge2);
		Vector3 rc2 = pole_pos + Vector3(0.0f, 0.375f, 0.0f);
		buildings.add_cylinder_h(rc2 + Vector3(0.0f, 0.0f, -0.020f), rc2 + Vector3(0.0f, 0.0f, 0.020f), 0.056f, 12, badge2_emit, 6.0f, 0.92f, &badge2_emit, 6.0f, 0.92f);
		buildings.add_cylinder_h(rc2 + Vector3(0.0f, 0.0f, -0.024f), rc2 + Vector3(0.0f, 0.0f, 0.024f), 0.036f, 12, disc_white, 6.0f, 0.95f, &disc_white, 6.0f, 0.95f);
		buildings.add_box(rc2, Vector3(0.118f, 0.017f, 0.054f), steel, 5.0f, 0.84f);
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

	Color concrete_dark(0.24f, 0.27f, 0.32f);
	Color concrete_wall_l1(0.49f, 0.53f, 0.59f);
	Color cast_iron_l2(0.34f, 0.39f, 0.48f);
	Color conduit_col(0.18f, 0.20f, 0.24f);
	Color ballast(0.17f, 0.19f, 0.23f);
	Color sleeper_col(0.29f, 0.26f, 0.23f);
	Color rail_steel(0.86f, 0.90f, 0.95f);
	Color third_rail(0.96f, 0.78f, 0.16f);
	Color safety_yellow(0.98f, 0.82f, 0.14f);
	Color safety_white(0.95f, 0.96f, 0.98f);
	Color glass_col(0.48f, 0.78f, 0.94f);
	Color steel_trim(0.20f, 0.23f, 0.28f);
	Color brushed_steel(0.76f, 0.80f, 0.86f);
	Color led_cool(0.90f, 0.96f, 1.0f);
	Color led_warm(1.0f, 0.91f, 0.76f);

	for (uint8_t lv = 0; lv < 2; lv++) {
		const Godot3DMetroCellData &mc = td.metro[lv];
		if (mc.kind == 0 && mc.track_bits == 0) continue;

		MeshData &out = (lv == 0) ? m_l1 : m_l2;
		Color accent = MetroCellAccentColor(mc);
		Color accent_emit = MetroEmissiveAccent(accent);
		Color wall_col = (lv == 0) ? concrete_wall_l1 : cast_iron_l2;
		Color led_col = (lv == 0) ? led_cool : led_warm;
		Color platform_col = (lv == 0) ? Color(0.84f, 0.82f, 0.77f) : Color(0.74f, 0.78f, 0.84f);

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
			std::vector<Vector3> pts, sides, rail_l, rail_r, rail_3, wl, wr, tr_l, tr_r;
			Vector3 svec(us, 0.0f, vs);
			Vector3 tvec(ud, 0.0f, vd);
			for (int i = 0; i <= kSteps; i++) {
				float f = static_cast<float>(i) / static_cast<float>(kSteps);
				float cu = 0.5f + ud * (f - 0.5f);
				float cv = 0.5f + vd * (f - 0.5f);
				pts.push_back(pt_ramp(cu, cv, ud, vd, d_a, d_b, 0.0f));
				sides.push_back(svec);
				rail_l.push_back(pts.back() - svec * 0.085f);
				rail_r.push_back(pts.back() + svec * 0.085f);
				rail_3.push_back(pts.back() + svec * 0.145f);
				wl.push_back(pts.back() - svec * 0.23f);
				wr.push_back(pts.back() + svec * 0.23f);
				tr_l.push_back(pts.back() - svec * 0.202f);
				tr_r.push_back(pts.back() + svec * 0.202f);
			}
			AddExtrudedRibbon(out, pts, sides, 0.25f, 0.25f, -0.05f, 0.04f, concrete_dark, wall_col, 5.0f, 0.2f, false, false);
			for (int i = 1; i < kSteps; i++) {
				EmitMetroSleeper(out, pts[i], svec, tvec, 0.135f, 0.036f, 0.048f, sleeper_col);
			}
			AddExtrudedRibbon(out, rail_l, sides, 0.015f, 0.012f, 0.04f, 0.075f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.85f);
			AddExtrudedRibbon(out, rail_r, sides, 0.015f, 0.012f, 0.04f, 0.075f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.85f);
			AddExtrudedRibbon(out, rail_3, sides, 0.012f, 0.010f, 0.04f, 0.068f, third_rail, ShadeCol(third_rail, 0.88f), 6.0f, 0.6f);

			/* Sloped concrete trough walls, cable trays, true enamel fascia & steady LED rim */
			AddExtrudedRibbon(out, wl, sides, 0.032f, 0.032f, 0.03f, 0.26f, wall_col, concrete_dark, 5.0f, 0.2f);
			AddExtrudedRibbon(out, wr, sides, 0.032f, 0.032f, 0.03f, 0.26f, wall_col, concrete_dark, 5.0f, 0.2f);
			AddExtrudedRibbon(out, tr_l, sides, 0.011f, 0.011f, 0.19f, 0.215f, conduit_col, conduit_col, 5.0f, 0.80f);
			AddExtrudedRibbon(out, tr_r, sides, 0.011f, 0.011f, 0.19f, 0.215f, conduit_col, conduit_col, 5.0f, 0.80f);
			AddExtrudedRibbon(out, wl, sides, 0.025f, 0.025f, 0.25f, 0.285f, accent, ShadeCol(accent, 0.90f), 5.0f, 0.78f);
			AddExtrudedRibbon(out, wr, sides, 0.025f, 0.025f, 0.25f, 0.285f, accent, ShadeCol(accent, 0.90f), 5.0f, 0.78f);
			AddExtrudedRibbon(out, wl, sides, 0.018f, 0.018f, 0.285f, 0.312f, accent_emit, accent_emit, 6.0f, 0.92f);
			AddExtrudedRibbon(out, wr, sides, 0.018f, 0.018f, 0.285f, 0.312f, accent_emit, accent_emit, 6.0f, 0.92f);

			/* Structural portal ribs spanning the descent */
			for (int i : {1, 3, 5}) {
				EmitMetroTunnelArchRib(out, pts[i], svec, tvec, (mc.kind == 4) ? 0 : 1, wall_col, led_col, (i == 3));
			}
			continue;
		}

		/* 2. Underground Station Cavern */
		if (mc.kind == 2) {
			bool along_x = (mc.dir == 0);
			auto st_box = [&](float along, float across, float dy, float s_along, float s_y, float s_across, const Color &col, float mat_id = 5.0f, float det = 0.2f) {
				if (along_x) {
					emit_box_rel(along, across, dy, Vector3(s_along, s_y, s_across), col, mat_id, det);
				} else {
					emit_box_rel(across, along, dy, Vector3(s_across, s_y, s_along), col, mat_id, det);
				}
			};
			auto st_pt = [&](float along, float across, float dy) -> Vector3 {
				return along_x ? pt_uv(lv, along, across, dy) : pt_uv(lv, across, along, dy);
			};

			// Cavern structural floor slab & dark ballast trough + central drain
			st_box(0.5f, 0.5f, 0.0f, 0.98f, 0.07f, 0.98f, concrete_dark, 5.0f, 0.2f);
			st_box(0.5f, 0.50f, 0.048f, 0.98f, 0.028f, 0.34f, ballast, 5.0f, 0.2f);
			st_box(0.5f, 0.50f, 0.061f, 0.98f, 0.008f, 0.042f, Color(0.11f, 0.12f, 0.15f), 5.0f, 0.2f);
			for (int k = 0; k < 5; k++) {
				float al = 0.10f + 0.20f * static_cast<float>(k);
				st_box(al, 0.50f, 0.064f, 0.036f, 0.012f, 0.28f, sleeper_col, 4.0f, 0.65f);
			}
			// Twin running rails (exact ±0.085 offset) & golden third rail (+0.145)
			st_box(0.5f, 0.415f, 0.075f, 0.98f, 0.030f, 0.024f, rail_steel, 5.0f, 0.85f);
			st_box(0.5f, 0.585f, 0.075f, 0.98f, 0.030f, 0.024f, rail_steel, 5.0f, 0.85f);
			st_box(0.5f, 0.645f, 0.070f, 0.98f, 0.022f, 0.019f, third_rail, 6.0f, 0.6f);

			/* Symmetric twin platforms with overhanging nosing, tactile edge strips, glass balustrades, benches & canopy LEDs */
			for (float side_sign : {-1.0f, 1.0f}) {
				float plat_c = 0.50f + side_sign * 0.320f;      // 0.18 / 0.82
				float edge_inner = 0.50f + side_sign * 0.173f;  // 0.327 / 0.673 (boarding gap accent)
				float tactile_c = 0.50f + side_sign * 0.205f;   // 0.295 / 0.705 (zero overlap with coping)
				float coping_c = 0.50f + side_sign * 0.175f;    // 0.325 / 0.675
				float wall_c = 0.50f + side_sign * 0.460f;      // 0.04 / 0.96
				float bench_c = 0.50f + side_sign * 0.390f;     // 0.11 / 0.89
				float rail_c = 0.50f + side_sign * 0.176f;      // balustrade sits cleanly along platform lip
				float led_c = 0.50f + side_sign * 0.315f;       // overhead LED center

				// Dark recessed under-platform kick wall + polished terrazzo deck
				st_box(0.5f, plat_c + side_sign * 0.010f, 0.095f, 0.96f, 0.125f, 0.285f, ShadeCol(concrete_dark, 0.82f), 5.0f, 0.2f);
				st_box(0.5f, plat_c, 0.168f, 0.96f, 0.044f, 0.308f, platform_col, 5.0f, 0.18f);

				// Crisp white ceramic edge coping + tactile yellow/white alternating warning blister strip
				st_box(0.5f, coping_c, 0.193f, 0.96f, 0.012f, 0.018f, safety_white, 5.0f, 0.2f);
				st_box(0.5f, tactile_c, 0.193f, 0.96f, 0.012f, 0.030f, safety_yellow, 6.0f, 0.68f);
				for (int t = 0; t < 6; t++) {
					float ta = 0.08f + 0.168f * static_cast<float>(t);
					st_box(ta, tactile_c, 0.199f, 0.080f, 0.005f, 0.020f, safety_white, 5.0f, 0.2f);
				}

				// Sleek low glass balustrade dividers flanking wide central boarding gap (0.28..0.72)
				for (float seg_a : {0.14f, 0.86f}) {
					st_box(seg_a, rail_c, 0.205f, 0.220f, 0.014f, 0.018f, steel_trim, 5.0f, 0.82f);
					st_box(seg_a, rail_c, 0.244f, 0.204f, 0.068f, 0.008f, glass_col, 6.0f, 0.18f);
					st_box(seg_a, rail_c, 0.281f, 0.224f, 0.010f, 0.016f, brushed_steel, 5.0f, 0.86f);
					st_box(seg_a - 0.105f, rail_c, 0.242f, 0.012f, 0.080f, 0.014f, brushed_steel, 5.0f, 0.86f);
					st_box(seg_a + 0.105f, rail_c, 0.242f, 0.012f, 0.080f, 0.014f, brushed_steel, 5.0f, 0.86f);
				}
				// Illuminated boarding-gap edge indicator strip proud of coping
				st_box(0.5f, edge_inner, 0.198f, 0.34f, 0.006f, 0.012f, accent_emit, 6.0f, 0.90f);

				// Ceramic cavern outer walls + dark stone dado base + vertical expansion pilasters
				Color ceramic_wall = (lv == 0) ? Color(0.82f, 0.84f, 0.88f) : Color(0.70f, 0.75f, 0.82f);
				st_box(0.5f, wall_c, 0.295f, 0.96f, 0.365f, 0.056f, ceramic_wall, 5.0f, 0.15f);
				st_box(0.5f, wall_c - side_sign * 0.006f, 0.145f, 0.96f, 0.095f, 0.054f, ShadeCol(concrete_dark, 1.15f), 5.0f, 0.2f);
				for (float pa : {0.06f, 0.50f, 0.94f}) {
					st_box(pa, wall_c - side_sign * 0.018f, 0.320f, 0.032f, 0.385f, 0.028f, steel_trim, 5.0f, 0.82f);
				}

				// Line-color enamel fascia ribbon + steady luminous top LED accent bar + mini wall roundel plaque
				st_box(0.5f, wall_c - side_sign * 0.010f, 0.365f, 0.96f, 0.064f, 0.054f, accent, 5.0f, 0.78f);
				st_box(0.5f, wall_c - side_sign * 0.016f, 0.404f, 0.96f, 0.018f, 0.044f, accent_emit, 6.0f, 0.92f);
				// Nameplate backing on wall between pilasters
				st_box(0.28f, wall_c - side_sign * 0.030f, 0.292f, 0.20f, 0.052f, 0.012f, safety_white, 5.0f, 0.2f);
				st_box(0.28f, wall_c - side_sign * 0.034f, 0.292f, 0.16f, 0.016f, 0.012f, accent, 5.0f, 0.78f);

				// Slatted timber platform bench on slim steel legs
				st_box(0.72f, bench_c, 0.214f, 0.22f, 0.014f, 0.058f, Color(0.58f, 0.42f, 0.26f), 4.0f, 0.75f);
				st_box(0.64f, bench_c, 0.200f, 0.016f, 0.022f, 0.046f, steel_trim, 5.0f, 0.84f);
				st_box(0.80f, bench_c, 0.200f, 0.016f, 0.022f, 0.046f, steel_trim, 5.0f, 0.84f);

				// Side cable raceway conduit beneath canopy + cantilevered acoustic baffle fins (leaving center track OPEN!)
				st_box(0.5f, wall_c - side_sign * 0.030f, 0.456f, 0.96f, 0.022f, 0.024f, conduit_col, 5.0f, 0.80f);
				for (float fa : {0.06f, 0.50f, 0.94f}) {
					Vector3 fin_out = st_pt(fa, wall_c - side_sign * 0.01f, 0.495f);
					Vector3 fin_in = st_pt(fa, 0.50f + side_sign * 0.20f, 0.495f);
					out.add_beam(fin_out, fin_in, 0.028f, 0.024f, steel_trim, 5.0f, 0.82f);
				}

				// Suspended linear overhead LED light bar (cool white L-1 / warm white L-2)
				st_box(0.5f, led_c, 0.486f, 0.78f, 0.016f, 0.062f, steel_trim, 5.0f, 0.84f);
				st_box(0.5f, led_c, 0.474f, 0.74f, 0.014f, 0.044f, led_col, 6.0f, 0.95f);
			}

			/* Vertical illuminated interchange transfer shaft between L-1 and L-2 (opaque shader: luminous core + external mullions) */
			if (lv == 0 && mc.has_interchange_shaft) {
				Color accent2 = MetroCellAccentColor(td.metro[1]);
				emit_box_rel(0.14f, 0.14f, -0.58f, Vector3(0.142f, 1.30f, 0.142f), Color(0.46f, 0.82f, 0.98f), 6.0f, 0.82f);
				for (float ox : {-0.074f, 0.074f}) {
					for (float oz : {-0.074f, 0.074f}) {
						emit_box_rel(0.14f + ox, 0.14f + oz, -0.58f, Vector3(0.018f, 1.33f, 0.018f), steel_trim, 5.0f, 0.85f);
					}
				}
				for (float my : {-0.26f, -0.90f}) {
					emit_box_rel(0.14f, 0.14f, my, Vector3(0.172f, 0.022f, 0.172f), steel_trim, 5.0f, 0.84f);
				}
				emit_box_rel(0.14f, 0.14f, 0.06f, Vector3(0.215f, 0.055f, 0.215f), accent_emit, 6.0f, 0.92f);
				emit_box_rel(0.14f, 0.14f, -0.58f, Vector3(0.220f, 0.090f, 0.220f), safety_yellow, 6.0f, 0.90f);
				emit_box_rel(0.14f, 0.14f, -1.21f, Vector3(0.215f, 0.055f, 0.215f), MetroEmissiveAccent(accent2), 6.0f, 0.92f);
			}
			continue;
		}

		/* 3. Underground Maintenance Depot (oriented cutaway inspection shed with pit & overhead power rail) */
		if (mc.kind == 3) {
			static constexpr float kDx[4] = {-1.0f, 0.0f, 1.0f, 0.0f};
			static constexpr float kDz[4] = {0.0f, 1.0f, 0.0f, -1.0f};
			uint8_t d = mc.dir & 3U;
			float ud = kDx[d];
			float vd = kDz[d];
			float us = -vd;
			float vs = ud;
			bool along_x = (std::abs(ud) > 0.5f);

			auto dep_box = [&](float fwd, float right, float dy, float s_fwd, float s_y, float s_right,
				const Color &col, float mat_id = 5.0f, float det = 0.2f) {
				float u = 0.5f + ud * fwd + us * right;
				float v = 0.5f + vd * fwd + vs * right;
				Vector3 sz = along_x ? Vector3(s_fwd, s_y, s_right) : Vector3(s_right, s_y, s_fwd);
				emit_box_rel(u, v, dy, sz, col, mat_id, det);
			};
			auto dep_pt = [&](float fwd, float right, float dy) -> Vector3 {
				return pt_uv(lv, 0.5f + ud * fwd + us * right, 0.5f + vd * fwd + vs * right, dy);
			};

			Color depot_amber(0.92f, 0.56f, 0.14f);
			Color pit_dark(0.08f, 0.09f, 0.11f);
			Color shed_wall(0.36f, 0.40f, 0.46f);
			Color pit_glow(1.0f, 0.78f, 0.36f);

			/* Split concrete bay floor around central recessed inspection work-pit */
			dep_box(0.0f, 0.0f, -0.045f, 0.92f, 0.032f, 0.92f, pit_dark, 5.0f, 0.2f);
			dep_box(0.0f, -0.27f, 0.01f, 0.92f, 0.08f, 0.38f, concrete_dark, 5.0f, 0.2f);
			dep_box(0.0f,  0.27f, 0.01f, 0.92f, 0.08f, 0.38f, concrete_dark, 5.0f, 0.2f);
			dep_box(-0.40f, 0.0f, 0.01f, 0.12f, 0.08f, 0.24f, concrete_dark, 5.0f, 0.2f);
			/* Work-pit glowing amber strip lights recessed inside pit side curbs */
			dep_box(0.04f, -0.072f, 0.008f, 0.68f, 0.016f, 0.014f, pit_glow, 6.0f, 0.90f);
			dep_box(0.04f,  0.072f, 0.008f, 0.68f, 0.016f, 0.014f, pit_glow, 6.0f, 0.90f);
			/* Yellow painted service walkway hazard stripes flanking inspection pit */
			dep_box(0.04f, -0.155f, 0.052f, 0.76f, 0.008f, 0.032f, safety_yellow, 6.0f, 0.65f);
			dep_box(0.04f,  0.155f, 0.052f, 0.76f, 0.008f, 0.032f, safety_yellow, 6.0f, 0.65f);

			/* Running rails spanning over the inspection pit + truncated power rail + end buffer stop */
			dep_box(0.08f, -0.085f, 0.068f, 0.84f, 0.028f, 0.022f, rail_steel, 5.0f, 0.85f);
			dep_box(0.08f,  0.085f, 0.068f, 0.84f, 0.028f, 0.022f, rail_steel, 5.0f, 0.85f);
			dep_box(0.24f,  0.140f, 0.064f, 0.50f, 0.022f, 0.018f, third_rail, 6.0f, 0.6f);
			dep_box(-0.34f, 0.0f, 0.115f, 0.055f, 0.105f, 0.24f, Color(0.88f, 0.20f, 0.18f), 5.0f, 0.78f);
			dep_box(-0.31f, 0.0f, 0.115f, 0.018f, 0.045f, 0.20f, safety_yellow, 5.0f, 0.78f);

			/* Side walls, back wall & interior workshop cabinets/workbench */
			dep_box(-0.42f, 0.0f, 0.26f, 0.06f, 0.44f, 0.88f, shed_wall, 5.0f, 0.2f);
			dep_box(0.0f, -0.42f, 0.26f, 0.86f, 0.44f, 0.06f, shed_wall, 5.0f, 0.2f);
			dep_box(0.0f,  0.42f, 0.26f, 0.86f, 0.44f, 0.06f, shed_wall, 5.0f, 0.2f);
			/* Structural exterior/interior vertical steel ribs */
			for (float rf : {-0.38f, 0.0f, 0.38f}) {
				dep_box(rf, -0.415f, 0.26f, 0.036f, 0.46f, 0.080f, steel_trim, 5.0f, 0.84f);
				dep_box(rf,  0.415f, 0.26f, 0.036f, 0.46f, 0.080f, steel_trim, 5.0f, 0.84f);
			}
			/* Workshop tool chest (red), workbench (timber) & electrical panel */
			dep_box(-0.18f, -0.32f, 0.115f, 0.22f, 0.13f, 0.10f, Color(0.76f, 0.18f, 0.16f), 5.0f, 0.78f);
			dep_box( 0.12f, -0.32f, 0.105f, 0.20f, 0.10f, 0.10f, Color(0.54f, 0.40f, 0.24f), 4.0f, 0.70f);
			dep_box(-0.08f,  0.33f, 0.160f, 0.18f, 0.22f, 0.08f, Color(0.24f, 0.44f, 0.68f), 5.0f, 0.80f);

			/* Overhead maintenance power rail / crane busbar along inner bay edge with insulated orange hangers */
			out.add_beam(dep_pt(-0.34f, 0.21f, 0.40f), dep_pt(0.36f, 0.21f, 0.40f), 0.024f, 0.026f, brushed_steel, 5.0f, 0.86f);
			out.add_beam(dep_pt(-0.34f, 0.21f, 0.376f), dep_pt(0.36f, 0.21f, 0.376f), 0.012f, 0.012f, third_rail, 6.0f, 0.65f);
			for (float hf : {-0.24f, 0.04f, 0.30f}) {
				dep_box(hf, 0.21f, 0.435f, 0.024f, 0.055f, 0.032f, depot_amber, 5.0f, 0.80f);
			}

			/* Open front portal with steel jambs, rolled-up shutter drum, amber header & safety bollards */
			dep_box(0.42f, -0.30f, 0.22f, 0.06f, 0.36f, 0.18f, shed_wall, 5.0f, 0.2f);
			dep_box(0.42f,  0.30f, 0.22f, 0.06f, 0.36f, 0.18f, shed_wall, 5.0f, 0.2f);
			dep_box(0.43f,  0.0f, 0.415f, 0.07f, 0.08f, 0.88f, depot_amber, 5.0f, 0.80f);
			dep_box(0.38f,  0.0f, 0.372f, 0.055f, 0.052f, 0.44f, brushed_steel, 5.0f, 0.85f);
			dep_box(0.45f, -0.24f, 0.095f, 0.030f, 0.11f, 0.030f, safety_yellow, 5.0f, 0.80f);
			dep_box(0.45f,  0.24f, 0.095f, 0.030f, 0.11f, 0.030f, safety_yellow, 5.0f, 0.80f);

			/* Iconic amber parapet cutaway skylight roof (clickable landmark + exposes glowing interior bay!) */
			dep_box(-0.42f, 0.0f, 0.50f, 0.12f, 0.06f, 0.90f, depot_amber, 5.0f, 0.80f);
			dep_box( 0.42f, 0.0f, 0.50f, 0.12f, 0.06f, 0.90f, depot_amber, 5.0f, 0.80f);
			dep_box(0.0f, -0.40f, 0.50f, 0.76f, 0.06f, 0.12f, depot_amber, 5.0f, 0.80f);
			dep_box(0.0f,  0.40f, 0.50f, 0.76f, 0.06f, 0.12f, depot_amber, 5.0f, 0.80f);
			/* Cutaway roof opening (opaque shader: side louver glazing wings leave center bay OPEN so pit & rails read crisply!) */
			dep_box(0.0f, -0.29f, 0.50f, 0.72f, 0.018f, 0.12f, glass_col, 6.0f, 0.18f);
			dep_box(0.0f,  0.29f, 0.50f, 0.72f, 0.018f, 0.12f, glass_col, 6.0f, 0.18f);
			for (float tf : {-0.14f, 0.14f}) {
				dep_box(tf, 0.0f, 0.505f, 0.036f, 0.036f, 0.74f, steel_trim, 5.0f, 0.84f);
				dep_box(tf, 0.0f, 0.525f, 0.020f, 0.012f, 0.58f, led_cool, 6.0f, 0.95f);
			}
			dep_box(0.42f, 0.0f, 0.548f, 0.16f, 0.036f, 0.36f, pit_glow, 6.0f, 0.94f);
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
			std::vector<Vector3> pts, sides, tangs, wl, wr, rl, rr, r3, tr_l, tr_r;
			for (int i = 0; i <= kSegs; i++) {
				float ang = a0 + (a1 - a0) * (static_cast<float>(i) / static_cast<float>(kSegs));
				Vector3 p = pt_uv(lv, cu + std::cos(ang) * 0.5f, cv + std::sin(ang) * 0.5f, 0.0f);
				Vector3 tang(-std::sin(ang), 0.0f, std::cos(ang));
				tang.normalize();
				Vector3 s = tang.cross(Vector3(0, 1, 0)).normalized();
				pts.push_back(p);
				sides.push_back(s);
				tangs.push_back(tang);
				wl.push_back(p - s * 0.22f);
				wr.push_back(p + s * 0.22f);
				rl.push_back(p - s * 0.085f);
				rr.push_back(p + s * 0.085f);
				r3.push_back(p + s * 0.14f);
				tr_l.push_back(p - s * 0.196f);
				tr_r.push_back(p + s * 0.196f);
			}
			AddExtrudedRibbon(out, pts, sides, 0.25f, 0.25f, -0.04f, 0.04f, concrete_dark, wall_col, 5.0f, 0.2f);
			for (int i = 1; i < kSegs; i += 2) {
				EmitMetroSleeper(out, pts[i], sides[i], tangs[i], 0.135f, 0.036f, 0.048f, sleeper_col);
			}
			AddExtrudedRibbon(out, wl, sides, 0.032f, 0.032f, 0.03f, 0.24f, wall_col, concrete_dark, 5.0f, (lv == 0) ? 0.2f : 0.72f);
			AddExtrudedRibbon(out, wr, sides, 0.032f, 0.032f, 0.03f, 0.24f, wall_col, concrete_dark, 5.0f, (lv == 0) ? 0.2f : 0.72f);
			/* Subtle side cable trays along curve shoulders */
			AddExtrudedRibbon(out, tr_l, sides, 0.010f, 0.010f, 0.185f, 0.208f, conduit_col, conduit_col, 5.0f, 0.80f);
			AddExtrudedRibbon(out, tr_r, sides, 0.010f, 0.010f, 0.185f, 0.208f, conduit_col, conduit_col, 5.0f, 0.80f);
			/* True enamel line band + steady LED top guide ribbon */
			AddExtrudedRibbon(out, wl, sides, 0.025f, 0.025f, 0.23f, 0.258f, accent, ShadeCol(accent, 0.90f), 5.0f, 0.78f);
			AddExtrudedRibbon(out, wr, sides, 0.025f, 0.025f, 0.23f, 0.258f, accent, ShadeCol(accent, 0.90f), 5.0f, 0.78f);
			AddExtrudedRibbon(out, wl, sides, 0.018f, 0.018f, 0.258f, 0.280f, accent_emit, accent_emit, 6.0f, 0.92f);
			AddExtrudedRibbon(out, wr, sides, 0.018f, 0.018f, 0.258f, 0.280f, accent_emit, accent_emit, 6.0f, 0.92f);
			AddExtrudedRibbon(out, rl, sides, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.85f);
			AddExtrudedRibbon(out, rr, sides, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.85f);
			AddExtrudedRibbon(out, r3, sides, 0.011f, 0.009f, 0.04f, 0.065f, third_rail, third_rail, 6.0f, 0.6f);

			/* Periodic open arch ribs along curves (zero train occlusion) */
			for (int i : {2, 6}) {
				EmitMetroTunnelArchRib(out, pts[i], sides[i], tangs[i], lv, wall_col, led_col, (i == 2));
			}
		} else {
			auto emit_tun_span = [&](float u0, float v0, float u1, float v1, const Vector3 &s) {
				float um = 0.5f * (u0 + u1);
				float vm = 0.5f * (v0 + v1);
				std::vector<Vector3> pts = {pt_uv(lv, u0, v0, 0.0f), pt_uv(lv, um, vm, 0.0f), pt_uv(lv, u1, v1, 0.0f)};
				std::vector<Vector3> ss = {s, s, s};
				std::vector<Vector3> wl = {pts[0] - s * 0.22f, pts[1] - s * 0.22f, pts[2] - s * 0.22f};
				std::vector<Vector3> wr = {pts[0] + s * 0.22f, pts[1] + s * 0.22f, pts[2] + s * 0.22f};
				std::vector<Vector3> tr_l = {pts[0] - s * 0.196f, pts[1] - s * 0.196f, pts[2] - s * 0.196f};
				std::vector<Vector3> tr_r = {pts[0] + s * 0.196f, pts[1] + s * 0.196f, pts[2] + s * 0.196f};
				std::vector<Vector3> rl = {pts[0] - s * 0.085f, pts[1] - s * 0.085f, pts[2] - s * 0.085f};
				std::vector<Vector3> rr = {pts[0] + s * 0.085f, pts[1] + s * 0.085f, pts[2] + s * 0.085f};
				std::vector<Vector3> r3 = {pts[0] + s * 0.14f, pts[1] + s * 0.14f, pts[2] + s * 0.14f};
				Vector3 tang = pts[2] - pts[0];
				float span_len = tang.length();
				if (span_len > 1e-4f) tang /= span_len;
				else tang = Vector3(1.0f, 0.0f, 0.0f);

				AddExtrudedRibbon(out, pts, ss, 0.24f, 0.24f, -0.04f, 0.04f, concrete_dark, wall_col, 5.0f, 0.2f);
				int n_slp = std::max(2, static_cast<int>(span_len * 5.0f));
				for (int k = 1; k < n_slp; k++) {
					float f = static_cast<float>(k) / static_cast<float>(n_slp);
					Vector3 sp = pts[0] * (1.0f - f) + pts[2] * f;
					EmitMetroSleeper(out, sp, s, tang, 0.135f, 0.036f, 0.048f, sleeper_col);
				}
				if (m_cnt <= 2) {
					AddExtrudedRibbon(out, wl, ss, 0.030f, 0.030f, 0.03f, 0.24f, wall_col, concrete_dark, 5.0f, (lv == 0) ? 0.2f : 0.72f);
					AddExtrudedRibbon(out, wr, ss, 0.030f, 0.030f, 0.03f, 0.24f, wall_col, concrete_dark, 5.0f, (lv == 0) ? 0.2f : 0.72f);
					AddExtrudedRibbon(out, tr_l, ss, 0.010f, 0.010f, 0.185f, 0.208f, conduit_col, conduit_col, 5.0f, 0.80f);
					AddExtrudedRibbon(out, tr_r, ss, 0.010f, 0.010f, 0.185f, 0.208f, conduit_col, conduit_col, 5.0f, 0.80f);
					AddExtrudedRibbon(out, wl, ss, 0.025f, 0.025f, 0.23f, 0.258f, accent, ShadeCol(accent, 0.90f), 5.0f, 0.78f);
					AddExtrudedRibbon(out, wr, ss, 0.025f, 0.025f, 0.23f, 0.258f, accent, ShadeCol(accent, 0.90f), 5.0f, 0.78f);
					AddExtrudedRibbon(out, wl, ss, 0.018f, 0.018f, 0.258f, 0.280f, accent_emit, accent_emit, 6.0f, 0.92f);
					AddExtrudedRibbon(out, wr, ss, 0.018f, 0.018f, 0.258f, 0.280f, accent_emit, accent_emit, 6.0f, 0.92f);

					/* Open structural tunnel bore ribs with subtle ceiling LED strips */
					if (span_len >= 0.75f) {
						EmitMetroTunnelArchRib(out, pts[0] * 0.75f + pts[2] * 0.25f, s, tang, lv, wall_col, led_col, false);
						EmitMetroTunnelArchRib(out, pts[0] * 0.25f + pts[2] * 0.75f, s, tang, lv, wall_col, led_col, true);
					} else if (span_len >= 0.40f) {
						EmitMetroTunnelArchRib(out, pts[1], s, tang, lv, wall_col, led_col, true);
					}
				}
				AddExtrudedRibbon(out, rl, ss, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.85f);
				AddExtrudedRibbon(out, rr, ss, 0.015f, 0.012f, 0.04f, 0.072f, rail_steel, ShadeCol(rail_steel, 0.88f), 5.0f, 0.85f);
				AddExtrudedRibbon(out, r3, ss, 0.011f, 0.009f, 0.04f, 0.065f, third_rail, third_rail, 6.0f, 0.6f);
			};

			if (m_cnt >= 3) {
				/* Junction cavern floor pad + plinth-collared corner pillars + overhead steel lintel portal beams */
				emit_box_rel(0.5f, 0.5f, 0.0f, Vector3(0.58f, 0.08f, 0.58f), concrete_dark, 5.0f, 0.2f);
				for (float cx : {0.22f, 0.78f}) {
					for (float cz : {0.22f, 0.78f}) {
						emit_box_rel(cx, cz, 0.055f, Vector3(0.11f, 0.04f, 0.11f), concrete_dark, 5.0f, 0.2f);
						emit_box_rel(cx, cz, 0.195f, Vector3(0.082f, 0.26f, 0.082f), wall_col, 5.0f, (lv == 0) ? 0.2f : 0.72f);
						emit_box_rel(cx, cz, 0.305f, Vector3(0.092f, 0.026f, 0.092f), accent, 5.0f, 0.78f);
						emit_box_rel(cx, cz, 0.332f, Vector3(0.096f, 0.028f, 0.096f), accent_emit, 6.0f, 0.92f);
					}
				}
				/* High steel junction lintel ring at y=0.355 (clears tallest train HVAC y=0.305) */
				out.add_beam(pt_uv(lv, 0.22f, 0.22f, 0.355f), pt_uv(lv, 0.78f, 0.22f, 0.355f), 0.042f, 0.032f, steel_trim, 5.0f, 0.84f);
				out.add_beam(pt_uv(lv, 0.22f, 0.78f, 0.355f), pt_uv(lv, 0.78f, 0.78f, 0.355f), 0.042f, 0.032f, steel_trim, 5.0f, 0.84f);
				out.add_beam(pt_uv(lv, 0.22f, 0.22f, 0.355f), pt_uv(lv, 0.22f, 0.78f, 0.355f), 0.042f, 0.032f, steel_trim, 5.0f, 0.84f);
				out.add_beam(pt_uv(lv, 0.78f, 0.22f, 0.355f), pt_uv(lv, 0.78f, 0.78f, 0.355f), 0.042f, 0.032f, steel_trim, 5.0f, 0.84f);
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
	Color brushed_alum(0.84f, 0.87f, 0.91f, 0.0f);
	Color cream_body(0.88f, 0.85f, 0.79f, 0.0f);
	Color white_modern(0.93f, 0.95f, 0.98f, 0.0f);
	Color charcoal(0.14f, 0.16f, 0.19f, 0.0f);
	Color gunmetal(0.24f, 0.27f, 0.32f, 0.0f);
	Color dark_glass(0.12f, 0.18f, 0.25f, 0.0f);
	Color warm_win(0.78f, 0.64f, 0.36f, 0.0f);
	Color door_glass(0.84f, 0.71f, 0.44f, 0.0f);
	Color dest_amber(0.96f, 0.68f, 0.18f, 0.0f);
	Color headlight(1.0f, 0.97f, 0.84f, 0.0f);
	Color taillight(0.96f, 0.14f, 0.12f, 0.0f);
	Color livery_band(0.95f, 0.95f, 0.95f, 1.0f); // Multiplied by line color via shader INSTANCE_CUSTOM!

	int cars = (model_idx == 3) ? 4 : 3;
	float car_len = (model_idx == 0) ? 0.34f : ((model_idx == 3) ? 0.38f : 0.36f);
	float gap = 0.04f;
	float total_len = cars * car_len + (cars - 1) * gap;
	float start_z = total_len * 0.5f - car_len * 0.5f;

	Color body_col = cream_body;
	float body_mat = 0.0f;
	float skirt_mat = 3.0f;
	Color skirt_col = charcoal;
	if (model_idx == 1) {
		body_col = steel_silver;
		body_mat = 1.0f; // Stainless brushed steel upper body
		skirt_col = steel_silver;
		skirt_mat = 4.0f; // Corrugated stainless ribbed lower panels!
	} else if (model_idx >= 2) {
		body_col = white_modern;
		body_mat = 0.0f;
		skirt_col = gunmetal;
		skirt_mat = 0.0f;
	}

	for (int c = 0; c < cars; c++) {
		float cz = start_z - c * (car_len + gap);
		float body_w = (model_idx == 0) ? 0.19f : 0.21f;
		float body_h = (model_idx == 0) ? 0.16f : 0.175f;
		float floor_y = 0.065f;
		float top_y = floor_y + body_h;

		/* Underframe chassis + twin wheelsets (aligned to ±0.085 rail gauge) + sleek aerodynamic bogie skirts */
		md.add_box(Vector3(0.0f, 0.048f, cz), Vector3(body_w * 0.84f, 0.026f, car_len * 0.94f), charcoal, 3.0f);
		for (float bz_off : {-car_len * 0.30f, car_len * 0.30f}) {
			md.add_box(Vector3(0.0f, 0.036f, cz + bz_off), Vector3(body_w * 0.80f, 0.022f, 0.084f), gunmetal, 3.0f);
			md.add_wheel_axle(Vector3(0.0f, 0.032f, cz + bz_off - 0.024f), 0.175f, 0.019f, 0.012f, charcoal, steel_silver, 3.0f, 1.0f);
			md.add_wheel_axle(Vector3(0.0f, 0.032f, cz + bz_off + 0.024f), 0.175f, 0.019f, 0.012f, charcoal, steel_silver, 3.0f, 1.0f);
			// Third-rail collector shoe brackets
			md.add_box(Vector3(0.100f, 0.028f, cz + bz_off), Vector3(0.022f, 0.010f, 0.030f), charcoal, 3.0f);
		}
		// Sculpted bogie side skirts bridging undercarriage between bogies (modern sleek fairing / vintage frame)
		float skirt_len = (model_idx >= 2) ? car_len * 0.92f : car_len * 0.38f;
		md.add_box(Vector3(0.0f, 0.056f, cz), Vector3(body_w * 0.96f, 0.028f, skirt_len), skirt_col, skirt_mat);
		if (model_idx >= 2) {
			// Cutaway notch reveal over wheel centers via recessed dark trim strip
			for (float bz_off : {-car_len * 0.30f, car_len * 0.30f}) {
				md.add_box(Vector3(0.0f, 0.046f, cz + bz_off), Vector3(body_w * 0.98f, 0.016f, 0.088f), charcoal, 3.0f);
			}
		}

		/* Beveled multi-tier car body (lower tumblehome sill + crisp core + canted upper shoulder + rain gutters) */
		md.add_box(Vector3(0.0f, floor_y + 0.018f, cz), Vector3(body_w * 0.97f, 0.036f, car_len * 0.99f),
			(model_idx == 1) ? steel_silver : body_col, (model_idx == 1) ? 4.0f : body_mat);
		md.add_box(Vector3(0.0f, floor_y + body_h * 0.5f, cz), Vector3(body_w, body_h * 0.78f, car_len), body_col, body_mat);
		md.add_box(Vector3(0.0f, top_y - 0.014f, cz), Vector3(body_w * 0.94f, 0.028f, car_len * 0.99f), body_col, body_mat);
		// Flush brushed-metal longitudinal rain gutter drip rails
		md.add_box(Vector3(0.0f, top_y - 0.002f, cz), Vector3(body_w * 0.98f, 0.008f, car_len * 0.995f), brushed_alum, 1.0f);

		/* Prominent transit line livery stripe on both flanks + modern cantrail stripe (COLOR.a = 1.0) */
		float stripe_y = (model_idx == 0) ? 0.112f : ((model_idx == 1) ? 0.104f : 0.098f);
		md.add_box(Vector3(0.0f, stripe_y, cz), Vector3(body_w + 0.007f, 0.036f, car_len + 0.002f), livery_band, 0.0f);
		if (model_idx >= 2) {
			md.add_box(Vector3(0.0f, top_y - 0.010f, cz), Vector3(body_w * 0.96f + 0.006f, 0.013f, car_len * 0.99f), livery_band, 0.0f);
		}

		/* Stepped arched roof crown + era-authentic HVAC pods, resistor grids & antennas */
		float roof_w = (model_idx == 0) ? body_w * 0.80f : body_w * 0.86f;
		Color roof_col = (model_idx == 3) ? livery_band : ((model_idx == 1) ? steel_silver : charcoal);
		float roof_mat = (model_idx == 3) ? 0.0f : 1.0f;
		md.add_box(Vector3(0.0f, top_y + 0.010f, cz), Vector3(roof_w, 0.020f, car_len * 0.96f), roof_col, roof_mat);
		md.add_box(Vector3(0.0f, top_y + 0.024f, cz), Vector3(roof_w * 0.72f, 0.014f, car_len * 0.92f),
			(model_idx == 0) ? ShadeCol(roof_col, 0.88f) : roof_col, roof_mat);
		if (model_idx == 0) {
			// Vintage rooftop clerestory ventilators
			for (float vz : {-0.08f, 0.0f, 0.08f}) {
				md.add_box(Vector3(0.0f, top_y + 0.036f, cz + vz), Vector3(0.044f, 0.012f, 0.034f), gunmetal, 3.0f);
			}
		} else if (model_idx >= 2) {
			for (float hz : {-car_len * 0.20f, car_len * 0.20f}) {
				md.add_box(Vector3(0.0f, top_y + 0.037f, cz + hz), Vector3(roof_w * 0.56f, 0.018f, 0.072f), brushed_alum, 1.0f);
				md.add_box(Vector3(0.0f, top_y + 0.047f, cz + hz), Vector3(roof_w * 0.36f, 0.005f, 0.044f), charcoal, 3.0f);
			}
		} else {
			md.add_box(Vector3(0.0f, top_y + 0.035f, cz), Vector3(roof_w * 0.48f, 0.014f, 0.095f), gunmetal, 3.0f);
		}
		if (c == 0 && model_idx >= 2) {
			// Streamlined cab radio antenna fin
			md.add_box(Vector3(0.0f, top_y + 0.046f, cz + car_len * 0.36f), Vector3(0.010f, 0.022f, 0.028f), charcoal, 3.0f);
		}

		/* Alternating illuminated double sliding side doors & framed warm passenger windows */
		for (int d_idx = -1; d_idx <= 1; d_idx += 2) {
			float dz = cz + static_cast<float>(d_idx) * (car_len * 0.23f);
			// Brushed stainless door surround + dark center gasket + pair of lit door glass panes
			md.add_box(Vector3(0.0f, floor_y + body_h * 0.46f, dz), Vector3(body_w + 0.009f, body_h * 0.80f, 0.052f), brushed_alum, 1.0f);
			md.add_box(Vector3(0.0f, floor_y + body_h * 0.46f, dz), Vector3(body_w + 0.013f, body_h * 0.78f, 0.006f), charcoal, 3.0f);
			md.add_box(Vector3(0.0f, 0.168f, dz - 0.013f), Vector3(body_w + 0.014f, 0.046f, 0.017f), door_glass, 5.0f);
			md.add_box(Vector3(0.0f, 0.168f, dz + 0.013f), Vector3(body_w + 0.014f, 0.046f, 0.017f), door_glass, 5.0f);
			// Livery stripe continues cleanly across lower door leaf
			md.add_box(Vector3(0.0f, stripe_y, dz), Vector3(body_w + 0.011f, 0.032f, 0.048f), livery_band, 0.0f);
		}
		// Framed passenger windows (center + outer bays)
		for (float wz_off : {-car_len * 0.40f, 0.0f, car_len * 0.40f}) {
			float ww = (std::abs(wz_off) < 0.01f) ? ((model_idx >= 2) ? 0.088f : 0.072f) : 0.044f;
			// Dark anodized outer gasket bezel + warm lit interior glass pane
			md.add_box(Vector3(0.0f, 0.166f, cz + wz_off), Vector3(body_w + 0.008f, 0.052f, ww + 0.012f), charcoal, 3.0f);
			md.add_box(Vector3(0.0f, 0.166f, cz + wz_off), Vector3(body_w + 0.011f, 0.042f, ww), warm_win, 5.0f);
		}
		// Side LED destination indicator above center bay
		if (model_idx >= 2) {
			md.add_box(Vector3(0.0f, top_y - 0.024f, cz), Vector3(body_w + 0.009f, 0.010f, 0.050f), dest_amber, 5.0f);
		}

		/* Multi-rib articulated accordion gangway bellows between cars */
		if (c + 1 < cars) {
			float gz_mid = cz - car_len * 0.5f - gap * 0.5f;
			for (int r = -1; r <= 1; r++) {
				Color bel_col = (r == 0 && model_idx >= 2) ? livery_band : ((r == 0) ? gunmetal : charcoal);
				md.add_box(Vector3(0.0f, 0.145f, gz_mid + static_cast<float>(r) * 0.015f),
					Vector3(body_w * (r == 0 ? 0.70f : 0.75f), body_h * (r == 0 ? 0.78f : 0.82f), 0.014f),
					bel_col, (r == 0 && model_idx >= 2) ? 0.0f : 3.0f);
			}
			md.add_box(Vector3(0.0f, top_y + 0.004f, gz_mid), Vector3(body_w * 0.28f, 0.012f, gap + 0.016f), charcoal, 3.0f);
		}

		/* Front cab (c == 0): beveled nose fairing, coupler, dark glazing, LED destination strip & crisp twin headlights */
		if (c == 0) {
			float fz = cz + car_len * 0.5f;
			float nose_ext = (model_idx >= 2) ? 0.022f : 0.012f;
			// Lower angled apron & automatic Scharfenberg coupler head
			md.add_box(Vector3(0.0f, 0.068f, fz + nose_ext * 0.6f), Vector3(body_w * 0.88f, 0.036f, nose_ext + 0.012f), charcoal, 3.0f);
			md.add_box(Vector3(0.0f, 0.056f, fz + nose_ext + 0.012f), Vector3(0.044f, 0.024f, 0.022f), gunmetal, 1.0f);
			// Streamlined stepped nose mask + livery front chevron band
			md.add_box(Vector3(0.0f, floor_y + body_h * 0.48f, fz + nose_ext * 0.45f), Vector3(body_w * 0.94f, body_h * 0.86f, nose_ext), body_col, body_mat);
			md.add_box(Vector3(0.0f, stripe_y, fz + nose_ext * 0.95f), Vector3(body_w * 0.90f, 0.032f, 0.010f), livery_band, 0.0f);
			// Panoramic wrap-around dark cab windshield + vertical wiper bar
			md.add_box(Vector3(0.0f, 0.165f, fz + nose_ext + 0.002f), Vector3(body_w * 0.80f, 0.064f, 0.012f), dark_glass, 2.0f);
			md.add_box(Vector3(0.018f, 0.156f, fz + nose_ext + 0.009f), Vector3(0.005f, 0.042f, 0.005f), charcoal, 3.0f);
			// Illuminated amber LED destination display strip across cab forehead
			md.add_box(Vector3(0.0f, top_y - 0.022f, fz + nose_ext + 0.003f), Vector3(body_w * 0.62f, 0.020f, 0.012f), charcoal, 3.0f);
			md.add_box(Vector3(0.0f, top_y - 0.022f, fz + nose_ext + 0.008f), Vector3(body_w * 0.50f, 0.011f, 0.008f), dest_amber, 5.0f);
			// Recessed twin warm-white LED headlights + center upper marker lamp on modern eras
			for (float hx : {-body_w * 0.28f, body_w * 0.28f}) {
				md.add_box(Vector3(hx, 0.098f, fz + nose_ext + 0.002f), Vector3(0.040f, 0.028f, 0.010f), charcoal, 3.0f);
				md.add_box(Vector3(hx, 0.098f, fz + nose_ext + 0.008f), Vector3(0.028f, 0.018f, 0.008f), headlight, 5.0f);
			}
			if (model_idx >= 2) {
				md.add_box(Vector3(0.0f, top_y + 0.004f, fz + nose_ext * 0.6f + 0.006f), Vector3(0.026f, 0.014f, 0.010f), headlight, 5.0f);
			}
		}

		/* Rear cab (c + 1 == cars): matching tail fairing, coupler, destination display & crisp red marker lights */
		if (c + 1 == cars) {
			float bz = cz - car_len * 0.5f;
			float tail_ext = (model_idx >= 2) ? 0.020f : 0.010f;
			md.add_box(Vector3(0.0f, 0.068f, bz - tail_ext * 0.6f), Vector3(body_w * 0.88f, 0.036f, tail_ext + 0.012f), charcoal, 3.0f);
			md.add_box(Vector3(0.0f, 0.056f, bz - tail_ext - 0.010f), Vector3(0.042f, 0.022f, 0.020f), gunmetal, 1.0f);
			md.add_box(Vector3(0.0f, floor_y + body_h * 0.48f, bz - tail_ext * 0.45f), Vector3(body_w * 0.94f, body_h * 0.86f, tail_ext), body_col, body_mat);
			md.add_box(Vector3(0.0f, stripe_y, bz - tail_ext * 0.95f), Vector3(body_w * 0.90f, 0.032f, 0.010f), livery_band, 0.0f);
			md.add_box(Vector3(0.0f, 0.165f, bz - tail_ext - 0.002f), Vector3(body_w * 0.76f, 0.058f, 0.012f), dark_glass, 2.0f);
			md.add_box(Vector3(0.0f, top_y - 0.022f, bz - tail_ext - 0.003f), Vector3(body_w * 0.58f, 0.018f, 0.012f), charcoal, 3.0f);
			md.add_box(Vector3(0.0f, top_y - 0.022f, bz - tail_ext - 0.008f), Vector3(body_w * 0.46f, 0.010f, 0.008f), dest_amber, 5.0f);
			for (float tx_off : {-body_w * 0.28f, body_w * 0.28f}) {
				md.add_box(Vector3(tx_off, 0.098f, bz - tail_ext - 0.002f), Vector3(0.040f, 0.028f, 0.010f), charcoal, 3.0f);
				md.add_box(Vector3(tx_off, 0.098f, bz - tail_ext - 0.008f), Vector3(0.028f, 0.018f, 0.008f), taillight, 5.0f);
			}
		}
	}

	return md.build_mesh();
}
