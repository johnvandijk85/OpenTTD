// Detailed 3D Procedural Aircraft Meshes for OpenTTD Godot Port
// Included by godot/src/openttd_world_3d.cpp inside the anonymous namespace after MeshData.

namespace {

inline Color AirLivery(float shade = 0.96f)
{
	return LiveryColor(shade);
}

struct FuselageStation {
	float z;
	float y;
	float rx;
	float ry;
	float belly_flat; // 0 = pure ellipse, >0 subtly flattens underside for cargo/wing-box realism
};

// Smooth multi-station lofted fuselage along Z (-Z = nose, +Z = tail).
// Computes true elliptical normals smoothed across adjacent stations, with closed caps.
void AddLoftedFuselageZ(MeshData &m, const FuselageStation *st, int count, int sides,
	const Color &col, float mat_id = 0.0f, const Color *belly_col = nullptr, float belly_mat = 1.0f, float x_offset = 0.0f)
{
	if (count < 2) return;
	int segs = std::max(sides, 10);

	// Precompute ring vertices and smooth elliptical/longitudinal normals
	auto eval_ring_pt = [&](int s_idx, int i) -> Vector3 {
		float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segs);
		float ca = std::cos(a), sa = std::sin(a);
		float y_off = sa * st[s_idx].ry;
		if (sa < 0.0f && st[s_idx].belly_flat > 0.0f) {
			y_off *= (1.0f - st[s_idx].belly_flat * (-sa));
		}
		return Vector3(x_offset + ca * st[s_idx].rx, st[s_idx].y + y_off, st[s_idx].z);
	};

	auto eval_ring_n = [&](int s_idx, int i) -> Vector3 {
		float a = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segs);
		float ca = std::cos(a), sa = std::sin(a);
		float rx = std::max(st[s_idx].rx, 0.006f);
		float ry = std::max(st[s_idx].ry, 0.006f);
		// True ellipse gradient outward normal
		Vector3 rad(ca / rx, sa / ry, 0.0f);
		if (rad.length() < 1e-5f) rad = Vector3(ca, sa, 0.0f);
		else rad.normalize();

		// Longitudinal slope from neighbor stations (central difference when interior)
		int s_prev = std::max(s_idx - 1, 0);
		int s_next = std::min(s_idx + 1, count - 1);
		float dz = st[s_next].z - st[s_prev].z;
		float slope_z = 0.0f;
		if (std::abs(dz) > 1e-4f) {
			float r_prev = (st[s_prev].rx + st[s_prev].ry) * 0.5f;
			float r_next = (st[s_next].rx + st[s_next].ry) * 0.5f;
			float dr = r_prev - r_next; // positive when tapering toward +Z -> normal points +Z
			float dy_c = st[s_next].y - st[s_prev].y;
			float sign_z = (dz > 0.0f) ? 1.0f : -1.0f;
			slope_z = sign_z * ((dr - sa * dy_c) / std::max(std::abs(dz), 0.015f));
		}
		return Vector3(rad.x, rad.y, slope_z).normalized();
	};

	float z_start = st[0].z;
	float z_end = st[count - 1].z;
	float dir_sign = (z_end >= z_start) ? 1.0f : -1.0f;
	float max_r = 0.04f;
	for (int s = 0; s < count; s++) max_r = std::max({ max_r, st[s].rx, st[s].ry });
	float circ = 2.0f * kPi * max_r;

	for (int s = 0; s < count - 1; s++) {
		float v0 = std::abs(st[s].z - z_start);
		float v1 = std::abs(st[s + 1].z - z_start);
		if (std::abs(st[s + 1].z - st[s].z) < 1e-5f) continue;

		bool tip0 = (st[s].rx <= 0.004f && st[s].ry <= 0.004f);
		bool tip1 = (st[s + 1].rx <= 0.004f && st[s + 1].ry <= 0.004f);

		for (int i = 0; i < segs; i++) {
			int i1 = (i + 1) % segs;
			float f0 = static_cast<float>(i) / static_cast<float>(segs);
			float f1 = static_cast<float>(i + 1) / static_cast<float>(segs);
			float a_mid = kPi * (f0 + f1);
			bool is_belly = (belly_col != nullptr && std::sin(a_mid) < -0.32f);
			const Color &fc = is_belly ? *belly_col : col;
			float fm = is_belly ? belly_mat : mat_id;

			Vector3 p00 = eval_ring_pt(s, i);
			Vector3 p01 = eval_ring_pt(s, i1);
			Vector3 p10 = eval_ring_pt(s + 1, i);
			Vector3 p11 = eval_ring_pt(s + 1, i1);

			Vector3 n00 = eval_ring_n(s, i);
			Vector3 n01 = eval_ring_n(s, i1);
			Vector3 n10 = eval_ring_n(s + 1, i);
			Vector3 n11 = eval_ring_n(s + 1, i1);
			Vector3 out = (n00 + n01 + n10 + n11) * 0.25f;
			if (out.length() < 1e-5f) out = Vector3(std::cos(a_mid), std::sin(a_mid), 0.0f);
			else out.normalize();

			if (tip1) {
				Vector3 tip(x_offset, st[s + 1].y, st[s + 1].z);
				Vector3 nt(0.0f, 0.0f, dir_sign);
				m.add_tri_smooth(p00, p01, tip, n00, n01, nt, out, fc,
					Vector2(f0 * circ, v0), Vector2(f1 * circ, v0), Vector2((f0 + f1) * 0.5f * circ, v1), fm, 0.0f);
			} else if (tip0) {
				Vector3 tip(x_offset, st[s].y, st[s].z);
				Vector3 nt(0.0f, 0.0f, -dir_sign);
				m.add_tri_smooth(tip, p10, p11, nt, n10, n11, out, fc,
					Vector2((f0 + f1) * 0.5f * circ, v0), Vector2(f0 * circ, v1), Vector2(f1 * circ, v1), fm, 0.0f);
			} else {
				m.add_quad_smooth(p00, p01, p11, p10, n00, n01, n11, n10, out, fc,
					Vector2(f0 * circ, v0), Vector2(f1 * circ, v0), Vector2(f1 * circ, v1), Vector2(f0 * circ, v1), fm, 0.0f);
			}
		}
	}

	// End caps when non-degenerate
	if (st[0].rx > 0.004f || st[0].ry > 0.004f) {
		Vector3 c0(x_offset, st[0].y, st[0].z);
		Vector3 cap_n(0.0f, 0.0f, -dir_sign);
		for (int i = 0; i < segs; i++) {
			int i1 = (i + 1) % segs;
			m.add_tri_facing(c0, eval_ring_pt(0, i), eval_ring_pt(0, i1), cap_n, ShadeCol(col, 0.88f),
				Vector2(0.5f, 0.5f), Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), mat_id, 0.0f);
		}
	}
	int last = count - 1;
	if (st[last].rx > 0.004f || st[last].ry > 0.004f) {
		Vector3 c1(x_offset, st[last].y, st[last].z);
		Vector3 cap_n(0.0f, 0.0f, dir_sign);
		for (int i = 0; i < segs; i++) {
			int i1 = (i + 1) % segs;
			m.add_tri_facing(c1, eval_ring_pt(last, i), eval_ring_pt(last, i1), cap_n, ShadeCol(col, 0.86f),
				Vector2(0.5f, 0.5f), Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), mat_id, 0.0f);
		}
	}
}

// Simple 2-station convenience wrapper (retains compatibility with compact pods/nacelles).
void AddTaperedFuselageZ(MeshData &m, float z0, float z1, float y0, float y1,
	float rx0, float ry0, float rx1, float ry1, int sides, const Color &col, float mat_id = 0.0f, float x_offset = 0.0f)
{
	FuselageStation st[2] = {
		{ z0, y0, rx0, ry0, 0.0f },
		{ z1, y1, rx1, ry1, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 2, sides, col, mat_id, nullptr, 1.0f, x_offset);
}

// Individual flush passenger cabin windows + cheatline stripe hugging curved fuselage sides.
void AddCabinWindowsAndCheatline(MeshData &m, float z_front, float z_back, float y_win, float rx_fuse,
	float win_h, float win_pitch, float win_len, const Color &glass_col,
	bool add_cheatline = false, float y_cheat = 0.0f, float cheat_h = 0.020f, const Color &liv_col = Color())
{
	float x_win = rx_fuse + 0.0020f;
	for (float side : { -1.0f, 1.0f }) {
		float xs = side * x_win;
		Vector3 out_n(side, 0.14f, 0.0f);
		out_n.normalize();
		// Individual cabin window panes (2 tris each — crisp and lightweight!)
		for (float z = z_front; z <= z_back - win_len * 0.5f; z += win_pitch) {
			Vector3 p0(xs, y_win - win_h * 0.5f, z);
			Vector3 p1(xs, y_win - win_h * 0.5f, z + win_len);
			Vector3 p2(xs, y_win + win_h * 0.5f, z + win_len);
			Vector3 p3(xs, y_win + win_h * 0.5f, z);
			m.add_quad_facing(p0, p1, p2, p3, out_n, glass_col,
				Vector2(0, 0), Vector2(0.15f, 0), Vector2(0.15f, 0.15f), Vector2(0, 0.15f), 2.0f, 0.0f);
		}
		if (add_cheatline) {
			float xc = side * (rx_fuse + 0.0025f);
			Vector3 cn(side, 0.0f, 0.0f);
			float cf = z_front - 0.045f;
			float cb = z_back + 0.045f;
			m.add_quad_facing(
				Vector3(xc, y_cheat - cheat_h * 0.5f, cf),
				Vector3(xc, y_cheat - cheat_h * 0.5f, cb),
				Vector3(xc, y_cheat + cheat_h * 0.5f, cb),
				Vector3(xc, y_cheat + cheat_h * 0.5f, cf),
				cn, liv_col,
				Vector2(0, 0), Vector2(cb - cf, 0), Vector2(cb - cf, cheat_h), Vector2(0, cheat_h), 0.0f, 0.0f);
		}
	}
}

// Wraparound multi-facet recessed/framed cockpit windshield conforming to nose slope.
void AddCockpitWindshield(MeshData &m, float z_front, float z_back, float y_bot, float y_top,
	float w_front, float w_back, const Color &glass_col, const Color &frame_col)
{
	// Frame backing lip (slight bezel) + 4 crisp angled glass panes (2 front, 2 side)
	Vector3 fc_b(0.0f, y_bot, z_front);
	Vector3 fc_t(0.0f, y_top, z_front + (z_back - z_front) * 0.42f);
	Vector3 fl_b(-w_front, y_bot + 0.001f, z_front + (z_back - z_front) * 0.25f);
	Vector3 fl_t(-w_front * 0.85f, y_top - 0.001f, z_front + (z_back - z_front) * 0.55f);
	Vector3 fr_b( w_front, y_bot + 0.001f, z_front + (z_back - z_front) * 0.25f);
	Vector3 fr_t( w_front * 0.85f, y_top - 0.001f, z_front + (z_back - z_front) * 0.55f);
	Vector3 bl_b(-w_back, y_bot + 0.002f, z_back);
	Vector3 bl_t(-w_back * 0.90f, y_top - 0.002f, z_back);
	Vector3 br_b( w_back, y_bot + 0.002f, z_back);
	Vector3 br_t( w_back * 0.90f, y_top - 0.002f, z_back);

	m.add_quad_facing(fc_b, fl_b, fl_t, fc_t, Vector3(-0.35f, 0.45f, -0.82f), glass_col,
		Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), 2.0f);
	m.add_quad_facing(fc_b, fr_b, fr_t, fc_t, Vector3( 0.35f, 0.45f, -0.82f), glass_col,
		Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), 2.0f);
	m.add_quad_facing(fl_b, bl_b, bl_t, fl_t, Vector3(-0.88f, 0.35f, -0.25f), glass_col,
		Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), 2.0f);
	m.add_quad_facing(fr_b, br_b, br_t, fr_t, Vector3( 0.88f, 0.35f, -0.25f), glass_col,
		Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), 2.0f);

	// Center windshield divider mullion
	m.add_beam(fc_b + Vector3(0, 0.0f, -0.002f), fc_t + Vector3(0, 0.0f, -0.002f), 0.005f, 0.004f, frame_col, 1.0f);
}

