#include "openttd_world_3d.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/label_settings.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/sky.hpp>
#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace godot;

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;

Color ShadeCol(const Color &c, float f)
{
	return Color(c.r * f, c.g * f, c.b * f, c.a);
}

Color LiveryColor(float shade = 0.96f)
{
	return Color(shade, shade, shade, 1.0f);
}

Color MatColor(float r, float g, float b)
{
	return Color(r, g, b, 0.0f);
}

Color RgbToColor(uint32_t rgb, float mul = 1.0f)
{
	float r = static_cast<float>((rgb >> 16) & 0xFF) / 255.0f;
	float g = static_cast<float>((rgb >> 8) & 0xFF) / 255.0f;
	float b = static_cast<float>(rgb & 0xFF) / 255.0f;
	return Color(std::clamp(r * mul, 0.0f, 1.0f), std::clamp(g * mul, 0.0f, 1.0f), std::clamp(b * mul, 0.0f, 1.0f), 1.0f);
}

uint32_t HashTileCoord(int tx, int ty, uint32_t extra = 0)
{
	uint32_t h = static_cast<uint32_t>(tx) * 374761393u + static_cast<uint32_t>(ty) * 668265263u + extra * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return h ^ (h >> 16);
}

Vector3 DirectionToVec3(uint8_t dir)
{
	static const Vector3 kDirs[8] = {
		Vector3(-0.70710678f, 0.0f, -0.70710678f), // N (0)
		Vector3(-1.0f,        0.0f,  0.0f),        // NE (1)
		Vector3(-0.70710678f, 0.0f,  0.70710678f), // E (2)
		Vector3( 0.0f,        0.0f,  1.0f),        // SE (3)
		Vector3( 0.70710678f, 0.0f,  0.70710678f), // S (4)
		Vector3( 1.0f,        0.0f,  0.0f),        // SW (5)
		Vector3( 0.70710678f, 0.0f, -0.70710678f), // W (6)
		Vector3( 0.0f,        0.0f, -1.0f),        // NW (7)
	};
	return kDirs[dir & 7];
}

Vector3 DiagDirToVec3(uint8_t d)
{
	static const Vector3 kDiag[4] = {
		Vector3(-1.0f, 0.0f,  0.0f), // NE = 0 (-x)
		Vector3( 0.0f, 0.0f,  1.0f), // SE = 1 (+z)
		Vector3( 1.0f, 0.0f,  0.0f), // SW = 2 (+x)
		Vector3( 0.0f, 0.0f, -1.0f), // NW = 3 (-z)
	};
	return kDiag[d & 3];
}

struct MeshData {
	std::vector<Vector3> verts;
	std::vector<Vector3> norms;
	std::vector<Color> colors;
	std::vector<Vector2> uvs;
	std::vector<Vector2> uv2s;

	MeshData()
	{
		verts.reserve(1024);
		norms.reserve(1024);
		colors.reserve(1024);
		uvs.reserve(1024);
		uv2s.reserve(1024);
	}

	bool empty() const { return verts.empty(); }

	void add_tri_facing(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Vector3 &outward, const Color &col,
		const Vector2 &uva = Vector2(0, 0), const Vector2 &uvb = Vector2(1, 0), const Vector2 &uvc = Vector2(1, 1),
		float mat_id = 0.0f, float detail_var = 0.0f)
	{
		Vector3 n = (c - a).cross(b - a);
		float len = n.length();
		if (len < 1e-6f) return;
		Vector2 tag(mat_id, detail_var);
		if (n.dot(outward) < 0.0f) {
			n = -n / len;
			verts.push_back(a); verts.push_back(c); verts.push_back(b);
			uvs.push_back(uva); uvs.push_back(uvc); uvs.push_back(uvb);
		} else {
			n /= len;
			verts.push_back(a); verts.push_back(b); verts.push_back(c);
			uvs.push_back(uva); uvs.push_back(uvb); uvs.push_back(uvc);
		}
		norms.push_back(n); norms.push_back(n); norms.push_back(n);
		colors.push_back(col); colors.push_back(col); colors.push_back(col);
		uv2s.push_back(tag); uv2s.push_back(tag); uv2s.push_back(tag);
	}

	void add_tri_smooth(const Vector3 &a, const Vector3 &b, const Vector3 &c,
		const Vector3 &na, const Vector3 &nb, const Vector3 &nc,
		const Vector3 &outward, const Color &col,
		const Vector2 &uva, const Vector2 &uvb, const Vector2 &uvc,
		float mat_id = 0.0f, float detail_var = 0.0f)
	{
		Vector3 fn = (c - a).cross(b - a);
		float len = fn.length();
		if (len < 1e-6f) return;
		Vector2 tag(mat_id, detail_var);
		if (fn.dot(outward) < 0.0f) {
			verts.push_back(a); verts.push_back(c); verts.push_back(b);
			norms.push_back(na); norms.push_back(nc); norms.push_back(nb);
			uvs.push_back(uva); uvs.push_back(uvc); uvs.push_back(uvb);
		} else {
			verts.push_back(a); verts.push_back(b); verts.push_back(c);
			norms.push_back(na); norms.push_back(nb); norms.push_back(nc);
			uvs.push_back(uva); uvs.push_back(uvb); uvs.push_back(uvc);
		}
		colors.push_back(col); colors.push_back(col); colors.push_back(col);
		uv2s.push_back(tag); uv2s.push_back(tag); uv2s.push_back(tag);
	}

	void add_tri_smooth_uv2(const Vector3 &a, const Vector3 &b, const Vector3 &c,
		const Vector3 &na, const Vector3 &nb, const Vector3 &nc,
		const Vector3 &outward, const Color &col,
		const Vector2 &uva, const Vector2 &uvb, const Vector2 &uvc,
		const Vector2 &uv2a, const Vector2 &uv2b, const Vector2 &uv2c)
	{
		Vector3 fn = (c - a).cross(b - a);
		float len = fn.length();
		if (len < 1e-6f) return;
		if (fn.dot(outward) < 0.0f) {
			verts.push_back(a); verts.push_back(c); verts.push_back(b);
			norms.push_back(na); norms.push_back(nc); norms.push_back(nb);
			uvs.push_back(uva); uvs.push_back(uvc); uvs.push_back(uvb);
			uv2s.push_back(uv2a); uv2s.push_back(uv2c); uv2s.push_back(uv2b);
		} else {
			verts.push_back(a); verts.push_back(b); verts.push_back(c);
			norms.push_back(na); norms.push_back(nb); norms.push_back(nc);
			uvs.push_back(uva); uvs.push_back(uvb); uvs.push_back(uvc);
			uv2s.push_back(uv2a); uv2s.push_back(uv2b); uv2s.push_back(uv2c);
		}
		colors.push_back(col); colors.push_back(col); colors.push_back(col);
	}

	void add_quad_facing(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Vector3 &d, const Vector3 &outward, const Color &col,
		const Vector2 &uva = Vector2(0, 0), const Vector2 &uvb = Vector2(1, 0), const Vector2 &uvc = Vector2(1, 1), const Vector2 &uvd = Vector2(0, 1),
		float mat_id = 0.0f, float detail_var = 0.0f)
	{
		add_tri_facing(a, b, c, outward, col, uva, uvb, uvc, mat_id, detail_var);
		add_tri_facing(a, c, d, outward, col, uva, uvc, uvd, mat_id, detail_var);
	}

	void add_quad_smooth(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Vector3 &d,
		const Vector3 &na, const Vector3 &nb, const Vector3 &nc, const Vector3 &nd,
		const Vector3 &outward, const Color &col,
		const Vector2 &uva = Vector2(0, 0), const Vector2 &uvb = Vector2(1, 0), const Vector2 &uvc = Vector2(1, 1), const Vector2 &uvd = Vector2(0, 1),
		float mat_id = 0.0f, float detail_var = 0.0f)
	{
		add_tri_smooth(a, b, c, na, nb, nc, outward, col, uva, uvb, uvc, mat_id, detail_var);
		add_tri_smooth(a, c, d, na, nc, nd, outward, col, uva, uvc, uvd, mat_id, detail_var);
	}

	void add_box(const Vector3 &center, const Vector3 &size, const Color &col, float mat_id = 0.0f, float detail_var = 0.0f)
	{
		Vector3 h = size * 0.5f;
		Vector3 p000 = center + Vector3(-h.x, -h.y, -h.z);
		Vector3 p100 = center + Vector3( h.x, -h.y, -h.z);
		Vector3 p101 = center + Vector3( h.x, -h.y,  h.z);
		Vector3 p001 = center + Vector3(-h.x, -h.y,  h.z);
		Vector3 p010 = center + Vector3(-h.x,  h.y, -h.z);
		Vector3 p110 = center + Vector3( h.x,  h.y, -h.z);
		Vector3 p111 = center + Vector3( h.x,  h.y,  h.z);
		Vector3 p011 = center + Vector3(-h.x,  h.y,  h.z);

		float sx = size.x, sy = size.y, sz = size.z;
		// Top (+Y) & Bottom (-Y)
		add_quad_facing(p010, p110, p111, p011, Vector3( 0,  1,  0), col,
			Vector2(0, 0), Vector2(sx, 0), Vector2(sx, sz), Vector2(0, sz), mat_id, detail_var);
		add_quad_facing(p000, p001, p101, p100, Vector3( 0, -1,  0), ShadeCol(col, 0.72f),
			Vector2(0, 0), Vector2(0, sz), Vector2(sx, sz), Vector2(sx, 0), mat_id, detail_var);
		// Front (+Z) & Back (-Z): v=0 at bottom, v=sy at top
		add_quad_facing(p001, p101, p111, p011, Vector3( 0,  0,  1), ShadeCol(col, 0.94f),
			Vector2(0, 0), Vector2(sx, 0), Vector2(sx, sy), Vector2(0, sy), mat_id, detail_var);
		add_quad_facing(p100, p000, p010, p110, Vector3( 0,  0, -1), ShadeCol(col, 0.90f),
			Vector2(0, 0), Vector2(sx, 0), Vector2(sx, sy), Vector2(0, sy), mat_id, detail_var);
		// Right (+X) & Left (-X): v=0 at bottom, v=sy at top
		add_quad_facing(p101, p100, p110, p111, Vector3( 1,  0,  0), ShadeCol(col, 0.96f),
			Vector2(0, 0), Vector2(sz, 0), Vector2(sz, sy), Vector2(0, sy), mat_id, detail_var);
		add_quad_facing(p000, p001, p011, p010, Vector3(-1,  0,  0), ShadeCol(col, 0.88f),
			Vector2(0, 0), Vector2(sz, 0), Vector2(sz, sy), Vector2(0, sy), mat_id, detail_var);
	}

	void add_pitched_roof(const Vector3 &center_base, float w, float d, float ridge_h, bool ridge_along_x, const Color &col,
		float mat_id = 2.0f, float detail_var = 0.0f, const Color *gable_col = nullptr, float gable_mat_id = 0.0f, float gable_detail = 0.0f)
	{
		float hw = w * 0.5f;
		float hd = d * 0.5f;
		Vector3 p00(center_base.x - hw, center_base.y, center_base.z - hd);
		Vector3 p10(center_base.x + hw, center_base.y, center_base.z - hd);
		Vector3 p11(center_base.x + hw, center_base.y, center_base.z + hd);
		Vector3 p01(center_base.x - hw, center_base.y, center_base.z + hd);
		Color gc = (gable_col != nullptr) ? *gable_col : ShadeCol(col, 0.82f);
		float gmat = (gable_col != nullptr) ? gable_mat_id : mat_id;
		float gdet = (gable_col != nullptr) ? gable_detail : detail_var;

		if (ridge_along_x) {
			float slope_len = std::sqrt(hd * hd + ridge_h * ridge_h);
			Vector3 r0(center_base.x - hw, center_base.y + ridge_h, center_base.z);
			Vector3 r1(center_base.x + hw, center_base.y + ridge_h, center_base.z);
			add_quad_facing(p00, p10, r1, r0, Vector3(0, 1, -1), col,
				Vector2(0, 0), Vector2(w, 0), Vector2(w, slope_len), Vector2(0, slope_len), mat_id, detail_var);
			add_quad_facing(p11, p01, r0, r1, Vector3(0, 1,  1), ShadeCol(col, 0.94f),
				Vector2(0, 0), Vector2(w, 0), Vector2(w, slope_len), Vector2(0, slope_len), mat_id, detail_var);
			add_tri_facing(p01, p00, r0, Vector3(-1, 0, 0), ShadeCol(gc, 0.90f),
				Vector2(0, 0), Vector2(d, 0), Vector2(hd, ridge_h), gmat, gdet);
			add_tri_facing(p10, p11, r1, Vector3( 1, 0, 0), ShadeCol(gc, 0.90f),
				Vector2(0, 0), Vector2(d, 0), Vector2(hd, ridge_h), gmat, gdet);
		} else {
			float slope_len = std::sqrt(hw * hw + ridge_h * ridge_h);
			Vector3 r0(center_base.x, center_base.y + ridge_h, center_base.z - hd);
			Vector3 r1(center_base.x, center_base.y + ridge_h, center_base.z + hd);
			add_quad_facing(p00, r0, r1, p01, Vector3(-1, 1, 0), col,
				Vector2(0, 0), Vector2(slope_len, 0), Vector2(slope_len, d), Vector2(0, d), mat_id, detail_var);
			add_quad_facing(r0, p10, p11, r1, Vector3( 1, 1, 0), ShadeCol(col, 0.94f),
				Vector2(0, 0), Vector2(slope_len, 0), Vector2(slope_len, d), Vector2(0, d), mat_id, detail_var);
			add_tri_facing(p00, p10, r0, Vector3(0, 0, -1), ShadeCol(gc, 0.90f),
				Vector2(0, 0), Vector2(w, 0), Vector2(hw, ridge_h), gmat, gdet);
			add_tri_facing(p11, p01, r1, Vector3(0, 0,  1), ShadeCol(gc, 0.90f),
				Vector2(0, 0), Vector2(w, 0), Vector2(hw, ridge_h), gmat, gdet);
		}
	}

	void add_prism_cone(const Vector3 &center_base, float radius_b, float radius_t, float height, int sides, const Color &col,
		float mat_id = 0.0f, float detail_var = 0.0f, float rot_offset = 0.0f)
	{
		bool smooth = (sides >= 6);
		int segs = smooth ? std::max(sides, 12) : std::max(sides, 3);
		float circ = 2.0f * kPi * std::max(radius_b, 0.05f);
		float slope_y = (radius_b - radius_t) / std::max(height, 0.01f);
		for (int i = 0; i < segs; i++) {
			float f0 = static_cast<float>(i) / static_cast<float>(segs);
			float f1 = static_cast<float>(i + 1) / static_cast<float>(segs);
			float a0 = rot_offset + 2.0f * kPi * f0;
			float a1 = rot_offset + 2.0f * kPi * f1;
			float c0 = std::cos(a0), s0 = std::sin(a0);
			float c1 = std::cos(a1), s1 = std::sin(a1);
			Vector3 b0(center_base.x + c0 * radius_b, center_base.y, center_base.z + s0 * radius_b);
			Vector3 b1(center_base.x + c1 * radius_b, center_base.y, center_base.z + s1 * radius_b);
			Vector3 out((c0 + c1) * 0.5f, 0.35f, (s0 + s1) * 0.5f);
			Vector3 n0 = Vector3(c0, slope_y, s0).normalized();
			Vector3 n1 = Vector3(c1, slope_y, s1).normalized();
			if (radius_t <= 0.002f) {
				Vector3 tip(center_base.x, center_base.y + height, center_base.z);
				if (smooth) {
					Vector3 nt = (n0 + n1 + Vector3(0.0f, 0.8f, 0.0f)).normalized();
					add_tri_smooth(b0, b1, tip, n0, n1, nt, out, col,
						Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2((f0 + f1) * 0.5f * circ, height), mat_id, detail_var);
				} else {
					add_tri_facing(b0, b1, tip, out, col,
						Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2((f0 + f1) * 0.5f * circ, height), mat_id, detail_var);
				}
			} else {
				Vector3 t0(center_base.x + c0 * radius_t, center_base.y + height, center_base.z + s0 * radius_t);
				Vector3 t1(center_base.x + c1 * radius_t, center_base.y + height, center_base.z + s1 * radius_t);
				if (smooth) {
					add_quad_smooth(b0, b1, t1, t0, n0, n1, n1, n0, out, col,
						Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2(f1 * circ, height), Vector2(f0 * circ, height), mat_id, detail_var);
				} else {
					add_quad_facing(b0, b1, t1, t0, out, col,
						Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2(f1 * circ, height), Vector2(f0 * circ, height), mat_id, detail_var);
				}
				Vector3 top_c(center_base.x, center_base.y + height, center_base.z);
				add_tri_facing(top_c, t1, t0, Vector3(0, 1, 0), ShadeCol(col, 1.04f),
					Vector2(0.5f, 0.5f), Vector2(0.5f + c1 * 0.5f, 0.5f + s1 * 0.5f), Vector2(0.5f + c0 * 0.5f, 0.5f + s0 * 0.5f), mat_id, detail_var);
			}
		}
	}

	void add_foliage_cluster(const Vector3 &center, float rx, float ry, float rz, int sides, const Color &col,
		float mat_id = 3.0f, float detail_var = 0.0f, float rot_offset = 0.0f)
	{
		// Smooth organic 3-ring oblate spheroid canopy (dark underside -> sunlit crown top)
		int segs = std::max(sides, 12);
		float r_bot = 0.65f, r_mid = 1.0f, r_top = 0.68f;
		float y_bot = -0.68f * ry, y_lo = -0.18f * ry, y_hi = 0.34f * ry, y_tip = ry;
		Vector3 bot_c(center.x, center.y - ry * 0.85f, center.z);
		Vector3 top_c(center.x, center.y + y_tip, center.z);
		float inv_rx = 1.0f / std::max(rx, 0.01f);
		float inv_ry = 1.0f / std::max(ry, 0.01f);
		float inv_rz = 1.0f / std::max(rz, 0.01f);
		auto smooth_n = [&](const Vector3 &p) -> Vector3 {
			Vector3 d = p - center;
			return Vector3(d.x * inv_rx, d.y * inv_ry, d.z * inv_rz).normalized();
		};
		Vector3 n_bot(0.0f, -1.0f, 0.0f);
		Vector3 n_top(0.0f,  1.0f, 0.0f);

		for (int i = 0; i < segs; i++) {
			float a0 = rot_offset + (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(segs);
			float a1 = rot_offset + (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(segs);
			float c0 = std::cos(a0), s0 = std::sin(a0);
			float c1 = std::cos(a1), s1 = std::sin(a1);
			float rm0 = (static_cast<float>(i % 2) * 0.10f + 0.95f);
			float rm1 = (static_cast<float>((i + 1) % 2) * 0.10f + 0.95f);
			Vector3 b0(center.x + c0 * rx * r_bot, center.y + y_bot, center.z + s0 * rz * r_bot);
			Vector3 b1(center.x + c1 * rx * r_bot, center.y + y_bot, center.z + s1 * rz * r_bot);
			Vector3 m0(center.x + c0 * rx * r_mid * rm0, center.y + y_lo, center.z + s0 * rz * r_mid * rm0);
			Vector3 m1(center.x + c1 * rx * r_mid * rm1, center.y + y_lo, center.z + s1 * rz * r_mid * rm1);
			Vector3 t0(center.x + c0 * rx * r_top, center.y + y_hi, center.z + s0 * rz * r_top);
			Vector3 t1(center.x + c1 * rx * r_top, center.y + y_hi, center.z + s1 * rz * r_top);

			Vector3 nb0 = smooth_n(b0), nb1 = smooth_n(b1);
			Vector3 nm0 = smooth_n(m0), nm1 = smooth_n(m1);
			Vector3 nt0 = smooth_n(t0), nt1 = smooth_n(t1);

			Vector3 out_m((c0 + c1) * 0.5f, 0.12f, (s0 + s1) * 0.5f);
			Vector3 out_t((c0 + c1) * 0.5f, 0.72f, (s0 + s1) * 0.5f);

			add_tri_smooth(bot_c, b0, b1, n_bot, nb0, nb1, Vector3(0, -1, 0), ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(0.3f, 0), Vector2(0.3f, 0.3f), mat_id, detail_var);
			add_quad_smooth(b0, b1, m1, m0, nb0, nb1, nm1, nm0, Vector3(out_m.x, -0.35f, out_m.z), ShadeCol(col, 0.85f), Vector2(0, 0), Vector2(0.4f, 0), Vector2(0.4f, 0.3f), Vector2(0, 0.3f), mat_id, detail_var);
			add_quad_smooth(m0, m1, t1, t0, nm0, nm1, nt1, nt0, out_m, col, Vector2(0, 0.3f), Vector2(0.4f, 0.3f), Vector2(0.4f, 0.7f), Vector2(0, 0.7f), mat_id, detail_var);
			add_tri_smooth(t0, t1, top_c, nt0, nt1, n_top, out_t, ShadeCol(col, 1.12f), Vector2(0, 0.7f), Vector2(0.4f, 0.7f), Vector2(0.2f, 1.0f), mat_id, detail_var);
		}
	}

	void add_beam(const Vector3 &p0, const Vector3 &p1, float width, float thickness, const Color &col,
		float mat_id = 5.0f, float detail_var = 0.0f)
	{
		Vector3 delta = p1 - p0;
		float len = delta.length();
		if (len < 1e-4f) return;
		Vector3 dir = delta / len;
		Vector3 side = dir.cross(Vector3(0, 1, 0));
		if (side.length() < 1e-4f) side = Vector3(1, 0, 0);
		side.normalize();
		Vector3 up = side.cross(dir).normalized();
		Vector3 hs = side * (width * 0.5f);
		Vector3 hu = up * thickness;

		Vector3 a0 = p0 - hs;
		Vector3 b0 = p0 + hs;
		Vector3 a1 = p1 - hs;
		Vector3 b1 = p1 + hs;

		Vector3 a0t = a0 + hu;
		Vector3 b0t = b0 + hu;
		Vector3 a1t = a1 + hu;
		Vector3 b1t = b1 + hu;

		add_quad_facing(a0t, b0t, b1t, a1t, up, col,
			Vector2(0, 0), Vector2(width, 0), Vector2(width, len), Vector2(0, len), mat_id, detail_var);
		add_quad_facing(a0, a0t, a1t, a1, -side, ShadeCol(col, 0.88f),
			Vector2(0, 0), Vector2(0, thickness), Vector2(len, thickness), Vector2(len, 0), mat_id, detail_var);
		add_quad_facing(b0t, b0, b1, b1t, side, ShadeCol(col, 0.92f),
			Vector2(0, thickness), Vector2(0, 0), Vector2(len, 0), Vector2(len, thickness), mat_id, detail_var);
		add_quad_facing(a0, b0, b0t, a0t, -dir, ShadeCol(col, 0.82f),
			Vector2(0, 0), Vector2(width, 0), Vector2(width, thickness), Vector2(0, thickness), mat_id, detail_var);
		add_quad_facing(b1, a1, a1t, b1t, dir, ShadeCol(col, 0.82f),
			Vector2(0, 0), Vector2(width, 0), Vector2(width, thickness), Vector2(0, thickness), mat_id, detail_var);
	}

	void add_wheel_axle(const Vector3 &center, float track_w, float radius, float tire_w,
		const Color &tire_col, const Color &hub_col, float tire_mat = 3.0f, float hub_mat = 1.0f)
	{
		// Axle bar
		add_box(center, Vector3(track_w, radius * 0.35f, radius * 0.35f), hub_col, hub_mat, 0.0f);
		// Left & Right 14-sided smooth wheels perpendicular to X
		const int sides = 14;
		float half_w = track_w * 0.5f;
		for (int side_sign = -1; side_sign <= 1; side_sign += 2) {
			float x_in = static_cast<float>(side_sign) * (half_w - tire_w);
			float x_out = static_cast<float>(side_sign) * half_w;
			Vector3 hub_out(center.x + x_out, center.y, center.z);
			Vector3 hub_in(center.x + x_in, center.y, center.z);
			Vector3 cap_n(static_cast<float>(side_sign), 0.0f, 0.0f);

			for (int i = 0; i < sides; i++) {
				float a0 = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(sides);
				float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(sides);
				float ca0 = std::cos(a0), sa0 = std::sin(a0);
				float ca1 = std::cos(a1), sa1 = std::sin(a1);
				float cy0 = ca0 * radius, cz0 = sa0 * radius;
				float cy1 = ca1 * radius, cz1 = sa1 * radius;

				Vector3 o0(center.x + x_out, center.y + cy0, center.z + cz0);
				Vector3 o1(center.x + x_out, center.y + cy1, center.z + cz1);
				Vector3 i0(center.x + x_in, center.y + cy0, center.z + cz0);
				Vector3 i1(center.x + x_in, center.y + cy1, center.z + cz1);
				Vector3 rn0(0.0f, ca0, sa0);
				Vector3 rn1(0.0f, ca1, sa1);
				Vector3 rad_out(0.0f, ca0 + ca1, sa0 + sa1);

				add_quad_smooth(o0, o1, i1, i0, rn0, rn1, rn1, rn0, rad_out, tire_col, Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, tire_w), Vector2(0, tire_w), tire_mat, 0.0f);
				// Outer rim / hubcap
				Vector3 h0(center.x + x_out + cap_n.x * 0.002f, center.y + cy0 * 0.58f, center.z + cz0 * 0.58f);
				Vector3 h1(center.x + x_out + cap_n.x * 0.002f, center.y + cy1 * 0.58f, center.z + cz1 * 0.58f);
				add_quad_facing(o0, o1, h1, h0, cap_n, ShadeCol(tire_col, 0.85f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0.1f, 0.1f), Vector2(0, 0.1f), tire_mat, 0.0f);
				add_tri_facing(hub_out + cap_n * 0.003f, h0, h1, cap_n, hub_col, Vector2(0.5f, 0.5f), Vector2(0, 0), Vector2(1, 0), hub_mat, 0.0f);
				add_tri_facing(hub_in, i0, i1, -cap_n, ShadeCol(tire_col, 0.7f), Vector2(0, 0), Vector2(0.1f, 0), Vector2(0, 0.1f), tire_mat, 0.0f);
			}
		}
	}

	void add_tapered_wing(float z_root_f, float z_root_b, float x_tip, float z_tip_f, float z_tip_b, float y_root, float y_tip, float thick_root, float thick_tip, const Color &col, float mat_id = 0.0f)
	{
		for (int side = -1; side <= 1; side += 2) {
			float xs = static_cast<float>(side) * x_tip;
			float x0 = static_cast<float>(side) * 0.05f;
			Vector3 rft(x0, y_root + thick_root * 0.5f, z_root_f);
			Vector3 rbt(x0, y_root + thick_root * 0.5f, z_root_b);
			Vector3 tft(xs, y_tip + thick_tip * 0.5f, z_tip_f);
			Vector3 tbt(xs, y_tip + thick_tip * 0.5f, z_tip_b);
			Vector3 rfb(x0, y_root - thick_root * 0.5f, z_root_f);
			Vector3 rbb(x0, y_root - thick_root * 0.5f, z_root_b);
			Vector3 tfb(xs, y_tip - thick_tip * 0.5f, z_tip_f);
			Vector3 tbb(xs, y_tip - thick_tip * 0.5f, z_tip_b);

			add_quad_facing(rft, rbt, tbt, tft, Vector3(0, 1, 0), col, Vector2(0, 0), Vector2(0, 0.25f), Vector2(0.5f, 0.25f), Vector2(0.5f, 0), mat_id, 0.0f);
			add_quad_facing(rfb, tfb, tbb, rbb, Vector3(0, -1, 0), ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(0.5f, 0), Vector2(0.5f, 0.25f), Vector2(0, 0.25f), mat_id, 0.0f);
			add_quad_facing(rft, tft, tfb, rfb, Vector3(0, 0, -1), ShadeCol(col, 0.90f), Vector2(0, 0), Vector2(0.5f, 0), Vector2(0.5f, 0.05f), Vector2(0, 0.05f), mat_id, 0.0f);
			add_quad_facing(rbt, rbb, tbb, tbt, Vector3(0, 0, 1), ShadeCol(col, 0.85f), Vector2(0, 0), Vector2(0, 0.05f), Vector2(0.5f, 0.05f), Vector2(0.5f, 0), mat_id, 0.0f);
			add_quad_facing(tft, tbt, tbb, tfb, Vector3(static_cast<float>(side), 0, 0), ShadeCol(col, 0.88f), Vector2(0, 0), Vector2(0.15f, 0), Vector2(0.15f, 0.05f), Vector2(0, 0.05f), mat_id, 0.0f);
		}
	}

	void add_cylinder_h(const Vector3 &p0, const Vector3 &p1, float radius, int sides,
		const Color &side_col, float side_mat = 4.0f, float side_det = 0.2f,
		const Color *cap_col = nullptr, float cap_mat = 4.0f, float cap_det = 0.7f)
	{
		Vector3 axis = p1 - p0;
		float len = axis.length();
		if (len < 1e-5f) return;
		Vector3 dir = axis / len;
		Vector3 ref = (std::abs(dir.y) > 0.9f) ? Vector3(1, 0, 0) : Vector3(0, 1, 0);
		Vector3 u_ax = dir.cross(ref).normalized();
		Vector3 v_ax = u_ax.cross(dir).normalized();

		Color cc = (cap_col != nullptr) ? *cap_col : ShadeCol(side_col, 0.92f);
		float cm = (cap_col != nullptr) ? cap_mat : side_mat;
		float cd = (cap_col != nullptr) ? cap_det : side_det;
		int segs = std::max(sides, 12);
		float circ = 2.0f * kPi * radius;

		for (int i = 0; i < segs; i++) {
			float f0 = static_cast<float>(i) / static_cast<float>(segs);
			float f1 = static_cast<float>(i + 1) / static_cast<float>(segs);
			float a0 = 2.0f * kPi * f0;
			float a1 = 2.0f * kPi * f1;
			Vector3 r0 = u_ax * (std::cos(a0) * radius) + v_ax * (std::sin(a0) * radius);
			Vector3 r1 = u_ax * (std::cos(a1) * radius) + v_ax * (std::sin(a1) * radius);
			Vector3 n0 = r0.normalized();
			Vector3 n1 = r1.normalized();
			Vector3 out = (n0 + n1).normalized();
			add_quad_smooth(p0 + r0, p0 + r1, p1 + r1, p1 + r0, n0, n1, n1, n0, out, side_col,
				Vector2(f0 * circ, 0), Vector2(f1 * circ, 0), Vector2(f1 * circ, len), Vector2(f0 * circ, len), side_mat, side_det);
			add_tri_facing(p0, p0 + r1, p0 + r0, -dir, ShadeCol(cc, 0.90f),
				Vector2(0.5f, 0.5f), Vector2(0.5f + std::cos(a1) * 0.4f, 0.5f + std::sin(a1) * 0.4f), Vector2(0.5f + std::cos(a0) * 0.4f, 0.5f + std::sin(a0) * 0.4f), cm, cd);
			add_tri_facing(p1, p1 + r0, p1 + r1,  dir, cc,
				Vector2(0.5f, 0.5f), Vector2(0.5f + std::cos(a0) * 0.4f, 0.5f + std::sin(a0) * 0.4f), Vector2(0.5f + std::cos(a1) * 0.4f, 0.5f + std::sin(a1) * 0.4f), cm, cd);
		}
	}

	void add_sphere_tank(const Vector3 &center, float rx, float ry, float rz, int sides,
		const Color &col, float mat_id = 5.0f, float detail_var = 0.8f)
	{
		const int rings = 7;
		int segs = std::max(sides, 14);
		for (int r = 0; r < rings; r++) {
			float p0 = -0.5f * kPi + kPi * static_cast<float>(r) / static_cast<float>(rings);
			float p1 = -0.5f * kPi + kPi * static_cast<float>(r + 1) / static_cast<float>(rings);
			float cp0 = std::cos(p0), sp0 = std::sin(p0);
			float cp1 = std::cos(p1), sp1 = std::sin(p1);
			for (int s = 0; s < segs; s++) {
				float f0 = static_cast<float>(s) / static_cast<float>(segs);
				float f1 = static_cast<float>(s + 1) / static_cast<float>(segs);
				float a0 = 2.0f * kPi * f0;
				float a1 = 2.0f * kPi * f1;
				float ca0 = std::cos(a0), sa0 = std::sin(a0);
				float ca1 = std::cos(a1), sa1 = std::sin(a1);

				Vector3 n00(cp0 * ca0, sp0, cp0 * sa0);
				Vector3 n10(cp0 * ca1, sp0, cp0 * sa1);
				Vector3 n11(cp1 * ca1, sp1, cp1 * sa1);
				Vector3 n01(cp1 * ca0, sp1, cp1 * sa0);

				Vector3 v00 = center + Vector3(n00.x * rx, n00.y * ry, n00.z * rz);
				Vector3 v10 = center + Vector3(n10.x * rx, n10.y * ry, n10.z * rz);
				Vector3 v11 = center + Vector3(n11.x * rx, n11.y * ry, n11.z * rz);
				Vector3 v01 = center + Vector3(n01.x * rx, n01.y * ry, n01.z * rz);
				Vector3 mid_out = (n00 + n10 + n11 + n01).normalized();

				float v_t0 = static_cast<float>(r) / static_cast<float>(rings);
				float v_t1 = static_cast<float>(r + 1) / static_cast<float>(rings);
				if (r > 0) {
					add_tri_smooth(v00, v10, v11, n00, n10, n11, mid_out, col, Vector2(f0, v_t0), Vector2(f1, v_t0), Vector2(f1, v_t1), mat_id, detail_var);
				}
				if (r < rings - 1) {
					add_tri_smooth(v00, v11, v01, n00, n11, n01, mid_out, col, Vector2(f0, v_t0), Vector2(f1, v_t1), Vector2(f0, v_t1), mat_id, detail_var);
				}
			}
		}
	}

	Ref<ArrayMesh> build_mesh() const
	{
		Ref<ArrayMesh> mesh;
		if (verts.empty()) return mesh;
		int64_t n = static_cast<int64_t>(verts.size());
		PackedVector3Array p_verts;
		PackedVector3Array p_norms;
		PackedColorArray p_colors;
		PackedVector2Array p_uvs;
		PackedVector2Array p_uv2s;
		p_verts.resize(n);
		p_norms.resize(n);
		p_colors.resize(n);
		p_uvs.resize(n);
		p_uv2s.resize(n);
		std::memcpy(p_verts.ptrw(), verts.data(), static_cast<size_t>(n) * sizeof(Vector3));
		std::memcpy(p_norms.ptrw(), norms.data(), static_cast<size_t>(n) * sizeof(Vector3));
		std::memcpy(p_colors.ptrw(), colors.data(), static_cast<size_t>(n) * sizeof(Color));
		std::memcpy(p_uvs.ptrw(), uvs.data(), static_cast<size_t>(n) * sizeof(Vector2));
		std::memcpy(p_uv2s.ptrw(), uv2s.data(), static_cast<size_t>(n) * sizeof(Vector2));

		mesh.instantiate();
		Array arrays;
		arrays.resize(Mesh::ARRAY_MAX);
		arrays[Mesh::ARRAY_VERTEX] = p_verts;
		arrays[Mesh::ARRAY_NORMAL] = p_norms;
		arrays[Mesh::ARRAY_COLOR] = p_colors;
		arrays[Mesh::ARRAY_TEX_UV] = p_uvs;
		arrays[Mesh::ARRAY_TEX_UV2] = p_uv2s;
		mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
		return mesh;
	}
};

float BilinearHeight(const Godot3DTileData &td, float u, float v, bool use_foundation = true)
{
	float hn = static_cast<float>(use_foundation ? td.f_n : td.corner_n) * OpenTTDWorld3D::HEIGHT_SCALE;
	float hw = static_cast<float>(use_foundation ? td.f_w : td.corner_w) * OpenTTDWorld3D::HEIGHT_SCALE;
	float he = static_cast<float>(use_foundation ? td.f_e : td.corner_e) * OpenTTDWorld3D::HEIGHT_SCALE;
	float hs = static_cast<float>(use_foundation ? td.f_s : td.corner_s) * OpenTTDWorld3D::HEIGHT_SCALE;
	float h0 = hn * (1.0f - u) + hw * u;
	float h1 = he * (1.0f - u) + hs * u;
	return h0 * (1.0f - v) + h1 * v;
}

// Exact height matching the terrain triangulation split in RebuildChunk so tracks/roads hug sloped & creased tiles seamlessly.
float TerrainSurfaceHeight(const Godot3DTileData &td, float u, float v, bool use_foundation = true)
{
	float cu = std::clamp(u, 0.0f, 1.0f);
	float cv = std::clamp(v, 0.0f, 1.0f);
	float hn = static_cast<float>(use_foundation ? td.f_n : td.corner_n) * OpenTTDWorld3D::HEIGHT_SCALE;
	float hw = static_cast<float>(use_foundation ? td.f_w : td.corner_w) * OpenTTDWorld3D::HEIGHT_SCALE;
	float he = static_cast<float>(use_foundation ? td.f_e : td.corner_e) * OpenTTDWorld3D::HEIGHT_SCALE;
	float hs = static_cast<float>(use_foundation ? td.f_s : td.corner_s) * OpenTTDWorld3D::HEIGHT_SCALE;

	if (std::abs(hn - hs) < std::abs(hw - he)) {
		// Split along A(0,0) - C(1,1): tri(A,B,C) for cu >= cv, tri(A,C,D) for cu < cv
		if (cu >= cv) {
			return hn + cu * (hw - hn) + cv * (hs - hw);
		}
		return hn + cu * (hs - he) + cv * (he - hn);
	} else {
		// Split along B(1,0) - D(0,1): tri(A,B,D) for cu + cv <= 1, tri(B,C,D) otherwise
		if (cu + cv <= 1.0f) {
			return hn + cu * (hw - hn) + cv * (he - hn);
		}
		return hs + (1.0f - cu) * (he - hs) + (1.0f - cv) * (hw - hs);
	}
}

constexpr float kWaterSurfaceOffset = -0.09f; // Water sits slightly below surrounding land corners
constexpr float kWaterBedOffset     = -0.22f; // Submerged riverbed / seabed (0.13 below water)

bool IsWaterSurfaceTile(const Godot3DTileData &td)
{
	if (td.tile_class == Godot3DTileClass::Water || td.tile_class == Godot3DTileClass::Coast) return true;
	if (td.tile_class == Godot3DTileClass::Industry && td.extra_id == 5) return true;
	if (td.tile_class == Godot3DTileClass::Depot && td.water_kind == 3) return true;
	if (td.tile_class == Godot3DTileClass::Station &&
	    (td.station_kind == Godot3DStationKind::Buoy || td.station_kind == Godot3DStationKind::Dock)) {
		return true;
	}
	return false;
}

bool HasRecessedWaterBed(const Godot3DTileData &td)
{
	if (td.tile_class == Godot3DTileClass::Water) return true;
	if (td.tile_class == Godot3DTileClass::Industry && td.extra_id == 5) return true;
	if (td.tile_class == Godot3DTileClass::Depot && td.water_kind == 3) return true;
	if (td.tile_class == Godot3DTileClass::Station) {
		if (td.station_kind == Godot3DStationKind::Buoy) return true;
		if (td.station_kind == Godot3DStationKind::Dock) {
			return (td.corner_n == td.corner_w && td.corner_n == td.corner_e && td.corner_n == td.corner_s);
		}
	}
	return false;
}

void GetCoastCornerHeights(const Godot3DTileData &td, float &ca, float &cb, float &cc, float &cd)
{
	uint8_t min_c = std::min({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
	auto eval_c = [min_c](uint8_t c) -> float {
		float h = static_cast<float>(c) * OpenTTDWorld3D::HEIGHT_SCALE;
		return (c == min_c) ? (h + kWaterBedOffset) : h;
	};
	ca = eval_c(td.corner_n);
	cb = eval_c(td.corner_w);
	cc = eval_c(td.corner_s);
	cd = eval_c(td.corner_e);
}

void GetWaterCornerHeights(const Godot3DTileData &td, float &wa, float &wb, float &wc_y, float &wd)
{
	if (td.tile_class == Godot3DTileClass::Coast ||
	    (td.tile_class == Godot3DTileClass::Station && td.station_kind == Godot3DStationKind::Dock)) {
		float wy = static_cast<float>(std::min({td.corner_n, td.corner_w, td.corner_e, td.corner_s})) * OpenTTDWorld3D::HEIGHT_SCALE + kWaterSurfaceOffset;
		wa = wy;
		wb = wy;
		wc_y = wy;
		wd = wy;
		return;
	}
	wa = static_cast<float>(td.corner_n) * OpenTTDWorld3D::HEIGHT_SCALE + kWaterSurfaceOffset;
	wb = static_cast<float>(td.corner_w) * OpenTTDWorld3D::HEIGHT_SCALE + kWaterSurfaceOffset;
	wc_y = static_cast<float>(td.corner_s) * OpenTTDWorld3D::HEIGHT_SCALE + kWaterSurfaceOffset;
	wd = static_cast<float>(td.corner_e) * OpenTTDWorld3D::HEIGHT_SCALE + kWaterSurfaceOffset;
}

void ComputeWaterTileNormalAndFlow(const Godot3DTileData &td, Vector3 &out_norm, Vector2 &out_flow)
{
	float wa = 0.0f, wb = 0.0f, wc_y = 0.0f, wd = 0.0f;
	GetWaterCornerHeights(td, wa, wb, wc_y, wd);
	float dh_dx = ((wb - wa) + (wc_y - wd)) * 0.5f;
	float dh_dz = ((wd - wa) + (wc_y - wb)) * 0.5f;
	out_norm = Vector3(-dh_dx, 1.0f, -dh_dz).normalized();

	Vector2 flow(-dh_dx / OpenTTDWorld3D::HEIGHT_SCALE, -dh_dz / OpenTTDWorld3D::HEIGHT_SCALE);
	if (td.tile_class == Godot3DTileClass::Water && td.water_kind == 2) {
		flow *= 0.45f; // Ship lock sluice current
	}
	float flen = flow.length();
	if (flen > 1.5f) flow *= (1.5f / flen);
	out_flow = flow;
}

Color ComputeGroundColor(const Godot3DTileData &td, Godot3DClimate climate, int tx, int ty)
{
	(void)tx;
	(void)ty;
	// Smooth continuous colors (macro variation happens seamlessly in world space inside the terrain shader)
	if (td.ground_kind == 4) { // Snow (kept <0.85 linear to preserve sun relief & rock contrast)
		return Color(0.74f, 0.80f, 0.88f, 1.0f);
	}
	if (td.ground_kind == 5) { // Desert
		return Color(0.80f, 0.65f, 0.36f, 1.0f);
	}
	if (td.ground_kind == 2) { // Rocks
		return Color(0.41f, 0.39f, 0.36f, 1.0f);
	}
	if (td.ground_kind == 3) { // Farm fields
		static const Color kFields[5] = {
			Color(0.38f, 0.58f, 0.17f, 1.0f),
			Color(0.76f, 0.62f, 0.20f, 1.0f),
			Color(0.36f, 0.25f, 0.15f, 1.0f),
			Color(0.26f, 0.50f, 0.18f, 1.0f),
			Color(0.62f, 0.50f, 0.21f, 1.0f),
		};
		return kFields[td.ground_density % 5];
	}
	if (td.ground_kind == 1) { // Rough earth / heathland
		if (climate == Godot3DClimate::Tropic) return Color(0.22f, 0.43f, 0.16f, 1.0f);
		return Color(0.32f, 0.43f, 0.20f, 1.0f);
	}

	switch (climate) {
		case Godot3DClimate::Arctic:
			return Color(0.24f, 0.45f, 0.21f, 1.0f);
		case Godot3DClimate::Tropic:
			return Color(0.20f, 0.48f, 0.16f, 1.0f);
		case Godot3DClimate::Toyland:
			return Color(0.35f, 0.68f, 0.32f, 1.0f);
		case Godot3DClimate::Temperate:
		default:
			return Color(0.25f, 0.51f, 0.19f, 1.0f);
	}
}

void AddExtrudedRibbon(
	MeshData &m,
	const std::vector<Vector3> &pts,
	const std::vector<Vector3> &sides,
	float w_bot, float w_top,
	float y_lo, float y_hi,
	const Color &top_col, const Color &side_col,
	float mat_id, float detail_var,
	bool cap_start = false, bool cap_end = false)
{
	if (pts.size() < 2 || pts.size() != sides.size()) return;
	size_t segs = pts.size() - 1;
	float acc = 0.0f;

	for (size_t i = 0; i < segs; i++) {
		const Vector3 &p0 = pts[i];
		const Vector3 &p1 = pts[i + 1];
		Vector3 delta = p1 - p0;
		float len = delta.length();
		if (len < 1e-5f) continue;

		Vector3 seg_dir = delta / len;
		const Vector3 &s0 = sides[i];
		const Vector3 &s1 = sides[i + 1];
		Vector3 s_avg = s0 + s1;
		Vector3 seg_side = (s_avg.length_squared() > 1e-6f) ? s_avg.normalized() : s0;
		Vector3 up = seg_side.cross(seg_dir);
		if (up.length_squared() < 1e-6f) up = Vector3(0.0f, 1.0f, 0.0f);
		else up.normalize();
		if (up.y < 0.0f) up = -up;

		Vector3 a0t = p0 - s0 * w_top + Vector3(0, y_hi, 0);
		Vector3 b0t = p0 + s0 * w_top + Vector3(0, y_hi, 0);
		Vector3 b1t = p1 + s1 * w_top + Vector3(0, y_hi, 0);
		Vector3 a1t = p1 - s1 * w_top + Vector3(0, y_hi, 0);

		Vector3 a0 = p0 - s0 * w_bot + Vector3(0, y_lo, 0);
		Vector3 b0 = p0 + s0 * w_bot + Vector3(0, y_lo, 0);
		Vector3 b1 = p1 + s1 * w_bot + Vector3(0, y_lo, 0);
		Vector3 a1 = p1 - s1 * w_bot + Vector3(0, y_lo, 0);

		float tw = w_top * 2.0f;
		float h = std::max(0.005f, y_hi - y_lo);
		m.add_quad_facing(a0t, b0t, b1t, a1t, up, top_col,
			Vector2(0.0f, acc), Vector2(tw, acc), Vector2(tw, acc + len), Vector2(0.0f, acc + len), mat_id, detail_var);
		m.add_quad_facing(a0, a0t, a1t, a1, -seg_side, ShadeCol(side_col, 0.90f),
			Vector2(acc, 0.0f), Vector2(acc, h), Vector2(acc + len, h), Vector2(acc + len, 0.0f), mat_id, detail_var);
		m.add_quad_facing(b0t, b0, b1, b1t, seg_side, ShadeCol(side_col, 0.95f),
			Vector2(acc, h), Vector2(acc, 0.0f), Vector2(acc + len, 0.0f), Vector2(acc + len, h), mat_id, detail_var);

		if (cap_start && i == 0) {
			m.add_quad_facing(a0, b0, b0t, a0t, -seg_dir, ShadeCol(side_col, 0.82f),
				Vector2(0, 0), Vector2(tw, 0), Vector2(tw, h), Vector2(0, h), mat_id, detail_var);
		}
		if (cap_end && i + 1 == segs) {
			m.add_quad_facing(b1, a1, a1t, b1t, seg_dir, ShadeCol(side_col, 0.82f),
				Vector2(0, 0), Vector2(tw, 0), Vector2(tw, h), Vector2(0, h), mat_id, detail_var);
		}
		acc += len;
	}
}

void EmitRailAlongPolyline(
	MeshData &terrain,
	MeshData &buildings,
	const std::vector<Vector3> &pts,
	const std::vector<Vector3> &sides,
	uint8_t rail_type,
	bool on_bridge,
	bool cap_start,
	bool cap_end,
	bool emit_catenary_mast,
	float mast_side_sign,
	float y_micro_offset)
{
	if (pts.size() < 2 || pts.size() != sides.size()) return;

	std::vector<Vector3> base_pts = pts;
	if (std::abs(y_micro_offset) > 1e-6f) {
		for (Vector3 &p : base_pts) p.y += y_micro_offset;
	}

	Color ballast_col(0.39f, 0.37f, 0.34f, 1.0f);
	Color rail_col(0.78f, 0.80f, 0.85f, 1.0f);
	Color sleeper_col(0.30f, 0.20f, 0.13f, 1.0f);
	if (rail_type == 2) {
		ballast_col = Color(0.58f, 0.60f, 0.64f, 1.0f);
		rail_col = Color(0.80f, 0.82f, 0.86f, 1.0f);
	} else if (rail_type == 3) {
		ballast_col = Color(0.24f, 0.27f, 0.32f, 1.0f);
		rail_col = Color(0.22f, 0.85f, 0.98f, 1.0f);
	}

	if (rail_type <= 1) {
		float b_wbot = on_bridge ? 0.175f : 0.215f;
		float b_wtop = 0.165f;
		float b_ylo = on_bridge ? -0.002f : -0.025f;
		float b_yhi = 0.032f;
		AddExtrudedRibbon(terrain, base_pts, sides, b_wbot, b_wtop, b_ylo, b_yhi,
			ballast_col, ShadeCol(ballast_col, 0.88f), 7.0f, 1.0f, cap_start, cap_end);

		// Compute total arc length for uniformly spaced sleepers perpendicular to spline
		float total_len = 0.0f;
		std::vector<float> cum_len(base_pts.size(), 0.0f);
		for (size_t i = 0; i + 1 < base_pts.size(); i++) {
			total_len += base_pts[i].distance_to(base_pts[i + 1]);
			cum_len[i + 1] = total_len;
		}
		int sleeper_cnt = std::max(2, static_cast<int>(std::lround(total_len * 6.0f)));
		for (int s = 0; s < sleeper_cnt; s++) {
			float target = ((static_cast<float>(s) + 0.5f) / static_cast<float>(sleeper_cnt)) * total_len;
			size_t seg = 0;
			while (seg + 1 < cum_len.size() && cum_len[seg + 1] < target) seg++;
			if (seg + 1 >= base_pts.size()) seg = base_pts.size() - 2;
			float seg_l = cum_len[seg + 1] - cum_len[seg];
			float f = (seg_l > 1e-5f) ? std::clamp((target - cum_len[seg]) / seg_l, 0.0f, 1.0f) : 0.5f;
			Vector3 sc = base_pts[seg].lerp(base_pts[seg + 1], f) + Vector3(0, 0.029f, 0);
			Vector3 ss = sides[seg].lerp(sides[seg + 1], f);
			ss.y = 0.0f;
			if (ss.length_squared() > 1e-6f) ss.normalize();
			else ss = sides[seg];
			terrain.add_beam(sc - ss * 0.145f, sc + ss * 0.145f, 0.052f, 0.020f, sleeper_col, 9.0f, 0.3f);
		}

		// Continuous left & right steel rails
		std::vector<Vector3> left_pts(base_pts.size()), right_pts(base_pts.size());
		for (size_t i = 0; i < base_pts.size(); i++) {
			left_pts[i] = base_pts[i] - sides[i] * 0.088f;
			right_pts[i] = base_pts[i] + sides[i] * 0.088f;
		}
		AddExtrudedRibbon(terrain, left_pts, sides, 0.017f, 0.014f, 0.044f, 0.074f,
			rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f, cap_start, cap_end);
		AddExtrudedRibbon(terrain, right_pts, sides, 0.017f, 0.014f, 0.044f, 0.074f,
			rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f, cap_start, cap_end);

		if (rail_type == 1) {
			AddExtrudedRibbon(buildings, base_pts, sides, 0.007f, 0.007f, 0.395f, 0.409f,
				Color(0.75f, 0.80f, 0.85f), Color(0.65f, 0.70f, 0.75f), 5.0f, 0.8f, false, false);
			if (emit_catenary_mast) {
				size_t mid_i = base_pts.size() / 2;
				Vector3 mid_p = (base_pts.size() % 2 == 1) ? base_pts[mid_i] : base_pts[mid_i - 1].lerp(base_pts[mid_i], 0.5f);
				Vector3 mid_s = (base_pts.size() % 2 == 1) ? sides[mid_i] : sides[mid_i - 1].lerp(sides[mid_i], 0.5f).normalized();
				Vector3 pole_base = mid_p + mid_s * (0.23f * mast_side_sign);
				buildings.add_box(pole_base + Vector3(0, 0.22f, 0), Vector3(0.036f, 0.44f, 0.036f), Color(0.56f, 0.59f, 0.63f), 5.0f, 0.8f);
				buildings.add_beam(pole_base + Vector3(0, 0.41f, 0), mid_p - mid_s * (0.12f * mast_side_sign) + Vector3(0, 0.41f, 0), 0.025f, 0.024f, Color(0.62f, 0.65f, 0.68f), 5.0f, 0.8f);
			}
		}
	} else {
		// Monorail / Maglev continuous concrete guideway + top rail strip
		AddExtrudedRibbon(terrain, base_pts, sides, 0.155f, 0.135f, on_bridge ? 0.0f : -0.020f, 0.095f,
			ballast_col, ShadeCol(ballast_col, 0.88f), 5.0f, 0.0f, cap_start, cap_end);
		AddExtrudedRibbon(terrain, base_pts, sides, 0.058f, 0.052f, 0.094f, 0.118f,
			rail_col, ShadeCol(rail_col, 0.90f), 9.0f, 0.8f, cap_start, cap_end);
	}
}

void EmitRoadSegment3D(
	MeshData &terrain,
	const Vector3 &p0,
	const Vector3 &p1,
	bool has_tram,
	bool with_curbs = true,
	bool with_stripes = true,
	float y_base_off = 0.0f)
{
	Vector3 delta = p1 - p0;
	float len = delta.length();
	if (len < 1e-4f) return;
	Vector3 dir_xz(delta.x, 0.0f, delta.z);
	if (dir_xz.length_squared() < 1e-6f) return;
	dir_xz.normalize();
	Vector3 side = dir_xz.cross(Vector3(0.0f, 1.0f, 0.0f)).normalized();

	Vector3 a0 = p0 + Vector3(0, y_base_off, 0);
	Vector3 a1 = p1 + Vector3(0, y_base_off, 0);
	std::vector<Vector3> pts = {a0, a1};
	std::vector<Vector3> sides = {side, side};

	Color asphalt(0.21f, 0.22f, 0.25f, 1.0f);
	Color curb(0.58f, 0.59f, 0.61f, 1.0f);
	Color stripe(0.92f, 0.86f, 0.54f, 1.0f);

	AddExtrudedRibbon(terrain, pts, sides, 0.22f, 0.22f, 0.0f, 0.026f, asphalt, ShadeCol(asphalt, 0.90f), 6.0f, 0.0f, false, false);

	if (with_curbs) {
		std::vector<Vector3> c_left = {a0 - side * 0.2475f, a1 - side * 0.2475f};
		std::vector<Vector3> c_right = {a0 + side * 0.2475f, a1 + side * 0.2475f};
		AddExtrudedRibbon(terrain, c_left, sides, 0.0275f, 0.0275f, 0.0f, 0.046f, curb, ShadeCol(curb, 0.88f), 5.0f, 0.0f, false, false);
		AddExtrudedRibbon(terrain, c_right, sides, 0.0275f, 0.0275f, 0.0f, 0.046f, curb, ShadeCol(curb, 0.88f), 5.0f, 0.0f, false, false);
	}

	if (with_stripes) {
		std::vector<Vector3> d0 = {a0.lerp(a1, 0.12f), a0.lerp(a1, 0.38f)};
		std::vector<Vector3> d1 = {a0.lerp(a1, 0.62f), a0.lerp(a1, 0.88f)};
		AddExtrudedRibbon(terrain, d0, sides, 0.013f, 0.013f, 0.026f, 0.030f, stripe, stripe, 9.0f, 0.0f, true, true);
		AddExtrudedRibbon(terrain, d1, sides, 0.013f, 0.013f, 0.026f, 0.030f, stripe, stripe, 9.0f, 0.0f, true, true);
	}

	if (has_tram) {
		Color rail_col(0.72f, 0.76f, 0.80f, 1.0f);
		std::vector<Vector3> t_left = {a0 - side * 0.068f, a1 - side * 0.068f};
		std::vector<Vector3> t_right = {a0 + side * 0.068f, a1 + side * 0.068f};
		AddExtrudedRibbon(terrain, t_left, sides, 0.014f, 0.011f, 0.024f, 0.034f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f, false, false);
		AddExtrudedRibbon(terrain, t_right, sides, 0.014f, 0.011f, 0.024f, 0.034f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f, false, false);
	}
}

bool TileHasOrthoRailOnEdge(const Godot3DTileData &t, int edge)
{
	if (t.tile_class == Godot3DTileClass::Void) return false;
	if ((edge == 0 || edge == 2) && (t.rail_bits & (1U << 0)) != 0) return true; // Track::X touches NE(0) & SW(2)
	if ((edge == 1 || edge == 3) && (t.rail_bits & (1U << 1)) != 0) return true; // Track::Y touches SE(1) & NW(3)
	if (t.tile_class == Godot3DTileClass::BridgeRamp && t.variant == 0) {
		return (t.dir == edge || (t.dir ^ 2) == edge);
	}
	if (t.tile_class == Godot3DTileClass::Tunnel && t.variant == 0) {
		return ((t.dir ^ 2) == edge);
	}
	if (t.tile_class == Godot3DTileClass::Depot && t.variant == 0) {
		return (t.dir == edge);
	}
	return false;
}

template <typename NeighborFn>
void BuildRailTracks(MeshData &terrain, MeshData &buildings, int tx, int ty, const Godot3DTileData &td, const NeighborFn &get_neighbor)
{
	auto pt = [&](float u, float v, float y_off) {
		return Vector3(static_cast<float>(tx) + u, TerrainSurfaceHeight(td, u, v, true) + y_off, static_cast<float>(ty) + v);
	};

	struct TrackSpec {
		float u0, v0, u1, v1;
		int e0, e1; // DiagDirection edges: NE=0, SE=1, SW=2, NW=3
		float n_in_x, n_in_z;   // inward perpendicular tangent at e0
		float n_out_x, n_out_z; // outward perpendicular tangent at e1
		float dx_chord, dz_chord;
		int collinear_nbr; // corresponding track bit across e0/e1 for straight 45-degree diagonal continuation
	};
	static constexpr float kInvSqrt2 = 0.70710678f;
	static constexpr TrackSpec kSpecs[6] = {
		// 0: Track::X  (NE -> SW)
		{0.0f, 0.5f, 1.0f, 0.5f, 0, 2,  1.0f, 0.0f,  1.0f, 0.0f,  1.0f, 0.0f, 0},
		// 1: Track::Y  (NW -> SE)
		{0.5f, 0.0f, 0.5f, 1.0f, 3, 1,  0.0f, 1.0f,  0.0f, 1.0f,  0.0f, 1.0f, 1},
		// 2: Track::Upper (NW -> NE)
		{0.5f, 0.0f, 0.0f, 0.5f, 3, 0,  0.0f, 1.0f, -1.0f, 0.0f, -kInvSqrt2,  kInvSqrt2, 3},
		// 3: Track::Lower (SW -> SE)
		{1.0f, 0.5f, 0.5f, 1.0f, 2, 1, -1.0f, 0.0f,  0.0f, 1.0f, -kInvSqrt2,  kInvSqrt2, 2},
		// 4: Track::Left  (NW -> SW)
		{0.5f, 0.0f, 1.0f, 0.5f, 3, 2,  0.0f, 1.0f,  1.0f, 0.0f,  kInvSqrt2,  kInvSqrt2, 5},
		// 5: Track::Right (NE -> SE)
		{0.0f, 0.5f, 0.5f, 1.0f, 0, 1,  1.0f, 0.0f,  0.0f, 1.0f,  kInvSqrt2,  kInvSqrt2, 4},
	};
	static constexpr int kEdgeDx[4] = {-1, 0, 1, 0};
	static constexpr int kEdgeDy[4] = {0, 1, 0, -1};

	bool multi_track = (td.rail_bits & (td.rail_bits - 1)) != 0;

	for (int t = 0; t < 6; t++) {
		if ((td.rail_bits & (1U << t)) == 0) continue;
		const TrackSpec &sp = kSpecs[t];
		float y_micro = multi_track ? (static_cast<float>(t) * 0.0008f) : 0.0f;

		std::vector<Vector3> pts;
		std::vector<Vector3> sides;

		if (t < 2) {
			// Orthogonal X or Y track: 3 samples to track slope cleanly at center
			for (int k = 0; k <= 2; k++) {
				float f = static_cast<float>(k) * 0.5f;
				float u = sp.u0 + (sp.u1 - sp.u0) * f;
				float v = sp.v0 + (sp.v1 - sp.v0) * f;
				pts.push_back(pt(u, v, 0.0f));
				Vector3 t_xz(sp.dx_chord, 0.0f, sp.dz_chord);
				sides.push_back(t_xz.cross(Vector3(0, 1, 0)).normalized());
			}
		} else {
			// Diagonal/corner track: symmetric boundary-tangent Hermite/Bezier so edges never gap or kink
			const Godot3DTileData &nb0 = get_neighbor(kEdgeDx[sp.e0], kEdgeDy[sp.e0]);
			const Godot3DTileData &nb1 = get_neighbor(kEdgeDx[sp.e1], kEdgeDy[sp.e1]);

			bool ortho0 = TileHasOrthoRailOnEdge(td, sp.e0) || TileHasOrthoRailOnEdge(nb0, sp.e0 ^ 2);
			bool ortho1 = TileHasOrthoRailOnEdge(td, sp.e1) || TileHasOrthoRailOnEdge(nb1, sp.e1 ^ 2);
			bool diag0 = (nb0.tile_class != Godot3DTileClass::Void) && ((nb0.rail_bits & (1U << sp.collinear_nbr)) != 0) && !ortho0;
			bool diag1 = (nb1.tile_class != Godot3DTileClass::Void) && ((nb1.rail_bits & (1U << sp.collinear_nbr)) != 0) && !ortho1;

			Vector3 t0 = diag0 ? Vector3(sp.dx_chord, 0.0f, sp.dz_chord) : Vector3(sp.n_in_x, 0.0f, sp.n_in_z);
			Vector3 t1 = diag1 ? Vector3(sp.dx_chord, 0.0f, sp.dz_chord) : Vector3(sp.n_out_x, 0.0f, sp.n_out_z);

			if (diag0 && diag1) {
				// Pure 45-degree straight diagonal run: keep completely linear across the diagonal
				for (int k = 0; k <= 2; k++) {
					float f = static_cast<float>(k) * 0.5f;
					float u = sp.u0 + (sp.u1 - sp.u0) * f;
					float v = sp.v0 + (sp.v1 - sp.v0) * f;
					pts.push_back(pt(u, v, 0.0f));
					Vector3 d(sp.dx_chord, 0.0f, sp.dz_chord);
					sides.push_back(d.cross(Vector3(0, 1, 0)).normalized());
				}
			} else {
				// 90-degree circular arc (radius 0.5 around corner -> handle 0.27614) or smooth 45-degree transition bend
				float h = (!diag0 && !diag1) ? 0.27614237f : 0.285f;
				Vector2 b0(sp.u0, sp.v0);
				Vector2 b3(sp.u1, sp.v1);
				Vector2 b1 = b0 + Vector2(t0.x, t0.z) * h;
				Vector2 b2 = b3 - Vector2(t1.x, t1.z) * h;

				constexpr int kCurveSteps = 8;
				for (int k = 0; k <= kCurveSteps; k++) {
					float s = static_cast<float>(k) / static_cast<float>(kCurveSteps);
					float os = 1.0f - s;
					Vector2 uv = b0 * (os * os * os)
					           + b1 * (3.0f * os * os * s)
					           + b2 * (3.0f * os * s * s)
					           + b3 * (s * s * s);
					Vector3 tang;
					if (k == 0) {
						tang = t0;
					} else if (k == kCurveSteps) {
						tang = t1;
					} else {
						Vector2 dt = (b1 - b0) * (3.0f * os * os)
						           + (b2 - b1) * (6.0f * os * s)
						           + (b3 - b2) * (3.0f * s * s);
						tang = Vector3(dt.x, 0.0f, dt.y);
						if (tang.length_squared() > 1e-6f) tang.normalize();
						else tang = Vector3(sp.dx_chord, 0.0f, sp.dz_chord);
					}
					pts.push_back(pt(uv.x, uv.y, 0.0f));
					sides.push_back(tang.cross(Vector3(0, 1, 0)).normalized());
				}
			}
		}

		// Check whether endpoints touch any rail tile so connected ends don't draw internal endcaps
		bool has_nbr0 = (get_neighbor(kEdgeDx[sp.e0], kEdgeDy[sp.e0]).rail_bits != 0);
		bool has_nbr1 = (get_neighbor(kEdgeDx[sp.e1], kEdgeDy[sp.e1]).rail_bits != 0);
		bool is_crossing = (td.tile_class == Godot3DTileClass::RoadRailCrossing);
		EmitRailAlongPolyline(terrain, buildings, pts, sides, td.rail_type, is_crossing,
			!has_nbr0, !has_nbr1, true, 1.0f, y_micro);

		// Signal post + emissive signal head at curve midpoint
		if ((td.signal_mask & (1U << t)) != 0 && !pts.empty()) {
			bool is_red = (td.signal_red_mask & (1U << t)) != 0;
			size_t mid_i = pts.size() / 2;
			Vector3 mid_p = (pts.size() % 2 == 1) ? pts[mid_i] : pts[mid_i - 1].lerp(pts[mid_i], 0.5f);
			Vector3 mid_s = (sides.size() % 2 == 1) ? sides[mid_i] : sides[mid_i - 1].lerp(sides[mid_i], 0.5f).normalized();
			Vector3 sp_pos = mid_p + mid_s * 0.25f;
			buildings.add_box(sp_pos + Vector3(0, 0.17f, 0), Vector3(0.04f, 0.34f, 0.04f), Color(0.24f, 0.25f, 0.28f), 5.0f, 0.8f);
			buildings.add_box(sp_pos + Vector3(0, 0.37f, 0), Vector3(0.085f, 0.12f, 0.075f), Color(0.14f, 0.14f, 0.16f), 5.0f, 0.8f);
			Color lamp = is_red ? Color(1.0f, 0.16f, 0.12f) : Color(0.16f, 0.96f, 0.30f);
			buildings.add_box(sp_pos + Vector3(0, 0.38f, 0), Vector3(0.095f, 0.065f, 0.085f), lamp, 6.0f, 0.9f);
		}
	}
}

void BuildRoadAndTram(MeshData &terrain, int tx, int ty, const Godot3DTileData &td)
{
	auto pt = [&](float u, float v, float y_off) {
		return Vector3(static_cast<float>(tx) + u, TerrainSurfaceHeight(td, u, v, true) + y_off, static_cast<float>(ty) + v);
	};

	uint8_t rbits = td.has_road ? td.road_bits : 0;
	uint8_t tbits = td.has_tram ? td.tram_bits : 0;
	if ((rbits | tbits) == 0) return;
	uint8_t t_only = tbits & static_cast<uint8_t>(~rbits);

	constexpr float kHw = 0.22f;
	constexpr float kCw = 0.055f;
	constexpr float kH1 = 0.5f - kHw;        // 0.28
	constexpr float kH2 = 0.5f + kHw;        // 0.72
	constexpr float kC1 = 0.5f - kHw - kCw;  // 0.225
	constexpr float kC2 = 0.5f + kHw + kCw;  // 0.775
	constexpr float kBaseY = -0.014f;
	constexpr float kRoadY = 0.026f;
	constexpr float kCurbY = 0.046f;
	constexpr float kStripeY = 0.030f;

	// Dedicated grass-inlaid tramway bed constants (strictly outside kH1..kH2 boundaries when branching)
	constexpr float kTramTurfHw = 0.155f;
	constexpr float kTramEdgeW = 0.022f;
	constexpr float kT1 = 0.5f - kTramTurfHw;               // 0.345
	constexpr float kT2 = 0.5f + kTramTurfHw;               // 0.655
	constexpr float kTE1 = kT1 - kTramEdgeW;                // 0.323
	constexpr float kTE2 = kT2 + kTramEdgeW;                // 0.677
	constexpr float kTurfBotY = -0.010f;
	constexpr float kTurfTopY = 0.025f;
	constexpr float kEdgeTopY = 0.032f;

	Color asphalt(0.21f, 0.22f, 0.25f, 1.0f);
	Color curb(0.58f, 0.59f, 0.61f, 1.0f);
	Color stripe(0.92f, 0.86f, 0.54f, 1.0f);
	Color rail_col(0.72f, 0.76f, 0.80f, 1.0f);

	uint32_t tile_hash = static_cast<uint32_t>(tx * 73856093) ^ static_cast<uint32_t>(ty * 19349663);
	float green_var = static_cast<float>(tile_hash & 15U) / 15.0f;
	Color green_bed(0.20f + green_var * 0.03f, 0.50f + green_var * 0.04f, 0.17f + green_var * 0.02f, 1.0f);
	Color tram_edge(0.68f, 0.67f, 0.63f, 1.0f);

	// Emit a disjoint terrain-conforming quad with optional outer skirt walls (side mask bits: 1=p0-p1, 2=p1-p2, 4=p2-p3, 8=p3-p0)
	auto emit_patch = [&](float u0, float v0, float u1, float v1, float u2, float v2, float u3, float v3,
		float y_top, float y_bot, int wall_mask, const Color &col, float mat_id, float det) {
		Vector3 t0 = pt(u0, v0, y_top), t1 = pt(u1, v1, y_top), t2 = pt(u2, v2, y_top), t3 = pt(u3, v3, y_top);
		terrain.add_quad_facing(t0, t1, t2, t3, Vector3(0, 1, 0), col,
			Vector2(u0, v0), Vector2(u1, v1), Vector2(u2, v2), Vector2(u3, v3), mat_id, det);
		if (wall_mask == 0) return;
		Vector3 b0 = pt(u0, v0, y_bot), b1 = pt(u1, v1, y_bot), b2 = pt(u2, v2, y_bot), b3 = pt(u3, v3, y_bot);
		auto add_wall = [&](const Vector3 &wa, const Vector3 &wb, const Vector3 &wtb, const Vector3 &wta) {
			Vector3 d = wb - wa;
			Vector3 out = Vector3(-d.z, 0.0f, d.x);
			if (out.length_squared() < 1e-8f) return;
			out.normalize();
			terrain.add_quad_facing(wa, wb, wtb, wta, out, ShadeCol(col, 0.88f),
				Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), mat_id, det);
		};
		if ((wall_mask & 1) != 0) add_wall(b0, b1, t1, t0);
		if ((wall_mask & 2) != 0) add_wall(b1, b2, t2, t1);
		if ((wall_mask & 4) != 0) add_wall(b2, b3, t3, t2);
		if ((wall_mask & 8) != 0) add_wall(b3, b0, t0, t3);
	};

	auto emit_rect = [&](float u0, float u1, float v0, float v1, float y_top, float y_bot, int wall_mask,
		const Color &col, float mat_id, float det) {
		if (u1 - u0 < 1e-5f || v1 - v0 < 1e-5f) return;
		// Clockwise perimeter in (u,v): (u0,v0) -> (u1,v0) -> (u1,v1) -> (u0,v1)
		// Edges: 1=v0(NW), 2=u1(SW), 4=v1(SE), 8=u0(NE)
		emit_patch(u0, v0, u1, v0, u1, v1, u0, v1, y_top, y_bot, wall_mask, col, mat_id, det);
	};

	auto emit_arc_ring = [&](float cu, float cv, float ang0, float ang1, float r_in, float r_out,
		float y_top, float y_bot, bool add_walls, const Color &col, float mat_id, float det) {
		float u0 = cu + std::cos(ang0) * r_in,  v0 = cv + std::sin(ang0) * r_in;
		float u1 = cu + std::cos(ang0) * r_out, v1 = cv + std::sin(ang0) * r_out;
		float u2 = cu + std::cos(ang1) * r_out, v2 = cv + std::sin(ang1) * r_out;
		float u3 = cu + std::cos(ang1) * r_in,  v3 = cv + std::sin(ang1) * r_in;
		emit_patch(u0, v0, u1, v1, u2, v2, u3, v3, y_top, y_bot, 0, col, mat_id, det);
		if (!add_walls) return;
		float am = 0.5f * (ang0 + ang1);
		Vector3 rad_out(std::cos(am), 0.0f, std::sin(am));
		Vector3 b0 = pt(u0, v0, y_bot), b1 = pt(u1, v1, y_bot), b2 = pt(u2, v2, y_bot), b3 = pt(u3, v3, y_bot);
		Vector3 t0 = pt(u0, v0, y_top), t1 = pt(u1, v1, y_top), t2 = pt(u2, v2, y_top), t3 = pt(u3, v3, y_top);
		terrain.add_quad_facing(b1, b2, t2, t1, rad_out, ShadeCol(col, 0.90f), Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), mat_id, det);
		terrain.add_quad_facing(b3, b0, t0, t3, -rad_out, ShadeCol(col, 0.86f), Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), mat_id, det);
	};

	auto emit_tram_rails_span = [&](float u0, float v0, float u1, float v1, const Vector3 &s, float y_eps) {
		float um = 0.5f * (u0 + u1);
		float vm = 0.5f * (v0 + v1);
		std::vector<Vector3> p = {pt(u0, v0, y_eps), pt(um, vm, y_eps), pt(u1, v1, y_eps)};
		std::vector<Vector3> l = {p[0] - s * 0.068f, p[1] - s * 0.068f, p[2] - s * 0.068f};
		std::vector<Vector3> r = {p[0] + s * 0.068f, p[1] + s * 0.068f, p[2] + s * 0.068f};
		std::vector<Vector3> ss = {s, s, s};
		AddExtrudedRibbon(terrain, l, ss, 0.014f, 0.011f, 0.024f, 0.036f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f);
		AddExtrudedRibbon(terrain, r, ss, 0.014f, 0.011f, 0.024f, 0.036f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f);
	};

	// Level Crossing: road asphalt + gapped curbs if road present, else grass-inlaid tram bed outside crossing deck
	if (td.tile_class == Godot3DTileClass::RoadRailCrossing) {
		bool road_x = (td.dir == 0);
		if (td.has_road) {
			if (road_x) {
				emit_rect(0.0f, 0.5f, kH1, kH2, kRoadY + 0.002f, kBaseY, 1 | 4, asphalt, 6.0f, 0.0f);
				emit_rect(0.5f, 1.0f, kH1, kH2, kRoadY + 0.002f, kBaseY, 1 | 4, asphalt, 6.0f, 0.0f);
				for (float xa : {0.0f, 0.72f}) {
					float xb = (xa < 0.5f) ? 0.28f : 1.0f;
					emit_rect(xa, xb, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(xa, xb, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				}
			} else {
				emit_rect(kH1, kH2, 0.0f, 0.5f, kRoadY + 0.002f, kBaseY, 2 | 8, asphalt, 6.0f, 0.0f);
				emit_rect(kH1, kH2, 0.5f, 1.0f, kRoadY + 0.002f, kBaseY, 2 | 8, asphalt, 6.0f, 0.0f);
				for (float za : {0.0f, 0.72f}) {
					float zb = (za < 0.5f) ? 0.28f : 1.0f;
					emit_rect(kC1, kH1, za, zb, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(kH2, kC2, za, zb, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				}
			}
		} else if (td.has_tram) {
			if (road_x) {
				for (float xa : {0.0f, 0.68f}) {
					float xb = (xa < 0.5f) ? 0.32f : 1.0f;
					emit_rect(xa, xb, kT1, kT2, kTurfTopY, kTurfBotY, 1 | 4, green_bed, 2.0f, 0.0f);
					emit_rect(xa, xb, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
					emit_rect(xa, xb, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
				}
			} else {
				for (float za : {0.0f, 0.68f}) {
					float zb = (za < 0.5f) ? 0.32f : 1.0f;
					emit_rect(kT1, kT2, za, zb, kTurfTopY, kTurfBotY, 2 | 8, green_bed, 2.0f, 0.0f);
					emit_rect(kTE1, kT1, za, zb, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
					emit_rect(kT2, kTE2, za, zb, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
				}
			}
		}
		// Timber/concrete crossing deck flush between rail heads
		emit_rect(0.32f, 0.68f, 0.32f, 0.68f, 0.044f, 0.024f, 15, Color(0.46f, 0.39f, 0.32f), 9.0f, 0.3f);
		if (td.has_tram) {
			if (road_x) {
				emit_tram_rails_span(0.0f, 0.5f, 1.0f, 0.5f, Vector3(0, 0, 1), 0.0f);
			} else {
				emit_tram_rails_span(0.5f, 0.0f, 0.5f, 1.0f, Vector3(-1, 0, 0), 0.0f);
			}
		}
		return;
	}

	// OpenTTD RoadBits: 0=NW(v=0), 1=SW(u=1), 2=SE(v=1), 3=NE(u=0)
	// Pass 1: Existing road surfaces ALWAYS render strictly as asphalt roads along rbits (never grass).
	if (rbits != 0) {
		bool r_nw = (rbits & 1U) != 0;
		bool r_sw = (rbits & 2U) != 0;
		bool r_se = (rbits & 4U) != 0;
		bool r_ne = (rbits & 8U) != 0;
		int r_cnt = (r_nw ? 1 : 0) + (r_sw ? 1 : 0) + (r_se ? 1 : 0) + (r_ne ? 1 : 0);

		if (r_cnt == 2 && ((r_ne && r_sw) || (r_nw && r_se))) {
			// 1a. Straight asphalt road
			if (r_ne && r_sw) {
				emit_rect(0.0f, 0.5f, kH1, kH2, kRoadY, kBaseY, 1 | 4, asphalt, 6.0f, 0.0f);
				emit_rect(0.5f, 1.0f, kH1, kH2, kRoadY, kBaseY, 1 | 4, asphalt, 6.0f, 0.0f);
				if ((t_only & 1U) != 0) {
					emit_rect(0.0f, kTE1, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(kTE2, 1.0f, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				} else {
					emit_rect(0.0f, 0.5f, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
					emit_rect(0.5f, 1.0f, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				}
				if ((t_only & 4U) != 0) {
					emit_rect(0.0f, kTE1, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(kTE2, 1.0f, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				} else {
					emit_rect(0.0f, 0.5f, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
					emit_rect(0.5f, 1.0f, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				}
				if ((tbits & rbits) == 0) {
					emit_rect(0.12f, 0.38f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
					emit_rect(0.62f, 0.88f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				}
			} else {
				emit_rect(kH1, kH2, 0.0f, 0.5f, kRoadY, kBaseY, 2 | 8, asphalt, 6.0f, 0.0f);
				emit_rect(kH1, kH2, 0.5f, 1.0f, kRoadY, kBaseY, 2 | 8, asphalt, 6.0f, 0.0f);
				if ((t_only & 8U) != 0) {
					emit_rect(kC1, kH1, 0.0f, kTE1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(kC1, kH1, kTE2, 1.0f, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				} else {
					emit_rect(kC1, kH1, 0.0f, 0.5f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
					emit_rect(kC1, kH1, 0.5f, 1.0f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				}
				if ((t_only & 2U) != 0) {
					emit_rect(kH2, kC2, 0.0f, kTE1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(kH2, kC2, kTE2, 1.0f, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				} else {
					emit_rect(kH2, kC2, 0.0f, 0.5f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
					emit_rect(kH2, kC2, 0.5f, 1.0f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				}
				if ((tbits & rbits) == 0) {
					emit_rect(0.487f, 0.513f, 0.12f, 0.38f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
					emit_rect(0.487f, 0.513f, 0.62f, 0.88f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				}
			}
		} else if (r_cnt == 2) {
			// 1b. Smooth 90-degree curved road corner
			float cu = 0.0f, cv = 0.0f, a0 = 0.0f, a1 = 0.0f;
			if (r_ne && r_nw) { cu = 0.0f; cv = 0.0f; a0 = 0.0f;        a1 = 0.5f * kPi; }
			else if (r_nw && r_sw) { cu = 1.0f; cv = 0.0f; a0 = 0.5f * kPi; a1 = kPi; }
			else if (r_sw && r_se) { cu = 1.0f; cv = 1.0f; a0 = kPi;        a1 = 1.5f * kPi; }
			else /* r_se && r_ne */ { cu = 0.0f; cv = 1.0f; a0 = 1.5f * kPi; a1 = 2.0f * kPi; }

			constexpr int kSegs = 8;
			for (int i = 0; i < kSegs; i++) {
				float f0 = static_cast<float>(i) / static_cast<float>(kSegs);
				float f1 = static_cast<float>(i + 1) / static_cast<float>(kSegs);
				float ang0 = a0 + (a1 - a0) * f0;
				float ang1 = a0 + (a1 - a0) * f1;

				emit_arc_ring(cu, cv, ang0, ang1, 0.5f - kHw, 0.5f + kHw, kRoadY, kBaseY, false, asphalt, 6.0f, 0.0f);
				emit_arc_ring(cu, cv, ang0, ang1, 0.5f - kHw - kCw, 0.5f - kHw, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);
				emit_arc_ring(cu, cv, ang0, ang1, 0.5f + kHw, 0.5f + kHw + kCw, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);

				if ((tbits & rbits) == 0 && (i == 1 || i == 2 || i == 5 || i == 6)) {
					emit_arc_ring(cu, cv, ang0, ang1, 0.5f - 0.013f, 0.5f + 0.013f, kStripeY, kRoadY, false, stripe, 9.0f, 0.0f);
				}
			}
		} else {
			// 1c. Road T-junction, 4-way intersection, or dead-end: strictly disjoint rects!
			emit_rect(kH1, kH2, kH1, kH2, kRoadY, kBaseY, 0, asphalt, 6.0f, 0.0f);

			if (r_nw) {
				emit_rect(kH1, kH2, 0.0f, kH1, kRoadY, kBaseY, 0, asphalt, 6.0f, 0.0f);
				emit_rect(kC1, kH1, 0.0f, kH1, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				emit_rect(kH2, kC2, 0.0f, kH1, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				if ((tbits & 1U) == 0) emit_rect(0.487f, 0.513f, 0.05f, 0.21f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
			} else if ((t_only & 1U) != 0) {
				emit_rect(kH1, kTE1, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kTE2, kH2, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kH1, kH2, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
			}

			if (r_sw) {
				emit_rect(kH2, 1.0f, kH1, kH2, kRoadY, kBaseY, 0, asphalt, 6.0f, 0.0f);
				emit_rect(kH2, 1.0f, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				emit_rect(kH2, 1.0f, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				if ((tbits & 2U) == 0) emit_rect(0.79f, 0.95f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
			} else if ((t_only & 2U) != 0) {
				emit_rect(kH2, kC2, kH1, kTE1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kH2, kC2, kTE2, kH2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kH2, kC2, kH1, kH2, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
			}

			if (r_se) {
				emit_rect(kH1, kH2, kH2, 1.0f, kRoadY, kBaseY, 0, asphalt, 6.0f, 0.0f);
				emit_rect(kC1, kH1, kH2, 1.0f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				emit_rect(kH2, kC2, kH2, 1.0f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				if ((tbits & 4U) == 0) emit_rect(0.487f, 0.513f, 0.79f, 0.95f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
			} else if ((t_only & 4U) != 0) {
				emit_rect(kH1, kTE1, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kTE2, kH2, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kH1, kH2, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
			}

			if (r_ne) {
				emit_rect(0.0f, kH1, kH1, kH2, kRoadY, kBaseY, 0, asphalt, 6.0f, 0.0f);
				emit_rect(0.0f, kH1, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				emit_rect(0.0f, kH1, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				if ((tbits & 8U) == 0) emit_rect(0.05f, 0.21f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
			} else if ((t_only & 8U) != 0) {
				emit_rect(kC1, kH1, kH1, kTE1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kC1, kH1, kTE2, kH2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kC1, kH1, kH1, kH2, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
			}

			emit_rect(kC1, kH1, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f); // NW/NE corner
			emit_rect(kH2, kC2, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f); // NW/SW corner
			emit_rect(kH2, kC2, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f); // SW/SE corner
			emit_rect(kC1, kH1, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f); // SE/NE corner
		}
	}

	// Pass 2 & Pass 3: Grass-inlaid tram turf bed (ONLY where there is NO road) + Twin steel tram rails
	if (tbits != 0) {
		bool t_nw = (tbits & 1U) != 0;
		bool t_sw = (tbits & 2U) != 0;
		bool t_se = (tbits & 4U) != 0;
		bool t_ne = (tbits & 8U) != 0;
		int t_cnt = (t_nw ? 1 : 0) + (t_sw ? 1 : 0) + (t_se ? 1 : 0) + (t_ne ? 1 : 0);
		bool is_curved_tram = (t_cnt == 2 && !((t_ne && t_sw) || (t_nw && t_se)));

		// Pass 2A: Standalone tram-only tile renders manicured green lawn bed + granite edging (NO car asphalt)
		if (rbits == 0) {
			if (t_cnt == 2 && ((t_ne && t_sw) || (t_nw && t_se))) {
				if (t_ne && t_sw) {
					emit_rect(0.0f, 0.5f, kT1, kT2, kTurfTopY, kTurfBotY, 1 | 4, green_bed, 2.0f, 0.0f);
					emit_rect(0.5f, 1.0f, kT1, kT2, kTurfTopY, kTurfBotY, 1 | 4, green_bed, 2.0f, 0.0f);
					for (float x_a : {0.0f, 0.5f}) {
						float x_b = x_a + 0.5f;
						emit_rect(x_a, x_b, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
						emit_rect(x_a, x_b, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
					}
				} else {
					emit_rect(kT1, kT2, 0.0f, 0.5f, kTurfTopY, kTurfBotY, 2 | 8, green_bed, 2.0f, 0.0f);
					emit_rect(kT1, kT2, 0.5f, 1.0f, kTurfTopY, kTurfBotY, 2 | 8, green_bed, 2.0f, 0.0f);
					for (float z_a : {0.0f, 0.5f}) {
						float z_b = z_a + 0.5f;
						emit_rect(kTE1, kT1, z_a, z_b, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
						emit_rect(kT2, kTE2, z_a, z_b, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
					}
				}
			} else if (is_curved_tram) {
				float cu = 0.0f, cv = 0.0f, a0 = 0.0f, a1 = 0.0f;
				if (t_ne && t_nw) { cu = 0.0f; cv = 0.0f; a0 = 0.0f;        a1 = 0.5f * kPi; }
				else if (t_nw && t_sw) { cu = 1.0f; cv = 0.0f; a0 = 0.5f * kPi; a1 = kPi; }
				else if (t_sw && t_se) { cu = 1.0f; cv = 1.0f; a0 = kPi;        a1 = 1.5f * kPi; }
				else /* t_se && t_ne */ { cu = 0.0f; cv = 1.0f; a0 = 1.5f * kPi; a1 = 2.0f * kPi; }

				constexpr int kSegs = 8;
				for (int i = 0; i < kSegs; i++) {
					float f0 = static_cast<float>(i) / static_cast<float>(kSegs);
					float f1 = static_cast<float>(i + 1) / static_cast<float>(kSegs);
					float ang0 = a0 + (a1 - a0) * f0;
					float ang1 = a0 + (a1 - a0) * f1;
					emit_arc_ring(cu, cv, ang0, ang1, 0.5f - kTramTurfHw, 0.5f + kTramTurfHw, kTurfTopY, kTurfBotY, false, green_bed, 2.0f, 0.0f);
					emit_arc_ring(cu, cv, ang0, ang1, 0.5f - kTramTurfHw - kTramEdgeW, 0.5f - kTramTurfHw, kEdgeTopY, kTurfBotY, true, tram_edge, 5.0f, 0.0f);
					emit_arc_ring(cu, cv, ang0, ang1, 0.5f + kTramTurfHw, 0.5f + kTramTurfHw + kTramEdgeW, kEdgeTopY, kTurfBotY, true, tram_edge, 5.0f, 0.0f);
				}
			} else {
				// Tram-only T-junction, 4-way, or dead-end: strictly disjoint turf + outer granite edging
				emit_rect(kT1, kT2, kT1, kT2, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
				if (t_nw) {
					emit_rect(kT1, kT2, 0.0f, kT1, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
					emit_rect(kTE1, kT1, 0.0f, kT1, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
					emit_rect(kT2, kTE2, 0.0f, kT1, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
				} else {
					emit_rect(kT1, kT2, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
				}
				if (t_sw) {
					emit_rect(kT2, 1.0f, kT1, kT2, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
					emit_rect(kT2, 1.0f, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
					emit_rect(kT2, 1.0f, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
				} else {
					emit_rect(kT2, kTE2, kT1, kT2, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
				}
				if (t_se) {
					emit_rect(kT1, kT2, kT2, 1.0f, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
					emit_rect(kTE1, kT1, kT2, 1.0f, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
					emit_rect(kT2, kTE2, kT2, 1.0f, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
				} else {
					emit_rect(kT1, kT2, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
				}
				if (t_ne) {
					emit_rect(0.0f, kT1, kT1, kT2, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
					emit_rect(0.0f, kT1, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
					emit_rect(0.0f, kT1, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
				} else {
					emit_rect(kTE1, kT1, kT1, kT2, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
				}
				emit_rect(kTE1, kT1, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
				emit_rect(kT2, kTE2, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
				emit_rect(kT2, kTE2, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
				emit_rect(kTE1, kT1, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 2 | 4 | 8, tram_edge, 5.0f, 0.0f);
			}
		} else if (t_only != 0) {
			// Pass 2B: Tram-only branch arms exiting an existing asphalt road strictly outside [kH1..kH2]^2
			if ((t_only & 1U) != 0) {
				emit_rect(kT1, kT2, 0.0f, kH1, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
				emit_rect(kTE1, kT1, 0.0f, kH1, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
				emit_rect(kT2, kTE2, 0.0f, kH1, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
			}
			if ((t_only & 2U) != 0) {
				emit_rect(kH2, 1.0f, kT1, kT2, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
				emit_rect(kH2, 1.0f, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
				emit_rect(kH2, 1.0f, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
			}
			if ((t_only & 4U) != 0) {
				emit_rect(kT1, kT2, kH2, 1.0f, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
				emit_rect(kTE1, kT1, kH2, 1.0f, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
				emit_rect(kT2, kTE2, kH2, 1.0f, kEdgeTopY, kTurfBotY, 2 | 8, tram_edge, 5.0f, 0.0f);
			}
			if ((t_only & 8U) != 0) {
				emit_rect(0.0f, kH1, kT1, kT2, kTurfTopY, kTurfBotY, 0, green_bed, 2.0f, 0.0f);
				emit_rect(0.0f, kH1, kTE1, kT1, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
				emit_rect(0.0f, kH1, kT2, kTE2, kEdgeTopY, kTurfBotY, 1 | 4, tram_edge, 5.0f, 0.0f);
			}
		}

		// Pass 3: Twin steel tram rails inlaid along all tram_bits
		if (is_curved_tram) {
			float cu = 0.0f, cv = 0.0f, a0 = 0.0f, a1 = 0.0f;
			if (t_ne && t_nw) { cu = 0.0f; cv = 0.0f; a0 = 0.0f;        a1 = 0.5f * kPi; }
			else if (t_nw && t_sw) { cu = 1.0f; cv = 0.0f; a0 = 0.5f * kPi; a1 = kPi; }
			else if (t_sw && t_se) { cu = 1.0f; cv = 1.0f; a0 = kPi;        a1 = 1.5f * kPi; }
			else /* t_se && t_ne */ { cu = 0.0f; cv = 1.0f; a0 = 1.5f * kPi; a1 = 2.0f * kPi; }

			constexpr int kSegs = 8;
			std::vector<Vector3> tl, tr, ts;
			for (int i = 0; i <= kSegs; i++) {
				float ang = a0 + (a1 - a0) * (static_cast<float>(i) / static_cast<float>(kSegs));
				Vector3 cp = pt(cu + std::cos(ang) * 0.5f, cv + std::sin(ang) * 0.5f, 0.0f);
				Vector3 tang(-std::sin(ang), 0.0f, std::cos(ang));
				Vector3 s = tang.cross(Vector3(0, 1, 0)).normalized();
				tl.push_back(cp - s * 0.068f);
				tr.push_back(cp + s * 0.068f);
				ts.push_back(s);
			}
			AddExtrudedRibbon(terrain, tl, ts, 0.014f, 0.011f, 0.024f, 0.036f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f);
			AddExtrudedRibbon(terrain, tr, ts, 0.014f, 0.011f, 0.024f, 0.036f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f);
		} else {
			if (t_ne || t_sw) {
				float u_min = t_ne ? 0.0f : 0.432f;
				float u_max = t_sw ? 1.0f : 0.568f;
				emit_tram_rails_span(u_min, 0.5f, u_max, 0.5f, Vector3(0, 0, 1), 0.0f);
			}
			if (t_nw || t_se) {
				float v_min = t_nw ? 0.0f : 0.432f;
				float v_max = t_se ? 1.0f : 0.568f;
				emit_tram_rails_span(0.5f, v_min, 0.5f, v_max, Vector3(-1, 0, 0), 0.0005f);
			}
		}
	}
}

#include "openttd_wagons_3d.inl"
#include "openttd_aircraft_3d.inl"
#include "openttd_trucks_3d.inl"
#include "openttd_trams_3d.inl"
#include "openttd_metro_3d.inl"

void BuildVehicleMeshes(
	Ref<ArrayMesh> &loco,
	Ref<ArrayMesh> &bus,
	Ref<ArrayMesh> &tram,
	Ref<ArrayMesh> &ship,
	Ref<ArrayMesh> &rotor,
	Ref<ArrayMesh> &effect)
{
	// Vehicle mat_ids: 0=livery/paint, 1=bare metal/chrome, 2=tinted glass, 3=rubber/iron/coal, 4=corrugated/timber, 5=emissive light
	// alpha == 0.0 -> MatColor, alpha == 1.0 -> LiveryColor (company paint via INSTANCE_CUSTOM)

	{ // Diesel/Electric Locomotive
		MeshData m;
		Color iron(0.14f, 0.14f, 0.16f, 0.0f);
		Color steel(0.68f, 0.70f, 0.75f, 0.0f);
		Color buffer_red(0.76f, 0.18f, 0.14f, 0.0f);
		Color glass(0.12f, 0.22f, 0.34f, 0.0f);

		// Heavy bogie underframe + buffer beams + couplers
		m.add_box(Vector3(0, 0.060f, 0), Vector3(0.24f, 0.055f, 0.64f), iron, 3.0f);
		m.add_box(Vector3(0, 0.065f, -0.325f), Vector3(0.25f, 0.05f, 0.025f), buffer_red, 0.0f);
		m.add_box(Vector3(0, 0.065f,  0.325f), Vector3(0.25f, 0.05f, 0.025f), buffer_red, 0.0f);
		m.add_box(Vector3(-0.075f, 0.065f, -0.345f), Vector3(0.03f, 0.03f, 0.03f), steel, 1.0f);
		m.add_box(Vector3( 0.075f, 0.065f, -0.345f), Vector3(0.03f, 0.03f, 0.03f), steel, 1.0f);
		// 4 pairs of steel wheels
		m.add_wheel_axle(Vector3(0, 0.042f, -0.22f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.042f, -0.12f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.042f,  0.12f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.042f,  0.22f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);

		// Main painted body + lower skirt + yellow hazard stripe
		m.add_box(Vector3(0, 0.165f, 0.01f), Vector3(0.24f, 0.16f, 0.60f), LiveryColor(0.95f), 0.0f);
		m.add_box(Vector3(0, 0.195f, 0.01f), Vector3(0.248f, 0.040f, 0.61f), MatColor(0.94f, 0.84f, 0.34f), 0.0f);
		m.add_box(Vector3(0, 0.275f, 0.04f), Vector3(0.225f, 0.085f, 0.52f), LiveryColor(0.90f), 0.0f);

		// Recessed wraparound cab glass + engine room louvres
		m.add_box(Vector3(0, 0.265f, -0.22f), Vector3(0.215f, 0.075f, 0.11f), glass, 2.0f);
		m.add_box(Vector3(0, 0.265f,  0.25f), Vector3(0.215f, 0.065f, 0.08f), glass, 2.0f);
		m.add_box(Vector3(-0.122f, 0.25f, 0.02f), Vector3(0.008f, 0.065f, 0.30f), MatColor(0.26f, 0.28f, 0.32f), 4.0f);
		m.add_box( Vector3(0.122f, 0.25f, 0.02f), Vector3(0.008f, 0.065f, 0.30f), MatColor(0.26f, 0.28f, 0.32f), 4.0f);

		// Silver handrails + roof radiator fans + exhaust stack
		m.add_box(Vector3(-0.126f, 0.12f, 0.01f), Vector3(0.012f, 0.014f, 0.56f), steel, 1.0f);
		m.add_box( Vector3(0.126f, 0.12f, 0.01f), Vector3(0.012f, 0.014f, 0.56f), steel, 1.0f);
		m.add_box(Vector3(0, 0.330f, -0.01f), Vector3(0.19f, 0.032f, 0.48f), MatColor(0.36f, 0.38f, 0.42f), 1.0f);
		m.add_prism_cone(Vector3(0, 0.345f, -0.13f), 0.042f, 0.034f, 0.055f, 8, MatColor(0.20f, 0.20f, 0.22f), 1.0f);
		m.add_prism_cone(Vector3(0, 0.345f,  0.08f), 0.055f, 0.055f, 0.022f, 8, steel, 1.0f);

		// Headlights + rear tail lights
		m.add_box(Vector3(-0.07f, 0.145f, -0.305f), Vector3(0.035f, 0.035f, 0.022f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
		m.add_box(Vector3( 0.07f, 0.145f, -0.305f), Vector3(0.035f, 0.035f, 0.022f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
		m.add_box(Vector3(-0.07f, 0.145f,  0.315f), Vector3(0.030f, 0.030f, 0.020f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
		m.add_box(Vector3( 0.07f, 0.145f,  0.315f), Vector3(0.030f, 0.030f, 0.020f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
		loco = m.build_mesh();
	}
	{ // City Bus
		MeshData m;
		Color tire(0.10f, 0.10f, 0.11f, 0.0f);
		Color chrome(0.74f, 0.76f, 0.80f, 0.0f);
		Color glass(0.12f, 0.22f, 0.34f, 0.0f);
		m.add_box(Vector3(0, 0.045f, 0), Vector3(0.17f, 0.04f, 0.42f), MatColor(0.14f, 0.15f, 0.17f), 3.0f);
		m.add_wheel_axle(Vector3(0, 0.036f, -0.14f), 0.19f, 0.036f, 0.024f, tire, chrome, 3.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.036f,  0.14f), 0.19f, 0.036f, 0.024f, tire, chrome, 3.0f, 1.0f);
		m.add_box(Vector3(0, 0.115f, 0), Vector3(0.185f, 0.105f, 0.43f), LiveryColor(0.96f), 0.0f);
		m.add_box(Vector3(0, 0.195f, 0), Vector3(0.183f, 0.072f, 0.425f), MatColor(0.92f, 0.90f, 0.84f), 0.0f);
		for (int w = 0; w < 4; w++) {
			float wz = -0.14f + static_cast<float>(w) * 0.093f;
			m.add_box(Vector3(0, 0.195f, wz), Vector3(0.190f, 0.050f, 0.072f), glass, 2.0f);
		}
		m.add_box(Vector3(0, 0.195f, -0.195f), Vector3(0.165f, 0.055f, 0.042f), glass, 2.0f);
		m.add_box(Vector3(0, 0.238f, 0), Vector3(0.17f, 0.022f, 0.40f), MatColor(0.90f, 0.90f, 0.92f), 0.0f);
		m.add_box(Vector3(0, 0.258f, -0.02f), Vector3(0.11f, 0.020f, 0.14f), MatColor(0.76f, 0.78f, 0.82f), 1.0f);
		m.add_box(Vector3(-0.06f, 0.09f, -0.218f), Vector3(0.028f, 0.024f, 0.012f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
		m.add_box(Vector3( 0.06f, 0.09f, -0.218f), Vector3(0.028f, 0.024f, 0.012f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
		m.add_box(Vector3(-0.06f, 0.09f,  0.218f), Vector3(0.026f, 0.022f, 0.012f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
		m.add_box(Vector3( 0.06f, 0.09f,  0.218f), Vector3(0.026f, 0.022f, 0.012f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
		bus = m.build_mesh();
	}
	{ // Streetcar / Tram
		MeshData m;
		Color iron(0.15f, 0.15f, 0.17f, 0.0f);
		Color steel(0.68f, 0.70f, 0.75f, 0.0f);
		Color glass(0.12f, 0.22f, 0.34f, 0.0f);
		m.add_box(Vector3(0, 0.045f, 0), Vector3(0.18f, 0.045f, 0.46f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.15f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.15f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_box(Vector3(0, 0.120f, 0), Vector3(0.19f, 0.105f, 0.46f), LiveryColor(0.95f), 0.0f);
		m.add_box(Vector3(0, 0.200f, 0), Vector3(0.19f, 0.075f, 0.45f), MatColor(0.93f, 0.89f, 0.74f), 0.0f);
		for (int w = 0; w < 4; w++) {
			float wz = -0.15f + static_cast<float>(w) * 0.10f;
			m.add_box(Vector3(0, 0.200f, wz), Vector3(0.196f, 0.052f, 0.075f), glass, 2.0f);
		}
		m.add_box(Vector3(0, 0.248f, 0), Vector3(0.175f, 0.022f, 0.43f), MatColor(0.84f, 0.85f, 0.88f), 1.0f);
		// Pantograph arm
		m.add_beam(Vector3(0, 0.258f, 0.05f), Vector3(0, 0.335f, -0.02f), 0.035f, 0.012f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.335f, -0.02f), Vector3(0, 0.395f, 0.03f), 0.035f, 0.012f, steel, 1.0f);
		m.add_box(Vector3(0, 0.400f, 0.03f), Vector3(0.12f, 0.014f, 0.02f), steel, 1.0f);
		m.add_box(Vector3(0, 0.095f, -0.232f), Vector3(0.04f, 0.03f, 0.014f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
		tram = m.build_mesh();
	}
	{ // Cargo Ship / Container Vessel
		MeshData m;
		Color anti_foul(0.64f, 0.19f, 0.15f, 0.0f);
		Color naval(0.20f, 0.24f, 0.30f, 0.0f);
		Color deck(0.46f, 0.42f, 0.34f, 0.0f);
		Color white_br(0.93f, 0.93f, 0.91f, 0.0f);
		Color glass(0.12f, 0.22f, 0.34f, 0.0f);
		Color steel(0.74f, 0.76f, 0.80f, 0.0f);

		// Main hull + pointed bow + transom stern
		m.add_box(Vector3(0, 0.035f, 0.02f), Vector3(0.30f, 0.07f, 0.70f), anti_foul, 0.0f);
		m.add_box(Vector3(0, 0.105f, 0.02f), Vector3(0.32f, 0.075f, 0.72f), naval, 0.0f);
		m.add_box(Vector3(0, 0.145f, 0.02f), Vector3(0.30f, 0.015f, 0.70f), deck, 4.0f);
		// Pointed bow wedge
		m.add_pitched_roof(Vector3(0, 0.00f, -0.41f), 0.15f, 0.28f, 0.16f, false, anti_foul, 0.0f, 0.0f, &naval, 0.0f, 0.0f);
		m.add_pitched_roof(Vector3(0, 0.07f, -0.41f), 0.16f, 0.28f, 0.09f, false, naval, 0.0f);

		// Multi-color stacked corrugated cargo containers
		m.add_box(Vector3(-0.075f, 0.185f, -0.14f), Vector3(0.105f, 0.065f, 0.21f), MatColor(0.80f, 0.26f, 0.18f), 4.0f);
		m.add_box(Vector3( 0.075f, 0.185f, -0.14f), Vector3(0.105f, 0.065f, 0.21f), MatColor(0.20f, 0.50f, 0.65f), 4.0f);
		m.add_box(Vector3(-0.075f, 0.185f,  0.10f), Vector3(0.105f, 0.065f, 0.21f), MatColor(0.24f, 0.56f, 0.34f), 4.0f);
		m.add_box(Vector3( 0.075f, 0.185f,  0.10f), Vector3(0.105f, 0.065f, 0.21f), MatColor(0.82f, 0.62f, 0.20f), 4.0f);
		m.add_box(Vector3( 0.000f, 0.250f, -0.02f), Vector3(0.105f, 0.065f, 0.20f), LiveryColor(0.95f), 4.0f);

		// Cargo crane on bow deck
		m.add_box(Vector3(0, 0.20f, -0.27f), Vector3(0.03f, 0.10f, 0.03f), MatColor(0.86f, 0.68f, 0.18f), 1.0f);
		m.add_beam(Vector3(0, 0.24f, -0.27f), Vector3(0, 0.31f, -0.12f), 0.02f, 0.02f, MatColor(0.86f, 0.68f, 0.18f), 1.0f);

		// Multi-tier superstructure bridge + wheelhouse + orange lifeboats + radar + funnel
		m.add_box(Vector3(0, 0.215f, 0.27f), Vector3(0.24f, 0.13f, 0.15f), white_br, 0.0f);
		m.add_box(Vector3(0, 0.300f, 0.26f), Vector3(0.26f, 0.055f, 0.09f), white_br, 0.0f);
		m.add_box(Vector3(0, 0.302f, 0.22f), Vector3(0.266f, 0.036f, 0.035f), glass, 2.0f);
		m.add_box(Vector3(-0.135f, 0.19f, 0.27f), Vector3(0.028f, 0.030f, 0.08f), MatColor(0.96f, 0.42f, 0.12f), 0.0f);
		m.add_box(Vector3( 0.135f, 0.19f, 0.27f), Vector3(0.028f, 0.030f, 0.08f), MatColor(0.96f, 0.42f, 0.12f), 0.0f);
		m.add_prism_cone(Vector3(0, 0.28f, 0.32f), 0.048f, 0.036f, 0.11f, 8, LiveryColor(0.95f), 0.0f);
		m.add_prism_cone(Vector3(0, 0.39f, 0.32f), 0.036f, 0.032f, 0.022f, 8, MatColor(0.14f, 0.14f, 0.16f), 3.0f);
		m.add_box(Vector3(0, 0.37f, 0.26f), Vector3(0.02f, 0.09f, 0.02f), steel, 1.0f);
		m.add_box(Vector3(0, 0.41f, 0.26f), Vector3(0.08f, 0.015f, 0.015f), steel, 1.0f);
		m.add_box(Vector3(-0.14f, 0.30f, 0.22f), Vector3(0.02f, 0.02f, 0.02f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
		m.add_box(Vector3( 0.14f, 0.30f, 0.22f), Vector3(0.02f, 0.02f, 0.02f), MatColor(0.16f, 0.95f, 0.30f), 5.0f);
		ship = m.build_mesh();
	}
	{ // Helicopter Main Rotor
		MeshData m;
		m.add_prism_cone(Vector3(0, -0.02f, 0), 0.04f, 0.035f, 0.055f, 8, MatColor(0.62f, 0.64f, 0.68f), 1.0f);
		m.add_box(Vector3(0, 0.02f, 0), Vector3(0.76f, 0.016f, 0.048f), MatColor(0.16f, 0.17f, 0.19f), 3.0f);
		m.add_box(Vector3(0, 0.02f, 0), Vector3(0.048f, 0.016f, 0.76f), MatColor(0.16f, 0.17f, 0.19f), 3.0f);
		m.add_box(Vector3(-0.37f, 0.021f, 0), Vector3(0.05f, 0.018f, 0.05f), MatColor(0.95f, 0.84f, 0.16f), 0.0f);
		m.add_box(Vector3( 0.37f, 0.021f, 0), Vector3(0.05f, 0.018f, 0.05f), MatColor(0.95f, 0.84f, 0.16f), 0.0f);
		rotor = m.build_mesh();
	}
	{ // Exhaust / Steam Puff
		MeshData m;
		m.add_foliage_cluster(Vector3(0, 0, 0), 0.11f, 0.08f, 0.11f, 6, MatColor(0.78f, 0.80f, 0.83f), 3.0f);
		effect = m.build_mesh();
	}
}

#include "openttd_houses_3d.inl"

void AddDetailedTrees(MeshData &buildings, const Godot3DTileData &td, Godot3DClimate climate, int tx, int ty, float x0, float z0)
{
	int count = std::min<int>(td.tree_count, 4);
	static constexpr float kTreeOff[4][2] = {
		{-0.22f, -0.22f}, {0.22f, 0.20f}, {-0.20f, 0.22f}, {0.22f, -0.20f}
	};
	// Mix sub-arctic hardy birches on green lowlands with conifers; keep snowline & flagged conifer types evergreen
	bool conifer = (climate == Godot3DClimate::Arctic && td.ground_kind == 4) || ((td.tree_type & 1) != 0);
	if (climate == Godot3DClimate::Arctic && td.ground_kind != 4 && (td.tree_type & 3) == 0) {
		conifer = false;
	}

	for (int ti = 0; ti < count; ti++) {
		uint32_t trnd = HashTileCoord(tx, ty, static_cast<uint32_t>(ti + 1));
		float ox = kTreeOff[ti][0] + ((trnd & 15) / 15.0f - 0.5f) * 0.14f;
		float oz = kTreeOff[ti][1] + (((trnd >> 4) & 15) / 15.0f - 0.5f) * 0.14f;
		float scale = 0.82f + (((trnd >> 8) & 15) / 15.0f) * 0.52f;
		float u = std::clamp(0.5f + ox, 0.1f, 0.9f);
		float v = std::clamp(0.5f + oz, 0.1f, 0.9f);
		Vector3 base(x0 + u, BilinearHeight(td, u, v, false), z0 + v);

		float tint = 0.85f + (((trnd >> 12) & 15) / 15.0f) * 0.30f;
		float rot0 = static_cast<float>((trnd >> 16) & 63) * 0.1f;

		if (climate == Godot3DClimate::Tropic && !conifer) {
			// Tropical palm: ringed brown trunk + radial angled palm fronds
			Color trunk(0.42f, 0.30f, 0.18f);
			buildings.add_prism_cone(base, 0.045f * scale, 0.025f * scale, 0.48f * scale, 6, trunk, 4.0f, 0.2f);
			Vector3 crown = base + Vector3(0, 0.47f * scale, 0);
			Color frond(0.18f * tint, 0.52f * tint, 0.16f * tint);
			for (int f = 0; f < 5; f++) {
				float ang = rot0 + f * (2.0f * kPi / 5.0f);
				Vector3 tip = crown + Vector3(std::cos(ang) * 0.22f * scale, -0.04f * scale, std::sin(ang) * 0.22f * scale);
				buildings.add_beam(crown, tip, 0.075f * scale, 0.018f * scale, frond, 3.0f, 0.5f);
			}
			buildings.add_foliage_cluster(crown + Vector3(0, 0.04f * scale, 0), 0.10f * scale, 0.07f * scale, 0.10f * scale, 6, ShadeCol(frond, 1.1f), 3.0f);
		} else if (conifer) {
			// Alpine / Spruce Conifer: fluted bark trunk + 4 rotated dense foliage tiers
			Color bark(0.28f, 0.17f, 0.10f);
			buildings.add_prism_cone(base, 0.045f * scale, 0.022f * scale, 0.38f * scale, 6, bark, 4.0f, 0.2f);
			Color leaf = (climate == Godot3DClimate::Arctic && td.ground_kind == 4)
				? Color(0.18f * tint, 0.38f * tint, 0.32f * tint)
				: Color(0.10f * tint, 0.31f * tint, 0.13f * tint);
			buildings.add_prism_cone(base + Vector3(0, 0.15f * scale, 0), 0.21f * scale, 0.05f * scale, 0.24f * scale, 8, ShadeCol(leaf, 0.86f), 3.0f, 0.2f, rot0);
			buildings.add_prism_cone(base + Vector3(0, 0.28f * scale, 0), 0.17f * scale, 0.04f * scale, 0.22f * scale, 8, ShadeCol(leaf, 0.96f), 3.0f, 0.4f, rot0 + 0.39f);
			buildings.add_prism_cone(base + Vector3(0, 0.40f * scale, 0), 0.13f * scale, 0.02f * scale, 0.20f * scale, 7, leaf, 3.0f, 0.6f, rot0 + 0.78f);
			buildings.add_prism_cone(base + Vector3(0, 0.51f * scale, 0), 0.08f * scale, 0.004f, 0.18f * scale, 6, ShadeCol(leaf, 1.14f), 3.0f, 0.8f, rot0 + 1.1f);
		} else {
			// Broadleaf Oak / Maple / Birch: bark trunk + 3 overlapping leafy spheroid clusters
			bool is_birch = ((trnd >> 20) & 3) == 0;
			Color bark = is_birch ? Color(0.84f, 0.82f, 0.78f) : Color(0.32f, 0.20f, 0.12f);
			buildings.add_prism_cone(base, 0.045f * scale, 0.028f * scale, 0.28f * scale, 6, bark, 4.0f, is_birch ? 0.45f : 0.2f);
			Color leaf = Color(0.18f * tint, 0.45f * tint, 0.15f * tint);
			if (((trnd >> 22) & 7) == 0) { // occasional warm golden-olive deciduous accent
				leaf = Color(0.44f * tint, 0.46f * tint, 0.14f * tint);
			}
			buildings.add_foliage_cluster(base + Vector3(0, 0.34f * scale, 0), 0.19f * scale, 0.16f * scale, 0.19f * scale, 7, leaf, 3.0f, 0.1f, rot0);
			buildings.add_foliage_cluster(base + Vector3(0.08f * scale, 0.29f * scale, -0.06f * scale), 0.14f * scale, 0.12f * scale, 0.14f * scale, 6, ShadeCol(leaf, 0.94f), 3.0f, 0.3f, rot0 + 0.5f);
			buildings.add_foliage_cluster(base + Vector3(-0.07f * scale, 0.38f * scale, 0.06f * scale), 0.13f * scale, 0.12f * scale, 0.13f * scale, 6, ShadeCol(leaf, 1.10f), 3.0f, 0.6f, rot0 + 1.0f);
		}
	}
}

#include "openttd_airport_3d.inl"

void AddDetailedDepot(MeshData &terrain, MeshData &buildings, const Godot3DTileData &td, const Vector3 &tile_center)
{
	Color own_col = RgbToColor(td.owner_rgb);
	Vector3 fdir = DiagDirToVec3(td.dir); // points OUT of depot doorway
	Vector3 side = fdir.cross(Vector3(0, 1, 0)).normalized();
	bool along_x = std::abs(fdir.x) > 0.5f;

	auto add_local_box = [&](const Vector3 &origin, const Vector3 &ax_f, const Vector3 &ax_s,
		float l0, float l1, float s0, float s1, float y0, float y1, const Color &col, float mat_id, float det)
	{
		Vector3 p000 = origin + ax_f * l0 + ax_s * s0 + Vector3(0, y0, 0);
		Vector3 p100 = origin + ax_f * l1 + ax_s * s0 + Vector3(0, y0, 0);
		Vector3 p101 = origin + ax_f * l1 + ax_s * s1 + Vector3(0, y0, 0);
		Vector3 p001 = origin + ax_f * l0 + ax_s * s1 + Vector3(0, y0, 0);
		Vector3 p010 = origin + ax_f * l0 + ax_s * s0 + Vector3(0, y1, 0);
		Vector3 p110 = origin + ax_f * l1 + ax_s * s0 + Vector3(0, y1, 0);
		Vector3 p111 = origin + ax_f * l1 + ax_s * s1 + Vector3(0, y1, 0);
		Vector3 p011 = origin + ax_f * l0 + ax_s * s1 + Vector3(0, y1, 0);

		float dl = std::abs(l1 - l0), ds = std::abs(s1 - s0), dy = std::abs(y1 - y0);
		buildings.add_quad_facing(p010, p110, p111, p011, Vector3(0, 1, 0), col,
			Vector2(0, 0), Vector2(dl, 0), Vector2(dl, ds), Vector2(0, ds), mat_id, det);
		buildings.add_quad_facing(p000, p001, p101, p100, Vector3(0, -1, 0), ShadeCol(col, 0.72f),
			Vector2(0, 0), Vector2(0, ds), Vector2(dl, ds), Vector2(dl, 0), mat_id, det);
		buildings.add_quad_facing(p100, p101, p111, p110, ax_f, ShadeCol(col, 0.96f),
			Vector2(0, 0), Vector2(ds, 0), Vector2(ds, dy), Vector2(0, dy), mat_id, det);
		buildings.add_quad_facing(p001, p000, p010, p011, -ax_f, ShadeCol(col, 0.88f),
			Vector2(0, 0), Vector2(ds, 0), Vector2(ds, dy), Vector2(0, dy), mat_id, det);
		buildings.add_quad_facing(p001, p101, p111, p011, ax_s, ShadeCol(col, 0.94f),
			Vector2(0, 0), Vector2(dl, 0), Vector2(dl, dy), Vector2(0, dy), mat_id, det);
		buildings.add_quad_facing(p100, p000, p010, p110, -ax_s, ShadeCol(col, 0.90f),
			Vector2(0, 0), Vector2(dl, 0), Vector2(dl, dy), Vector2(0, dy), mat_id, det);
	};

	if (td.water_kind == 3) {
		// Open-front Ship Boathouse straddling the recessed water channel
		Vector3 depot_base = tile_center + Vector3(0, kWaterSurfaceOffset - 0.02f, 0);
		Color timber(0.56f, 0.42f, 0.28f);
		Color pier_stone(0.46f, 0.46f, 0.45f);
		Color roof_col = own_col.lerp(Color(0.28f, 0.36f, 0.46f), 0.45f);
		// Side piers & walls extending below water bed
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f, -0.36f, -0.24f, -0.14f, 0.44f, pier_stone, 7.0f, 0.0f);
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f,  0.24f,  0.36f, -0.14f, 0.44f, pier_stone, 7.0f, 0.0f);
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f, -0.35f, -0.25f,  0.08f, 0.46f, timber, 4.0f, 0.8f);
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f,  0.25f,  0.35f,  0.08f, 0.46f, timber, 4.0f, 0.8f);
		add_local_box(depot_base, fdir, side, -0.40f, -0.30f, -0.25f, 0.25f, 0.08f, 0.46f, timber, 4.0f, 0.8f);
		add_local_box(depot_base, fdir, side,  0.26f,  0.36f, -0.25f, 0.25f, 0.36f, 0.46f, own_col, 2.0f, 0.8f);
		Vector3 roof_c = depot_base - fdir * 0.02f + Vector3(0, 0.46f, 0);
		buildings.add_pitched_roof(roof_c, along_x ? 0.82f : 0.78f, along_x ? 0.78f : 0.82f, 0.22f, along_x, roof_col, 2.0f, 0.8f, &timber, 4.0f, 0.8f);
		return;
	}

	if (td.variant == 0) {
		// Train Depot: open-front brick/steel locomotive engine shed with visible tracks running inside
		Vector3 track_edge = tile_center + fdir * 0.50f;
		Vector3 track_back = tile_center - fdir * 0.30f;
		EmitRailAlongPolyline(terrain, buildings, {track_edge, track_back}, {side, side}, td.rail_type, false, false, true, false, 1.0f, 0.0f);

		bool is_futuristic = (td.rail_type >= 2);
		Color wall_c = is_futuristic ? Color(0.68f, 0.72f, 0.76f) : Color(0.58f, 0.28f, 0.22f);
		float wall_mat = is_futuristic ? 5.0f : 0.0f;
		float wall_det = is_futuristic ? 0.2f : 0.15f;
		Color plinth_c = is_futuristic ? Color(0.42f, 0.45f, 0.50f) : Color(0.62f, 0.60f, 0.56f);
		Color glass_c(0.18f, 0.32f, 0.48f);
		Color interior_c(0.06f, 0.06f, 0.08f);
		Color iron_c(0.16f, 0.17f, 0.20f);
		Color wood_door_c = is_futuristic ? Color(0.38f, 0.44f, 0.52f) : Color(0.46f, 0.27f, 0.16f);
		Color roof_c = own_col.lerp(is_futuristic ? Color(0.28f, 0.34f, 0.42f) : Color(0.32f, 0.24f, 0.22f), 0.48f);

		// Side walls (open along center [-0.18..+0.18] for locomotives)
		add_local_box(tile_center, fdir, side, -0.42f, 0.35f, -0.34f, -0.23f, 0.00f, 0.10f, plinth_c, 7.0f, 0.0f);
		add_local_box(tile_center, fdir, side, -0.42f, 0.35f,  0.23f,  0.34f, 0.00f, 0.10f, plinth_c, 7.0f, 0.0f);
		add_local_box(tile_center, fdir, side, -0.42f, 0.35f, -0.33f, -0.23f, 0.10f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side, -0.42f, 0.35f,  0.23f,  0.33f, 0.10f, 0.52f, wall_c, wall_mat, wall_det);

		// Rear wall + dark interior liner so looking through the portal shows shed depth
		add_local_box(tile_center, fdir, side, -0.42f, -0.34f, -0.23f, 0.23f, 0.00f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side, -0.34f, -0.32f, -0.22f, 0.22f, 0.02f, 0.43f, interior_c, 5.0f, 0.1f);
		add_local_box(tile_center, fdir, side, -0.32f,  0.26f, -0.22f, 0.22f, 0.43f, 0.45f, interior_c, 5.0f, 0.1f);

		// Front portal jamb piers & overhead lintel framing open 0.36w x 0.42h locomotive entrance
		add_local_box(tile_center, fdir, side,  0.26f, 0.36f, -0.33f, -0.18f, 0.00f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side,  0.26f, 0.36f,  0.18f,  0.33f, 0.00f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side,  0.26f, 0.37f, -0.23f,  0.23f, 0.42f, 0.46f, plinth_c, 7.0f, 0.0f);
		add_local_box(tile_center, fdir, side,  0.26f, 0.37f, -0.34f,  0.34f, 0.46f, 0.52f, own_col, 0.0f, 0.2f);

		// Yellow/black safety clearance posts flanking the portal opening
		add_local_box(tile_center, fdir, side, 0.35f, 0.38f, -0.19f, -0.165f, 0.00f, 0.38f, Color(0.95f, 0.78f, 0.16f), 5.0f, 0.8f);
		add_local_box(tile_center, fdir, side, 0.35f, 0.38f,  0.165f, 0.19f, 0.00f, 0.38f, Color(0.95f, 0.78f, 0.16f), 5.0f, 0.8f);

		// 3 industrial workshop windows along both side walls
		for (int w = 0; w < 3; w++) {
			float l0 = -0.28f + static_cast<float>(w) * 0.21f;
			float l1 = l0 + 0.13f;
			add_local_box(tile_center, fdir, side, l0, l1, -0.338f, -0.325f, 0.21f, 0.40f, glass_c, 6.0f, 0.2f);
			add_local_box(tile_center, fdir, side, l0, l1,  0.325f,  0.338f, 0.21f, 0.40f, glass_c, 6.0f, 0.2f);
			add_local_box(tile_center, fdir, side, l0 - 0.01f, l1 + 0.01f, -0.345f, -0.325f, 0.18f, 0.21f, plinth_c, 7.0f, 0.0f);
			add_local_box(tile_center, fdir, side, l0 - 0.01f, l1 + 0.01f,  0.325f,  0.345f, 0.18f, 0.21f, plinth_c, 7.0f, 0.0f);
		}

		// Swung-open double doors angled outward beside the exit apron
		float swing = 0.46f;
		Vector3 d_l_f = (fdir * std::cos(swing) - side * std::sin(swing)).normalized();
		Vector3 d_l_s = d_l_f.cross(Vector3(0, 1, 0)).normalized();
		Vector3 hinge_l = tile_center + fdir * 0.365f - side * 0.185f;
		add_local_box(hinge_l, d_l_f, d_l_s, 0.0f, 0.14f, -0.015f, 0.015f, 0.02f, 0.40f, wood_door_c, 4.0f, 0.8f);

		Vector3 d_r_f = (fdir * std::cos(swing) + side * std::sin(swing)).normalized();
		Vector3 d_r_s = d_r_f.cross(Vector3(0, 1, 0)).normalized();
		Vector3 hinge_r = tile_center + fdir * 0.365f + side * 0.185f;
		add_local_box(hinge_r, d_r_f, d_r_s, 0.0f, 0.14f, -0.015f, 0.015f, 0.02f, 0.40f, wood_door_c, 4.0f, 0.8f);

		// Pitched engine-shed roof + raised clerestory smoke monitor
		Vector3 shed_c = tile_center - fdir * 0.035f;
		buildings.add_pitched_roof(shed_c + Vector3(0, 0.52f, 0),
			along_x ? 0.84f : 0.72f, along_x ? 0.72f : 0.84f, 0.21f, along_x, roof_c, 2.0f, 0.8f, &wall_c, wall_mat, wall_det);
		add_local_box(shed_c, fdir, side, -0.26f, 0.26f, -0.10f, 0.10f, 0.67f, 0.76f, iron_c, 5.0f, 0.8f);
		buildings.add_pitched_roof(shed_c + Vector3(0, 0.76f, 0),
			along_x ? 0.58f : 0.26f, along_x ? 0.26f : 0.58f, 0.07f, along_x, own_col, 2.0f, 0.8f);

		// Smoke exhaust chimney for steam/diesel/electric rail sheds
		if (!is_futuristic) {
			Vector3 chim_c = tile_center - fdir * 0.26f + side * 0.20f;
			buildings.add_box(chim_c + Vector3(0, 0.68f, 0), Vector3(0.11f, 0.34f, 0.11f), Color(0.44f, 0.22f, 0.18f), 0.0f, 0.15f);
			buildings.add_prism_cone(chim_c + Vector3(0, 0.85f, 0), 0.048f, 0.038f, 0.18f, 8, iron_c, 5.0f, 0.8f);
			buildings.add_prism_cone(chim_c + Vector3(0, 1.03f, 0), 0.055f, 0.055f, 0.025f, 8, iron_c, 5.0f, 0.8f);
		}

		// Trackside depot exit signal post + green clearance lamp beside front apron
		Vector3 sig_p = tile_center + fdir * 0.44f - side * 0.26f;
		buildings.add_box(sig_p + Vector3(0, 0.16f, 0), Vector3(0.03f, 0.32f, 0.03f), iron_c, 5.0f, 0.8f);
		buildings.add_box(sig_p + Vector3(0, 0.30f, 0), Vector3(0.06f, 0.07f, 0.06f), Color(0.18f, 0.92f, 0.34f), 6.0f, 0.9f);
	} else {
		// Open-front Road / Tram Garage Depot with visible rolled-up shutter & apron road
		Vector3 p_edge = tile_center + fdir * 0.50f;
		Vector3 p_door = tile_center + fdir * 0.05f;
		EmitRoadSegment3D(terrain, p_edge, p_door, td.has_tram, true, false, 0.0f);

		Color wall_c(0.66f, 0.52f, 0.44f);
		Color trim_c(0.54f, 0.53f, 0.50f);
		Color shutter_c(0.42f, 0.46f, 0.52f);
		Color interior_c(0.07f, 0.07f, 0.09f);
		Color glass_c(0.20f, 0.34f, 0.50f);

		add_local_box(tile_center, fdir, side, -0.38f, 0.30f, -0.33f, -0.23f, 0.00f, 0.46f, wall_c, 0.0f, 0.15f);
		add_local_box(tile_center, fdir, side, -0.38f, 0.30f,  0.23f,  0.33f, 0.00f, 0.46f, wall_c, 0.0f, 0.15f);
		add_local_box(tile_center, fdir, side, -0.38f, -0.30f, -0.23f,  0.23f, 0.00f, 0.46f, wall_c, 0.0f, 0.15f);
		add_local_box(tile_center, fdir, side, -0.30f, -0.28f, -0.22f,  0.22f, 0.02f, 0.36f, interior_c, 5.0f, 0.1f);
		add_local_box(tile_center, fdir, side,  0.22f,  0.31f, -0.23f,  0.23f, 0.34f, 0.42f, shutter_c, 2.0f, 0.8f);
		add_local_box(tile_center, fdir, side,  0.22f,  0.31f, -0.34f,  0.34f, 0.42f, 0.46f, own_col, 0.0f, 0.2f);
		add_local_box(tile_center, fdir, side, -0.18f,  0.14f, -0.338f, -0.325f, 0.20f, 0.35f, glass_c, 6.0f, 0.2f);
		add_local_box(tile_center, fdir, side, -0.18f,  0.14f,  0.325f,  0.338f, 0.20f, 0.35f, glass_c, 6.0f, 0.2f);

		Vector3 shed_c = tile_center - fdir * 0.04f;
		buildings.add_pitched_roof(shed_c + Vector3(0, 0.46f, 0),
			along_x ? 0.76f : 0.74f, along_x ? 0.74f : 0.76f, 0.20f, along_x,
			own_col.lerp(Color(0.45f, 0.26f, 0.22f), 0.42f), 2.0f, 0.8f, &trim_c, 5.0f, 0.1f);
	}
}

template <typename NeighborFn>
void AddDetailedStation(MeshData &buildings, MeshData &terrain, const Godot3DTileData &td, const Vector3 &tile_center, int tx, int ty, const NeighborFn &get_neighbor)
{
	Color own_col = RgbToColor(td.owner_rgb);
	uint32_t rnd = HashTileCoord(tx, ty);

	switch (td.station_kind) {
		case Godot3DStationKind::Rail:
		case Godot3DStationKind::RailWaypoint: {
			bool along_x = (td.dir == 0);
			Vector3 side = along_x ? Vector3(0, 0, 0.33f) : Vector3(0.33f, 0, 0);
			Vector3 along = along_x ? Vector3(1, 0, 0) : Vector3(0, 0, 1);
			Color plat(0.72f, 0.71f, 0.68f);
			Color stripe_y(0.92f, 0.78f, 0.18f);
			Vector3 ps = along_x ? Vector3(0.96f, 0.14f, 0.24f) : Vector3(0.24f, 0.14f, 0.96f);
			buildings.add_box(tile_center + side + Vector3(0, 0.07f, 0), ps, plat, 5.0f, 0.1f);
			buildings.add_box(tile_center - side + Vector3(0, 0.07f, 0), ps, plat, 5.0f, 0.1f);
			// Yellow platform edge safety stripes
			Vector3 sy = along_x ? Vector3(0.96f, 0.01f, 0.03f) : Vector3(0.03f, 0.01f, 0.96f);
			buildings.add_box(tile_center + side * 0.68f + Vector3(0, 0.145f, 0), sy, stripe_y, 0.0f);
			buildings.add_box(tile_center - side * 0.68f + Vector3(0, 0.145f, 0), sy, stripe_y, 0.0f);

			if (td.station_kind == Godot3DStationKind::Rail) {
				// Steel support columns + company fascia beams + vaulted glass/steel canopy roof
				Color steel(0.34f, 0.38f, 0.44f);
				for (int s = -1; s <= 1; s += 2) {
					Vector3 col_pos = tile_center + side * static_cast<float>(s) * 0.95f;
					buildings.add_box(col_pos + Vector3(0, 0.27f, 0), Vector3(0.05f, 0.28f, 0.05f), steel, 5.0f, 0.8f);
				}
				Color roof_col = own_col.lerp(Color(0.86f, 0.88f, 0.92f), 0.35f);
				buildings.add_pitched_roof(tile_center + Vector3(0, 0.40f, 0), along_x ? 0.94f : 0.84f, along_x ? 0.84f : 0.94f, 0.16f, along_x,
					Color(0.45f, 0.66f, 0.80f), 6.0f, 0.2f, &roof_col, 5.0f, 0.8f);
				// Ticket kiosk house on alternating tiles
				if ((rnd & 1) == 0) {
					buildings.add_box(tile_center + side + Vector3(0, 0.24f, 0) + along * 0.15f,
						along_x ? Vector3(0.32f, 0.20f, 0.16f) : Vector3(0.16f, 0.20f, 0.32f), Color(0.74f, 0.44f, 0.34f), 0.0f, 0.15f);
				}
			}
			break;
		}
		case Godot3DStationKind::Truck:
		case Godot3DStationKind::Bus:
		case Godot3DStationKind::RoadWaypoint: {
			if (td.variant == 1) {
				// Drive-through stop: through road is drawn by BuildRoadAndTram; place shelters/platforms neatly on both sides
				bool along_x = (td.dir == 0);
				Vector3 side_v = along_x ? Vector3(0, 0, 0.37f) : Vector3(0.37f, 0, 0);
				Vector3 plat_sz = along_x ? Vector3(0.92f, 0.08f, 0.16f) : Vector3(0.16f, 0.08f, 0.92f);
				Vector3 booth_sz = along_x ? Vector3(0.56f, 0.24f, 0.12f) : Vector3(0.12f, 0.24f, 0.56f);
				Vector3 roof_sz = along_x ? Vector3(0.64f, 0.04f, 0.22f) : Vector3(0.22f, 0.04f, 0.64f);
				buildings.add_box(tile_center + side_v + Vector3(0, 0.04f, 0), plat_sz, Color(0.66f, 0.65f, 0.62f), 5.0f, 0.1f);
				buildings.add_box(tile_center - side_v + Vector3(0, 0.04f, 0), plat_sz, Color(0.66f, 0.65f, 0.62f), 5.0f, 0.1f);
				if (td.station_kind != Godot3DStationKind::RoadWaypoint) {
					Color booth_col = (td.station_kind == Godot3DStationKind::Bus) ? Color(0.30f, 0.54f, 0.72f) : Color(0.72f, 0.50f, 0.38f);
					buildings.add_box(tile_center + side_v * 1.04f + Vector3(0, 0.20f, 0), booth_sz, booth_col, 6.0f, 0.2f);
					buildings.add_box(tile_center + side_v * 0.96f + Vector3(0, 0.34f, 0), roof_sz, own_col, 2.0f, 0.8f);
				}
			} else {
				// Bay stop: entrance arm faces DiagDir(td.dir); terminal/loading shed sits cleanly toward the back half
				Vector3 fdir = DiagDirToVec3(td.dir);
				bool along_x = std::abs(fdir.x) > 0.5f;
				Vector3 back_c = tile_center - fdir * 0.18f;
				terrain.add_box(tile_center + Vector3(0, 0.014f, 0), Vector3(0.86f, 0.028f, 0.86f), Color(0.24f, 0.25f, 0.28f), 6.0f);
				buildings.add_box(back_c + Vector3(0, 0.18f, 0),
					along_x ? Vector3(0.42f, 0.30f, 0.68f) : Vector3(0.68f, 0.30f, 0.42f), Color(0.72f, 0.50f, 0.38f), 0.0f, 0.15f);
				buildings.add_box(tile_center + Vector3(0, 0.35f, 0) - fdir * 0.08f,
					along_x ? Vector3(0.62f, 0.05f, 0.74f) : Vector3(0.74f, 0.05f, 0.62f), own_col, 2.0f, 0.8f);
				buildings.add_box(back_c + fdir * 0.21f + Vector3(0, 0.15f, 0),
					along_x ? Vector3(0.03f, 0.20f, 0.38f) : Vector3(0.38f, 0.20f, 0.03f), Color(0.32f, 0.56f, 0.74f), 6.0f, 0.2f);
			}
			break;
		}
		case Godot3DStationKind::Airport:
			AddDetailedAirportTile(buildings, terrain, td, tile_center, tx, ty, get_neighbor);
			break;
		case Godot3DStationKind::Dock: {
			// Wooden pier decking + harbor warehouse + crane + cargo containers
			buildings.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.84f, 0.18f, 0.84f), Color(0.52f, 0.40f, 0.26f), 4.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.14f, 0.36f, -0.12f), Vector3(0.44f, 0.20f, 0.42f), Color(0.68f, 0.36f, 0.28f), 0.0f, 0.15f);
			buildings.add_pitched_roof(tile_center + Vector3(-0.14f, 0.46f, -0.12f), 0.48f, 0.46f, 0.14f, true, own_col, 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.24f, 0.44f, 0.18f), Vector3(0.06f, 0.36f, 0.06f), own_col, 5.0f, 0.8f);
			buildings.add_beam(tile_center + Vector3(0.24f, 0.60f, 0.18f), tile_center + Vector3(-0.05f, 0.72f, 0.36f), 0.04f, 0.04f, own_col, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.18f, 0.31f, -0.18f), Vector3(0.18f, 0.09f, 0.28f), Color(0.22f, 0.52f, 0.66f), 2.0f, 0.8f);
			break;
		}
		case Godot3DStationKind::Buoy:
			buildings.add_prism_cone(tile_center + Vector3(0, kWaterSurfaceOffset - 0.02f, 0), 0.15f, 0.05f, 0.32f, 8, Color(0.92f, 0.24f, 0.18f), 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0, kWaterSurfaceOffset + 0.32f, 0), Vector3(0.05f, 0.06f, 0.05f), Color(1.0f, 0.88f, 0.25f), 6.0f, 0.9f);
			break;
		default:
			break;
	}
}

#include "openttd_industries_3d.inl"

void UpdateMultiMeshList(MultiMeshInstance3D *node, const std::vector<std::pair<Transform3D, Color>> &items)
{
	if (node == nullptr) return;
	Ref<MultiMesh> mm = node->get_multimesh();
	if (mm.is_null()) return;
	int count = static_cast<int>(items.size());
	if (mm->get_instance_count() < count) {
		mm->set_instance_count(std::max(count, 64));
	}
	mm->set_visible_instance_count(count);
	for (int i = 0; i < count; i++) {
		mm->set_instance_transform(i, items[i].first);
		mm->set_instance_custom_data(i, items[i].second);
	}
}

} // namespace

uint64_t OpenTTDWorld3D::MakeChunkKey(int cx, int cy)
{
	return (static_cast<uint64_t>(static_cast<uint32_t>(cx)) << 32) | static_cast<uint64_t>(static_cast<uint32_t>(cy));
}

void OpenTTDWorld3D::_bind_methods()
{
	ClassDB::bind_method(D_METHOD("sync_from_openttd", "delta"), &OpenTTDWorld3D::sync_from_openttd);
	ClassDB::bind_method(D_METHOD("orbit_camera", "delta_yaw_deg", "delta_pitch_deg"), &OpenTTDWorld3D::orbit_camera);
	ClassDB::bind_method(D_METHOD("rotate_camera_step", "step_deg"), &OpenTTDWorld3D::rotate_camera_step);
	ClassDB::bind_method(D_METHOD("pan_camera_screen", "delta_x_px", "delta_y_px"), &OpenTTDWorld3D::pan_camera_screen);
	ClassDB::bind_method(D_METHOD("pan_camera_relative", "right_tiles", "forward_tiles"), &OpenTTDWorld3D::pan_camera_relative);
	ClassDB::bind_method(D_METHOD("zoom_camera", "factor"), &OpenTTDWorld3D::zoom_camera);
	ClassDB::bind_method(D_METHOD("set_camera_preset", "preset"), &OpenTTDWorld3D::set_camera_preset);
	ClassDB::bind_method(D_METHOD("set_camera_angles", "yaw_deg", "pitch_deg", "distance"), &OpenTTDWorld3D::set_camera_angles);
	ClassDB::bind_method(D_METHOD("jump_to_tile", "tx", "ty"), &OpenTTDWorld3D::jump_to_tile);
	ClassDB::bind_method(D_METHOD("get_camera_angles"), &OpenTTDWorld3D::get_camera_angles);
	ClassDB::bind_method(D_METHOD("raycast_screen", "screen_pos"), &OpenTTDWorld3D::raycast_screen);
	ClassDB::bind_method(D_METHOD("get_visible_labels"), &OpenTTDWorld3D::get_visible_labels);
	ClassDB::bind_method(D_METHOD("is_town_view_open", "town_id"), &OpenTTDWorld3D::is_town_view_open, DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("get_stats"), &OpenTTDWorld3D::get_stats);
	ClassDB::bind_method(D_METHOD("get_industries"), &OpenTTDWorld3D::get_industries);
	ClassDB::bind_method(D_METHOD("get_transport_samples"), &OpenTTDWorld3D::get_transport_samples);
	ClassDB::bind_method(D_METHOD("get_house_samples"), &OpenTTDWorld3D::get_house_samples);
	ClassDB::bind_method(D_METHOD("get_water_samples"), &OpenTTDWorld3D::get_water_samples);
	ClassDB::bind_method(D_METHOD("get_text_effects"), &OpenTTDWorld3D::get_text_effects);
	ClassDB::bind_method(D_METHOD("get_vehicle_samples"), &OpenTTDWorld3D::get_vehicle_samples);
	ClassDB::bind_method(D_METHOD("spawn_wagon_showcase_at", "tx", "ty"), &OpenTTDWorld3D::spawn_wagon_showcase_at);
	ClassDB::bind_method(D_METHOD("spawn_aircraft_showcase_at", "tx", "ty"), &OpenTTDWorld3D::spawn_aircraft_showcase_at);
	ClassDB::bind_method(D_METHOD("spawn_truck_showcase_at", "tx", "ty"), &OpenTTDWorld3D::spawn_truck_showcase_at);
	ClassDB::bind_method(D_METHOD("spawn_tram_showcase_at", "tx", "ty"), &OpenTTDWorld3D::spawn_tram_showcase_at);
	ClassDB::bind_method(D_METHOD("setup_urbanist_demo"), &OpenTTDWorld3D::setup_urbanist_demo);
	ClassDB::bind_method(D_METHOD("open_urbanist_window", "mode", "arg1", "arg2"), &OpenTTDWorld3D::open_urbanist_window);
	ClassDB::bind_method(D_METHOD("get_tile_info", "tx", "ty"), &OpenTTDWorld3D::get_tile_info);
	ClassDB::bind_method(D_METHOD("is_world_ready"), &OpenTTDWorld3D::is_world_ready);
	ClassDB::bind_method(D_METHOD("get_active_subviewport_count"), &OpenTTDWorld3D::get_active_subviewport_count);

	ClassDB::bind_method(D_METHOD("set_underground_view", "enabled", "active_level"), &OpenTTDWorld3D::set_underground_view, DEFVAL(0));
	ClassDB::bind_method(D_METHOD("is_underground_view"), &OpenTTDWorld3D::is_underground_view);
	ClassDB::bind_method(D_METHOD("get_underground_level"), &OpenTTDWorld3D::get_underground_level);
	ClassDB::bind_method(D_METHOD("set_metro_tool", "tool", "axis", "length", "dir"), &OpenTTDWorld3D::set_metro_tool, DEFVAL(0), DEFVAL(2), DEFVAL(0));
	ClassDB::bind_method(D_METHOD("get_metro_tool"), &OpenTTDWorld3D::get_metro_tool);
	ClassDB::bind_method(D_METHOD("is_metro_tool_active"), &OpenTTDWorld3D::is_metro_tool_active);
	ClassDB::bind_method(D_METHOD("set_metro_pick_line", "line_id"), &OpenTTDWorld3D::set_metro_pick_line);
	ClassDB::bind_method(D_METHOD("get_metro_pick_line"), &OpenTTDWorld3D::get_metro_pick_line);
	ClassDB::bind_method(D_METHOD("clear_metro_tools"), &OpenTTDWorld3D::clear_metro_tools);
	ClassDB::bind_method(D_METHOD("raycast_metro_tile", "screen_pos", "level"), &OpenTTDWorld3D::raycast_metro_tile, DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("raycast_metro_depot", "screen_pos"), &OpenTTDWorld3D::raycast_metro_depot);
	ClassDB::bind_method(D_METHOD("try_click_metro_depot", "screen_pos"), &OpenTTDWorld3D::try_click_metro_depot);
	ClassDB::bind_method(D_METHOD("project_metro_tile_to_screen", "tx", "ty", "level"), &OpenTTDWorld3D::project_metro_tile_to_screen);
	ClassDB::bind_method(D_METHOD("raycast_metro_train", "screen_pos"), &OpenTTDWorld3D::raycast_metro_train);
	ClassDB::bind_method(D_METHOD("try_click_metro_train", "screen_pos"), &OpenTTDWorld3D::try_click_metro_train);
	ClassDB::bind_method(D_METHOD("project_metro_train_to_screen", "train_id"), &OpenTTDWorld3D::project_metro_train_to_screen);
	ClassDB::bind_method(D_METHOD("get_metro_train_info", "train_id"), &OpenTTDWorld3D::get_metro_train_info);
	ClassDB::bind_method(D_METHOD("metro_toggle_train_stopped", "train_id"), &OpenTTDWorld3D::metro_toggle_train_stopped);
	ClassDB::bind_method(D_METHOD("metro_reverse_train", "train_id"), &OpenTTDWorld3D::metro_reverse_train);
	ClassDB::bind_method(D_METHOD("metro_rename_train", "train_id", "name"), &OpenTTDWorld3D::metro_rename_train);
	ClassDB::bind_method(D_METHOD("jump_to_metro_train", "train_id"), &OpenTTDWorld3D::jump_to_metro_train);
	ClassDB::bind_method(D_METHOD("set_follow_metro_train", "train_id"), &OpenTTDWorld3D::set_follow_metro_train);
	ClassDB::bind_method(D_METHOD("get_follow_metro_train"), &OpenTTDWorld3D::get_follow_metro_train);
	ClassDB::bind_method(D_METHOD("set_metro_preview_train", "train_id"), &OpenTTDWorld3D::set_metro_preview_train);
	ClassDB::bind_method(D_METHOD("get_metro_preview_texture"), &OpenTTDWorld3D::get_metro_preview_texture);
	ClassDB::bind_method(D_METHOD("update_metro_hover", "screen_pos"), &OpenTTDWorld3D::update_metro_hover);
	ClassDB::bind_method(D_METHOD("handle_metro_mouse_button", "screen_pos", "pressed"), &OpenTTDWorld3D::handle_metro_mouse_button);

	ClassDB::bind_method(D_METHOD("get_metro_lines"), &OpenTTDWorld3D::get_metro_lines);
	ClassDB::bind_method(D_METHOD("get_metro_catalog"), &OpenTTDWorld3D::get_metro_catalog);
	ClassDB::bind_method(D_METHOD("get_metro_trains"), &OpenTTDWorld3D::get_metro_trains);
	ClassDB::bind_method(D_METHOD("get_metro_station_at_tile", "tx", "ty", "level"), &OpenTTDWorld3D::get_metro_station_at_tile, DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("metro_build_tunnel", "x0", "y0", "x1", "y1", "level"), &OpenTTDWorld3D::metro_build_tunnel);
	ClassDB::bind_method(D_METHOD("metro_build_station", "tx", "ty", "level", "axis", "length"), &OpenTTDWorld3D::metro_build_station);
	ClassDB::bind_method(D_METHOD("metro_build_ramp", "tx", "ty", "dir"), &OpenTTDWorld3D::metro_build_ramp);
	ClassDB::bind_method(D_METHOD("metro_build_depot", "tx", "ty", "level", "dir"), &OpenTTDWorld3D::metro_build_depot);
	ClassDB::bind_method(D_METHOD("metro_demolish", "tx", "ty", "level"), &OpenTTDWorld3D::metro_demolish);
	ClassDB::bind_method(D_METHOD("metro_create_line", "name", "color_index"), &OpenTTDWorld3D::metro_create_line);
	ClassDB::bind_method(D_METHOD("metro_delete_line", "line_id"), &OpenTTDWorld3D::metro_delete_line);
	ClassDB::bind_method(D_METHOD("metro_add_line_stop", "line_id", "station_id"), &OpenTTDWorld3D::metro_add_line_stop);
	ClassDB::bind_method(D_METHOD("metro_remove_line_stop", "line_id", "stop_idx"), &OpenTTDWorld3D::metro_remove_line_stop);
	ClassDB::bind_method(D_METHOD("metro_toggle_line_loop", "line_id"), &OpenTTDWorld3D::metro_toggle_line_loop);
	ClassDB::bind_method(D_METHOD("metro_set_line_color", "line_id", "color_index"), &OpenTTDWorld3D::metro_set_line_color);
	ClassDB::bind_method(D_METHOD("metro_buy_train", "line_id", "model"), &OpenTTDWorld3D::metro_buy_train);
	ClassDB::bind_method(D_METHOD("metro_sell_train", "train_id"), &OpenTTDWorld3D::metro_sell_train);
	ClassDB::bind_method(D_METHOD("get_last_metro_error"), &OpenTTDWorld3D::get_last_metro_error);

	ADD_SIGNAL(MethodInfo("underground_view_changed", PropertyInfo(Variant::BOOL, "enabled"), PropertyInfo(Variant::INT, "active_level")));
	ADD_SIGNAL(MethodInfo("metro_feedback", PropertyInfo(Variant::BOOL, "ok"), PropertyInfo(Variant::STRING, "message")));
	ADD_SIGNAL(MethodInfo("metro_changed"));
	ADD_SIGNAL(MethodInfo("metro_depot_clicked", PropertyInfo(Variant::INT, "tx"), PropertyInfo(Variant::INT, "ty"), PropertyInfo(Variant::INT, "level")));
	ADD_SIGNAL(MethodInfo("metro_train_clicked", PropertyInfo(Variant::INT, "train_id")));
}

void OpenTTDWorld3D::_ready()
{
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}

	this->SetupMaterials();
	this->SetupEnvironmentAndLights();

	this->chunks_root = memnew(Node3D);
	this->chunks_root->set_name("Chunks");
	this->add_child(this->chunks_root);

	this->SetupVehicleMultiMeshes();
	this->SetupSelectionHighlight();
	this->SetupSubViewports();

	this->labels_layer = memnew(Control);
	this->labels_layer->set_name("WorldLabels");
	this->labels_layer->set_anchors_preset(Control::PRESET_FULL_RECT);
	this->labels_layer->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	this->add_child(this->labels_layer);

	this->camera = memnew(Camera3D);
	this->camera->set_name("WorldCamera");
	this->camera->set_fov(42.0f);
	this->camera->set_near(0.25f);
	this->camera->set_far(600.0f);
	this->camera->set_cull_mask(this->underground_view_enabled ? 3u : 1u);
	this->camera->set_current(true);
	this->add_child(this->camera);

	this->UpdateCameraTransform(1.0);
}

void OpenTTDWorld3D::SetupMaterials()
{
	ResourceLoader *loader = ResourceLoader::get_singleton();

	Ref<Shader> terrain_shader = loader->load("res://shaders/openttd_terrain_3d.gdshader");
	this->terrain_mat.instantiate();
	if (terrain_shader.is_valid()) this->terrain_mat->set_shader(terrain_shader);

	Ref<Shader> water_shader = loader->load("res://shaders/openttd_water_3d.gdshader");
	this->water_mat.instantiate();
	if (water_shader.is_valid()) this->water_mat->set_shader(water_shader);

	Ref<Shader> building_shader = loader->load("res://shaders/openttd_building_3d.gdshader");
	this->building_mat.instantiate();
	if (building_shader.is_valid()) this->building_mat->set_shader(building_shader);

	Ref<Shader> vehicle_shader = loader->load("res://shaders/openttd_vehicle_3d.gdshader");
	this->vehicle_mat.instantiate();
	if (vehicle_shader.is_valid()) this->vehicle_mat->set_shader(vehicle_shader);

	this->selection_mat.instantiate();
	this->selection_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	this->selection_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	this->selection_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	this->selection_mat->set_albedo(Color(1.0f, 1.0f, 1.0f, 0.82f));

	this->selection_red_mat.instantiate();
	this->selection_red_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	this->selection_red_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	this->selection_red_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	this->selection_red_mat->set_albedo(Color(1.0f, 1.0f, 1.0f, 0.88f));

	this->coverage_mat.instantiate();
	this->coverage_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	this->coverage_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	this->coverage_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	this->coverage_mat->set_albedo(Color(1.0f, 1.0f, 1.0f, 1.0f));
	this->coverage_mat->set_render_priority(2);

	Ref<Shader> xray_shader = loader->load("res://shaders/openttd_xray_3d.gdshader");
	this->terrain_xray_mat.instantiate();
	if (xray_shader.is_valid()) this->terrain_xray_mat->set_shader(xray_shader);
	this->terrain_xray_mat->set_shader_parameter("xray_alpha", 0.25f);
	this->terrain_xray_mat->set_shader_parameter("grid_alpha", 0.36f);
	this->terrain_xray_mat->set_shader_parameter("tint_color", Color(0.40f, 0.68f, 0.94f));
	this->terrain_xray_mat->set_shader_parameter("building_mode", 0.0f);
	this->terrain_xray_mat->set_render_priority(2);

	this->water_xray_mat.instantiate();
	if (xray_shader.is_valid()) this->water_xray_mat->set_shader(xray_shader);
	this->water_xray_mat->set_shader_parameter("xray_alpha", 0.22f);
	this->water_xray_mat->set_shader_parameter("grid_alpha", 0.15f);
	this->water_xray_mat->set_shader_parameter("tint_color", Color(0.18f, 0.56f, 0.90f));
	this->water_xray_mat->set_shader_parameter("building_mode", 0.0f);
	this->water_xray_mat->set_render_priority(2);

	this->building_xray_mat.instantiate();
	if (xray_shader.is_valid()) this->building_xray_mat->set_shader(xray_shader);
	this->building_xray_mat->set_shader_parameter("xray_alpha", 0.14f);
	this->building_xray_mat->set_shader_parameter("grid_alpha", 0.0f);
	this->building_xray_mat->set_shader_parameter("tint_color", Color(0.55f, 0.78f, 1.0f));
	this->building_xray_mat->set_shader_parameter("building_mode", 1.0f);
	this->building_xray_mat->set_render_priority(2);

	this->metro_active_mat.instantiate();
	if (building_shader.is_valid()) this->metro_active_mat->set_shader(building_shader);

	this->metro_dim_mat.instantiate();
	this->metro_dim_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	this->metro_dim_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	this->metro_dim_mat->set_albedo(Color(0.36f, 0.44f, 0.60f, 1.0f));
}

void OpenTTDWorld3D::SetupEnvironmentAndLights()
{
	this->sky_mat.instantiate();
	this->sky_mat->set_sky_top_color(Color(0.24f, 0.52f, 0.88f));
	this->sky_mat->set_sky_horizon_color(Color(0.70f, 0.84f, 0.96f));
	this->sky_mat->set_ground_bottom_color(Color(0.22f, 0.30f, 0.22f));
	this->sky_mat->set_ground_horizon_color(Color(0.62f, 0.76f, 0.86f));

	Ref<Sky> sky;
	sky.instantiate();
	sky->set_material(this->sky_mat);

	this->env_res.instantiate();
	this->env_res->set_background(Environment::BG_SKY);
	this->env_res->set_sky(sky);
	this->env_res->set_ambient_source(Environment::AMBIENT_SOURCE_SKY);
	this->env_res->set_ambient_light_energy(0.32f);
	this->env_res->set_ambient_light_sky_contribution(0.45f);
	this->env_res->set_tonemapper(Environment::TONE_MAPPER_ACES);
	this->env_res->set_tonemap_exposure(0.96f);
	this->env_res->set_ssao_enabled(true);
	this->env_res->set_ssao_radius(0.65f);
	this->env_res->set_ssao_intensity(1.35f);
	this->env_res->set_ssao_power(1.30f);
	this->env_res->set_ssao_detail(0.70f);
	this->env_res->set_glow_enabled(true);
	this->env_res->set_glow_intensity(0.32f);
	this->env_res->set_glow_normalized(true);
	this->env_res->set_fog_enabled(true);
	this->env_res->set_fog_density(0.0014f);
	this->env_res->set_fog_light_color(Color(0.68f, 0.80f, 0.92f));

	this->world_env = memnew(WorldEnvironment);
	this->world_env->set_name("WorldEnvironment");
	this->world_env->set_environment(this->env_res);
	this->add_child(this->world_env);

	this->sun_light = memnew(DirectionalLight3D);
	this->sun_light->set_name("SunLight");
	this->sun_light->set_rotation_degrees(Vector3(-38.0f, 40.0f, 0.0f));
	this->sun_light->set_color(Color(1.0f, 0.95f, 0.88f));
	this->sun_light->set_param(Light3D::PARAM_ENERGY, 1.48f);
	this->sun_light->set_shadow(true);
	this->sun_light->set_shadow_mode(DirectionalLight3D::SHADOW_PARALLEL_4_SPLITS);
	this->sun_light->set_blend_splits(true);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, 135.0f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_SPLIT_1_OFFSET, 0.08f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_SPLIT_2_OFFSET, 0.22f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_SPLIT_3_OFFSET, 0.50f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_BLUR, 1.4f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_BIAS, 0.03f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_NORMAL_BIAS, 1.15f);
	this->add_child(this->sun_light);

	this->fill_light = memnew(DirectionalLight3D);
	this->fill_light->set_name("FillLight");
	this->fill_light->set_rotation_degrees(Vector3(-32.0f, -140.0f, 0.0f));
	this->fill_light->set_color(Color(0.68f, 0.82f, 1.0f));
	this->fill_light->set_param(Light3D::PARAM_ENERGY, 0.25f);
	this->fill_light->set_shadow(false);
	this->add_child(this->fill_light);
}

void OpenTTDWorld3D::UpdateClimateVisuals(Godot3DClimate climate)
{
	if (this->sky_mat.is_null() || this->env_res.is_null()) return;
	switch (climate) {
		case Godot3DClimate::Arctic:
			this->sky_mat->set_sky_top_color(Color(0.32f, 0.56f, 0.84f));
			this->sky_mat->set_sky_horizon_color(Color(0.82f, 0.90f, 0.96f));
			this->env_res->set_fog_light_color(Color(0.84f, 0.90f, 0.96f));
			this->env_res->set_fog_density(0.0028f);
			break;
		case Godot3DClimate::Tropic:
			this->sky_mat->set_sky_top_color(Color(0.18f, 0.48f, 0.92f));
			this->sky_mat->set_sky_horizon_color(Color(0.88f, 0.86f, 0.72f));
			this->env_res->set_fog_light_color(Color(0.86f, 0.84f, 0.72f));
			this->env_res->set_fog_density(0.0020f);
			break;
		case Godot3DClimate::Toyland:
			this->sky_mat->set_sky_top_color(Color(0.40f, 0.72f, 0.98f));
			this->sky_mat->set_sky_horizon_color(Color(0.88f, 0.92f, 1.00f));
			this->env_res->set_fog_light_color(Color(0.86f, 0.92f, 0.98f));
			this->env_res->set_fog_density(0.0014f);
			break;
		case Godot3DClimate::Temperate:
		default:
			this->sky_mat->set_sky_top_color(Color(0.24f, 0.52f, 0.88f));
			this->sky_mat->set_sky_horizon_color(Color(0.70f, 0.84f, 0.96f));
			this->env_res->set_fog_light_color(Color(0.72f, 0.84f, 0.94f));
			this->env_res->set_fog_density(0.0020f);
			break;
	}
}

void OpenTTDWorld3D::SetupVehicleMultiMeshes()
{
	Ref<ArrayMesh> loco, bus, tram, ship, rotor, effect;
	BuildVehicleMeshes(loco, bus, tram, ship, rotor, effect);
	BuildTrainWagonMeshes(this->wagon_empty_meshes, this->wagon_loaded_meshes);
	BuildRoadTruckMeshes(this->truck_empty_meshes, this->truck_loaded_meshes);
	BuildTramMeshes(this->tram_meshes);
	BuildAircraftMeshes(this->aircraft_meshes);
	this->rotor_mesh = rotor;

	auto make_mm = [&](const char *name, const Ref<ArrayMesh> &mesh) -> MultiMeshInstance3D * {
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(false);
		mm->set_use_custom_data(true);
		mm->set_mesh(mesh);
		mm->set_instance_count(64);
		mm->set_visible_instance_count(0);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_name(name);
		inst->set_multimesh(mm);
		inst->set_material_override(this->vehicle_mat);
		this->add_child(inst);
		return inst;
	};

	this->mm_train_loco = make_mm("TrainsLoco", loco);
	constexpr size_t kWagonCount = static_cast<size_t>(Godot3DWagonKind::Count);
	for (size_t i = 0; i < kWagonCount; i++) {
		Godot3DWagonKind wk = static_cast<Godot3DWagonKind>(i);
		String nm_empty = String("TrainsWagon_") + String::utf8(Godot3DWagonKindName(wk)) + "_Empty";
		CharString utf_empty = nm_empty.utf8();
		this->mm_train_wagons_empty[i] = make_mm(utf_empty.get_data(), this->wagon_empty_meshes[i]);
		if (Godot3DWagonHasOpenCargo(wk)) {
			String nm_loaded = String("TrainsWagon_") + String::utf8(Godot3DWagonKindName(wk)) + "_Loaded";
			CharString utf_loaded = nm_loaded.utf8();
			this->mm_train_wagons_loaded[i] = make_mm(utf_loaded.get_data(), this->wagon_loaded_meshes[i]);
		} else {
			this->mm_train_wagons_loaded[i] = this->mm_train_wagons_empty[i];
		}
	}
	for (size_t i = 0; i < kWagonCount; i++) {
		Godot3DWagonKind wk = static_cast<Godot3DWagonKind>(i);
		String nm_empty = String("RoadTruck_") + String::utf8(Godot3DWagonKindName(wk)) + "_Empty";
		CharString utf_empty = nm_empty.utf8();
		this->mm_road_trucks_empty[i] = make_mm(utf_empty.get_data(), this->truck_empty_meshes[i]);
		if (Godot3DWagonHasOpenCargo(wk)) {
			String nm_loaded = String("RoadTruck_") + String::utf8(Godot3DWagonKindName(wk)) + "_Loaded";
			CharString utf_loaded = nm_loaded.utf8();
			this->mm_road_trucks_loaded[i] = make_mm(utf_loaded.get_data(), this->truck_loaded_meshes[i]);
		} else {
			this->mm_road_trucks_loaded[i] = this->mm_road_trucks_empty[i];
		}
	}
	this->mm_road_bus = make_mm("RoadBuses", bus);
	constexpr size_t kTramCount = static_cast<size_t>(Godot3DTramKind::Count);
	for (size_t i = 0; i < kTramCount; i++) {
		Godot3DTramKind tk = static_cast<Godot3DTramKind>(i);
		String nm = String("RoadTram_") + String::utf8(Godot3DTramKindName(tk));
		CharString utf = nm.utf8();
		this->mm_road_trams[i] = make_mm(utf.get_data(), this->tram_meshes[i]);
	}
	this->mm_ship = make_mm("Ships", ship);
	constexpr size_t kAircraftCount = static_cast<size_t>(Godot3DAircraftKind::Count);
	for (size_t i = 0; i < kAircraftCount; i++) {
		Godot3DAircraftKind ak = static_cast<Godot3DAircraftKind>(i);
		String nm = String("Aircraft_") + String::utf8(Godot3DAircraftKindName(ak));
		CharString utf = nm.utf8();
		this->mm_aircraft[i] = make_mm(utf.get_data(), this->aircraft_meshes[i]);
	}
	this->mm_rotor = make_mm("Rotors", rotor);
	this->mm_effect = make_mm("Effects", effect);

	for (size_t i = 0; i < 4; i++) {
		this->metro_train_meshes[i] = BuildMetroTrainMesh(static_cast<int>(i));
		String nm = String("MetroTrains_") + String::num_int64(static_cast<int64_t>(i));
		CharString utf = nm.utf8();
		this->mm_metro_trains[i] = make_mm(utf.get_data(), this->metro_train_meshes[i]);
		this->mm_metro_trains[i]->set_layer_mask(2u);
		this->mm_metro_trains[i]->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
		this->mm_metro_trains[i]->set_visible(false);
	}
}

void OpenTTDWorld3D::SetupSubViewports()
{
	Ref<World3D> shared_world = this->get_world_3d();
	for (int i = 0; i < GODOT_3D_MAX_SUBVIEWPORTS; i++) {
		SubViewport *sv = memnew(SubViewport);
		sv->set_name(String("EmbeddedVP_") + String::num_int64(i + 1));
		sv->set_world_3d(shared_world);
		sv->set_size(Vector2i(192, 128));
		sv->set_msaa_3d(Viewport::MSAA_4X);
		sv->set_screen_space_aa(Viewport::SCREEN_SPACE_AA_FXAA);
		sv->set_use_debanding(true);
		sv->set_handle_input_locally(false);
		sv->set_update_mode(SubViewport::UPDATE_DISABLED);
		this->add_child(sv);

		Camera3D *cam = memnew(Camera3D);
		cam->set_name("EmbeddedCamera");
		cam->set_fov(38.0f);
		cam->set_near(0.15f);
		cam->set_far(450.0f);
		cam->set_cull_mask(1u);
		cam->set_current(true);
		sv->add_child(cam);

		this->subvp_slots[i].vp = sv;
		this->subvp_slots[i].cam = cam;
		this->subvp_slots[i].has_smooth = false;
	}

	this->metro_preview_vp = memnew(SubViewport);
	this->metro_preview_vp->set_name("MetroPreviewVP");
	this->metro_preview_vp->set_world_3d(shared_world);
	this->metro_preview_vp->set_size(Vector2i(320, 176));
	this->metro_preview_vp->set_msaa_3d(Viewport::MSAA_4X);
	this->metro_preview_vp->set_screen_space_aa(Viewport::SCREEN_SPACE_AA_FXAA);
	this->metro_preview_vp->set_use_debanding(true);
	this->metro_preview_vp->set_handle_input_locally(false);
	this->metro_preview_vp->set_update_mode(SubViewport::UPDATE_DISABLED);
	this->add_child(this->metro_preview_vp);

	this->metro_preview_env.instantiate();
	this->metro_preview_env->set_background(Environment::BG_COLOR);
	this->metro_preview_env->set_bg_color(Color(0.055f, 0.082f, 0.130f));
	this->metro_preview_env->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR);
	this->metro_preview_env->set_ambient_light_color(Color(0.58f, 0.72f, 0.88f));
	this->metro_preview_env->set_ambient_light_energy(0.80f);

	this->metro_preview_cam = memnew(Camera3D);
	this->metro_preview_cam->set_name("MetroPreviewCamera");
	this->metro_preview_cam->set_fov(36.0f);
	this->metro_preview_cam->set_near(0.12f);
	this->metro_preview_cam->set_far(240.0f);
	this->metro_preview_cam->set_cull_mask(2u);
	this->metro_preview_cam->set_environment(this->metro_preview_env);
	this->metro_preview_cam->set_current(true);
	this->metro_preview_vp->add_child(this->metro_preview_cam);
}

void OpenTTDWorld3D::SetupSelectionHighlight()
{
	this->selection_mesh = memnew(MeshInstance3D);
	this->selection_mesh->set_name("SelectionHighlight");
	this->selection_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
	this->selection_mesh->set_visible(false);
	this->add_child(this->selection_mesh);

	this->coverage_mesh = memnew(MeshInstance3D);
	this->coverage_mesh->set_name("CoverageHighlight");
	this->coverage_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
	this->coverage_mesh->set_material_override(this->coverage_mat);
	this->coverage_mesh->set_visible(false);
	this->add_child(this->coverage_mesh);

	this->metro_preview_mesh = memnew(MeshInstance3D);
	this->metro_preview_mesh->set_name("MetroPreviewHighlight");
	this->metro_preview_mesh->set_layer_mask(2u);
	this->metro_preview_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
	this->metro_preview_mesh->set_visible(false);
	this->add_child(this->metro_preview_mesh);

	this->metro_catchment_mesh = memnew(MeshInstance3D);
	this->metro_catchment_mesh->set_name("MetroCatchmentHighlight");
	this->metro_catchment_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
	this->metro_catchment_mesh->set_material_override(this->coverage_mat);
	this->metro_catchment_mesh->set_visible(false);
	this->add_child(this->metro_catchment_mesh);
}

void OpenTTDWorld3D::ClearAllChunks()
{
	for (auto &kv : this->chunks) {
		if (kv.second.root != nullptr) {
			kv.second.root->queue_free();
		}
	}
	this->chunks.clear();
	this->vehicle_smooth.clear();
}

void OpenTTDWorld3D::sync_from_openttd(double delta)
{
	if (!this->is_inside_tree()) return;
	this->frame_seq++;
	this->rotor_phase += delta * 24.0;

	Godot3DWorldMeta new_meta;
	if (!Godot3DGetWorldMeta(new_meta, true)) {
		this->meta.has_valid_map = false;
		this->ClearAllChunks();
		return;
	}
	bool map_reset = (!this->meta.has_valid_map) || (new_meta.map_generation != this->last_map_generation) ||
	                 (new_meta.size_x != this->meta.size_x) || (new_meta.size_y != this->meta.size_y);
	this->meta = new_meta;

	if (this->meta.climate != this->last_climate) {
		this->last_climate = this->meta.climate;
		this->UpdateClimateVisuals(this->meta.climate);
	}

	if (map_reset) {
		this->last_map_generation = new_meta.map_generation;
		this->ClearAllChunks();
		Vector3 j(new_meta.jump_target_gx, new_meta.jump_target_gy, new_meta.jump_target_gz);
		this->cam_target = j;
		this->cam_target_goal = j;
		this->title_user_took_control = false;
		this->last_intro_target = j;
		this->has_last_intro_target = new_meta.in_title_menu;
	} else if (new_meta.camera_jump_pending) {
		this->cam_target_goal = Vector3(new_meta.jump_target_gx, new_meta.jump_target_gy, new_meta.jump_target_gz);
		this->title_user_took_control = false;
		this->viewport_sync_accum = 0.0;
	} else if (new_meta.in_title_menu) {
		Vector3 title_pt(new_meta.jump_target_gx, new_meta.jump_target_gy, new_meta.jump_target_gz);
		if (!this->has_last_intro_target || Vector2(title_pt.x - this->last_intro_target.x, title_pt.z - this->last_intro_target.z).length_squared() > 1.0f) {
			if (!this->title_user_took_control) {
				this->cam_target_goal = title_pt;
			}
			this->last_intro_target = title_pt;
			this->has_last_intro_target = true;
		}
	}
	if (new_meta.zoom_steps_pending != 0) {
		this->zoom_camera(std::pow(1.28f, static_cast<float>(new_meta.zoom_steps_pending)));
	}

	if (new_meta.in_title_menu) {
		if (!this->was_in_title_menu) {
			this->cam_pitch_goal_deg = 31.0f;
			this->cam_distance_goal = 28.0f;
			this->title_user_took_control = false;
		}
		if (!this->title_user_took_control) {
			this->cam_yaw_goal_deg = std::fmod(this->cam_yaw_goal_deg + static_cast<float>(delta) * 3.0f, 360.0f);
		}
	} else if (this->was_in_title_menu) {
		this->title_user_took_control = false;
		this->has_last_intro_target = false;
		this->cam_yaw_goal_deg = 45.0f;
		this->cam_pitch_goal_deg = 38.0f;
		this->cam_distance_goal = 32.0f;
	}
	this->was_in_title_menu = new_meta.in_title_menu;

	// Follow vehicle smoothly if OpenTTD viewport is following one
	if (new_meta.follow_vehicle_id >= 0) {
		this->follow_metro_train_id = 0;
		auto it = this->vehicle_smooth.find(new_meta.follow_vehicle_id);
		if (it != this->vehicle_smooth.end()) {
			this->cam_target_goal = it->second.pos;
		} else {
			this->cam_target_goal = Vector3(new_meta.jump_target_gx, new_meta.jump_target_gy, new_meta.jump_target_gz);
		}
	} else if (this->follow_metro_train_id > 0) {
		bool found_follow = false;
		for (const Godot3DMetroTrainData &mt : this->latest_metro_trains) {
			if (mt.id == this->follow_metro_train_id) {
				this->cam_target_goal = Vector3(mt.gx, this->SampleHeightAt(mt.gx, mt.gz), mt.gz);
				found_follow = true;
				break;
			}
		}
		if (!found_follow) {
			Godot3DMetroTrainData info;
			if (Godot3DGetMetroTrainInfo(this->follow_metro_train_id, info)) {
				this->cam_target_goal = Vector3(info.gx, this->SampleHeightAt(info.gx, info.gz), info.gz);
			} else {
				this->follow_metro_train_id = 0;
			}
		}
	}

	this->UpdateCameraTransform(delta);
	Godot3DCollectSubViewports(this->active_subviewports);
	this->UpdateChunksAroundCamera();
	this->UpdateVehicles(delta);
	this->UpdateMetroTrains(delta);
	this->UpdateSubViewports(delta);
	this->UpdateSelectionHighlight();
	this->update_metro_preview();

	this->label_refresh_accum += delta;
	if (this->label_refresh_accum >= 0.25 || map_reset) {
		this->label_refresh_accum = 0.0;
		Godot3DCollectLabels(this->latest_labels, 512);
	}
	Godot3DCollectTextEffects(this->latest_text_effects, 64);
	this->UpdateFloatingLabels();

	// Keep OpenTTD's SmallMap indicator & toolbar zoom state aligned with the 3D camera
	this->viewport_sync_accum += delta;
	if (this->viewport_sync_accum >= 0.12) {
		this->viewport_sync_accum = 0.0;
		Godot3DSyncViewportFocus(this->cam_target_goal.x, this->cam_target_goal.z, this->cam_distance_goal);
	}
}

void OpenTTDWorld3D::UpdateCameraTransform(double delta)
{
	if (this->camera == nullptr) return;

	if (this->meta.has_valid_map) {
		this->cam_target_goal.x = std::clamp(this->cam_target_goal.x, 0.5f, static_cast<float>(this->meta.size_x) - 0.5f);
		this->cam_target_goal.z = std::clamp(this->cam_target_goal.z, 0.5f, static_cast<float>(this->meta.size_y) - 0.5f);
		this->cam_target_goal.y = this->SampleHeightAt(this->cam_target_goal.x, this->cam_target_goal.z);
	}

	float alpha = (delta >= 0.99) ? 1.0f : static_cast<float>(1.0 - std::exp(-delta * 14.0));
	this->cam_target = this->cam_target.lerp(this->cam_target_goal, alpha);

	// Shortest-angle yaw lerp
	float diff = std::fmod(this->cam_yaw_goal_deg - this->cam_yaw_deg + 540.0f, 360.0f) - 180.0f;
	this->cam_yaw_deg = std::fmod(this->cam_yaw_deg + diff * alpha + 360.0f, 360.0f);
	this->cam_pitch_deg += (this->cam_pitch_goal_deg - this->cam_pitch_deg) * alpha;
	this->cam_distance += (this->cam_distance_goal - this->cam_distance) * alpha;
	Godot3DSetCameraYaw(this->cam_yaw_deg);

	float yaw = this->cam_yaw_deg * kDegToRad;
	float pitch = this->cam_pitch_deg * kDegToRad;
	float cp = std::cos(pitch);
	Vector3 offset(
		std::sin(yaw) * cp * this->cam_distance,
		std::sin(pitch) * this->cam_distance,
		std::cos(yaw) * cp * this->cam_distance
	);

	Vector3 cam_pos = this->cam_target + offset;
	this->camera->set_position(cam_pos);
	this->camera->look_at(this->cam_target, Vector3(0.0f, 1.0f, 0.0f));

	if (this->sun_light != nullptr) {
		this->sun_light->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, std::clamp(this->cam_distance * 3.5f, 100.0f, 450.0f));
	}
}

void OpenTTDWorld3D::UpdateChunksAroundCamera()
{
	if (!this->meta.has_valid_map || this->chunks_root == nullptr) return;

	int max_cx = static_cast<int>((this->meta.size_x + CHUNK_SIZE - 1) / CHUNK_SIZE) - 1;
	int max_cy = static_cast<int>((this->meta.size_y + CHUNK_SIZE - 1) / CHUNK_SIZE) - 1;
	int cam_cx = std::clamp(static_cast<int>(std::floor(this->cam_target.x / CHUNK_SIZE)), 0, max_cx);
	int cam_cy = std::clamp(static_cast<int>(std::floor(this->cam_target.z / CHUNK_SIZE)), 0, max_cy);

	int radius = std::clamp(static_cast<int>(std::ceil(this->cam_distance / CHUNK_SIZE)) + 3, 4, 8);
	int x0 = std::max(0, cam_cx - radius);
	int y0 = std::max(0, cam_cy - radius);
	int x1 = std::min(max_cx, cam_cx + radius);
	int y1 = std::min(max_cy, cam_cy + radius);

	struct Candidate {
		int cx, cy;
		int dist_sq;
	};
	std::vector<Candidate> list;
	list.reserve(static_cast<size_t>((x1 - x0 + 1) * (y1 - y0 + 1) + 32));
	for (int cy = y0; cy <= y1; cy++) {
		for (int cx = x0; cx <= x1; cx++) {
			int dx = cx - cam_cx;
			int dy = cy - cam_cy;
			list.push_back({cx, cy, dx * dx + dy * dy});
		}
	}
	// Also ensure chunks around any open OpenTTD embedded window viewports (VehicleView, TownView, IndustryView, ExtraViewport) are streamed
	for (const Godot3DSubViewportData &sv : this->active_subviewports) {
		int sv_cx = std::clamp(static_cast<int>(std::floor(sv.target_gx / CHUNK_SIZE)), 0, max_cx);
		int sv_cy = std::clamp(static_cast<int>(std::floor(sv.target_gz / CHUNK_SIZE)), 0, max_cy);
		int sub_r = sv.is_vehicle_view ? 1 : 2;
		for (int cy = std::max(0, sv_cy - sub_r); cy <= std::min(max_cy, sv_cy + sub_r); cy++) {
			for (int cx = std::max(0, sv_cx - sub_r); cx <= std::min(max_cx, sv_cx + sub_r); cx++) {
				int dx = cx - sv_cx;
				int dy = cy - sv_cy;
				list.push_back({cx, cy, dx * dx + dy * dy});
			}
		}
	}
	// Also ensure chunks around the live MetroVehiclePanel preview camera are streamed
	if (this->metro_preview_train_id > 0) {
		Godot3DMetroTrainData mt;
		if (Godot3DGetMetroTrainInfo(this->metro_preview_train_id, mt)) {
			int mt_cx = std::clamp(static_cast<int>(std::floor(mt.gx / CHUNK_SIZE)), 0, max_cx);
			int mt_cy = std::clamp(static_cast<int>(std::floor(mt.gz / CHUNK_SIZE)), 0, max_cy);
			for (int cy = std::max(0, mt_cy - 1); cy <= std::min(max_cy, mt_cy + 1); cy++) {
				for (int cx = std::max(0, mt_cx - 1); cx <= std::min(max_cx, mt_cx + 1); cx++) {
					int dx = cx - mt_cx;
					int dy = cy - mt_cy;
					list.push_back({cx, cy, dx * dx + dy * dy});
				}
			}
		}
	}
	std::sort(list.begin(), list.end(), [](const Candidate &a, const Candidate &b) {
		return a.dist_sq < b.dist_sq;
	});

	int budget = 8;
	bool check_hashes = ((this->frame_seq % 4) == 0) || this->metro_chunks_dirty;
	if (this->metro_chunks_dirty) {
		budget = 32;
		this->metro_chunks_dirty = false;
	}
	for (const Candidate &cand : list) {
		uint64_t key = MakeChunkKey(cand.cx, cand.cy);
		auto it = this->chunks.find(key);

		if (it == this->chunks.end()) {
			if (budget <= 0) continue;
			uint64_t hash = Godot3DGetChunkHash(cand.cx, cand.cy, CHUNK_SIZE);
			ChunkEntry entry;
			entry.cx = cand.cx;
			entry.cy = cand.cy;
			entry.hash = hash;
			entry.last_seen_frame = this->frame_seq;

			entry.root = memnew(Node3D);
			entry.root->set_name(String("Chunk_") + String::num_int64(cand.cx) + "_" + String::num_int64(cand.cy));
			this->chunks_root->add_child(entry.root);

			entry.terrain_mesh = memnew(MeshInstance3D);
			entry.terrain_mesh->set_material_override(this->terrain_mat);
			entry.root->add_child(entry.terrain_mesh);

			entry.water_mesh = memnew(MeshInstance3D);
			entry.water_mesh->set_material_override(this->water_mat);
			entry.root->add_child(entry.water_mesh);

			entry.building_mesh = memnew(MeshInstance3D);
			entry.building_mesh->set_material_override(this->building_mat);
			entry.root->add_child(entry.building_mesh);

			entry.metro_l1_mesh = memnew(MeshInstance3D);
			entry.metro_l1_mesh->set_layer_mask(2u);
			entry.metro_l1_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
			entry.root->add_child(entry.metro_l1_mesh);

			entry.metro_l2_mesh = memnew(MeshInstance3D);
			entry.metro_l2_mesh->set_layer_mask(2u);
			entry.metro_l2_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
			entry.root->add_child(entry.metro_l2_mesh);

			this->ApplyChunkUndergroundState(entry);

			auto [ins_it, _] = this->chunks.emplace(key, std::move(entry));
			this->RebuildChunk(ins_it->second);
			budget--;
		} else {
			it->second.last_seen_frame = this->frame_seq;
			if (check_hashes && budget > 0) {
				uint64_t hash = Godot3DGetChunkHash(cand.cx, cand.cy, CHUNK_SIZE);
				if (it->second.hash != hash) {
					it->second.hash = hash;
					this->RebuildChunk(it->second);
					budget--;
				}
			}
		}
	}

	// Evict distant stale chunks to bound memory cleanly
	if (this->chunks.size() > 360) {
		for (auto it = this->chunks.begin(); it != this->chunks.end(); ) {
			if (this->frame_seq - it->second.last_seen_frame > 180) {
				if (it->second.root != nullptr) it->second.root->queue_free();
				it = this->chunks.erase(it);
			} else {
				++it;
			}
		}
	}
}

void OpenTTDWorld3D::RebuildChunk(ChunkEntry &chunk)
{
	this->chunks_rebuilt_total++;
	constexpr int HALO = 1;
	constexpr int PADDED = CHUNK_SIZE + 2 * HALO;
	std::vector<Godot3DTileData> padded_tiles;
	Godot3DFillChunkPadded(chunk.cx, chunk.cy, CHUNK_SIZE, HALO, padded_tiles);
	if (padded_tiles.size() != static_cast<size_t>(PADDED * PADDED)) return;

	chunk.tiles.resize(static_cast<size_t>(CHUNK_SIZE * CHUNK_SIZE));
	for (int ly = 0; ly < CHUNK_SIZE; ly++) {
		for (int lx = 0; lx < CHUNK_SIZE; lx++) {
			chunk.tiles[static_cast<size_t>(ly) * CHUNK_SIZE + lx] =
				padded_tiles[static_cast<size_t>(ly + HALO) * PADDED + (lx + HALO)];
		}
	}
	static const Godot3DTileData kVoidTile{};
	auto get_padded = [&](int lx, int ly) -> const Godot3DTileData & {
		int px = lx + HALO;
		int py = ly + HALO;
		if (px < 0 || py < 0 || px >= PADDED || py >= PADDED) return kVoidTile;
		return padded_tiles[static_cast<size_t>(py) * PADDED + px];
	};

	MeshData terrain;
	MeshData water;
	MeshData buildings;
	MeshData metro_l1;
	MeshData metro_l2;

	int base_tx = chunk.cx * CHUNK_SIZE;
	int base_ty = chunk.cy * CHUNK_SIZE;

	// Precompute smooth grid-averaged corner normals across non-foundation land/coast tiles
	constexpr int NGRID = CHUNK_SIZE + 1;
	std::array<Vector3, NGRID * NGRID> corner_accum{};
	std::array<bool, CHUNK_SIZE * CHUNK_SIZE> tile_smooth_flag{};

	for (int ly = 0; ly < CHUNK_SIZE; ly++) {
		int ty = base_ty + ly;
		if (ty >= static_cast<int>(this->meta.size_y)) continue;
		for (int lx = 0; lx < CHUNK_SIZE; lx++) {
			int tx = base_tx + lx;
			if (tx >= static_cast<int>(this->meta.size_x)) continue;
			const Godot3DTileData &td = chunk.tiles[static_cast<size_t>(ly) * CHUNK_SIZE + lx];
			if (td.tile_class == Godot3DTileClass::Void || HasRecessedWaterBed(td) || td.foundation_type != 0) continue;

			tile_smooth_flag[static_cast<size_t>(ly) * CHUNK_SIZE + lx] = true;
			float fn = static_cast<float>(td.f_n) * HEIGHT_SCALE;
			float fw = static_cast<float>(td.f_w) * HEIGHT_SCALE;
			float fe = static_cast<float>(td.f_e) * HEIGHT_SCALE;
			float fs = static_cast<float>(td.f_s) * HEIGHT_SCALE;
			if (td.tile_class == Godot3DTileClass::Coast) {
				GetCoastCornerHeights(td, fn, fw, fs, fe);
			}
			float x0 = static_cast<float>(tx), x1 = x0 + 1.0f;
			float z0 = static_cast<float>(ty), z1 = z0 + 1.0f;
			Vector3 tA(x0, fn, z0), tB(x1, fw, z0), tC(x1, fs, z1), tD(x0, fe, z1);
			Vector3 n1 = (tC - tA).cross(tB - tA);
			if (n1.y < 0.0f) n1 = -n1;
			Vector3 n2 = (tD - tA).cross(tC - tA);
			if (n2.y < 0.0f) n2 = -n2;
			Vector3 nt = (n1 + n2).normalized();
			corner_accum[static_cast<size_t>(ly) * NGRID + lx] += nt;
			corner_accum[static_cast<size_t>(ly) * NGRID + (lx + 1)] += nt;
			corner_accum[static_cast<size_t>(ly + 1) * NGRID + (lx + 1)] += nt;
			corner_accum[static_cast<size_t>(ly + 1) * NGRID + lx] += nt;
		}
	}
	for (Vector3 &cn : corner_accum) {
		if (cn.length_squared() > 1e-6f) cn.normalize();
		else cn = Vector3(0.0f, 1.0f, 0.0f);
	}

	auto sample_water_corner = [&](int gx, int gy, float target_y, Vector3 &out_n, Vector2 &out_f) {
		Vector3 norm_sum(0.0f, 0.0f, 0.0f);
		Vector2 flow_sum(0.0f, 0.0f);
		int count = 0;
		const int offsets[4][3] = {
			{gx - 1, gy - 1, 2}, // C corner
			{gx,     gy - 1, 3}, // D corner
			{gx - 1, gy,     1}, // B corner
			{gx,     gy,     0}, // A corner
		};
		for (int i = 0; i < 4; i++) {
			const Godot3DTileData &nt = get_padded(offsets[i][0], offsets[i][1]);
			if (!IsWaterSurfaceTile(nt)) continue;
			float nwa = 0.0f, nwb = 0.0f, nwc = 0.0f, nwd = 0.0f;
			GetWaterCornerHeights(nt, nwa, nwb, nwc, nwd);
			float corner_y = (offsets[i][2] == 0) ? nwa : (offsets[i][2] == 1 ? nwb : (offsets[i][2] == 2 ? nwc : nwd));
			if (std::abs(corner_y - target_y) < 0.05f) {
				Vector3 n_tile;
				Vector2 f_tile;
				ComputeWaterTileNormalAndFlow(nt, n_tile, f_tile);
				norm_sum += n_tile;
				flow_sum += f_tile;
				count++;
			}
		}
		if (count > 0) {
			out_f = flow_sum / static_cast<float>(count);
			out_n = (norm_sum.length_squared() > 1e-6f) ? norm_sum.normalized() : Vector3(0.0f, 1.0f, 0.0f);
		} else {
			out_f = Vector2(0.0f, 0.0f);
			out_n = Vector3(0.0f, 1.0f, 0.0f);
		}
	};

	auto emit_water_surface = [&](int lx, int ly, const Godot3DTileData &td, float x0, float x1, float z0, float z1, const Color &wc) {
		float wa = 0.0f, wb = 0.0f, wc_y = 0.0f, wd = 0.0f;
		GetWaterCornerHeights(td, wa, wb, wc_y, wd);
		Vector3 tile_n;
		Vector2 tile_f;
		ComputeWaterTileNormalAndFlow(td, tile_n, tile_f);

		Vector3 pA(x0, wa, z0);
		Vector3 pB(x1, wb, z0);
		Vector3 pC(x1, wc_y, z1);
		Vector3 pD(x0, wd, z1);
		Vector2 uvA(0.0f, 0.0f), uvB(1.0f, 0.0f), uvC(1.0f, 1.0f), uvD(0.0f, 1.0f);

		Vector3 wnA, wnB, wnC, wnD;
		Vector2 wfA, wfB, wfC, wfD;
		sample_water_corner(lx,     ly,     wa,   wnA, wfA);
		sample_water_corner(lx + 1, ly,     wb,   wnB, wfB);
		sample_water_corner(lx + 1, ly + 1, wc_y, wnC, wfC);
		sample_water_corner(lx,     ly + 1, wd,   wnD, wfD);

		bool has_flow = (tile_f.length_squared() > 1e-4f || wfA.length_squared() > 1e-4f ||
		                 wfB.length_squared() > 1e-4f || wfC.length_squared() > 1e-4f || wfD.length_squared() > 1e-4f);
		if (has_flow) {
			bool is_flat_corners = (std::abs(wa - wb) < 1e-4f && std::abs(wa - wc_y) < 1e-4f && std::abs(wa - wd) < 1e-4f);
			float wm = is_flat_corners ? wa : (TerrainSurfaceHeight(td, 0.5f, 0.5f, false) + kWaterSurfaceOffset);
			Vector3 pM(x0 + 0.5f, wm, z0 + 0.5f);
			Vector2 uvM(0.5f, 0.5f);
			water.add_tri_smooth_uv2(pA, pB, pM, wnA, wnB, tile_n, Vector3(0, 1, 0), wc, uvA, uvB, uvM, wfA, wfB, tile_f);
			water.add_tri_smooth_uv2(pB, pC, pM, wnB, wnC, tile_n, Vector3(0, 1, 0), wc, uvB, uvC, uvM, wfB, wfC, tile_f);
			water.add_tri_smooth_uv2(pC, pD, pM, wnC, wnD, tile_n, Vector3(0, 1, 0), wc, uvC, uvD, uvM, wfC, wfD, tile_f);
			water.add_tri_smooth_uv2(pD, pA, pM, wnD, wnA, tile_n, Vector3(0, 1, 0), wc, uvD, uvA, uvM, wfD, wfA, tile_f);
		} else if (std::abs(wa - wc_y) < std::abs(wb - wd)) {
			water.add_tri_smooth_uv2(pA, pB, pC, wnA, wnB, wnC, Vector3(0, 1, 0), wc, uvA, uvB, uvC, wfA, wfB, wfC);
			water.add_tri_smooth_uv2(pA, pC, pD, wnA, wnC, wnD, Vector3(0, 1, 0), wc, uvA, uvC, uvD, wfA, wfC, wfD);
		} else {
			water.add_tri_smooth_uv2(pA, pB, pD, wnA, wnB, wnD, Vector3(0, 1, 0), wc, uvA, uvB, uvD, wfA, wfB, wfD);
			water.add_tri_smooth_uv2(pB, pC, pD, wnB, wnC, wnD, Vector3(0, 1, 0), wc, uvB, uvC, uvD, wfB, wfC, wfD);
		}
	};

	for (int ly = 0; ly < CHUNK_SIZE; ly++) {
		int ty = base_ty + ly;
		if (ty >= static_cast<int>(this->meta.size_y)) continue;
		for (int lx = 0; lx < CHUNK_SIZE; lx++) {
			int tx = base_tx + lx;
			if (tx >= static_cast<int>(this->meta.size_x)) continue;

			const Godot3DTileData &td = chunk.tiles[static_cast<size_t>(ly) * CHUNK_SIZE + lx];
			if (td.tile_class == Godot3DTileClass::Void) continue;

			float x0 = static_cast<float>(tx);
			float x1 = x0 + 1.0f;
			float z0 = static_cast<float>(ty);
			float z1 = z0 + 1.0f;

			float hn = static_cast<float>(td.corner_n) * HEIGHT_SCALE;
			float hw = static_cast<float>(td.corner_w) * HEIGHT_SCALE;
			float he = static_cast<float>(td.corner_e) * HEIGHT_SCALE;
			float hs = static_cast<float>(td.corner_s) * HEIGHT_SCALE;

			float fn = static_cast<float>(td.f_n) * HEIGHT_SCALE;
			float fw = static_cast<float>(td.f_w) * HEIGHT_SCALE;
			float fe = static_cast<float>(td.f_e) * HEIGHT_SCALE;
			float fs = static_cast<float>(td.f_s) * HEIGHT_SCALE;

			Vector3 gA(x0, hn, z0);
			Vector3 gB(x1, hw, z0);
			Vector3 gC(x1, hs, z1);
			Vector3 gD(x0, he, z1);

			Vector3 tA(x0, fn, z0);
			Vector3 tB(x1, fw, z0);
			Vector3 tC(x1, fs, z1);
			Vector3 tD(x0, fe, z1);

			Vector2 uvA(0.0f, 0.0f), uvB(1.0f, 0.0f), uvC(1.0f, 1.0f), uvD(0.0f, 1.0f);
			bool is_oil_rig = (td.tile_class == Godot3DTileClass::Industry && td.extra_id == 5);
			bool use_smooth = tile_smooth_flag[static_cast<size_t>(ly) * CHUNK_SIZE + lx];
			Vector3 nA = corner_accum[static_cast<size_t>(ly) * NGRID + lx];
			Vector3 nB = corner_accum[static_cast<size_t>(ly) * NGRID + (lx + 1)];
			Vector3 nC = corner_accum[static_cast<size_t>(ly + 1) * NGRID + (lx + 1)];
			Vector3 nD = corner_accum[static_cast<size_t>(ly + 1) * NGRID + lx];

			struct BankEdgeSpec {
				int dx, dy;
				int c0, c1;     // current tile corner indices: 0=A, 1=B, 2=C, 3=D
				int nc0, nc1;   // neighbor tile shared corner indices
				Vector3 inward;
			};
			static const BankEdgeSpec kBankEdges[4] = {
				{ 0, -1, 0, 1, 3, 2, Vector3( 0, 0,  1)}, // North edge A..B -> nbr South D..C
				{ 1,  0, 1, 2, 0, 3, Vector3(-1, 0,  0)}, // West edge B..C  -> nbr East A..D
				{ 0,  1, 2, 3, 1, 0, Vector3( 0, 0, -1)}, // South edge C..D -> nbr North B..A
				{-1,  0, 3, 0, 2, 1, Vector3( 1, 0,  0)}, // East edge D..A  -> nbr West C..B
			};
			const Vector3 g_corners[4] = {gA, gB, gC, gD};

			uint32_t rnd = HashTileCoord(tx, ty);
			// Terrain surface & slope triangulation with explicit PBR mat_id
			Color g_col = ComputeGroundColor(td, this->meta.climate, tx, ty);
			if (HasRecessedWaterBed(td)) {
				Color seabed = (td.water_class == 2) ? Color(0.20f, 0.27f, 0.25f) : Color(0.16f, 0.24f, 0.26f);
				Vector3 bed_off(0.0f, kWaterBedOffset, 0.0f);
				Vector3 bA = gA + bed_off, bB = gB + bed_off, bC = gC + bed_off, bD = gD + bed_off;
				const Vector3 b_corners[4] = {bA, bB, bC, bD};
				if (std::abs(hn - hs) < std::abs(hw - he)) {
					terrain.add_tri_facing(bA, bB, bC, Vector3(0, 1, 0), seabed, uvA, uvB, uvC, 8.0f, 0.0f);
					terrain.add_tri_facing(bA, bC, bD, Vector3(0, 1, 0), seabed, uvA, uvC, uvD, 8.0f, 0.0f);
				} else {
					terrain.add_tri_facing(bA, bB, bD, Vector3(0, 1, 0), seabed, uvA, uvB, uvD, 8.0f, 0.0f);
					terrain.add_tri_facing(bB, bC, bD, Vector3(0, 1, 0), seabed, uvB, uvC, uvD, 8.0f, 0.0f);
				}

				// Inward-facing watertight embankment walls where water borders land/shore
				for (const BankEdgeSpec &be : kBankEdges) {
					const Godot3DTileData &nbr = get_padded(lx + be.dx, ly + be.dy);
					if (nbr.tile_class == Godot3DTileClass::Void || HasRecessedWaterBed(nbr)) continue;
					Vector3 top0 = g_corners[be.c0];
					Vector3 top1 = g_corners[be.c1];
					const Vector3 &bot0 = b_corners[be.c0];
					const Vector3 &bot1 = b_corners[be.c1];
					if (nbr.tile_class == Godot3DTileClass::Coast) {
						float nca = 0.0f, ncb = 0.0f, ncc = 0.0f, ncd = 0.0f;
						GetCoastCornerHeights(nbr, nca, ncb, ncc, ncd);
						const float nch[4] = {nca, ncb, ncc, ncd};
						top0.y = nch[be.nc0];
						top1.y = nch[be.nc1];
					}
					if (top0.y <= bot0.y + 1e-4f && top1.y <= bot1.y + 1e-4f) continue;

					Color bank_col(0.38f, 0.33f, 0.23f);
					float bank_mat = 1.0f, bank_det = 0.25f;
					if (td.water_class == 1 || td.water_kind == 2 ||
					    nbr.tile_class == Godot3DTileClass::Station || nbr.tile_class == Godot3DTileClass::House) {
						bank_col = Color(0.54f, 0.52f, 0.48f);
						bank_mat = 7.0f; bank_det = 0.0f;
					} else if (td.water_class == 0 || nbr.tile_class == Godot3DTileClass::Coast) {
						bank_col = (nbr.ground_kind == 2) ? Color(0.46f, 0.45f, 0.43f) : Color(0.56f, 0.52f, 0.42f);
						bank_mat = (nbr.ground_kind == 2) ? 2.0f : 4.0f;
						bank_det = (nbr.ground_kind == 2) ? 0.25f : 0.5f;
					} else if (nbr.ground_kind == 2) {
						bank_col = Color(0.46f, 0.45f, 0.43f);
						bank_mat = 2.0f; bank_det = 0.25f;
					}
					terrain.add_quad_facing(top0, top1, bot1, bot0, be.inward, bank_col, uvA, uvB, uvC, uvD, bank_mat, bank_det);
				}
			} else if (td.tile_class == Godot3DTileClass::Coast) {
				Color sand(0.76f, 0.71f, 0.50f);
				float t_mat = 4.0f, t_det = 1.0f;
				if (td.ground_kind == 2) { sand = Color(0.48f, 0.46f, 0.43f); t_mat = 2.0f; t_det = 0.5f; }
				float ca = 0.0f, cb = 0.0f, cc = 0.0f, cd = 0.0f;
				GetCoastCornerHeights(td, ca, cb, cc, cd);
				Vector3 cA(x0, ca, z0), cB(x1, cb, z0), cC(x1, cc, z1), cD(x0, cd, z1);
				const Vector3 c_corners[4] = {cA, cB, cC, cD};
				if (std::abs(ca - cc) < std::abs(cb - cd)) {
					terrain.add_tri_smooth(cA, cB, cC, nA, nB, nC, Vector3(0, 1, 0), sand, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_smooth(cA, cC, cD, nA, nC, nD, Vector3(0, 1, 0), sand, uvA, uvC, uvD, t_mat, t_det);
				} else {
					terrain.add_tri_smooth(cA, cB, cD, nA, nB, nD, Vector3(0, 1, 0), sand, uvA, uvB, uvD, t_mat, t_det);
					terrain.add_tri_smooth(cB, cC, cD, nB, nC, nD, Vector3(0, 1, 0), sand, uvB, uvC, uvD, t_mat, t_det);
				}
				for (const BankEdgeSpec &be : kBankEdges) {
					const Godot3DTileData &nbr = get_padded(lx + be.dx, ly + be.dy);
					if (nbr.tile_class == Godot3DTileClass::Void || HasRecessedWaterBed(nbr) || nbr.tile_class == Godot3DTileClass::Coast) continue;
					const Vector3 &g0 = g_corners[be.c0];
					const Vector3 &g1 = g_corners[be.c1];
					const Vector3 &c0 = c_corners[be.c0];
					const Vector3 &c1 = c_corners[be.c1];
					if (c0.y < g0.y - 1e-4f || c1.y < g1.y - 1e-4f) {
						terrain.add_quad_facing(g0, g1, c1, c0, be.inward, sand, uvA, uvB, uvC, uvD, t_mat, t_det);
					}
				}
				emit_water_surface(lx, ly, td, x0, x1, z0, z1, Color(0.18f, 0.56f, 0.72f));
			} else {
				Color surf_col = g_col;
				float t_mat = 0.0f, t_det = 0.0f;
				if (td.ground_kind == 1) { t_mat = 0.0f; t_det = 0.6f; }
				else if (td.ground_kind == 2) { t_mat = 2.0f; t_det = 0.0f; }
				else if (td.ground_kind == 3) { t_mat = 1.0f; t_det = static_cast<float>(td.ground_density % 5) * 0.25f; }
				else if (td.ground_kind == 4) { t_mat = 3.0f; t_det = 0.0f; }
				else if (td.ground_kind == 5) { t_mat = 4.0f; t_det = 0.0f; }

				if (td.tile_class == Godot3DTileClass::Station || td.tile_class == Godot3DTileClass::Depot) {
					if (td.tile_class == Godot3DTileClass::Station && td.station_kind == Godot3DStationKind::Airport && IsAirportGrassTile(td.variant)) {
						surf_col = g_col;
						if (td.ground_kind == 4) { t_mat = 3.0f; t_det = 0.0f; }
						else if (td.ground_kind == 5) { t_mat = 4.0f; t_det = 0.0f; }
						else { t_mat = 0.0f; t_det = 0.0f; }
					} else {
						surf_col = Color(0.45f, 0.46f, 0.48f);
						t_mat = 5.0f; t_det = 0.0f;
					}
				} else if (td.tile_class == Godot3DTileClass::House) {
					Godot3DHouseKind hk = static_cast<Godot3DHouseKind>(td.variant);
					if (hk == Godot3DHouseKind::Park || hk == Godot3DHouseKind::OldHouse ||
					    hk == Godot3DHouseKind::SuburbanHouse || hk == Godot3DHouseKind::Church ||
					    hk == Godot3DHouseKind::ToylandSpecial) {
						// Residential yards, parks, cottages & churchyards sit on natural climate ground
						surf_col = g_col;
						if (td.ground_kind == 4) { t_mat = 3.0f; t_det = 0.0f; }
						else if (td.ground_kind == 5) { t_mat = 4.0f; t_det = 0.0f; }
						else { t_mat = 0.0f; t_det = 0.0f; }
					} else {
						surf_col = Color(0.47f, 0.47f, 0.45f);
						t_mat = 5.0f; t_det = 0.5f;
					}
				} else if (td.tile_class == Godot3DTileClass::Industry) {
					uint16_t itype = td.extra_id;
					if (itype == 3 || itype == 9 || itype == 11 || itype == 19 || itype == 20 || itype == 24 ||
					    itype == 26 || itype == 28 || itype == 29 || itype == 32) {
						// Natural ground (grass / snow / desert) for Forests, Farms, Oil Wells, Plantations & Toyland organic
						surf_col = g_col;
						if (td.ground_kind == 4) { t_mat = 3.0f; t_det = 0.0f; }
						else if (td.ground_kind == 5) { t_mat = 4.0f; t_det = 0.0f; }
						else { t_mat = 0.0f; t_det = 0.0f; }
					} else if (itype == 2 || itype == 25) {
						// Warm sawdust & bark woodchip yard for Sawmill / Lumber Mill
						surf_col = Color(0.54f, 0.43f, 0.28f);
						t_mat = 0.0f; t_det = 0.6f;
					} else if (itype == 0) {
						// Coal Mine soot-dark gravel yard
						surf_col = Color(0.24f, 0.23f, 0.23f);
						t_mat = 7.0f; t_det = 1.0f;
					} else if (itype == 18) {
						// Iron Ore Mine rust-red crushed ore ground
						surf_col = Color(0.46f, 0.25f, 0.18f);
						t_mat = 7.0f; t_det = 1.0f;
					} else if (itype == 10) {
						// Copper Ore Mine ochre-brown gravel
						surf_col = Color(0.48f, 0.36f, 0.24f);
						t_mat = 7.0f; t_det = 1.0f;
					} else if (itype == 15 || itype == 17 || itype == 35 || itype == 36) {
						// Gold / Diamond / Toffee / Sugar mine quarry gravel
						surf_col = Color(0.38f, 0.36f, 0.32f);
						t_mat = 7.0f; t_det = 1.0f;
					} else if (itype == 12 || itype == 16 || itype == 22 || itype == 30) {
						// Banks, Water Tower, Toy Shop clean cobblestone/plaza paving
						surf_col = Color(0.56f, 0.54f, 0.50f);
						t_mat = 5.0f; t_det = 0.5f;
					} else if (itype == 21) {
						// Water Supply desert sand yard
						surf_col = Color(0.74f, 0.61f, 0.38f);
						t_mat = 4.0f; t_det = 0.0f;
					} else {
						// Heavy industrial concrete pad (Refinery, Power Station, Steel Mill, Paper Mill, Factories)
						surf_col = Color(0.42f, 0.43f, 0.45f);
						t_mat = 5.0f; t_det = 0.0f;
					}
				}

				auto emit_terr = [&](const Vector3 &p0, const Vector3 &p1, const Vector3 &p2,
					const Vector3 &vn0, const Vector3 &vn1, const Vector3 &vn2,
					const Vector2 &u0, const Vector2 &u1, const Vector2 &u2) {
					if (use_smooth) {
						terrain.add_tri_smooth(p0, p1, p2, vn0, vn1, vn2, Vector3(0, 1, 0), surf_col, u0, u1, u2, t_mat, t_det);
					} else {
						terrain.add_tri_facing(p0, p1, p2, Vector3(0, 1, 0), surf_col, u0, u1, u2, t_mat, t_det);
					}
				};
				if (td.tile_class == Godot3DTileClass::Tunnel) {
					// Watertight 2-manifold excavated tunnel cut: every shared edge matches 1:1 (zero sky holes or slivers)
					Vector3 fdir = DiagDirToVec3(td.dir); // points INTO hillside
					Vector3 t_side = fdir.cross(Vector3(0, 1, 0)).normalized();
					auto q_pt = [&](float t, float s, float y_override = -1.0f) {
						float u = std::clamp(0.5f + (t - 0.5f) * fdir.x + s * t_side.x, 0.0f, 1.0f);
						float v = std::clamp(0.5f + (t - 0.5f) * fdir.z + s * t_side.z, 0.0f, 1.0f);
						float y = (y_override >= 0.0f) ? y_override : TerrainSurfaceHeight(td, u, v, true);
						return Vector3(x0 + u, y, z0 + v);
					};
					constexpr float kCutT = 0.62f;
					constexpr float kCutS = 0.26f;
					float y_ent = TerrainSurfaceHeight(td, 0.5f - fdir.x * 0.5f, 0.5f - fdir.z * 0.5f, true);
					float y_top = std::max(y_ent + 0.40f, TerrainSurfaceHeight(td, 0.5f + fdir.x * 0.5f, 0.5f + fdir.z * 0.5f, true));

					Vector3 el0 = q_pt(0.0f, -0.50f), elc = q_pt(0.0f, -kCutS, y_ent), erc = q_pt(0.0f, kCutS, y_ent), er0 = q_pt(0.0f, 0.50f);
					Vector3 wl = q_pt(kCutT, -0.50f), wr = q_pt(kCutT, 0.50f);
					Vector3 mlc = q_pt(kCutT, -kCutS, y_ent), mrc = q_pt(kCutT, kCutS, y_ent);
					Vector3 pt_l = q_pt(kCutT, -kCutS, y_ent + 0.36f), pt_r = q_pt(kCutT, kCutS, y_ent + 0.36f);
					Vector3 hl0 = q_pt(1.0f, -0.50f), hlc = q_pt(1.0f, -kCutS, y_top), hrc = q_pt(1.0f, kCutS, y_top), hr0 = q_pt(1.0f, 0.50f);

					// Flat approach floor + hillside roof behind coping
					terrain.add_quad_facing(elc, erc, mrc, mlc, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, uvD, t_mat, t_det);
					terrain.add_quad_facing(pt_l, pt_r, hrc, hlc, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, uvD, t_mat, t_det);

					// Watertight left shoulder fan sharing elc-pt_l (with stone wing) and pt_l-hlc (with roof)
					terrain.add_tri_facing(el0, elc, pt_l, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_facing(el0, pt_l, wl,  Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_facing(wl,  pt_l, hlc, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_facing(wl,  hlc, hl0,  Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);

					// Watertight right shoulder fan sharing erc-pt_r (with stone wing) and pt_r-hrc (with roof)
					terrain.add_tri_facing(erc, er0, pt_r, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_facing(er0, wr,  pt_r, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_facing(wr,  hrc, pt_r, Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_facing(wr,  hr0, hrc,  Vector3(0, 1, 0), surf_col, uvA, uvB, uvC, t_mat, t_det);

					// Dressed-stone cut wing retaining walls closing elc-mlc-pt_l and erc-mrc-pt_r (both faces solid)
					Color wing_stone(0.54f, 0.51f, 0.47f);
					buildings.add_tri_facing(elc, mlc, pt_l, t_side, wing_stone, Vector2(0, 0), Vector2(0.6f, 0), Vector2(0.6f, 0.36f), 7.0f, 0.0f);
					buildings.add_tri_facing(erc, pt_r, mrc, -t_side, wing_stone, Vector2(0, 0), Vector2(0.6f, 0.36f), Vector2(0.6f, 0), 7.0f, 0.0f);
				} else if (std::abs(fn - fs) < std::abs(fw - fe)) {
					emit_terr(tA, tB, tC, nA, nB, nC, uvA, uvB, uvC);
					emit_terr(tA, tC, tD, nA, nC, nD, uvA, uvC, uvD);
				} else {
					emit_terr(tA, tB, tD, nA, nB, nD, uvA, uvB, uvD);
					emit_terr(tB, tC, tD, nB, nC, nD, uvB, uvC, uvD);
				}

				// Retaining ashlar stone foundation walls (terrain mat_id=7, detail=0.0)
				if (td.foundation_type != 0) {
					Color stone(0.52f, 0.50f, 0.47f);
					if (fn > hn || fw > hw) terrain.add_quad_facing(tB, tA, gA, gB, Vector3(0, 0, -1), stone, uvA, uvB, uvC, uvD, 7.0f, 0.0f);
					if (fw > hw || fs > hs) terrain.add_quad_facing(tC, tB, gB, gC, Vector3(1, 0, 0), stone, uvA, uvB, uvC, uvD, 7.0f, 0.0f);
					if (fs > hs || fe > he) terrain.add_quad_facing(tD, tC, gC, gD, Vector3(0, 0, 1), stone, uvA, uvB, uvC, uvD, 7.0f, 0.0f);
					if (fe > he || fn > hn) terrain.add_quad_facing(tA, tD, gD, gA, Vector3(-1, 0, 0), stone, uvA, uvB, uvC, uvD, 7.0f, 0.0f);
				}
			}

			float surf_mid_y = (fn + fw + fe + fs) * 0.25f;
			Vector3 tile_center(x0 + 0.5f, surf_mid_y, z0 + 0.5f);

			// Water surfaces (Sea, Canal, River, Locks, Ship Depots, Oil Rigs)
			if (td.tile_class == Godot3DTileClass::Water || is_oil_rig || (td.tile_class == Godot3DTileClass::Depot && td.water_kind == 3) ||
			    (td.tile_class == Godot3DTileClass::Station && (td.station_kind == Godot3DStationKind::Buoy || td.station_kind == Godot3DStationKind::Dock))) {
				Color wc(0.11f, 0.44f, 0.68f);
				if (td.water_class == 1) wc = Color(0.14f, 0.50f, 0.72f); // Canal
				else if (td.water_class == 2) wc = Color(0.16f, 0.56f, 0.74f); // River
				emit_water_surface(lx, ly, td, x0, x1, z0, z1, wc);

				if (td.water_kind == 2) { // Ship Lock ashlar stone walls + dark wooden lock gate
					Vector3 fdir = DiagDirToVec3(td.dir);
					Vector3 side = fdir.cross(Vector3(0, 1, 0)).normalized();
					Color lock_stone(0.56f, 0.55f, 0.52f);
					float u0 = 0.5f - fdir.x * 0.47f, v0 = 0.5f - fdir.z * 0.47f;
					float u1 = 0.5f + fdir.x * 0.47f, v1 = 0.5f + fdir.z * 0.47f;
					Vector3 lp0(x0 + u0, TerrainSurfaceHeight(td, u0, v0, false), z0 + v0);
					Vector3 lp1(x0 + u1, TerrainSurfaceHeight(td, u1, v1, false), z0 + v1);
					AddExtrudedRibbon(buildings, {lp0 + side * 0.42f, lp1 + side * 0.42f}, {side, side}, 0.07f, 0.07f, kWaterBedOffset, 0.20f, lock_stone, ShadeCol(lock_stone, 0.90f), 7.0f, 0.0f, true, true);
					AddExtrudedRibbon(buildings, {lp0 - side * 0.42f, lp1 - side * 0.42f}, {side, side}, 0.07f, 0.07f, kWaterBedOffset, 0.20f, lock_stone, ShadeCol(lock_stone, 0.90f), 7.0f, 0.0f, true, true);
					buildings.add_box(tile_center + Vector3(0, 0.02f, 0), Vector3(0.06f + std::abs(side.x) * 0.68f, 0.24f, 0.06f + std::abs(side.z) * 0.68f), Color(0.32f, 0.22f, 0.14f), 4.0f, 0.8f);
				}
			}

			// Rails & Roads
			if (td.rail_bits != 0) {
				auto nbr = [&](int dx, int dy) -> const Godot3DTileData & {
					return get_padded(lx + dx, ly + dy);
				};
				BuildRailTracks(terrain, buildings, tx, ty, td, nbr);
			}
			if (td.has_road || td.has_tram) {
				BuildRoadAndTram(terrain, tx, ty, td);
				if (td.tile_class == Godot3DTileClass::RoadRailCrossing) {
					bool road_x = (td.dir == 0);
					Vector3 arm = road_x ? Vector3(0.32f, 0.0f, 0.28f) : Vector3(0.28f, 0.0f, 0.32f);
					Color bar_col = (td.variant != 0) ? Color(0.95f, 0.18f, 0.16f) : Color(0.95f, 0.85f, 0.20f);
					buildings.add_box(tile_center + arm + Vector3(0, 0.16f, 0), Vector3(0.055f, 0.28f, 0.055f), bar_col, 6.0f, 0.9f);
					buildings.add_box(tile_center - arm + Vector3(0, 0.16f, 0), Vector3(0.055f, 0.28f, 0.055f), bar_col, 6.0f, 0.9f);
				}
			}

			// Bridges overhead: concrete deck hanging below bridge_y + continuous rail/road/aqueduct surface + parapets/trusses + non-blocking piers
			if (td.bridge_above) {
				float by = static_cast<float>(td.bridge_above_height) * HEIGHT_SCALE;
				bool axis_x = (td.bridge_above_axis == 0);
				Vector3 p0 = axis_x ? Vector3(x0, by, z0 + 0.5f) : Vector3(x0 + 0.5f, by, z0);
				Vector3 p1 = axis_x ? Vector3(x1, by, z0 + 0.5f) : Vector3(x0 + 0.5f, by, z1);
				Vector3 b_side = axis_x ? Vector3(0, 0, 1) : Vector3(-1, 0, 0);
				Color deck_col(0.46f, 0.47f, 0.50f);
				AddExtrudedRibbon(terrain, {p0, p1}, {b_side, b_side}, 0.33f, 0.33f, -0.10f, 0.0f,
					deck_col, ShadeCol(deck_col, 0.86f), 5.0f, 0.0f, false, false);

				// Bridge running surface (Rails+sleepers, Road+curbs+stripes+tram, or Aqueduct water trough)
				if (td.bridge_above_transport == 0) {
					EmitRailAlongPolyline(terrain, buildings, {p0, p1}, {b_side, b_side},
						td.bridge_above_rail_type, true, false, false, false, 1.0f, 0.0f);
				} else if (td.bridge_above_transport == 1) {
					EmitRoadSegment3D(terrain, p0, p1, td.bridge_above_has_tram, true, true, 0.0f);
				} else {
					Color trough_col(0.56f, 0.54f, 0.50f);
					AddExtrudedRibbon(buildings, {p0 + b_side * 0.26f, p1 + b_side * 0.26f}, {b_side, b_side}, 0.05f, 0.05f, 0.0f, 0.16f, trough_col, ShadeCol(trough_col, 0.9f), 7.0f, 0.0f);
					AddExtrudedRibbon(buildings, {p0 - b_side * 0.26f, p1 - b_side * 0.26f}, {b_side, b_side}, 0.05f, 0.05f, 0.0f, 0.16f, trough_col, ShadeCol(trough_col, 0.9f), 7.0f, 0.0f);
					Vector3 wc0 = p0 - b_side * 0.21f + Vector3(0, 0.08f, 0);
					Vector3 wc1 = p0 + b_side * 0.21f + Vector3(0, 0.08f, 0);
					Vector3 wc2 = p1 + b_side * 0.21f + Vector3(0, 0.08f, 0);
					Vector3 wc3 = p1 - b_side * 0.21f + Vector3(0, 0.08f, 0);
					water.add_quad_facing(wc0, wc1, wc2, wc3, Vector3(0, 1, 0), Color(0.14f, 0.52f, 0.74f));
				}

				Vector3 side_v = b_side * 0.305f;
				if (td.bridge_above_type <= 2) {
					Color stone(0.58f, 0.55f, 0.50f);
					AddExtrudedRibbon(buildings, {p0 + side_v, p1 + side_v}, {b_side, b_side}, 0.0275f, 0.0275f, -0.04f, 0.14f, stone, ShadeCol(stone, 0.90f), 7.0f, 0.0f);
					AddExtrudedRibbon(buildings, {p0 - side_v, p1 - side_v}, {b_side, b_side}, 0.0275f, 0.0275f, -0.04f, 0.14f, stone, ShadeCol(stone, 0.90f), 7.0f, 0.0f);
				} else {
					Color truss_col = (td.bridge_above_type >= 6) ? Color(0.34f, 0.54f, 0.76f) : Color(0.68f, 0.32f, 0.24f);
					const Godot3DTileData &nbr_neg = axis_x ? get_padded(lx - 1, ly) : get_padded(lx, ly - 1);
					const Godot3DTileData &nbr_pos = axis_x ? get_padded(lx + 1, ly) : get_padded(lx, ly + 1);
					bool start_end = !nbr_neg.bridge_above;
					bool stop_end = !nbr_pos.bridge_above;

					Vector3 pm = p0.lerp(p1, 0.5f);
					Vector3 t0 = start_end ? p0.lerp(p1, 0.22f) : p0;
					Vector3 t1 = stop_end ? p0.lerp(p1, 0.78f) : p1;

					// Top truss chords + center vertical posts + diagonal Warren/Pratt bracing + closed end portals
					buildings.add_beam(t0 + side_v + Vector3(0, 0.35f, 0), t1 + side_v + Vector3(0, 0.35f, 0), 0.04f, 0.04f, truss_col, 5.0f, 0.8f);
					buildings.add_beam(t0 - side_v + Vector3(0, 0.35f, 0), t1 - side_v + Vector3(0, 0.35f, 0), 0.04f, 0.04f, truss_col, 5.0f, 0.8f);
					for (int s = -1; s <= 1; s += 2) {
						Vector3 sv = side_v * static_cast<float>(s);
						buildings.add_beam(p0 + sv + Vector3(0, 0.01f, 0), t0 + sv + Vector3(0, 0.35f, 0), 0.032f, 0.032f, truss_col, 5.0f, 0.8f);
						buildings.add_beam(p1 + sv + Vector3(0, 0.01f, 0), t1 + sv + Vector3(0, 0.35f, 0), 0.032f, 0.032f, truss_col, 5.0f, 0.8f);
						buildings.add_beam(p0 + sv + Vector3(0, 0.01f, 0), pm + sv + Vector3(0, 0.35f, 0), 0.028f, 0.028f, truss_col, 5.0f, 0.8f);
						buildings.add_beam(p1 + sv + Vector3(0, 0.01f, 0), pm + sv + Vector3(0, 0.35f, 0), 0.028f, 0.028f, truss_col, 5.0f, 0.8f);
						buildings.add_box(pm + sv + Vector3(0, 0.175f, 0), Vector3(0.036f, 0.35f, 0.036f), truss_col, 5.0f, 0.8f);
					}
					buildings.add_beam(pm - side_v + Vector3(0, 0.35f, 0), pm + side_v + Vector3(0, 0.35f, 0), 0.04f, 0.04f, truss_col, 5.0f, 0.8f);
					if (start_end) {
						buildings.add_beam(t0 - side_v + Vector3(0, 0.35f, 0), t0 + side_v + Vector3(0, 0.35f, 0), 0.04f, 0.04f, truss_col, 5.0f, 0.8f);
					}
					if (stop_end) {
						buildings.add_beam(t1 - side_v + Vector3(0, 0.35f, 0), t1 + side_v + Vector3(0, 0.35f, 0), 0.04f, 0.04f, truss_col, 5.0f, 0.8f);
					}
				}

				float pier_top = by - 0.10f;
				float ground_min = std::min({fn, fw, fe, fs}) + kWaterBedOffset - 0.04f;
				float pillar_h = pier_top - ground_min;
				if (pillar_h > 0.08f) {
					bool transport_under = (td.rail_bits != 0 || td.has_road || td.has_tram);
					if (transport_under) {
						// Twin outer bridge piers straddling track/road underneath so nothing blocks below
						for (int s = -1; s <= 1; s += 2) {
							Vector3 sp_pos = Vector3(x0 + 0.5f, ground_min + pillar_h * 0.5f, z0 + 0.5f) + b_side * (0.34f * static_cast<float>(s));
							buildings.add_box(sp_pos, Vector3(0.11f, pillar_h, 0.11f), Color(0.56f, 0.55f, 0.52f), 7.0f, 0.0f);
						}
					} else if (((tx + ty) & 1) == 0 || td.bridge_above_type <= 2) {
						buildings.add_box(Vector3(x0 + 0.5f, ground_min + pillar_h * 0.5f, z0 + 0.5f),
							Vector3(0.18f, pillar_h, 0.18f), Color(0.56f, 0.55f, 0.52f), 7.0f, 0.0f);
					}
				}
			}

			// Bridge ramps (exact endpoint height alignment + masonry abutment + continuous rail/road surface)
			if (td.tile_class == Godot3DTileClass::BridgeRamp) {
				Vector3 fdir = DiagDirToVec3(td.dir); // points ONTO the bridge deck
				Vector3 r_side = fdir.cross(Vector3(0, 1, 0)).normalized();
				float u_ent = 0.5f - fdir.x * 0.5f;
				float v_ent = 0.5f - fdir.z * 0.5f;
				float u_exit = 0.5f + fdir.x * 0.5f;
				float v_exit = 0.5f + fdir.z * 0.5f;
				float y_ent = TerrainSurfaceHeight(td, u_ent, v_ent, true);
				float y_exit = static_cast<float>(td.bridge_above_height) * HEIGHT_SCALE;

				Vector3 p_ent(x0 + u_ent, y_ent, z0 + v_ent);
				Vector3 p_exit(x0 + u_exit, y_exit, z0 + v_exit);

				// Ramp deck slab matching overhead bridge width & underside depth (-0.10..0.0)
				Color ramp_deck(0.46f, 0.47f, 0.50f);
				AddExtrudedRibbon(terrain, {p_ent, p_exit}, {r_side, r_side}, 0.33f, 0.33f, -0.10f, 0.0f,
					ramp_deck, ShadeCol(ramp_deck, 0.86f), 5.0f, 0.0f, false, false);

				// Masonry abutment side walls anchoring ramp cleanly down to terrain
				Color abutment(0.54f, 0.52f, 0.49f);
				for (int s = -1; s <= 1; s += 2) {
					float so = 0.305f * static_cast<float>(s);
					float g0 = TerrainSurfaceHeight(td, u_ent + r_side.x * so, v_ent + r_side.z * so, true) - 0.05f;
					float g1 = TerrainSurfaceHeight(td, u_exit + r_side.x * so, v_exit + r_side.z * so, true) - 0.05f;
					Vector3 b0 = Vector3(p_ent.x + r_side.x * so, g0, p_ent.z + r_side.z * so);
					Vector3 b1 = Vector3(p_exit.x + r_side.x * so, g1, p_exit.z + r_side.z * so);
					Vector3 t0 = Vector3(p_ent.x + r_side.x * so, y_ent, p_ent.z + r_side.z * so);
					Vector3 t1 = Vector3(p_exit.x + r_side.x * so, y_exit, p_exit.z + r_side.z * so);
					buildings.add_quad_facing(b0, b1, t1, t0, r_side * static_cast<float>(s), abutment,
						Vector2(0, 0), Vector2(1, 0), Vector2(1, 0.5f), Vector2(0, 0.5f), 7.0f, 0.0f);
					// Vertically extruded parapet ribbon so ramp-to-deck joints meet cleanly with zero angular step
					Vector3 p_off = r_side * (0.305f * static_cast<float>(s));
					AddExtrudedRibbon(buildings, {p_ent + p_off, p_exit + p_off}, {r_side, r_side},
						0.0275f, 0.0275f, -0.04f, 0.14f, Color(0.58f, 0.55f, 0.50f), Color(0.52f, 0.49f, 0.45f), 7.0f, 0.0f, true, false);
				}
				// Solid vertical abutment headwall at bridge edge
				float ge0 = TerrainSurfaceHeight(td, u_exit - r_side.x * 0.305f, v_exit - r_side.z * 0.305f, true) - 0.05f;
				float ge1 = TerrainSurfaceHeight(td, u_exit + r_side.x * 0.305f, v_exit + r_side.z * 0.305f, true) - 0.05f;
				if (y_exit - 0.09f > std::min(ge0, ge1)) {
					buildings.add_quad_facing(
						Vector3(p_exit.x - r_side.x * 0.305f, ge0, p_exit.z - r_side.z * 0.305f),
						Vector3(p_exit.x + r_side.x * 0.305f, ge1, p_exit.z + r_side.z * 0.305f),
						Vector3(p_exit.x + r_side.x * 0.305f, y_exit - 0.09f, p_exit.z + r_side.z * 0.305f),
						Vector3(p_exit.x - r_side.x * 0.305f, y_exit - 0.09f, p_exit.z - r_side.z * 0.305f),
						fdir, ShadeCol(abutment, 0.90f), Vector2(0, 0), Vector2(0.6f, 0), Vector2(0.6f, 0.5f), Vector2(0, 0.5f), 7.0f, 0.0f);
				}

				// Continuous track/road surface climbing up the ramp
				if (td.variant == 0) {
					EmitRailAlongPolyline(terrain, buildings, {p_ent, p_exit}, {r_side, r_side}, td.rail_type, true, false, false, false, 1.0f, 0.0f);
				} else if (td.variant == 1) {
					EmitRoadSegment3D(terrain, p_ent, p_exit, td.has_tram, true, true, 0.0f);
				} else {
					water.add_quad_facing(p_ent - r_side * 0.21f + Vector3(0, 0.08f, 0), p_ent + r_side * 0.21f + Vector3(0, 0.08f, 0),
						p_exit + r_side * 0.21f + Vector3(0, 0.08f, 0), p_exit - r_side * 0.21f + Vector3(0, 0.08f, 0),
						Vector3(0, 1, 0), Color(0.14f, 0.52f, 0.74f));
				}
			} else if (td.tile_class == Godot3DTileClass::Tunnel) {
				// Oriented dressed-stone tunnel portal aligned to DiagDir(td.dir) + approach track/road entering bore
				Vector3 fdir = DiagDirToVec3(td.dir); // points INTO hillside
				Vector3 t_side = fdir.cross(Vector3(0, 1, 0)).normalized();
				float u_ent = 0.5f - fdir.x * 0.5f;
				float v_ent = 0.5f - fdir.z * 0.5f;
				float y_ent = TerrainSurfaceHeight(td, u_ent, v_ent, true);
				Vector3 p_ent(x0 + u_ent, y_ent, z0 + v_ent);
				Vector3 p_mouth = p_ent + fdir * 0.62f;
				Vector3 p_inner = p_ent + fdir * 0.84f;
				bool along_x = std::abs(fdir.x) > 0.5f;

				Color arch(0.52f, 0.49f, 0.45f);
				Vector3 pier_sz = along_x ? Vector3(0.22f, 0.32f, 0.14f) : Vector3(0.14f, 0.32f, 0.22f);
				Vector3 lintel_sz = along_x ? Vector3(0.24f, 0.11f, 0.66f) : Vector3(0.66f, 0.11f, 0.24f);
				Vector3 cope_sz = along_x ? Vector3(0.28f, 0.04f, 0.70f) : Vector3(0.70f, 0.04f, 0.28f);
				Vector3 bore_sz = along_x ? Vector3(0.26f, 0.28f, 0.38f) : Vector3(0.38f, 0.28f, 0.26f);

				buildings.add_box(p_mouth + t_side * 0.26f + Vector3(0, 0.16f, 0), pier_sz, arch, 7.0f, 0.0f);
				buildings.add_box(p_mouth - t_side * 0.26f + Vector3(0, 0.16f, 0), pier_sz, arch, 7.0f, 0.0f);
				buildings.add_box(p_mouth + Vector3(0, 0.33f, 0), lintel_sz, arch, 7.0f, 0.0f);
				buildings.add_box(p_mouth + Vector3(0, 0.40f, 0), cope_sz, Color(0.68f, 0.66f, 0.62f), 5.0f, 0.1f);
				buildings.add_box(p_mouth + fdir * 0.10f + Vector3(0, 0.14f, 0), bore_sz, Color(0.05f, 0.05f, 0.07f), 5.0f, 0.1f);

				if (td.variant == 0) {
					EmitRailAlongPolyline(terrain, buildings, {p_ent, p_inner}, {t_side, t_side}, td.rail_type, false, false, true, false, 1.0f, 0.0f);
				} else if (td.variant == 1) {
					EmitRoadSegment3D(terrain, p_ent, p_inner, td.has_tram, true, false, 0.0f);
				}
			}

			// Depots (Detailed locomotive engine shed, road/tram workshop, or ship boathouse)
			if (td.tile_class == Godot3DTileClass::Depot) {
				AddDetailedDepot(terrain, buildings, td, tile_center);
			}

			// Stations
			if (td.tile_class == Godot3DTileClass::Station) {
				auto st_nbr = [&](int dx, int dy) -> const Godot3DTileData & {
					return get_padded(lx + dx, ly + dy);
				};
				AddDetailedStation(buildings, terrain, td, tile_center, tx, ty, st_nbr);
			}

			// Town Houses
			if (td.tile_class == Godot3DTileClass::House) {
				auto h_nbr = [&](int dx, int dy) -> const Godot3DTileData & {
					return get_padded(lx + dx, ly + dy);
				};
				AddHouseArchitecture(buildings, terrain, td, this->meta.climate, tile_center, tx, ty, x0, z0, h_nbr);
			}

			// Industries
			if (td.tile_class == Godot3DTileClass::Industry) {
				AddDetailedIndustry(buildings, td, this->meta.climate, tile_center, tx, ty, x0, z0);
			}

			// Special Objects (Transmitters, Lighthouses, Statues, Company HQ)
			if (td.tile_class == Godot3DTileClass::Object) {
				if (td.extra_id == 0) { // Transmitter tower + banded mast + red beacon
					buildings.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.42f, 0.20f, 0.42f), Color(0.55f, 0.56f, 0.58f), 5.0f, 0.1f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.20f, 0), 0.14f, 0.08f, 0.55f, 4, Color(0.88f, 0.26f, 0.22f), 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.75f, 0), 0.08f, 0.04f, 0.45f, 4, Color(0.94f, 0.94f, 0.94f), 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 1.20f, 0), 0.04f, 0.01f, 0.45f, 4, Color(0.88f, 0.26f, 0.22f), 5.0f, 0.8f);
					buildings.add_box(tile_center + Vector3(0, 1.66f, 0), Vector3(0.045f, 0.05f, 0.045f), Color(1.0f, 0.20f, 0.14f), 6.0f, 0.9f);
				} else if (td.extra_id == 1) { // Lighthouse: red-white tower + lantern room + cupola
					buildings.add_prism_cone(tile_center, 0.22f, 0.16f, 0.55f, 10, Color(0.95f, 0.94f, 0.92f), 0.0f, 0.45f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.55f, 0), 0.16f, 0.12f, 0.50f, 10, Color(0.84f, 0.22f, 0.18f), 0.0f, 0.45f);
					buildings.add_box(tile_center + Vector3(0, 1.12f, 0), Vector3(0.24f, 0.14f, 0.24f), Color(1.0f, 0.92f, 0.36f), 6.0f, 0.9f);
					buildings.add_prism_cone(tile_center + Vector3(0, 1.19f, 0), 0.16f, 0.01f, 0.16f, 8, Color(0.82f, 0.22f, 0.18f), 2.0f, 0.8f);
				} else { // Company HQ / Plaza
					Color own_col = RgbToColor(td.owner_rgb);
					buildings.add_box(tile_center + Vector3(0, 0.05f, 0), Vector3(0.76f, 0.10f, 0.76f), Color(0.76f, 0.74f, 0.70f), 7.0f, 0.0f);
					buildings.add_box(tile_center + Vector3(0, 0.40f, 0), Vector3(0.58f, 0.60f, 0.58f), own_col.lerp(Color(0.82f, 0.84f, 0.88f), 0.4f), 1.0f, 0.2f);
					buildings.add_pitched_roof(tile_center + Vector3(0, 0.70f, 0), 0.62f, 0.62f, 0.18f, true, own_col, 2.0f, 0.52f);
				}
			}

			// Detailed Multi-Species Trees
			if (td.tile_class == Godot3DTileClass::Trees && td.tree_count > 0) {
				AddDetailedTrees(buildings, td, this->meta.climate, tx, ty, x0, z0);
			}

			// Underground Metro surface entrance kiosks + Level -1 / Level -2 geometry
			auto m_nbr = [&](int dx, int dy) -> const Godot3DTileData & {
				return get_padded(lx + dx, ly + dy);
			};
			BuildSurfaceMetroEntrance(buildings, tx, ty, td, m_nbr);
			BuildMetroCell3D(metro_l1, metro_l2, tx, ty, td);
			(void)rnd;
		}
	}

	chunk.terrain_mesh->set_mesh(terrain.build_mesh());
	chunk.water_mesh->set_mesh(water.build_mesh());
	chunk.building_mesh->set_mesh(buildings.build_mesh());
	if (chunk.metro_l1_mesh != nullptr) chunk.metro_l1_mesh->set_mesh(metro_l1.build_mesh());
	if (chunk.metro_l2_mesh != nullptr) chunk.metro_l2_mesh->set_mesh(metro_l2.build_mesh());
	this->ApplyChunkUndergroundState(chunk);
}

void OpenTTDWorld3D::UpdateVehicles(double delta)
{
	Godot3DCollectVehicles(this->latest_vehicles);

	constexpr size_t kWagonCount = static_cast<size_t>(Godot3DWagonKind::Count);
	constexpr size_t kTramCount = static_cast<size_t>(Godot3DTramKind::Count);
	constexpr size_t kAircraftCount = static_cast<size_t>(Godot3DAircraftKind::Count);
	std::vector<std::pair<Transform3D, Color>> v_loco, v_bus, v_ship, v_rotor, v_effect;
	std::array<std::vector<std::pair<Transform3D, Color>>, kTramCount> v_trams;
	std::array<std::vector<std::pair<Transform3D, Color>>, kWagonCount> v_wagons_empty, v_wagons_loaded;
	std::array<std::vector<std::pair<Transform3D, Color>>, kWagonCount> v_trucks_empty, v_trucks_loaded;
	std::array<std::vector<std::pair<Transform3D, Color>>, kAircraftCount> v_aircraft;
	float lerp_t = (delta >= 0.99) ? 1.0f : static_cast<float>(1.0 - std::exp(-delta * 18.0));

	for (const Godot3DVehicleData &vd : this->latest_vehicles) {
		Color col = RgbToColor(vd.colour_rgb);
		if (vd.is_crashed) col = col.lerp(Color(0.2f, 0.2f, 0.2f), 0.65f);

		Vector3 raw_pos(vd.gx, vd.gy, vd.gz);
		Vector3 fwd = DirectionToVec3(vd.dir);
		float target_yaw = std::atan2(-fwd.x, -fwd.z); // align -Z to fwd

		Vector3 pos = raw_pos;
		float yaw = target_yaw;

		if (vd.id >= 0) {
			auto &sm = this->vehicle_smooth[vd.id];
			if (sm.last_frame == 0 || sm.pos.distance_squared_to(raw_pos) > 9.0f) {
				sm.pos = raw_pos;
				sm.yaw_rad = target_yaw;
			} else {
				sm.pos = sm.pos.lerp(raw_pos, lerp_t);
				float dy = std::atan2(std::sin(target_yaw - sm.yaw_rad), std::cos(target_yaw - sm.yaw_rad));
				sm.yaw_rad += dy * lerp_t;
			}
			sm.last_frame = this->frame_seq;
			pos = sm.pos;
			yaw = sm.yaw_rad;
		}

		if (vd.kind == Godot3DVehicleKind::Rotor) {
			Transform3D t;
			t.basis = Basis(Vector3(0, 1, 0), static_cast<float>(this->rotor_phase));
			t.origin = pos + Vector3(0, 0.14f, 0);
			v_rotor.emplace_back(t, Color(0.3f, 0.3f, 0.34f));
			continue;
		}
		if (vd.kind == Godot3DVehicleKind::Effect) {
			Transform3D t;
			t.origin = pos + Vector3(0, 0.18f, 0);
			v_effect.emplace_back(t, col);
			continue;
		}

		// Slight pitch tilt along terrain slope for trains/road vehicles
		float pitch = 0.0f;
		if (vd.kind == Godot3DVehicleKind::Train || vd.kind == Godot3DVehicleKind::Road) {
			Vector3 fdir( -std::sin(yaw), 0.0f, -std::cos(yaw) );
			float h0 = this->SampleHeightAt(pos.x - fdir.x * 0.22f, pos.z - fdir.z * 0.22f);
			float h1 = this->SampleHeightAt(pos.x + fdir.x * 0.22f, pos.z + fdir.z * 0.22f);
			pitch = std::atan2(h1 - h0, 0.44f);
		}

		Basis basis = Basis(Vector3(0, 1, 0), yaw) * Basis(Vector3(1, 0, 0), pitch);
		Transform3D tr(basis, pos);

		switch (vd.kind) {
			case Godot3DVehicleKind::Train:
				if (vd.subtype == 1) {
					v_loco.emplace_back(tr, col);
				} else {
					size_t wi = std::min(static_cast<size_t>(vd.wagon_kind), kWagonCount - 1);
					if (Godot3DWagonHasOpenCargo(vd.wagon_kind) && vd.cargo_fill > 0) {
						v_wagons_loaded[wi].emplace_back(tr, col);
					} else {
						v_wagons_empty[wi].emplace_back(tr, col);
					}
				}
				break;
			case Godot3DVehicleKind::Road:
				if (vd.subtype == 1) v_bus.emplace_back(tr, col);
				else if (vd.subtype == 2) {
					size_t ti = std::min(static_cast<size_t>(vd.tram_kind), kTramCount - 1);
					v_trams[ti].emplace_back(tr, col);
				} else {
					size_t wi = std::min(static_cast<size_t>(vd.wagon_kind), kWagonCount - 1);
					if (Godot3DWagonHasOpenCargo(vd.wagon_kind) && vd.cargo_fill > 0) {
						v_trucks_loaded[wi].emplace_back(tr, col);
					} else {
						v_trucks_empty[wi].emplace_back(tr, col);
					}
				}
				break;
			case Godot3DVehicleKind::Ship:
				tr.origin.y += (kWaterSurfaceOffset - 0.05f);
				v_ship.emplace_back(tr, col);
				break;
			case Godot3DVehicleKind::Aircraft: {
				size_t ai = std::min(static_cast<size_t>(vd.aircraft_kind), kAircraftCount - 1);
				float s = std::clamp(static_cast<float>(vd.aircraft_scale_pct) * 0.01f, 0.85f, 1.15f);
				Transform3D atr(basis.scaled(Vector3(s, s, s)), pos);
				v_aircraft[ai].emplace_back(atr, col);
				break;
			}
			default:
				break;
		}
	}

	// Clean up stale smooth records
	if ((this->frame_seq % 120) == 0 && this->vehicle_smooth.size() > this->latest_vehicles.size() + 32) {
		for (auto it = this->vehicle_smooth.begin(); it != this->vehicle_smooth.end(); ) {
			if (this->frame_seq - it->second.last_frame > 60) it = this->vehicle_smooth.erase(it);
			else ++it;
		}
	}

	UpdateMultiMeshList(this->mm_train_loco, v_loco);
	for (size_t wi = 0; wi < kWagonCount; wi++) {
		UpdateMultiMeshList(this->mm_train_wagons_empty[wi], v_wagons_empty[wi]);
		if (Godot3DWagonHasOpenCargo(static_cast<Godot3DWagonKind>(wi))) {
			UpdateMultiMeshList(this->mm_train_wagons_loaded[wi], v_wagons_loaded[wi]);
		}
	}
	for (size_t wi = 0; wi < kWagonCount; wi++) {
		UpdateMultiMeshList(this->mm_road_trucks_empty[wi], v_trucks_empty[wi]);
		if (Godot3DWagonHasOpenCargo(static_cast<Godot3DWagonKind>(wi))) {
			UpdateMultiMeshList(this->mm_road_trucks_loaded[wi], v_trucks_loaded[wi]);
		}
	}
	UpdateMultiMeshList(this->mm_road_bus, v_bus);
	for (size_t ti = 0; ti < kTramCount; ti++) {
		UpdateMultiMeshList(this->mm_road_trams[ti], v_trams[ti]);
	}
	UpdateMultiMeshList(this->mm_ship, v_ship);
	for (size_t ai = 0; ai < kAircraftCount; ai++) {
		UpdateMultiMeshList(this->mm_aircraft[ai], v_aircraft[ai]);
	}
	UpdateMultiMeshList(this->mm_rotor, v_rotor);
	UpdateMultiMeshList(this->mm_effect, v_effect);
}

void OpenTTDWorld3D::UpdateSubViewports(double delta)
{
	std::array<bool, GODOT_3D_MAX_SUBVIEWPORTS> used{};
	float alpha = (delta >= 0.99) ? 1.0f : static_cast<float>(1.0 - std::exp(-delta * 16.0));
	Ref<World3D> shared_world = this->get_world_3d();

	for (const Godot3DSubViewportData &sv : this->active_subviewports) {
		if (sv.slot < 1 || sv.slot > GODOT_3D_MAX_SUBVIEWPORTS) continue;
		int idx = sv.slot - 1;
		used[idx] = true;

		SubViewportSlot &slot = this->subvp_slots[idx];
		if (slot.vp == nullptr || slot.cam == nullptr) continue;

		if (shared_world.is_valid() && slot.vp->get_world_3d() != shared_world) {
			slot.vp->set_world_3d(shared_world);
		}

		Vector2i desired(std::clamp(sv.width, 64, 2048), std::clamp(sv.height, 64, 2048));
		if (slot.vp->get_size() != desired) {
			slot.vp->set_size(desired);
		}
		slot.vp->set_update_mode(SubViewport::UPDATE_ALWAYS);

		Vector3 raw_target(sv.target_gx, sv.target_gy, sv.target_gz);
		float yaw_deg = this->cam_yaw_deg;
		if (sv.follow_vehicle_id >= 0) {
			auto it = this->vehicle_smooth.find(sv.follow_vehicle_id);
			if (it != this->vehicle_smooth.end()) {
				raw_target = it->second.pos + Vector3(0.0f, 0.16f, 0.0f);
			}
		} else if (this->meta.has_valid_map) {
			raw_target.y = this->SampleHeightAt(raw_target.x, raw_target.z);
		}

		if (!slot.has_smooth || slot.smooth_target.distance_squared_to(raw_target) > 16.0f) {
			slot.smooth_target = raw_target;
			slot.has_smooth = true;
		} else {
			slot.smooth_target = slot.smooth_target.lerp(raw_target, alpha);
		}

		float dist = sv.is_vehicle_view ? std::clamp(sv.zoom_distance * 0.42f, 2.4f, 12.0f) : std::clamp(sv.zoom_distance, 10.0f, 65.0f);
		float pitch_deg = sv.is_vehicle_view ? 28.0f : std::clamp(this->cam_pitch_deg, 28.0f, 65.0f);
		float yaw = yaw_deg * kDegToRad;
		float pitch = pitch_deg * kDegToRad;
		float cp = std::cos(pitch);
		Vector3 offset(
			std::sin(yaw) * cp * dist,
			std::sin(pitch) * dist,
			std::cos(yaw) * cp * dist
		);
		slot.cam->set_position(slot.smooth_target + offset);
		slot.cam->look_at(slot.smooth_target, Vector3(0.0f, 1.0f, 0.0f));
	}

	for (int i = 0; i < GODOT_3D_MAX_SUBVIEWPORTS; i++) {
		if (!used[i] && this->subvp_slots[i].vp != nullptr) {
			this->subvp_slots[i].vp->set_update_mode(SubViewport::UPDATE_DISABLED);
			this->subvp_slots[i].has_smooth = false;
		}
	}
}

Ref<Texture2D> OpenTTDWorld3D::get_subviewport_texture(int slot) const
{
	if (slot < 1 || slot > GODOT_3D_MAX_SUBVIEWPORTS) return Ref<Texture2D>();
	const SubViewportSlot &s = this->subvp_slots[slot - 1];
	if (s.vp == nullptr) return Ref<Texture2D>();
	return s.vp->get_texture();
}

void OpenTTDWorld3D::UpdateSelectionHighlight()
{
	if (this->selection_mesh == nullptr) return;
	Godot3DSelectionData sel;
	Godot3DGetSelection(sel);

	if (!sel.active || !this->meta.has_valid_map) {
		this->selection_mesh->set_visible(false);
		this->last_selection.active = false;
	} else {
		this->selection_mesh->set_visible(true);
		MeshData m;

		auto add_tile_outline = [&](int tx, int ty, const Color &col) {
			if (tx < 0 || ty < 0 || tx >= static_cast<int>(this->meta.size_x) || ty >= static_cast<int>(this->meta.size_y)) return;
			float h00 = this->SampleHeightAt(static_cast<float>(tx) + 0.05f, static_cast<float>(ty) + 0.05f) + 0.05f;
			float h10 = this->SampleHeightAt(static_cast<float>(tx) + 0.95f, static_cast<float>(ty) + 0.05f) + 0.05f;
			float h11 = this->SampleHeightAt(static_cast<float>(tx) + 0.95f, static_cast<float>(ty) + 0.95f) + 0.05f;
			float h01 = this->SampleHeightAt(static_cast<float>(tx) + 0.05f, static_cast<float>(ty) + 0.95f) + 0.05f;

			Vector3 a(static_cast<float>(tx) + 0.04f, h00, static_cast<float>(ty) + 0.04f);
			Vector3 b(static_cast<float>(tx) + 0.96f, h10, static_cast<float>(ty) + 0.04f);
			Vector3 c(static_cast<float>(tx) + 0.96f, h11, static_cast<float>(ty) + 0.96f);
			Vector3 d(static_cast<float>(tx) + 0.04f, h01, static_cast<float>(ty) + 0.96f);

			m.add_beam(a, b, 0.08f, 0.04f, col);
			m.add_beam(b, c, 0.08f, 0.04f, col);
			m.add_beam(c, d, 0.08f, 0.04f, col);
			m.add_beam(d, a, 0.08f, 0.04f, col);
		};

		Color norm_col(1.0f, 0.92f, 0.25f);
		Color red_col(1.0f, 0.22f, 0.18f);

		int max_count = std::min(sel.size_tx * sel.size_ty, 256);
		if (max_count <= 256) {
			for (int dy = 0; dy < sel.size_ty; dy++) {
				for (int dx = 0; dx < sel.size_tx; dx++) {
					add_tile_outline(sel.pos_tx + dx, sel.pos_ty + dy, norm_col);
				}
			}
		}
		if (sel.is_red && sel.red_tx >= 0 && sel.red_ty >= 0) {
			add_tile_outline(sel.red_tx, sel.red_ty, red_col);
		}
		if (sel.depot_dir >= 0 && sel.depot_dir < 4) {
			Vector3 fdir = DiagDirToVec3(static_cast<uint8_t>(sel.depot_dir));
			Vector3 side = fdir.cross(Vector3(0, 1, 0)).normalized();
			float cx = static_cast<float>(sel.pos_tx) + 0.5f;
			float cz = static_cast<float>(sel.pos_ty) + 0.5f;
			float cy = this->SampleHeightAt(cx, cz) + 0.12f;
			float tip_x = cx + fdir.x * 0.72f;
			float tip_z = cz + fdir.z * 0.72f;
			float tip_y = this->SampleHeightAt(tip_x, tip_z) + 0.12f;
			Vector3 shaft_s(cx - fdir.x * 0.10f, cy, cz - fdir.z * 0.10f);
			Vector3 tip(tip_x, tip_y, tip_z);
			Color arrow_col(0.20f, 0.96f, 0.45f);
			m.add_beam(shaft_s, tip, 0.11f, 0.05f, arrow_col);
			m.add_beam(tip, tip - fdir * 0.24f + side * 0.20f, 0.10f, 0.05f, arrow_col);
			m.add_beam(tip, tip - fdir * 0.24f - side * 0.20f, 0.10f, 0.05f, arrow_col);
		} else if ((sel.preview_axis == 0 || sel.preview_axis == 1) && sel.size_tx * sel.size_ty <= 64) {
			Color axis_col(0.20f, 0.96f, 0.45f);
			for (int dy = 0; dy < sel.size_ty; dy++) {
				for (int dx = 0; dx < sel.size_tx; dx++) {
					int tx = sel.pos_tx + dx;
					int ty = sel.pos_ty + dy;
					if (tx < 0 || ty < 0 || tx >= static_cast<int>(this->meta.size_x) || ty >= static_cast<int>(this->meta.size_y)) continue;
					float fx = static_cast<float>(tx);
					float fz = static_cast<float>(ty);
					for (float offset : {0.34f, 0.66f}) {
						if (sel.preview_axis == 0) {
							Vector3 p0(fx + 0.12f, this->SampleHeightAt(fx + 0.12f, fz + offset) + 0.08f, fz + offset);
							Vector3 p1(fx + 0.88f, this->SampleHeightAt(fx + 0.88f, fz + offset) + 0.08f, fz + offset);
							m.add_beam(p0, p1, 0.06f, 0.04f, axis_col);
						} else {
							Vector3 p0(fx + offset, this->SampleHeightAt(fx + offset, fz + 0.12f) + 0.08f, fz + 0.12f);
							Vector3 p1(fx + offset, this->SampleHeightAt(fx + offset, fz + 0.88f) + 0.08f, fz + 0.88f);
							m.add_beam(p0, p1, 0.06f, 0.04f, axis_col);
						}
					}
				}
			}
		}

		this->selection_mesh->set_material_override(sel.is_red ? this->selection_red_mat : this->selection_mat);
		this->selection_mesh->set_mesh(m.build_mesh());
	}

	if (this->coverage_mesh != nullptr) {
		std::vector<Godot3DCoverageTile> cov_tiles;
		if (this->meta.has_valid_map) {
			Godot3DCollectCoverageTiles(cov_tiles);
		}
		this->last_coverage_tile_count = cov_tiles.size();
		if (cov_tiles.empty() || !this->meta.has_valid_map) {
			this->coverage_mesh->set_visible(false);
			this->last_coverage_hash = 0;
		} else {
			uint64_t cov_hash = 14695981039346656037ULL;
			for (const Godot3DCoverageTile &ct : cov_tiles) {
				cov_hash ^= static_cast<uint64_t>(static_cast<uint32_t>(ct.tx));
				cov_hash *= 1099511628211ULL;
				cov_hash ^= static_cast<uint64_t>(static_cast<uint32_t>(ct.ty));
				cov_hash *= 1099511628211ULL;
				cov_hash ^= static_cast<uint64_t>(ct.kind);
				cov_hash *= 1099511628211ULL;
			}
			if (cov_hash == 0) cov_hash = 1;
			this->coverage_mesh->set_visible(true);
			if (cov_hash != this->last_coverage_hash || this->chunks_rebuilt_total != this->last_coverage_chunks_rebuilt) {
				std::unordered_map<uint64_t, uint8_t> cov_lookup;
				cov_lookup.reserve(cov_tiles.size());
				for (const Godot3DCoverageTile &ct : cov_tiles) {
					cov_lookup[MakeChunkKey(ct.tx, ct.ty)] = ct.kind;
				}
				MeshData cm;
				struct CovEdge { int dx, dy; float u0, v0, u1, v1; };
				static const CovEdge kCovEdges[4] = {
					{ 0, -1, 0.02f, 0.04f, 0.98f, 0.04f}, // North
					{ 1,  0, 0.96f, 0.02f, 0.96f, 0.98f}, // West (+x)
					{ 0,  1, 0.98f, 0.96f, 0.02f, 0.96f}, // South (+z)
					{-1,  0, 0.04f, 0.98f, 0.04f, 0.02f}, // East (-x)
				};
				for (const Godot3DCoverageTile &ct : cov_tiles) {
					float fx = static_cast<float>(ct.tx);
					float fz = static_cast<float>(ct.ty);
					float h00 = this->SampleHeightAt(fx + 0.04f, fz + 0.04f) + 0.055f;
					float h10 = this->SampleHeightAt(fx + 0.96f, fz + 0.04f) + 0.055f;
					float h11 = this->SampleHeightAt(fx + 0.96f, fz + 0.96f) + 0.055f;
					float h01 = this->SampleHeightAt(fx + 0.04f, fz + 0.96f) + 0.055f;
					Vector3 p00(fx + 0.04f, h00, fz + 0.04f);
					Vector3 p10(fx + 0.96f, h10, fz + 0.04f);
					Vector3 p11(fx + 0.96f, h11, fz + 0.96f);
					Vector3 p01(fx + 0.04f, h01, fz + 0.96f);

					Color fill_col(0.20f, 0.56f, 1.0f, 0.30f);
					Color edge_col(0.32f, 0.78f, 1.0f, 0.92f);
					if (ct.kind == 1) {
						fill_col = Color(0.96f, 0.98f, 1.0f, 0.36f);
						edge_col = Color(1.0f, 1.0f, 1.0f, 0.92f);
					} else if (ct.kind == 3) {
						fill_col = Color(1.0f, 0.24f, 0.20f, 0.36f);
						edge_col = Color(1.0f, 0.34f, 0.28f, 0.92f);
					}

					if (std::abs(h00 - h11) < std::abs(h10 - h01)) {
						cm.add_tri_facing(p00, p10, p11, Vector3(0, 1, 0), fill_col);
						cm.add_tri_facing(p00, p11, p01, Vector3(0, 1, 0), fill_col);
					} else {
						cm.add_tri_facing(p00, p10, p01, Vector3(0, 1, 0), fill_col);
						cm.add_tri_facing(p10, p11, p01, Vector3(0, 1, 0), fill_col);
					}

					for (const CovEdge &ce : kCovEdges) {
						auto nit = cov_lookup.find(MakeChunkKey(ct.tx + ce.dx, ct.ty + ce.dy));
						if (nit == cov_lookup.end() || nit->second != ct.kind) {
							float ey0 = this->SampleHeightAt(fx + ce.u0, fz + ce.v0) + 0.068f;
							float ey1 = this->SampleHeightAt(fx + ce.u1, fz + ce.v1) + 0.068f;
							cm.add_beam(Vector3(fx + ce.u0, ey0, fz + ce.v0), Vector3(fx + ce.u1, ey1, fz + ce.v1), 0.065f, 0.025f, edge_col);
						}
					}
				}
				this->coverage_mesh->set_mesh(cm.build_mesh());
				this->last_coverage_hash = cov_hash;
				this->last_coverage_chunks_rebuilt = this->chunks_rebuilt_total;
			}
		}
	}
}

static const char *LabelKindToString(Godot3DLabelData::Kind kind)
{
	switch (kind) {
		case Godot3DLabelData::Kind::Town: return "town";
		case Godot3DLabelData::Kind::Station: return "station";
		case Godot3DLabelData::Kind::Industry: return "industry";
		case Godot3DLabelData::Kind::Sign: return "sign";
	}
	return "town";
}

static int LabelHitPriority(Godot3DLabelData::Kind kind)
{
	switch (kind) {
		case Godot3DLabelData::Kind::Station: return 3;
		case Godot3DLabelData::Kind::Town: return 2;
		case Godot3DLabelData::Kind::Sign: return 1;
		default: return 0;
	}
}

void OpenTTDWorld3D::UpdateFloatingLabels()
{
	if (this->labels_layer == nullptr || this->camera == nullptr) return;
	this->visible_label_hits.clear();

	if (this->label_font.is_null()) {
		this->label_font.instantiate();
		PackedStringArray families;
		families.push_back("SF Pro Text");
		families.push_back("SF Pro Display");
		families.push_back("Inter");
		families.push_back("Helvetica Neue");
		families.push_back("Arial");
		families.push_back("DejaVu Sans");
		this->label_font->set_font_names(families);
		this->label_font->set_font_weight(600);
		this->label_font->set_antialiasing(TextServer::FONT_ANTIALIASING_LCD);
	}

	Rect2 vp_rect(0.0f, 0.0f, 1280.0f, 800.0f);
	if (Viewport *vp = this->get_viewport(); vp != nullptr) {
		Rect2 r = vp->get_visible_rect();
		if (r.size.x > 10.0f && r.size.y > 10.0f) {
			vp_rect = r;
		}
	}
	float vp_h = vp_rect.size.y;
	int label_px = std::clamp(static_cast<int>(std::round(13.0f * vp_h / 800.0f)), 13, 34);
	int outline_px = std::clamp(static_cast<int>(std::round(3.0f * vp_h / 800.0f)), 3, 7);

	auto acquire_label = [&](size_t idx) -> Label * {
		while (this->label_pool.size() <= idx) {
			Label *lbl = memnew(Label);
			lbl->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
			lbl->add_theme_font_override("font", this->label_font);
			lbl->add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.85f));
			lbl->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
			lbl->add_theme_constant_override("outline_size", outline_px);
			lbl->add_theme_font_size_override("font_size", label_px);
			this->labels_layer->add_child(lbl);
			this->label_pool.push_back(lbl);
		}
		return this->label_pool[idx];
	};

	size_t pool_idx = 0;
	if (this->cam_distance <= 85.0f) {
		for (const Godot3DLabelData &ld : this->latest_labels) {
			Vector3 wpos(ld.gx, ld.gy, ld.gz);
			if (this->camera->is_position_behind(wpos)) continue;
			float dist_sq = wpos.distance_squared_to(this->cam_target);
			if (dist_sq > 3600.0f) continue;

			Vector2 spos = this->camera->unproject_position(wpos);
			Label *lbl = acquire_label(pool_idx);
			lbl->add_theme_constant_override("outline_size", outline_px);
			lbl->add_theme_font_size_override("font_size", label_px);
			lbl->set_text(String::utf8(ld.text.c_str()));
			Vector2 min_sz = lbl->get_minimum_size();
			Vector2 pos = spos - Vector2(min_sz.x * 0.5f, min_sz.y * 0.5f);
			Rect2 label_rect(pos, min_sz);
			if (!vp_rect.intersects(label_rect.grow(12.0f))) {
				continue;
			}

			Color c = (ld.kind == Godot3DLabelData::Kind::Town) ? Color(1.0f, 0.98f, 0.85f) : RgbToColor(ld.colour_rgb);
			bool is_hovered = this->hovered_label_valid && ld.kind == this->hovered_label_kind && ld.entity_id == this->hovered_label_id;
			if (is_hovered) {
				c = (ld.kind == Godot3DLabelData::Kind::Town)
					? Color(1.0f, 0.92f, 0.45f)
					: c.lerp(Color(1.0f, 0.96f, 0.65f), 0.55f);
			}
			lbl->add_theme_color_override("font_color", c);
			lbl->set_position(pos);
			lbl->set_size(min_sz);
			lbl->set_visible(true);
			pool_idx++;

			if (ld.entity_id >= 0) {
				VisibleLabelHit hit;
				hit.rect = label_rect.grow_individual(6.0f, 4.0f, 6.0f, 4.0f);
				hit.kind = ld.kind;
				hit.entity_id = ld.entity_id;
				hit.cam_dist_sq = dist_sq;
				hit.text = ld.text;
				this->visible_label_hits.push_back(std::move(hit));
			}
		}
	}

	for (size_t i = pool_idx; i < this->label_pool.size(); i++) {
		this->label_pool[i]->set_visible(false);
	}

	if (this->text_effect_font.is_null()) {
		this->text_effect_font.instantiate();
		PackedStringArray families;
		families.push_back("SF Pro Text");
		families.push_back("SF Pro Display");
		families.push_back("Inter");
		families.push_back("Helvetica Neue");
		families.push_back("Arial");
		families.push_back("DejaVu Sans");
		this->text_effect_font->set_font_names(families);
		this->text_effect_font->set_font_weight(700);
		this->text_effect_font->set_antialiasing(TextServer::FONT_ANTIALIASING_LCD);
	}

	int loading_px = std::clamp(static_cast<int>(std::round(14.0f * vp_h / 800.0f)), 14, 36);
	int rising_px = std::clamp(static_cast<int>(std::round(16.0f * vp_h / 800.0f)), 16, 40);
	int te_outline_px = std::clamp(static_cast<int>(std::round(4.0f * vp_h / 800.0f)), 3, 8);
	size_t te_needed = this->latest_text_effects.size();
	while (this->text_effect_pool.size() < te_needed) {
		Label *lbl = memnew(Label);
		lbl->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
		lbl->add_theme_font_override("font", this->text_effect_font);
		lbl->add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.90f));
		lbl->add_theme_color_override("font_outline_color", Color(0.02f, 0.04f, 0.08f, 0.95f));
		lbl->add_theme_constant_override("outline_size", te_outline_px);
		lbl->add_theme_font_size_override("font_size", loading_px);
		this->labels_layer->add_child(lbl);
		this->text_effect_pool.push_back(lbl);
	}

	for (size_t i = 0; i < this->text_effect_pool.size(); i++) {
		Label *lbl = this->text_effect_pool[i];
		if (i >= te_needed || this->cam_distance > 120.0f) {
			lbl->set_visible(false);
			continue;
		}
		const Godot3DTextEffectData &te = this->latest_text_effects[i];
		Vector3 wpos(te.gx, te.gy, te.gz);
		if (this->camera->is_position_behind(wpos) || wpos.distance_squared_to(this->cam_target) > 6400.0f) {
			lbl->set_visible(false);
			continue;
		}
		int px = (te.kind == Godot3DTextEffectData::Kind::Rising) ? rising_px : loading_px;
		lbl->add_theme_constant_override("outline_size", te_outline_px);
		lbl->add_theme_font_size_override("font_size", px);
		Vector2 spos = this->camera->unproject_position(wpos);
		lbl->set_text(String::utf8(te.text.c_str()));
		Color c = RgbToColor(te.colour_rgb);
		float alpha = (te.kind == Godot3DTextEffectData::Kind::Rising)
			? std::clamp((1.0f - te.progress) / 0.30f, 0.0f, 1.0f)
			: 1.0f;
		c.a = alpha;
		lbl->add_theme_color_override("font_color", c);
		lbl->set_modulate(Color(1.0f, 1.0f, 1.0f, alpha));
		Vector2 min_sz = lbl->get_minimum_size();
		lbl->set_position(spos - Vector2(min_sz.x * 0.5f, min_sz.y * 0.5f));
		lbl->set_visible(true);
	}
}

float OpenTTDWorld3D::SampleHeightAt(float gx, float gz) const
{
	int tx = static_cast<int>(std::floor(gx));
	int ty = static_cast<int>(std::floor(gz));
	int cx = (tx >= 0) ? (tx / CHUNK_SIZE) : -1;
	int cy = (ty >= 0) ? (ty / CHUNK_SIZE) : -1;
	auto it = this->chunks.find(MakeChunkKey(cx, cy));
	if (it == this->chunks.end() || it->second.tiles.empty()) {
		return 0.5f;
	}
	int lx = tx - cx * CHUNK_SIZE;
	int ly = ty - cy * CHUNK_SIZE;
	if (lx < 0 || ly < 0 || lx >= CHUNK_SIZE || ly >= CHUNK_SIZE) return 0.5f;
	const Godot3DTileData &td = it->second.tiles[static_cast<size_t>(ly) * CHUNK_SIZE + lx];
	float u = std::clamp(gx - static_cast<float>(tx), 0.0f, 1.0f);
	float v = std::clamp(gz - static_cast<float>(ty), 0.0f, 1.0f);
	return TerrainSurfaceHeight(td, u, v, true);
}

bool OpenTTDWorld3D::RayIntersectVehicle(const Vector3 &origin, const Vector3 &dir, int32_t &out_id, Vector3 &out_hit, float &best_t) const
{
	bool found = false;
	for (const Godot3DVehicleData &vd : this->latest_vehicles) {
		if (vd.id < 0) continue;
		Vector3 center(vd.gx, vd.gy + 0.16f, vd.gz);
		auto it = this->vehicle_smooth.find(vd.id);
		if (it != this->vehicle_smooth.end()) center = it->second.pos + Vector3(0, 0.16f, 0);

		float radius = (vd.kind == Godot3DVehicleKind::Ship || vd.kind == Godot3DVehicleKind::Aircraft) ? 0.52f : 0.36f;
		Vector3 oc = origin - center;
		float b = oc.dot(dir);
		float c = oc.dot(oc) - radius * radius;
		float disc = b * b - c;
		if (disc < 0.0f) continue;
		float t = -b - std::sqrt(disc);
		if (t > 0.1f && t < best_t) {
			best_t = t;
			out_id = vd.id;
			out_hit = origin + dir * t;
			found = true;
		}
	}
	return found;
}

static bool RayIntersectTri(const Vector3 &orig, const Vector3 &dir, const Vector3 &v0, const Vector3 &v1, const Vector3 &v2, float &out_t)
{
	Vector3 e1 = v1 - v0;
	Vector3 e2 = v2 - v0;
	Vector3 p = dir.cross(e2);
	float det = e1.dot(p);
	if (std::abs(det) < 1e-6f) return false;
	float inv_det = 1.0f / det;
	Vector3 tvec = orig - v0;
	float u = tvec.dot(p) * inv_det;
	if (u < -0.001f || u > 1.001f) return false;
	Vector3 q = tvec.cross(e1);
	float v = dir.dot(q) * inv_det;
	if (v < -0.001f || u + v > 1.002f) return false;
	float t = e2.dot(q) * inv_det;
	if (t <= 0.05f) return false;
	out_t = t;
	return true;
}

bool OpenTTDWorld3D::RayIntersectTerrain(const Vector3 &origin, const Vector3 &dir, Vector3 &out_hit) const
{
	if (!this->meta.has_valid_map) return false;

	// Check intersection against a generous coarse step & refine on cached tiles
	float best_t = 1e9f;
	bool found = false;

	// Approximate search window along ray bounded by y in [0, 64]
	float t_min = 0.2f;
	float t_max = 350.0f;
	if (std::abs(dir.y) > 1e-4f) {
		float t_top = (64.0f - origin.y) / dir.y;
		float t_bot = (0.0f - origin.y) / dir.y;
		float ta = std::min(t_top, t_bot);
		float tb = std::max(t_top, t_bot);
		t_min = std::max(t_min, ta);
		t_max = std::min(t_max, tb);
	}
	if (t_min > t_max) return false;

	int prev_tx = -999999, prev_ty = -999999;
	for (float t = t_min; t <= t_max; t += 0.35f) {
		Vector3 p = origin + dir * t;
		int cx0 = static_cast<int>(std::floor(p.x));
		int cz0 = static_cast<int>(std::floor(p.z));
		if (cx0 == prev_tx && cz0 == prev_ty) continue;
		prev_tx = cx0;
		prev_ty = cz0;

		for (int oz = -1; oz <= 1; oz++) {
			int ty = cz0 + oz;
			if (ty < 0 || ty >= static_cast<int>(this->meta.size_y)) continue;
			for (int ox = -1; ox <= 1; ox++) {
				int tx = cx0 + ox;
				if (tx < 0 || tx >= static_cast<int>(this->meta.size_x)) continue;
				int chx = tx / CHUNK_SIZE;
				int chy = ty / CHUNK_SIZE;
				auto it = this->chunks.find(MakeChunkKey(chx, chy));
				if (it == this->chunks.end() || it->second.tiles.empty()) continue;
				const Godot3DTileData &td = it->second.tiles[static_cast<size_t>(ty - chy * CHUNK_SIZE) * CHUNK_SIZE + (tx - chx * CHUNK_SIZE)];
				float fn = static_cast<float>(td.f_n) * HEIGHT_SCALE;
				float fw = static_cast<float>(td.f_w) * HEIGHT_SCALE;
				float fe = static_cast<float>(td.f_e) * HEIGHT_SCALE;
				float fs = static_cast<float>(td.f_s) * HEIGHT_SCALE;
				Vector3 A(static_cast<float>(tx), fn, static_cast<float>(ty));
				Vector3 B(static_cast<float>(tx + 1), fw, static_cast<float>(ty));
				Vector3 C(static_cast<float>(tx + 1), fs, static_cast<float>(ty + 1));
				Vector3 D(static_cast<float>(tx), fe, static_cast<float>(ty + 1));

				float th = 0.0f;
				if (RayIntersectTri(origin, dir, A, B, C, th) && th < best_t) {
					best_t = th;
					found = true;
				}
				if (RayIntersectTri(origin, dir, A, C, D, th) && th < best_t) {
					best_t = th;
					found = true;
				}
			}
		}
		if (found) break;
	}

	if (found) {
		out_hit = origin + dir * best_t;
		return true;
	}

	// Fallback intersection with horizontal plane at cam_target.y
	if (std::abs(dir.y) > 1e-4f) {
		float t = (this->cam_target.y - origin.y) / dir.y;
		if (t > 0.1f && t < 500.0f) {
			out_hit = origin + dir * t;
			return true;
		}
	}
	return false;
}

Dictionary OpenTTDWorld3D::raycast_screen(const Vector2 &screen_pos)
{
	Dictionary res;
	res["hit"] = false;
	res["tx"] = -1;
	res["ty"] = -1;
	res["world_x"] = -1;
	res["world_y"] = -1;
	res["vehicle_id"] = -1;
	res["label_hit"] = false;
	res["label_kind"] = String("");
	res["label_id"] = -1;

	if (this->camera == nullptr || !this->meta.has_valid_map) {
		this->clear_label_hover();
		Godot3DSetPick(false, -1, -1, -1, -1, -1);
		return res;
	}

	bool hit_label = false;
	Godot3DLabelData::Kind hit_kind = Godot3DLabelData::Kind::Town;
	int32_t hit_id = -1;
	int best_prio = -1;
	float best_dist_sq = 1e30f;
	for (const VisibleLabelHit &lh : this->visible_label_hits) {
		if (!lh.rect.has_point(screen_pos)) continue;
		int prio = LabelHitPriority(lh.kind);
		if (!hit_label || prio > best_prio || (prio == best_prio && lh.cam_dist_sq < best_dist_sq)) {
			hit_label = true;
			hit_kind = lh.kind;
			hit_id = lh.entity_id;
			best_prio = prio;
			best_dist_sq = lh.cam_dist_sq;
		}
	}
	this->hovered_label_valid = hit_label;
	this->hovered_label_kind = hit_kind;
	this->hovered_label_id = hit_id;
	Godot3DSetPickLabel(hit_label, hit_kind, hit_id);
	if (hit_label) {
		res["label_hit"] = true;
		res["label_kind"] = String::utf8(LabelKindToString(hit_kind));
		res["label_id"] = static_cast<int64_t>(hit_id);
	}

	Vector3 origin = this->camera->project_ray_origin(screen_pos);
	Vector3 dir = this->camera->project_ray_normal(screen_pos).normalized();

	int32_t vid = -1;
	Vector3 hit_pos;
	float best_t = 1e9f;
	bool hit_vehicle = this->RayIntersectVehicle(origin, dir, vid, hit_pos, best_t);

	Vector3 terr_hit;
	bool hit_terrain = this->RayIntersectTerrain(origin, dir, terr_hit);
	if (hit_terrain) {
		float terr_t = origin.distance_to(terr_hit);
		if (!hit_vehicle || terr_t + 0.25f < best_t) {
			// Terrain occludes far vehicle
			vid = -1;
			hit_pos = terr_hit;
		}
	} else if (!hit_vehicle) {
		Godot3DSetPick(false, -1, -1, -1, -1, -1);
		return res;
	}

	int32_t wx = std::clamp(static_cast<int32_t>(std::floor(hit_pos.x * 16.0f)), 0, static_cast<int32_t>(this->meta.size_x * 16 - 1));
	int32_t wy = std::clamp(static_cast<int32_t>(std::floor(hit_pos.z * 16.0f)), 0, static_cast<int32_t>(this->meta.size_y * 16 - 1));
	int32_t tx = wx / 16;
	int32_t ty = wy / 16;

	Godot3DSetPick(true, tx, ty, wx, wy, vid);

	res["hit"] = true;
	res["tx"] = tx;
	res["ty"] = ty;
	res["world_x"] = wx;
	res["world_y"] = wy;
	res["vehicle_id"] = vid;
	return res;
}

void OpenTTDWorld3D::orbit_camera(float delta_yaw_deg, float delta_pitch_deg)
{
	if (this->meta.in_title_menu) this->title_user_took_control = true;
	this->cam_yaw_goal_deg = std::fmod(this->cam_yaw_goal_deg + delta_yaw_deg + 720.0f, 360.0f);
	this->cam_pitch_goal_deg = std::clamp(this->cam_pitch_goal_deg + delta_pitch_deg, 12.0f, 85.0f);
}

void OpenTTDWorld3D::rotate_camera_step(float step_deg)
{
	this->orbit_camera(step_deg, 0.0f);
}

void OpenTTDWorld3D::pan_camera_relative(float right_tiles, float forward_tiles)
{
	if (this->meta.in_title_menu) this->title_user_took_control = true;
	if (std::abs(right_tiles) > 1e-4f || std::abs(forward_tiles) > 1e-4f) {
		this->follow_metro_train_id = 0;
	}
	float yaw = this->cam_yaw_goal_deg * kDegToRad;
	// Camera sits at (+sin(yaw), +cos(yaw)), so forward direction along XZ is (-sin(yaw), -cos(yaw)), right is (cos(yaw), -sin(yaw))
	Vector3 fwd(-std::sin(yaw), 0.0f, -std::cos(yaw));
	Vector3 right(std::cos(yaw), 0.0f, -std::sin(yaw));
	this->cam_target_goal += right * right_tiles + fwd * forward_tiles;
	if (this->meta.has_valid_map) {
		this->cam_target_goal.x = std::clamp(this->cam_target_goal.x, 0.5f, static_cast<float>(this->meta.size_x) - 0.5f);
		this->cam_target_goal.z = std::clamp(this->cam_target_goal.z, 0.5f, static_cast<float>(this->meta.size_y) - 0.5f);
	}
}

void OpenTTDWorld3D::pan_camera_screen(float delta_x_px, float delta_y_px)
{
	float scale = this->cam_distance * 0.0014f;
	this->pan_camera_relative(-delta_x_px * scale, delta_y_px * scale);
}

void OpenTTDWorld3D::zoom_camera(float factor)
{
	if (this->meta.in_title_menu) this->title_user_took_control = true;
	this->cam_distance_goal = std::clamp(this->cam_distance_goal * factor, 6.0f, 140.0f);
}

void OpenTTDWorld3D::set_camera_preset(const String &preset)
{
	if (this->meta.in_title_menu) this->title_user_took_control = true;
	if (preset == "low") {
		this->cam_pitch_goal_deg = 20.0f;
		this->cam_distance_goal = 20.0f;
	} else if (preset == "top") {
		this->cam_pitch_goal_deg = 82.0f;
		this->cam_distance_goal = 55.0f;
	} else if (preset == "iso" || preset == "reset") {
		this->cam_yaw_goal_deg = 45.0f;
		this->cam_pitch_goal_deg = 38.0f;
		this->cam_distance_goal = 32.0f;
	}
}

void OpenTTDWorld3D::set_camera_angles(float yaw_deg, float pitch_deg, float distance)
{
	if (this->meta.in_title_menu) this->title_user_took_control = true;
	this->cam_yaw_goal_deg = std::fmod(yaw_deg + 720.0f, 360.0f);
	this->cam_pitch_goal_deg = std::clamp(pitch_deg, 12.0f, 85.0f);
	this->cam_distance_goal = std::clamp(distance, 6.0f, 140.0f);
	this->cam_yaw_deg = this->cam_yaw_goal_deg;
	this->cam_pitch_deg = this->cam_pitch_goal_deg;
	this->cam_distance = this->cam_distance_goal;
	this->UpdateCameraTransform(1.0);
}

void OpenTTDWorld3D::jump_to_tile(int tx, int ty)
{
	this->follow_metro_train_id = 0;
	this->cam_target_goal = Vector3(static_cast<float>(tx) + 0.5f, this->SampleHeightAt(tx + 0.5f, ty + 0.5f), static_cast<float>(ty) + 0.5f);
}

Dictionary OpenTTDWorld3D::get_camera_angles() const
{
	Dictionary d;
	d["yaw"] = this->cam_yaw_deg;
	d["pitch"] = this->cam_pitch_deg;
	d["distance"] = this->cam_distance;
	d["yaw_goal"] = this->cam_yaw_goal_deg;
	d["pitch_goal"] = this->cam_pitch_goal_deg;
	d["distance_goal"] = this->cam_distance_goal;
	d["target"] = this->cam_target;
	d["target_gx"] = this->cam_target.x;
	d["target_gz"] = this->cam_target.z;
	return d;
}

Dictionary OpenTTDWorld3D::get_stats() const
{
	Dictionary d;
	d["chunks_loaded"] = static_cast<int64_t>(this->chunks.size());
	d["chunks_rebuilt"] = static_cast<int64_t>(this->chunks_rebuilt_total);
	d["vehicle_count"] = static_cast<int64_t>(this->latest_vehicles.size());
	d["label_count"] = static_cast<int64_t>(this->latest_labels.size());
	d["text_effect_count"] = static_cast<int64_t>(this->latest_text_effects.size());
	d["map_size_x"] = static_cast<int64_t>(this->meta.size_x);
	d["map_size_y"] = static_cast<int64_t>(this->meta.size_y);
	d["climate"] = static_cast<int64_t>(this->meta.climate);
	d["calendar_year"] = static_cast<int64_t>(this->meta.calendar_year);
	d["world_ready"] = this->meta.has_valid_map;
	d["yaw"] = this->cam_yaw_deg;
	d["pitch"] = this->cam_pitch_deg;
	d["distance"] = this->cam_distance;
	d["subviewport_count"] = static_cast<int64_t>(this->active_subviewports.size());
	d["coverage_tile_count"] = static_cast<int64_t>(this->last_coverage_tile_count);
	return d;
}

Array OpenTTDWorld3D::get_industries() const
{
	Array arr;
	std::vector<Godot3DIndustryInfo> list;
	Godot3DCollectIndustries(list);
	for (const Godot3DIndustryInfo &info : list) {
		Dictionary d;
		d["type"] = static_cast<int64_t>(info.type);
		d["name"] = String::utf8(info.name.c_str());
		d["tx"] = static_cast<int64_t>(info.tx);
		d["ty"] = static_cast<int64_t>(info.ty);
		d["w"] = static_cast<int64_t>(info.width);
		d["h"] = static_cast<int64_t>(info.height);
		arr.push_back(d);
	}
	return arr;
}

Array OpenTTDWorld3D::get_transport_samples() const
{
	Array arr;
	std::vector<Godot3DTransportSample> list;
	Godot3DCollectTransportSamples(list);
	for (const Godot3DTransportSample &s : list) {
		Dictionary d;
		d["kind"] = String::utf8(s.kind.c_str());
		d["tx"] = static_cast<int64_t>(s.tx);
		d["ty"] = static_cast<int64_t>(s.ty);
		arr.push_back(d);
	}
	return arr;
}

Array OpenTTDWorld3D::get_house_samples() const
{
	Array arr;
	std::vector<Godot3DHouseSample> list;
	Godot3DCollectHouseSamples(list);
	for (const Godot3DHouseSample &s : list) {
		Dictionary d;
		d["kind"] = String::utf8(s.kind.c_str());
		d["tx"] = static_cast<int64_t>(s.tx);
		d["ty"] = static_cast<int64_t>(s.ty);
		d["era"] = static_cast<int64_t>(s.era);
		d["style"] = static_cast<int64_t>(s.style);
		d["house_id"] = static_cast<int64_t>(s.house_id);
		d["design"] = static_cast<int64_t>(s.design);
		arr.push_back(d);
	}
	return arr;
}

Array OpenTTDWorld3D::get_water_samples() const
{
	struct WaterSampleEntry {
		String kind;
		int32_t tx = 0;
		int32_t ty = 0;
		int h_min = 0;
		int h_max = 0;
		int neighbor_sloped_count = 0;
	};
	std::vector<WaterSampleEntry> sloped_rivers;
	std::vector<WaterSampleEntry> flat_rivers;
	std::vector<WaterSampleEntry> seas;

	Godot3DWorldMeta m{};
	if (!Godot3DGetWorldMeta(m, false) || !m.has_valid_map || m.size_x == 0 || m.size_y == 0) return Array();

	int max_cx = static_cast<int>((m.size_x + CHUNK_SIZE - 1) / CHUNK_SIZE);
	int max_cy = static_cast<int>((m.size_y + CHUNK_SIZE - 1) / CHUNK_SIZE);
	constexpr int HALO = 1;
	constexpr int PADDED = CHUNK_SIZE + 2 * HALO;
	std::vector<Godot3DTileData> padded;

	auto is_sloped_water = [](const Godot3DTileData &td) {
		return td.tile_class == Godot3DTileClass::Water &&
		       (td.corner_n != td.corner_w || td.corner_n != td.corner_e || td.corner_n != td.corner_s);
	};

	for (int cy = 0; cy < max_cy; cy++) {
		for (int cx = 0; cx < max_cx; cx++) {
			Godot3DFillChunkPadded(cx, cy, CHUNK_SIZE, HALO, padded);
			if (padded.size() != static_cast<size_t>(PADDED * PADDED)) continue;
			for (int ly = 0; ly < CHUNK_SIZE; ly++) {
				int ty = cy * CHUNK_SIZE + ly;
				if (ty <= 0 || ty + 1 >= static_cast<int>(m.size_y)) continue;
				for (int lx = 0; lx < CHUNK_SIZE; lx++) {
					int tx = cx * CHUNK_SIZE + lx;
					if (tx <= 0 || tx + 1 >= static_cast<int>(m.size_x)) continue;
					const Godot3DTileData &td = padded[static_cast<size_t>(ly + HALO) * PADDED + (lx + HALO)];
					if (td.tile_class != Godot3DTileClass::Water) continue;
					int h_min = std::min({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
					int h_max = std::max({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
					if (td.water_class == 2) {
						if (h_max > h_min) {
							int nbr_cnt = 0;
							const int dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
							for (int d = 0; d < 4; d++) {
								const Godot3DTileData &nt = padded[static_cast<size_t>(ly + HALO + dirs[d][1]) * PADDED + (lx + HALO + dirs[d][0])];
								if (nt.water_class == 2 && is_sloped_water(nt)) nbr_cnt++;
							}
							sloped_rivers.push_back(WaterSampleEntry{String("sloped_river"), tx, ty, h_min, h_max, nbr_cnt});
						} else if (flat_rivers.size() < 8) {
							flat_rivers.push_back(WaterSampleEntry{String("flat_river"), tx, ty, h_min, h_max, 0});
						}
					} else if (td.water_class == 0 && h_max == h_min && seas.size() < 8) {
						seas.push_back(WaterSampleEntry{String("sea"), tx, ty, h_min, h_max, 0});
					}
				}
			}
		}
	}

	std::sort(sloped_rivers.begin(), sloped_rivers.end(), [](const WaterSampleEntry &a, const WaterSampleEntry &b) {
		if (a.neighbor_sloped_count != b.neighbor_sloped_count) return a.neighbor_sloped_count > b.neighbor_sloped_count;
		return (a.h_max - a.h_min) > (b.h_max - b.h_min);
	});
	if (sloped_rivers.size() > 24) sloped_rivers.resize(24);

	Array arr;
	auto append_list = [&](const std::vector<WaterSampleEntry> &list) {
		for (const WaterSampleEntry &e : list) {
			Dictionary d;
			d["kind"] = e.kind;
			d["tx"] = static_cast<int64_t>(e.tx);
			d["ty"] = static_cast<int64_t>(e.ty);
			d["h_min"] = static_cast<int64_t>(e.h_min);
			d["h_max"] = static_cast<int64_t>(e.h_max);
			d["neighbor_sloped_count"] = static_cast<int64_t>(e.neighbor_sloped_count);
			arr.push_back(d);
		}
	};
	append_list(sloped_rivers);
	append_list(flat_rivers);
	append_list(seas);
	return arr;
}

Array OpenTTDWorld3D::get_text_effects() const
{
	Array arr;
	for (const Godot3DTextEffectData &te : this->latest_text_effects) {
		Dictionary d;
		d["kind"] = (te.kind == Godot3DTextEffectData::Kind::Rising) ? String("rising") : String("loading");
		d["text"] = String::utf8(te.text.c_str());
		d["gx"] = te.gx;
		d["gy"] = te.gy;
		d["gz"] = te.gz;
		d["progress"] = te.progress;
		d["colour_rgb"] = static_cast<int64_t>(te.colour_rgb);
		arr.push_back(d);
	}
	return arr;
}

Dictionary OpenTTDWorld3D::get_tile_info(int tx, int ty) const
{
	Dictionary d;
	Godot3DWorldMeta m{};
	if (!Godot3DGetWorldMeta(m, false) || !m.has_valid_map) return d;
	if (tx < 0 || ty < 0 || tx >= static_cast<int>(m.size_x) || ty >= static_cast<int>(m.size_y)) return d;

	int cx = tx / CHUNK_SIZE;
	int cy = ty / CHUNK_SIZE;
	int lx = tx - cx * CHUNK_SIZE;
	int ly = ty - cy * CHUNK_SIZE;
	std::vector<Godot3DTileData> chunk_tiles;
	Godot3DFillChunk(cx, cy, CHUNK_SIZE, chunk_tiles);
	size_t idx = static_cast<size_t>(ly) * CHUNK_SIZE + lx;
	if (idx >= chunk_tiles.size()) return d;

	const Godot3DTileData &td = chunk_tiles[idx];
	String tc_str = "other";
	switch (td.tile_class) {
		case Godot3DTileClass::Clear: tc_str = "clear"; break;
		case Godot3DTileClass::Trees: tc_str = "trees"; break;
		case Godot3DTileClass::Rail: tc_str = "rail"; break;
		case Godot3DTileClass::Road: tc_str = "road"; break;
		case Godot3DTileClass::Depot: tc_str = "depot"; break;
		case Godot3DTileClass::Station: tc_str = "station"; break;
		case Godot3DTileClass::House: tc_str = "house"; break;
		case Godot3DTileClass::Water: tc_str = "water"; break;
		default: break;
	}
	d["tile_class"] = tc_str;
	if (td.tile_class == Godot3DTileClass::House) {
		Godot3DHouseKind hk = static_cast<Godot3DHouseKind>(td.variant);
		int sub_x = td.dir & 1;
		int sub_y = (td.dir >> 1) & 1;
		uint8_t design = Godot3DSelectHouseDesign(hk, td.extra_id, td.house_era, td.house_style, tx - sub_x, ty - sub_y);
		d["house_kind"] = String::utf8(Godot3DHouseKindName(hk));
		d["house_era"] = static_cast<int64_t>(td.house_era);
		d["house_style"] = static_cast<int64_t>(td.house_style);
		d["house_id"] = static_cast<int64_t>(td.extra_id);
		d["house_design"] = static_cast<int64_t>(design);
	}
	d["dir"] = static_cast<int64_t>(td.dir);
	d["variant"] = static_cast<int64_t>(td.variant);
	d["rail_bits"] = static_cast<int64_t>(td.rail_bits);
	d["rail_type"] = static_cast<int64_t>(td.rail_type);
	d["has_road"] = td.has_road;
	d["has_tram"] = td.has_tram;
	d["road_bits"] = static_cast<int64_t>(td.road_bits);
	d["tram_bits"] = static_cast<int64_t>(td.tram_bits);
	d["roadside"] = static_cast<int64_t>(td.roadside);
	d["water_kind"] = static_cast<int64_t>(td.water_kind);
	d["corner_n"] = static_cast<int64_t>(td.corner_n);
	d["corner_w"] = static_cast<int64_t>(td.corner_w);
	d["corner_e"] = static_cast<int64_t>(td.corner_e);
	d["corner_s"] = static_cast<int64_t>(td.corner_s);
	return d;
}

void OpenTTDWorld3D::clear_label_hover()
{
	this->hovered_label_valid = false;
	this->hovered_label_kind = Godot3DLabelData::Kind::Town;
	this->hovered_label_id = -1;
	Godot3DSetPickLabel(false, Godot3DLabelData::Kind::Town, -1);
}

Array OpenTTDWorld3D::get_visible_labels() const
{
	Array arr;
	for (const VisibleLabelHit &lh : this->visible_label_hits) {
		Dictionary d;
		d["kind"] = String::utf8(LabelKindToString(lh.kind));
		d["id"] = static_cast<int64_t>(lh.entity_id);
		d["text"] = String::utf8(lh.text.c_str());
		d["rect"] = lh.rect;
		Vector2 c = lh.rect.get_center();
		d["cx"] = c.x;
		d["cy"] = c.y;
		arr.push_back(d);
	}
	return arr;
}

bool OpenTTDWorld3D::is_town_view_open(int town_id) const
{
	return Godot3DIsTownViewOpen(static_cast<int32_t>(town_id));
}

Array OpenTTDWorld3D::get_vehicle_samples() const
{
	Array arr;
	for (const Godot3DVehicleData &vd : this->latest_vehicles) {
		Dictionary d;
		d["id"] = static_cast<int64_t>(vd.id);
		d["kind"] = static_cast<int64_t>(vd.kind);
		d["subtype"] = static_cast<int64_t>(vd.subtype);
		d["wagon_kind"] = String::utf8(Godot3DWagonKindName(vd.wagon_kind));
		d["cargo_fill"] = static_cast<int64_t>(vd.cargo_fill);
		d["aircraft_kind"] = String::utf8(Godot3DAircraftKindName(vd.aircraft_kind));
		d["aircraft_scale_pct"] = static_cast<int64_t>(vd.aircraft_scale_pct);
		d["gx"] = vd.gx;
		d["gy"] = vd.gy;
		d["gz"] = vd.gz;
		arr.push_back(d);
	}
	return arr;
}

void OpenTTDWorld3D::spawn_wagon_showcase_at(int tx, int ty)
{
	if (this->wagon_showcase_root != nullptr) {
		this->wagon_showcase_root->queue_free();
		this->wagon_showcase_root = nullptr;
	}
	this->wagon_showcase_root = memnew(Node3D);
	this->wagon_showcase_root->set_name("WagonShowcase");
	this->add_child(this->wagon_showcase_root);

	auto add_item = [&](const Ref<ArrayMesh> &mesh, const Vector3 &pos, const Color &livery) {
		if (mesh.is_null()) return;
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(false);
		mm->set_use_custom_data(true);
		mm->set_mesh(mesh);
		mm->set_instance_count(1);
		mm->set_visible_instance_count(1);
		mm->set_instance_transform(0, Transform3D(Basis(), pos));
		mm->set_instance_custom_data(0, livery);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_multimesh(mm);
		inst->set_material_override(this->vehicle_mat);
		this->wagon_showcase_root->add_child(inst);
	};

	const Color kLiveries[3] = {
		Color(0.84f, 0.20f, 0.18f, 1.0f),
		Color(0.18f, 0.46f, 0.86f, 1.0f),
		Color(0.18f, 0.64f, 0.34f, 1.0f),
	};

	constexpr size_t kWagonCount = static_cast<size_t>(Godot3DWagonKind::Count);
	int col = 0;
	int row = 0;
	for (size_t i = 0; i < kWagonCount; i++) {
		Godot3DWagonKind wk = static_cast<Godot3DWagonKind>(i);
		bool has_open = Godot3DWagonHasOpenCargo(wk);
		Color liv = kLiveries[i % 3];

		if (has_open) {
			float px0 = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float pz0 = static_cast<float>(ty) + 0.5f + static_cast<float>(row) * 0.85f;
			float py0 = this->SampleHeightAt(px0, pz0) + 0.02f;
			add_item(this->wagon_empty_meshes[i], Vector3(px0, py0, pz0), liv);
			col++;

			float px1 = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float py1 = this->SampleHeightAt(px1, pz0) + 0.02f;
			add_item(this->wagon_loaded_meshes[i], Vector3(px1, py1, pz0), liv);
			col++;
		} else {
			float px = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float pz = static_cast<float>(ty) + 0.5f + static_cast<float>(row) * 0.85f;
			float py = this->SampleHeightAt(px, pz) + 0.02f;
			add_item(this->wagon_loaded_meshes[i], Vector3(px, py, pz), liv);
			col++;
		}
		if (col >= 10) {
			col = 0;
			row++;
		}
	}
}

void OpenTTDWorld3D::spawn_aircraft_showcase_at(int tx, int ty)
{
	if (this->aircraft_showcase_root != nullptr) {
		this->aircraft_showcase_root->queue_free();
		this->aircraft_showcase_root = nullptr;
	}
	this->aircraft_showcase_root = memnew(Node3D);
	this->aircraft_showcase_root->set_name("AircraftShowcase");
	this->add_child(this->aircraft_showcase_root);

	auto add_item = [&](const Ref<ArrayMesh> &mesh, const Vector3 &pos, const Color &livery) {
		if (mesh.is_null()) return;
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(false);
		mm->set_use_custom_data(true);
		mm->set_mesh(mesh);
		mm->set_instance_count(1);
		mm->set_visible_instance_count(1);
		mm->set_instance_transform(0, Transform3D(Basis(), pos));
		mm->set_instance_custom_data(0, livery);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_multimesh(mm);
		inst->set_material_override(this->vehicle_mat);
		this->aircraft_showcase_root->add_child(inst);
	};

	const Color kLiveries[4] = {
		Color(0.84f, 0.20f, 0.18f, 1.0f),
		Color(0.16f, 0.44f, 0.86f, 1.0f),
		Color(0.16f, 0.62f, 0.34f, 1.0f),
		Color(0.88f, 0.62f, 0.14f, 1.0f),
	};

	constexpr size_t kAircraftCount = static_cast<size_t>(Godot3DAircraftKind::Count);
	for (size_t i = 0; i < kAircraftCount; i++) {
		int c = static_cast<int>(i % 5);
		int r = static_cast<int>(i / 5);
		float px = static_cast<float>(tx) + 0.8f + static_cast<float>(c) * 1.65f;
		float pz = static_cast<float>(ty) + 0.8f + static_cast<float>(r) * 1.75f;
		float py = this->SampleHeightAt(px, pz) + 0.04f;
		add_item(this->aircraft_meshes[i], Vector3(px, py, pz), kLiveries[i % 4]);

		Godot3DAircraftKind ak = static_cast<Godot3DAircraftKind>(i);
		if (ak == Godot3DAircraftKind::LightHelicopter || ak == Godot3DAircraftKind::HeavyHelicopter) {
			float ry = py + ((ak == Godot3DAircraftKind::HeavyHelicopter) ? 0.245f : 0.235f);
			add_item(this->rotor_mesh, Vector3(px, ry, pz), Color(0.30f, 0.30f, 0.34f, 1.0f));
		}
	}
}

void OpenTTDWorld3D::spawn_truck_showcase_at(int tx, int ty)
{
	if (this->truck_showcase_root != nullptr) {
		this->truck_showcase_root->queue_free();
		this->truck_showcase_root = nullptr;
	}
	this->truck_showcase_root = memnew(Node3D);
	this->truck_showcase_root->set_name("TruckShowcase");
	this->add_child(this->truck_showcase_root);

	auto add_item = [&](const Ref<ArrayMesh> &mesh, const Vector3 &pos, const Color &livery) {
		if (mesh.is_null()) return;
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(false);
		mm->set_use_custom_data(true);
		mm->set_mesh(mesh);
		mm->set_instance_count(1);
		mm->set_visible_instance_count(1);
		mm->set_instance_transform(0, Transform3D(Basis(), pos));
		mm->set_instance_custom_data(0, livery);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_multimesh(mm);
		inst->set_material_override(this->vehicle_mat);
		this->truck_showcase_root->add_child(inst);
	};

	const Color kLiveries[3] = {
		Color(0.84f, 0.20f, 0.18f, 1.0f),
		Color(0.18f, 0.46f, 0.86f, 1.0f),
		Color(0.18f, 0.64f, 0.34f, 1.0f),
	};

	constexpr size_t kWagonCount = static_cast<size_t>(Godot3DWagonKind::Count);
	int col = 0;
	int row = 0;
	for (size_t i = 0; i < kWagonCount; i++) {
		Godot3DWagonKind wk = static_cast<Godot3DWagonKind>(i);
		bool has_open = Godot3DWagonHasOpenCargo(wk);
		Color liv = kLiveries[i % 3];

		if (has_open) {
			float px0 = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float pz0 = static_cast<float>(ty) + 0.5f + static_cast<float>(row) * 0.85f;
			float py0 = this->SampleHeightAt(px0, pz0) + 0.02f;
			add_item(this->truck_empty_meshes[i], Vector3(px0, py0, pz0), liv);
			col++;

			float px1 = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float py1 = this->SampleHeightAt(px1, pz0) + 0.02f;
			add_item(this->truck_loaded_meshes[i], Vector3(px1, py1, pz0), liv);
			col++;
		} else {
			float px = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float pz = static_cast<float>(ty) + 0.5f + static_cast<float>(row) * 0.85f;
			float py = this->SampleHeightAt(px, pz) + 0.02f;
			add_item(this->truck_loaded_meshes[i], Vector3(px, py, pz), liv);
			col++;
		}
		if (col >= 10) {
			col = 0;
			row++;
		}
	}
}

void OpenTTDWorld3D::spawn_tram_showcase_at(int tx, int ty)
{
	if (this->tram_showcase_root != nullptr) {
		this->tram_showcase_root->queue_free();
		this->tram_showcase_root = nullptr;
	}
	this->tram_showcase_root = memnew(Node3D);
	this->tram_showcase_root->set_name("TramShowcase");
	this->add_child(this->tram_showcase_root);

	const Color kLiveries[5] = {
		Color(0.78f, 0.18f, 0.16f, 1.0f),
		Color(0.16f, 0.46f, 0.84f, 1.0f),
		Color(0.16f, 0.60f, 0.34f, 1.0f),
		Color(0.84f, 0.62f, 0.14f, 1.0f),
		Color(0.24f, 0.44f, 0.58f, 1.0f),
	};

	constexpr size_t kTramCount = static_cast<size_t>(Godot3DTramKind::Count);
	for (size_t i = 0; i < kTramCount; i++) {
		Ref<ArrayMesh> mesh = this->tram_meshes[i];
		if (mesh.is_null()) continue;
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(false);
		mm->set_use_custom_data(true);
		mm->set_mesh(mesh);
		mm->set_instance_count(1);
		mm->set_visible_instance_count(1);

		float px = static_cast<float>(tx) + 0.5f + static_cast<float>(i) * 0.62f;
		float pz = static_cast<float>(ty) + 0.5f;
		float py = this->SampleHeightAt(px, pz) + 0.025f;
		mm->set_instance_transform(0, Transform3D(Basis(), Vector3(px, py, pz)));
		mm->set_instance_custom_data(0, kLiveries[i % 5]);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_multimesh(mm);
		inst->set_material_override(this->vehicle_mat);
		this->tram_showcase_root->add_child(inst);
	}
}

Dictionary OpenTTDWorld3D::setup_urbanist_demo()
{
	Godot3DUrbanistDemoInfo info{};
	bool ok = Godot3DSetupUrbanistDemo(info);
	Dictionary d;
	d["ok"] = ok;
	d["tram_tx"] = info.tram_tx;
	d["tram_ty"] = info.tram_ty;
	d["house_tx"] = info.house_tx;
	d["house_ty"] = info.house_ty;
	d["town_id"] = info.town_id;
	d["tram_tiles_count"] = info.tram_tiles_count;
	return d;
}

int OpenTTDWorld3D::open_urbanist_window(int mode, int arg1, int arg2)
{
	return static_cast<int>(Godot3DOpenUrbanistWindow(static_cast<int32_t>(mode), static_cast<int32_t>(arg1), static_cast<int32_t>(arg2)));
}

void OpenTTDWorld3D::ApplyChunkUndergroundState(ChunkEntry &chunk) const
{
	bool xray = this->underground_view_enabled;
	bool show_metro = xray || (this->metro_preview_train_id > 0);
	if (chunk.terrain_mesh != nullptr) {
		chunk.terrain_mesh->set_material_override(xray ? this->terrain_xray_mat : this->terrain_mat);
		chunk.terrain_mesh->set_cast_shadows_setting(xray ? GeometryInstance3D::SHADOW_CASTING_SETTING_OFF : GeometryInstance3D::SHADOW_CASTING_SETTING_ON);
	}
	if (chunk.water_mesh != nullptr) {
		chunk.water_mesh->set_material_override(xray ? this->water_xray_mat : this->water_mat);
	}
	if (chunk.building_mesh != nullptr) {
		chunk.building_mesh->set_material_override(xray ? this->building_xray_mat : this->building_mat);
		chunk.building_mesh->set_cast_shadows_setting(xray ? GeometryInstance3D::SHADOW_CASTING_SETTING_OFF : GeometryInstance3D::SHADOW_CASTING_SETTING_ON);
	}
	if (chunk.metro_l1_mesh != nullptr) {
		chunk.metro_l1_mesh->set_visible(show_metro);
		bool focus_l1 = !xray || (this->underground_active_level != 1);
		chunk.metro_l1_mesh->set_material_override(focus_l1 ? Ref<Material>(this->metro_active_mat) : Ref<Material>(this->metro_dim_mat));
	}
	if (chunk.metro_l2_mesh != nullptr) {
		chunk.metro_l2_mesh->set_visible(show_metro);
		bool focus_l2 = !xray || (this->underground_active_level != 0);
		chunk.metro_l2_mesh->set_material_override(focus_l2 ? Ref<Material>(this->metro_active_mat) : Ref<Material>(this->metro_dim_mat));
	}
}

void OpenTTDWorld3D::UpdateMetroTrains(double delta)
{
	bool show_metro = (this->underground_view_enabled || this->metro_preview_train_id > 0) && this->meta.has_valid_map;
	std::array<std::vector<std::pair<Transform3D, Color>>, 4> lists;
	this->latest_metro_trains.clear();
	if (show_metro) {
		Godot3DGetMetroTrains(this->latest_metro_trains);
		for (const Godot3DMetroTrainData &mt : this->latest_metro_trains) {
			size_t mi = static_cast<size_t>(std::min<uint8_t>(mt.model, 3));
			Basis basis = Basis(Vector3(0, 1, 0), mt.yaw_rad) * Basis(Vector3(1, 0, 0), -mt.pitch_rad);
			Transform3D tr(basis, Vector3(mt.gx, mt.gy + 0.04f, mt.gz));
			Color col = MetroLinePaletteColor(mt.line_color);
			lists[mi].emplace_back(tr, col);
		}
	}

	for (size_t i = 0; i < 4; i++) {
		if (this->mm_metro_trains[i] != nullptr) {
			this->mm_metro_trains[i]->set_visible(show_metro && !lists[i].empty());
			UpdateMultiMeshList(this->mm_metro_trains[i], lists[i]);
		}
	}

	if (this->metro_preview_vp != nullptr && this->metro_preview_cam != nullptr) {
		if (this->metro_preview_train_id > 0 && this->meta.has_valid_map) {
			Godot3DMetroTrainData pinfo;
			if (Godot3DGetMetroTrainInfo(this->metro_preview_train_id, pinfo)) {
				this->metro_preview_vp->set_update_mode(SubViewport::UPDATE_ALWAYS);
				Vector3 raw_t(pinfo.gx, pinfo.gy + 0.16f, pinfo.gz);
				float alpha = (delta >= 0.99) ? 1.0f : static_cast<float>(1.0 - std::exp(-delta * 16.0));
				if (!this->metro_preview_has_smooth || this->metro_preview_smooth_target.distance_squared_to(raw_t) > 16.0f) {
					this->metro_preview_smooth_target = raw_t;
					this->metro_preview_has_smooth = true;
				} else {
					this->metro_preview_smooth_target = this->metro_preview_smooth_target.lerp(raw_t, alpha);
				}
				float dist = 3.8f;
				float yaw = this->cam_yaw_deg * kDegToRad;
				float pitch = 30.0f * kDegToRad;
				float cp = std::cos(pitch);
				Vector3 offset(std::sin(yaw) * cp * dist, std::sin(pitch) * dist, std::cos(yaw) * cp * dist);
				this->metro_preview_cam->set_position(this->metro_preview_smooth_target + offset);
				this->metro_preview_cam->look_at(this->metro_preview_smooth_target, Vector3(0.0f, 1.0f, 0.0f));
				return;
			}
		}
		this->metro_preview_vp->set_update_mode(SubViewport::UPDATE_DISABLED);
		this->metro_preview_has_smooth = false;
	}
}

void OpenTTDWorld3D::set_metro_preview_train(int train_id)
{
	int clamped = std::max(0, train_id);
	bool changed = (this->metro_preview_train_id != clamped);
	this->metro_preview_train_id = clamped;
	this->metro_preview_has_smooth = false;
	if (changed) {
		for (auto &kv : this->chunks) {
			this->ApplyChunkUndergroundState(kv.second);
		}
	}
	this->UpdateMetroTrains(1.0);
}

Ref<Texture2D> OpenTTDWorld3D::get_metro_preview_texture() const
{
	if (this->metro_preview_vp == nullptr) return Ref<Texture2D>();
	return this->metro_preview_vp->get_texture();
}

void OpenTTDWorld3D::set_underground_view(bool enabled, int active_level)
{
	int clamped_lv = std::clamp(active_level, -1, 1);
	bool changed = (this->underground_view_enabled != enabled || this->underground_active_level != clamped_lv);
	this->underground_view_enabled = enabled;
	this->underground_active_level = clamped_lv;
	if (this->camera != nullptr) {
		this->camera->set_cull_mask(enabled ? 3u : 1u);
	}
	for (auto &kv : this->chunks) {
		this->ApplyChunkUndergroundState(kv.second);
	}
	if (!enabled) {
		this->metro_dragging = false;
		this->metro_hover_tx = -1;
		this->metro_hover_ty = -1;
		this->metro_depot_hover_tx = -1;
		this->metro_depot_hover_ty = -1;
		this->metro_depot_hover_level = -1;
		this->metro_train_hover_id = 0;
		if (this->metro_preview_mesh != nullptr) this->metro_preview_mesh->set_visible(false);
		if (this->metro_catchment_mesh != nullptr) this->metro_catchment_mesh->set_visible(false);
	}
	if (changed) {
		this->emit_signal("underground_view_changed", enabled, clamped_lv);
	}
}

void OpenTTDWorld3D::set_metro_tool(int tool, int axis, int length, int dir)
{
	this->metro_tool = std::clamp(tool, 0, 5);
	this->metro_tool_axis = (axis == 1) ? 1 : 0;
	this->metro_tool_length = std::clamp(length, 1, 3);
	this->metro_tool_dir = std::clamp(dir, 0, 3);
	this->metro_dragging = false;
	if (this->metro_tool != 0) {
		this->metro_pick_line_id = 0;
		if (!this->underground_view_enabled) {
			this->set_underground_view(true, (this->underground_active_level < 0) ? 0 : this->underground_active_level);
		}
	}
}

void OpenTTDWorld3D::set_metro_pick_line(int line_id)
{
	this->metro_pick_line_id = std::max(0, line_id);
	if (this->metro_pick_line_id > 0) {
		this->metro_tool = 0;
		this->metro_dragging = false;
		if (!this->underground_view_enabled) {
			this->set_underground_view(true, -1);
		}
	}
}

void OpenTTDWorld3D::clear_metro_tools()
{
	this->metro_tool = 0;
	this->metro_pick_line_id = 0;
	this->metro_dragging = false;
	if (this->metro_preview_mesh != nullptr) this->metro_preview_mesh->set_visible(false);
	if (this->metro_catchment_mesh != nullptr) this->metro_catchment_mesh->set_visible(false);
}

Dictionary OpenTTDWorld3D::raycast_metro_tile(const Vector2 &screen_pos, int level) const
{
	Dictionary d;
	d["hit"] = false;
	d["tx"] = -1;
	d["ty"] = -1;
	if (this->camera == nullptr || !this->meta.has_valid_map) return d;

	int lv = (level >= 0 && level <= 1) ? level : ((this->underground_active_level == 1) ? 1 : 0);
	float depth = MetroLevelDepth(static_cast<uint8_t>(lv));
	Vector3 origin = this->camera->project_ray_origin(screen_pos);
	Vector3 dir = this->camera->project_ray_normal(screen_pos).normalized();
	if (std::abs(dir.y) < 1e-4f) return d;

	float y_est = this->cam_target.y - depth;
	Vector3 hit = origin;
	for (int iter = 0; iter < 3; iter++) {
		float t = (y_est - origin.y) / dir.y;
		if (t < 0.2f || t > 400.0f) return d;
		hit = origin + dir * t;
		float surf = this->SampleHeightAt(hit.x, hit.z);
		y_est = surf - depth;
	}
	int tx = static_cast<int>(std::floor(hit.x));
	int ty = static_cast<int>(std::floor(hit.z));
	if (tx < 0 || ty < 0 || tx >= static_cast<int>(this->meta.size_x) || ty >= static_cast<int>(this->meta.size_y)) return d;

	d["hit"] = true;
	d["tx"] = static_cast<int64_t>(tx);
	d["ty"] = static_cast<int64_t>(ty);
	return d;
}

void OpenTTDWorld3D::update_metro_hover(const Vector2 &screen_pos)
{
	if (this->is_metro_tool_active()) {
		this->metro_depot_hover_tx = -1;
		this->metro_depot_hover_ty = -1;
		this->metro_depot_hover_level = -1;
		this->metro_train_hover_id = 0;
		Dictionary hit = this->raycast_metro_tile(screen_pos, -1);
		if (hit.get("hit", false)) {
			this->metro_hover_tx = static_cast<int>(static_cast<int64_t>(hit["tx"]));
			this->metro_hover_ty = static_cast<int>(static_cast<int64_t>(hit["ty"]));
		} else {
			this->metro_hover_tx = -1;
			this->metro_hover_ty = -1;
		}
		return;
	}
	this->metro_hover_tx = -1;
	this->metro_hover_ty = -1;
	if (!this->underground_view_enabled) {
		this->metro_depot_hover_tx = -1;
		this->metro_depot_hover_ty = -1;
		this->metro_depot_hover_level = -1;
		this->metro_train_hover_id = 0;
		return;
	}
	int tid = this->raycast_metro_train(screen_pos);
	if (tid > 0) {
		this->metro_train_hover_id = tid;
		this->metro_depot_hover_tx = -1;
		this->metro_depot_hover_ty = -1;
		this->metro_depot_hover_level = -1;
		return;
	}
	this->metro_train_hover_id = 0;
	Dictionary dhit = this->raycast_metro_depot(screen_pos);
	if (dhit.get("hit", false)) {
		this->metro_depot_hover_tx = static_cast<int>(static_cast<int64_t>(dhit["tx"]));
		this->metro_depot_hover_ty = static_cast<int>(static_cast<int64_t>(dhit["ty"]));
		this->metro_depot_hover_level = static_cast<int>(static_cast<int64_t>(dhit["level"]));
	} else {
		this->metro_depot_hover_tx = -1;
		this->metro_depot_hover_ty = -1;
		this->metro_depot_hover_level = -1;
	}
}

bool OpenTTDWorld3D::RayIntersectMetroTrain(const Vector3 &origin, const Vector3 &dir, int32_t &out_id, float &best_t) const
{
	if (!this->underground_view_enabled || !this->meta.has_valid_map) return false;
	std::vector<Godot3DMetroTrainData> mtrains_buf;
	const std::vector<Godot3DMetroTrainData> *src = &this->latest_metro_trains;
	if (src->empty()) {
		Godot3DGetMetroTrains(mtrains_buf);
		src = &mtrains_buf;
	}
	bool found = false;
	for (const Godot3DMetroTrainData &mt : *src) {
		if (mt.id <= 0) continue;
		if (this->underground_active_level >= 0 && static_cast<int>(mt.level) != this->underground_active_level) continue;
		float cp = std::cos(mt.pitch_rad);
		Vector3 fwd(std::sin(mt.yaw_rad) * cp, std::sin(mt.pitch_rad), std::cos(mt.yaw_rad) * cp);
		Vector3 base_center(mt.gx, mt.gy + 0.16f, mt.gz);
		static constexpr float kOffsets[3] = { 0.0f, -0.34f, 0.34f };
		static constexpr float kRadiusSq = 0.34f * 0.34f;
		for (float off : kOffsets) {
			Vector3 c = base_center + fwd * off;
			Vector3 oc = origin - c;
			float b = oc.dot(dir);
			float cv = oc.dot(oc) - kRadiusSq;
			float disc = b * b - cv;
			if (disc < 0.0f) continue;
			float t = -b - std::sqrt(disc);
			if (t > 0.1f && t < best_t) {
				best_t = t;
				out_id = mt.id;
				found = true;
			}
		}
	}
	return found;
}

int OpenTTDWorld3D::raycast_metro_train(const Vector2 &screen_pos) const
{
	if (this->camera == nullptr || !this->underground_view_enabled || !this->meta.has_valid_map) return 0;
	Vector3 origin = this->camera->project_ray_origin(screen_pos);
	Vector3 dir = this->camera->project_ray_normal(screen_pos).normalized();
	int32_t out_id = 0;
	float best_t = 1e6f;
	return this->RayIntersectMetroTrain(origin, dir, out_id, best_t) ? static_cast<int>(out_id) : 0;
}

bool OpenTTDWorld3D::try_click_metro_train(const Vector2 &screen_pos)
{
	int tid = this->raycast_metro_train(screen_pos);
	if (tid <= 0) return false;
	this->emit_signal("metro_train_clicked", static_cast<int64_t>(tid));
	return true;
}

Vector2 OpenTTDWorld3D::project_metro_train_to_screen(int train_id) const
{
	if (this->camera == nullptr || !this->meta.has_valid_map) return Vector2(-1.0f, -1.0f);
	Godot3DMetroTrainData info;
	if (!Godot3DGetMetroTrainInfo(train_id, info)) return Vector2(-1.0f, -1.0f);
	return this->camera->unproject_position(Vector3(info.gx, info.gy + 0.16f, info.gz));
}

bool OpenTTDWorld3D::jump_to_metro_train(int train_id)
{
	Godot3DMetroTrainData info;
	if (!Godot3DGetMetroTrainInfo(train_id, info)) return false;
	this->follow_metro_train_id = 0;
	if (!this->underground_view_enabled) {
		this->set_underground_view(true, -1);
	}
	this->cam_target_goal = Vector3(info.gx, this->SampleHeightAt(info.gx, info.gz), info.gz);
	return true;
}

void OpenTTDWorld3D::set_follow_metro_train(int train_id)
{
	this->follow_metro_train_id = std::max(0, train_id);
	if (this->follow_metro_train_id > 0 && !this->underground_view_enabled) {
		this->set_underground_view(true, -1);
	}
}

Dictionary OpenTTDWorld3D::raycast_metro_depot(const Vector2 &screen_pos) const
{
	Dictionary d;
	d["hit"] = false;
	d["tx"] = -1;
	d["ty"] = -1;
	d["level"] = -1;
	if (this->camera == nullptr || !this->meta.has_valid_map || !this->underground_view_enabled) return d;

	Vector3 origin = this->camera->project_ray_origin(screen_pos);
	Vector3 dir = this->camera->project_ray_normal(screen_pos).normalized();
	if (std::abs(dir.y) < 1e-4f) return d;

	int levels_to_try[2] = {0, 1};
	int level_count = 0;
	if (this->underground_active_level == 0) {
		levels_to_try[0] = 0;
		level_count = 1;
	} else if (this->underground_active_level == 1) {
		levels_to_try[0] = 1;
		level_count = 1;
	} else {
		levels_to_try[0] = 0;
		levels_to_try[1] = 1;
		level_count = 2;
	}

	static constexpr float kHeightOffsets[3] = { -0.16f, 0.0f, -0.30f };
	for (int li = 0; li < level_count; li++) {
		int lv = levels_to_try[li];
		float base_depth = MetroLevelDepth(static_cast<uint8_t>(lv));
		for (float hoff : kHeightOffsets) {
			float depth = base_depth + hoff;
			float y_est = this->cam_target.y - depth;
			Vector3 hit = origin;
			bool valid_t = true;
			for (int iter = 0; iter < 3; iter++) {
				float t = (y_est - origin.y) / dir.y;
				if (t < 0.2f || t > 400.0f) { valid_t = false; break; }
				hit = origin + dir * t;
				float surf = this->SampleHeightAt(hit.x, hit.z);
				y_est = surf - depth;
			}
			if (!valid_t) continue;
			int tx = static_cast<int>(std::floor(hit.x));
			int ty = static_cast<int>(std::floor(hit.z));
			if (tx < 0 || ty < 0 || tx >= static_cast<int>(this->meta.size_x) || ty >= static_cast<int>(this->meta.size_y)) continue;
			if (Godot3DHasMetroDepotAtTile(tx, ty, lv)) {
				d["hit"] = true;
				d["tx"] = static_cast<int64_t>(tx);
				d["ty"] = static_cast<int64_t>(ty);
				d["level"] = static_cast<int64_t>(lv);
				return d;
			}
		}
	}
	return d;
}

bool OpenTTDWorld3D::try_click_metro_depot(const Vector2 &screen_pos)
{
	Dictionary dhit = this->raycast_metro_depot(screen_pos);
	if (!dhit.get("hit", false)) return false;
	int tx = static_cast<int>(static_cast<int64_t>(dhit["tx"]));
	int ty = static_cast<int>(static_cast<int64_t>(dhit["ty"]));
	int lv = static_cast<int>(static_cast<int64_t>(dhit["level"]));
	this->emit_signal("metro_depot_clicked", static_cast<int64_t>(tx), static_cast<int64_t>(ty), static_cast<int64_t>(lv));
	return true;
}

Vector2 OpenTTDWorld3D::project_metro_tile_to_screen(int tx, int ty, int level) const
{
	if (this->camera == nullptr || !this->meta.has_valid_map) return Vector2(-1.0f, -1.0f);
	float depth = MetroLevelDepth(static_cast<uint8_t>(std::clamp(level, 0, 1)));
	float cx = static_cast<float>(tx) + 0.5f;
	float cz = static_cast<float>(ty) + 0.5f;
	float cy = this->SampleHeightAt(cx, cz) - depth + 0.16f;
	return this->camera->unproject_position(Vector3(cx, cy, cz));
}

bool OpenTTDWorld3D::handle_metro_mouse_button(const Vector2 &screen_pos, bool pressed)
{
	if (!this->is_metro_tool_active()) return false;
	Dictionary hit = this->raycast_metro_tile(screen_pos, -1);
	if (!hit.get("hit", false)) {
		if (!pressed) this->metro_dragging = false;
		return false;
	}
	int tx = static_cast<int>(static_cast<int64_t>(hit["tx"]));
	int ty = static_cast<int>(static_cast<int64_t>(hit["ty"]));
	this->metro_hover_tx = tx;
	this->metro_hover_ty = ty;

	int lv = (this->underground_active_level == 1) ? 1 : 0;

	if (this->metro_pick_line_id > 0) {
		if (pressed) {
			int st_id = this->get_metro_station_at_tile(tx, ty, this->underground_active_level);
			if (st_id >= 0) {
				this->metro_add_line_stop(this->metro_pick_line_id, st_id);
			} else {
				this->last_metro_error = "Click directly on an underground metro station";
				this->emit_signal("metro_feedback", false, this->last_metro_error);
			}
		}
		return true;
	}

	if (this->metro_tool == 1) { // Tunnel drag
		if (pressed) {
			this->metro_dragging = true;
			this->metro_drag_start_tx = tx;
			this->metro_drag_start_ty = ty;
		} else if (this->metro_dragging) {
			this->metro_dragging = false;
			this->metro_build_tunnel(this->metro_drag_start_tx, this->metro_drag_start_ty, tx, ty, lv);
		}
		return true;
	}

	if (!pressed) return true;

	if (this->metro_tool == 2) {
		this->metro_build_station(tx, ty, lv, this->metro_tool_axis, this->metro_tool_length);
	} else if (this->metro_tool == 3) {
		this->metro_build_ramp(tx, ty, this->metro_tool_dir);
	} else if (this->metro_tool == 4) {
		if (Godot3DHasMetroDepotAtTile(tx, ty, lv)) {
			this->emit_signal("metro_depot_clicked", static_cast<int64_t>(tx), static_cast<int64_t>(ty), static_cast<int64_t>(lv));
			return true;
		}
		Dictionary dhit = this->raycast_metro_depot(screen_pos);
		if (dhit.get("hit", false)) {
			this->emit_signal("metro_depot_clicked", dhit["tx"], dhit["ty"], dhit["level"]);
			return true;
		}
		this->metro_build_depot(tx, ty, lv, this->metro_tool_dir);
	} else if (this->metro_tool == 5) {
		this->metro_demolish(tx, ty, lv);
	}
	return true;
}

void OpenTTDWorld3D::update_metro_preview()
{
	if (this->metro_preview_mesh == nullptr) return;
	if (!this->underground_view_enabled || !this->meta.has_valid_map) {
		this->metro_preview_mesh->set_visible(false);
		if (this->metro_catchment_mesh != nullptr) this->metro_catchment_mesh->set_visible(false);
		return;
	}

	auto add_u_outline = [&](MeshData &pm_out, int tx, int ty, float d, const Color &col) {
		if (tx < 0 || ty < 0 || tx >= static_cast<int>(this->meta.size_x) || ty >= static_cast<int>(this->meta.size_y)) return;
		float sy = this->SampleHeightAt(static_cast<float>(tx) + 0.5f, static_cast<float>(ty) + 0.5f) - d + 0.34f;
		float x0 = static_cast<float>(tx) + 0.05f, x1 = static_cast<float>(tx) + 0.95f;
		float z0 = static_cast<float>(ty) + 0.05f, z1 = static_cast<float>(ty) + 0.95f;
		pm_out.add_beam(Vector3(x0, sy, z0), Vector3(x1, sy, z0), 0.07f, 0.04f, col);
		pm_out.add_beam(Vector3(x1, sy, z0), Vector3(x1, sy, z1), 0.07f, 0.04f, col);
		pm_out.add_beam(Vector3(x1, sy, z1), Vector3(x0, sy, z1), 0.07f, 0.04f, col);
		pm_out.add_beam(Vector3(x0, sy, z1), Vector3(x0, sy, z0), 0.07f, 0.04f, col);
	};

	if (!this->is_metro_tool_active()) {
		if (this->metro_catchment_mesh != nullptr) this->metro_catchment_mesh->set_visible(false);
		int hl_tid = (this->metro_train_hover_id > 0) ? this->metro_train_hover_id : this->follow_metro_train_id;
		if (hl_tid > 0) {
			Godot3DMetroTrainData hinfo;
			if (Godot3DGetMetroTrainInfo(hl_tid, hinfo)) {
				MeshData pm;
				float cp = std::cos(hinfo.pitch_rad);
				Vector3 fwd(std::sin(hinfo.yaw_rad) * cp, std::sin(hinfo.pitch_rad), std::cos(hinfo.yaw_rad) * cp);
				Vector3 right(std::cos(hinfo.yaw_rad), 0.0f, -std::sin(hinfo.yaw_rad));
				Vector3 c(hinfo.gx, hinfo.gy + 0.16f, hinfo.gz);
				Color hc(0.28f, 0.96f, 1.0f);
				float hw = 0.22f, hl = 0.68f, hh = 0.16f;
				Vector3 p0 = c - right * hw - fwd * hl + Vector3(0, hh, 0);
				Vector3 p1 = c + right * hw - fwd * hl + Vector3(0, hh, 0);
				Vector3 p2 = c + right * hw + fwd * hl + Vector3(0, hh, 0);
				Vector3 p3 = c - right * hw + fwd * hl + Vector3(0, hh, 0);
				pm.add_beam(p0, p1, 0.05f, 0.035f, hc);
				pm.add_beam(p1, p2, 0.05f, 0.035f, hc);
				pm.add_beam(p2, p3, 0.05f, 0.035f, hc);
				pm.add_beam(p3, p0, 0.05f, 0.035f, hc);
				this->metro_preview_mesh->set_material_override(this->selection_mat);
				this->metro_preview_mesh->set_mesh(pm.build_mesh());
				this->metro_preview_mesh->set_visible(true);
				return;
			}
		}
		if (this->metro_depot_hover_tx >= 0 && this->metro_depot_hover_ty >= 0 && this->metro_depot_hover_level >= 0) {
			MeshData pm;
			float d = MetroLevelDepth(static_cast<uint8_t>(std::clamp(this->metro_depot_hover_level, 0, 1)));
			add_u_outline(pm, this->metro_depot_hover_tx, this->metro_depot_hover_ty, d - 0.14f, Color(0.28f, 0.96f, 0.85f));
			this->metro_preview_mesh->set_material_override(this->selection_mat);
			this->metro_preview_mesh->set_mesh(pm.build_mesh());
			this->metro_preview_mesh->set_visible(true);
		} else {
			this->metro_preview_mesh->set_visible(false);
		}
		return;
	}

	if (this->metro_hover_tx < 0 || this->metro_hover_ty < 0) {
		this->metro_preview_mesh->set_visible(false);
		if (this->metro_catchment_mesh != nullptr) this->metro_catchment_mesh->set_visible(false);
		return;
	}

	int lv = (this->underground_active_level == 1) ? 1 : 0;
	float depth = MetroLevelDepth(static_cast<uint8_t>(lv));
	MeshData pm;
	bool is_red = (this->metro_tool == 5);
	Color pcol = is_red ? Color(1.0f, 0.24f, 0.20f) : Color(0.22f, 0.88f, 1.0f);

	if (this->metro_tool == 1 && this->metro_dragging) {
		int cx = this->metro_drag_start_tx;
		int cy = this->metro_drag_start_ty;
		add_u_outline(pm, cx, cy, depth, pcol);
		int sx = (this->metro_hover_tx > cx) ? 1 : -1;
		while (cx != this->metro_hover_tx) {
			cx += sx;
			add_u_outline(pm, cx, cy, depth, pcol);
		}
		int sy_step = (this->metro_hover_ty > cy) ? 1 : -1;
		while (cy != this->metro_hover_ty) {
			cy += sy_step;
			add_u_outline(pm, cx, cy, depth, pcol);
		}
	} else if (this->metro_tool == 2) {
		int len = std::clamp(this->metro_tool_length, 1, 3);
		for (int i = 0; i < len; i++) {
			int px = this->metro_hover_tx + (this->metro_tool_axis == 0 ? i : 0);
			int py = this->metro_hover_ty + (this->metro_tool_axis == 1 ? i : 0);
			add_u_outline(pm, px, py, depth, pcol);
		}
		if (this->metro_catchment_mesh != nullptr) {
			std::vector<Godot3DCoverageTile> cov;
			Godot3DGetMetroTileCatchment(this->metro_hover_tx, this->metro_hover_ty, this->metro_tool_axis, len, cov);
			MeshData cm;
			for (const Godot3DCoverageTile &ct : cov) {
				if (ct.kind == 1 || (std::abs(ct.tx - this->metro_hover_tx) == 5 || std::abs(ct.ty - this->metro_hover_ty) == 5)) {
					float h = this->SampleHeightAt(ct.tx + 0.5f, ct.ty + 0.5f) + 0.04f;
					Color c = (ct.kind == 1) ? Color(0.28f, 0.92f, 1.0f, 0.45f) : Color(0.28f, 0.85f, 1.0f, 0.28f);
					cm.add_quad_facing(Vector3(ct.tx + 0.06f, h, ct.ty + 0.06f), Vector3(ct.tx + 0.94f, h, ct.ty + 0.06f),
						Vector3(ct.tx + 0.94f, h, ct.ty + 0.94f), Vector3(ct.tx + 0.06f, h, ct.ty + 0.94f), Vector3(0, 1, 0), c);
				}
			}
			this->metro_catchment_mesh->set_mesh(cm.build_mesh());
			this->metro_catchment_mesh->set_visible(true);
		}
	} else if (this->metro_tool == 3) {
		static constexpr int kDx[4] = {-1, 0, 1, 0};
		static constexpr int kDy[4] = {0, 1, 0, -1};
		add_u_outline(pm, this->metro_hover_tx, this->metro_hover_ty, 1.35f, pcol);
		add_u_outline(pm, this->metro_hover_tx + kDx[this->metro_tool_dir & 3], this->metro_hover_ty + kDy[this->metro_tool_dir & 3], 2.65f, Color(0.32f, 0.98f, 0.54f));
	} else {
		add_u_outline(pm, this->metro_hover_tx, this->metro_hover_ty, depth, pcol);
	}

	if (this->metro_tool != 2 && this->metro_catchment_mesh != nullptr) {
		this->metro_catchment_mesh->set_visible(false);
	}
	this->metro_preview_mesh->set_material_override(is_red ? this->selection_red_mat : this->selection_mat);
	this->metro_preview_mesh->set_mesh(pm.build_mesh());
	this->metro_preview_mesh->set_visible(true);
}

Array OpenTTDWorld3D::get_metro_lines() const
{
	std::vector<Godot3DMetroLineSummary> lines;
	Godot3DGetMetroLines(lines);
	Array arr;
	for (const Godot3DMetroLineSummary &l : lines) {
		Dictionary d;
		d["id"] = static_cast<int64_t>(l.id);
		d["name"] = String::utf8(l.name.c_str());
		d["color_index"] = static_cast<int64_t>(l.color_index);
		d["color"] = MetroLinePaletteColor(l.color_index);
		d["is_loop"] = l.is_loop;
		d["path_valid"] = l.path_valid;
		d["train_count"] = static_cast<int64_t>(l.train_count);
		d["riders_this_month"] = static_cast<int64_t>(l.riders_this_month);
		d["profit_this_month"] = static_cast<int64_t>(l.profit_this_month);
		Array stop_ids, stop_names;
		for (int32_t sid : l.stop_ids) stop_ids.push_back(static_cast<int64_t>(sid));
		for (const std::string &sn : l.stop_names) stop_names.push_back(String::utf8(sn.c_str()));
		d["stop_ids"] = stop_ids;
		d["stop_names"] = stop_names;
		arr.push_back(d);
	}
	return arr;
}

Array OpenTTDWorld3D::get_metro_catalog() const
{
	std::vector<Godot3DMetroCatalogEntry> cat;
	Godot3DGetMetroCatalog(cat);
	Array arr;
	for (const Godot3DMetroCatalogEntry &e : cat) {
		Dictionary d;
		d["model"] = static_cast<int64_t>(e.model);
		d["name"] = String::utf8(e.name.c_str());
		d["intro_year"] = static_cast<int64_t>(e.intro_year);
		d["available"] = e.available;
		d["capacity"] = static_cast<int64_t>(e.capacity);
		d["speed_kmh"] = static_cast<int64_t>(e.speed_kmh);
		d["num_cars"] = static_cast<int64_t>(e.num_cars);
		d["buy_cost"] = static_cast<int64_t>(e.buy_cost);
		d["run_cost"] = static_cast<int64_t>(e.run_cost);
		arr.push_back(d);
	}
	return arr;
}

Dictionary OpenTTDWorld3D::MetroTrainDataToDict(const Godot3DMetroTrainData &t)
{
	Dictionary d;
	d["id"] = static_cast<int64_t>(t.id);
	d["line_id"] = static_cast<int64_t>(t.line_id);
	d["model"] = static_cast<int64_t>(t.model);
	d["line_color"] = static_cast<int64_t>(t.line_color);
	d["color"] = MetroLinePaletteColor(t.line_color);
	d["num_cars"] = static_cast<int64_t>(t.num_cars);
	d["level"] = static_cast<int64_t>(t.level);
	d["gx"] = t.gx;
	d["gy"] = t.gy;
	d["gz"] = t.gz;
	d["passengers"] = static_cast<int64_t>(t.passengers);
	d["capacity"] = static_cast<int64_t>(t.capacity);
	d["at_station"] = t.at_station;
	d["stopped"] = t.stopped;
	d["reverse_dir"] = t.reverse_dir;
	d["speed_kmh"] = static_cast<int64_t>(t.speed_kmh);
	d["max_speed_kmh"] = static_cast<int64_t>(t.max_speed_kmh);
	d["profit_this_year"] = static_cast<int64_t>(t.profit_this_year);
	d["profit_last_year"] = static_cast<int64_t>(t.profit_last_year);
	d["run_cost_per_year"] = static_cast<int64_t>(t.run_cost_per_year);
	d["line_name"] = String::utf8(t.line_name.c_str());
	d["model_name"] = String::utf8(t.model_name.c_str());
	d["current_station_name"] = String::utf8(t.current_station_name.c_str());
	d["next_station_name"] = String::utf8(t.next_station_name.c_str());
	d["status_text"] = String::utf8(t.status_text.c_str());
	d["next_stop_index"] = static_cast<int64_t>(t.next_stop_index);
	d["next_station_tx"] = static_cast<int64_t>(t.next_station_tx);
	d["next_station_ty"] = static_cast<int64_t>(t.next_station_ty);
	d["line_is_loop"] = t.line_is_loop;
	d["custom_name"] = String::utf8(t.custom_name.c_str());
	Array sarr;
	for (const std::string &sn : t.stop_names) sarr.push_back(String::utf8(sn.c_str()));
	d["stop_names"] = sarr;
	return d;
}

Array OpenTTDWorld3D::get_metro_trains() const
{
	std::vector<Godot3DMetroTrainData> mtrains;
	Godot3DGetMetroTrains(mtrains);
	Array arr;
	for (const Godot3DMetroTrainData &t : mtrains) {
		arr.push_back(MetroTrainDataToDict(t));
	}
	return arr;
}

Dictionary OpenTTDWorld3D::get_metro_train_info(int train_id) const
{
	Godot3DMetroTrainData t;
	if (!Godot3DGetMetroTrainInfo(train_id, t)) return Dictionary{};
	return MetroTrainDataToDict(t);
}

int OpenTTDWorld3D::get_metro_station_at_tile(int tx, int ty, int level) const
{
	return static_cast<int>(Godot3DGetMetroStationAtTile(tx, ty, level));
}

bool OpenTTDWorld3D::metro_build_tunnel(int x0, int y0, int x1, int y1, int level)
{
	std::string err;
	bool ok = Godot3DMetroBuildTunnel(x0, y0, x1, y1, level, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Tunnel excavated") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_build_station(int tx, int ty, int level, int axis, int length)
{
	std::string err;
	bool ok = Godot3DMetroBuildStation(tx, ty, level, axis, length, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Underground metro station built") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_build_ramp(int tx, int ty, int dir)
{
	std::string err;
	bool ok = Godot3DMetroBuildRamp(tx, ty, dir, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Level -1 <-> Level -2 ramp built") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_build_depot(int tx, int ty, int level, int dir)
{
	std::string err;
	bool ok = Godot3DMetroBuildDepot(tx, ty, level, dir, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Underground metro depot built — click depot to buy trains") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_demolish(int tx, int ty, int level)
{
	std::string err;
	bool ok = Godot3DMetroDemolish(tx, ty, level, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Underground tile cleared") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

int OpenTTDWorld3D::metro_create_line(const String &name, int color_index)
{
	std::string err;
	CharString utf = name.utf8();
	int lid = static_cast<int>(Godot3DMetroCreateLine(utf.get_data(), color_index, err));
	bool ok = (lid > 0);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro line created") : this->last_metro_error);
	if (ok) this->emit_signal("metro_changed");
	return lid;
}

bool OpenTTDWorld3D::metro_delete_line(int line_id)
{
	std::string err;
	bool ok = Godot3DMetroDeleteLine(line_id, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro line deleted") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_add_line_stop(int line_id, int station_id)
{
	std::string err;
	bool ok = Godot3DMetroAddLineStop(line_id, station_id, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Station added to metro line") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_remove_line_stop(int line_id, int stop_idx)
{
	std::string err;
	bool ok = Godot3DMetroRemoveLineStop(line_id, stop_idx, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Stop removed") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_toggle_line_loop(int line_id)
{
	std::string err;
	bool ok = Godot3DMetroToggleLineLoop(line_id, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Line route mode updated") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

bool OpenTTDWorld3D::metro_set_line_color(int line_id, int color_index)
{
	std::string err;
	bool ok = Godot3DMetroSetLineColor(line_id, color_index, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Line color updated") : this->last_metro_error);
	if (ok) { this->metro_chunks_dirty = true; this->emit_signal("metro_changed"); }
	return ok;
}

int OpenTTDWorld3D::metro_buy_train(int line_id, int model)
{
	std::string err;
	int tid = static_cast<int>(Godot3DMetroBuyTrain(line_id, model, err));
	bool ok = (tid > 0);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro train deployed to line") : this->last_metro_error);
	if (ok) this->emit_signal("metro_changed");
	return tid;
}

bool OpenTTDWorld3D::metro_sell_train(int train_id)
{
	std::string err;
	bool ok = Godot3DMetroSellTrain(train_id, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro train retired") : this->last_metro_error);
	if (ok) {
		if (this->follow_metro_train_id == train_id) this->follow_metro_train_id = 0;
		if (this->metro_train_hover_id == train_id) this->metro_train_hover_id = 0;
		this->emit_signal("metro_changed");
	}
	return ok;
}

bool OpenTTDWorld3D::metro_toggle_train_stopped(int train_id)
{
	std::string err;
	bool ok = Godot3DMetroToggleTrainStopped(train_id, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro train state updated") : this->last_metro_error);
	if (ok) this->emit_signal("metro_changed");
	return ok;
}

bool OpenTTDWorld3D::metro_reverse_train(int train_id)
{
	std::string err;
	bool ok = Godot3DMetroReverseTrain(train_id, err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro train reversed") : this->last_metro_error);
	if (ok) this->emit_signal("metro_changed");
	return ok;
}

bool OpenTTDWorld3D::metro_rename_train(int train_id, const String &name)
{
	std::string err;
	CharString utf = name.utf8();
	bool ok = Godot3DMetroRenameTrain(train_id, utf.get_data(), err);
	this->last_metro_error = ok ? String("") : String::utf8(err.c_str());
	this->emit_signal("metro_feedback", ok, ok ? String("Metro train renamed") : this->last_metro_error);
	if (ok) this->emit_signal("metro_changed");
	return ok;
}
