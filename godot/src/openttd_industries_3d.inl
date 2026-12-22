// Included inside anonymous namespace of godot/src/openttd_world_3d.cpp

inline void IndAddRotBox(MeshData &b, const Vector3 &center, const Vector3 &size, float yaw,
	const Color &col, float mat_id = 5.0f, float detail_var = 0.8f)
{
	float c = std::cos(yaw), s = std::sin(yaw);
	Vector3 ax(c, 0.0f, -s);
	Vector3 ay(0.0f, 1.0f, 0.0f);
	Vector3 az(s, 0.0f, c);
	Vector3 hx = ax * (size.x * 0.5f);
	Vector3 hy = ay * (size.y * 0.5f);
	Vector3 hz = az * (size.z * 0.5f);
	Vector3 p000 = center - hx - hy - hz;
	Vector3 p100 = center + hx - hy - hz;
	Vector3 p101 = center + hx - hy + hz;
	Vector3 p001 = center - hx - hy + hz;
	Vector3 p010 = center - hx + hy - hz;
	Vector3 p110 = center + hx + hy - hz;
	Vector3 p111 = center + hx + hy + hz;
	Vector3 p011 = center - hx + hy + hz;
	float sx = size.x, sy = size.y, sz = size.z;
	b.add_quad_facing(p010, p110, p111, p011,  ay, col, Vector2(0, 0), Vector2(sx, 0), Vector2(sx, sz), Vector2(0, sz), mat_id, detail_var);
	b.add_quad_facing(p000, p001, p101, p100, -ay, ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(0, sz), Vector2(sx, sz), Vector2(sx, 0), mat_id, detail_var);
	b.add_quad_facing(p001, p101, p111, p011,  az, ShadeCol(col, 0.94f), Vector2(0, 0), Vector2(sx, 0), Vector2(sx, sy), Vector2(0, sy), mat_id, detail_var);
	b.add_quad_facing(p100, p000, p010, p110, -az, ShadeCol(col, 0.90f), Vector2(0, 0), Vector2(sx, 0), Vector2(sx, sy), Vector2(0, sy), mat_id, detail_var);
	b.add_quad_facing(p101, p100, p110, p111,  ax, ShadeCol(col, 0.96f), Vector2(0, 0), Vector2(sz, 0), Vector2(sz, sy), Vector2(0, sy), mat_id, detail_var);
	b.add_quad_facing(p000, p001, p011, p010, -ax, ShadeCol(col, 0.88f), Vector2(0, 0), Vector2(sz, 0), Vector2(sz, sy), Vector2(0, sy), mat_id, detail_var);
}

// Centered 6-face solid strut/rail/chord connecting p0 -> p1 at any angle (no missing underside face)
inline void IndAddStrut(MeshData &b, const Vector3 &p0, const Vector3 &p1, float width, float height,
	const Color &col, float mat_id = 5.0f, float detail_var = 0.8f)
{
	Vector3 delta = p1 - p0;
	float len = delta.length();
	if (len < 1e-4f) return;
	Vector3 dir = delta / len;
	Vector3 side = dir.cross(Vector3(0.0f, 1.0f, 0.0f));
	if (side.length() < 1e-4f) side = Vector3(1.0f, 0.0f, 0.0f);
	side.normalize();
	Vector3 up = side.cross(dir).normalized();
	Vector3 hs = side * (width * 0.5f);
	Vector3 hu = up * (height * 0.5f);

	Vector3 a0 = p0 - hs - hu;
	Vector3 b0 = p0 + hs - hu;
	Vector3 a1 = p1 - hs - hu;
	Vector3 b1 = p1 + hs - hu;
	Vector3 a0t = p0 - hs + hu;
	Vector3 b0t = p0 + hs + hu;
	Vector3 a1t = p1 - hs + hu;
	Vector3 b1t = p1 + hs + hu;

	b.add_quad_facing(a0t, b0t, b1t, a1t,  up, col, Vector2(0, 0), Vector2(width, 0), Vector2(width, len), Vector2(0, len), mat_id, detail_var);
	b.add_quad_facing(a0, a1, b1, b0,     -up, ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(width, 0), Vector2(width, len), Vector2(0, len), mat_id, detail_var);
	b.add_quad_facing(a0, a0t, a1t, a1, -side, ShadeCol(col, 0.88f), Vector2(0, 0), Vector2(0, height), Vector2(len, height), Vector2(len, 0), mat_id, detail_var);
	b.add_quad_facing(b0t, b0, b1, b1t,  side, ShadeCol(col, 0.92f), Vector2(0, height), Vector2(0, 0), Vector2(len, 0), Vector2(len, height), mat_id, detail_var);
	b.add_quad_facing(a0, b0, b0t, a0t,  -dir, ShadeCol(col, 0.82f), Vector2(0, 0), Vector2(width, 0), Vector2(width, height), Vector2(0, height), mat_id, detail_var);
	b.add_quad_facing(b1, a1, a1t, b1t,   dir, ShadeCol(col, 0.82f), Vector2(0, 0), Vector2(width, 0), Vector2(width, height), Vector2(0, height), mat_id, detail_var);
}

inline void IndAddBeacon(MeshData &b, const Vector3 &pos, float size = 0.042f)
{
	b.add_box(pos - Vector3(0, size * 0.45f, 0), Vector3(size * 0.85f, size * 0.45f, size * 0.85f), Color(0.18f, 0.20f, 0.22f), 5.0f, 0.8f);
	float r = size * 0.55f;
	b.add_sphere_tank(pos + Vector3(0, size * 0.20f, 0), r, r, r, 10, Color(1.0f, 0.16f, 0.10f), 6.0f, 0.9f);
}

inline void IndAddHazardStripe(MeshData &b, const Vector3 &center, const Vector3 &size, bool along_x,
	const Color &yellow, const Color &dark, int segments = 4)
{
	if (segments < 2) segments = 2;
	for (int i = 0; i < segments; i++) {
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(segments) - 0.5f;
		Color c = ((i & 1) == 0) ? yellow : dark;
		if (along_x) {
			float seg_w = size.x / static_cast<float>(segments);
			b.add_box(center + Vector3(t * size.x, 0, 0), Vector3(seg_w * 0.99f, size.y, size.z), c, 5.0f, 0.8f);
		} else {
			float seg_d = size.z / static_cast<float>(segments);
			b.add_box(center + Vector3(0, 0, t * size.z), Vector3(size.x, size.y, seg_d * 0.99f), c, 5.0f, 0.8f);
		}
	}
}

inline void IndAddPipeRun(MeshData &b, const Vector3 &p0, const Vector3 &p1, float r,
	const Color &col, const Color &flange_col, bool end_flanges = true, bool mid_flange = false)
{
	Vector3 d = p1 - p0;
	float len = d.length();
	if (len < 1e-4f) return;
	Vector3 dir = d / len;
	b.add_cylinder_h(p0, p1, r, 6, col, 5.0f, 0.8f);
	float fl = std::min(0.018f, len * 0.25f);
	if (end_flanges) {
		b.add_cylinder_h(p0, p0 + dir * fl, r * 1.38f, 6, flange_col, 5.0f, 0.8f);
		b.add_cylinder_h(p1 - dir * fl, p1, r * 1.38f, 6, flange_col, 5.0f, 0.8f);
	}
	if (mid_flange && len > 0.16f) {
		Vector3 mid = (p0 + p1) * 0.5f;
		b.add_cylinder_h(mid - dir * (fl * 0.55f), mid + dir * (fl * 0.55f), r * 1.36f, 6, flange_col, 5.0f, 0.8f);
	}
}

inline void IndAddPipeElbow(MeshData &b, const Vector3 &corner, const Vector3 &dir_a, const Vector3 &dir_b,
	float r, const Color &col, const Color &flange_col)
{
	Vector3 da = dir_a.normalized();
	Vector3 db = dir_b.normalized();
	float stub = r * 1.9f;
	Vector3 pa = corner + da * stub;
	Vector3 pb = corner + db * stub;
	b.add_box(corner, Vector3(r * 2.15f, r * 2.15f, r * 2.15f), ShadeCol(col, 0.94f), 5.0f, 0.8f);
	b.add_cylinder_h(corner, pa, r, 6, col, 5.0f, 0.8f);
	b.add_cylinder_h(corner, pb, r, 6, col, 5.0f, 0.8f);
	b.add_cylinder_h(pa - da * 0.012f, pa, r * 1.38f, 6, flange_col, 5.0f, 0.8f);
	b.add_cylinder_h(pb - db * 0.012f, pb, r * 1.38f, 6, flange_col, 5.0f, 0.8f);
}

inline void IndAddValveWheel(MeshData &b, const Vector3 &pos, float r, bool stem_up,
	const Color &stem_col, const Color &wheel_col)
{
	if (stem_up) {
		b.add_box(pos + Vector3(0, r * 0.55f, 0), Vector3(r * 0.34f, r * 1.1f, r * 0.34f), stem_col, 5.0f, 0.8f);
		Vector3 wc = pos + Vector3(0, r * 1.12f, 0);
		b.add_prism_cone(wc, r, r, 0.012f, 6, wheel_col, 5.0f, 0.8f);
		b.add_prism_cone(wc + Vector3(0, 0.012f, 0), r * 0.42f, r * 0.42f, 0.008f, 6, stem_col, 5.0f, 0.8f);
	} else {
		b.add_box(pos + Vector3(0, 0, r * 0.55f), Vector3(r * 0.34f, r * 0.34f, r * 1.1f), stem_col, 5.0f, 0.8f);
		Vector3 wc = pos + Vector3(0, 0, r * 1.12f);
		b.add_cylinder_h(wc - Vector3(0, 0, 0.007f), wc + Vector3(0, 0, 0.007f), r, 6, wheel_col, 5.0f, 0.8f);
	}
}

inline void IndAddCrossBraceQuad(MeshData &b, const Vector3 &b0, const Vector3 &b1,
	const Vector3 &t0, const Vector3 &t1, float thick, const Color &col)
{
	IndAddStrut(b, b0, t1, thick, thick, col, 5.0f, 0.8f);
	IndAddStrut(b, b1, t0, thick, thick, col, 5.0f, 0.8f);
}

inline void IndAddCagedLadder(MeshData &b, const Vector3 &base, float height, const Vector3 &out_dir,
	const Color &col, bool with_cage = true)
{
	Vector3 out = out_dir;
	out.y = 0.0f;
	if (out.length() < 1e-4f) out = Vector3(0, 0, 1);
	out.normalize();
	Vector3 side = out.cross(Vector3(0, 1, 0)).normalized();
	float hw = 0.028f;
	Vector3 r0 = base - side * hw;
	Vector3 r1 = base + side * hw;
	IndAddStrut(b, r0, r0 + Vector3(0, height, 0), 0.012f, 0.012f, col, 5.0f, 0.8f);
	IndAddStrut(b, r1, r1 + Vector3(0, height, 0), 0.012f, 0.012f, col, 5.0f, 0.8f);
	int rungs = std::clamp(static_cast<int>(height / 0.11f), 3, 7);
	for (int i = 1; i <= rungs; i++) {
		float y = height * static_cast<float>(i) / static_cast<float>(rungs + 1);
		IndAddStrut(b, r0 + Vector3(0, y, 0), r1 + Vector3(0, y, 0), 0.009f, 0.009f, ShadeCol(col, 1.08f), 5.0f, 0.8f);
	}
	if (with_cage && height > 0.36f) {
		int hoops = std::clamp(static_cast<int>(height / 0.28f), 2, 4);
		for (int i = 1; i <= hoops; i++) {
			float y = 0.22f + (height - 0.26f) * (static_cast<float>(i) / static_cast<float>(hoops));
			Vector3 c = base + Vector3(0, y, 0);
			Vector3 p_l = c - side * (hw + 0.012f);
			Vector3 p_fl = c - side * (hw + 0.008f) + out * 0.044f;
			Vector3 p_fr = c + side * (hw + 0.008f) + out * 0.044f;
			Vector3 p_r = c + side * (hw + 0.012f);
			IndAddStrut(b, p_l, p_fl, 0.008f, 0.008f, col, 5.0f, 0.8f);
			IndAddStrut(b, p_fl, p_fr, 0.008f, 0.008f, col, 5.0f, 0.8f);
			IndAddStrut(b, p_fr, p_r, 0.008f, 0.008f, col, 5.0f, 0.8f);
		}
	}
}

inline void IndAddStairFlight(MeshData &b, const Vector3 &p0, const Vector3 &p1, float width,
	const Color &col, const Color &rail_col)
{
	Vector3 d = p1 - p0;
	Vector3 flat(d.x, 0.0f, d.z);
	if (flat.length() < 1e-4f) return;
	flat.normalize();
	Vector3 side = flat.cross(Vector3(0, 1, 0)).normalized();
	Vector3 hs = side * (width * 0.5f);
	IndAddStrut(b, p0 - hs, p1 - hs, 0.016f, 0.024f, col, 5.0f, 0.8f);
	IndAddStrut(b, p0 + hs, p1 + hs, 0.016f, 0.024f, col, 5.0f, 0.8f);
	// Steps
	int steps = std::clamp(static_cast<int>(std::abs(d.y) / 0.055f), 4, 9);
	float yaw = std::atan2(side.z, side.x);
	float tread_d = std::max(0.022f, (p1 - p0).length() / static_cast<float>(steps) * 0.62f);
	for (int i = 0; i < steps; i++) {
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(steps);
		Vector3 sp = p0.lerp(p1, t) + Vector3(0, 0.008f, 0);
		IndAddRotBox(b, sp, Vector3(width * 0.96f, 0.012f, tread_d), -yaw, ShadeCol(col, 1.06f), 5.0f, 0.8f);
	}
	// Handrails
	float rh = 0.068f;
	for (int s = -1; s <= 1; s += 2) {
		Vector3 off = side * (static_cast<float>(s) * width * 0.48f);
		IndAddStrut(b, p0 + off + Vector3(0, rh, 0), p1 + off + Vector3(0, rh, 0), 0.010f, 0.010f, rail_col, 5.0f, 0.8f);
		IndAddStrut(b, p0 + off, p0 + off + Vector3(0, rh, 0), 0.010f, 0.010f, rail_col, 5.0f, 0.8f);
		IndAddStrut(b, p1 + off, p1 + off + Vector3(0, rh, 0), 0.010f, 0.010f, rail_col, 5.0f, 0.8f);
	}
}

inline void IndAddRingCatwalk(MeshData &b, const Vector3 &center_base, float inner_r, float outer_r,
	int segs, const Color &deck_col, const Color &rail_col, bool full_railing = true)
{
	float mid_r = (inner_r + outer_r) * 0.5f;
	float w = std::max(0.025f, outer_r - inner_r);
	float rh = 0.065f;
	Color deck_shade = ShadeCol(deck_col, 0.78f);
	Color rail_shade = ShadeCol(rail_col, 0.88f);
	for (int i = 0; i < segs; i++) {
		float a0 = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segs);
		float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(segs);
		Vector3 p0(center_base.x + std::cos(a0) * mid_r, center_base.y, center_base.z + std::sin(a0) * mid_r);
		Vector3 p1(center_base.x + std::cos(a1) * mid_r, center_base.y, center_base.z + std::sin(a1) * mid_r);
		// Use matte industrial grating/enamel (mat=5, det=0.1) so horizontal catwalks never mirror-bloom white
		IndAddStrut(b, p0, p1, w, 0.018f, deck_shade, 5.0f, 0.1f);
		if (full_railing) {
			Vector3 r0(center_base.x + std::cos(a0) * outer_r, center_base.y + rh, center_base.z + std::sin(a0) * outer_r);
			Vector3 r1(center_base.x + std::cos(a1) * outer_r, center_base.y + rh, center_base.z + std::sin(a1) * outer_r);
			IndAddStrut(b, r0, r1, 0.010f, 0.010f, rail_shade, 5.0f, 0.1f);
			IndAddStrut(b, Vector3(r0.x, center_base.y, r0.z), r0, 0.009f, 0.009f, rail_shade, 5.0f, 0.1f);
		}
	}
}

inline void IndAddTankStairWrap(MeshData &b, const Vector3 &center_base, float radius, float height,
	int steps, float start_ang, float sweep_ang, const Color &step_col, const Color &rail_col)
{
	float sr = radius + 0.032f;
	float prev_ang = start_ang;
	Vector3 prev_r(center_base.x + std::cos(prev_ang) * (sr + 0.025f), center_base.y + 0.068f, center_base.z + std::sin(prev_ang) * (sr + 0.025f));
	for (int i = 0; i < steps; i++) {
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(steps);
		float a = start_ang + sweep_ang * t;
		float y = center_base.y + height * t;
		Vector3 sp(center_base.x + std::cos(a) * sr, y, center_base.z + std::sin(a) * sr);
		IndAddRotBox(b, sp, Vector3(0.058f, 0.014f, 0.038f), -a, ShadeCol(step_col, 0.78f), 5.0f, 0.1f);
		Vector3 rp(center_base.x + std::cos(a) * (sr + 0.025f), y + 0.068f, center_base.z + std::sin(a) * (sr + 0.025f));
		if (i > 0) IndAddStrut(b, prev_r, rp, 0.009f, 0.009f, ShadeCol(rail_col, 0.88f), 5.0f, 0.1f);
		if ((i % 2) == 0) IndAddStrut(b, sp + Vector3(std::cos(a) * 0.025f, 0, std::sin(a) * 0.025f), rp, 0.008f, 0.008f, ShadeCol(rail_col, 0.88f), 5.0f, 0.1f);
		prev_r = rp;
	}
}

inline void IndAddCoolingBands(MeshData &b, const Vector3 &base, float r_bot, float r_top, float height,
	int num_bands, const Color &col)
{
	for (int i = 1; i <= num_bands; i++) {
		float t = static_cast<float>(i) / static_cast<float>(num_bands + 1);
		float r = r_bot + (r_top - r_bot) * t + 0.009f;
		b.add_prism_cone(base + Vector3(0, height * t, 0), r, r, 0.022f, 12, col, 5.0f, 0.8f);
	}
}

inline void IndAddChimneyDetail(MeshData &b, const Vector3 &base, float r_b, float r_t, float height,
	const Color &body_col, float body_mat, float body_det, const Color &band_col, const Color &trim_col,
	bool with_ladder = true, bool with_beacon = true, const Vector3 &ladder_dir = Vector3(0, 0, 1))
{
	// Square/octagonal concrete pedestal plinth + shaft
	b.add_prism_cone(base, r_b * 1.24f, r_b * 1.08f, std::min(0.11f, height * 0.14f), 8, Color(0.46f, 0.46f, 0.48f), 5.0f, 0.1f);
	b.add_prism_cone(base, r_b, r_t, height, 10, body_col, body_mat, body_det);
	// Warning / reinforcing bands near crown
	float h1 = height * 0.72f;
	float r1 = r_b + (r_t - r_b) * 0.72f + 0.006f;
	float h2 = height * 0.86f;
	float r2 = r_b + (r_t - r_b) * 0.86f + 0.006f;
	b.add_prism_cone(base + Vector3(0, h1, 0), r1, r1, height * 0.08f, 10, band_col, 5.0f, 0.8f);
	b.add_prism_cone(base + Vector3(0, h2, 0), r2, r2, height * 0.06f, 10, trim_col, 5.0f, 0.8f);
	// Flared cast-iron crown & dark soot interior cap
	b.add_prism_cone(base + Vector3(0, height - 0.03f, 0), r_t * 1.20f, r_t * 1.18f, 0.038f, 10, Color(0.28f, 0.30f, 0.32f), 5.0f, 0.8f);
	b.add_prism_cone(base + Vector3(0, height + 0.006f, 0), r_t * 0.78f, r_t * 0.78f, 0.012f, 8, Color(0.08f, 0.08f, 0.09f), 7.0f, 0.0f);
	if (with_ladder && height > 0.45f) {
		Vector3 ld = ladder_dir.normalized();
		float mid_r = (r_b + r_t) * 0.5f + 0.012f;
		IndAddCagedLadder(b, base + ld * mid_r, height * 0.90f, ld, Color(0.24f, 0.26f, 0.28f), true);
	}
	if (with_beacon) {
		Vector3 ld = ladder_dir.normalized();
		IndAddBeacon(b, base + Vector3(0, height + 0.025f, 0) + ld * (r_t * 0.92f), 0.036f);
	}
}

inline void IndAddCorrugatedRidge(MeshData &b, const Vector3 &ridge_center, float span_len,
	bool along_x, const Color &cap_col, const Color &vent_col, int num_vents = 2)
{
	if (along_x) {
		b.add_box(ridge_center + Vector3(0, 0.012f, 0), Vector3(span_len + 0.02f, 0.028f, 0.065f), cap_col, 5.0f, 0.1f);
		for (int i = 0; i < num_vents; i++) {
			float f = (num_vents == 1) ? 0.0f : (static_cast<float>(i) / static_cast<float>(num_vents - 1) - 0.5f);
			Vector3 vp = ridge_center + Vector3(f * span_len * 0.62f, 0.026f, 0);
			b.add_prism_cone(vp, 0.028f, 0.024f, 0.052f, 6, vent_col, 5.0f, 0.1f);
			b.add_prism_cone(vp + Vector3(0, 0.052f, 0), 0.040f, 0.014f, 0.026f, 6, cap_col, 5.0f, 0.1f);
		}
	} else {
		b.add_box(ridge_center + Vector3(0, 0.012f, 0), Vector3(0.065f, 0.028f, span_len + 0.02f), cap_col, 5.0f, 0.1f);
		for (int i = 0; i < num_vents; i++) {
			float f = (num_vents == 1) ? 0.0f : (static_cast<float>(i) / static_cast<float>(num_vents - 1) - 0.5f);
			Vector3 vp = ridge_center + Vector3(0, 0.026f, f * span_len * 0.62f);
			b.add_prism_cone(vp, 0.028f, 0.024f, 0.052f, 6, vent_col, 5.0f, 0.1f);
			b.add_prism_cone(vp + Vector3(0, 0.052f, 0), 0.040f, 0.014f, 0.026f, 6, cap_col, 5.0f, 0.1f);
		}
	}
}

inline void IndAddClerestoryMonitor(MeshData &b, const Vector3 &base_center, float len_x, float len_z,
	float h, const Color &frame_col, const Color &glass_col, const Color &roof_col, bool along_x)
{
	b.add_box(base_center + Vector3(0, h * 0.5f, 0), Vector3(len_x, h, len_z), frame_col, 5.0f, 0.8f);
	if (along_x) {
		b.add_box(base_center + Vector3(0, h * 0.54f, 0), Vector3(len_x * 0.90f, h * 0.62f, len_z + 0.012f), glass_col, 6.0f, 0.2f);
	} else {
		b.add_box(base_center + Vector3(0, h * 0.54f, 0), Vector3(len_x + 0.012f, h * 0.62f, len_z * 0.90f), glass_col, 6.0f, 0.2f);
	}
	b.add_pitched_roof(base_center + Vector3(0, h, 0), len_x + 0.05f, len_z + 0.05f, h * 0.55f, along_x, roof_col, 2.0f, 0.8f);
}

inline void IndAddLoadingDock(MeshData &b, const Vector3 &wall_base, const Vector3 &out_dir, float width,
	float door_h, const Color &canopy_col, const Color &door_col, const Color &yellow, const Color &dark)
{
	Vector3 out = out_dir;
	out.y = 0.0f;
	if (out.length() < 1e-4f) out = Vector3(0, 0, 1);
	out.normalize();
	float yaw = std::atan2(out.x, out.z);
	Vector3 side = out.cross(Vector3(0, 1, 0)).normalized();
	// Roll-up shutter door + dark recess frame
	IndAddRotBox(b, wall_base + Vector3(0, door_h * 0.5f, 0) + out * 0.012f, Vector3(width * 0.78f, door_h, 0.022f), yaw, door_col, 2.0f, 0.8f);
	IndAddRotBox(b, wall_base + Vector3(0, door_h + 0.015f, 0) + out * 0.016f, Vector3(width * 0.88f, 0.03f, 0.03f), yaw, dark, 5.0f, 0.8f);
	// Low concrete dock platform + rubber bumpers + corner yellow bollards + wheel chocks (compact inside tile bounds)
	IndAddRotBox(b, wall_base + Vector3(0, 0.025f, 0) + out * 0.042f, Vector3(width, 0.05f, 0.084f), yaw, Color(0.54f, 0.54f, 0.56f), 5.0f, 0.1f);
	for (int s = -1; s <= 1; s += 2) {
		Vector3 bp = wall_base + side * (s * width * 0.34f) + out * 0.086f + Vector3(0, 0.028f, 0);
		IndAddRotBox(b, bp, Vector3(0.035f, 0.035f, 0.018f), yaw, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.1f);
		Vector3 chock = wall_base + side * (s * width * 0.22f) + out * 0.086f + Vector3(0, 0.009f, 0);
		IndAddRotBox(b, chock, Vector3(0.028f, 0.018f, 0.016f), yaw, yellow, 5.0f, 0.1f);
		Vector3 bol = wall_base + side * (s * width * 0.46f) + out * 0.072f;
		b.add_box(bol + Vector3(0, 0.045f, 0), Vector3(0.022f, 0.09f, 0.022f), yellow, 5.0f, 0.1f);
		b.add_box(bol + Vector3(0, 0.075f, 0), Vector3(0.024f, 0.018f, 0.024f), dark, 5.0f, 0.1f);
	}
	// Cantilevered corrugated canopy + warm overhead dock wall light + angled tie rods
	Vector3 can_c = wall_base + Vector3(0, door_h + 0.065f, 0) + out * 0.052f;
	IndAddRotBox(b, can_c, Vector3(width * 1.04f, 0.022f, 0.105f), yaw, ShadeCol(canopy_col, 0.90f), 2.0f, 0.8f);
	IndAddRotBox(b, wall_base + Vector3(0, door_h + 0.045f, 0) + out * 0.024f, Vector3(width * 0.34f, 0.016f, 0.022f), yaw, Color(0.95f, 0.78f, 0.42f), 6.0f, 0.88f);
	for (int s = -1; s <= 1; s += 2) {
		Vector3 w_pt = wall_base + side * (s * width * 0.40f) + Vector3(0, door_h + 0.14f, 0) + out * 0.012f;
		Vector3 c_pt = can_c + side * (s * width * 0.40f) + out * 0.042f;
		IndAddStrut(b, w_pt, c_pt, 0.012f, 0.012f, dark, 5.0f, 0.1f);
	}
}

inline void IndAddBollards(MeshData &b, const Vector3 &p0, const Vector3 &p1, int count, float h,
	const Color &col, const Color &stripe_col)
{
	if (count < 2) count = 2;
	for (int i = 0; i < count; i++) {
		float t = static_cast<float>(i) / static_cast<float>(count - 1);
		Vector3 p = p0.lerp(p1, t);
		b.add_box(p + Vector3(0, h * 0.5f, 0), Vector3(0.026f, h, 0.026f), col, 5.0f, 0.8f);
		b.add_box(p + Vector3(0, h * 0.82f, 0), Vector3(0.028f, h * 0.18f, 0.028f), stripe_col, 5.0f, 0.8f);
	}
}

inline void IndAddPalletCrates(MeshData &b, const Vector3 &base, float yaw, const Color &wood_a,
	const Color &wood_b, const Color &strap_col, int stack_level = 1)
{
	// Slatted wooden pallet
	IndAddRotBox(b, base + Vector3(0, 0.012f, 0), Vector3(0.16f, 0.024f, 0.14f), yaw, ShadeCol(wood_a, 0.72f), 4.0f, 0.8f);
	float c = std::cos(yaw), s = std::sin(yaw);
	Vector3 ax(c, 0, -s), az(s, 0, c);
	IndAddRotBox(b, base + Vector3(0, 0.056f, 0) - ax * 0.036f, Vector3(0.072f, 0.068f, 0.11f), yaw, wood_a, 4.0f, 0.8f);
	IndAddRotBox(b, base + Vector3(0, 0.052f, 0) + ax * 0.042f - az * 0.02f, Vector3(0.064f, 0.060f, 0.072f), yaw, wood_b, 4.0f, 0.8f);
	IndAddRotBox(b, base + Vector3(0, 0.056f, 0) - ax * 0.036f, Vector3(0.074f, 0.070f, 0.014f), yaw, strap_col, 5.0f, 0.8f);
	if (stack_level >= 2) {
		IndAddRotBox(b, base + Vector3(0, 0.118f, 0) - ax * 0.025f, Vector3(0.076f, 0.058f, 0.088f), yaw + 0.12f, ShadeCol(wood_b, 1.06f), 4.0f, 0.8f);
	}
}