// Sculpted airfoil-cambered wing panel (both left and right sides) with explicit root X, dihedral & ridge camber.
void AddWingPanel(MeshData &m, float x_root, float x_tip,
	float z_root_f, float z_root_b, float z_tip_f, float z_tip_b,
	float y_root, float y_tip, float thick_root, float thick_tip,
	const Color &col, float mat_id = 1.0f)
{
	float zr_m = z_root_f + (z_root_b - z_root_f) * 0.34f;
	float zt_m = z_tip_f + (z_tip_b - z_tip_f) * 0.34f;
	float hr = thick_root * 0.5f;
	float ht = thick_tip * 0.5f;

	for (int side = -1; side <= 1; side += 2) {
		float s = static_cast<float>(side);
		float xr = s * x_root;
		float xt = s * x_tip;

		Vector3 r_le(xr, y_root, z_root_f);
		Vector3 t_le(xt, y_tip,  z_tip_f);
		Vector3 r_ut(xr, y_root + hr * 1.18f, zr_m);
		Vector3 t_ut(xt, y_tip  + ht * 1.18f, zt_m);
		Vector3 r_lb(xr, y_root - hr * 0.72f, zr_m);
		Vector3 t_lb(xt, y_tip  - ht * 0.72f, zt_m);
		Vector3 r_te(xr, y_root - hr * 0.10f, z_root_b);
		Vector3 t_te(xt, y_tip  - ht * 0.10f, z_tip_b);

		// Leading-edge upper airfoil slope (catches bright sun highlight)
		m.add_quad_facing(r_le, r_ut, t_ut, t_le, Vector3(0.0f, 0.90f, -0.42f), ShadeCol(col, 1.04f),
			Vector2(0, 0), Vector2(0, 0.15f), Vector2(0.5f, 0.15f), Vector2(0.5f, 0), mat_id);
		// Trailing upper airfoil slope
		m.add_quad_facing(r_ut, r_te, t_te, t_ut, Vector3(0.0f, 0.98f, 0.18f), col,
			Vector2(0, 0.15f), Vector2(0, 0.45f), Vector2(0.5f, 0.45f), Vector2(0.5f, 0.15f), mat_id);
		// Lower wing surface (front & rear)
		m.add_quad_facing(r_le, t_le, t_lb, r_lb, Vector3(0.0f, -0.90f, -0.35f), ShadeCol(col, 0.74f),
			Vector2(0, 0), Vector2(0.5f, 0), Vector2(0.5f, 0.15f), Vector2(0, 0.15f), mat_id);
		m.add_quad_facing(r_lb, t_lb, t_te, r_te, Vector3(0.0f, -0.96f, 0.18f), ShadeCol(col, 0.70f),
			Vector2(0, 0.15f), Vector2(0.5f, 0.15f), Vector2(0.5f, 0.45f), Vector2(0, 0.45f), mat_id);
		// Wingtip airfoil cap
		m.add_tri_facing(t_le, t_ut, t_te, Vector3(s, 0.0f, 0.0f), ShadeCol(col, 0.88f),
			Vector2(0, 0), Vector2(0.1f, 0.1f), Vector2(0.3f, 0), mat_id);
		m.add_tri_facing(t_le, t_te, t_lb, Vector3(s, 0.0f, 0.0f), ShadeCol(col, 0.84f),
			Vector2(0, 0), Vector2(0.3f, 0), Vector2(0.1f, -0.1f), mat_id);
	}
}

// Blended swept winglet (or downturned Mach tip when height < 0).
void AddWinglet(MeshData &m, float x_tip, float y_tip, float z_le, float z_te,
	float height, float cant_out, float sweep_back, float thick, const Color &col, float mat_id = 0.0f)
{
	float dir_y = (height >= 0.0f) ? 1.0f : -1.0f;
	for (int side = -1; side <= 1; side += 2) {
		float s = static_cast<float>(side);
		float xb = s * x_tip;
		float xt = s * (x_tip + cant_out);
		float dx = thick * 0.5f;
		float zt_le = z_le + sweep_back;
		float zt_te = z_le + sweep_back + (z_te - z_le) * 0.46f;

		Vector3 bo_f(xb + s * dx, y_tip, z_le);
		Vector3 bo_b(xb + s * dx, y_tip, z_te);
		Vector3 to_f(xt + s * dx * 0.6f, y_tip + height, zt_le);
		Vector3 to_b(xt + s * dx * 0.6f, y_tip + height, zt_te);

		Vector3 bi_f(xb - s * dx, y_tip, z_le);
		Vector3 bi_b(xb - s * dx, y_tip, z_te);
		Vector3 ti_f(xt - s * dx * 0.6f, y_tip + height, zt_le);
		Vector3 ti_b(xt - s * dx * 0.6f, y_tip + height, zt_te);

		Vector3 n_out(s, -dir_y * 0.2f, 0.0f);
		m.add_quad_facing(bo_f, bo_b, to_b, to_f, n_out, col, Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), mat_id);
		m.add_quad_facing(bi_f, ti_f, ti_b, bi_b, -n_out, ShadeCol(col, 0.88f), Vector2(0, 0), Vector2(0, 0.2f), Vector2(0.2f, 0.2f), Vector2(0.2f, 0), mat_id);
		m.add_quad_facing(bo_f, to_f, ti_f, bi_f, Vector3(0, 0, -1), ShadeCol(col, 0.92f), Vector2(0, 0), Vector2(0, 0.2f), Vector2(0.05f, 0.2f), Vector2(0.05f, 0), mat_id);
		m.add_quad_facing(bo_b, bi_b, ti_b, to_b, Vector3(0, 0,  1), ShadeCol(col, 0.82f), Vector2(0, 0), Vector2(0.05f, 0), Vector2(0.05f, 0.2f), Vector2(0, 0.2f), mat_id);
		m.add_quad_facing(to_f, to_b, ti_b, ti_f, Vector3(0, dir_y, 0), ShadeCol(col, 1.04f), Vector2(0, 0), Vector2(0.15f, 0), Vector2(0.15f, 0.05f), Vector2(0, 0.05f), mat_id);
	}
}

// Underwing flap-track canoe fairings (distinctive airliner silhouette cue).
void AddFlapTrackFairings(MeshData &m, int count_per_side, float x_start, float x_end,
	float y_start, float y_end, float z_te_start, float z_te_end, float len, const Color &col)
{
	for (int side = -1; side <= 1; side += 2) {
		float s = static_cast<float>(side);
		for (int i = 0; i < count_per_side; i++) {
			float f = (count_per_side > 1) ? (static_cast<float>(i) / static_cast<float>(count_per_side - 1)) : 0.5f;
			float x = s * (x_start + (x_end - x_start) * f);
			float y = y_start + (y_end - y_start) * f - 0.008f;
			float zc = z_te_start + (z_te_end - z_te_start) * f - len * 0.15f;
			m.add_cylinder_h(Vector3(x, y, zc - len * 0.45f), Vector3(x, y, zc + len * 0.55f),
				0.0075f - f * 0.0020f, 6, col, 1.0f, 0.0f);
		}
	}
}

// Sculpted vertical tail fin with dorsal fillet strake extending forward along the fuselage spine.
void AddVerticalFinWithFillet(MeshData &m, float z_fillet_f, float z_base_f, float z_base_b,
	float z_top_f, float z_top_b, float y_base, float y_top,
	float half_w_base, float half_w_top, const Color &col, float mat_id = 0.0f)
{
	float zm_b = z_base_f + (z_base_b - z_base_f) * 0.35f;
	float zm_t = z_top_f + (z_top_b - z_top_f) * 0.35f;

	for (int side = -1; side <= 1; side += 2) {
		float s = static_cast<float>(side);
		Vector3 fl_tip(0.0f, y_base + 0.002f, z_fillet_f);
		Vector3 bf(0.0f, y_base, z_base_f);
		Vector3 bm(s * half_w_base, y_base, zm_b);
		Vector3 bb(0.0f, y_base, z_base_b);
		Vector3 tf(0.0f, y_top, z_top_f);
		Vector3 tm(s * half_w_top, y_top, zm_t);
		Vector3 tb(0.0f, y_top, z_top_b);
		Vector3 fl_mid(s * half_w_base * 0.5f, y_base + (y_top - y_base) * 0.16f, z_base_f);

		Vector3 n_out(s, 0.06f, 0.0f);
		// Dorsal fillet transition strake
		m.add_tri_facing(fl_tip, bf, fl_mid, n_out, ShadeCol(col, 0.96f), Vector2(0, 0), Vector2(0.15f, 0), Vector2(0.15f, 0.1f), mat_id);
		m.add_tri_facing(fl_mid, bf, bm, n_out, col, Vector2(0.15f, 0.1f), Vector2(0.15f, 0), Vector2(0.25f, 0), mat_id);
		// Forward airfoil fin facet
		m.add_quad_facing(fl_mid, bm, tm, tf, Vector3(s * 0.92f, 0.0f, -0.38f), ShadeCol(col, 1.02f),
			Vector2(0, 0), Vector2(0.18f, 0), Vector2(0.18f, 0.4f), Vector2(0, 0.4f), mat_id);
		// Rear rudder airfoil facet
		m.add_quad_facing(bm, bb, tb, tm, Vector3(s * 0.96f, 0.0f, 0.22f), ShadeCol(col, 0.94f),
			Vector2(0.18f, 0), Vector2(0.38f, 0), Vector2(0.38f, 0.4f), Vector2(0.18f, 0.4f), mat_id);
	}
	// Flat rounded top cap
	Vector3 top_l(-half_w_top, y_top, zm_t);
	Vector3 top_r( half_w_top, y_top, zm_t);
	Vector3 top_f(0.0f, y_top, z_top_f);
	Vector3 top_b(0.0f, y_top, z_top_b);
	m.add_tri_facing(top_f, top_l, top_b, Vector3(0, 1, 0), ShadeCol(col, 1.05f), Vector2(0, 0), Vector2(0.1f, 0.1f), Vector2(0.2f, 0), mat_id);
	m.add_tri_facing(top_f, top_b, top_r, Vector3(0, 1, 0), ShadeCol(col, 1.05f), Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.1f, 0.1f), mat_id);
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