inline void IndAddBarrelCluster(MeshData &b, const Vector3 &base, const Color &c0, const Color &c1, const Color &c2)
{
	static constexpr float kOff[3][2] = {{-0.042f, -0.024f}, {0.042f, -0.020f}, {0.0f, 0.042f}};
	const Color cols[3] = {c0, c1, c2};
	for (int i = 0; i < 3; i++) {
		Vector3 bp = base + Vector3(kOff[i][0], 0, kOff[i][1]);
		b.add_prism_cone(bp, 0.034f, 0.034f, 0.095f, 8, cols[i], 5.0f, 0.8f);
		b.add_prism_cone(bp + Vector3(0, 0.028f, 0), 0.036f, 0.036f, 0.008f, 8, ShadeCol(cols[i], 0.72f), 5.0f, 0.8f);
		b.add_prism_cone(bp + Vector3(0, 0.064f, 0), 0.036f, 0.036f, 0.008f, 8, ShadeCol(cols[i], 0.72f), 5.0f, 0.8f);
	}
}

inline void IndAddWorkTruck(MeshData &b, const Vector3 &base, float yaw, const Color &cab_col,
	const Color &bed_col, bool is_dump = false)
{
	float c = std::cos(yaw), s = std::sin(yaw);
	Vector3 fwd(c, 0, -s);
	Vector3 side(s, 0, c);
	Color dark(0.14f, 0.15f, 0.17f);
	Color glass(0.24f, 0.44f, 0.62f);
	// Chassis + 4 wheels
	IndAddRotBox(b, base + Vector3(0, 0.028f, 0), Vector3(0.20f, 0.022f, 0.088f), yaw, dark, 5.0f, 0.8f);
	for (int fx = -1; fx <= 1; fx += 2) {
		for (int sz = -1; sz <= 1; sz += 2) {
			Vector3 wp = base + fwd * (fx * 0.065f) + side * (sz * 0.046f) + Vector3(0, 0.024f, 0);
			IndAddRotBox(b, wp, Vector3(0.044f, 0.044f, 0.018f), yaw, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.8f);
		}
	}
	// Cab + hood + tinted windshield + headlights
	IndAddRotBox(b, base + fwd * 0.064f + Vector3(0, 0.064f, 0), Vector3(0.068f, 0.060f, 0.092f), yaw, cab_col, 5.0f, 0.8f);
	IndAddRotBox(b, base + fwd * 0.095f + Vector3(0, 0.046f, 0), Vector3(0.030f, 0.034f, 0.086f), yaw, ShadeCol(cab_col, 0.94f), 5.0f, 0.8f);
	IndAddRotBox(b, base + fwd * 0.092f + Vector3(0, 0.072f, 0), Vector3(0.018f, 0.026f, 0.078f), yaw, glass, 6.0f, 0.2f);
	IndAddRotBox(b, base + fwd * 0.111f + side * 0.028f + Vector3(0, 0.038f, 0), Vector3(0.008f, 0.012f, 0.016f), yaw, Color(1.0f, 0.94f, 0.72f), 6.0f, 0.9f);
	IndAddRotBox(b, base + fwd * 0.111f - side * 0.028f + Vector3(0, 0.038f, 0), Vector3(0.008f, 0.012f, 0.016f), yaw, Color(1.0f, 0.94f, 0.72f), 6.0f, 0.9f);
	// Rear bed (flatbed or ribbed dump body)
	if (is_dump) {
		IndAddRotBox(b, base - fwd * 0.038f + Vector3(0, 0.068f, 0), Vector3(0.125f, 0.064f, 0.098f), yaw, bed_col, 5.0f, 0.8f);
		IndAddRotBox(b, base - fwd * 0.038f + Vector3(0, 0.102f, 0), Vector3(0.110f, 0.020f, 0.082f), yaw, Color(0.22f, 0.20f, 0.18f), 7.0f, 0.0f);
	} else {
		IndAddRotBox(b, base - fwd * 0.038f + Vector3(0, 0.044f, 0), Vector3(0.126f, 0.016f, 0.096f), yaw, bed_col, 4.0f, 0.8f);
		IndAddRotBox(b, base - fwd * 0.096f + Vector3(0, 0.060f, 0), Vector3(0.012f, 0.022f, 0.092f), yaw, ShadeCol(bed_col, 0.86f), 4.0f, 0.8f);
		IndAddRotBox(b, base - fwd * 0.038f + side * 0.042f + Vector3(0, 0.060f, 0), Vector3(0.122f, 0.022f, 0.010f), yaw, ShadeCol(bed_col, 0.92f), 4.0f, 0.8f);
		IndAddRotBox(b, base - fwd * 0.038f - side * 0.042f + Vector3(0, 0.060f, 0), Vector3(0.122f, 0.022f, 0.010f), yaw, ShadeCol(bed_col, 0.92f), 4.0f, 0.8f);
	}
}

inline void IndAddForklift(MeshData &b, const Vector3 &base, float yaw, const Color &body_col,
	const Color &dark_col, const Color *load_col = nullptr)
{
	float c = std::cos(yaw), s = std::sin(yaw);
	Vector3 fwd(c, 0, -s);
	Vector3 side(s, 0, c);
	// Counterweight body + 4 wheels
	IndAddRotBox(b, base + Vector3(0, 0.038f, 0), Vector3(0.105f, 0.046f, 0.072f), yaw, body_col, 5.0f, 0.8f);
	IndAddRotBox(b, base - fwd * 0.048f + Vector3(0, 0.042f, 0), Vector3(0.024f, 0.052f, 0.070f), yaw, dark_col, 5.0f, 0.8f);
	for (int fx = -1; fx <= 1; fx += 2) {
		for (int sz = -1; sz <= 1; sz += 2) {
			float r = (fx > 0) ? 0.030f : 0.022f;
			Vector3 wp = base + fwd * (fx * 0.034f) + side * (sz * 0.038f) + Vector3(0, r * 0.5f, 0);
			IndAddRotBox(b, wp, Vector3(r, r, 0.016f), yaw, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.8f);
		}
	}
	// Overhead safety cage + mast + forks
	IndAddRotBox(b, base - fwd * 0.004f + Vector3(0, 0.104f, 0), Vector3(0.068f, 0.010f, 0.064f), yaw, dark_col, 5.0f, 0.8f);
	for (int fx = -1; fx <= 1; fx += 2) {
		for (int sz = -1; sz <= 1; sz += 2) {
			IndAddStrut(b, base + fwd * (fx * 0.028f) + side * (sz * 0.028f) + Vector3(0, 0.058f, 0),
				base + fwd * (fx * 0.028f) + side * (sz * 0.028f) + Vector3(0, 0.104f, 0), 0.008f, 0.008f, dark_col, 5.0f, 0.8f);
		}
	}
	for (int sz = -1; sz <= 1; sz += 2) {
		Vector3 mp = base + fwd * 0.056f + side * (sz * 0.022f);
		IndAddStrut(b, mp + Vector3(0, 0.016f, 0), mp + Vector3(0, 0.135f, 0), 0.011f, 0.011f, dark_col, 5.0f, 0.8f);
		IndAddRotBox(b, mp + fwd * 0.036f + Vector3(0, 0.022f, 0), Vector3(0.072f, 0.009f, 0.012f), yaw, Color(0.32f, 0.34f, 0.36f), 5.0f, 0.8f);
	}
	if (load_col != nullptr) {
		IndAddRotBox(b, base + fwd * 0.095f + Vector3(0, 0.052f, 0), Vector3(0.062f, 0.050f, 0.068f), yaw, *load_col, 4.0f, 0.8f);
	}
}

inline void IndAddTractor(MeshData &b, const Vector3 &base, float yaw, const Color &body_col,
	const Color &dark_col, const Color &rim_col)
{
	float c = std::cos(yaw), s = std::sin(yaw);
	Vector3 fwd(c, 0, -s);
	Vector3 side(s, 0, c);
	// Engine hood & body
	IndAddRotBox(b, base + fwd * 0.028f + Vector3(0, 0.056f, 0), Vector3(0.115f, 0.044f, 0.052f), yaw, body_col, 5.0f, 0.8f);
	// Rear cab / roll-bar
	IndAddRotBox(b, base - fwd * 0.038f + Vector3(0, 0.088f, 0), Vector3(0.056f, 0.056f, 0.058f), yaw, Color(0.24f, 0.42f, 0.56f), 6.0f, 0.2f);
	IndAddRotBox(b, base - fwd * 0.038f + Vector3(0, 0.118f, 0), Vector3(0.062f, 0.012f, 0.064f), yaw, body_col, 5.0f, 0.8f);
	// Exhaust pipe
	IndAddStrut(b, base + fwd * 0.056f + side * 0.018f + Vector3(0, 0.072f, 0),
		base + fwd * 0.056f + side * 0.018f + Vector3(0, 0.125f, 0), 0.010f, 0.010f, dark_col, 5.0f, 0.8f);
	// Big rear wheels + small front wheels
	for (int sz = -1; sz <= 1; sz += 2) {
		Vector3 rw = base - fwd * 0.040f + side * (sz * 0.044f) + Vector3(0, 0.036f, 0);
		Vector3 fw = base + fwd * 0.060f + side * (sz * 0.036f) + Vector3(0, 0.020f, 0);
		IndAddRotBox(b, rw, Vector3(0.070f, 0.070f, 0.024f), yaw, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.8f);
		IndAddRotBox(b, rw + side * (sz * 0.011f), Vector3(0.034f, 0.034f, 0.008f), yaw, rim_col, 5.0f, 0.8f);
		IndAddRotBox(b, fw, Vector3(0.040f, 0.040f, 0.016f), yaw, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.8f);
	}
}

inline void IndAddConveyorGallery(MeshData &b, const Vector3 &p0, const Vector3 &p1, float width,
	float thickness, const Color &frame_col, const Color &belt_col, float support_base_y, bool hooded = false)
{
	IndAddStrut(b, p0, p1, width, thickness, frame_col, 5.0f, 0.8f);
	// Side truss rails & dark conveyor belt strip
	Vector3 delta = p1 - p0;
	float len = delta.length();
	if (len < 1e-4f) return;
	Vector3 dir = delta / len;
	Vector3 side = dir.cross(Vector3(0, 1, 0));
	if (side.length() < 1e-4f) side = Vector3(1, 0, 0);
	side.normalize();
	Vector3 up = side.cross(dir).normalized();
	IndAddStrut(b, p0 + up * (thickness * 0.56f), p1 + up * (thickness * 0.56f), width * 0.72f, 0.016f, belt_col, 5.0f, 0.8f);
	if (hooded) {
		IndAddStrut(b, p0 + up * (thickness * 0.92f), p1 + up * (thickness * 0.92f), width * 1.06f, thickness * 0.72f, ShadeCol(frame_col, 1.08f), 2.0f, 0.8f);
	} else {
		for (int s = -1; s <= 1; s += 2) {
			Vector3 off = side * (s * width * 0.48f) + up * (thickness * 0.82f);
			IndAddStrut(b, p0 + off, p1 + off, 0.014f, 0.018f, ShadeCol(frame_col, 0.86f), 5.0f, 0.8f);
		}
	}
	// Vertical steel trestle legs reaching terrain height
	int legs = std::clamp(static_cast<int>(len / 0.30f), 1, 3);
	for (int i = 1; i <= legs; i++) {
		float t = static_cast<float>(i) / static_cast<float>(legs + 1);
		Vector3 pt = p0.lerp(p1, t) - up * (thickness * 0.4f);
		if (pt.y > support_base_y + 0.04f) {
			Vector3 l0 = pt - side * (width * 0.42f);
			Vector3 l1 = pt + side * (width * 0.42f);
			Vector3 g0(l0.x, support_base_y, l0.z);
			Vector3 g1(l1.x, support_base_y, l1.z);
			IndAddStrut(b, g0, l0, 0.018f, 0.018f, frame_col, 5.0f, 0.8f);
			IndAddStrut(b, g1, l1, 0.018f, 0.018f, frame_col, 5.0f, 0.8f);
			IndAddCrossBraceQuad(b, g0, g1, l0, l1, 0.010f, ShadeCol(frame_col, 0.85f));
		}
	}
}

inline void IndAddSheaveWheel(MeshData &b, const Vector3 &center, float radius, float thickness,
	bool axis_x, const Color &rim_col, const Color &hub_col)
{
	Vector3 ax = axis_x ? Vector3(thickness * 0.5f, 0, 0) : Vector3(0, 0, thickness * 0.5f);
	b.add_cylinder_h(center - ax, center + ax, radius, 10, rim_col, 5.0f, 0.8f);
	// Recessed center contrast disc + hub + crossing spokes
	Vector3 ax_in = axis_x ? Vector3(thickness * 0.56f, 0, 0) : Vector3(0, 0, thickness * 0.56f);
	b.add_cylinder_h(center - ax_in, center + ax_in, radius * 0.72f, 8, Color(0.14f, 0.15f, 0.17f), 5.0f, 0.8f);
	b.add_cylinder_h(center - ax_in * 1.15f, center + ax_in * 1.15f, radius * 0.24f, 6, hub_col, 5.0f, 0.8f);
	for (int k = 0; k < 4; k++) {
		float a = static_cast<float>(k) * (kPi * 0.25f);
		Vector3 d = axis_x ? Vector3(0, std::cos(a), std::sin(a)) : Vector3(std::cos(a), std::sin(a), 0);
		IndAddStrut(b, center - d * (radius * 0.84f), center + d * (radius * 0.84f), thickness * 0.65f, 0.014f, rim_col, 5.0f, 0.8f);
	}
}

// Sagging segmented catenary cable (power substations, overhead jumpers)
inline void IndAddSagCable(MeshData &b, const Vector3 &p0, const Vector3 &p1, float sag,
	float thick, const Color &col, int segs = 4)
{
	if (segs < 2) segs = 2;
	Vector3 prev = p0;
	for (int i = 1; i <= segs; i++) {
		float t = static_cast<float>(i) / static_cast<float>(segs);
		Vector3 pt = p0.lerp(p1, t);
		pt.y -= 4.0f * sag * t * (1.0f - t);
		IndAddStrut(b, prev, pt, thick, thick, col, 5.0f, 0.1f);
		prev = pt;
	}
}

// Grounded industrial apron/stain/drive pad with optional curb and yellow pedestrian walkway strip
inline void IndAddYardPad(MeshData &b, const Vector3 &center_base, float w, float d,
	const Color &pad_col, float mat_id = 5.0f, float det = 0.1f,
	bool add_curb = false, bool add_walkway = false, bool walkway_along_x = true, float walkway_off = 0.34f)
{
	b.add_box(center_base + Vector3(0, 0.008f, 0), Vector3(w, 0.016f, d), pad_col, mat_id, det);
	if (add_curb) {
		Color curb = ShadeCol(pad_col, 1.18f);
		b.add_box(center_base + Vector3(0, 0.020f,  d * 0.48f), Vector3(w, 0.022f, 0.028f), curb, 5.0f, 0.1f);
		b.add_box(center_base + Vector3(0, 0.020f, -d * 0.48f), Vector3(w, 0.022f, 0.028f), curb, 5.0f, 0.1f);
	}
	if (add_walkway) {
		Color walk_y(0.84f, 0.66f, 0.16f);
		if (walkway_along_x) {
			b.add_box(center_base + Vector3(0, 0.017f, walkway_off), Vector3(w * 0.88f, 0.004f, 0.042f), walk_y, 5.0f, 0.1f);
		} else {
			b.add_box(center_base + Vector3(walkway_off, 0.017f, 0), Vector3(0.042f, 0.004f, d * 0.88f), walk_y, 5.0f, 0.1f);
		}
	}
}

// Industrial wooden/steel cable drum resting on ground
inline void IndAddCableSpool(MeshData &b, const Vector3 &base, float r, float w,
	const Color &flange_col, const Color &cable_col)
{
	float hw = w * 0.5f;
	Vector3 c = base + Vector3(0, r, 0);
	b.add_cylinder_h(c + Vector3(-hw, 0, 0), c + Vector3(-hw + 0.012f, 0, 0), r, 8, flange_col, 4.0f, 0.8f);
	b.add_cylinder_h(c + Vector3(hw - 0.012f, 0, 0), c + Vector3(hw, 0, 0), r, 8, flange_col, 4.0f, 0.8f);
	b.add_cylinder_h(c + Vector3(-hw + 0.010f, 0, 0), c + Vector3(hw - 0.010f, 0, 0), r * 0.72f, 8, cable_col, 5.0f, 0.1f);
}

// Compact gas-cylinder cage rack (oxygen/acetylene/welding tanks)
inline void IndAddGasRack(MeshData &b, const Vector3 &base, const Color &c0, const Color &c1, const Color &cage_col)
{
	b.add_box(base + Vector3(0, 0.008f, 0), Vector3(0.11f, 0.016f, 0.07f), cage_col, 5.0f, 0.1f);
	for (int i = -1; i <= 1; i++) {
		Color tc = (i == 0) ? c1 : c0;
		Vector3 bp = base + Vector3(static_cast<float>(i) * 0.032f, 0.016f, 0);
		b.add_prism_cone(bp, 0.013f, 0.013f, 0.088f, 6, tc, 5.0f, 0.1f);
		b.add_prism_cone(bp + Vector3(0, 0.088f, 0), 0.013f, 0.005f, 0.016f, 6, tc, 5.0f, 0.1f);
	}
	b.add_box(base + Vector3(0, 0.068f, 0.022f), Vector3(0.11f, 0.010f, 0.010f), cage_col, 5.0f, 0.1f);
}

// Weathered dark soot/rust collar skirt at tank/silo/stack bases
inline void IndAddRustSkirt(MeshData &b, const Vector3 &base, float r, float h, int sides, const Color &col)
{
	b.add_prism_cone(base, r + 0.006f, r + 0.004f, h, sides, col, 7.0f, 0.0f);
}

// Miniature steel mine-cart / industrial rail spur with timber sleepers
inline void IndAddRailSpur(MeshData &b, const Vector3 &p0, const Vector3 &p1, float gauge,
	const Color &tie_col, const Color &rail_col)
{
	Vector3 delta = p1 - p0;
	float len = delta.length();
	if (len < 1e-4f) return;
	Vector3 dir = delta / len;
	Vector3 side = dir.cross(Vector3(0, 1, 0));
	if (side.length() < 1e-4f) side = Vector3(1, 0, 0);
	side.normalize();
	float hg = gauge * 0.5f;
	IndAddStrut(b, p0 - side * hg + Vector3(0, 0.018f, 0), p1 - side * hg + Vector3(0, 0.018f, 0), 0.014f, 0.014f, rail_col, 5.0f, 0.1f);
	IndAddStrut(b, p0 + side * hg + Vector3(0, 0.018f, 0), p1 + side * hg + Vector3(0, 0.018f, 0), 0.014f, 0.014f, rail_col, 5.0f, 0.1f);
	int ties = std::clamp(static_cast<int>(len / 0.09f), 2, 7);
	for (int i = 0; i < ties; i++) {
		float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(ties);
		Vector3 c = p0.lerp(p1, t) + Vector3(0, 0.008f, 0);
		IndAddStrut(b, c - side * (hg + 0.025f), c + side * (hg + 0.025f), 0.026f, 0.012f, tie_col, 4.0f, 0.8f);
	}
}

// Rustic split-rail wooden farm fence
inline void IndAddSplitRailFence(MeshData &b, const Vector3 &p0, const Vector3 &p1, int bays, const Color &wood_col)
{
	if (bays < 1) bays = 1;
	for (int i = 0; i <= bays; i++) {
		float t = static_cast<float>(i) / static_cast<float>(bays);
		Vector3 pp = p0.lerp(p1, t);
		b.add_box(pp + Vector3(0, 0.055f, 0), Vector3(0.024f, 0.11f, 0.024f), ShadeCol(wood_col, 0.90f), 4.0f, 0.8f);
	}
	IndAddStrut(b, p0 + Vector3(0, 0.042f, 0), p1 + Vector3(0, 0.042f, 0), 0.016f, 0.016f, wood_col, 4.0f, 0.8f);
	IndAddStrut(b, p0 + Vector3(0, 0.088f, 0), p1 + Vector3(0, 0.088f, 0), 0.016f, 0.016f, wood_col, 4.0f, 0.8f);
}

// Soft clustered farm hedgerow corner (mat=3 responds to seasonal foliage shader)
inline void IndAddHedgeCorner(MeshData &b, const Vector3 &corner, float dir_x, float dir_z, const Color &leaf_col)
{
	b.add_foliage_cluster(corner + Vector3(0, 0.055f, 0), 0.068f, 0.056f, 0.068f, 6, leaf_col, 3.0f);
	b.add_foliage_cluster(corner + Vector3(dir_x * 0.085f, 0.046f, 0), 0.058f, 0.048f, 0.052f, 6, ShadeCol(leaf_col, 0.92f), 3.0f);
	b.add_foliage_cluster(corner + Vector3(0, 0.046f, dir_z * 0.085f), 0.052f, 0.048f, 0.058f, 6, ShadeCol(leaf_col, 1.06f), 3.0f);
}

// Vertical liquid-level sight-glass gauge on storage tank exteriors
inline void IndAddTankSightGauge(MeshData &b, const Vector3 &tank_base, float radius, float height,
	const Vector3 &dir, float fill_frac, const Color &frame_col, const Color &fill_col)
{
	Vector3 d = dir;
	d.y = 0.0f;
	if (d.length() < 1e-4f) d = Vector3(0, 0, 1);
	d.normalize();
	Vector3 gp = tank_base + d * (radius + 0.012f);
	b.add_box(gp + Vector3(0, height * 0.5f, 0), Vector3(0.022f, height, 0.022f), frame_col, 5.0f, 0.1f);
	float fh = height * std::clamp(fill_frac, 0.1f, 0.95f);
	b.add_box(gp + d * 0.008f + Vector3(0, fh * 0.5f + 0.01f, 0), Vector3(0.014f, fh, 0.014f), fill_col, 6.0f, 0.85f);
}

// Wheeled molten slag ladle pot beside steel-mill blast furnace
inline void IndAddSlagLadle(MeshData &b, const Vector3 &base, const Color &frame_col, const Color &pot_col, const Color &slag_col)
{
	b.add_box(base + Vector3(0, 0.028f, 0), Vector3(0.14f, 0.024f, 0.11f), frame_col, 5.0f, 0.1f);
	for (int sx = -1; sx <= 1; sx += 2) {
		b.add_box(base + Vector3(sx * 0.045f, 0.016f,  0.056f), Vector3(0.032f, 0.032f, 0.014f), Color(0.10f, 0.10f, 0.12f), 5.0f, 0.1f);
		b.add_box(base + Vector3(sx * 0.045f, 0.016f, -0.056f), Vector3(0.032f, 0.032f, 0.014f), Color(0.10f, 0.10f, 0.12f), 5.0f, 0.1f);
	}
	b.add_prism_cone(base + Vector3(0, 0.040f, 0), 0.046f, 0.062f, 0.088f, 8, pot_col, 5.0f, 0.1f);
	b.add_prism_cone(base + Vector3(0, 0.126f, 0), 0.052f, 0.052f, 0.010f, 8, slag_col, 6.0f, 0.90f);
}

inline void AddConstructionScaffold(MeshData &buildings, const Vector3 &tile_center, uint8_t stage)
{
	float h = 0.16f + 0.14f * static_cast<float>(stage);
	Color conc(0.54f, 0.54f, 0.52f);
	Color scaf(0.84f, 0.68f, 0.20f);
	Color dark(0.20f, 0.22f, 0.25f);
	Color wood(0.76f, 0.60f, 0.34f);

	buildings.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.86f, 0.06f, 0.86f), conc, 5.0f, 0.1f);
	// Low orange/yellow site safety barrier posts
	IndAddHazardStripe(buildings, tile_center + Vector3(0, 0.085f, 0.41f), Vector3(0.80f, 0.045f, 0.022f), true, scaf, dark, 6);
	IndAddHazardStripe(buildings, tile_center + Vector3(0, 0.085f, -0.41f), Vector3(0.80f, 0.045f, 0.022f), true, scaf, dark, 6);
	// Material stack + orange traffic cones
	IndAddPalletCrates(buildings, tile_center + Vector3(-0.28f, 0.06f, 0.28f), 0.15f, wood, ShadeCol(wood, 0.88f), dark, 1);
	buildings.add_prism_cone(tile_center + Vector3(0.30f, 0.06f, 0.30f), 0.024f, 0.006f, 0.055f, 6, Color(0.96f, 0.42f, 0.10f), 5.0f, 0.8f);
	buildings.add_prism_cone(tile_center + Vector3(0.36f, 0.06f, 0.24f), 0.024f, 0.006f, 0.055f, 6, Color(0.96f, 0.42f, 0.10f), 5.0f, 0.8f);

	if (stage >= 1) {
		buildings.add_box(tile_center + Vector3(0, h * 0.5f, 0), Vector3(0.54f, h, 0.54f), Color(0.62f, 0.54f, 0.44f), 0.0f, 0.45f);
		float sh = h + 0.18f;
		Vector3 c00 = tile_center + Vector3(-0.34f, 0.06f, -0.34f);
		Vector3 c10 = tile_center + Vector3( 0.34f, 0.06f, -0.34f);
		Vector3 c11 = tile_center + Vector3( 0.34f, 0.06f,  0.34f);
		Vector3 c01 = tile_center + Vector3(-0.34f, 0.06f,  0.34f);
		buildings.add_box(c00 + Vector3(0, sh * 0.5f, 0), Vector3(0.028f, sh, 0.028f), scaf, 5.0f, 0.8f);
		buildings.add_box(c10 + Vector3(0, sh * 0.5f, 0), Vector3(0.028f, sh, 0.028f), scaf, 5.0f, 0.8f);
		buildings.add_box(c11 + Vector3(0, sh * 0.5f, 0), Vector3(0.028f, sh, 0.028f), scaf, 5.0f, 0.8f);
		buildings.add_box(c01 + Vector3(0, sh * 0.5f, 0), Vector3(0.028f, sh, 0.028f), scaf, 5.0f, 0.8f);
		// Horizontal ledgers + plank decks + diagonal cross-bracing
		float y_top = tile_center.y + 0.06f + sh - 0.02f;
		float y_mid = tile_center.y + 0.06f + sh * 0.52f;
		IndAddStrut(buildings, Vector3(c00.x, y_top, c00.z), Vector3(c10.x, y_top, c10.z), 0.022f, 0.022f, scaf);
		IndAddStrut(buildings, Vector3(c01.x, y_top, c01.z), Vector3(c11.x, y_top, c11.z), 0.022f, 0.022f, scaf);
		IndAddStrut(buildings, Vector3(c00.x, y_top, c00.z), Vector3(c01.x, y_top, c01.z), 0.022f, 0.022f, scaf);
		IndAddStrut(buildings, Vector3(c10.x, y_top, c10.z), Vector3(c11.x, y_top, c11.z), 0.022f, 0.022f, scaf);
		IndAddStrut(buildings, Vector3(c00.x, y_mid, c00.z), Vector3(c10.x, y_mid, c10.z), 0.018f, 0.018f, scaf);
		IndAddStrut(buildings, Vector3(c01.x, y_mid, c01.z), Vector3(c11.x, y_mid, c11.z), 0.018f, 0.018f, scaf);
		IndAddCrossBraceQuad(buildings, c01, c11, Vector3(c01.x, y_top, c01.z), Vector3(c11.x, y_top, c11.z), 0.010f, ShadeCol(scaf, 0.85f));
		IndAddCrossBraceQuad(buildings, c00, c10, Vector3(c00.x, y_top, c00.z), Vector3(c10.x, y_top, c10.z), 0.010f, ShadeCol(scaf, 0.85f));
		buildings.add_box(Vector3(tile_center.x, y_mid, tile_center.z + 0.34f), Vector3(0.68f, 0.018f, 0.08f), wood, 4.0f, 0.8f);
		buildings.add_box(Vector3(tile_center.x, y_mid, tile_center.z - 0.34f), Vector3(0.68f, 0.018f, 0.08f), wood, 4.0f, 0.8f);
		if (stage >= 2) {
			// Tiny jib hoist arm on top of scaffold
			Vector3 hp = c10 + Vector3(0, sh, 0);
			IndAddStrut(buildings, hp, hp + Vector3(0, 0.22f, 0), 0.024f, 0.024f, scaf);
			IndAddStrut(buildings, hp + Vector3(0, 0.20f, 0), hp + Vector3(-0.32f, 0.26f, 0.20f), 0.018f, 0.018f, scaf);
			IndAddStrut(buildings, hp + Vector3(-0.30f, 0.25f, 0.19f), hp + Vector3(-0.30f, 0.08f, 0.19f), 0.008f, 0.008f, dark);
		}
	}
}

inline void AddLogStack(MeshData &b, const Vector3 &base, float len, float r, bool along_x, const Color &bark, const Color &cut_end, int rows = 3)
{
	Vector3 axis = along_x ? Vector3(len * 0.5f, 0, 0) : Vector3(0, 0, len * 0.5f);
	Vector3 perp = along_x ? Vector3(0, 0, 1) : Vector3(1, 0, 0);
	// Transverse dark skid sleeper timbers keeping logs off dirt
	for (int s = -1; s <= 1; s += 2) {
		Vector3 sp = base + axis * (s * 0.62f) + Vector3(0, 0.012f, 0);
		float span = static_cast<float>(rows) * (r * 2.1f);
		Vector3 sz = along_x ? Vector3(0.036f, 0.024f, span) : Vector3(span, 0.024f, 0.036f);
		b.add_box(sp, sz, ShadeCol(bark, 0.72f), 4.0f, 0.8f);
	}
	for (int row = 0; row < rows; row++) {
		int n = rows - row;
		float y = base.y + 0.020f + r + static_cast<float>(row) * (r * 1.65f);
		for (int i = 0; i < n; i++) {
			float off = (static_cast<float>(i) - 0.5f * static_cast<float>(n - 1)) * (r * 2.05f);
			Vector3 c = Vector3(base.x, y, base.z) + perp * off;
			float jit = (((i * 7 + row * 13) % 3) - 1) * 0.018f;
			Vector3 ax_dir = axis.normalized();
			float shade = 0.90f + 0.08f * static_cast<float>((i + row) % 3);
			b.add_cylinder_h(c - axis + ax_dir * jit, c + axis + ax_dir * jit, r * (0.94f + 0.06f * ((i + row) & 1)), 7,
				ShadeCol(bark, shade), 4.0f, 0.25f, &cut_end, 4.0f, 0.7f);
		}
	}
	// Vertical steel retaining stakes at base sides
	float half_span = static_cast<float>(rows) * (r * 1.06f);
	float stake_h = static_cast<float>(rows) * r * 1.55f + 0.04f;
	for (int side = -1; side <= 1; side += 2) {
		for (int end = -1; end <= 1; end += 2) {
			Vector3 st = base + perp * (side * half_span) + axis * (end * 0.62f);
			b.add_box(st + Vector3(0, stake_h * 0.5f, 0), Vector3(0.020f, stake_h, 0.020f), Color(0.26f, 0.28f, 0.30f), 5.0f, 0.8f);
		}
	}
}