// Sculpted high-bypass turbofan nacelle with intake lip, recessed fan/spinner cone, metallic core exhaust & optional pylon.
void AddTurbofanPodDetailed(MeshData &m, const Vector3 &center, float radius, float len,
	const Color &cowling_col, float cowling_mat = 1.0f, bool has_pylon = false,
	const Vector3 &pylon_attach = Vector3(0, 0, 0), const Color &pylon_col = Color(0.68f, 0.71f, 0.76f, 0.0f),
	bool horizontal_pylon = false)
{
	Color intake_lip(0.76f, 0.79f, 0.84f, 0.0f);
	Color dark_fan(0.07f, 0.08f, 0.10f, 0.0f);
	Color exhaust(0.20f, 0.18f, 0.21f, 0.0f);
	Color hot_cone(0.32f, 0.27f, 0.25f, 0.0f);

	float z_front = center.z - len * 0.5f;
	float z_back = center.z + len * 0.5f;

	// Sculpted curved cowling barrel (3 smooth segments: rounded lip -> widest barrel -> tapered bypass exit)
	const FuselageStation st[4] = {
		{ z_front - 0.008f, center.y, radius * 0.90f, radius * 0.90f, 0.0f },
		{ z_front + len * 0.18f, center.y, radius * 1.03f, radius * 1.03f, 0.0f },
		{ z_front + len * 0.72f, center.y, radius * 0.96f, radius * 0.96f, 0.0f },
		{ z_back, center.y, radius * 0.80f, radius * 0.80f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 4, 14, cowling_col, cowling_mat, nullptr, 1.0f, center.x);

	// Bright brushed-metal inlet lip ring
	AddTaperedFuselageZ(m, z_front - 0.014f, z_front + 0.010f, center.y, center.y,
		radius * 0.88f, radius * 0.88f, radius * 0.97f, radius * 0.97f, 14, intake_lip, 1.0f, center.x);
	// Recessed dark fan face + metallic spinner cone
	m.add_cylinder_h(Vector3(center.x, center.y, z_front - 0.016f), Vector3(center.x, center.y, z_front - 0.008f),
		radius * 0.78f, 12, dark_fan, 3.0f, 0.0f);
	AddTaperedFuselageZ(m, z_front - 0.025f, z_front - 0.013f, center.y, center.y,
		0.003f, 0.003f, radius * 0.24f, radius * 0.24f, 8, intake_lip, 1.0f, center.x);
	// Core exhaust nozzle + protruding metallic tail plug cone
	AddTaperedFuselageZ(m, z_back - 0.006f, z_back + len * 0.16f, center.y, center.y,
		radius * 0.62f, radius * 0.62f, radius * 0.46f, radius * 0.46f, 10, exhaust, 1.0f, center.x);
	AddTaperedFuselageZ(m, z_back + len * 0.14f, z_back + len * 0.28f, center.y, center.y,
		radius * 0.34f, radius * 0.34f, 0.004f, 0.004f, 8, hot_cone, 1.0f, center.x);

	// Aerodynamic mounting pylon connecting pod to wing or rear fuselage
	if (has_pylon) {
		if (horizontal_pylon) {
			float s = (center.x >= 0.0f) ? 1.0f : -1.0f;
			Vector3 p_mid((center.x - s * radius * 0.55f + pylon_attach.x) * 0.5f, (center.y + pylon_attach.y) * 0.5f, center.z);
			float w = std::max(std::abs(center.x - pylon_attach.x), 0.024f);
			m.add_box(p_mid, Vector3(w, 0.018f, len * 0.46f), pylon_col, 1.0f, 0.0f);
		} else {
			Vector3 p_pod(center.x, center.y + radius * 0.72f, center.z - len * 0.05f);
			m.add_box((p_pod + pylon_attach) * 0.5f,
				Vector3(0.018f, std::max(std::abs(pylon_attach.y - p_pod.y), 0.022f), len * 0.58f),
				pylon_col, 1.0f, 0.0f);
		}
	}
}

// Sculpted turboprop / radial piston engine pod with spinner, 3/4 blades + yellow tips & intake chin scoop.
void AddPropEnginePodDetailed(MeshData &m, const Vector3 &center, float radius, float len, float prop_r,
	int num_blades, const Color &cowling_col)
{
	Color chrome(0.84f, 0.86f, 0.90f, 0.0f);
	Color dark_blade(0.14f, 0.15f, 0.18f, 0.0f);
	Color yellow_tip(0.95f, 0.82f, 0.16f, 0.0f);
	Color dark_scoop(0.18f, 0.19f, 0.22f, 0.0f);

	float z_front = center.z - len * 0.5f;
	float z_back = center.z + len * 0.5f;
	const FuselageStation st[3] = {
		{ z_front, center.y, radius * 0.82f, radius * 0.82f, 0.0f },
		{ z_front + len * 0.35f, center.y, radius * 1.02f, radius * 1.05f, 0.0f },
		{ z_back, center.y, radius * 0.92f, radius * 0.90f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 3, 12, cowling_col, 1.0f, nullptr, 1.0f, center.x);
	// Chin oil-cooler air intake scoop under nacelle
	m.add_box(Vector3(center.x, center.y - radius * 0.72f, z_front + len * 0.25f),
		Vector3(radius * 0.78f, radius * 0.52f, len * 0.36f), dark_scoop, 3.0f);

	// Chrome bullet spinner cone
	AddTaperedFuselageZ(m, z_front - 0.036f, z_front + 0.002f, center.y, center.y,
		0.003f, 0.003f, radius * 0.48f, radius * 0.48f, 10, chrome, 1.0f, center.x);

	// Multi-blade radial propeller + bright yellow safety tips
	float z_prop = z_front - 0.015f;
	for (int b = 0; b < num_blades; b++) {
		float ang = (2.0f * kPi * static_cast<float>(b)) / static_cast<float>(num_blades) + 0.35f;
		float dx = std::cos(ang), dy = std::sin(ang);
		Vector3 p0(center.x, center.y, z_prop);
		Vector3 p_mid(center.x + dx * prop_r * 0.82f, center.y + dy * prop_r * 0.82f, z_prop);
		Vector3 p_tip(center.x + dx * prop_r, center.y + dy * prop_r, z_prop);
		m.add_beam(p0, p_mid, 0.013f, 0.005f, dark_blade, 3.0f, 0.0f);
		m.add_beam(p_mid, p_tip, 0.012f, 0.005f, yellow_tip, 0.0f, 0.0f);
	}
	// Subtle thin circular prop-arc halo
	Color halo(0.68f, 0.72f, 0.78f, 0.0f);
	for (int s = 0; s < 12; s++) {
		float a0 = (2.0f * kPi * static_cast<float>(s)) / 12.0f;
		float a1 = (2.0f * kPi * static_cast<float>(s + 1)) / 12.0f;
		Vector3 r0(center.x + std::cos(a0) * prop_r * 0.96f, center.y + std::sin(a0) * prop_r * 0.96f, z_prop - 0.002f);
		Vector3 r1(center.x + std::cos(a1) * prop_r * 0.96f, center.y + std::sin(a1) * prop_r * 0.96f, z_prop - 0.002f);
		m.add_beam(r0, r1, 0.003f, 0.002f, halo, 1.0f, 0.0f);
	}
}

void AddAircraftNavLights(MeshData &m, float x_span, float y_tip, float z_tip,
	bool nose_beacon = true, float y_nose = 0.08f, float z_nose = -0.35f,
	float z_tail = 0.35f, float y_tail = 0.12f, float y_fin_beacon = 0.25f, float z_fin_beacon = 0.35f)
{
	// Port red & starboard green wingtip nav lights (crisp readable bevel size)
	m.add_box(Vector3(-x_span, y_tip, z_tip), Vector3(0.022f, 0.018f, 0.024f), MatColor(1.0f, 0.12f, 0.08f), 5.0f);
	m.add_box(Vector3( x_span, y_tip, z_tip), Vector3(0.022f, 0.018f, 0.024f), MatColor(0.12f, 1.0f, 0.28f), 5.0f);
	// White tail strobe light
	m.add_box(Vector3(0.0f, y_tail, z_tail), Vector3(0.016f, 0.016f, 0.018f), MatColor(0.98f, 0.98f, 1.0f), 5.0f);
	// Red anti-collision dorsal fin beacon
	m.add_box(Vector3(0.0f, y_fin_beacon, z_fin_beacon), Vector3(0.015f, 0.015f, 0.015f), MatColor(1.0f, 0.16f, 0.10f), 5.0f);
	if (nose_beacon) {
		m.add_box(Vector3(0.0f, y_nose, z_nose), Vector3(0.016f, 0.014f, 0.012f), MatColor(1.0f, 0.94f, 0.72f), 5.0f);
	}
}

void AddBellyBeacon(MeshData &m, float y_belly, float z_belly)
{
	m.add_box(Vector3(0.0f, y_belly, z_belly), Vector3(0.014f, 0.010f, 0.014f), MatColor(1.0f, 0.16f, 0.12f), 5.0f);
}

void AddSatcomDome(MeshData &m, float y_spine, float z_pos, float r_x, float r_z)
{
	AddTaperedFuselageZ(m, z_pos - r_z, z_pos + r_z, y_spine, y_spine, r_x, r_x * 0.65f, r_x * 0.4f, r_x * 0.35f, 8, MatColor(0.92f, 0.93f, 0.95f), 0.0f);
}

void BuildAircraftMesh_LightProp(MeshData &m)
{
	// Compact high-wing vintage trimotor prop plane (Sampson U52 / Cotswald / Ploddyphut 100)
	Color alum(0.66f, 0.70f, 0.75f, 0.0f);
	Color trim_col = AirLivery(0.96f);
	Color glass(0.06f, 0.14f, 0.24f, 0.0f);
	Color tire(0.13f, 0.13f, 0.15f, 0.0f);
	Color hub(0.72f, 0.75f, 0.80f, 0.0f);

	FuselageStation st[5] = {
		{ -0.24f, 0.092f, 0.036f, 0.034f, 0.20f },
		{ -0.17f, 0.096f, 0.050f, 0.048f, 0.35f },
		{  0.07f, 0.096f, 0.054f, 0.052f, 0.35f },
		{  0.22f, 0.100f, 0.034f, 0.036f, 0.20f },
		{  0.32f, 0.108f, 0.014f, 0.022f, 0.00f },
	};
	AddLoftedFuselageZ(m, st, 5, 14, alum, 1.0f);
	AddCockpitWindshield(m, -0.195f, -0.115f, 0.115f, 0.146f, 0.044f, 0.046f, glass, alum);
	AddCabinWindowsAndCheatline(m, -0.10f, 0.11f, 0.108f, 0.052f, 0.019f, 0.042f, 0.026f, glass, true, 0.088f, 0.018f, trim_col);

	// High straight cambered wing + livery tips + twin V-struts
	AddWingPanel(m, 0.038f, 0.365f, -0.115f, 0.040f, -0.090f, 0.030f, 0.148f, 0.156f, 0.026f, 0.014f, alum, 1.0f);
	m.add_box(Vector3(-0.34f, 0.156f, -0.03f), Vector3(0.042f, 0.016f, 0.115f), trim_col, 0.0f);
	m.add_box(Vector3( 0.34f, 0.156f, -0.03f), Vector3(0.042f, 0.016f, 0.115f), trim_col, 0.0f);
	for (float s : { -1.0f, 1.0f }) {
		m.add_beam(Vector3(s * 0.050f, 0.068f, -0.075f), Vector3(s * 0.21f, 0.148f, -0.070f), 0.010f, 0.009f, alum, 1.0f);
		m.add_beam(Vector3(s * 0.050f, 0.068f,  0.005f), Vector3(s * 0.21f, 0.148f, -0.005f), 0.010f, 0.009f, alum, 1.0f);
	}

	// Classic trimotor props (nose + twin under-wing strut-mounted engines)
	AddPropEnginePodDetailed(m, Vector3(0.0f, 0.094f, -0.258f), 0.034f, 0.075f, 0.070f, 3, alum);
	AddPropEnginePodDetailed(m, Vector3(-0.155f, 0.130f, -0.105f), 0.027f, 0.082f, 0.056f, 3, alum);
	AddPropEnginePodDetailed(m, Vector3( 0.155f, 0.130f, -0.105f), 0.027f, 0.082f, 0.056f, 3, alum);

	// Fixed landing gear struts + wheels + vintage tailwheel
	for (float s : { -1.0f, 1.0f }) {
		m.add_beam(Vector3(s * 0.046f, 0.068f, -0.095f), Vector3(s * 0.082f, 0.028f, -0.105f), 0.009f, 0.009f, alum, 1.0f);
		m.add_beam(Vector3(s * 0.050f, 0.068f, -0.025f), Vector3(s * 0.082f, 0.028f, -0.105f), 0.008f, 0.008f, alum, 1.0f);
		m.add_cylinder_h(Vector3(s * 0.074f, 0.026f, -0.105f), Vector3(s * 0.092f, 0.026f, -0.105f), 0.024f, 10, tire, 3.0f);
		m.add_cylinder_h(Vector3(s * 0.090f, 0.026f, -0.105f), Vector3(s * 0.094f, 0.026f, -0.105f), 0.011f, 8, hub, 1.0f);
	}
	m.add_cylinder_h(Vector3(-0.006f, 0.068f, 0.295f), Vector3(0.006f, 0.068f, 0.295f), 0.012f, 8, tire, 3.0f);
	m.add_beam(Vector3(0.0f, 0.092f, 0.295f), Vector3(0.0f, 0.068f, 0.295f), 0.006f, 0.006f, alum, 1.0f);

	// Braced horizontal stabilizer + dorsal-fillet classic fin
	AddWingPanel(m, 0.016f, 0.145f, 0.220f, 0.305f, 0.240f, 0.300f, 0.112f, 0.114f, 0.016f, 0.009f, alum, 1.0f);
	AddVerticalFinWithFillet(m, 0.14f, 0.195f, 0.312f, 0.245f, 0.318f, 0.118f, 0.238f, 0.012f, 0.006f, trim_col, 0.0f);
	AddAircraftNavLights(m, 0.370f, 0.156f, -0.03f, true, 0.062f, -0.255f, 0.326f, 0.110f, 0.242f, 0.278f);
}

void BuildAircraftMesh_HeavyPropliner(MeshData &m)
{
	// Classic 4-engine propliner (DC-4 / Constellation style: Coleman Count, Ploddyphut 500)
	Color fuse(0.78f, 0.80f, 0.84f, 0.0f);
	Color alum(0.56f, 0.60f, 0.66f, 0.0f);
	Color glass(0.05f, 0.11f, 0.20f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.39f, 0.094f, 0.006f, 0.006f, 0.0f },
		{ -0.33f, 0.106f, 0.046f, 0.046f, 0.0f },
		{ -0.22f, 0.116f, 0.064f, 0.064f, 0.12f },
		{  0.19f, 0.116f, 0.064f, 0.064f, 0.12f },
		{  0.32f, 0.122f, 0.040f, 0.042f, 0.0f },
		{  0.41f, 0.132f, 0.010f, 0.012f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, fuse, 0.0f, &alum, 1.0f);
	AddCockpitWindshield(m, -0.315f, -0.235f, 0.128f, 0.158f, 0.046f, 0.056f, glass, fuse);
	AddCabinWindowsAndCheatline(m, -0.19f, 0.18f, 0.132f, 0.063f, 0.017f, 0.036f, 0.018f, glass, true, 0.108f, 0.022f, liv);

	// Wing-root belly fairing blister
	const FuselageStation st_fairing[3] = {
		{ -0.14f, 0.072f, 0.048f, 0.018f, 0.4f },
		{ -0.02f, 0.070f, 0.072f, 0.024f, 0.4f },
		{  0.10f, 0.074f, 0.046f, 0.016f, 0.4f },
	};
	AddLoftedFuselageZ(m, st_fairing, 3, 10, alum, 1.0f);

	// Broad slightly-dihedral wings with 4 detailed radial engines
	AddWingPanel(m, 0.052f, 0.460f, -0.120f, 0.070f, -0.030f, 0.080f, 0.094f, 0.118f, 0.032f, 0.013f, alum, 1.0f);
	AddPropEnginePodDetailed(m, Vector3(-0.155f, 0.096f, -0.148f), 0.028f, 0.105f, 0.060f, 3, alum);
	AddPropEnginePodDetailed(m, Vector3( 0.155f, 0.096f, -0.148f), 0.028f, 0.105f, 0.060f, 3, alum);
	AddPropEnginePodDetailed(m, Vector3(-0.295f, 0.108f, -0.112f), 0.025f, 0.096f, 0.056f, 3, alum);
	AddPropEnginePodDetailed(m, Vector3( 0.295f, 0.108f, -0.112f), 0.025f, 0.096f, 0.056f, 3, alum);

	// Swept tailplane + iconic Constellation twin outboard tail fins + tall center fin
	AddWingPanel(m, 0.024f, 0.180f, 0.275f, 0.365f, 0.310f, 0.382f, 0.132f, 0.144f, 0.018f, 0.009f, fuse, 0.0f);
	AddVerticalFinWithFillet(m, 0.16f, 0.225f, 0.385f, 0.315f, 0.398f, 0.138f, 0.292f, 0.014f, 0.007f, liv, 0.0f);
	AddCantedVerticalFin(m, -1.0f, -0.175f, -0.175f, 0.312f, 0.380f, 0.326f, 0.386f, 0.108f, 0.195f, 0.006f, liv, 0.0f);
	AddCantedVerticalFin(m,  1.0f,  0.175f,  0.175f, 0.312f, 0.380f, 0.326f, 0.386f, 0.108f, 0.195f, 0.006f, liv, 0.0f);
	AddBellyBeacon(m, 0.048f, -0.02f);
	AddAircraftNavLights(m, 0.466f, 0.118f, 0.025f, true, 0.088f, -0.388f, 0.415f, 0.132f, 0.298f, 0.352f);
}

void BuildAircraftMesh_RegionalJet(MeshData &m)
{
	// Compact T-tail rear-engine regional jet (CRJ / ERJ / F28 / FFP Dart)
	Color white(0.79f, 0.81f, 0.85f, 0.0f);
	Color alum(0.56f, 0.60f, 0.66f, 0.0f);
	Color glass(0.05f, 0.10f, 0.19f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.37f, 0.086f, 0.005f, 0.005f, 0.0f },
		{ -0.31f, 0.098f, 0.038f, 0.040f, 0.0f },
		{ -0.21f, 0.110f, 0.055f, 0.057f, 0.12f },
		{  0.19f, 0.110f, 0.055f, 0.057f, 0.12f },
		{  0.29f, 0.118f, 0.034f, 0.036f, 0.0f },
		{  0.37f, 0.126f, 0.010f, 0.012f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, white, 0.0f, &alum, 1.0f);
	AddCockpitWindshield(m, -0.295f, -0.220f, 0.118f, 0.146f, 0.040f, 0.049f, glass, white);
	AddCabinWindowsAndCheatline(m, -0.175f, 0.145f, 0.126f, 0.054f, 0.016f, 0.032f, 0.015f, glass, true, 0.104f, 0.020f, liv);

	// Clean swept dihedral airfoil wings + blended upturned winglets + flap track fairings
	AddWingPanel(m, 0.044f, 0.388f, -0.045f, 0.102f, 0.092f, 0.162f, 0.084f, 0.110f, 0.024f, 0.011f, alum, 1.0f);
	AddWinglet(m, 0.386f, 0.110f, 0.092f, 0.160f, 0.052f, 0.014f, 0.034f, 0.010f, liv, 0.0f);
	AddFlapTrackFairings(m, 2, 0.14f, 0.27f, 0.086f, 0.096f, 0.116f, 0.144f, 0.045f, alum);

	// Rear fuselage-mounted twin jet pods on sculpted horizontal pylons
	AddTurbofanPodDetailed(m, Vector3(-0.094f, 0.132f, 0.215f), 0.028f, 0.140f, liv, 0.0f, true, Vector3(-0.044f, 0.128f, 0.215f), alum, true);
	AddTurbofanPodDetailed(m, Vector3( 0.094f, 0.132f, 0.215f), 0.028f, 0.140f, liv, 0.0f, true, Vector3( 0.044f, 0.128f, 0.215f), alum, true);

	// Swept T-tail vertical fin with dorsal fillet + bullet fairing cone + horizontal stabilizer
	AddVerticalFinWithFillet(m, 0.14f, 0.205f, 0.335f, 0.292f, 0.385f, 0.128f, 0.280f, 0.014f, 0.008f, liv, 0.0f);
	AddTaperedFuselageZ(m, 0.268f, 0.402f, 0.278f, 0.278f, 0.006f, 0.006f, 0.010f, 0.010f, 8, white, 0.0f);
	AddWingPanel(m, 0.008f, 0.165f, 0.290f, 0.372f, 0.340f, 0.404f, 0.278f, 0.272f, 0.016f, 0.009f, white, 0.0f);
	AddBellyBeacon(m, 0.052f, 0.00f);
	AddAircraftNavLights(m, 0.400f, 0.114f, 0.125f, true, 0.086f, -0.370f, 0.376f, 0.126f, 0.286f, 0.342f);
}

void BuildAircraftMesh_NarrowbodyJet(MeshData &m)
{
	// Classic twin-engine medium airliner (737 / A320 class)
	Color white(0.78f, 0.80f, 0.84f, 0.0f);
	Color alu(0.54f, 0.58f, 0.64f, 0.0f);
	Color glass(0.05f, 0.10f, 0.19f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.44f, 0.090f, 0.006f, 0.006f, 0.0f },
		{ -0.37f, 0.104f, 0.048f, 0.048f, 0.0f },
		{ -0.26f, 0.116f, 0.068f, 0.069f, 0.10f },
		{  0.23f, 0.116f, 0.068f, 0.069f, 0.10f },
		{  0.34f, 0.124f, 0.042f, 0.044f, 0.0f },
		{  0.44f, 0.132f, 0.010f, 0.012f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, white, 0.0f, &alu, 1.0f);
	AddCockpitWindshield(m, -0.352f, -0.265f, 0.128f, 0.158f, 0.050f, 0.060f, glass, white);
	AddCabinWindowsAndCheatline(m, -0.22f, 0.20f, 0.134f, 0.067f, 0.018f, 0.034f, 0.016f, glass, true, 0.108f, 0.022f, liv);
	AddSatcomDome(m, 0.186f, 0.03f, 0.018f, 0.034f);

	// Belly wing-box fairing blister
	const FuselageStation st_fairing[3] = {
		{ -0.15f, 0.068f, 0.054f, 0.018f, 0.4f },
		{ -0.01f, 0.065f, 0.078f, 0.026f, 0.4f },
		{  0.14f, 0.070f, 0.050f, 0.018f, 0.4f },
	};
	AddLoftedFuselageZ(m, st_fairing, 3, 10, alu, 1.0f);

	// Swept dihedral airfoil wings + blended winglets + 3 flap-track canoes + pylon-mounted turbofans
	AddWingPanel(m, 0.055f, 0.468f, -0.085f, 0.112f, 0.085f, 0.175f, 0.082f, 0.118f, 0.032f, 0.013f, Color(0.72f, 0.75f, 0.80f), 1.0f);
	AddWinglet(m, 0.466f, 0.118f, 0.085f, 0.172f, 0.064f, 0.018f, 0.042f, 0.012f, liv, 0.0f);
	AddFlapTrackFairings(m, 3, 0.14f, 0.36f, 0.084f, 0.104f, 0.125f, 0.158f, 0.052f, alu);

	AddTurbofanPodDetailed(m, Vector3(-0.195f, 0.060f, -0.025f), 0.035f, 0.150f, alu, 1.0f, true, Vector3(-0.195f, 0.092f, 0.005f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.195f, 0.060f, -0.025f), 0.035f, 0.150f, alu, 1.0f, true, Vector3( 0.195f, 0.092f, 0.005f), alu);

	// Swept horizontal tailplane + dorsal-fillet vertical fin
	AddWingPanel(m, 0.024f, 0.188f, 0.282f, 0.385f, 0.352f, 0.425f, 0.128f, 0.142f, 0.020f, 0.010f, white, 0.0f);
	AddVerticalFinWithFillet(m, 0.17f, 0.252f, 0.402f, 0.335f, 0.428f, 0.132f, 0.315f, 0.016f, 0.008f, liv, 0.0f);
	AddBellyBeacon(m, 0.044f, 0.01f);
	AddAircraftNavLights(m, 0.484f, 0.122f, 0.128f, true, 0.088f, -0.440f, 0.446f, 0.132f, 0.320f, 0.380f);
}

void BuildAircraftMesh_WidebodyTrijet(MeshData &m)
{
	// Widebody 3-engine airliner (DC-10 / MD-11 / L-1011 class)
	Color white(0.78f, 0.80f, 0.84f, 0.0f);
	Color alu(0.54f, 0.58f, 0.64f, 0.0f);
	Color glass(0.05f, 0.10f, 0.19f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.49f, 0.098f, 0.006f, 0.006f, 0.0f },
		{ -0.41f, 0.114f, 0.056f, 0.056f, 0.0f },
		{ -0.29f, 0.128f, 0.085f, 0.085f, 0.10f },
		{  0.26f, 0.128f, 0.085f, 0.085f, 0.10f },
		{  0.39f, 0.136f, 0.050f, 0.050f, 0.0f },
		{  0.49f, 0.144f, 0.014f, 0.014f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, white, 0.0f, &alu, 1.0f);
	AddCockpitWindshield(m, -0.392f, -0.298f, 0.142f, 0.176f, 0.058f, 0.072f, glass, white);
	AddCabinWindowsAndCheatline(m, -0.25f, 0.22f, 0.150f, 0.084f, 0.019f, 0.036f, 0.017f, glass, true, 0.118f, 0.024f, liv);

	const FuselageStation st_fairing[3] = {
		{ -0.17f, 0.072f, 0.068f, 0.022f, 0.4f },
		{ -0.02f, 0.068f, 0.096f, 0.028f, 0.4f },
		{  0.14f, 0.074f, 0.064f, 0.020f, 0.4f },
	};
	AddLoftedFuselageZ(m, st_fairing, 3, 10, alu, 1.0f);

	// Broad widebody swept dihedral wings + winglets + 4 flap track canoes + 2 underwing turbofans
	AddWingPanel(m, 0.072f, 0.530f, -0.105f, 0.125f, 0.092f, 0.195f, 0.088f, 0.128f, 0.036f, 0.014f, Color(0.72f, 0.75f, 0.80f), 1.0f);
	AddWinglet(m, 0.528f, 0.128f, 0.092f, 0.192f, 0.068f, 0.020f, 0.046f, 0.013f, liv, 0.0f);
	AddFlapTrackFairings(m, 4, 0.16f, 0.42f, 0.094f, 0.118f, 0.135f, 0.175f, 0.060f, alu);
	AddTurbofanPodDetailed(m, Vector3(-0.225f, 0.062f, -0.035f), 0.041f, 0.170f, alu, 1.0f, true, Vector3(-0.225f, 0.098f, 0.002f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.225f, 0.062f, -0.035f), 0.041f, 0.170f, alu, 1.0f, true, Vector3( 0.225f, 0.098f, 0.002f), alu);

	// Swept tailplane + iconic #2 S-duct engine built straight into the vertical tail fin!
	AddWingPanel(m, 0.028f, 0.218f, 0.320f, 0.432f, 0.402f, 0.484f, 0.140f, 0.154f, 0.022f, 0.010f, white, 0.0f);
	AddVerticalFinWithFillet(m, 0.19f, 0.272f, 0.445f, 0.365f, 0.478f, 0.145f, 0.352f, 0.018f, 0.009f, liv, 0.0f);
	AddTurbofanPodDetailed(m, Vector3(0.0f, 0.232f, 0.355f), 0.041f, 0.205f, alu, 1.0f);
	AddBellyBeacon(m, 0.044f, 0.01f);
	AddAircraftNavLights(m, 0.548f, 0.132f, 0.142f, true, 0.098f, -0.490f, 0.496f, 0.144f, 0.358f, 0.422f);
}

void BuildAircraftMesh_WidebodyTwin(MeshData &m)
{
	// Long-haul high-bypass widebody twinjet (Boeing 777 / A330 / A350 class)
	Color white(0.79f, 0.81f, 0.85f, 0.0f);
	Color alu(0.55f, 0.59f, 0.65f, 0.0f);
	Color mask(0.04f, 0.08f, 0.14f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.53f, 0.100f, 0.006f, 0.006f, 0.0f },
		{ -0.44f, 0.118f, 0.060f, 0.060f, 0.0f },
		{ -0.31f, 0.132f, 0.090f, 0.092f, 0.10f },
		{  0.29f, 0.132f, 0.090f, 0.092f, 0.10f },
		{  0.42f, 0.140f, 0.052f, 0.054f, 0.0f },
		{  0.53f, 0.148f, 0.011f, 0.014f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, white, 0.0f, &alu, 1.0f);
	// A350-style sleek dark raccoon mask framing cockpit glazing
	AddCockpitWindshield(m, -0.432f, -0.325f, 0.146f, 0.180f, 0.064f, 0.078f, mask, mask);
	AddCabinWindowsAndCheatline(m, -0.27f, 0.26f, 0.156f, 0.089f, 0.019f, 0.036f, 0.017f, mask, true, 0.122f, 0.024f, liv);
	AddSatcomDome(m, 0.226f, -0.02f, 0.022f, 0.044f);
	AddSatcomDome(m, 0.224f,  0.18f, 0.016f, 0.026f);

	const FuselageStation st_fairing[3] = {
		{ -0.18f, 0.074f, 0.074f, 0.024f, 0.4f },
		{ -0.02f, 0.070f, 0.104f, 0.030f, 0.4f },
		{  0.16f, 0.076f, 0.068f, 0.022f, 0.4f },
	};
	AddLoftedFuselageZ(m, st_fairing, 3, 10, alu, 1.0f);

	// High-aspect swept dihedral raked wings + 4 flap track canoes + oversized high-bypass turbofans
	AddWingPanel(m, 0.076f, 0.568f, -0.115f, 0.132f, 0.120f, 0.222f, 0.090f, 0.134f, 0.036f, 0.013f, Color(0.73f, 0.76f, 0.81f), 1.0f);
	AddWinglet(m, 0.566f, 0.134f, 0.120f, 0.218f, 0.056f, 0.034f, 0.054f, 0.011f, liv, 0.0f);
	AddFlapTrackFairings(m, 4, 0.17f, 0.45f, 0.094f, 0.120f, 0.145f, 0.198f, 0.064f, alu);
	AddTurbofanPodDetailed(m, Vector3(-0.235f, 0.068f, -0.045f), 0.052f, 0.190f, liv, 0.0f, true, Vector3(-0.235f, 0.102f, -0.005f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.235f, 0.068f, -0.045f), 0.052f, 0.190f, liv, 0.0f, true, Vector3( 0.235f, 0.102f, -0.005f), alu);

	AddWingPanel(m, 0.028f, 0.228f, 0.348f, 0.462f, 0.432f, 0.514f, 0.144f, 0.158f, 0.022f, 0.010f, white, 0.0f);
	AddVerticalFinWithFillet(m, 0.22f, 0.305f, 0.478f, 0.402f, 0.516f, 0.148f, 0.372f, 0.018f, 0.009f, liv, 0.0f);
	AddBellyBeacon(m, 0.044f, 0.02f);
	AddAircraftNavLights(m, 0.600f, 0.142f, 0.175f, true, 0.100f, -0.530f, 0.536f, 0.148f, 0.378f, 0.456f);
}

void BuildAircraftMesh_JumboJet(MeshData &m)
{
	// Iconic Boeing 747 humped upper-deck 4-engine jumbo
	Color white(0.79f, 0.81f, 0.85f, 0.0f);
	Color alu(0.54f, 0.58f, 0.64f, 0.0f);
	Color glass(0.05f, 0.10f, 0.19f, 0.0f);
	Color liv = AirLivery(0.96f);

	// Wide lower deck
	FuselageStation st_lo[6] = {
		{ -0.56f, 0.100f, 0.006f, 0.006f, 0.0f },
		{ -0.47f, 0.118f, 0.062f, 0.060f, 0.0f },
		{ -0.34f, 0.132f, 0.094f, 0.090f, 0.12f },
		{  0.31f, 0.132f, 0.094f, 0.090f, 0.12f },
		{  0.45f, 0.140f, 0.054f, 0.052f, 0.0f },
		{  0.56f, 0.148f, 0.012f, 0.014f, 0.0f },
	};
	AddLoftedFuselageZ(m, st_lo, 6, 16, white, 0.0f, &alu, 1.0f);

	// Iconic smooth lofted raised 747 upper-deck hump
	FuselageStation st_hi[5] = {
		{ -0.43f, 0.165f, 0.016f, 0.014f, 0.0f },
		{ -0.35f, 0.200f, 0.058f, 0.048f, 0.0f },
		{ -0.24f, 0.214f, 0.074f, 0.058f, 0.0f },
		{ -0.02f, 0.212f, 0.074f, 0.058f, 0.0f },
		{  0.14f, 0.162f, 0.044f, 0.028f, 0.0f },
	};
	AddLoftedFuselageZ(m, st_hi, 5, 14, white, 0.0f);
	AddCockpitWindshield(m, -0.388f, -0.305f, 0.212f, 0.242f, 0.050f, 0.062f, glass, white);
	AddCabinWindowsAndCheatline(m, -0.27f, -0.03f, 0.224f, 0.073f, 0.015f, 0.032f, 0.015f, glass, false);
	AddCabinWindowsAndCheatline(m, -0.30f,  0.27f, 0.156f, 0.093f, 0.018f, 0.036f, 0.017f, glass, true, 0.124f, 0.026f, liv);
	AddSatcomDome(m, 0.270f, -0.14f, 0.020f, 0.040f);

	const FuselageStation st_fairing[3] = {
		{ -0.20f, 0.074f, 0.076f, 0.024f, 0.4f },
		{ -0.01f, 0.070f, 0.108f, 0.030f, 0.4f },
		{  0.18f, 0.076f, 0.072f, 0.022f, 0.4f },
	};
	AddLoftedFuselageZ(m, st_fairing, 3, 10, alu, 1.0f);

	// Huge swept dihedral wings + winglets + 4 flap track canoes + 4 pylon-mounted turbofans
	AddWingPanel(m, 0.078f, 0.608f, -0.125f, 0.142f, 0.152f, 0.265f, 0.090f, 0.132f, 0.038f, 0.014f, alu, 1.0f);
	AddWinglet(m, 0.606f, 0.132f, 0.152f, 0.260f, 0.068f, 0.020f, 0.046f, 0.012f, liv, 0.0f);
	AddFlapTrackFairings(m, 4, 0.18f, 0.48f, 0.094f, 0.120f, 0.160f, 0.232f, 0.066f, alu);
	AddTurbofanPodDetailed(m, Vector3(-0.225f, 0.062f, -0.055f), 0.042f, 0.170f, alu, 1.0f, true, Vector3(-0.225f, 0.098f, -0.012f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.225f, 0.062f, -0.055f), 0.042f, 0.170f, alu, 1.0f, true, Vector3( 0.225f, 0.098f, -0.012f), alu);
	AddTurbofanPodDetailed(m, Vector3(-0.405f, 0.076f,  0.055f), 0.038f, 0.155f, alu, 1.0f, true, Vector3(-0.405f, 0.112f,  0.092f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.405f, 0.076f,  0.055f), 0.038f, 0.155f, alu, 1.0f, true, Vector3( 0.405f, 0.112f,  0.092f), alu);

	AddWingPanel(m, 0.028f, 0.245f, 0.368f, 0.492f, 0.460f, 0.552f, 0.144f, 0.158f, 0.024f, 0.011f, white, 0.0f);
	AddVerticalFinWithFillet(m, 0.24f, 0.322f, 0.508f, 0.432f, 0.556f, 0.148f, 0.392f, 0.019f, 0.010f, liv, 0.0f);
	AddBellyBeacon(m, 0.044f, 0.02f);
	AddAircraftNavLights(m, 0.626f, 0.136f, 0.208f, true, 0.100f, -0.560f, 0.566f, 0.148f, 0.398f, 0.494f);
}

void BuildAircraftMesh_SuperJumbo(MeshData &m)
{
	// Full-length double-decker 4-engine A380 class (>=350 pax)
	Color white(0.80f, 0.82f, 0.86f, 0.0f);
	Color alu(0.55f, 0.59f, 0.65f, 0.0f);
	Color glass(0.05f, 0.10f, 0.19f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.59f, 0.122f, 0.008f, 0.008f, 0.0f },
		{ -0.49f, 0.144f, 0.068f, 0.082f, 0.0f },
		{ -0.34f, 0.165f, 0.100f, 0.122f, 0.10f },
		{  0.34f, 0.165f, 0.100f, 0.122f, 0.10f },
		{  0.48f, 0.174f, 0.056f, 0.068f, 0.0f },
		{  0.59f, 0.184f, 0.012f, 0.016f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 18, white, 0.0f, &alu, 1.0f);
	// Lower-nose cockpit + full-length twin decks of individual windows!
	AddCockpitWindshield(m, -0.502f, -0.405f, 0.146f, 0.182f, 0.062f, 0.080f, glass, white);
	AddCabinWindowsAndCheatline(m, -0.32f, 0.31f, 0.170f, 0.099f, 0.016f, 0.036f, 0.017f, glass, true, 0.138f, 0.024f, liv);
	AddCabinWindowsAndCheatline(m, -0.30f, 0.28f, 0.218f, 0.092f, 0.016f, 0.036f, 0.017f, glass, false);
	AddSatcomDome(m, 0.288f, -0.04f, 0.024f, 0.048f);

	const FuselageStation st_fairing[3] = {
		{ -0.22f, 0.076f, 0.084f, 0.026f, 0.4f },
		{ -0.01f, 0.072f, 0.118f, 0.032f, 0.4f },
		{  0.20f, 0.078f, 0.078f, 0.024f, 0.4f },
	};
	AddLoftedFuselageZ(m, st_fairing, 3, 10, alu, 1.0f);

	// Massive broad dihedral wings + double-ended A380 wingtip fences + 5 flap track canoes + 4 huge turbofans
	AddWingPanel(m, 0.082f, 0.646f, -0.145f, 0.152f, 0.152f, 0.274f, 0.094f, 0.142f, 0.042f, 0.015f, alu, 1.0f);
	AddWinglet(m, 0.644f, 0.142f, 0.152f, 0.268f,  0.046f, 0.004f, 0.036f, 0.012f, liv, 0.0f);
	AddWinglet(m, 0.644f, 0.142f, 0.168f, 0.258f, -0.030f, 0.004f, 0.024f, 0.012f, liv, 0.0f);
	AddFlapTrackFairings(m, 5, 0.18f, 0.54f, 0.100f, 0.132f, 0.172f, 0.248f, 0.068f, alu);

	AddTurbofanPodDetailed(m, Vector3(-0.235f, 0.064f, -0.062f), 0.048f, 0.184f, alu, 1.0f, true, Vector3(-0.235f, 0.104f, -0.018f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.235f, 0.064f, -0.062f), 0.048f, 0.184f, alu, 1.0f, true, Vector3( 0.235f, 0.104f, -0.018f), alu);
	AddTurbofanPodDetailed(m, Vector3(-0.425f, 0.082f,  0.056f), 0.044f, 0.168f, alu, 1.0f, true, Vector3(-0.425f, 0.122f,  0.095f), alu);
	AddTurbofanPodDetailed(m, Vector3( 0.425f, 0.082f,  0.056f), 0.044f, 0.168f, alu, 1.0f, true, Vector3( 0.425f, 0.122f,  0.095f), alu);

	AddWingPanel(m, 0.030f, 0.265f, 0.398f, 0.522f, 0.482f, 0.584f, 0.176f, 0.192f, 0.025f, 0.011f, white, 0.0f);
	AddVerticalFinWithFillet(m, 0.26f, 0.342f, 0.538f, 0.462f, 0.588f, 0.182f, 0.432f, 0.020f, 0.010f, liv, 0.0f);
	AddBellyBeacon(m, 0.044f, 0.02f);
	AddAircraftNavLights(m, 0.656f, 0.142f, 0.215f, true, 0.122f, -0.590f, 0.596f, 0.184f, 0.438f, 0.525f);
}

void BuildAircraftMesh_LightCargoFreighter(MeshData &m)
{
	// High-wing boxy cargo plane (C-130 / ATR-F style: small freight or high-mail combi)
	Color cargo_grey(0.58f, 0.61f, 0.65f, 0.0f);
	Color dark_metal(0.32f, 0.35f, 0.40f, 0.0f);
	Color hazard_orange(0.94f, 0.48f, 0.12f, 0.0f);
	Color glass(0.05f, 0.11f, 0.20f, 0.0f);
	Color liv = AirLivery(0.95f);

	// Muscular boxy flat-belly cargo fuselage + sculpted radome nose + upswept rear ramp!
	FuselageStation st[6] = {
		{ -0.37f, 0.088f, 0.012f, 0.012f, 0.0f },
		{ -0.30f, 0.100f, 0.056f, 0.054f, 0.25f },
		{ -0.22f, 0.104f, 0.072f, 0.064f, 0.55f },
		{  0.20f, 0.104f, 0.072f, 0.064f, 0.55f },
		{  0.30f, 0.126f, 0.046f, 0.042f, 0.35f },
		{  0.40f, 0.148f, 0.014f, 0.018f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 12, cargo_grey, 1.0f);
	// Reinforced cargo stripes, loading door frame & NO passenger windows
	m.add_box(Vector3(0.0f, 0.096f, -0.02f), Vector3(0.148f, 0.020f, 0.42f), hazard_orange, 0.0f);
	m.add_box(Vector3(0.0f, 0.122f, -0.02f), Vector3(0.146f, 0.020f, 0.42f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.112f,  0.04f), Vector3(0.150f, 0.068f, 0.135f), dark_metal, 3.0f);
	// Heavy cockpit brow windshield
	AddCockpitWindshield(m, -0.312f, -0.232f, 0.118f, 0.154f, 0.052f, 0.064f, glass, dark_metal);
	// Aerodynamic side landing-gear sponson pods + rear ramp hinge strakes
	const FuselageStation st_sponson[4] = {
		{ -0.10f, 0.052f, 0.012f, 0.014f, 0.4f },
		{ -0.05f, 0.052f, 0.026f, 0.028f, 0.5f },
		{  0.07f, 0.052f, 0.026f, 0.028f, 0.5f },
		{  0.12f, 0.054f, 0.010f, 0.012f, 0.4f },
	};
	for (float s : { -1.0f, 1.0f }) {
		AddLoftedFuselageZ(m, st_sponson, 4, 8, dark_metal, 1.0f, nullptr, 1.0f, s * 0.078f);
	}
	// Rear ventral stabilizer strakes
	AddCantedVerticalFin(m, -1.0f, -0.022f, -0.038f, 0.25f, 0.34f, 0.27f, 0.35f, 0.102f, 0.082f, 0.005f, dark_metal, 1.0f);
	AddCantedVerticalFin(m,  1.0f,  0.022f,  0.038f, 0.25f, 0.34f, 0.27f, 0.35f, 0.102f, 0.082f, 0.005f, dark_metal, 1.0f);

	// High shoulder-mounted wings + twin heavy 4-blade turboprop engines
	AddWingPanel(m, 0.048f, 0.456f, -0.122f, 0.048f, -0.072f, 0.048f, 0.160f, 0.166f, 0.032f, 0.016f, dark_metal, 1.0f);
	AddPropEnginePodDetailed(m, Vector3(-0.192f, 0.150f, -0.132f), 0.032f, 0.120f, 0.072f, 4, liv);
	AddPropEnginePodDetailed(m, Vector3( 0.192f, 0.150f, -0.132f), 0.032f, 0.120f, 0.072f, 4, liv);

	// Tall squared-off cargo tailplane & high vertical fin with dorsal fillet
	AddWingPanel(m, 0.022f, 0.185f, 0.282f, 0.372f, 0.302f, 0.374f, 0.148f, 0.152f, 0.020f, 0.012f, cargo_grey, 1.0f);
	AddVerticalFinWithFillet(m, 0.15f, 0.232f, 0.390f, 0.312f, 0.396f, 0.148f, 0.326f, 0.018f, 0.011f, liv, 0.0f);
	AddAircraftNavLights(m, 0.462f, 0.166f, -0.01f, true, 0.086f, -0.370f, 0.405f, 0.148f, 0.332f, 0.354f);
}

void BuildAircraftMesh_HeavyCargoFreighter(MeshData &m)
{
	// 4-engine heavy widebody freighter (747F / An-124 style: large freight refit or heavy combi)
	Color steel_grey(0.70f, 0.73f, 0.78f, 0.0f);
	Color dark_metal(0.30f, 0.33f, 0.39f, 0.0f);
	Color hazard_amber(0.96f, 0.56f, 0.12f, 0.0f);
	Color glass(0.05f, 0.10f, 0.19f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.54f, 0.102f, 0.008f, 0.008f, 0.0f },
		{ -0.45f, 0.122f, 0.068f, 0.066f, 0.0f },
		{ -0.32f, 0.136f, 0.096f, 0.093f, 0.22f },
		{  0.30f, 0.136f, 0.096f, 0.093f, 0.22f },
		{  0.43f, 0.144f, 0.056f, 0.054f, 0.0f },
		{  0.54f, 0.156f, 0.014f, 0.016f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, steel_grey, 1.0f);
	// Raised forward freighter flight-deck dome + hinged nose-visor seam + cargo doors & stripes
	FuselageStation st_h[4] = {
		{ -0.40f, 0.178f, 0.018f, 0.016f, 0.0f },
		{ -0.33f, 0.208f, 0.060f, 0.044f, 0.0f },
		{ -0.20f, 0.214f, 0.070f, 0.050f, 0.0f },
		{ -0.09f, 0.172f, 0.044f, 0.026f, 0.0f },
	};
	AddLoftedFuselageZ(m, st_h, 4, 12, steel_grey, 1.0f);
	AddCockpitWindshield(m, -0.372f, -0.295f, 0.214f, 0.244f, 0.050f, 0.062f, glass, dark_metal);
	m.add_box(Vector3(0.0f, 0.128f, -0.378f), Vector3(0.184f, 0.016f, 0.022f), dark_metal, 3.0f); // nose visor hinge
	m.add_box(Vector3(0.0f, 0.106f, -0.02f), Vector3(0.194f, 0.026f, 0.60f), hazard_amber, 0.0f);
	m.add_box(Vector3(0.0f, 0.136f, -0.02f), Vector3(0.192f, 0.024f, 0.60f), liv, 0.0f);
	m.add_box(Vector3(0.0f, 0.135f,  0.10f), Vector3(0.196f, 0.094f, 0.18f), dark_metal, 3.0f); // aft side cargo door

	AddWingPanel(m, 0.078f, 0.588f, -0.115f, 0.140f, 0.132f, 0.244f, 0.092f, 0.126f, 0.040f, 0.015f, Color(0.56f, 0.60f, 0.66f), 1.0f);
	AddWinglet(m, 0.586f, 0.126f, 0.132f, 0.240f, 0.062f, 0.016f, 0.042f, 0.012f, liv, 0.0f);
	AddFlapTrackFairings(m, 4, 0.18f, 0.47f, 0.094f, 0.116f, 0.150f, 0.214f, 0.062f, dark_metal);
	AddTurbofanPodDetailed(m, Vector3(-0.225f, 0.062f, -0.050f), 0.044f, 0.175f, dark_metal, 1.0f, true, Vector3(-0.225f, 0.098f, -0.008f), dark_metal);
	AddTurbofanPodDetailed(m, Vector3( 0.225f, 0.062f, -0.050f), 0.044f, 0.175f, dark_metal, 1.0f, true, Vector3( 0.225f, 0.098f, -0.008f), dark_metal);
	AddTurbofanPodDetailed(m, Vector3(-0.395f, 0.076f,  0.055f), 0.040f, 0.158f, dark_metal, 1.0f, true, Vector3(-0.395f, 0.112f,  0.092f), dark_metal);
	AddTurbofanPodDetailed(m, Vector3( 0.395f, 0.076f,  0.055f), 0.040f, 0.158f, dark_metal, 1.0f, true, Vector3( 0.395f, 0.112f,  0.092f), dark_metal);

	AddWingPanel(m, 0.028f, 0.236f, 0.350f, 0.472f, 0.440f, 0.532f, 0.148f, 0.160f, 0.024f, 0.011f, steel_grey, 1.0f);
	AddVerticalFinWithFillet(m, 0.22f, 0.305f, 0.488f, 0.415f, 0.536f, 0.152f, 0.386f, 0.020f, 0.011f, liv, 0.0f);
	AddBellyBeacon(m, 0.046f, 0.01f);
	AddAircraftNavLights(m, 0.606f, 0.130f, 0.192f, true, 0.102f, -0.540f, 0.546f, 0.156f, 0.392f, 0.475f);
}

void BuildAircraftMesh_SupersonicSST(MeshData &m)
{
	// Concorde-class supersonic airliner (needle droop-nose, cranked ogival delta wing, 4 afterburners)
	Color white(0.82f, 0.84f, 0.87f, 0.0f);
	Color dark_ti(0.20f, 0.22f, 0.26f, 0.0f);
	Color glass(0.04f, 0.09f, 0.17f, 0.0f);
	Color glow(1.0f, 0.54f, 0.18f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[7] = {
		{ -0.61f, 0.062f, 0.004f, 0.004f, 0.0f }, // needle droop tip
		{ -0.45f, 0.100f, 0.036f, 0.038f, 0.0f },
		{ -0.25f, 0.110f, 0.050f, 0.052f, 0.08f },
		{  0.34f, 0.110f, 0.050f, 0.052f, 0.08f },
		{  0.48f, 0.112f, 0.028f, 0.030f, 0.0f },
		{  0.56f, 0.114f, 0.010f, 0.011f, 0.0f },
		{  0.60f, 0.115f, 0.004f, 0.004f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 7, 14, white, 0.0f);
	AddCockpitWindshield(m, -0.415f, -0.315f, 0.120f, 0.146f, 0.032f, 0.044f, glass, dark_ti);
	AddCabinWindowsAndCheatline(m, -0.23f, 0.29f, 0.128f, 0.049f, 0.012f, 0.028f, 0.012f, glass, true, 0.106f, 0.017f, liv);

	// Authentic 2-stage ogival cranked DELTA wing (inner strake sweeps sharper than outer wing!)
	AddWingPanel(m, 0.040f, 0.185f, -0.210f, 0.445f,  0.085f, 0.452f, 0.086f, 0.084f, 0.026f, 0.016f, white, 0.0f);
	AddWingPanel(m, 0.183f, 0.365f,  0.085f, 0.452f,  0.290f, 0.465f, 0.084f, 0.080f, 0.016f, 0.009f, white, 0.0f);

	// 4 paired rectangular underwing Olympus afterburner engine nacelles + intake lips + glowing exhaust cones
	for (float side : { -1.0f, 1.0f }) {
		m.add_box(Vector3(side * 0.128f, 0.064f, 0.310f), Vector3(0.070f, 0.034f, 0.230f), dark_ti, 1.0f);
		m.add_box(Vector3(side * 0.128f, 0.065f, 0.194f), Vector3(0.072f, 0.030f, 0.014f), MatColor(0.10f, 0.11f, 0.14f), 3.0f);
		m.add_box(Vector3(side * 0.110f, 0.064f, 0.432f), Vector3(0.024f, 0.024f, 0.020f), glow, 5.0f);
		m.add_box(Vector3(side * 0.146f, 0.064f, 0.432f), Vector3(0.024f, 0.024f, 0.020f), glow, 5.0f);
	}

	AddVerticalFinWithFillet(m, 0.14f, 0.265f, 0.530f, 0.435f, 0.568f, 0.116f, 0.302f, 0.014f, 0.006f, liv, 0.0f);
	AddAircraftNavLights(m, 0.370f, 0.080f, 0.375f, true, 0.062f, -0.610f, 0.605f, 0.115f, 0.308f, 0.502f);
}

void BuildAircraftMesh_SupersonicHeavy(MeshData &m)
{
	// Futuristic heavy/high-cargo supersonic SST (XB-70 / Tu-144 canard + twin canted tail fins!)
	Color off_white(0.76f, 0.78f, 0.82f, 0.0f);
	Color dark_ti(0.17f, 0.19f, 0.23f, 0.0f);
	Color glass(0.04f, 0.10f, 0.19f, 0.0f);
	Color glow(0.30f, 0.84f, 1.0f, 0.0f); // Mach-3 blue-white afterburner core
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.62f, 0.072f, 0.005f, 0.005f, 0.0f },
		{ -0.44f, 0.106f, 0.042f, 0.044f, 0.0f },
		{ -0.32f, 0.118f, 0.056f, 0.058f, 0.12f },
		{  0.32f, 0.118f, 0.062f, 0.058f, 0.12f },
		{  0.48f, 0.120f, 0.036f, 0.034f, 0.0f },
		{  0.59f, 0.120f, 0.014f, 0.014f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 14, off_white, 0.0f, &dark_ti, 1.0f);
	AddCockpitWindshield(m, -0.425f, -0.325f, 0.130f, 0.160f, 0.040f, 0.052f, glass, dark_ti);
	AddCabinWindowsAndCheatline(m, -0.24f, 0.22f, 0.136f, 0.059f, 0.013f, 0.030f, 0.014f, glass, true, 0.114f, 0.020f, liv);

	// Swept forward CANARD winglets near the nose
	AddWingPanel(m, 0.044f, 0.140f, -0.435f, -0.352f, -0.382f, -0.332f, 0.120f, 0.124f, 0.014f, 0.007f, liv, 0.0f);

	// Broad cranked-arrow supersonic delta wing + downturned Mach-compression tip fins
	AddWingPanel(m, 0.048f, 0.225f, -0.175f, 0.455f, 0.080f, 0.458f, 0.092f, 0.086f, 0.028f, 0.016f, off_white, 0.0f);
	AddWingPanel(m, 0.223f, 0.428f,  0.080f, 0.458f, 0.258f, 0.464f, 0.086f, 0.082f, 0.016f, 0.009f, off_white, 0.0f);
	AddWinglet(m, 0.426f, 0.082f, 0.258f, 0.462f, -0.048f, 0.008f, 0.036f, 0.011f, liv, 0.0f);

	// Heavy underwing quad-duct afterburners
	for (float side : { -1.0f, 1.0f }) {
		m.add_box(Vector3(side * 0.142f, 0.070f, 0.305f), Vector3(0.084f, 0.042f, 0.258f), dark_ti, 1.0f);
		m.add_box(Vector3(side * 0.142f, 0.070f, 0.174f), Vector3(0.086f, 0.036f, 0.016f), MatColor(0.10f, 0.11f, 0.14f), 3.0f);
		m.add_box(Vector3(side * 0.122f, 0.070f, 0.438f), Vector3(0.028f, 0.026f, 0.022f), glow, 5.0f);
		m.add_box(Vector3(side * 0.162f, 0.070f, 0.438f), Vector3(0.028f, 0.026f, 0.022f), glow, 5.0f);
	}

	// Twin canted outward vertical tail fins
	AddCantedVerticalFin(m, -1.0f, -0.056f, -0.095f, 0.295f, 0.472f, 0.382f, 0.494f, 0.118f, 0.270f, 0.009f, liv, 0.0f);
	AddCantedVerticalFin(m,  1.0f,  0.056f,  0.095f, 0.295f, 0.472f, 0.382f, 0.494f, 0.118f, 0.270f, 0.009f, liv, 0.0f);
	AddAircraftNavLights(m, 0.438f, 0.082f, 0.365f, true, 0.072f, -0.620f, 0.596f, 0.120f, 0.274f, 0.438f);
}

void BuildAircraftMesh_LightHelicopter(MeshData &m)
{
	// Classic skid-mounted light helicopter (Tricario / Powernaut / Bell 206)
	Color metal(0.58f, 0.61f, 0.66f, 0.0f);
	Color dark_metal(0.24f, 0.26f, 0.30f, 0.0f);
	Color skid(0.14f, 0.14f, 0.16f, 0.0f);
	Color glass(0.05f, 0.14f, 0.25f, 0.0f);
	Color yellow(0.96f, 0.82f, 0.16f, 0.0f);
	Color liv = AirLivery(0.96f);

	// Tubular landing skids with curved front toe tips & 4 cross-tube struts
	for (float s : { -1.0f, 1.0f }) {
		m.add_cylinder_h(Vector3(s * 0.088f, 0.016f, -0.185f), Vector3(s * 0.088f, 0.016f, 0.135f), 0.011f, 8, skid, 3.0f);
		m.add_beam(Vector3(s * 0.088f, 0.016f, -0.185f), Vector3(s * 0.088f, 0.044f, -0.228f), 0.018f, 0.014f, skid, 3.0f);
		m.add_beam(Vector3(s * 0.088f, 0.018f, -0.10f), Vector3(s * 0.062f, 0.082f, -0.10f), 0.014f, 0.014f, metal, 1.0f);
		m.add_beam(Vector3(s * 0.088f, 0.018f,  0.06f), Vector3(s * 0.062f, 0.082f,  0.06f), 0.014f, 0.014f, metal, 1.0f);
	}

	// Sculpted teardrop cabin pod
	FuselageStation st_cab[5] = {
		{ -0.23f, 0.108f, 0.022f, 0.024f, 0.0f },
		{ -0.17f, 0.128f, 0.072f, 0.064f, 0.2f },
		{ -0.05f, 0.132f, 0.095f, 0.082f, 0.3f },
		{  0.08f, 0.132f, 0.088f, 0.076f, 0.2f },
		{  0.14f, 0.136f, 0.040f, 0.040f, 0.0f },
	};
	AddLoftedFuselageZ(m, st_cab, 5, 14, liv, 0.0f);
	// Wraparound bubble cockpit glass + mullions + sliding cabin side door seam
	AddCockpitWindshield(m, -0.215f, -0.105f, 0.118f, 0.186f, 0.070f, 0.088f, glass, dark_metal);
	for (float s : { -1.0f, 1.0f }) {
		m.add_quad_facing(
			Vector3(s * 0.096f, 0.118f, -0.06f), Vector3(s * 0.096f, 0.118f, 0.045f),
			Vector3(s * 0.094f, 0.168f,  0.045f), Vector3(s * 0.094f, 0.168f, -0.06f),
			Vector3(s, 0.1f, 0.0f), glass, Vector2(0, 0), Vector2(0.2f, 0), Vector2(0.2f, 0.2f), Vector2(0, 0.2f), 2.0f);
		m.add_beam(Vector3(s * 0.097f, 0.096f, -0.065f), Vector3(s * 0.097f, 0.172f, -0.065f), 0.005f, 0.004f, dark_metal, 1.0f);
		m.add_beam(Vector3(s * 0.097f, 0.096f,  0.048f), Vector3(s * 0.097f, 0.172f,  0.048f), 0.005f, 0.004f, dark_metal, 1.0f);
	}
	// Nose chin sensor dome + landing light
	m.add_sphere_tank(Vector3(0.0f, 0.076f, -0.185f), 0.022f, 0.018f, 0.022f, 10, dark_metal, 1.0f);
	m.add_box(Vector3(0.0f, 0.088f, -0.228f), Vector3(0.024f, 0.018f, 0.012f), MatColor(1.0f, 0.94f, 0.72f), 5.0f);

	// Overhead engine cowling, twin exhaust pipes & rotor mast + swashplate right below y=0.235f!
	const FuselageStation st_eng[4] = {
		{ -0.10f, 0.206f, 0.028f, 0.022f, 0.0f },
		{ -0.04f, 0.214f, 0.056f, 0.030f, 0.0f },
		{  0.08f, 0.212f, 0.052f, 0.028f, 0.0f },
		{  0.14f, 0.202f, 0.028f, 0.018f, 0.0f },
	};
	AddLoftedFuselageZ(m, st_eng, 4, 12, metal, 1.0f);
	m.add_cylinder_h(Vector3(-0.026f, 0.215f, 0.095f), Vector3(-0.036f, 0.220f, 0.155f), 0.010f, 8, dark_metal, 3.0f);
	m.add_cylinder_h(Vector3( 0.026f, 0.215f, 0.095f), Vector3( 0.036f, 0.220f, 0.155f), 0.010f, 8, dark_metal, 3.0f);
	// Main rotor mast + swashplate collar (aligns with rotor_mesh at y=0.235f)
	m.add_prism_cone(Vector3(0.0f, 0.205f, 0.0f), 0.026f, 0.016f, 0.032f, 8, dark_metal, 1.0f);
	m.add_prism_cone(Vector3(0.0f, 0.224f, 0.0f), 0.032f, 0.032f, 0.010f, 10, metal, 1.0f);

	// Tapered tail boom + horizontal stabilizer w/ endplates + dorsal/ventral tail fin + guarded tail rotor
	AddTaperedFuselageZ(m, 0.11f, 0.405f, 0.142f, 0.165f, 0.038f, 0.036f, 0.018f, 0.022f, 10, AirLivery(0.92f), 0.0f);
	AddWingPanel(m, 0.014f, 0.095f, 0.255f, 0.295f, 0.262f, 0.292f, 0.156f, 0.156f, 0.010f, 0.007f, yellow, 0.0f);
	m.add_box(Vector3(-0.096f, 0.158f, 0.278f), Vector3(0.007f, 0.034f, 0.028f), yellow, 0.0f);
	m.add_box(Vector3( 0.096f, 0.158f, 0.278f), Vector3(0.007f, 0.034f, 0.028f), yellow, 0.0f);
	AddVerticalFinWithFillet(m, 0.30f, 0.345f, 0.410f, 0.378f, 0.428f, 0.165f, 0.272f, 0.012f, 0.007f, yellow, 0.0f);
	m.add_box(Vector3(0.0f, 0.130f, 0.388f), Vector3(0.010f, 0.056f, 0.038f), yellow, 0.0f); // ventral tail bumper fin
	// Tail rotor hub + blades + guard ring
	m.add_cylinder_h(Vector3(0.012f, 0.206f, 0.395f), Vector3(0.034f, 0.206f, 0.395f), 0.012f, 8, metal, 1.0f);
	m.add_box(Vector3(0.032f, 0.206f, 0.395f), Vector3(0.006f, 0.088f, 0.014f), skid, 3.0f);
	m.add_box(Vector3(0.032f, 0.206f, 0.395f), Vector3(0.006f, 0.014f, 0.088f), skid, 3.0f);
	// Nav lights + tail strobe + anti-collision beacon
	AddAircraftNavLights(m, 0.100f, 0.156f, 0.278f, false, 0.0f, 0.0f, 0.432f, 0.165f, 0.276f, 0.402f);
}

void BuildAircraftMesh_HeavyHelicopter(MeshData &m)
{
	// Fast twin-turbine sponson/stub-wing heavy helicopter (Guru X2 Helicopter / S-92 / H225)
	Color dark_metal(0.30f, 0.33f, 0.38f, 0.0f);
	Color metal(0.62f, 0.65f, 0.70f, 0.0f);
	Color white(0.78f, 0.80f, 0.84f, 0.0f);
	Color glass(0.05f, 0.12f, 0.22f, 0.0f);
	Color tire(0.13f, 0.13f, 0.15f, 0.0f);
	Color hub(0.72f, 0.75f, 0.80f, 0.0f);
	Color liv = AirLivery(0.96f);

	FuselageStation st[6] = {
		{ -0.34f, 0.108f, 0.012f, 0.012f, 0.0f },
		{ -0.26f, 0.128f, 0.068f, 0.064f, 0.2f },
		{ -0.16f, 0.138f, 0.096f, 0.088f, 0.3f },
		{  0.15f, 0.138f, 0.092f, 0.086f, 0.3f },
		{  0.27f, 0.148f, 0.048f, 0.050f, 0.0f },
		{  0.37f, 0.162f, 0.026f, 0.032f, 0.0f },
	};
	AddLoftedFuselageZ(m, st, 6, 16, white, 0.0f);
	AddCockpitWindshield(m, -0.292f, -0.188f, 0.142f, 0.194f, 0.068f, 0.088f, glass, dark_metal);
	AddCabinWindowsAndCheatline(m, -0.13f, 0.13f, 0.162f, 0.093f, 0.024f, 0.046f, 0.028f, glass, true, 0.122f, 0.028f, liv);
	// Nose EO/FLIR sensor turret dome
	m.add_sphere_tank(Vector3(0.0f, 0.082f, -0.265f), 0.025f, 0.022f, 0.025f, 10, dark_metal, 1.0f);

	// Aerodynamic side sponson fuel pods + stub wings + wheeled tricycle gear
	const FuselageStation st_sponson[4] = {
		{ -0.13f, 0.072f, 0.016f, 0.016f, 0.4f },
		{ -0.08f, 0.072f, 0.046f, 0.030f, 0.4f },
		{  0.09f, 0.072f, 0.046f, 0.030f, 0.4f },
		{  0.14f, 0.074f, 0.014f, 0.014f, 0.4f },
	};
	for (float s : { -1.0f, 1.0f }) {
		AddLoftedFuselageZ(m, st_sponson, 4, 10, dark_metal, 1.0f, nullptr, 1.0f, s * 0.135f);
		m.add_beam(Vector3(s * 0.145f, 0.056f, 0.04f), Vector3(s * 0.140f, 0.028f, 0.04f), 0.012f, 0.012f, metal, 1.0f);
		m.add_cylinder_h(Vector3(s * 0.124f, 0.026f, 0.04f), Vector3(s * 0.152f, 0.026f, 0.04f), 0.024f, 10, tire, 3.0f);
		m.add_cylinder_h(Vector3(s * 0.150f, 0.026f, 0.04f), Vector3(s * 0.155f, 0.026f, 0.04f), 0.011f, 8, hub, 1.0f);
	}
	m.add_cylinder_h(Vector3(-0.012f, 0.022f, -0.245f), Vector3(0.012f, 0.022f, -0.245f), 0.019f, 10, tire, 3.0f);
	m.add_beam(Vector3(0.0f, 0.072f, -0.235f), Vector3(0.0f, 0.022f, -0.245f), 0.010f, 0.010f, metal, 1.0f);
	AddWingPanel(m, 0.078f, 0.286f, -0.082f, 0.022f, -0.052f, 0.020f, 0.125f, 0.130f, 0.020f, 0.010f, liv, 0.0f);

	// Twin sculpted overhead turbine engine nacelles + rotor mast/swashplate below y=0.245f!
	const FuselageStation st_turb[4] = {
		{ -0.11f, 0.220f, 0.024f, 0.022f, 0.0f },
		{ -0.06f, 0.224f, 0.036f, 0.030f, 0.0f },
		{  0.09f, 0.224f, 0.034f, 0.028f, 0.0f },
		{  0.15f, 0.220f, 0.018f, 0.018f, 0.0f },
	};
	for (float s : { -1.0f, 1.0f }) {
		AddLoftedFuselageZ(m, st_turb, 4, 10, dark_metal, 1.0f, nullptr, 1.0f, s * 0.048f);
		m.add_cylinder_h(Vector3(s * 0.048f, 0.220f, 0.145f), Vector3(s * 0.052f, 0.220f, 0.175f), 0.014f, 8, metal, 1.0f);
	}
	m.add_box(Vector3(0.0f, 0.222f, 0.01f), Vector3(0.115f, 0.044f, 0.20f), dark_metal, 1.0f);
	// Main rotor mast + swashplate collar (aligns with rotor_mesh at y=0.245f)
	m.add_prism_cone(Vector3(0.0f, 0.220f, 0.0f), 0.032f, 0.020f, 0.026f, 10, dark_metal, 1.0f);
	m.add_prism_cone(Vector3(0.0f, 0.236f, 0.0f), 0.038f, 0.038f, 0.010f, 12, metal, 1.0f);

	// Swept horizontal tailplane w/ endplates + shrouded Fenestron tail fin
	AddWingPanel(m, 0.020f, 0.160f, 0.318f, 0.392f, 0.352f, 0.402f, 0.158f, 0.164f, 0.016f, 0.009f, liv, 0.0f);
	m.add_box(Vector3(-0.162f, 0.168f, 0.376f), Vector3(0.009f, 0.048f, 0.042f), liv, 0.0f);
	m.add_box(Vector3( 0.162f, 0.168f, 0.376f), Vector3(0.009f, 0.048f, 0.042f), liv, 0.0f);
	AddVerticalFinWithFillet(m, 0.24f, 0.315f, 0.415f, 0.365f, 0.456f, 0.156f, 0.312f, 0.018f, 0.010f, liv, 0.0f);
	// Fenestron shrouded tail-fan duct + rotor cross
	m.add_cylinder_h(Vector3(-0.022f, 0.236f, 0.398f), Vector3(0.022f, 0.236f, 0.398f), 0.038f, 12, dark_metal, 3.0f);
	m.add_cylinder_h(Vector3(-0.025f, 0.236f, 0.398f), Vector3(0.025f, 0.236f, 0.398f), 0.012f, 8, metal, 1.0f);
	AddBellyBeacon(m, 0.044f, 0.0f);
	AddAircraftNavLights(m, 0.292f, 0.130f, -0.016f, true, 0.108f, -0.340f, 0.460f, 0.162f, 0.318f, 0.412f);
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