inline void AddDetailedIndustry(MeshData &b, const Godot3DTileData &td, Godot3DClimate climate,
	const Vector3 &tile_center, int tx, int ty, float x0, float z0)
{
	uint32_t rnd = HashTileCoord(tx, ty);
	uint16_t itype = td.extra_id;
	uint8_t gfx = td.variant;

	// Construction stages (organic forests/plantations grow saplings instead of steel scaffolding)
	bool organic = (itype == 3 || itype == 19 || itype == 20 || itype == 26 || itype == 28);
	if (!organic && td.construction_stage < 3) {
		AddConstructionScaffold(b, tile_center, td.construction_stage);
		return;
	}

	Color brick(0.60f, 0.32f, 0.24f);
	Color dark_brick(0.46f, 0.27f, 0.22f);
	Color concrete(0.70f, 0.70f, 0.72f);
	Color dark_concrete(0.48f, 0.49f, 0.51f);
	Color steel(0.56f, 0.59f, 0.64f);
	Color dark_steel(0.22f, 0.24f, 0.28f);
	Color slate_roof(0.28f, 0.31f, 0.36f);
	Color rust_steel(0.62f, 0.34f, 0.22f);
	Color hazard_red(0.84f, 0.22f, 0.16f);
	Color hazard_yellow(0.92f, 0.74f, 0.18f);
	Color white_tank(0.88f, 0.89f, 0.91f);
	Color timber_wall(0.50f, 0.32f, 0.18f);
	Color lumber_blonde(0.84f, 0.70f, 0.42f);
	Color bark_brown(0.32f, 0.20f, 0.11f);
	Color sky_glass(0.28f, 0.48f, 0.64f);
	Color pipe_blue(0.24f, 0.48f, 0.68f);

	switch (itype) {
		case 0: { // Coal Mine (gfx 0..6): headframe w/ spoked sheaves & cross-bracing, winding house, sorting tipple, coal heaps
			if (gfx == 0 || gfx == 1) {
				// Steel lattice winding tower / shaft headframe + cross-bracing + twin spoked sheave wheels
				Vector3 top_c = tile_center + Vector3(0, 1.05f, 0);
				b.add_box(tile_center + Vector3(0, 0.08f, 0), Vector3(0.72f, 0.16f, 0.72f), dark_concrete, 7.0f, 0.0f);
				IndAddHazardStripe(b, tile_center + Vector3(0, 0.15f, 0.355f), Vector3(0.68f, 0.036f, 0.024f), true, hazard_yellow, dark_steel, 6);
				// Recessed shaft collar pit
				b.add_box(tile_center + Vector3(0, 0.165f, 0), Vector3(0.30f, 0.02f, 0.30f), Color(0.08f, 0.08f, 0.10f), 7.0f, 0.0f);
				// Corner lattice legs + A-frame backstay struts toward winding house (+Z)
				Vector3 bl[4] = {
					tile_center + Vector3(-0.28f, 0.14f, -0.28f),
					tile_center + Vector3( 0.28f, 0.14f, -0.28f),
					tile_center + Vector3( 0.28f, 0.14f,  0.28f),
					tile_center + Vector3(-0.28f, 0.14f,  0.28f),
				};
				Vector3 ml[4] = {
					tile_center + Vector3(-0.19f, 0.58f, -0.19f),
					tile_center + Vector3( 0.19f, 0.58f, -0.19f),
					tile_center + Vector3( 0.19f, 0.58f,  0.19f),
					tile_center + Vector3(-0.19f, 0.58f,  0.19f),
				};
				Vector3 tl[4] = {
					top_c + Vector3(-0.11f, 0.0f, -0.11f),
					top_c + Vector3( 0.11f, 0.0f, -0.11f),
					top_c + Vector3( 0.11f, 0.0f,  0.11f),
					top_c + Vector3(-0.11f, 0.0f,  0.11f),
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, bl[i], tl[i], 0.048f, 0.048f, dark_steel);
					IndAddStrut(b, ml[i], ml[j], 0.024f, 0.024f, dark_steel);
					IndAddCrossBraceQuad(b, bl[i], bl[j], ml[i], ml[j], 0.014f, ShadeCol(dark_steel, 1.15f));
					IndAddCrossBraceQuad(b, ml[i], ml[j], tl[i], tl[j], 0.012f, ShadeCol(dark_steel, 1.15f));
				}
				// Diagonal backstays down toward winding house
				IndAddStrut(b, tl[2] + Vector3(0, 0.02f, 0), tile_center + Vector3(0.24f, 0.14f, 0.44f), 0.036f, 0.036f, rust_steel);
				IndAddStrut(b, tl[3] + Vector3(0, 0.02f, 0), tile_center + Vector3(-0.24f, 0.14f, 0.44f), 0.036f, 0.036f, rust_steel);
				// Mid-level cage loading platform + railing + caged ladder (hug legs cleanly)
				IndAddRingCatwalk(b, tile_center + Vector3(0, 0.58f, 0), 0.155f, 0.215f, 8, dark_steel, hazard_yellow, true);
				IndAddCagedLadder(b, tile_center + Vector3(-0.23f, 0.16f, -0.18f), 0.90f, Vector3(-1, 0, 0), steel, true);
				// Sheave wheelhouse + twin spoked cable wheels + beacon
				b.add_box(top_c + Vector3(0, 0.10f, 0), Vector3(0.36f, 0.18f, 0.30f), rust_steel, 2.0f, 0.8f);
				b.add_box(top_c + Vector3(0, 0.20f, 0), Vector3(0.40f, 0.03f, 0.34f), dark_steel, 5.0f, 0.1f);
				IndAddSheaveWheel(b, top_c + Vector3(-0.11f, 0.18f, -0.06f), 0.135f, 0.055f, true, dark_steel, hazard_yellow);
				IndAddSheaveWheel(b, top_c + Vector3( 0.11f, 0.18f,  0.06f), 0.135f, 0.055f, true, dark_steel, hazard_yellow);
				IndAddBeacon(b, top_c + Vector3(0.16f, 0.22f, -0.14f), 0.038f);
				// Twin tensioned hoist cables descending to winding engine house + yard rail spur & cable spool
				IndAddStrut(b, top_c + Vector3(-0.11f, 0.20f, 0.08f), tile_center + Vector3(-0.10f, 0.22f, 0.45f), 0.012f, 0.012f, steel);
				IndAddStrut(b, top_c + Vector3( 0.11f, 0.20f, 0.08f), tile_center + Vector3( 0.10f, 0.22f, 0.45f), 0.012f, 0.012f, steel);
				IndAddCableSpool(b, tile_center + Vector3(0.39f, 0.0f, -0.34f), 0.045f, 0.055f, timber_wall, dark_steel);
				IndAddRailSpur(b, tile_center + Vector3(-0.45f, 0.0f, -0.18f), tile_center + Vector3(-0.45f, 0.0f, 0.30f), 0.065f, timber_wall, steel);
			} else if (gfx == 2) {
				// Soot-stained brick winding engine house + clerestory + tall brick chimney (exact pos)
				b.add_box(tile_center + Vector3(-0.04f, 0.26f, 0), Vector3(0.72f, 0.52f, 0.74f), dark_brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(-0.04f, 0.04f, 0), Vector3(0.75f, 0.08f, 0.77f), dark_concrete, 7.0f, 0.0f);
				b.add_pitched_roof(tile_center + Vector3(-0.04f, 0.52f, 0), 0.78f, 0.80f, 0.20f, false, slate_roof, 2.0f, 0.52f, &dark_brick, 0.0f, 0.15f);
				IndAddClerestoryMonitor(b, tile_center + Vector3(-0.04f, 0.65f, 0), 0.18f, 0.48f, 0.08f, dark_steel, sky_glass, slate_roof, false);
				IndAddLoadingDock(b, tile_center + Vector3(-0.04f, 0.0f, 0.37f), Vector3(0, 0, 1), 0.32f, 0.22f, dark_steel, steel, hazard_yellow, dark_steel);
				// External coal exhaust flue connecting building to chimney
				IndAddPipeRun(b, tile_center + Vector3(0.18f, 0.16f, -0.20f), tile_center + Vector3(0.30f, 0.16f, -0.26f), 0.048f, dark_steel, steel);
				IndAddChimneyDetail(b, tile_center + Vector3(0.30f, 0.0f, -0.26f), 0.085f, 0.055f, 0.88f, dark_brick, 0.0f, 0.15f, hazard_red, white_tank, true, true, Vector3(1, 0, -1));
			} else if (gfx == 3 || gfx == 4) {
				// Huge black coal stockpile mounds + buttressed bunker wall + coal loader dump truck
				b.add_box(tile_center + Vector3(0, 0.08f, 0.40f), Vector3(0.88f, 0.16f, 0.06f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.40f, 0.08f, 0), Vector3(0.06f, 0.16f, 0.84f), timber_wall, 4.0f, 0.8f);
				for (int i = -1; i <= 1; i++) {
					b.add_box(tile_center + Vector3(i * 0.30f, 0.09f, 0.435f), Vector3(0.036f, 0.18f, 0.036f), dark_steel, 5.0f, 0.8f);
					b.add_box(tile_center + Vector3(-0.435f, 0.09f, i * 0.28f), Vector3(0.036f, 0.18f, 0.036f), dark_steel, 5.0f, 0.8f);
				}
				Color coal(0.10f, 0.10f, 0.12f);
				IndAddYardPad(b, tile_center, 0.90f, 0.90f, Color(0.18f, 0.18f, 0.20f), 7.0f, 0.0f, false, false);
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.10f), 0.30f, 0.04f, 0.38f, 8, coal, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.16f, 0,  0.14f), 0.28f, 0.04f, 0.30f, 7, ShadeCol(coal, 1.15f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.14f, 0, -0.18f), 0.22f, 0.03f, 0.25f, 6, ShadeCol(coal, 1.25f), 7.0f, 0.0f);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.42f, 0.10f, -0.36f), tile_center + Vector3(-0.14f, 0.42f, -0.10f), 0.10f, 0.045f, dark_steel, coal, tile_center.y, false);
				if (gfx == 4) {
					IndAddWorkTruck(b, tile_center + Vector3(0.28f, 0.016f, 0.24f), 2.35f, hazard_yellow, dark_steel, true);
				} else {
					IndAddPalletCrates(b, tile_center + Vector3(0.28f, 0.016f, 0.28f), 0.4f, timber_wall, dark_steel, hazard_yellow, 1);
					IndAddGasRack(b, tile_center + Vector3(-0.26f, 0.016f, 0.28f), Color(0.18f, 0.44f, 0.66f), hazard_red, dark_steel);
				}
			} else {
				// Coal tipple / sorting shed + elevated hooded conveyor gallery + hazard dock
				b.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.70f, 0.44f, 0.64f), brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.74f, 0.06f, 0.68f), dark_concrete, 7.0f, 0.0f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.44f, 0), 0.76f, 0.70f, 0.16f, true, slate_roof, 2.0f, 0.52f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.60f, 0), 0.72f, true, dark_steel, steel, 2);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.44f, 0.14f, 0.22f), tile_center + Vector3(0.30f, 0.49f, -0.14f), 0.14f, 0.055f, dark_steel, Color(0.11f, 0.11f, 0.13f), tile_center.y, true);
				IndAddLoadingDock(b, tile_center + Vector3(0.08f, 0, 0.32f), Vector3(0, 0, 1), 0.30f, 0.20f, rust_steel, dark_steel, hazard_yellow, dark_steel);
				IndAddBarrelCluster(b, tile_center + Vector3(-0.28f, 0, -0.34f), hazard_red, dark_steel, hazard_yellow);
			}
			break;
		}

		case 1: { // Power Station (gfx 7..10): cooling tower w/ ribs & diagonal stilts, turbine hall + twin banded stacks, coal crusher, HV substation
			if (gfx == 7) {
				// Monumental hyperbolic concrete cooling tower on diagonal V-stilts + basin pool + ribs + beacon
				b.add_prism_cone(tile_center, 0.44f, 0.44f, 0.07f, 12, dark_concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 0.068f, 0), 0.39f, 0.39f, 0.015f, 12, Color(0.16f, 0.42f, 0.52f), 6.0f, 0.2f);
				// Diagonal V-columns ringing the air intake skirt
				for (int i = 0; i < 12; i++) {
					float a = (2.0f * kPi * static_cast<float>(i)) / 12.0f;
					float a_next = a + (kPi / 12.0f);
					Vector3 g(tile_center.x + std::cos(a) * 0.41f, tile_center.y + 0.06f, tile_center.z + std::sin(a) * 0.41f);
					Vector3 t0(tile_center.x + std::cos(a_next) * 0.36f, tile_center.y + 0.16f, tile_center.z + std::sin(a_next) * 0.36f);
					Vector3 t1(tile_center.x + std::cos(a - (kPi / 12.0f)) * 0.36f, tile_center.y + 0.16f, tile_center.z + std::sin(a - (kPi / 12.0f)) * 0.36f);
					IndAddStrut(b, g, t0, 0.026f, 0.026f, concrete, 5.0f, 0.1f);
					IndAddStrut(b, g, t1, 0.026f, 0.026f, concrete, 5.0f, 0.1f);
				}
				b.add_prism_cone(tile_center + Vector3(0, 0.14f, 0), 0.36f, 0.24f, 0.68f, 12, concrete, 5.0f, 0.1f);
				IndAddCoolingBands(b, tile_center + Vector3(0, 0.14f, 0), 0.36f, 0.24f, 0.68f, 3, dark_concrete);
				b.add_prism_cone(tile_center + Vector3(0, 0.82f, 0), 0.24f, 0.29f, 0.32f, 12, ShadeCol(concrete, 1.04f), 5.0f, 0.1f);
				IndAddCoolingBands(b, tile_center + Vector3(0, 0.82f, 0), 0.24f, 0.29f, 0.32f, 1, hazard_red);
				// Crown parapet ring + dark hollow opening + aviation beacon + basin water-intake return pipes
				b.add_prism_cone(tile_center + Vector3(0, 1.11f, 0), 0.305f, 0.305f, 0.032f, 12, dark_concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 1.13f, 0), 0.24f, 0.24f, 0.020f, 12, Color(0.08f, 0.09f, 0.11f), 7.0f, 0.0f);
				IndAddBeacon(b, tile_center + Vector3(0.28f, 1.15f, 0.0f), 0.038f);
				IndAddPipeRun(b, tile_center + Vector3(0.36f, 0.045f, 0.14f), tile_center + Vector3(0.47f, 0.045f, 0.14f), 0.032f, dark_concrete, dark_steel);
				IndAddPipeRun(b, tile_center + Vector3(0.36f, 0.045f, -0.14f), tile_center + Vector3(0.47f, 0.045f, -0.14f), 0.032f, pipe_blue, dark_steel);
				IndAddRustSkirt(b, tile_center + Vector3(0, 0.0f, 0), 0.44f, 0.032f, 12, Color(0.34f, 0.34f, 0.32f));
			} else if (gfx == 8) {
				// Brick & glass turbine hall + clerestory + twin towering red/white smokestacks (exact anchors!)
				b.add_box(tile_center + Vector3(0, 0.30f, 0.06f), Vector3(0.84f, 0.60f, 0.68f), brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(0, 0.04f, 0.06f), Vector3(0.88f, 0.08f, 0.72f), dark_concrete, 7.0f, 0.0f);
				// Structural brick pilasters along front wall
				for (int p = -1; p <= 1; p++) {
					b.add_box(tile_center + Vector3(p * 0.28f, 0.30f, 0.405f), Vector3(0.055f, 0.60f, 0.035f), dark_brick, 5.0f, 0.1f);
				}
				b.add_box(tile_center + Vector3(0, 0.64f, 0.06f), Vector3(0.76f, 0.08f, 0.58f), slate_roof, 2.0f, 0.8f);
				IndAddClerestoryMonitor(b, tile_center + Vector3(0, 0.68f, 0.06f), 0.58f, 0.22f, 0.08f, dark_steel, sky_glass, slate_roof, true);
				IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.40f), Vector3(0, 0, 1), 0.32f, 0.22f, dark_steel, steel, hazard_yellow, dark_steel);
				// Twin exact-position smokestacks with ladders, flue ducts & aviation beacons
				for (int s = -1; s <= 1; s += 2) {
					Vector3 sb = tile_center + Vector3(s * 0.22f, 0.58f, -0.24f);
					b.add_prism_cone(sb, 0.085f, 0.065f, 0.52f, 10, concrete, 5.0f, 0.1f);
					b.add_prism_cone(sb + Vector3(0, 0.52f, 0), 0.065f, 0.055f, 0.16f, 10, hazard_red, 5.0f, 0.8f);
					b.add_prism_cone(sb + Vector3(0, 0.68f, 0), 0.055f, 0.048f, 0.12f, 10, white_tank, 5.0f, 0.8f);
					b.add_prism_cone(sb + Vector3(0, 0.785f, 0), 0.058f, 0.058f, 0.025f, 10, dark_steel, 5.0f, 0.8f);
					b.add_prism_cone(sb + Vector3(0, 0.805f, 0), 0.036f, 0.036f, 0.012f, 8, Color(0.08f, 0.08f, 0.09f), 7.0f, 0.0f);
					IndAddPipeRun(b, tile_center + Vector3(s * 0.22f, 0.58f, -0.10f), sb + Vector3(0, 0.06f, 0), 0.045f, dark_steel, steel);
					IndAddBeacon(b, sb + Vector3(s * 0.052f, 0.815f, 0), 0.036f);
					IndAddCagedLadder(b, sb + Vector3(s * 0.082f, 0.02f, 0), 0.72f, Vector3(static_cast<float>(s), 0, 0), dark_steel, true);
					IndAddRustSkirt(b, sb, 0.085f, 0.08f, 10, Color(0.30f, 0.28f, 0.26f));
				}
				IndAddCableSpool(b, tile_center + Vector3(0.35f, 0.0f, -0.34f), 0.044f, 0.052f, timber_wall, dark_steel);
			} else if (gfx == 9) {
				// Boiler house + coal bunker + external dust cyclones + trestle feed conveyor
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.76f, 0.48f, 0.72f), Color(0.54f, 0.52f, 0.50f), 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.49f, 0), Vector3(0.80f, 0.04f, 0.76f), dark_steel, 2.0f, 0.8f);
				// External steel precipitator ducts
				IndAddPipeRun(b, tile_center + Vector3(-0.22f, 0.42f, -0.22f), tile_center + Vector3(0.24f, 0.42f, -0.22f), 0.055f, steel, dark_steel, true, true);
				IndAddPipeRun(b, tile_center + Vector3(0.24f, 0.18f, -0.22f), tile_center + Vector3(0.24f, 0.42f, -0.22f), 0.048f, steel, dark_steel);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.51f, 0.06f), 0.56f, true, dark_steel, steel, 3);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.42f, 0.12f, 0.34f), tile_center + Vector3(0.24f, 0.53f, -0.18f), 0.16f, 0.065f, dark_steel, Color(0.11f, 0.11f, 0.13f), tile_center.y, true);
				b.add_prism_cone(tile_center + Vector3(-0.26f, 0, 0.26f), 0.22f, 0.04f, 0.24f, 7, Color(0.11f, 0.11f, 0.13f), 7.0f, 0.0f);
			} else {
				// High-voltage electrical transformer substation + finned radiators + ceramic insulators + sagging catenary power cables
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.88f, 0.08f, 0.88f), Color(0.48f, 0.50f, 0.52f), 5.0f, 0.1f);
				IndAddYardPad(b, tile_center + Vector3(0, 0.072f, 0), 0.80f, 0.80f, Color(0.42f, 0.43f, 0.45f), 5.0f, 0.1f, false, true, true, 0.34f);
				// Chain-link corner posts & perimeter rail
				for (int sx = -1; sx <= 1; sx += 2) {
					for (int sz = -1; sz <= 1; sz += 2) {
						b.add_box(tile_center + Vector3(sx * 0.41f, 0.135f, sz * 0.41f), Vector3(0.022f, 0.12f, 0.022f), steel, 5.0f, 0.1f);
					}
					IndAddStrut(b, tile_center + Vector3(sx * 0.41f, 0.18f, -0.41f), tile_center + Vector3(sx * 0.41f, 0.18f, 0.41f), 0.012f, 0.012f, steel, 5.0f, 0.1f);
					IndAddStrut(b, tile_center + Vector3(-0.41f, 0.18f, sx * 0.41f), tile_center + Vector3(0.41f, 0.18f, sx * 0.41f), 0.012f, 0.012f, steel, 5.0f, 0.1f);
				}
				for (int i = -1; i <= 1; i += 2) {
					Vector3 tb = tile_center + Vector3(i * 0.22f, 0.08f, 0.14f);
					b.add_box(tb + Vector3(0, 0.12f, 0), Vector3(0.24f, 0.24f, 0.24f), Color(0.34f, 0.40f, 0.36f), 5.0f, 0.1f);
					// Cooling radiator fins
					for (int f = -1; f <= 1; f++) {
						b.add_box(tb + Vector3(f * 0.08f, 0.12f, 0.135f), Vector3(0.022f, 0.18f, 0.045f), dark_steel, 5.0f, 0.1f);
					}
					// Multi-ribbed ceramic HV bushings
					for (int bi = -1; bi <= 1; bi += 2) {
						Vector3 bp = tb + Vector3(bi * 0.06f, 0.24f, -0.02f);
						b.add_prism_cone(bp, 0.026f, 0.016f, 0.15f, 6, sky_glass, 6.0f, 0.2f);
						b.add_prism_cone(bp + Vector3(0, 0.05f, 0), 0.036f, 0.036f, 0.012f, 6, Color(0.58f, 0.34f, 0.24f), 5.0f, 0.1f);
						b.add_prism_cone(bp + Vector3(0, 0.10f, 0), 0.032f, 0.032f, 0.012f, 6, Color(0.58f, 0.34f, 0.24f), 5.0f, 0.1f);
					}
					// Lattice steel A-frame pylon legs
					Vector3 pl0 = tile_center + Vector3(i * 0.32f, 0.08f, -0.28f);
					Vector3 pl1 = tile_center + Vector3(i * 0.32f, 0.08f, -0.16f);
					Vector3 pt = tile_center + Vector3(i * 0.32f, 0.66f, -0.22f);
					IndAddStrut(b, pl0, pt, 0.030f, 0.030f, steel, 5.0f, 0.1f);
					IndAddStrut(b, pl1, pt, 0.030f, 0.030f, steel, 5.0f, 0.1f);
					IndAddStrut(b, pl0.lerp(pt, 0.5f), pl1.lerp(pt, 0.5f), 0.018f, 0.018f, steel, 5.0f, 0.1f);
				}
				// Crossarm truss + hanging ceramic insulator strings + sagging catenary power cables
				IndAddStrut(b, tile_center + Vector3(-0.38f, 0.60f, -0.22f), tile_center + Vector3(0.38f, 0.60f, -0.22f), 0.042f, 0.042f, steel, 5.0f, 0.1f);
				IndAddStrut(b, tile_center + Vector3(-0.36f, 0.66f, -0.22f), tile_center + Vector3(0.36f, 0.66f, -0.22f), 0.022f, 0.022f, steel, 5.0f, 0.1f);
				for (int wire = -1; wire <= 1; wire++) {
					Vector3 anchor = tile_center + Vector3(wire * 0.22f, 0.60f, -0.22f);
					b.add_box(anchor - Vector3(0, 0.045f, 0), Vector3(0.026f, 0.065f, 0.026f), sky_glass, 6.0f, 0.2f);
					IndAddSagCable(b, tile_center + Vector3(wire * 0.22f, 0.45f, 0.12f), anchor - Vector3(0, 0.07f, 0), 0.045f, 0.012f, dark_steel, 4);
				}
				// Horizontal overhead bus jumper sagging across pylons
				IndAddSagCable(b, tile_center + Vector3(-0.32f, 0.66f, -0.22f), tile_center + Vector3(0.32f, 0.66f, -0.22f), 0.042f, 0.010f, dark_steel, 4);
				IndAddCableSpool(b, tile_center + Vector3(0.0f, 0.088f, 0.28f), 0.042f, 0.052f, timber_wall, dark_steel);
				IndAddHazardStripe(b, tile_center + Vector3(0, 0.095f, 0.415f), Vector3(0.30f, 0.028f, 0.022f), true, hazard_yellow, dark_steel, 4);
			}
			break;
		}

		case 2: { // SAWMILL (gfx 11..15): Saw hall + log intake roller + sawdust cyclone, kiln, open plank shed, log piles, sawdust mound + forklift!
			if (gfx == 11) {
				// Main Timber Saw Hall: plank walls, corrugated roof w/ ridge vents, intake roller w/ raw log, dust cyclone & ducting
				b.add_box(tile_center + Vector3(0.06f, 0.24f, 0), Vector3(0.68f, 0.48f, 0.72f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0.06f, 0.03f, 0), Vector3(0.72f, 0.06f, 0.76f), dark_concrete, 5.0f, 0.1f);
				b.add_pitched_roof(tile_center + Vector3(0.06f, 0.48f, 0), 0.80f, 0.80f, 0.22f, true, rust_steel, 2.0f, 0.8f, &timber_wall, 4.0f, 0.8f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0.06f, 0.70f, 0), 0.76f, true, dark_steel, steel, 2);
				// Intake roller bed + steel legs + side guide rails + raw bark log entering west doorway
				b.add_box(tile_center + Vector3(-0.34f, 0.065f, 0), Vector3(0.04f, 0.13f, 0.22f), dark_steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.20f, 0.08f, 0), Vector3(0.04f, 0.16f, 0.22f), dark_steel, 5.0f, 0.8f);
				IndAddStrut(b, tile_center + Vector3(-0.46f, 0.13f, 0.0f), tile_center + Vector3(-0.18f, 0.19f, 0.0f), 0.22f, 0.038f, dark_steel);
				IndAddStrut(b, tile_center + Vector3(-0.46f, 0.16f, 0.10f), tile_center + Vector3(-0.18f, 0.22f, 0.10f), 0.018f, 0.022f, hazard_yellow);
				IndAddStrut(b, tile_center + Vector3(-0.46f, 0.16f, -0.10f), tile_center + Vector3(-0.18f, 0.22f, -0.10f), 0.018f, 0.022f, hazard_yellow);
				b.add_cylinder_h(tile_center + Vector3(-0.46f, 0.20f, 0.0f), tile_center + Vector3(-0.16f, 0.25f, 0.0f), 0.068f, 8, bark_brown, 4.0f, 0.2f, &lumber_blonde, 4.0f, 0.7f);
				// Galvanized steel sawdust cyclone collector on steel tripod legs + flanged duct pipe
				Vector3 cyc = tile_center + Vector3(0.28f, 0.54f, -0.24f);
				b.add_prism_cone(cyc, 0.04f, 0.13f, 0.24f, 10, steel, 5.0f, 0.8f);
				b.add_prism_cone(cyc + Vector3(0, 0.24f, 0), 0.13f, 0.13f, 0.16f, 10, steel, 5.0f, 0.8f);
				b.add_prism_cone(cyc + Vector3(0, 0.40f, 0), 0.055f, 0.055f, 0.10f, 8, dark_steel, 5.0f, 0.8f);
				IndAddPipeRun(b, tile_center + Vector3(0.10f, 0.62f, -0.12f), cyc + Vector3(0, 0.30f, 0), 0.042f, steel, dark_steel);
				IndAddPipeRun(b, cyc, tile_center + Vector3(0.28f, 0.08f, -0.24f), 0.032f, dark_steel, steel);
				IndAddLoadingDock(b, tile_center + Vector3(0.06f, 0, 0.36f), Vector3(0, 0, 1), 0.28f, 0.20f, rust_steel, timber_wall, hazard_yellow, dark_steel);
				IndAddYardPad(b, tile_center + Vector3(-0.34f, 0, 0.0f), 0.26f, 0.36f, Color(0.76f, 0.64f, 0.36f), 4.0f, 0.2f);
				IndAddCableSpool(b, tile_center + Vector3(-0.34f, 0, 0.34f), 0.042f, 0.050f, timber_wall, dark_steel);
			} else if (gfx == 12) {
				// Brick Timber Drying Kiln Shed + twin silver exhaust vents + stickered blonde plank stacks + forklift
				b.add_box(tile_center + Vector3(-0.08f, 0.20f, -0.06f), Vector3(0.62f, 0.40f, 0.56f), Color(0.58f, 0.30f, 0.22f), 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.08f, 0.20f, 0.225f), Vector3(0.24f, 0.28f, 0.02f), dark_steel, 2.0f, 0.8f);
				b.add_box(tile_center + Vector3( 0.14f, 0.20f, 0.225f), Vector3(0.16f, 0.28f, 0.02f), steel, 2.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(-0.08f, 0.40f, -0.06f), 0.68f, 0.62f, 0.18f, true, slate_roof, 2.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(-0.20f, 0.48f, -0.06f), 0.045f, 0.045f, 0.26f, 8, steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(-0.20f, 0.74f, -0.06f), 0.068f, 0.025f, 0.03f, 8, dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3( 0.04f, 0.48f, -0.06f), 0.045f, 0.045f, 0.26f, 8, steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3( 0.04f, 0.74f, -0.06f), 0.068f, 0.025f, 0.03f, 8, dark_steel, 5.0f, 0.8f);
				// Stickered drying plank stacks with spacer battens
				for (int tier = 0; tier < 2; tier++) {
					float y = 0.04f + tier * 0.082f;
					b.add_box(tile_center + Vector3(0.14f, y, 0.28f), Vector3(0.36f, 0.060f, 0.18f), ShadeCol(lumber_blonde, 0.94f + 0.06f * tier), 4.0f, 0.8f);
					b.add_box(tile_center + Vector3(0.02f, y + 0.036f, 0.28f), Vector3(0.018f, 0.014f, 0.19f), bark_brown, 4.0f, 0.8f);
					b.add_box(tile_center + Vector3(0.26f, y + 0.036f, 0.28f), Vector3(0.018f, 0.014f, 0.19f), bark_brown, 4.0f, 0.8f);
				}
				IndAddForklift(b, tile_center + Vector3(-0.26f, 0, 0.30f), 0.25f, hazard_yellow, dark_steel, &lumber_blonde);
			} else if (gfx == 13) {
				// Open-Sided Covered Lumber Storage Shed (braced timber posts + corrugated roof over stickered plank stacks)
				for (int px = -1; px <= 1; px += 2) {
					for (int pz = -1; pz <= 1; pz += 2) {
						Vector3 pb = tile_center + Vector3(px * 0.34f, 0, pz * 0.34f);
						b.add_box(pb + Vector3(0, 0.20f, 0), Vector3(0.052f, 0.40f, 0.052f), timber_wall, 4.0f, 0.8f);
						b.add_box(pb + Vector3(0, 0.03f, 0), Vector3(0.08f, 0.06f, 0.08f), dark_concrete, 5.0f, 0.1f);
						// Knee braces
						IndAddStrut(b, pb + Vector3(0, 0.28f, 0), pb + Vector3(-px * 0.11f, 0.39f, 0), 0.024f, 0.024f, timber_wall, 4.0f, 0.8f);
					}
				}
				b.add_pitched_roof(tile_center + Vector3(0, 0.40f, 0), 0.88f, 0.88f, 0.16f, true, rust_steel, 2.0f, 0.8f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.56f, 0), 0.84f, true, dark_steel, steel, 2);
				for (int tier = 0; tier < 3; tier++) {
					float y = 0.055f + tier * 0.088f;
					b.add_box(tile_center + Vector3(0, y, -0.14f), Vector3(0.56f, 0.060f, 0.22f), lumber_blonde, 4.0f, 0.8f);
					b.add_box(tile_center + Vector3(0, y,  0.14f), Vector3(0.56f, 0.060f, 0.22f), ShadeCol(lumber_blonde, 0.90f), 4.0f, 0.8f);
					// Dark steel bundling straps wrapping sawn plank stacks
					for (int bs = -1; bs <= 1; bs += 2) {
						b.add_box(tile_center + Vector3(bs * 0.16f, y, -0.14f), Vector3(0.012f, 0.064f, 0.226f), dark_steel, 5.0f, 0.1f);
						b.add_box(tile_center + Vector3(bs * 0.16f, y,  0.14f), Vector3(0.012f, 0.064f, 0.226f), dark_steel, 5.0f, 0.1f);
					}
					if (tier < 2) {
						for (int sx = -1; sx <= 1; sx++) {
							b.add_box(tile_center + Vector3(sx * 0.20f, y + 0.037f, -0.14f), Vector3(0.022f, 0.015f, 0.23f), bark_brown, 4.0f, 0.8f);
							b.add_box(tile_center + Vector3(sx * 0.20f, y + 0.037f,  0.14f), Vector3(0.022f, 0.015f, 0.23f), bark_brown, 4.0f, 0.8f);
						}
					}
				}
			} else if (gfx == 14) {
				// Raw Felled Timber Log Yard + skid rails + steel stakes + occasional logging truck
				AddLogStack(b, tile_center + Vector3(0, 0, -0.22f), 0.72f, 0.058f, true, bark_brown, lumber_blonde, 3);
				AddLogStack(b, tile_center + Vector3(0, 0,  0.22f), 0.68f, 0.055f, true, bark_brown, lumber_blonde, 3);
				if (rnd & 1) {
					IndAddForklift(b, tile_center + Vector3(0.32f, 0, 0.0f), 0.0f, Color(0.86f, 0.42f, 0.14f), dark_steel);
				}
			} else {
				// Golden Sawdust Silo & Pile + Sawn Timber Stacks + Wooden Yard Fence + flatbed truck
				Color sawdust(0.86f, 0.74f, 0.40f);
				b.add_prism_cone(tile_center + Vector3(-0.16f, 0, -0.12f), 0.28f, 0.03f, 0.34f, 9, sawdust, 4.0f, 0.2f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0.22f, -0.22f), 0.11f, 0.11f, 0.34f, 10, steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0.08f, -0.22f), 0.04f, 0.11f, 0.14f, 10, dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0.56f, -0.22f), 0.12f, 0.015f, 0.09f, 10, rust_steel, 2.0f, 0.8f);
				for (int lx = -1; lx <= 1; lx += 2) {
					for (int lz = -1; lz <= 1; lz += 2) {
						b.add_box(tile_center + Vector3(0.24f + lx * 0.08f, 0.11f, -0.22f + lz * 0.08f), Vector3(0.022f, 0.22f, 0.022f), dark_steel, 5.0f, 0.8f);
					}
				}
				b.add_box(tile_center + Vector3(0.22f, 0.09f, 0.14f), Vector3(0.28f, 0.18f, 0.24f), lumber_blonde, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.26f, 0.06f, 0.24f), Vector3(0.24f, 0.12f, 0.16f), timber_wall, 4.0f, 0.8f);
				IndAddStrut(b, tile_center + Vector3(-0.42f, 0.08f, 0.41f), tile_center + Vector3(0.42f, 0.08f, 0.41f), 0.018f, 0.032f, timber_wall, 4.0f, 0.8f);
				IndAddWorkTruck(b, tile_center + Vector3(0.04f, 0, 0.33f), 0.0f, Color(0.24f, 0.46f, 0.32f), timber_wall, false);
			}
			break;
		}

		case 3: { // Forest (gfx 16..17): Managed timber stand + logging clearings with stumps, felled logs, & woodcutters' tools
			bool is_clearing = ((rnd % 5) == 0);
			if (td.construction_stage < 3) {
				for (int i = 0; i < 3; i++) {
					float u = 0.25f + i * 0.24f;
					float v = 0.35f + (i % 2) * 0.28f;
					Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					b.add_prism_cone(bp, 0.022f, 0.014f, 0.14f, 6, bark_brown, 4.0f, 0.2f);
					b.add_prism_cone(bp + Vector3(0, 0.06f, 0), 0.08f, 0.005f, 0.18f + td.construction_stage * 0.06f, 6, Color(0.14f, 0.38f, 0.14f), 3.0f, 0.3f);
				}
			} else if (is_clearing) {
				for (int s = 0; s < 3; s++) {
					float sx = 0.22f + s * 0.26f, sz = (s % 2 == 0) ? 0.26f : 0.72f;
					Vector3 sp(x0 + sx, BilinearHeight(td, sx, sz, true), z0 + sz);
					b.add_cylinder_h(sp, sp + Vector3(0, 0.09f, 0), 0.065f, 7, bark_brown, 4.0f, 0.2f, &lumber_blonde, 4.0f, 0.7f);
				}
				AddLogStack(b, tile_center + Vector3(0, 0, -0.02f), 0.56f, 0.052f, (rnd & 1) != 0, bark_brown, lumber_blonde, 2);
				b.add_prism_cone(tile_center + Vector3(0.32f, 0, -0.32f), 0.10f, 0.02f, 0.08f, 6, Color(0.76f, 0.62f, 0.34f), 4.0f, 0.2f);
			} else {
				static constexpr float kOff[4][2] = {{-0.23f, -0.21f}, {0.22f, 0.22f}, {-0.21f, 0.23f}, {0.23f, -0.20f}};
				for (int ti = 0; ti < 4; ti++) {
					uint32_t trnd = HashTileCoord(tx, ty, static_cast<uint32_t>(ti + 7));
					float u = std::clamp(0.5f + kOff[ti][0], 0.12f, 0.88f);
					float v = std::clamp(0.5f + kOff[ti][1], 0.12f, 0.88f);
					Vector3 base(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					float sc = 0.92f + ((trnd >> 8) & 15) / 30.0f;
					float rot0 = static_cast<float>((trnd >> 16) & 63) * 0.1f;
					b.add_prism_cone(base, 0.048f * sc, 0.022f * sc, 0.44f * sc, 6, bark_brown, 4.0f, 0.2f);
					Color leaf = (climate == Godot3DClimate::Arctic && td.ground_kind == 4)
						? Color(0.18f, 0.38f, 0.32f)
						: Color(0.09f, 0.29f, 0.12f);
					b.add_prism_cone(base + Vector3(0, 0.16f * sc, 0), 0.20f * sc, 0.05f * sc, 0.26f * sc, 8, ShadeCol(leaf, 0.88f), 3.0f, 0.2f, rot0);
					b.add_prism_cone(base + Vector3(0, 0.30f * sc, 0), 0.16f * sc, 0.03f * sc, 0.24f * sc, 8, leaf, 3.0f, 0.4f, rot0 + 0.4f);
					b.add_prism_cone(base + Vector3(0, 0.44f * sc, 0), 0.10f * sc, 0.004f, 0.20f * sc, 6, ShadeCol(leaf, 1.14f), 3.0f, 0.7f, rot0 + 0.8f);
				}
				// Small undergrowth fern/bush cluster
				float bu = 0.46f + static_cast<float>(rnd & 7) * 0.01f;
				float bv = 0.46f + static_cast<float>((rnd >> 3) & 7) * 0.01f;
				Vector3 bp(x0 + bu, BilinearHeight(td, bu, bv, false), z0 + bv);
				b.add_foliage_cluster(bp + Vector3(0, 0.05f, 0), 0.08f, 0.055f, 0.08f, 6, Color(0.16f, 0.40f, 0.14f), 3.0f);
			}
			break;
		}

		case 4: { // OIL REFINERY (gfx 18..23): bunded tanks w/ wrap stairs, distillation towers w/ catwalks & risers, pipe rack w/ flanges/valves, Horton sphere, flare stack, control gantry!
			if (gfx == 18) {
				// Floating-roof cylindrical crude storage tank inside raised concrete bund wall + wrap-around stairs + outlet manifold
				b.add_box(tile_center + Vector3(0, 0.025f, 0), Vector3(0.92f, 0.05f, 0.92f), dark_concrete, 5.0f, 0.1f);
				// Perimeter concrete containment bund curb
				b.add_box(tile_center + Vector3(0, 0.075f,  0.44f), Vector3(0.92f, 0.07f, 0.045f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.075f, -0.44f), Vector3(0.92f, 0.07f, 0.045f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( 0.44f, 0.075f, 0), Vector3(0.045f, 0.07f, 0.84f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.44f, 0.075f, 0), Vector3(0.045f, 0.07f, 0.84f), concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 0.05f, 0), 0.35f, 0.35f, 0.41f, 14, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.34f, 0), 0.356f, 0.356f, 0.05f, 14, hazard_red, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.46f, 0), 0.365f, 0.04f, 0.08f, 14, Color(0.50f, 0.53f, 0.58f), 5.0f, 0.1f);
				IndAddRingCatwalk(b, tile_center + Vector3(0, 0.46f, 0), 0.33f, 0.37f, 10, dark_steel, hazard_yellow, true);
				IndAddTankStairWrap(b, tile_center + Vector3(0, 0.05f, 0), 0.35f, 0.41f, 8, 0.25f, 1.85f, steel, hazard_yellow);
				IndAddPipeRun(b, tile_center + Vector3(-0.34f, 0.12f, 0.26f), tile_center + Vector3(-0.46f, 0.12f, 0.26f), 0.032f, steel, dark_steel);
				IndAddValveWheel(b, tile_center + Vector3(-0.38f, 0.15f, 0.26f), 0.026f, true, dark_steel, hazard_red);
				IndAddRustSkirt(b, tile_center + Vector3(0, 0.05f, 0), 0.35f, 0.048f, 14, Color(0.32f, 0.29f, 0.27f));
				IndAddTankSightGauge(b, tile_center + Vector3(0, 0.05f, 0), 0.35f, 0.36f, Vector3(0.4f, 0, 1.0f), 0.68f, dark_steel, Color(0.20f, 0.72f, 0.44f));
				IndAddYardPad(b, tile_center + Vector3(-0.36f, 0.042f, 0.26f), 0.16f, 0.14f, Color(0.16f, 0.16f, 0.18f), 7.0f, 0.0f);
			} else if (gfx == 19) {
				// Twin Silver Fractional Distillation Towers (EXACT anchors) + tray catwalk rings, overhead vapor elbow, vertical risers & caged ladder
				for (int i = 0; i < 2; i++) {
					Vector3 tp = tile_center + Vector3(i == 0 ? -0.18f : 0.20f, 0, i == 0 ? -0.12f : 0.16f);
					float th = (i == 0) ? 1.24f : 1.02f;
					float r = (i == 0) ? 0.14f : 0.115f;
					b.add_prism_cone(tp, r * 1.18f, r * 1.04f, 0.08f, 12, dark_concrete, 5.0f, 0.1f);
					b.add_prism_cone(tp, r, r, th, 12, white_tank, 5.0f, 0.8f);
					b.add_prism_cone(tp + Vector3(0, th, 0), r, 0.02f, 0.08f, 12, steel, 5.0f, 0.8f);
					// Walkways with real perimeter safety railings
					IndAddRingCatwalk(b, tp + Vector3(0, th * 0.44f, 0), r, r + 0.055f, 8, dark_steel, hazard_yellow, true);
					IndAddRingCatwalk(b, tp + Vector3(0, th * 0.78f, 0), r, r + 0.055f, 8, dark_steel, hazard_yellow, true);
					// External vertical reflux riser pipe + top elbow
					Vector3 rdir = (i == 0) ? Vector3(-1, 0, 0) : Vector3(1, 0, 0);
					IndAddPipeRun(b, tp + rdir * (r + 0.028f) + Vector3(0, 0.14f, 0), tp + rdir * (r + 0.028f) + Vector3(0, th * 0.90f, 0), 0.022f, pipe_blue, dark_steel, true, true);
					IndAddCagedLadder(b, tp + Vector3(0, 0.08f, r + 0.015f), th * 0.82f, Vector3(0, 0, 1), dark_steel, true);
					IndAddRustSkirt(b, tp + Vector3(0, 0.08f, 0), r, 0.06f, 12, Color(0.32f, 0.30f, 0.28f));
					IndAddTankSightGauge(b, tp + Vector3(0, 0.08f, 0), r, th * 0.36f, -rdir, (i == 0) ? 0.76f : 0.54f, dark_steel, Color(0.88f, 0.62f, 0.18f));
					IndAddBeacon(b, tp + Vector3(0, th + 0.09f, 0), 0.036f);
				}
				// Horizontal exchanger drum + flanged bridge pipes
				b.add_cylinder_h(tile_center + Vector3(-0.36f, 0.20f, 0.24f), tile_center + Vector3(0.06f, 0.20f, 0.24f), 0.09f, 10, steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.26f, 0.08f, 0.24f), Vector3(0.04f, 0.16f, 0.14f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.04f, 0.08f, 0.24f), Vector3(0.04f, 0.16f, 0.14f), dark_concrete, 5.0f, 0.1f);
				IndAddPipeRun(b, tile_center + Vector3(-0.18f, 0.82f, -0.12f), tile_center + Vector3(0.20f, 0.82f, 0.16f), 0.042f, steel, dark_steel, true, true);
				IndAddPipeRun(b, tile_center + Vector3(-0.18f, 0.54f, -0.12f), tile_center + Vector3(0.20f, 0.54f, 0.16f), 0.032f, hazard_yellow, dark_steel, true, false);
			} else if (gfx == 20) {
				// Overhead Multi-Tier Steel Pipe Rack + flanges, elbows, valve manifold, process drum & barrels
				for (int sx = -1; sx <= 1; sx += 2) {
					Vector3 p_f = tile_center + Vector3(sx * 0.34f, 0,  0.32f);
					Vector3 p_b = tile_center + Vector3(sx * 0.34f, 0, -0.32f);
					b.add_box(p_f + Vector3(0, 0.24f, 0), Vector3(0.048f, 0.48f, 0.048f), dark_steel, 5.0f, 0.8f);
					b.add_box(p_b + Vector3(0, 0.24f, 0), Vector3(0.048f, 0.48f, 0.048f), dark_steel, 5.0f, 0.8f);
					IndAddStrut(b, p_f + Vector3(0, 0.36f, 0), p_b + Vector3(0, 0.36f, 0), 0.042f, 0.032f, dark_steel);
					IndAddStrut(b, p_f + Vector3(0, 0.22f, 0), p_b + Vector3(0, 0.22f, 0), 0.038f, 0.028f, dark_steel);
				}
				for (int p = -1; p <= 1; p++) {
					Color pc = (p == 0) ? hazard_yellow : ((p < 0) ? white_tank : pipe_blue);
					IndAddPipeRun(b, tile_center + Vector3(-0.47f, 0.41f, p * 0.17f), tile_center + Vector3(0.47f, 0.41f, p * 0.17f), 0.048f, pc, dark_steel, true, true);
					if (p != 0) IndAddValveWheel(b, tile_center + Vector3(0.0f, 0.46f, p * 0.17f), 0.026f, true, dark_steel, hazard_red);
				}
				IndAddPipeElbow(b, tile_center + Vector3(0.18f, 0.26f, -0.17f), Vector3(0, 1, 0), Vector3(0, 0, -1), 0.032f, white_tank, dark_steel);
				b.add_cylinder_h(tile_center + Vector3(-0.24f, 0.15f, 0.16f), tile_center + Vector3(0.24f, 0.15f, 0.16f), 0.105f, 10, steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.14f, 0.04f, 0.16f), Vector3(0.04f, 0.08f, 0.14f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( 0.14f, 0.04f, 0.16f), Vector3(0.04f, 0.08f, 0.14f), dark_concrete, 5.0f, 0.1f);
				IndAddBarrelCluster(b, tile_center + Vector3(-0.28f, 0, -0.26f), hazard_red, hazard_yellow, pipe_blue);
				IndAddYardPad(b, tile_center + Vector3(0.0f, 0, 0.0f), 0.84f, 0.74f, Color(0.28f, 0.28f, 0.30f), 5.0f, 0.1f, false, true, true, -0.34f);
				IndAddGasRack(b, tile_center + Vector3(0.32f, 0.016f, -0.24f), Color(0.18f, 0.44f, 0.66f), hazard_yellow, dark_steel);
			} else if (gfx == 21) {
				// Iconic Gleaming White LPG Horton Spherical Pressure Tank on 6 X-braced legs + spiral ladder + top platform + bund curb
				b.add_box(tile_center + Vector3(0, 0.035f, 0), Vector3(0.86f, 0.07f, 0.86f), dark_concrete, 5.0f, 0.1f);
				Vector3 sc = tile_center + Vector3(0, 0.43f, 0);
				Vector3 legs_b[6], legs_t[6];
				for (int leg = 0; leg < 6; leg++) {
					float a = (2.0f * kPi * leg) / 6.0f;
					legs_b[leg] = Vector3(tile_center.x + std::cos(a) * 0.30f, tile_center.y + 0.07f, tile_center.z + std::sin(a) * 0.30f);
					legs_t[leg] = Vector3(tile_center.x + std::cos(a) * 0.30f, tile_center.y + 0.43f, tile_center.z + std::sin(a) * 0.30f);
					b.add_box(Vector3(legs_b[leg].x, tile_center.y + 0.25f, legs_b[leg].z), Vector3(0.042f, 0.36f, 0.042f), steel, 5.0f, 0.8f);
				}
				for (int leg = 0; leg < 6; leg++) {
					int n = (leg + 1) % 6;
					IndAddCrossBraceQuad(b, legs_b[leg], legs_b[n], legs_t[leg], legs_t[n], 0.011f, dark_steel);
				}
				b.add_sphere_tank(sc, 0.305f, 0.295f, 0.305f, 14, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.41f, 0), 0.328f, 0.328f, 0.042f, 12, hazard_red, 5.0f, 0.8f);
				IndAddPipeRun(b, tile_center + Vector3(0, 0.07f, 0), tile_center + Vector3(0, 0.20f, 0), 0.045f, pipe_blue, dark_steel);
				IndAddRingCatwalk(b, sc + Vector3(0, 0.30f, 0), 0.04f, 0.12f, 6, dark_steel, hazard_yellow, true);
				IndAddCagedLadder(b, tile_center + Vector3(0.32f, 0.07f, 0), 0.38f, Vector3(1, 0, 0), steel, true);
				IndAddValveWheel(b, tile_center + Vector3(0.0f, 0.10f, 0.36f), 0.026f, true, dark_steel, hazard_yellow);
			} else if (gfx == 22) {
				// Tall Open Lattice Refinery Flare Stack (exact anchor) + glowing orange/gold flame + knockout drum + beacon
				b.add_box(tile_center + Vector3(-0.04f, 0.14f, -0.20f), Vector3(0.52f, 0.28f, 0.40f), Color(0.45f, 0.46f, 0.48f), 5.0f, 0.1f);
				b.add_cylinder_h(tile_center + Vector3(-0.28f, 0.12f, 0.20f), tile_center + Vector3(-0.02f, 0.12f, 0.20f), 0.085f, 8, steel, 5.0f, 0.8f);
				Vector3 fc = tile_center + Vector3(0.08f, 0, 0.12f);
				b.add_box(fc + Vector3(0, 0.04f, 0), Vector3(0.36f, 0.08f, 0.36f), dark_concrete, 5.0f, 0.1f);
				// True open 4-leg lattice derrick frame surrounding the central flare riser
				for (int tier = 0; tier < 3; tier++) {
					float y0 = 0.08f + tier * 0.41f;
					float y1 = y0 + 0.41f;
					float r0 = 0.15f - tier * 0.032f;
					float r1 = 0.15f - (tier + 1) * 0.032f;
					Vector3 bpts[4] = {
						fc + Vector3(-r0, y0, -r0), fc + Vector3( r0, y0, -r0),
						fc + Vector3( r0, y0,  r0), fc + Vector3(-r0, y0,  r0)
					};
					Vector3 tpts[4] = {
						fc + Vector3(-r1, y1, -r1), fc + Vector3( r1, y1, -r1),
						fc + Vector3( r1, y1,  r1), fc + Vector3(-r1, y1,  r1)
					};
					for (int i = 0; i < 4; i++) {
						int j = (i + 1) & 3;
						IndAddStrut(b, bpts[i], tpts[i], 0.020f, 0.020f, dark_steel);
						IndAddStrut(b, tpts[i], tpts[j], 0.014f, 0.014f, dark_steel);
						IndAddCrossBraceQuad(b, bpts[i], bpts[j], tpts[i], tpts[j], 0.009f, rust_steel);
					}
				}
				// Central gas flare pipe + red/white aviation bands + flame core
				b.add_prism_cone(fc + Vector3(0, 0.04f, 0), 0.052f, 0.032f, 1.38f, 8, steel, 5.0f, 0.8f);
				b.add_prism_cone(fc + Vector3(0, 1.18f, 0), 0.044f, 0.040f, 0.10f, 8, hazard_red, 5.0f, 0.8f);
				IndAddPipeRun(b, tile_center + Vector3(-0.02f, 0.12f, 0.20f), fc + Vector3(0, 0.12f, 0), 0.032f, steel, dark_steel);
				b.add_prism_cone(fc + Vector3(0, 1.41f, 0), 0.068f, 0.018f, 0.15f, 6, Color(1.0f, 0.56f, 0.12f), 6.0f, 0.9f);
				b.add_prism_cone(fc + Vector3(0, 1.49f, 0), 0.042f, 0.008f, 0.10f, 6, Color(1.0f, 0.88f, 0.30f), 6.0f, 0.9f);
				IndAddBeacon(b, fc + Vector3(0.054f, 1.32f, -0.054f), 0.032f);
			} else {
				// Refinery Control Room + Truck Tanker Loading Gantry + parked tanker service pickup
				b.add_box(tile_center + Vector3(-0.14f, 0.20f, -0.14f), Vector3(0.56f, 0.40f, 0.52f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.14f, 0.24f,  0.125f), Vector3(0.42f, 0.14f, 0.02f), sky_glass, 6.0f, 0.2f);
				b.add_box(tile_center + Vector3(-0.14f, 0.42f, -0.14f), Vector3(0.60f, 0.04f, 0.56f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.24f, 0.48f, -0.16f), Vector3(0.16f, 0.08f, 0.16f), steel, 5.0f, 0.8f);
				// Loading gantry canopy (matte yellow enamel so sunlit tops stay rich yellow) + hazard stripes + oil-drip pad
				IndAddYardPad(b, tile_center + Vector3(0.22f, 0, 0.18f), 0.44f, 0.48f, Color(0.26f, 0.27f, 0.29f), 5.0f, 0.1f, false, false);
				b.add_box(tile_center + Vector3(0.22f, 0.28f, 0.18f), Vector3(0.44f, 0.04f, 0.46f), ShadeCol(hazard_yellow, 0.90f), 5.0f, 0.1f);
				IndAddHazardStripe(b, tile_center + Vector3(0.22f, 0.305f, 0.405f), Vector3(0.44f, 0.03f, 0.02f), true, hazard_yellow, dark_steel, 6);
				for (int sz = -1; sz <= 1; sz += 2) {
					b.add_box(tile_center + Vector3(0.22f, 0.14f, 0.18f + sz * 0.18f), Vector3(0.05f, 0.28f, 0.05f), dark_steel, 5.0f, 0.8f);
				}
				IndAddPipeRun(b, tile_center + Vector3(0.22f, 0.26f, 0.08f), tile_center + Vector3(0.32f, 0.18f, 0.18f), 0.018f, steel, dark_steel);
				IndAddStairFlight(b, tile_center + Vector3(0.34f, 0.0f, -0.34f), tile_center + Vector3(0.16f, 0.42f, -0.10f), 0.09f, steel, hazard_yellow);
				IndAddWorkTruck(b, tile_center + Vector3(-0.18f, 0, 0.30f), 0.0f, white_tank, pipe_blue, false);
			}
			break;
		}

		case 5: { // Offshore Oil Rig (gfx 24..28): braced yellow jacket legs, steel grated deck + perimeter safety rails, helipad markings, towering lattice derrick, quarters, crane, separator/flare!
			float dy = tile_center.y + 0.34f;
			Vector3 deck_c(tile_center.x, dy, tile_center.z);
			// Yellow jacket legs into sea + cross-bracing between legs
			Vector3 jb[4] = {
				Vector3(tile_center.x - 0.36f, tile_center.y - 0.14f, tile_center.z - 0.36f),
				Vector3(tile_center.x + 0.36f, tile_center.y - 0.14f, tile_center.z - 0.36f),
				Vector3(tile_center.x + 0.36f, tile_center.y - 0.14f, tile_center.z + 0.36f),
				Vector3(tile_center.x - 0.36f, tile_center.y - 0.14f, tile_center.z + 0.36f),
			};
			Vector3 jt[4] = {
				Vector3(tile_center.x - 0.36f, dy - 0.02f, tile_center.z - 0.36f),
				Vector3(tile_center.x + 0.36f, dy - 0.02f, tile_center.z - 0.36f),
				Vector3(tile_center.x + 0.36f, dy - 0.02f, tile_center.z + 0.36f),
				Vector3(tile_center.x - 0.36f, dy - 0.02f, tile_center.z + 0.36f),
			};
			for (int i = 0; i < 4; i++) {
				int j = (i + 1) & 3;
				b.add_box(Vector3(jb[i].x, tile_center.y + 0.06f, jb[i].z), Vector3(0.085f, 0.58f, 0.085f), hazard_yellow, 5.0f, 0.8f);
				IndAddCrossBraceQuad(b, jb[i], jb[j], jt[i], jt[j], 0.022f, ShadeCol(hazard_yellow, 0.86f));
			}
			// Main steel deck + yellow perimeter curb & handrails
			b.add_box(deck_c, Vector3(0.98f, 0.09f, 0.98f), dark_steel, 5.0f, 0.8f);
			IndAddHazardStripe(b, deck_c + Vector3(0, 0.005f, 0.495f), Vector3(0.96f, 0.06f, 0.02f), true, hazard_yellow, dark_steel, 8);
			IndAddHazardStripe(b, deck_c + Vector3(0, 0.005f, -0.495f), Vector3(0.96f, 0.06f, 0.02f), true, hazard_yellow, dark_steel, 8);

			if (gfx == 24) {
				// Helipad Deck with yellow safety ring, crisp white H, & perimeter green/red beacons
				b.add_prism_cone(deck_c + Vector3(0, 0.045f, 0), 0.46f, 0.46f, 0.03f, 12, Color(0.18f, 0.22f, 0.24f), 5.0f, 0.8f);
				b.add_prism_cone(deck_c + Vector3(0, 0.072f, 0), 0.34f, 0.34f, 0.009f, 12, hazard_yellow, 5.0f, 0.8f);
				b.add_prism_cone(deck_c + Vector3(0, 0.078f, 0), 0.29f, 0.29f, 0.008f, 12, Color(0.18f, 0.22f, 0.24f), 5.0f, 0.8f);
				b.add_box(deck_c + Vector3(-0.10f, 0.088f, 0), Vector3(0.052f, 0.014f, 0.32f), white_tank, 5.0f, 0.1f);
				b.add_box(deck_c + Vector3( 0.10f, 0.088f, 0), Vector3(0.052f, 0.014f, 0.32f), white_tank, 5.0f, 0.1f);
				b.add_box(deck_c + Vector3(0, 0.088f, 0), Vector3(0.20f, 0.014f, 0.052f), white_tank, 5.0f, 0.1f);
				for (int bi = 0; bi < 8; bi++) {
					float a = (2.0f * kPi * bi) / 8.0f;
					Color lc = ((bi & 1) == 0) ? Color(0.22f, 0.96f, 0.42f) : Color(1.0f, 0.84f, 0.22f);
					b.add_box(deck_c + Vector3(std::cos(a) * 0.43f, 0.086f, std::sin(a) * 0.43f), Vector3(0.028f, 0.022f, 0.028f), lc, 6.0f, 0.9f);
				}
			} else if (gfx == 25) {
				// Towering Open Lattice Red/White Offshore Drilling Derrick (exact height!) + crown block + drill string + beacon
				for (int tier = 0; tier < 4; tier++) {
					float y0 = 0.04f + tier * 0.33f;
					float y1 = y0 + 0.33f;
					float r0 = 0.26f - tier * 0.05f;
					float r1 = 0.26f - (tier + 1) * 0.05f;
					Color tc = ((tier & 1) == 0) ? hazard_red : white_tank;
					Vector3 bpts[4] = {
						deck_c + Vector3(-r0, y0, -r0), deck_c + Vector3( r0, y0, -r0),
						deck_c + Vector3( r0, y0,  r0), deck_c + Vector3(-r0, y0,  r0)
					};
					Vector3 tpts[4] = {
						deck_c + Vector3(-r1, y1, -r1), deck_c + Vector3( r1, y1, -r1),
						deck_c + Vector3( r1, y1,  r1), deck_c + Vector3(-r1, y1,  r1)
					};
					for (int i = 0; i < 4; i++) {
						int j = (i + 1) & 3;
						IndAddStrut(b, bpts[i], tpts[i], 0.028f, 0.028f, tc);
						IndAddStrut(b, tpts[i], tpts[j], 0.018f, 0.018f, tc);
						IndAddCrossBraceQuad(b, bpts[i], bpts[j], tpts[i], tpts[j], 0.012f, tc);
					}
				}
				b.add_box(deck_c + Vector3(0, 1.38f, 0), Vector3(0.16f, 0.09f, 0.16f), hazard_red, 5.0f, 0.8f);
				IndAddBeacon(b, deck_c + Vector3(0, 1.44f, 0), 0.044f);
				// Drill riser pipe into ocean
				b.add_cylinder_h(tile_center + Vector3(0, -0.22f, 0), deck_c + Vector3(0, 0.90f, 0), 0.036f, 8, steel, 5.0f, 0.8f);
				IndAddRingCatwalk(b, deck_c + Vector3(0, 0.70f, 0), 0.13f, 0.20f, 8, dark_steel, hazard_yellow, true);
			} else if (gfx == 26) {
				// Marine Crew Quarters + wheelhouse glazing + orange lifeboat on davits + radar mast
				b.add_box(deck_c + Vector3(0, 0.24f, 0), Vector3(0.76f, 0.38f, 0.72f), white_tank, 0.0f, 0.45f);
				b.add_box(deck_c + Vector3(0, 0.45f, 0), Vector3(0.56f, 0.14f, 0.52f), Color(0.95f, 0.46f, 0.12f), 5.0f, 0.8f);
				b.add_box(deck_c + Vector3(0, 0.47f, 0.265f), Vector3(0.46f, 0.07f, 0.02f), sky_glass, 6.0f, 0.2f);
				// Orange free-fall lifeboat hung on steel davit arms
				b.add_cylinder_h(deck_c + Vector3(0.42f, 0.14f, 0.10f), deck_c + Vector3(0.42f, 0.14f, 0.36f), 0.062f, 8, Color(0.96f, 0.38f, 0.10f), 5.0f, 0.8f);
				IndAddStrut(b, deck_c + Vector3(0.36f, 0.26f, 0.12f), deck_c + Vector3(0.45f, 0.20f, 0.12f), 0.016f, 0.016f, hazard_yellow);
				IndAddStrut(b, deck_c + Vector3(0.36f, 0.26f, 0.34f), deck_c + Vector3(0.45f, 0.20f, 0.34f), 0.016f, 0.016f, hazard_yellow);
				// Comms mast + beacon
				IndAddStrut(b, deck_c + Vector3(-0.18f, 0.52f, -0.14f), deck_c + Vector3(-0.18f, 0.84f, -0.14f), 0.018f, 0.018f, white_tank);
				IndAddBeacon(b, deck_c + Vector3(-0.18f, 0.86f, -0.14f), 0.032f);
			} else if (gfx == 27) {
				// Offshore Lattice Pedestal Crane + winch cable + stacked drill pipes on rack
				b.add_box(deck_c + Vector3(-0.20f, 0.26f, -0.20f), Vector3(0.18f, 0.42f, 0.18f), hazard_yellow, 5.0f, 0.8f);
				b.add_box(deck_c + Vector3(-0.14f, 0.44f, -0.14f), Vector3(0.14f, 0.12f, 0.14f), sky_glass, 6.0f, 0.2f);
				IndAddStrut(b, deck_c + Vector3(-0.20f, 0.42f, -0.24f), deck_c + Vector3(0.36f, 0.88f, 0.30f), 0.042f, 0.038f, hazard_yellow);
				IndAddStrut(b, deck_c + Vector3(-0.20f, 0.42f, -0.16f), deck_c + Vector3(0.36f, 0.88f, 0.38f), 0.042f, 0.038f, hazard_yellow);
				IndAddStrut(b, deck_c + Vector3(0.36f, 0.88f, 0.34f), deck_c + Vector3(0.36f, 0.42f, 0.34f), 0.010f, 0.010f, dark_steel);
				for (int p = 0; p < 3; p++) {
					b.add_cylinder_h(deck_c + Vector3(-0.24f, 0.09f, 0.14f + p * 0.095f), deck_c + Vector3(0.30f, 0.09f, 0.14f + p * 0.095f), 0.040f, 8, rust_steel, 5.0f, 0.8f);
				}
			} else {
				// Separator tanks + manifold + cantilevered over-water flare boom (exact tip!)
				b.add_cylinder_h(deck_c + Vector3(-0.30f, 0.16f, -0.16f), deck_c + Vector3(0.24f, 0.16f, -0.16f), 0.11f, 10, white_tank, 5.0f, 0.8f);
				IndAddPipeRun(b, deck_c + Vector3(-0.18f, 0.16f, -0.05f), deck_c + Vector3(0.02f, 0.16f, 0.12f), 0.032f, hazard_yellow, dark_steel);
				IndAddStrut(b, deck_c + Vector3(-0.04f, 0.16f, 0.08f), deck_c + Vector3(0.58f, 0.62f, 0.56f), 0.042f, 0.042f, dark_steel);
				IndAddStrut(b, deck_c + Vector3(0.04f, 0.14f, 0.16f), deck_c + Vector3(0.58f, 0.62f, 0.56f), 0.032f, 0.032f, steel);
				b.add_prism_cone(deck_c + Vector3(0.58f, 0.62f, 0.56f), 0.06f, 0.018f, 0.13f, 6, Color(1.0f, 0.55f, 0.12f), 6.0f, 0.9f);
				b.add_prism_cone(deck_c + Vector3(0.58f, 0.68f, 0.56f), 0.036f, 0.008f, 0.08f, 6, Color(1.0f, 0.88f, 0.30f), 6.0f, 0.9f);
			}
			break;
		}

		case 6:    // Factory (Temperate)
		case 23: { // Tropic Factory (gfx 39..42, 121..124)
			int sub = (itype == 6) ? (gfx - 39) : (gfx - 121);
			if (sub <= 0) {
				// Brick manufacturing hall with sawtooth glass north-light skylights + pilasters + rooftop HVAC ducts
				b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.86f, 0.52f, 0.82f), brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.89f, 0.06f, 0.85f), dark_concrete, 7.0f, 0.0f);
				b.add_pitched_roof(tile_center + Vector3(-0.21f, 0.52f, 0), 0.42f, 0.82f, 0.18f, false, slate_roof, 2.0f, 0.8f, &brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3( 0.21f, 0.52f, 0), 0.42f, 0.82f, 0.18f, false, sky_glass, 6.0f, 0.2f, &brick, 0.0f, 0.15f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(-0.21f, 0.70f, 0), 0.78f, false, dark_steel, steel, 2);
				for (int s = -1; s <= 1; s++) {
					b.add_box(tile_center + Vector3(s * 0.28f, 0.26f, 0.415f), Vector3(0.045f, 0.52f, 0.025f), dark_brick, 5.0f, 0.1f);
				}
			} else if (sub == 1) {
				// Boiler plant + tall banded brick smokestack (exact anchor!) + steam pipe manifold
				b.add_box(tile_center + Vector3(-0.08f, 0.24f, 0.06f), Vector3(0.68f, 0.48f, 0.68f), dark_brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(-0.08f, 0.49f, 0.06f), Vector3(0.72f, 0.04f, 0.72f), slate_roof, 2.0f, 0.8f);
				IndAddPipeRun(b, tile_center + Vector3(0.08f, 0.42f, -0.06f), tile_center + Vector3(0.24f, 0.42f, -0.22f), 0.042f, steel, dark_steel);
				IndAddPipeRun(b, tile_center + Vector3(-0.34f, 0.54f, 0.24f), tile_center + Vector3(0.14f, 0.54f, 0.24f), 0.028f, white_tank, dark_steel, true, true);
				IndAddChimneyDetail(b, tile_center + Vector3(0.24f, 0.0f, -0.22f), 0.10f, 0.06f, 1.08f, brick, 0.0f, 0.15f, white_tank, hazard_red, true, true, Vector3(1, 0, -1));
			} else if (sub == 2) {
				// Shipping / receiving warehouse bays + canopies + palletized crates + forklift
				b.add_box(tile_center + Vector3(0, 0.22f, -0.10f), Vector3(0.84f, 0.44f, 0.64f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.44f, -0.10f), 0.88f, 0.68f, 0.15f, true, slate_roof, 2.0f, 0.52f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.59f, -0.10f), 0.84f, true, dark_steel, steel, 2);
				IndAddLoadingDock(b, tile_center + Vector3(-0.20f, 0, 0.22f), Vector3(0, 0, 1), 0.28f, 0.22f, dark_steel, steel, hazard_yellow, dark_steel);
				IndAddLoadingDock(b, tile_center + Vector3( 0.20f, 0, 0.22f), Vector3(0, 0, 1), 0.28f, 0.22f, dark_steel, steel, hazard_yellow, dark_steel);
				IndAddPalletCrates(b, tile_center + Vector3(-0.22f, 0.05f, 0.27f), 0.08f, lumber_blonde, Color(0.62f, 0.44f, 0.28f), dark_steel, 2);
				IndAddGasRack(b, tile_center + Vector3(0.38f, 0.0f, 0.34f), Color(0.18f, 0.44f, 0.66f), hazard_red, dark_steel);
				IndAddForklift(b, tile_center + Vector3(0.20f, 0.0f, 0.40f), 0.0f, hazard_yellow, dark_steel, &lumber_blonde);
			} else {
				// Factory administration + trestle water tank with cross-bracing & ladder
				b.add_box(tile_center + Vector3(-0.14f, 0.28f, 0), Vector3(0.54f, 0.56f, 0.66f), Color(0.76f, 0.68f, 0.56f), 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(-0.14f, 0.575f, 0), Vector3(0.58f, 0.035f, 0.70f), dark_concrete, 5.0f, 0.1f);
				Vector3 wt = tile_center + Vector3(0.26f, 0, 0.20f);
				Vector3 wb[4] = {
					wt + Vector3(-0.08f, 0, -0.08f), wt + Vector3(0.08f, 0, -0.08f),
					wt + Vector3(0.08f, 0,  0.08f), wt + Vector3(-0.08f, 0,  0.08f)
				};
				Vector3 wm[4] = {
					wt + Vector3(-0.06f, 0.40f, -0.06f), wt + Vector3(0.06f, 0.40f, -0.06f),
					wt + Vector3(0.06f, 0.40f,  0.06f), wt + Vector3(-0.06f, 0.40f,  0.06f)
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, wb[i], wm[i], 0.022f, 0.022f, dark_steel);
					IndAddCrossBraceQuad(b, wb[i], wb[j], wm[i], wm[j], 0.010f, dark_steel);
				}
				b.add_prism_cone(wt + Vector3(0, 0.39f, 0), 0.115f, 0.115f, 0.22f, 10, steel, 5.0f, 0.8f);
				b.add_prism_cone(wt + Vector3(0, 0.61f, 0), 0.125f, 0.01f, 0.08f, 10, dark_steel, 2.0f, 0.8f);
				IndAddBarrelCluster(b, tile_center + Vector3(0.28f, 0, -0.22f), hazard_red, pipe_blue, hazard_yellow);
				IndAddCableSpool(b, tile_center + Vector3(0.28f, 0, -0.02f), 0.042f, 0.050f, timber_wall, dark_steel);
			}
			break;
		}

		case 7: { // Printing Works (gfx 43..46): modern press halls, giant white newsprint reels + forklift, CMYK ink tanks w/ manifold, glass dispatch annex
			int sub = gfx - 43;
			Color press_cream(0.86f, 0.84f, 0.78f);
			Color press_blue(0.22f, 0.40f, 0.68f);
			if (sub <= 0) {
				b.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.84f, 0.56f, 0.78f), press_cream, 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(0, 0.58f, 0), Vector3(0.88f, 0.06f, 0.82f), press_blue, 2.0f, 0.8f);
				IndAddClerestoryMonitor(b, tile_center + Vector3(0, 0.61f, 0), 0.60f, 0.24f, 0.07f, press_blue, sky_glass, steel, true);
				IndAddPipeRun(b, tile_center + Vector3(0.32f, 0.54f, -0.24f), tile_center + Vector3(0.32f, 0.68f, -0.24f), 0.032f, steel, dark_steel);
			} else if (sub == 1) {
				// Stacked giant white cylindrical newsprint paper rolls + shipping shed + forklift
				b.add_box(tile_center + Vector3(0, 0.18f, -0.18f), Vector3(0.80f, 0.36f, 0.42f), press_cream, 0.0f, 0.45f);
				IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.03f), Vector3(0, 0, 1), 0.36f, 0.20f, press_blue, steel, hazard_yellow, dark_steel);
				for (int i = 0; i < 3; i++) {
					Vector3 p = tile_center + Vector3(-0.24f + i * 0.24f, 0.10f, 0.24f);
					b.add_cylinder_h(p + Vector3(0, 0, -0.11f), p + Vector3(0, 0, 0.11f), 0.095f, 10, white_tank, 5.0f, 0.1f, &lumber_blonde, 4.0f, 0.7f);
					b.add_cylinder_h(p + Vector3(0, 0, -0.118f), p + Vector3(0, 0, 0.118f), 0.032f, 6, dark_steel, 5.0f, 0.8f);
				}
				// Stacked top paper reel + yellow safety forklift lane
				IndAddYardPad(b, tile_center + Vector3(0, 0, 0.22f), 0.84f, 0.36f, Color(0.42f, 0.43f, 0.45f), 5.0f, 0.1f, false, true, true, 0.14f);
				Vector3 ptop = tile_center + Vector3(-0.12f, 0.26f, 0.24f);
				b.add_cylinder_h(ptop + Vector3(0, 0, -0.11f), ptop + Vector3(0, 0, 0.11f), 0.092f, 10, white_tank, 5.0f, 0.1f, &lumber_blonde, 4.0f, 0.7f);
			} else if (sub == 2) {
				// Cyan/Magenta/Yellow/Black ink storage tanks + bund curb + catwalk bridge + flanged valves
				static const Color kCmyk[4] = {
					Color(0.16f, 0.68f, 0.86f), Color(0.82f, 0.22f, 0.58f), Color(0.92f, 0.80f, 0.18f), Color(0.18f, 0.19f, 0.22f)
				};
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.84f, 0.08f, 0.84f), concrete, 5.0f, 0.1f);
				for (int i = 0; i < 4; i++) {
					float ox = (i % 2 == 0) ? -0.18f : 0.18f;
					float oz = (i < 2) ? -0.18f : 0.18f;
					Vector3 tp = tile_center + Vector3(ox, 0.08f, oz);
					b.add_prism_cone(tp, 0.12f, 0.12f, 0.44f, 10, kCmyk[i], 5.0f, 0.8f);
					b.add_prism_cone(tp + Vector3(0, 0.44f, 0), 0.128f, 0.04f, 0.045f, 10, steel, 5.0f, 0.8f);
					IndAddValveWheel(b, tp + Vector3(0, 0.06f, 0.135f), 0.022f, false, dark_steel, hazard_yellow);
				}
				IndAddPipeRun(b, tile_center + Vector3(-0.18f, 0.52f, -0.18f), tile_center + Vector3(0.18f, 0.52f, -0.18f), 0.024f, steel, dark_steel);
				IndAddPipeRun(b, tile_center + Vector3(-0.18f, 0.52f,  0.18f), tile_center + Vector3(0.18f, 0.52f,  0.18f), 0.024f, steel, dark_steel);
				IndAddCagedLadder(b, tile_center + Vector3(0.305f, 0.08f, 0.18f), 0.44f, Vector3(1, 0, 0), steel, false);
			} else {
				// Modern glass-and-concrete publishing office annex + canopy + dispatch van
				b.add_box(tile_center + Vector3(0, 0.26f, -0.08f), Vector3(0.72f, 0.52f, 0.68f), press_blue, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.28f, -0.08f), Vector3(0.74f, 0.18f, 0.70f), sky_glass, 1.0f, 0.2f);
				b.add_box(tile_center + Vector3(0, 0.54f, -0.08f), Vector3(0.78f, 0.05f, 0.74f), press_cream, 5.0f, 0.1f);
				IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.26f), Vector3(0, 0, 1), 0.36f, 0.20f, press_cream, press_blue, hazard_yellow, dark_steel);
				IndAddWorkTruck(b, tile_center + Vector3(0.16f, 0, 0.41f), 0.0f, press_cream, press_blue, false);
			}
			break;
		}

		case 8: { // Steel Mill (gfx 52..57): Blast furnace w/ molten hearth & skip hoist, Cowper stoves w/ bustles & chimney, glowing rolling hall, yellow gantry crane & coiled steel!
			if (gfx == 52) {
				// Blast Furnace Tower (matte cast-iron plinth & crown to prevent sky-glare) + soot skirt + molten runner + slag ladle!
				b.add_box(tile_center + Vector3(0, 0.12f, -0.02f), Vector3(0.84f, 0.24f, 0.72f), dark_steel, 5.0f, 0.1f);
				IndAddRustSkirt(b, tile_center + Vector3(0, 0.24f, 0), 0.32f, 0.09f, 12, Color(0.26f, 0.20f, 0.17f));
				b.add_prism_cone(tile_center + Vector3(0, 0.24f, 0), 0.32f, 0.22f, 0.72f, 12, rust_steel, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 0.96f, 0), 0.24f, 0.14f, 0.32f, 12, dark_steel, 5.0f, 0.1f);
				// Bustle hot-blast pipe ring + upper service catwalks
				IndAddRingCatwalk(b, tile_center + Vector3(0, 0.42f, 0), 0.29f, 0.37f, 10, dark_steel, hazard_red, false);
				IndAddRingCatwalk(b, tile_center + Vector3(0, 0.95f, 0), 0.23f, 0.29f, 10, dark_steel, hazard_yellow, true);
				// Twin downcomer pipes curving off crown
				IndAddPipeRun(b, tile_center + Vector3(-0.18f, 1.18f, 0), tile_center + Vector3(-0.34f, 0.44f, 0), 0.048f, dark_steel, rust_steel, true, true);
				IndAddPipeRun(b, tile_center + Vector3( 0.18f, 1.18f, 0), tile_center + Vector3( 0.34f, 0.44f, 0), 0.048f, dark_steel, rust_steel, true, true);
				// Glowing orange molten tap trough, runner channel & wheeled slag ladle pot clear of plinth
				b.add_box(tile_center + Vector3(0, 0.17f, 0.355f), Vector3(0.30f, 0.16f, 0.045f), Color(1.0f, 0.45f, 0.08f), 6.0f, 0.9f);
				b.add_box(tile_center + Vector3(0, 0.045f, 0.39f), Vector3(0.16f, 0.042f, 0.10f), Color(1.0f, 0.56f, 0.10f), 6.0f, 0.9f);
				IndAddSlagLadle(b, tile_center + Vector3(0.28f, 0.0f, 0.41f), dark_steel, Color(0.32f, 0.28f, 0.26f), Color(1.0f, 0.48f, 0.08f));
				// Inclined raw-ore skip hoist track climbing to crown
				IndAddStrut(b, tile_center + Vector3(-0.38f, 0.12f, -0.34f), tile_center + Vector3(-0.08f, 1.24f, -0.10f), 0.08f, 0.04f, steel);
				IndAddBeacon(b, tile_center + Vector3(0.12f, 1.30f, 0), 0.038f);
			} else if (gfx == 53) {
				// Trio of Hot-Blast Cowper Stoves + interconnecting top header + tall soot chimney (exact anchor!)
				for (int i = 0; i < 3; i++) {
					Vector3 p = tile_center + Vector3(-0.24f + i * 0.24f, 0, -0.06f);
					b.add_prism_cone(p, 0.112f, 0.112f, 0.08f, 10, dark_concrete, 5.0f, 0.1f);
					b.add_prism_cone(p + Vector3(0, 0.08f, 0), 0.105f, 0.105f, 0.68f, 10, rust_steel, 5.0f, 0.8f);
					b.add_sphere_tank(p + Vector3(0, 0.76f, 0), 0.105f, 0.10f, 0.105f, 10, dark_steel, 5.0f, 0.8f);
					IndAddCoolingBands(b, p + Vector3(0, 0.08f, 0), 0.105f, 0.105f, 0.68f, 2, dark_steel);
				}
				IndAddPipeRun(b, tile_center + Vector3(-0.26f, 0.62f, 0.06f), tile_center + Vector3(0.26f, 0.62f, 0.06f), 0.040f, steel, dark_steel, true, true);
				IndAddPipeRun(b, tile_center + Vector3(0.0f, 0.62f, 0.06f), tile_center + Vector3(0.24f, 0.20f, 0.28f), 0.038f, dark_steel, steel);
				IndAddCagedLadder(b, tile_center + Vector3(-0.24f, 0.08f, 0.06f), 0.66f, Vector3(0, 0, 1), steel, true);
				IndAddChimneyDetail(b, tile_center + Vector3(0.24f, 0.0f, 0.28f), 0.09f, 0.06f, 1.15f, dark_brick, 0.0f, 0.15f, hazard_red, white_tank, true, true, Vector3(1, 0, 1));
				IndAddGasRack(b, tile_center + Vector3(-0.32f, 0.0f, 0.22f), Color(0.18f, 0.44f, 0.66f), hazard_red, dark_steel);
				IndAddYardPad(b, tile_center + Vector3(0, 0, 0.41f), 0.80f, 0.10f, Color(0.36f, 0.36f, 0.38f), 5.0f, 0.1f, false, true, true, 0.0f);
			} else if (gfx == 54 || gfx == 55) {
				// Long Dark Iron Rolling Mill Hall + glowing furnace monitor + buttresses + dock
				b.add_box(tile_center + Vector3(0, 0.24f, -0.02f), Vector3(0.88f, 0.48f, 0.78f), dark_steel, 2.0f, 0.8f);
				for (int s = -1; s <= 1; s++) {
					b.add_box(tile_center + Vector3(s * 0.30f, 0.24f, 0.375f), Vector3(0.05f, 0.48f, 0.03f), rust_steel, 5.0f, 0.8f);
					b.add_box(tile_center + Vector3(s * 0.30f, 0.24f, -0.415f), Vector3(0.05f, 0.48f, 0.03f), rust_steel, 5.0f, 0.8f);
				}
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, -0.02f), 0.90f, 0.80f, 0.16f, true, Color(0.32f, 0.34f, 0.38f), 2.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.62f, -0.02f), Vector3(0.62f, 0.07f, 0.14f), Color(1.0f, 0.48f, 0.10f), 6.0f, 0.9f);
				b.add_box(tile_center + Vector3(0, 0.665f, -0.02f), Vector3(0.68f, 0.025f, 0.20f), dark_steel, 2.0f, 0.8f);
				if (gfx == 55) {
					IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.37f), Vector3(0, 0, 1), 0.36f, 0.24f, dark_steel, rust_steel, hazard_yellow, dark_steel);
				}
			} else {
				// Yellow Overhead Gantry Bridge Crane (matte painted enamel to avoid sunlit glare) + walkway + steel coils!
				b.add_box(tile_center + Vector3(0, 0.02f, 0), Vector3(0.90f, 0.04f, 0.90f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.042f, 0.37f), Vector3(0.76f, 0.004f, 0.042f), Color(0.84f, 0.66f, 0.16f), 5.0f, 0.1f);
				// Crane rail tracks
				b.add_box(tile_center + Vector3(-0.38f, 0.045f, 0), Vector3(0.05f, 0.02f, 0.82f), dark_steel, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( 0.38f, 0.045f, 0), Vector3(0.05f, 0.02f, 0.82f), dark_steel, 5.0f, 0.1f);
				for (int sx = -1; sx <= 1; sx += 2) {
					Vector3 lf = tile_center + Vector3(sx * 0.38f, 0.04f,  0.34f);
					Vector3 lb = tile_center + Vector3(sx * 0.38f, 0.04f, -0.34f);
					b.add_box(lf + Vector3(0, 0.26f, 0), Vector3(0.055f, 0.52f, 0.055f), ShadeCol(hazard_yellow, 0.92f), 5.0f, 0.1f);
					b.add_box(lb + Vector3(0, 0.26f, 0), Vector3(0.055f, 0.52f, 0.055f), ShadeCol(hazard_yellow, 0.92f), 5.0f, 0.1f);
					IndAddStrut(b, lf + Vector3(0, 0.48f, 0), lb + Vector3(0, 0.48f, 0), 0.05f, 0.05f, ShadeCol(hazard_yellow, 0.92f), 5.0f, 0.1f);
					IndAddCrossBraceQuad(b, lf, lb, lf + Vector3(0, 0.48f, 0), lb + Vector3(0, 0.48f, 0), 0.012f, dark_steel);
				}
				// Twin box girder bridge + operator cab + hoist trolley & magnet hook
				b.add_box(tile_center + Vector3(0, 0.55f, -0.05f), Vector3(0.82f, 0.075f, 0.05f), ShadeCol(hazard_yellow, 0.92f), 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.55f,  0.05f), Vector3(0.82f, 0.075f, 0.05f), ShadeCol(hazard_yellow, 0.92f), 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0.04f, 0.59f, 0), Vector3(0.14f, 0.06f, 0.16f), dark_steel, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0.24f, 0.48f, 0.09f), Vector3(0.10f, 0.09f, 0.08f), sky_glass, 6.0f, 0.2f);
				IndAddStrut(b, tile_center + Vector3(0.04f, 0.56f, 0), tile_center + Vector3(0.04f, 0.28f, 0), 0.012f, 0.012f, dark_steel);
				b.add_box(tile_center + Vector3(0.04f, 0.27f, 0), Vector3(0.07f, 0.025f, 0.07f), hazard_red, 5.0f, 0.8f);
				// Coiled sheet steel sitting on timber chocks
				for (int c = 0; c < 3; c++) {
					Vector3 cp = tile_center + Vector3(-0.22f + c * 0.22f, 0.115f, 0);
					b.add_box(Vector3(cp.x, tile_center.y + 0.05f, cp.z), Vector3(0.12f, 0.022f, 0.44f), timber_wall, 4.0f, 0.8f);
					b.add_cylinder_h(cp + Vector3(0, 0, -0.20f), cp + Vector3(0, 0, 0.20f), 0.088f, 10, steel, 5.0f, 0.8f);
					b.add_cylinder_h(cp + Vector3(0, 0, -0.21f), cp + Vector3(0, 0, 0.21f), 0.032f, 6, dark_steel, 5.0f, 0.8f);
				}
			}
			break;
		}

		case 9:    // Farm
		case 24: { // Tropic Farm (gfx 33..38): red barn w/ cupola & X-doors, silos w/ chute, farmhouse, fenced cattle paddock + trough, hay shed & bales, windmill + tractor + beds!
			if (gfx == 33) {
				// Iconic Big Red Timber Barn with white cross-braced sliding doors, cupola vent & hay loft
				Color barn_red(0.70f, 0.22f, 0.16f);
				Color trim_w(0.92f, 0.90f, 0.86f);
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.72f, 0.48f, 0.78f), barn_red, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.025f, 0), Vector3(0.76f, 0.05f, 0.82f), Color(0.56f, 0.54f, 0.52f), 7.0f, 0.0f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0), 0.80f, 0.84f, 0.26f, false, slate_roof, 2.0f, 0.52f, &barn_red, 4.0f, 0.8f);
				// Classic white X-brace sliding barn doors + upper hayloft door + cupola
				b.add_box(tile_center + Vector3(0, 0.165f, 0.395f), Vector3(0.28f, 0.28f, 0.02f), trim_w, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.165f, 0.408f), Vector3(0.24f, 0.24f, 0.014f), ShadeCol(barn_red, 0.90f), 4.0f, 0.8f);
				IndAddStrut(b, tile_center + Vector3(-0.11f, 0.05f, 0.415f), tile_center + Vector3(0.11f, 0.28f, 0.415f), 0.018f, 0.012f, trim_w, 5.0f, 0.1f);
				IndAddStrut(b, tile_center + Vector3( 0.11f, 0.05f, 0.415f), tile_center + Vector3(-0.11f, 0.28f, 0.415f), 0.018f, 0.012f, trim_w, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.40f, 0.398f), Vector3(0.16f, 0.14f, 0.02f), trim_w, 5.0f, 0.1f);
				// Roof cupola + golden weathercock vane + split-rail corner fence + milk churns + hedgerow
				b.add_box(tile_center + Vector3(0, 0.77f, 0), Vector3(0.16f, 0.12f, 0.16f), barn_red, 4.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.83f, 0), 0.20f, 0.20f, 0.08f, false, slate_roof, 2.0f, 0.52f);
				b.add_box(tile_center + Vector3(0, 0.945f, 0), Vector3(0.014f, 0.07f, 0.014f), dark_steel, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.975f, 0), Vector3(0.088f, 0.016f, 0.014f), hazard_yellow, 5.0f, 0.1f);
				// Dirt yard apron + silver milk churns beside sliding barn doors
				IndAddYardPad(b, tile_center + Vector3(0, 0, 0.42f), 0.52f, 0.12f, Color(0.56f, 0.46f, 0.34f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(-0.24f, 0.016f, 0.435f), 0.020f, 0.016f, 0.056f, 6, steel, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(-0.19f, 0.016f, 0.44f), 0.020f, 0.016f, 0.056f, 6, steel, 5.0f, 0.1f);
				IndAddSplitRailFence(b, tile_center + Vector3(-0.44f, 0, -0.44f), tile_center + Vector3(0.44f, 0, -0.44f), 3, timber_wall);
				IndAddHedgeCorner(b, tile_center + Vector3(0.40f, 0, 0.38f), -1.0f, -1.0f, Color(0.18f, 0.44f, 0.16f));
			} else if (gfx == 34) {
				// Twin White Grain Silos w/ hoop ribs, red domes, overhead auger, exterior chute & caged ladder
				for (int s = 0; s < 2; s++) {
					Vector3 sp = tile_center + Vector3(s == 0 ? -0.18f : 0.20f, 0, s == 0 ? -0.12f : 0.14f);
					float sh = (s == 0) ? 0.70f : 0.58f;
					b.add_prism_cone(sp, 0.15f, 0.15f, sh, 12, white_tank, 5.0f, 0.1f);
					IndAddCoolingBands(b, sp, 0.15f, 0.15f, sh, 3, steel);
					b.add_prism_cone(sp + Vector3(0, sh, 0), 0.16f, 0.012f, 0.14f, 12, Color(0.74f, 0.24f, 0.18f), 2.0f, 0.8f);
					IndAddCagedLadder(b, sp + Vector3(0, 0.02f, 0.16f), sh * 0.94f, Vector3(0, 0, 1), steel, false);
					IndAddRustSkirt(b, sp, 0.15f, 0.06f, 12, Color(0.40f, 0.36f, 0.32f));
				}
				IndAddPipeRun(b, tile_center + Vector3(-0.18f, 0.78f, -0.12f), tile_center + Vector3(0.20f, 0.66f, 0.14f), 0.028f, steel, dark_steel);
				// Inclined unloading grain auger spout + rear split-rail fence
				IndAddPipeRun(b, tile_center + Vector3(-0.34f, 0.08f, 0.20f), tile_center + Vector3(-0.18f, 0.48f, -0.02f), 0.026f, steel, dark_steel);
				IndAddSplitRailFence(b, tile_center + Vector3(-0.44f, 0, -0.42f), tile_center + Vector3(0.44f, 0, -0.42f), 3, timber_wall);
			} else if (gfx == 35) {
				// Farmhouse with terracotta roof, porch overhang, stone chimney & picket fence
				Color stucco(0.86f, 0.80f, 0.68f);
				b.add_box(tile_center + Vector3(0, 0.20f, -0.02f), Vector3(0.56f, 0.40f, 0.52f), stucco, 0.0f, 0.45f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.40f, -0.02f), 0.64f, 0.60f, 0.20f, true, Color(0.62f, 0.28f, 0.20f), 2.0f, 0.15f, &stucco, 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(0.16f, 0.54f, -0.14f), Vector3(0.085f, 0.20f, 0.085f), brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(0.16f, 0.65f, -0.14f), Vector3(0.105f, 0.025f, 0.105f), dark_concrete, 7.0f, 0.0f);
				// Front porch roof + timber posts
				b.add_box(tile_center + Vector3(0, 0.16f, 0.29f), Vector3(0.44f, 0.028f, 0.14f), Color(0.58f, 0.28f, 0.20f), 2.0f, 0.15f);
				b.add_box(tile_center + Vector3(-0.18f, 0.08f, 0.34f), Vector3(0.026f, 0.16f, 0.026f), white_tank, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( 0.18f, 0.08f, 0.34f), Vector3(0.026f, 0.16f, 0.026f), white_tank, 5.0f, 0.1f);
				IndAddBollards(b, tile_center + Vector3(-0.36f, 0, 0.40f), tile_center + Vector3(0.36f, 0, 0.40f), 5, 0.07f, white_tank, stucco);
				IndAddHedgeCorner(b, tile_center + Vector3(-0.38f, 0, -0.36f), 1.0f, 1.0f, Color(0.18f, 0.46f, 0.16f));
				IndAddHedgeCorner(b, tile_center + Vector3( 0.38f, 0, -0.36f), -1.0f, 1.0f, Color(0.18f, 0.46f, 0.16f));
			} else if (gfx == 36) {
				// Wooden post-and-rail fenced livestock paddock + water trough + cows (no windows on cows!)
				for (int px = -1; px <= 1; px++) {
					for (int pz = -1; pz <= 1; pz++) {
						if (px == 0 && pz == 0) continue;
						b.add_box(tile_center + Vector3(px * 0.40f, 0.075f, pz * 0.40f), Vector3(0.032f, 0.15f, 0.032f), timber_wall, 4.0f, 0.8f);
					}
				}
				for (int ry = 0; ry < 2; ry++) {
					float h = 0.06f + ry * 0.06f;
					IndAddStrut(b, tile_center + Vector3(-0.40f, h, -0.40f), tile_center + Vector3( 0.40f, h, -0.40f), 0.018f, 0.020f, timber_wall, 4.0f, 0.8f);
					IndAddStrut(b, tile_center + Vector3(-0.40f, h,  0.40f), tile_center + Vector3( 0.40f, h,  0.40f), 0.018f, 0.020f, timber_wall, 4.0f, 0.8f);
					IndAddStrut(b, tile_center + Vector3(-0.40f, h, -0.40f), tile_center + Vector3(-0.40f, h,  0.40f), 0.018f, 0.020f, timber_wall, 4.0f, 0.8f);
					IndAddStrut(b, tile_center + Vector3( 0.40f, h, -0.40f), tile_center + Vector3( 0.40f, h,  0.40f), 0.018f, 0.020f, timber_wall, 4.0f, 0.8f);
				}
				// Galvanized water trough w/ sky blue water
				b.add_box(tile_center + Vector3(-0.24f, 0.038f, 0.24f), Vector3(0.20f, 0.065f, 0.095f), steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.24f, 0.072f, 0.24f), Vector3(0.17f, 0.010f, 0.070f), Color(0.16f, 0.62f, 0.82f), 6.0f, 0.2f);
				// Grazing cows (body + head + dark spot)
				for (int c = 0; c < 3; c++) {
					Vector3 cp = tile_center + Vector3(-0.18f + c * 0.20f, 0.055f, (c % 2 == 0) ? -0.14f : 0.08f);
					Color cc = (c == 1) ? Color(0.45f, 0.28f, 0.16f) : Color(0.90f, 0.88f, 0.84f);
					b.add_box(cp, Vector3(0.12f, 0.072f, 0.065f), cc, 5.0f, 0.1f);
					b.add_box(cp + Vector3(0.068f, 0.015f, 0), Vector3(0.042f, 0.040f, 0.040f), (c == 0) ? Color(0.18f, 0.16f, 0.15f) : cc, 5.0f, 0.1f);
				}
			} else if (gfx == 37) {
				// Open Timber Hay Shed + Packed Dirt Yard Pad + Extra Hay Bales + Tractor + Rustic Fence & Hedge!
				Color hay(0.84f, 0.68f, 0.24f);
				IndAddYardPad(b, tile_center + Vector3(0.0f, 0, 0.04f), 0.84f, 0.80f, Color(0.56f, 0.46f, 0.34f), 7.0f, 0.0f);
				for (int px = -1; px <= 1; px += 2) {
					for (int pz = -1; pz <= 1; pz += 2) {
						b.add_box(tile_center + Vector3(-0.10f + px * 0.26f, 0.16f, -0.16f + pz * 0.18f), Vector3(0.036f, 0.32f, 0.036f), timber_wall, 4.0f, 0.8f);
					}
				}
				b.add_pitched_roof(tile_center + Vector3(-0.10f, 0.32f, -0.16f), 0.62f, 0.44f, 0.12f, true, rust_steel, 2.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(-0.24f, 0.095f, -0.16f), tile_center + Vector3(-0.06f, 0.095f, -0.16f), 0.082f, 8, hay, 4.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(-0.02f, 0.095f, -0.16f), tile_center + Vector3( 0.14f, 0.095f, -0.16f), 0.082f, 8, ShadeCol(hay, 0.92f), 4.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(-0.14f, 0.22f, -0.16f), tile_center + Vector3( 0.04f, 0.22f, -0.16f), 0.082f, 8, ShadeCol(hay, 1.06f), 4.0f, 0.8f);
				IndAddTractor(b, tile_center + Vector3(0.18f, 0.016f, 0.24f), 2.8f, Color(0.18f, 0.56f, 0.22f), dark_steel, hazard_yellow);
				b.add_cylinder_h(tile_center + Vector3(-0.24f, 0.09f, 0.24f), tile_center + Vector3(-0.08f, 0.09f, 0.24f), 0.075f, 8, hay, 4.0f, 0.8f);
				// Stacked square hay bales beside shed
				b.add_box(tile_center + Vector3(0.28f, 0.056f, -0.18f), Vector3(0.14f, 0.08f, 0.09f), ShadeCol(hay, 0.96f), 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0.28f, 0.132f, -0.18f), Vector3(0.13f, 0.072f, 0.085f), ShadeCol(hay, 1.08f), 4.0f, 0.8f);
				IndAddSplitRailFence(b, tile_center + Vector3(-0.44f, 0, -0.44f), tile_center + Vector3(0.44f, 0, -0.44f), 3, timber_wall);
				IndAddHedgeCorner(b, tile_center + Vector3(-0.40f, 0, 0.38f), 1.0f, -1.0f, Color(0.18f, 0.44f, 0.16f));
			} else {
				// True X-braced Farm Windmill + 8-vane multi-blade rotor + tail vane + greenhouse/crop rows!
				Vector3 wm = tile_center + Vector3(-0.20f, 0, -0.20f);
				Vector3 wb[4] = {
					wm + Vector3(-0.12f, 0, -0.12f), wm + Vector3(0.12f, 0, -0.12f),
					wm + Vector3(0.12f, 0,  0.12f), wm + Vector3(-0.12f, 0,  0.12f)
				};
				Vector3 wt[4] = {
					wm + Vector3(-0.032f, 0.68f, -0.032f), wm + Vector3(0.032f, 0.68f, -0.032f),
					wm + Vector3(0.032f, 0.68f,  0.032f), wm + Vector3(-0.032f, 0.68f,  0.032f)
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, wb[i], wt[i], 0.020f, 0.020f, steel);
					IndAddCrossBraceQuad(b, wb[i], wb[j], wt[i], wt[j], 0.008f, ShadeCol(steel, 0.88f));
				}
				// Rotor wheel + tail vane
				Vector3 hub = wm + Vector3(0, 0.69f, -0.05f);
				b.add_box(wm + Vector3(0, 0.69f, 0.08f), Vector3(0.015f, 0.09f, 0.14f), hazard_red, 5.0f, 0.8f);
				for (int blade = 0; blade < 8; blade++) {
					float a = static_cast<float>(blade) * (kPi * 0.25f);
					Vector3 tip = hub + Vector3(std::cos(a) * 0.21f, std::sin(a) * 0.21f, 0);
					IndAddStrut(b, hub, tip, 0.024f, 0.010f, white_tank);
				}
				b.add_cylinder_h(hub - Vector3(0, 0, 0.02f), hub + Vector3(0, 0, 0.08f), 0.024f, 6, dark_steel, 5.0f, 0.8f);
				// Raised vegetable crop beds + framed pitched-roof glass greenhouse
				b.add_box(tile_center + Vector3(0.18f, 0.04f,  0.18f), Vector3(0.38f, 0.06f, 0.14f), Color(0.22f, 0.48f, 0.16f), 3.0f);
				b.add_box(tile_center + Vector3(0.18f, 0.04f, -0.02f), Vector3(0.38f, 0.06f, 0.14f), Color(0.26f, 0.54f, 0.18f), 3.0f);
				Vector3 gh = tile_center + Vector3(0.18f, 0.0f, -0.22f);
				Color gh_glass(0.58f, 0.74f, 0.70f);
				Color gh_frame(0.88f, 0.88f, 0.86f);
				b.add_box(gh + Vector3(0, 0.022f, 0), Vector3(0.34f, 0.044f, 0.18f), Color(0.66f, 0.65f, 0.62f), 5.0f, 0.1f);
				b.add_box(gh + Vector3(0, 0.072f, 0), Vector3(0.32f, 0.062f, 0.16f), gh_glass, 6.0f, 0.2f);
				b.add_pitched_roof(gh + Vector3(0, 0.103f, 0), 0.34f, 0.18f, 0.072f, true, gh_glass, 6.0f, 0.2f, &gh_glass, 6.0f, 0.2f);
				// Crisp white ridge beam, eaves, corner posts & intermediate glazing ribs
				b.add_box(gh + Vector3(0, 0.178f, 0), Vector3(0.352f, 0.012f, 0.014f), gh_frame, 5.0f, 0.1f);
				for (int sz = -1; sz <= 1; sz += 2) {
					b.add_box(gh + Vector3(0, 0.104f, sz * 0.086f), Vector3(0.346f, 0.010f, 0.012f), gh_frame, 5.0f, 0.1f);
				}
				for (int ri = 0; ri < 4; ri++) {
					float rx = -0.16f + static_cast<float>(ri) * (0.32f / 3.0f);
					IndAddStrut(b, gh + Vector3(rx, 0.104f, -0.088f), gh + Vector3(rx, 0.176f, 0.0f), 0.010f, 0.010f, gh_frame, 5.0f, 0.1f);
					IndAddStrut(b, gh + Vector3(rx, 0.104f,  0.088f), gh + Vector3(rx, 0.176f, 0.0f), 0.010f, 0.010f, gh_frame, 5.0f, 0.1f);
					b.add_box(gh + Vector3(rx, 0.072f, -0.083f), Vector3(0.010f, 0.064f, 0.010f), gh_frame, 5.0f, 0.1f);
					b.add_box(gh + Vector3(rx, 0.072f,  0.083f), Vector3(0.010f, 0.064f, 0.010f), gh_frame, 5.0f, 0.1f);
				}
				// Framed doorway on east gable end + raised roof vent hatch + split-rail fence + hedge corner
				b.add_box(gh + Vector3(0.163f, 0.064f, 0), Vector3(0.012f, 0.084f, 0.056f), timber_wall, 4.0f, 0.8f);
				b.add_box(gh + Vector3(-0.04f, 0.172f, 0.026f), Vector3(0.075f, 0.016f, 0.044f), gh_frame, 5.0f, 0.1f);
				IndAddSplitRailFence(b, tile_center + Vector3(-0.44f, 0, -0.44f), tile_center + Vector3(0.44f, 0, -0.44f), 3, timber_wall);
				IndAddHedgeCorner(b, tile_center + Vector3(-0.38f, 0, 0.36f), 1.0f, -1.0f, Color(0.18f, 0.46f, 0.16f));
			}
			break;
		}

		case 10: { // Copper Ore Mine (gfx 47..51): cross-braced ochre headframe w/ sheave, smelter + banded stack, turquoise-verdigris & copper ore mounds
			if (gfx == 47 || gfx == 48) {
				Vector3 top_c = tile_center + Vector3(0, 0.98f, 0);
				b.add_box(tile_center + Vector3(0, 0.06f, 0), Vector3(0.72f, 0.12f, 0.72f), dark_concrete, 7.0f, 0.0f);
				Vector3 bl[4] = {
					tile_center + Vector3(-0.28f, 0.10f, -0.28f), tile_center + Vector3( 0.28f, 0.10f, -0.28f),
					tile_center + Vector3( 0.28f, 0.10f,  0.28f), tile_center + Vector3(-0.28f, 0.10f,  0.28f),
				};
				Vector3 ml[4] = {
					tile_center + Vector3(-0.18f, 0.54f, -0.18f), tile_center + Vector3( 0.18f, 0.54f, -0.18f),
					tile_center + Vector3( 0.18f, 0.54f,  0.18f), tile_center + Vector3(-0.18f, 0.54f,  0.18f),
				};
				Vector3 tl[4] = {
					top_c + Vector3(-0.11f, 0, -0.11f), top_c + Vector3( 0.11f, 0, -0.11f),
					top_c + Vector3( 0.11f, 0,  0.11f), top_c + Vector3(-0.11f, 0,  0.11f),
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, bl[i], tl[i], 0.045f, 0.045f, rust_steel);
					IndAddCrossBraceQuad(b, bl[i], bl[j], ml[i], ml[j], 0.013f, dark_steel);
					IndAddCrossBraceQuad(b, ml[i], ml[j], tl[i], tl[j], 0.011f, dark_steel);
				}
				b.add_box(top_c + Vector3(0, 0.06f, 0), Vector3(0.28f, 0.16f, 0.28f), brick, 2.0f, 0.8f);
				IndAddSheaveWheel(b, top_c + Vector3(0.0f, 0.14f, 0.08f), 0.125f, 0.055f, true, dark_steel, hazard_yellow);
				IndAddBeacon(b, top_c + Vector3(0.12f, 0.16f, -0.12f), 0.036f);
			} else if (gfx == 49) {
				// Copper Smelter Stack (exact anchor!) & Furnace House + slag chute + conveyor
				b.add_box(tile_center + Vector3(-0.08f, 0.22f, 0), Vector3(0.66f, 0.44f, 0.68f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(-0.08f, 0.44f, 0), 0.70f, 0.72f, 0.14f, false, rust_steel, 2.0f, 0.8f);
				IndAddClerestoryMonitor(b, tile_center + Vector3(-0.08f, 0.54f, 0), 0.18f, 0.44f, 0.07f, dark_steel, Color(0.95f, 0.52f, 0.18f), rust_steel, false);
				IndAddPipeRun(b, tile_center + Vector3(0.10f, 0.22f, -0.22f), tile_center + Vector3(0.24f, 0.22f, -0.22f), 0.044f, dark_steel, steel);
				IndAddChimneyDetail(b, tile_center + Vector3(0.24f, 0.0f, -0.22f), 0.09f, 0.055f, 0.96f, brick, 0.0f, 0.15f, white_tank, hazard_red, true, true, Vector3(1, 0, -1));
			} else {
				// Oxidized turquoise-verdigris & reddish-copper ore heaps + crusher hopper + dump truck
				b.add_prism_cone(tile_center + Vector3(-0.18f, 0, -0.12f), 0.26f, 0.04f, 0.32f, 8, Color(0.30f, 0.60f, 0.48f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.14f), 0.26f, 0.04f, 0.28f, 8, Color(0.68f, 0.36f, 0.20f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(-0.34f, 0.08f, 0.24f), Vector3(0.18f, 0.16f, 0.18f), rust_steel, 2.0f, 0.8f);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.28f, 0.16f, 0.20f), tile_center + Vector3(-0.16f, 0.35f, -0.12f), 0.09f, 0.036f, dark_steel, Color(0.32f, 0.56f, 0.44f), tile_center.y, false);
				IndAddWorkTruck(b, tile_center + Vector3(0.22f, 0, -0.26f), 0.45f, hazard_yellow, Color(0.58f, 0.32f, 0.18f), true);
				IndAddCableSpool(b, tile_center + Vector3(-0.32f, 0, -0.34f), 0.042f, 0.050f, timber_wall, dark_steel);
				IndAddRailSpur(b, tile_center + Vector3(0.06f, 0, -0.42f), tile_center + Vector3(0.42f, 0, -0.42f), 0.06f, timber_wall, steel);
			}
			break;
		}

		case 11: { // Oil Wells (gfx 29..32): Detailed nodding-donkey pumpjack w/ Samson A-frame, counterbalance crank, bridle, motor house, manifold pipes & service props!
			b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.80f, 0.06f, 0.60f), dark_concrete, 5.0f, 0.1f);
			IndAddHazardStripe(b, tile_center + Vector3(0, 0.065f, 0.285f), Vector3(0.76f, 0.022f, 0.020f), true, hazard_yellow, dark_steel, 6);
			// Black/yellow cross-braced A-frame Samson post
			IndAddStrut(b, tile_center + Vector3(-0.16f, 0.06f, -0.10f), tile_center + Vector3(-0.02f, 0.49f, 0), 0.042f, 0.042f, dark_steel);
			IndAddStrut(b, tile_center + Vector3( 0.16f, 0.06f, -0.10f), tile_center + Vector3(-0.02f, 0.49f, 0), 0.042f, 0.042f, dark_steel);
			IndAddStrut(b, tile_center + Vector3(-0.16f, 0.06f,  0.10f), tile_center + Vector3(-0.02f, 0.49f, 0), 0.032f, 0.032f, dark_steel);
			IndAddStrut(b, tile_center + Vector3( 0.16f, 0.06f,  0.10f), tile_center + Vector3(-0.02f, 0.49f, 0), 0.032f, 0.032f, dark_steel);
			// Walking beam + saddle bearing
			bool nod = (rnd & 1) != 0;
			Vector3 b0 = tile_center + Vector3(-0.32f, nod ? 0.62f : 0.40f, 0);
			Vector3 b1 = tile_center + Vector3( 0.30f, nod ? 0.36f : 0.58f, 0);
			b.add_box(tile_center + Vector3(-0.02f, 0.50f, 0), Vector3(0.08f, 0.06f, 0.12f), hazard_red, 5.0f, 0.8f);
			IndAddStrut(b, b0, b1, 0.072f, 0.068f, hazard_yellow);
			// Curved-silhouette horsehead & vertical polished rod + wellhead Christmas tree valve
			b.add_box(b0 + Vector3(-0.03f, -0.06f, 0), Vector3(0.08f, 0.18f, 0.09f), hazard_red, 5.0f, 0.8f);
			b.add_box(Vector3(b0.x - 0.03f, tile_center.y + 0.25f, tile_center.z), Vector3(0.020f, 0.44f, 0.020f), steel, 5.0f, 0.8f);
			b.add_box(Vector3(b0.x - 0.03f, tile_center.y + 0.11f, tile_center.z), Vector3(0.075f, 0.10f, 0.075f), dark_steel, 5.0f, 0.8f);
			IndAddValveWheel(b, Vector3(b0.x - 0.03f, tile_center.y + 0.10f, tile_center.z + 0.04f), 0.022f, false, dark_steel, hazard_red);
			// Rear pitman arms + rotating counterweight crank & motor housing
			IndAddStrut(b, b1 - Vector3(0, 0.02f, 0.065f), tile_center + Vector3(0.24f, 0.18f, -0.08f), 0.022f, 0.022f, steel);
			IndAddStrut(b, b1 - Vector3(0, 0.02f, -0.065f), tile_center + Vector3(0.24f, 0.18f, 0.08f), 0.022f, 0.022f, steel);
			b.add_cylinder_h(tile_center + Vector3(0.24f, 0.18f, -0.10f), tile_center + Vector3(0.24f, 0.18f, 0.10f), 0.10f, 8, dark_steel, 5.0f, 0.8f);
			b.add_box(tile_center + Vector3(0.20f, 0.15f, 0), Vector3(0.16f, 0.18f, 0.14f), ShadeCol(dark_steel, 1.2f), 5.0f, 0.8f);
			// Olive green flow separator tank + manifold pipe connecting from wellhead
			b.add_cylinder_h(tile_center + Vector3(-0.24f, 0.13f, 0.24f), tile_center + Vector3(0.20f, 0.13f, 0.24f), 0.088f, 10, Color(0.26f, 0.42f, 0.28f), 5.0f, 0.8f);
			IndAddPipeRun(b, Vector3(b0.x - 0.03f, tile_center.y + 0.10f, tile_center.z + 0.05f), tile_center + Vector3(-0.20f, 0.10f, 0.24f), 0.020f, steel, dark_steel);
			if ((gfx & 1) == 0) {
				IndAddBarrelCluster(b, tile_center + Vector3(0.32f, 0, -0.26f), hazard_red, dark_steel, hazard_yellow);
			} else {
				IndAddWorkTruck(b, tile_center + Vector3(-0.08f, 0, -0.37f), 0.0f, white_tank, dark_steel, false);
			}
			break;
		}

		case 12:   // Temperate Bank
		case 16: { // Tropic/Arctic Bank (gfx 58..59, 89..90): Neoclassical Marble Columns + Steps + Copper Dome w/ Ribs + Security Bollards + Armored Vault Wing!
			Color marble(0.88f, 0.86f, 0.80f);
			Color stone_step(0.76f, 0.74f, 0.70f);
			Color copper_dome(0.28f, 0.56f, 0.48f);
			Color bronze(0.46f, 0.34f, 0.20f);
			b.add_box(tile_center + Vector3(0, 0.05f, 0), Vector3(0.86f, 0.10f, 0.86f), stone_step, 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.02f, 0.45f), Vector3(0.56f, 0.04f, 0.06f), stone_step, 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.30f, 0), Vector3(0.72f, 0.42f, 0.72f), marble, 7.0f, 0.0f);
			// Cornice entablature molding
			b.add_box(tile_center + Vector3(0, 0.50f, 0), Vector3(0.78f, 0.05f, 0.78f), ShadeCol(marble, 1.05f), 7.0f, 0.0f);
			// Security bollards across plaza frontage
			IndAddBollards(b, tile_center + Vector3(-0.36f, 0, 0.46f), tile_center + Vector3(0.36f, 0, 0.46f), 5, 0.075f, dark_steel, hazard_yellow);
			if (gfx == 58 || gfx == 89) {
				// Recessed bronze double entrance doors
				b.add_box(tile_center + Vector3(0, 0.21f, 0.364f), Vector3(0.18f, 0.22f, 0.02f), bronze, 5.0f, 0.8f);
				// Classical columns with square plinth bases & capitals
				for (int c = -2; c <= 2; c++) {
					Vector3 cp = tile_center + Vector3(c * 0.145f, 0.10f, 0.39f);
					b.add_box(cp + Vector3(0, 0.02f, 0), Vector3(0.068f, 0.04f, 0.068f), stone_step, 7.0f, 0.0f);
					b.add_prism_cone(cp + Vector3(0, 0.04f, 0), 0.030f, 0.025f, 0.32f, 8, marble, 7.0f, 0.0f);
					b.add_box(cp + Vector3(0, 0.37f, 0), Vector3(0.070f, 0.03f, 0.070f), stone_step, 7.0f, 0.0f);
				}
				b.add_pitched_roof(tile_center + Vector3(0, 0.525f, 0.05f), 0.78f, 0.76f, 0.16f, false, copper_dome, 2.0f, 0.52f, &marble, 7.0f, 0.0f);
				// Raised drum + ribbed verdigris copper dome + gold cupola finial
				b.add_prism_cone(tile_center + Vector3(0, 0.58f, -0.06f), 0.21f, 0.21f, 0.10f, 12, marble, 7.0f, 0.0f);
				b.add_sphere_tank(tile_center + Vector3(0, 0.68f, -0.06f), 0.22f, 0.20f, 0.22f, 12, copper_dome, 2.0f, 0.52f);
				b.add_prism_cone(tile_center + Vector3(0, 0.87f, -0.06f), 0.042f, 0.008f, 0.10f, 8, hazard_yellow, 5.0f, 0.8f);
			} else {
				// Vault wing: armored steel louvers, skylight clerestory, heavy security vent stacks
				b.add_pitched_roof(tile_center + Vector3(0, 0.525f, 0), 0.78f, 0.78f, 0.14f, true, slate_roof, 2.0f, 0.52f);
				IndAddClerestoryMonitor(b, tile_center + Vector3(0, 0.60f, 0), 0.44f, 0.20f, 0.06f, dark_steel, sky_glass, slate_roof, true);
				b.add_box(tile_center + Vector3(0, 0.24f, 0.364f), Vector3(0.24f, 0.26f, 0.024f), dark_steel, 5.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(0.06f, 0.24f, 0.37f), tile_center + Vector3(0.06f, 0.24f, 0.39f), 0.035f, 6, steel, 5.0f, 0.8f);
			}
			break;
		}

		case 13: { // Food Processing Plant (gfx 60..63): clean white/green halls, stainless silos w/ auger & ladder, boiler + cold storage dock, packaging hall w/ truck!
			Color clean_white(0.88f, 0.89f, 0.90f);
			Color food_green(0.18f, 0.54f, 0.34f);
			if (gfx == 61) {
				// Tall gleaming stainless grain/dairy silos with ribs, conical green caps, ladder & overhead auger bridge
				b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.86f, 0.06f, 0.82f), concrete, 5.0f, 0.1f);
				for (int i = 0; i < 3; i++) {
					Vector3 sp = tile_center + Vector3(-0.24f + i * 0.24f, 0.06f, (i % 2 == 0) ? -0.14f : 0.14f);
					float sh = 0.50f + static_cast<float>(i % 2) * 0.18f;
					b.add_prism_cone(sp, 0.125f, 0.125f, sh, 12, steel, 5.0f, 0.8f);
					IndAddCoolingBands(b, sp, 0.125f, 0.125f, sh, 3, dark_steel);
					b.add_prism_cone(sp + Vector3(0, sh, 0), 0.132f, 0.012f, 0.11f, 12, food_green, 2.0f, 0.8f);
					if (i == 1) IndAddCagedLadder(b, sp + Vector3(0, 0, 0.135f), sh, Vector3(0, 0, 1), dark_steel, true);
				}
				IndAddPipeRun(b, tile_center + Vector3(-0.24f, 0.62f, -0.14f), tile_center + Vector3(0.24f, 0.62f, -0.14f), 0.038f, steel, dark_steel, true, true);
				IndAddPipeRun(b, tile_center + Vector3(0.0f, 0.62f, -0.14f), tile_center + Vector3(0.0f, 0.72f, 0.14f), 0.032f, steel, dark_steel);
			} else if (gfx == 62) {
				// Clean boiler chimney (exact anchor!) & cold-storage loading dock + reefer condensers
				b.add_box(tile_center + Vector3(-0.10f, 0.20f, 0), Vector3(0.68f, 0.40f, 0.76f), clean_white, 5.0f, 0.1f);
				b.add_pitched_roof(tile_center + Vector3(-0.10f, 0.40f, 0), 0.72f, 0.80f, 0.14f, false, food_green, 2.0f, 0.8f);
				IndAddLoadingDock(b, tile_center + Vector3(-0.10f, 0, 0.38f), Vector3(0, 0, 1), 0.34f, 0.22f, food_green, steel, hazard_yellow, dark_steel);
				IndAddPipeRun(b, tile_center + Vector3(0.14f, 0.32f, -0.22f), tile_center + Vector3(0.28f, 0.32f, -0.24f), 0.038f, steel, dark_steel);
				IndAddChimneyDetail(b, tile_center + Vector3(0.28f, 0.0f, -0.24f), 0.075f, 0.05f, 0.92f, steel, 5.0f, 0.8f, food_green, white_tank, true, true, Vector3(1, 0, -1));
			} else if (gfx == 63) {
				// Packaging hall with pitched green corrugated roof, skylights, canopy & white delivery truck
				b.add_box(tile_center + Vector3(0, 0.24f, -0.04f), Vector3(0.84f, 0.48f, 0.72f), clean_white, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.34f,  0.325f), Vector3(0.76f, 0.08f, 0.02f), food_green, 5.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, -0.04f), 0.88f, 0.76f, 0.20f, true, food_green, 2.0f, 0.8f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.68f, -0.04f), 0.84f, true, steel, white_tank, 3);
				IndAddLoadingDock(b, tile_center + Vector3(-0.18f, 0, 0.32f), Vector3(0, 0, 1), 0.28f, 0.20f, food_green, steel, hazard_yellow, dark_steel);
				IndAddWorkTruck(b, tile_center + Vector3(0.22f, 0, 0.39f), 0.0f, clean_white, food_green, false);
			} else {
				if ((rnd & 1) == 0) {
					b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.84f, 0.52f, 0.80f), clean_white, 5.0f, 0.1f);
					b.add_box(tile_center + Vector3(0, 0.52f, 0), Vector3(0.88f, 0.06f, 0.84f), food_green, 2.0f, 0.8f);
					b.add_box(tile_center + Vector3(-0.12f, 0.59f, 0), Vector3(0.32f, 0.09f, 0.34f), steel, 5.0f, 0.8f);
					b.add_box(tile_center + Vector3(0.20f, 0.59f, 0.08f), Vector3(0.22f, 0.08f, 0.24f), steel, 5.0f, 0.8f);
					IndAddPipeRun(b, tile_center + Vector3(-0.36f, 0.58f, -0.22f), tile_center + Vector3(0.36f, 0.58f, -0.22f), 0.025f, steel, dark_steel);
				} else {
					b.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.86f, 0.36f, 0.82f), clean_white, 5.0f, 0.1f);
					b.add_pitched_roof(tile_center + Vector3(0, 0.36f, 0), 0.88f, 0.84f, 0.16f, (rnd & 2) != 0, food_green, 2.0f, 0.8f);
					IndAddClerestoryMonitor(b, tile_center + Vector3(0, 0.45f, 0), 0.48f, 0.18f, 0.07f, steel, sky_glass, food_green, (rnd & 2) != 0);
				}
			}
			break;
		}

		case 14: { // Paper Mill (gfx 64..71): digester silos + concrete chimney, pulp vats, woodchip mound & pulpwood logs, white paper reels & loading bay!
			if (gfx == 64 || gfx == 65) {
				// Digester vessel + concrete chimney (exact anchor!) + catwalks & elevated steam pipes
				b.add_box(tile_center + Vector3(-0.10f, 0.26f, 0.08f), Vector3(0.64f, 0.52f, 0.68f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.10f, 0.535f, 0.08f), Vector3(0.68f, 0.03f, 0.72f), dark_steel, 2.0f, 0.8f);
				IndAddChimneyDetail(b, tile_center + Vector3(0.26f, 0.0f, -0.22f), 0.10f, 0.06f, 1.18f, concrete, 5.0f, 0.1f, hazard_red, white_tank, true, true, Vector3(1, 0, -1));
				Vector3 dg = tile_center + Vector3(-0.24f, 0, -0.22f);
				b.add_prism_cone(dg, 0.145f, 0.145f, 0.72f, 12, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(dg + Vector3(0, 0.72f, 0), 0.145f, 0.05f, 0.08f, 12, steel, 5.0f, 0.8f);
				IndAddRingCatwalk(b, dg + Vector3(0, 0.62f, 0), 0.145f, 0.20f, 8, dark_steel, hazard_yellow, true);
				IndAddRustSkirt(b, dg, 0.145f, 0.06f, 12, Color(0.34f, 0.32f, 0.30f));
				IndAddPipeRun(b, dg + Vector3(0.14f, 0.58f, 0), tile_center + Vector3(0.26f, 0.58f, -0.22f), 0.034f, steel, dark_steel);
				IndAddGasRack(b, tile_center + Vector3(0.32f, 0.0f, 0.32f), Color(0.18f, 0.44f, 0.66f), hazard_yellow, dark_steel);
			} else if (gfx == 68 || gfx == 69) {
				// Pale woodchip conical heap + pulpwood log deck + woodchip conveyor
				b.add_prism_cone(tile_center + Vector3(-0.16f, 0, -0.14f), 0.30f, 0.03f, 0.36f, 9, lumber_blonde, 4.0f, 0.2f);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.42f, 0.10f, 0.24f), tile_center + Vector3(-0.16f, 0.38f, -0.14f), 0.09f, 0.04f, steel, lumber_blonde, tile_center.y, false);
				AddLogStack(b, tile_center + Vector3(0.18f, 0, 0.18f), 0.46f, 0.05f, true, bark_brown, lumber_blonde, 3);
			} else if (gfx == 70 || gfx == 71) {
				// Loading bay + stacked giant white paper reels + yellow forklift lane
				IndAddYardPad(b, tile_center + Vector3(0, 0, 0.24f), 0.84f, 0.36f, Color(0.42f, 0.43f, 0.45f), 5.0f, 0.1f, false, true, true, 0.15f);
				b.add_box(tile_center + Vector3(0, 0.20f, -0.18f), Vector3(0.82f, 0.40f, 0.42f), concrete, 5.0f, 0.1f);
				IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.03f), Vector3(0, 0, 1), 0.36f, 0.20f, Color(0.28f, 0.42f, 0.56f), steel, hazard_yellow, dark_steel);
				for (int i = 0; i < 3; i++) {
					Vector3 p = tile_center + Vector3(-0.24f + i * 0.24f, 0.10f, 0.25f);
					b.add_cylinder_h(p + Vector3(0, 0, -0.12f), p + Vector3(0, 0, 0.12f), 0.092f, 10, white_tank, 5.0f, 0.1f, &lumber_blonde, 4.0f, 0.7f);
					b.add_cylinder_h(p + Vector3(0, 0, -0.128f), p + Vector3(0, 0, 0.128f), 0.030f, 6, dark_steel, 5.0f, 0.8f);
				}
			} else {
				// Long paper-machine hall + circular open wood-pulp vats + overhead pipe bridge
				b.add_box(tile_center + Vector3(0, 0.24f, -0.06f), Vector3(0.86f, 0.48f, 0.62f), Color(0.76f, 0.78f, 0.80f), 0.0f, 0.45f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, -0.06f), 0.88f, 0.66f, 0.15f, true, Color(0.28f, 0.42f, 0.56f), 2.0f, 0.8f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.63f, -0.06f), 0.82f, true, dark_steel, steel, 3);
				// Twin outdoor open-top wood pulp stock vats
				for (int v = -1; v <= 1; v += 2) {
					Vector3 vp = tile_center + Vector3(v * 0.22f, 0, 0.32f);
					b.add_prism_cone(vp, 0.12f, 0.12f, 0.16f, 10, concrete, 5.0f, 0.1f);
					b.add_prism_cone(vp + Vector3(0, 0.155f, 0), 0.10f, 0.10f, 0.015f, 10, Color(0.82f, 0.74f, 0.58f), 5.0f, 0.1f);
				}
				IndAddPipeRun(b, tile_center + Vector3(-0.22f, 0.12f, 0.24f), tile_center + Vector3(0.22f, 0.12f, 0.24f), 0.025f, steel, dark_steel);
			}
			break;
		}

		case 15: { // Gold Mine (gfx 72..88): timber-steel X-braced headframe w/ sheave, stamp mill, elevated sluice flume, tunnel portal, tailings & gold ore!
			int sub = gfx - 72;
			if (gfx == 79 || gfx == 88) {
				Vector3 top_c = tile_center + Vector3(0, 1.02f, 0);
				b.add_box(tile_center + Vector3(0, 0.06f, 0), Vector3(0.70f, 0.12f, 0.70f), dark_concrete, 7.0f, 0.0f);
				Vector3 bl[4] = {
					tile_center + Vector3(-0.28f, 0.10f, -0.28f), tile_center + Vector3( 0.28f, 0.10f, -0.28f),
					tile_center + Vector3( 0.28f, 0.10f,  0.28f), tile_center + Vector3(-0.28f, 0.10f,  0.28f),
				};
				Vector3 ml[4] = {
					tile_center + Vector3(-0.18f, 0.56f, -0.18f), tile_center + Vector3( 0.18f, 0.56f, -0.18f),
					tile_center + Vector3( 0.18f, 0.56f,  0.18f), tile_center + Vector3(-0.18f, 0.56f,  0.18f),
				};
				Vector3 tl[4] = {
					top_c + Vector3(-0.11f, 0, -0.11f), top_c + Vector3( 0.11f, 0, -0.11f),
					top_c + Vector3( 0.11f, 0,  0.11f), top_c + Vector3(-0.11f, 0,  0.11f),
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, bl[i], tl[i], 0.048f, 0.048f, timber_wall, 4.0f, 0.8f);
					IndAddCrossBraceQuad(b, bl[i], bl[j], ml[i], ml[j], 0.015f, timber_wall);
					IndAddCrossBraceQuad(b, ml[i], ml[j], tl[i], tl[j], 0.013f, dark_steel);
				}
				b.add_box(top_c, Vector3(0.26f, 0.18f, 0.26f), hazard_yellow, 2.0f, 0.8f);
				IndAddSheaveWheel(b, top_c + Vector3(0, 0.12f, 0.08f), 0.135f, 0.055f, true, dark_steel, hazard_yellow);
				IndAddBeacon(b, top_c + Vector3(0.11f, 0.14f, -0.11f), 0.036f);
			} else if (sub % 5 == 0) {
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.70f, 0.48f, 0.66f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.54f, -0.12f), Vector3(0.42f, 0.22f, 0.36f), rust_steel, 2.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0.10f), 0.74f, 0.44f, 0.16f, true, slate_roof, 2.0f, 0.8f);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.42f, 0.10f, 0.22f), tile_center + Vector3(-0.18f, 0.52f, -0.10f), 0.10f, 0.04f, timber_wall, Color(0.56f, 0.48f, 0.32f), tile_center.y, false);
			} else if (sub % 5 == 1) {
				// Wooden elevated gold-washing sluice flume on cross-braced trestles + flowing turquoise water
				for (int tx_i = -1; tx_i <= 1; tx_i += 2) {
					Vector3 g0 = tile_center + Vector3(tx_i * 0.24f, 0, -0.12f);
					Vector3 g1 = tile_center + Vector3(tx_i * 0.24f, 0,  0.12f);
					Vector3 t0 = g0 + Vector3(0, 0.26f, 0);
					Vector3 t1 = g1 + Vector3(0, 0.26f, 0);
					IndAddStrut(b, g0, t0, 0.036f, 0.036f, timber_wall, 4.0f, 0.8f);
					IndAddStrut(b, g1, t1, 0.036f, 0.036f, timber_wall, 4.0f, 0.8f);
					IndAddCrossBraceQuad(b, g0, g1, t0, t1, 0.012f, timber_wall);
				}
				IndAddStrut(b, tile_center + Vector3(-0.46f, 0.28f, 0), tile_center + Vector3(0.46f, 0.24f, 0), 0.22f, 0.07f, lumber_blonde, 4.0f, 0.8f);
				IndAddStrut(b, tile_center + Vector3(-0.46f, 0.32f, 0), tile_center + Vector3(0.46f, 0.28f, 0), 0.14f, 0.02f, Color(0.18f, 0.62f, 0.82f), 6.0f, 0.2f);
				b.add_prism_cone(tile_center + Vector3(0.30f, 0, 0.26f), 0.12f, 0.03f, 0.12f, 6, Color(0.88f, 0.72f, 0.24f), 5.0f, 0.8f);
			} else if (sub % 5 == 2) {
				// Mine rock tunnel entrance framed by heavy timber arch & ore rail stub
				b.add_prism_cone(tile_center + Vector3(0, 0, -0.10f), 0.42f, 0.12f, 0.38f, 8, Color(0.54f, 0.46f, 0.36f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(0, 0.14f, 0.16f), Vector3(0.32f, 0.28f, 0.22f), Color(0.08f, 0.08f, 0.09f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(-0.16f, 0.15f, 0.26f), Vector3(0.05f, 0.30f, 0.05f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3( 0.16f, 0.15f, 0.26f), Vector3(0.05f, 0.30f, 0.05f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3( 0.0f, 0.30f, 0.26f), Vector3(0.40f, 0.055f, 0.06f), timber_wall, 4.0f, 0.8f);
				// Narrow mine cart rail spur w/ timber sleepers + ore cart + spare pit-props
				IndAddRailSpur(b, tile_center + Vector3(0.0f, 0.0f, 0.16f), tile_center + Vector3(0.0f, 0.0f, 0.45f), 0.11f, timber_wall, steel);
				b.add_box(tile_center + Vector3(0, 0.075f, 0.34f), Vector3(0.14f, 0.08f, 0.16f), dark_steel, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.12f, 0.34f), Vector3(0.12f, 0.03f, 0.13f), Color(0.92f, 0.74f, 0.18f), 5.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(-0.34f, 0.03f, 0.28f), tile_center + Vector3(-0.20f, 0.03f, 0.40f), 0.026f, 6, bark_brown, 4.0f, 0.2f);
				b.add_cylinder_h(tile_center + Vector3(-0.32f, 0.07f, 0.30f), tile_center + Vector3(-0.18f, 0.07f, 0.42f), 0.026f, 6, bark_brown, 4.0f, 0.2f);
			} else {
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.06f), 0.30f, 0.05f, 0.28f, 8, Color(0.56f, 0.48f, 0.36f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.14f), 0.18f, 0.02f, 0.22f, 6, Color(0.92f, 0.74f, 0.16f), 5.0f, 0.8f);
				IndAddPalletCrates(b, tile_center + Vector3(0.22f, 0, -0.24f), 0.3f, lumber_blonde, timber_wall, dark_steel, 1);
			}
			break;
		}

		case 17: { // Diamond Mine (gfx 91..99): stepped kimberlite quarry terraces + armored sorting tower w/ security glazing & conveyor + sparkling crystals!
			if (gfx == 95) {
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.76f, 0.08f, 0.76f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.38f, 0), Vector3(0.46f, 0.68f, 0.46f), steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.78f, 0), Vector3(0.52f, 0.14f, 0.52f), Color(0.32f, 0.66f, 0.84f), 6.0f, 0.2f);
				b.add_box(tile_center + Vector3(0, 0.865f, 0), Vector3(0.56f, 0.03f, 0.56f), dark_steel, 5.0f, 0.8f);
				IndAddRingCatwalk(b, tile_center + Vector3(0, 0.52f, 0), 0.23f, 0.30f, 4, dark_steel, hazard_yellow, true);
				IndAddCagedLadder(b, tile_center + Vector3(0.24f, 0.08f, 0), 0.68f, Vector3(1, 0, 0), dark_steel, true);
				IndAddBeacon(b, tile_center + Vector3(0.22f, 0.90f, 0.22f), 0.036f);
			} else {
				Color pit_rock(0.36f, 0.40f, 0.46f);
				b.add_box(tile_center + Vector3(0, 0.09f, 0), Vector3(0.84f, 0.18f, 0.84f), pit_rock, 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(-0.04f, 0.22f, -0.04f), Vector3(0.60f, 0.12f, 0.60f), ShadeCol(pit_rock, 1.12f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(-0.06f, 0.28f, -0.06f), 0.20f, 0.04f, 0.22f, 7, ShadeCol(pit_rock, 1.24f), 7.0f, 0.0f);
				IndAddHazardStripe(b, tile_center + Vector3(0, 0.19f, 0.415f), Vector3(0.76f, 0.028f, 0.020f), true, hazard_yellow, dark_steel, 6);
				// Sparkling diamond crystal outcrops
				b.add_prism_cone(tile_center + Vector3(0.18f, 0.28f, 0.14f), 0.045f, 0.008f, 0.09f, 4, Color(0.76f, 0.94f, 1.0f), 6.0f, 0.9f);
				b.add_prism_cone(tile_center + Vector3(-0.22f, 0.28f, 0.18f), 0.032f, 0.006f, 0.065f, 4, Color(0.82f, 0.96f, 1.0f), 6.0f, 0.9f);
				if ((gfx & 1) == 0) {
					IndAddConveyorGallery(b, tile_center + Vector3(-0.36f, 0.20f, 0.30f), tile_center + Vector3(0.08f, 0.46f, -0.08f), 0.09f, 0.036f, steel, pit_rock, tile_center.y + 0.18f, false);
				}
			}
			break;
		}

		case 18: { // Iron Ore Mine (gfx 100..115): cross-braced crusher headframe (exact anchor!), rust-red hematite mounds, hopper silo & conveyor gallery!
			Color hematite(0.58f, 0.22f, 0.14f);
			int sub = gfx - 100;
			if (gfx == 104 || gfx == 105) {
				Vector3 top_c = tile_center + Vector3(0, 0.98f, 0);
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.76f, 0.08f, 0.76f), dark_concrete, 7.0f, 0.0f);
				Vector3 bl[4] = {
					tile_center + Vector3(-0.32f, 0.08f, -0.32f), tile_center + Vector3( 0.32f, 0.08f, -0.32f),
					tile_center + Vector3( 0.32f, 0.08f,  0.32f), tile_center + Vector3(-0.32f, 0.08f,  0.32f),
				};
				Vector3 tl[4] = {
					tile_center + Vector3(-0.20f, 0.92f, -0.20f), tile_center + Vector3( 0.20f, 0.92f, -0.20f),
					tile_center + Vector3( 0.20f, 0.92f,  0.20f), tile_center + Vector3(-0.20f, 0.92f,  0.20f),
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, bl[i], tl[i], 0.048f, 0.048f, dark_steel);
					IndAddCrossBraceQuad(b, bl[i], bl[j], tl[i], tl[j], 0.015f, dark_steel);
				}
				b.add_box(tile_center + Vector3(0, 0.42f, 0), Vector3(0.52f, 0.34f, 0.52f), rust_steel, 2.0f, 0.8f);
				b.add_box(top_c, Vector3(0.48f, 0.20f, 0.48f), hazard_yellow, 2.0f, 0.8f);
				b.add_box(top_c + Vector3(0, 0.105f, 0), Vector3(0.50f, 0.022f, 0.50f), dark_steel, 5.0f, 0.1f);
				IndAddCorrugatedRidge(b, top_c + Vector3(0, 0.118f, 0), 0.40f, true, dark_steel, steel, 2);
				IndAddCagedLadder(b, tile_center + Vector3(0.28f, 0.08f, 0), 0.88f, Vector3(1, 0, 0), steel, true);
				IndAddBeacon(b, top_c + Vector3(0.20f, 0.12f, -0.20f), 0.038f);
			} else if (sub % 4 == 0 || sub % 4 == 2) {
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.10f), 0.34f, 0.04f, 0.42f, 8, hematite, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.14f), 0.28f, 0.03f, 0.30f, 7, ShadeCol(hematite, 0.84f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(-0.38f, 0.08f, 0), Vector3(0.06f, 0.16f, 0.72f), dark_steel, 5.0f, 0.8f);
				IndAddHazardStripe(b, tile_center + Vector3(-0.38f, 0.16f, 0.34f), Vector3(0.08f, 0.03f, 0.06f), false, hazard_yellow, dark_steel, 2);
				IndAddYardPad(b, tile_center, 0.90f, 0.90f, Color(0.40f, 0.20f, 0.13f), 7.0f, 0.0f);
				if (sub % 4 == 2) {
					IndAddWorkTruck(b, tile_center + Vector3(0.24f, 0.016f, -0.24f), 2.1f, hazard_yellow, hematite, true);
				} else {
					IndAddGasRack(b, tile_center + Vector3(0.28f, 0.016f, -0.28f), Color(0.18f, 0.44f, 0.66f), hazard_red, dark_steel);
				}
			} else if (sub % 4 == 1) {
				// Elevated domed iron-ore loading hopper silo + trestle frame + chute funnel
				for (int lx = -1; lx <= 1; lx += 2) {
					for (int lz = -1; lz <= 1; lz += 2) {
						b.add_box(tile_center + Vector3(lx * 0.19f, 0.16f, lz * 0.19f), Vector3(0.05f, 0.32f, 0.05f), dark_steel, 5.0f, 0.8f);
					}
				}
				b.add_prism_cone(tile_center + Vector3(0, 0.12f, 0), 0.08f, 0.24f, 0.20f, 10, dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.32f, 0), 0.24f, 0.24f, 0.34f, 12, rust_steel, 5.0f, 0.8f);
				IndAddCoolingBands(b, tile_center + Vector3(0, 0.32f, 0), 0.24f, 0.24f, 0.34f, 2, dark_steel);
				b.add_prism_cone(tile_center + Vector3(0, 0.66f, 0), 0.25f, 0.02f, 0.14f, 12, dark_steel, 2.0f, 0.8f);
				IndAddRingCatwalk(b, tile_center + Vector3(0, 0.65f, 0), 0.24f, 0.30f, 8, dark_steel, hazard_yellow, true);
				IndAddCagedLadder(b, tile_center + Vector3(0.25f, 0.02f, 0), 0.63f, Vector3(1, 0, 0), steel, true);
			} else {
				b.add_box(tile_center + Vector3(0.18f, 0.20f, -0.14f), Vector3(0.46f, 0.40f, 0.48f), rust_steel, 2.0f, 0.8f);
				IndAddClerestoryMonitor(b, tile_center + Vector3(0.18f, 0.40f, -0.14f), 0.32f, 0.18f, 0.08f, dark_steel, sky_glass, dark_steel, true);
				IndAddConveyorGallery(b, tile_center + Vector3(-0.44f, 0.10f, 0.32f), tile_center + Vector3(0.22f, 0.42f, -0.14f), 0.15f, 0.065f, steel, hematite, tile_center.y, true);
			}
			break;
		}

		case 19: { // Fruit Plantation (gfx 116): orderly orchard trees dotted with bright fruit + overflowing harvest crates + irrigation lines
			for (int ix = 0; ix < 2; ix++) {
				for (int iz = 0; iz < 2; iz++) {
					float u = 0.28f + ix * 0.44f, v = 0.28f + iz * 0.44f;
					Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					b.add_prism_cone(bp, 0.036f, 0.024f, 0.20f, 6, bark_brown, 4.0f, 0.2f);
					b.add_foliage_cluster(bp + Vector3(0, 0.28f, 0), 0.155f, 0.135f, 0.155f, 7, Color(0.18f, 0.52f, 0.16f), 3.0f);
					b.add_box(bp + Vector3( 0.09f, 0.30f,  0.07f), Vector3(0.055f, 0.055f, 0.055f), Color(0.95f, 0.54f, 0.12f), 5.0f, 0.1f);
					b.add_box(bp + Vector3(-0.08f, 0.32f, -0.06f), Vector3(0.052f, 0.052f, 0.052f), Color(0.92f, 0.24f, 0.16f), 5.0f, 0.1f);
					b.add_box(bp + Vector3(-0.06f, 0.26f,  0.09f), Vector3(0.048f, 0.048f, 0.048f), Color(0.96f, 0.72f, 0.14f), 5.0f, 0.1f);
				}
			}
			// Overflowing wooden harvest crate between rows
			float cu = 0.50f, cv = 0.50f;
			Vector3 cp(x0 + cu, BilinearHeight(td, cu, cv, false), z0 + cv);
			b.add_box(cp + Vector3(0, 0.038f, 0), Vector3(0.13f, 0.075f, 0.11f), timber_wall, 4.0f, 0.8f);
			b.add_box(cp + Vector3(0, 0.080f, 0), Vector3(0.11f, 0.024f, 0.09f), Color(0.96f, 0.52f, 0.12f), 5.0f, 0.1f);
			break;
		}

		case 20: { // Rubber Plantation (gfx 117): tall pale-barked rubber trees w/ tapping cuts, latex buckets & collection jerrycans
			for (int ix = 0; ix < 2; ix++) {
				for (int iz = 0; iz < 2; iz++) {
					float u = 0.28f + ix * 0.44f, v = 0.28f + iz * 0.44f;
					Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					b.add_prism_cone(bp, 0.036f, 0.024f, 0.34f, 6, Color(0.62f, 0.58f, 0.52f), 4.0f, 0.4f);
					b.add_box(bp + Vector3(0.03f, 0.14f, 0), Vector3(0.035f, 0.045f, 0.035f), white_tank, 5.0f, 0.1f);
					b.add_box(bp + Vector3(0.03f, 0.17f, 0), Vector3(0.030f, 0.008f, 0.030f), Color(0.96f, 0.96f, 0.92f), 5.0f, 0.1f);
					b.add_foliage_cluster(bp + Vector3(0, 0.40f, 0), 0.155f, 0.135f, 0.155f, 7, Color(0.14f, 0.42f, 0.18f), 3.0f);
				}
			}
			float ju = 0.50f, jv = 0.50f;
			Vector3 jp(x0 + ju, BilinearHeight(td, ju, jv, false), z0 + jv);
			b.add_box(jp + Vector3(-0.04f, 0.042f, 0), Vector3(0.07f, 0.084f, 0.07f), white_tank, 5.0f, 0.1f);
			b.add_box(jp + Vector3( 0.04f, 0.036f, 0.02f), Vector3(0.06f, 0.072f, 0.06f), Color(0.24f, 0.54f, 0.72f), 5.0f, 0.8f);
			break;
		}

		case 21: { // Water Supply (gfx 118..119): concrete reservoir basin w/ rim curb & braced bore derrick / pump house & pipe manifold
			if (gfx == 118) {
				b.add_box(tile_center + Vector3(0, 0.05f, 0), Vector3(0.86f, 0.10f, 0.86f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.11f,  0.39f), Vector3(0.86f, 0.05f, 0.08f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.11f, -0.39f), Vector3(0.86f, 0.05f, 0.08f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3( 0.39f, 0.11f, 0), Vector3(0.08f, 0.05f, 0.70f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(-0.39f, 0.11f, 0), Vector3(0.08f, 0.05f, 0.70f), dark_concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.11f, 0), Vector3(0.70f, 0.022f, 0.70f), Color(0.14f, 0.68f, 0.84f), 6.0f, 0.2f);
				// Braced steel bore pump derrick
				Vector3 db = tile_center + Vector3(0.28f, 0.12f, -0.28f);
				Vector3 bl[4] = {
					db + Vector3(-0.07f, 0, -0.07f), db + Vector3(0.07f, 0, -0.07f),
					db + Vector3(0.07f, 0,  0.07f), db + Vector3(-0.07f, 0,  0.07f),
				};
				Vector3 tl[4] = {
					db + Vector3(-0.015f, 0.56f, -0.015f), db + Vector3(0.015f, 0.56f, -0.015f),
					db + Vector3(0.015f, 0.56f,  0.015f), db + Vector3(-0.015f, 0.56f,  0.015f),
				};
				for (int i = 0; i < 4; i++) {
					int j = (i + 1) & 3;
					IndAddStrut(b, bl[i], tl[i], 0.016f, 0.016f, steel);
					IndAddCrossBraceQuad(b, bl[i], bl[j], tl[i], tl[j], 0.008f, steel);
				}
				IndAddPipeRun(b, db + Vector3(0, 0.06f, 0), tile_center + Vector3(-0.18f, 0.14f, -0.18f), 0.024f, pipe_blue, dark_steel);
			} else {
				b.add_box(tile_center + Vector3(-0.16f, 0.16f, 0), Vector3(0.46f, 0.32f, 0.56f), Color(0.90f, 0.88f, 0.84f), 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(-0.16f, 0.335f, 0), Vector3(0.50f, 0.03f, 0.60f), dark_concrete, 5.0f, 0.1f);
				Vector3 tk = tile_center + Vector3(0.22f, 0, 0.14f);
				b.add_prism_cone(tk, 0.16f, 0.16f, 0.42f, 12, Color(0.32f, 0.66f, 0.84f), 5.0f, 0.8f);
				IndAddCoolingBands(b, tk, 0.16f, 0.16f, 0.42f, 2, steel);
				IndAddPipeRun(b, tile_center + Vector3(0.06f, 0.14f, 0.14f), tk + Vector3(-0.14f, 0.14f, 0), 0.028f, pipe_blue, dark_steel);
				IndAddValveWheel(b, tile_center + Vector3(0.04f, 0.17f, 0.14f), 0.022f, true, dark_steel, hazard_red);
			}
			break;
		}

		case 22: { // Water Tower (gfx 120): X-braced steel 4-leg trestle + central riser + sky-blue banded tank + catwalk ring + caged ladder + red beacon!
			Color wt_blue(0.34f, 0.68f, 0.88f);
			b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.70f, 0.06f, 0.70f), dark_concrete, 5.0f, 0.1f);
			Vector3 bl[4] = {
				tile_center + Vector3(-0.26f, 0.06f, -0.26f), tile_center + Vector3( 0.26f, 0.06f, -0.26f),
				tile_center + Vector3( 0.26f, 0.06f,  0.26f), tile_center + Vector3(-0.26f, 0.06f,  0.26f),
			};
			Vector3 ml[4] = {
				tile_center + Vector3(-0.21f, 0.39f, -0.21f), tile_center + Vector3( 0.21f, 0.39f, -0.21f),
				tile_center + Vector3( 0.21f, 0.39f,  0.21f), tile_center + Vector3(-0.21f, 0.39f,  0.21f),
			};
			Vector3 tl[4] = {
				tile_center + Vector3(-0.16f, 0.72f, -0.16f), tile_center + Vector3( 0.16f, 0.72f, -0.16f),
				tile_center + Vector3( 0.16f, 0.72f,  0.16f), tile_center + Vector3(-0.16f, 0.72f,  0.16f),
			};
			for (int i = 0; i < 4; i++) {
				int j = (i + 1) & 3;
				IndAddStrut(b, bl[i], tl[i], 0.044f, 0.044f, steel);
				IndAddStrut(b, ml[i], ml[j], 0.022f, 0.022f, steel);
				IndAddCrossBraceQuad(b, bl[i], bl[j], ml[i], ml[j], 0.012f, dark_steel);
				IndAddCrossBraceQuad(b, ml[i], ml[j], tl[i], tl[j], 0.012f, dark_steel);
			}
			b.add_cylinder_h(tile_center + Vector3(0, 0.06f, 0), tile_center + Vector3(0, 0.72f, 0), 0.06f, 8, dark_steel, 5.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3(0, 0.70f, 0), 0.28f, 0.28f, 0.32f, 14, wt_blue, 5.0f, 0.8f);
			IndAddCoolingBands(b, tile_center + Vector3(0, 0.70f, 0), 0.28f, 0.28f, 0.32f, 2, steel);
			b.add_prism_cone(tile_center + Vector3(0, 1.02f, 0), 0.295f, 0.02f, 0.12f, 14, ShadeCol(wt_blue, 0.88f), 2.0f, 0.8f);
			IndAddRingCatwalk(b, tile_center + Vector3(0, 0.70f, 0), 0.27f, 0.34f, 10, dark_steel, hazard_yellow, true);
			IndAddCagedLadder(b, tile_center + Vector3(0.30f, 0.06f, 0), 0.96f, Vector3(1, 0, 0), dark_steel, true);
			IndAddBeacon(b, tile_center + Vector3(0, 1.15f, 0), 0.036f);
			break;
		}

		case 25: { // Tropic Lumber Mill (gfx 125..128): rainforest mahogany sawmill pavilion, drying shed, log yard & chip yard!
			Color mahogany_bark(0.36f, 0.18f, 0.10f);
			Color mahogany_wall(0.54f, 0.28f, 0.16f);
			int sub = (gfx >= 125) ? (gfx - 125) : (rnd & 3);
			if (sub == 0) {
				b.add_box(tile_center + Vector3(0, 0.20f, -0.10f), Vector3(0.76f, 0.40f, 0.56f), mahogany_wall, 4.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.40f, -0.10f), 0.84f, 0.64f, 0.20f, true, rust_steel, 2.0f, 0.8f);
				IndAddCorrugatedRidge(b, tile_center + Vector3(0, 0.60f, -0.10f), 0.80f, true, dark_steel, steel, 2);
				AddLogStack(b, tile_center + Vector3(0, 0, 0.28f), 0.64f, 0.055f, true, mahogany_bark, lumber_blonde, 2);
			} else if (sub == 1) {
				AddLogStack(b, tile_center + Vector3(0, 0, -0.20f), 0.70f, 0.058f, true, mahogany_bark, lumber_blonde, 3);
				AddLogStack(b, tile_center + Vector3(0, 0,  0.22f), 0.62f, 0.052f, true, mahogany_bark, lumber_blonde, 2);
			} else if (sub == 2) {
				for (int px = -1; px <= 1; px += 2) {
					for (int pz = -1; pz <= 1; pz += 2) {
						b.add_box(tile_center + Vector3(px * 0.32f, 0.18f, pz * 0.32f), Vector3(0.048f, 0.36f, 0.048f), mahogany_bark, 4.0f, 0.8f);
					}
				}
				b.add_pitched_roof(tile_center + Vector3(0, 0.36f, 0), 0.84f, 0.84f, 0.16f, true, rust_steel, 2.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.08f, -0.10f), Vector3(0.54f, 0.12f, 0.22f), lumber_blonde, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.18f,  0.12f), Vector3(0.54f, 0.08f, 0.22f), Color(0.76f, 0.44f, 0.24f), 4.0f, 0.8f);
			} else {
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.12f), 0.28f, 0.03f, 0.32f, 8, Color(0.84f, 0.68f, 0.36f), 4.0f, 0.2f);
				IndAddForklift(b, tile_center + Vector3(0.24f, 0, 0.22f), 2.5f, hazard_yellow, dark_steel, &lumber_blonde);
			}
			break;
		}

		// === TOYLAND INDUSTRIES (26..36): Whimsical, Vivid, Detailed & Unmistakable ===
		case 26: { // Cotton Candy Forest (gfx 129..130)
			for (int i = 0; i < 3; i++) {
				float u = 0.26f + i * 0.24f, v = (i % 2 == 0) ? 0.32f : 0.68f;
				Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
				Color stick(0.92f, 0.90f, 0.88f);
				Color puff = (i % 2 == 0) ? Color(0.96f, 0.54f, 0.78f) : Color(0.56f, 0.82f, 0.96f);
				b.add_prism_cone(bp, 0.035f, 0.025f, 0.24f, 6, stick, 5.0f, 0.1f);
				b.add_prism_cone(bp + Vector3(0, 0.12f, 0), 0.042f, 0.042f, 0.03f, 6, ShadeCol(puff, 0.95f), 5.0f, 0.8f);
				b.add_sphere_tank(bp + Vector3(0, 0.34f, 0), 0.16f, 0.17f, 0.16f, 10, puff, 5.0f, 0.1f);
				b.add_sphere_tank(bp + Vector3(0.06f, 0.42f, 0.04f), 0.09f, 0.08f, 0.09f, 8, ShadeCol(puff, 1.08f), 5.0f, 0.1f);
			}
			break;
		}
		case 27: // Candy Factory
		case 31: // Toy Factory
		case 33: { // Fizzy Drink Factory
			Color wall = (itype == 27) ? Color(0.92f, 0.58f, 0.78f) : (itype == 31 ? Color(0.34f, 0.66f, 0.92f) : Color(0.94f, 0.62f, 0.22f));
			Color roof = (itype == 27) ? Color(0.96f, 0.24f, 0.30f) : (itype == 31 ? Color(0.94f, 0.80f, 0.18f) : Color(0.24f, 0.72f, 0.44f));
			b.add_box(tile_center + Vector3(0, 0.26f, -0.02f), Vector3(0.82f, 0.52f, 0.72f), wall, 0.0f, 0.45f);
			b.add_pitched_roof(tile_center + Vector3(0, 0.52f, -0.02f), 0.86f, 0.76f, 0.20f, true, roof, 2.0f, 0.8f);
			IndAddClerestoryMonitor(b, tile_center + Vector3(-0.12f, 0.63f, -0.02f), 0.40f, 0.18f, 0.07f, white_tank, sky_glass, roof, true);
			// Striped candy-cane style smokestack + crown
			Vector3 sp = tile_center + Vector3(0.22f, 0.52f, -0.20f);
			b.add_prism_cone(sp, 0.08f, 0.06f, 0.46f, 10, white_tank, 5.0f, 0.1f);
			b.add_prism_cone(sp + Vector3(0, 0.18f, 0), 0.085f, 0.075f, 0.10f, 10, roof, 5.0f, 0.8f);
			b.add_prism_cone(sp + Vector3(0, 0.34f, 0), 0.070f, 0.064f, 0.08f, 10, roof, 5.0f, 0.8f);
			IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.34f), Vector3(0, 0, 1), 0.34f, 0.20f, roof, white_tank, hazard_yellow, dark_steel);
			break;
		}
		case 28: { // Battery Farm: giant copper-top AA battery stalks with terminal rings & busbar!
			for (int i = 0; i < 3; i++) {
				Vector3 bp = tile_center + Vector3(-0.24f + i * 0.24f, 0, (i % 2 == 0) ? -0.16f : 0.16f);
				b.add_prism_cone(bp, 0.092f, 0.092f, 0.03f, 10, steel, 5.0f, 0.8f);
				b.add_prism_cone(bp + Vector3(0, 0.03f, 0), 0.085f, 0.085f, 0.25f, 10, Color(0.18f, 0.18f, 0.22f), 5.0f, 0.8f);
				b.add_prism_cone(bp + Vector3(0, 0.28f, 0), 0.086f, 0.086f, 0.14f, 10, Color(0.84f, 0.52f, 0.18f), 5.0f, 0.8f);
				b.add_prism_cone(bp + Vector3(0, 0.42f, 0), 0.032f, 0.032f, 0.045f, 8, steel, 5.0f, 0.8f);
				b.add_box(bp + Vector3(0, 0.35f, 0.086f), Vector3(0.05f, 0.012f, 0.010f), white_tank, 5.0f, 0.1f);
			}
			IndAddPipeRun(b, tile_center + Vector3(-0.24f, 0.08f, -0.16f), tile_center + Vector3(0.24f, 0.08f, -0.16f), 0.018f, hazard_yellow, dark_steel);
			break;
		}
		case 29: // Cola Wells
		case 32: { // Plastic Fountains
			Color pool = (itype == 29) ? Color(0.32f, 0.16f, 0.08f) : Color(0.92f, 0.28f, 0.64f);
			b.add_prism_cone(tile_center, 0.36f, 0.32f, 0.16f, 12, white_tank, 5.0f, 0.1f);
			b.add_prism_cone(tile_center + Vector3(0, 0.155f, 0), 0.25f, 0.25f, 0.03f, 12, pool, 6.0f, 0.2f);
			b.add_prism_cone(tile_center + Vector3(0, 0.16f, 0), 0.055f, 0.095f, 0.36f, 10, Color(0.94f, 0.90f, 0.82f), 6.0f, 0.2f);
			b.add_sphere_tank(tile_center + Vector3(0, 0.54f, 0), 0.11f, 0.06f, 0.11f, 10, ShadeCol(pool, 1.18f), 6.0f, 0.2f);
			IndAddPipeRun(b, tile_center + Vector3(0.30f, 0.06f, 0.0f), tile_center + Vector3(0.44f, 0.06f, 0.0f), 0.028f, steel, dark_steel);
			IndAddValveWheel(b, tile_center + Vector3(0.38f, 0.09f, 0.0f), 0.024f, true, dark_steel, hazard_red);
			break;
		}
		case 30: { // Toy Shop: colorful building with stacked giant alphabet blocks & striped awning
			b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.76f, 0.48f, 0.76f), Color(0.92f, 0.78f, 0.24f), 0.0f, 0.45f);
			b.add_box(tile_center + Vector3(0, 0.495f, 0), Vector3(0.80f, 0.04f, 0.80f), white_tank, 5.0f, 0.1f);
			IndAddHazardStripe(b, tile_center + Vector3(0, 0.18f, 0.40f), Vector3(0.62f, 0.04f, 0.08f), true, hazard_red, white_tank, 6);
			b.add_box(tile_center + Vector3(-0.16f, 0.60f, 0), Vector3(0.22f, 0.18f, 0.22f), hazard_red, 5.0f, 0.8f);
			b.add_box(tile_center + Vector3( 0.16f, 0.60f, 0), Vector3(0.22f, 0.18f, 0.22f), Color(0.20f, 0.64f, 0.92f), 5.0f, 0.8f);
			b.add_box(tile_center + Vector3(0.0f, 0.76f, 0), Vector3(0.18f, 0.16f, 0.18f), Color(0.24f, 0.76f, 0.42f), 5.0f, 0.8f);
			break;
		}
		case 34: { // Bubble Generator: chrome machine + nozzles + floating pastel bubbles!
			b.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.70f, 0.36f, 0.70f), steel, 5.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3(-0.14f, 0.36f, -0.10f), 0.07f, 0.11f, 0.08f, 8, dark_steel, 5.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3( 0.18f, 0.36f,  0.14f), 0.06f, 0.09f, 0.08f, 8, dark_steel, 5.0f, 0.8f);
			b.add_sphere_tank(tile_center + Vector3(-0.14f, 0.56f, -0.10f), 0.16f, 0.16f, 0.16f, 12, Color(0.70f, 0.90f, 1.0f), 6.0f, 0.2f);
			b.add_sphere_tank(tile_center + Vector3( 0.18f, 0.68f,  0.14f), 0.13f, 0.13f, 0.13f, 12, Color(0.96f, 0.76f, 0.94f), 6.0f, 0.2f);
			b.add_sphere_tank(tile_center + Vector3( 0.06f, 0.84f, -0.12f), 0.085f, 0.085f, 0.085f, 10, Color(0.80f, 0.98f, 0.86f), 6.0f, 0.2f);
			break;
		}
		case 35: { // Toffee Quarry: stepped golden-caramel quarry terraces + chute & loader
			Color toffee(0.76f, 0.46f, 0.18f);
			b.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.86f, 0.20f, 0.86f), toffee, 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(-0.10f, 0.29f, -0.10f), Vector3(0.58f, 0.18f, 0.58f), ShadeCol(toffee, 1.12f), 7.0f, 0.0f);
			IndAddConveyorGallery(b, tile_center + Vector3(-0.12f, 0.36f, 0.10f), tile_center + Vector3(0.32f, 0.22f, 0.34f), 0.09f, 0.036f, steel, ShadeCol(toffee, 1.18f), tile_center.y + 0.20f, false);
			break;
		}
		case 36: { // Sugar Mine: sparkling white sugar crystal pyramids + covered hopper sieve
			b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.10f), 0.30f, 0.02f, 0.42f, 4, Color(0.95f, 0.95f, 0.97f), 5.0f, 0.1f);
			b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.16f), 0.24f, 0.02f, 0.32f, 4, Color(0.92f, 0.94f, 0.98f), 5.0f, 0.1f);
			b.add_box(tile_center + Vector3(0.24f, 0.12f, -0.24f), Vector3(0.20f, 0.24f, 0.20f), steel, 5.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3(0.24f, 0.24f, -0.24f), 0.12f, 0.02f, 0.09f, 8, pipe_blue, 2.0f, 0.8f);
			break;
		}

		default: { // Custom NewGRF / Fallback multi-part industrial complex
			uint32_t kind = (static_cast<uint32_t>(itype) * 3u + (rnd & 3u)) % 4u;
			if (kind == 0) {
				b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.84f, 0.52f, 0.78f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.52f, 0), 0.86f, 0.80f, 0.18f, true, slate_roof, 2.0f, 0.8f);
				IndAddChimneyDetail(b, tile_center + Vector3(0.24f, 0.52f, -0.22f), 0.08f, 0.055f, 0.58f, brick, 0.0f, 0.15f, white_tank, hazard_red, true, true, Vector3(1, 0, -1));
			} else if (kind == 1) {
				b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.84f, 0.06f, 0.84f), dark_concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(-0.16f, 0.06f, -0.14f), 0.20f, 0.20f, 0.44f, 12, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0.06f,  0.16f), 0.18f, 0.18f, 0.50f, 12, steel, 5.0f, 0.8f);
				IndAddPipeRun(b, tile_center + Vector3(-0.16f, 0.42f, -0.14f), tile_center + Vector3(0.18f, 0.42f, 0.16f), 0.032f, hazard_yellow, dark_steel);
			} else if (kind == 2) {
				b.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.76f, 0.44f, 0.74f), concrete, 5.0f, 0.1f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.44f, 0), 0.80f, 0.78f, 0.18f, false, rust_steel, 2.0f, 0.8f);
				IndAddLoadingDock(b, tile_center + Vector3(0, 0, 0.37f), Vector3(0, 0, 1), 0.32f, 0.20f, rust_steel, steel, hazard_yellow, dark_steel);
			} else {
				b.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.66f, 0.56f, 0.66f), Color(0.68f, 0.62f, 0.52f), 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(0, 0.575f, 0), Vector3(0.70f, 0.03f, 0.70f), dark_steel, 5.0f, 0.8f);
				IndAddPalletCrates(b, tile_center + Vector3(0.28f, 0, 0.34f), 0.2f, lumber_blonde, timber_wall, dark_steel, 1);
			}
			break;
		}
	}
}
