#include "openttd_world_3d.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/label_settings.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/sky.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>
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

	void add_tri_smooth_vcol(const Vector3 &a, const Vector3 &b, const Vector3 &c,
		const Vector3 &na, const Vector3 &nb, const Vector3 &nc,
		const Vector3 &outward, const Color &ca, const Color &cb, const Color &cc,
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
			colors.push_back(ca); colors.push_back(cc); colors.push_back(cb);
			uvs.push_back(uva); uvs.push_back(uvc); uvs.push_back(uvb);
		} else {
			verts.push_back(a); verts.push_back(b); verts.push_back(c);
			norms.push_back(na); norms.push_back(nb); norms.push_back(nc);
			colors.push_back(ca); colors.push_back(cb); colors.push_back(cc);
			uvs.push_back(uva); uvs.push_back(uvb); uvs.push_back(uvc);
		}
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

	void add_tri_smooth_uv2_vcol(const Vector3 &a, const Vector3 &b, const Vector3 &c,
		const Vector3 &na, const Vector3 &nb, const Vector3 &nc,
		const Vector3 &outward, const Color &ca, const Color &cb, const Color &cc,
		const Vector2 &uva, const Vector2 &uvb, const Vector2 &uvc,
		const Vector2 &uv2a, const Vector2 &uv2b, const Vector2 &uv2c)
	{
		Vector3 fn = (c - a).cross(b - a);
		float len = fn.length();
		if (len < 1e-6f) return;
		if (fn.dot(outward) < 0.0f) {
			verts.push_back(a); verts.push_back(c); verts.push_back(b);
			norms.push_back(na); norms.push_back(nc); norms.push_back(nb);
			colors.push_back(ca); colors.push_back(cc); colors.push_back(cb);
			uvs.push_back(uva); uvs.push_back(uvc); uvs.push_back(uvb);
			uv2s.push_back(uv2a); uv2s.push_back(uv2c); uv2s.push_back(uv2b);
		} else {
			verts.push_back(a); verts.push_back(b); verts.push_back(c);
			norms.push_back(na); norms.push_back(nb); norms.push_back(nc);
			colors.push_back(ca); colors.push_back(cb); colors.push_back(cc);
			uvs.push_back(uva); uvs.push_back(uvb); uvs.push_back(uvc);
			uv2s.push_back(uv2a); uv2s.push_back(uv2b); uv2s.push_back(uv2c);
		}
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

	void rotate_range_y(size_t start_vert, const Vector3 &pivot, float yaw_rad, float scale_xz = 1.0f)
	{
		const float c = std::cos(yaw_rad);
		const float s = std::sin(yaw_rad);
		const float inv_sxz = (scale_xz > 1e-4f) ? (1.0f / scale_xz) : 1.0f;
		for (size_t i = start_vert; i < verts.size(); i++) {
			float dx = (verts[i].x - pivot.x) * scale_xz;
			float dz = (verts[i].z - pivot.z) * scale_xz;
			verts[i].x = pivot.x + dx * c - dz * s;
			verts[i].z = pivot.z + dx * s + dz * c;
			float nx = norms[i].x * inv_sxz;
			float ny = norms[i].y;
			float nz = norms[i].z * inv_sxz;
			Vector3 rn(nx * c - nz * s, ny, nx * s + nz * c);
			float rlen = rn.length();
			norms[i] = (rlen > 1e-6f) ? (rn / rlen) : Vector3(0, 1, 0);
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
	// Rich, balanced natural sRGB bases (world-space fBM & biome transitions happen seamlessly across corners)
	if (td.ground_kind == 4) { // Snow (matte <0.85 linear to preserve crisp sun relief & sky-blue shadow contrast)
		return Color(0.76f, 0.81f, 0.89f, 1.0f);
	}
	if (td.ground_kind == 5) { // Desert (warm sandstone-ochre rather than flat pale yellow)
		return Color(0.76f, 0.60f, 0.37f, 1.0f);
	}
	if (td.ground_kind == 2) { // Rocks (warm mineral granite)
		return Color(0.42f, 0.40f, 0.37f, 1.0f);
	}
	if (td.ground_kind == 3) { // Farm fields (deep natural loam, clover & golden wheat hues)
		static const Color kFields[5] = {
			Color(0.32f, 0.49f, 0.16f, 1.0f),
			Color(0.68f, 0.54f, 0.18f, 1.0f),
			Color(0.30f, 0.21f, 0.13f, 1.0f),
			Color(0.22f, 0.43f, 0.16f, 1.0f),
			Color(0.56f, 0.44f, 0.18f, 1.0f),
		};
		return kFields[td.ground_density % 5];
	}
	if (td.ground_kind == 1) { // Rough earth / olive-sage heathland (blends organically with grass)
		if (climate == Godot3DClimate::Tropic) return Color(0.28f, 0.41f, 0.18f, 1.0f);
		return Color(0.30f, 0.41f, 0.20f, 1.0f);
	}

	switch (climate) {
		case Godot3DClimate::Arctic:
			return Color(0.23f, 0.42f, 0.21f, 1.0f);
		case Godot3DClimate::Tropic:
			return Color(0.21f, 0.45f, 0.17f, 1.0f);
		case Godot3DClimate::Toyland:
			return Color(0.32f, 0.62f, 0.29f, 1.0f);
		case Godot3DClimate::Temperate:
		default:
			return Color(0.24f, 0.47f, 0.19f, 1.0f);
	}
}

inline bool IsSquarePlazaTile(const Godot3DTileData &td)
{
	return td.tile_class == Godot3DTileClass::Clear &&
	       (td.arch_facing & 0x10U) != 0 &&
	       ((td.landmark_id >= 33 && td.landmark_id <= 48) || (td.landmark_id >= 67 && td.landmark_id <= 69) || td.landmark_id == 77 || (td.landmark_id >= 100 && td.landmark_id <= 105));
}

bool IsNaturalBlendTile(const Godot3DTileData &td)
{
	if (td.tile_class == Godot3DTileClass::Void || td.tile_class == Godot3DTileClass::Water || td.tile_class == Godot3DTileClass::Coast) {
		return false;
	}
	if (IsSquarePlazaTile(td) && (td.arch_facing & 0x04U) == 0) return false; // Keep crisp paved square edges
	if (td.ground_kind == 3) return false; // Keep crisp farm field boundaries
	if (td.tile_class == Godot3DTileClass::Clear || td.tile_class == Godot3DTileClass::Trees ||
	    td.tile_class == Godot3DTileClass::Road || td.tile_class == Godot3DTileClass::Rail ||
	    td.tile_class == Godot3DTileClass::RoadRailCrossing || td.tile_class == Godot3DTileClass::Tunnel) {
		return true;
	}
	if (td.tile_class == Godot3DTileClass::House) {
		Godot3DHouseKind hk = static_cast<Godot3DHouseKind>(td.variant);
		return hk == Godot3DHouseKind::Park || hk == Godot3DHouseKind::OldHouse ||
		       hk == Godot3DHouseKind::SuburbanHouse || hk == Godot3DHouseKind::Church ||
		       hk == Godot3DHouseKind::ToylandSpecial;
	}
	if (td.tile_class == Godot3DTileClass::Industry) {
		uint16_t itype = td.extra_id;
		return itype == 3 || itype == 9 || itype == 11 || itype == 19 || itype == 20 || itype == 24 ||
		       itype == 26 || itype == 28 || itype == 29 || itype == 32;
	}
	return false;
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
		ballast_col = Color(0.28f, 0.30f, 0.34f, 1.0f);
		rail_col = Color(0.58f, 0.67f, 0.76f, 1.0f);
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
			AddExtrudedRibbon(buildings, base_pts, sides, 0.006f, 0.006f, 0.395f, 0.408f,
				Color(0.76f, 0.81f, 0.86f), Color(0.66f, 0.71f, 0.76f), 5.0f, 0.8f, false, false);
			if (emit_catenary_mast) {
				size_t mid_i = base_pts.size() / 2;
				Vector3 mid_p = (base_pts.size() % 2 == 1) ? base_pts[mid_i] : base_pts[mid_i - 1].lerp(base_pts[mid_i], 0.5f);
				Vector3 mid_s = (base_pts.size() % 2 == 1) ? sides[mid_i] : sides[mid_i - 1].lerp(sides[mid_i], 0.5f).normalized();
				Vector3 pole_base = mid_p + mid_s * (0.235f * mast_side_sign);
				Color mast_steel(0.50f, 0.54f, 0.59f);
				Color insul_col(0.74f, 0.82f, 0.86f);
				// Concrete footing pad + H-beam steel mast
				buildings.add_box(pole_base + Vector3(0, 0.025f, 0), Vector3(0.085f, 0.05f, 0.085f), Color(0.60f, 0.59f, 0.56f), 5.0f, 0.1f);
				buildings.add_box(pole_base + Vector3(0, 0.245f, 0), Vector3(0.036f, 0.44f, 0.036f), mast_steel, 5.0f, 0.8f);
				buildings.add_box(pole_base + Vector3(0, 0.47f, 0), Vector3(0.048f, 0.018f, 0.048f), ShadeCol(mast_steel, 0.86f), 5.0f, 0.8f);
				// Cantilever arm + diagonal stay brace + ceramic insulator sleeves + contact wire registration dropper
				Vector3 arm_end = mid_p - mid_s * (0.12f * mast_side_sign) + Vector3(0, 0.435f, 0);
				buildings.add_beam(pole_base + Vector3(0, 0.435f, 0), arm_end, 0.022f, 0.020f, Color(0.62f, 0.66f, 0.70f), 5.0f, 0.8f);
				buildings.add_beam(pole_base + Vector3(0, 0.29f, 0), mid_p + mid_s * (0.04f * mast_side_sign) + Vector3(0, 0.435f, 0), 0.015f, 0.015f, mast_steel, 5.0f, 0.8f);
				Vector3 ins_p = pole_base - mid_s * (0.055f * mast_side_sign) + Vector3(0, 0.435f, 0);
				buildings.add_box(ins_p, Vector3(0.034f, 0.034f, 0.034f), insul_col, 6.0f, 0.2f);
				buildings.add_box(mid_p + Vector3(0, 0.417f, 0), Vector3(0.012f, 0.040f, 0.012f), mast_steel, 5.0f, 0.8f);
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
	float y_base_off = 0.0f,
	bool is_brick = false)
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

	Color asphalt = is_brick ? Color(0.62f, 0.28f, 0.19f, 1.0f) : Color(0.28f, 0.29f, 0.32f, 1.0f);
	float road_det = is_brick ? 0.75f : 0.0f;
	Color curb = is_brick ? Color(0.56f, 0.54f, 0.51f, 1.0f) : Color(0.70f, 0.68f, 0.64f, 1.0f);
	Color stripe(0.88f, 0.84f, 0.56f, 1.0f);

	AddExtrudedRibbon(terrain, pts, sides, 0.22f, 0.22f, 0.0f, 0.026f, asphalt, ShadeCol(asphalt, 0.90f), 6.0f, road_det, false, false);

	if (with_curbs) {
		std::vector<Vector3> c_left = {a0 - side * 0.252f, a1 - side * 0.252f};
		std::vector<Vector3> c_right = {a0 + side * 0.252f, a1 + side * 0.252f};
		AddExtrudedRibbon(terrain, c_left, sides, 0.032f, 0.032f, 0.0f, 0.048f, curb, ShadeCol(curb, 0.80f), 5.0f, 0.0f, false, false);
		AddExtrudedRibbon(terrain, c_right, sides, 0.032f, 0.032f, 0.0f, 0.048f, curb, ShadeCol(curb, 0.80f), 5.0f, 0.0f, false, false);
	}

	if (with_stripes && !is_brick) {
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

		// Detailed dual-aspect railway signal mast, concrete plinth, ladder bar, visors & lit/dim lenses
		if ((td.signal_mask & (1U << t)) != 0 && !pts.empty()) {
			bool is_red = (td.signal_red_mask & (1U << t)) != 0;
			size_t mid_i = pts.size() / 2;
			Vector3 mid_p = (pts.size() % 2 == 1) ? pts[mid_i] : pts[mid_i - 1].lerp(pts[mid_i], 0.5f);
			Vector3 mid_s = (sides.size() % 2 == 1) ? sides[mid_i] : sides[mid_i - 1].lerp(sides[mid_i], 0.5f).normalized();
			Vector3 fwd_s = Vector3(0, 1, 0).cross(mid_s);
			if (fwd_s.length_squared() < 1e-6f) fwd_s = Vector3(1, 0, 0);
			fwd_s.normalize();
			Vector3 sp_pos = mid_p + mid_s * 0.255f;
			Color mast_dark(0.22f, 0.24f, 0.27f);
			Color casing(0.11f, 0.12f, 0.14f);
			buildings.add_box(sp_pos + Vector3(0, 0.025f, 0), Vector3(0.09f, 0.05f, 0.09f), Color(0.58f, 0.57f, 0.54f), 5.0f, 0.1f);
			buildings.add_box(sp_pos + Vector3(0, 0.20f, 0), Vector3(0.036f, 0.34f, 0.036f), mast_dark, 5.0f, 0.8f);
			// White/black signal relay box & marker plate on lower mast
			buildings.add_box(sp_pos + Vector3(0, 0.12f, 0) + mid_s * 0.032f, Vector3(0.048f, 0.068f, 0.048f), Color(0.76f, 0.78f, 0.80f), 5.0f, 0.8f);
			buildings.add_box(sp_pos + Vector3(0, 0.24f, 0), Vector3(0.058f, 0.040f, 0.058f), Color(0.92f, 0.92f, 0.90f), 0.0f);
			// Dual-aspect signal head backing plate + hood canopy
			buildings.add_box(sp_pos + Vector3(0, 0.39f, 0), Vector3(0.095f, 0.175f, 0.080f), casing, 5.0f, 0.8f);
			buildings.add_box(sp_pos + Vector3(0, 0.482f, 0), Vector3(0.105f, 0.018f, 0.095f), Color(0.16f, 0.17f, 0.20f), 5.0f, 0.8f);
			// Top red lens & bottom green lens (active aspect brightly emissive, opposite aspect dim dark glass)
			Color red_col = is_red ? Color(1.0f, 0.14f, 0.10f) : Color(0.24f, 0.07f, 0.06f);
			Color grn_col = is_red ? Color(0.06f, 0.20f, 0.09f) : Color(0.14f, 1.0f, 0.28f);
			buildings.add_box(sp_pos + Vector3(0, 0.425f, 0), Vector3(0.102f, 0.052f, 0.088f), red_col, is_red ? 6.0f : 5.0f, is_red ? 0.95f : 0.4f);
			buildings.add_box(sp_pos + Vector3(0, 0.355f, 0), Vector3(0.102f, 0.052f, 0.088f), grn_col, is_red ? 5.0f : 6.0f, is_red ? 0.4f : 0.95f);
			(void)fwd_s;
		}
	}
}

template <typename GetNeighborFn>
void BuildRoadAndTram(MeshData &terrain, int tx, int ty, const Godot3DTileData &td, GetNeighborFn &&get_neighbor)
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

	bool is_brick_road = (td.arch_facing & 0x20U) != 0;
	Color asphalt = is_brick_road ? Color(0.62f, 0.28f, 0.19f, 1.0f) : Color(0.28f, 0.29f, 0.32f, 1.0f);
	float road_det = is_brick_road ? 0.75f : 0.0f;
	Color curb = is_brick_road ? Color(0.56f, 0.54f, 0.51f, 1.0f) : Color(0.70f, 0.68f, 0.64f, 1.0f);
	bool draw_stripes = !is_brick_road;
	Color stripe(0.88f, 0.84f, 0.56f, 1.0f);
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
				emit_rect(0.0f, 0.5f, kH1, kH2, kRoadY + 0.002f, kBaseY, 1 | 4, asphalt, 6.0f, road_det);
				emit_rect(0.5f, 1.0f, kH1, kH2, kRoadY + 0.002f, kBaseY, 1 | 4, asphalt, 6.0f, road_det);
				for (float xa : {0.0f, 0.72f}) {
					float xb = (xa < 0.5f) ? 0.28f : 1.0f;
					emit_rect(xa, xb, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
					emit_rect(xa, xb, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				}
			} else {
				emit_rect(kH1, kH2, 0.0f, 0.5f, kRoadY + 0.002f, kBaseY, 2 | 8, asphalt, 6.0f, road_det);
				emit_rect(kH1, kH2, 0.5f, 1.0f, kRoadY + 0.002f, kBaseY, 2 | 8, asphalt, 6.0f, road_det);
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

	struct DiagCornerSpec {
		uint8_t bits;
		int e0_dx, e0_dy;
		int e1_dx, e1_dy;
		uint8_t opp_bits;
		float p0u, p0v, v0u, v0v, t0u, t0v;
		float p1u, p1v, v1u, v1v, t1u, t1v;
		float du, dv;
	};
	constexpr float kSqrt2 = 1.41421356f;
	constexpr float kInvSqrt2 = 0.70710678f;
	static const DiagCornerSpec kDiagCorners[4] = {
		{3U,  0, -1,  1, 0, 12U, 0.5f, 0.0f, -1.0f,  0.0f,  0.0f, 1.0f, 1.0f, 0.5f,  0.0f,  1.0f,  1.0f, 0.0f,  kInvSqrt2, kInvSqrt2}, // NW->SW
		{12U, -1, 0,  0, 1,  3U, 0.0f, 0.5f,  0.0f,  1.0f,  1.0f, 0.0f, 0.5f, 1.0f, -1.0f,  0.0f,  0.0f, 1.0f,  kInvSqrt2, kInvSqrt2}, // NE->SE
		{9U,  0, -1, -1, 0,  6U, 0.5f, 0.0f, -1.0f,  0.0f,  0.0f, 1.0f, 0.0f, 0.5f,  0.0f, -1.0f, -1.0f, 0.0f, -kInvSqrt2, kInvSqrt2}, // NW->NE
		{6U,  1,  0,  0, 1,  9U, 1.0f, 0.5f,  0.0f, -1.0f, -1.0f, 0.0f, 0.5f, 1.0f, -1.0f,  0.0f,  0.0f, 1.0f, -kInvSqrt2, kInvSqrt2}, // SW->SE
	};
	auto find_diag_corner = [&](uint8_t bits) -> const DiagCornerSpec * {
		for (int i = 0; i < 4; i++) {
			if (kDiagCorners[i].bits == bits) return &kDiagCorners[i];
		}
		return nullptr;
	};
	auto pop_count4 = [](uint8_t b) -> int {
		b &= 0x0FU;
		return ((b & 1U) ? 1 : 0) + ((b & 2U) ? 1 : 0) + ((b & 4U) ? 1 : 0) + ((b & 8U) ? 1 : 0);
	};
	auto is_pure_diag_corner = [&](const Godot3DTileData &t, uint8_t bits) -> bool {
		return t.has_road &&
		       t.tile_class != Godot3DTileClass::RoadRailCrossing &&
		       t.tile_class != Godot3DTileClass::BridgeRamp &&
		       t.road_bits == bits &&
		       (t.tram_bits & static_cast<uint8_t>(~t.road_bits)) == 0;
	};
	auto is_diag_tjunc_tile = [&](const Godot3DTileData &t, uint8_t diag_bits) -> bool {
		return t.has_road &&
		       !t.has_tram &&
		       t.tile_class != Godot3DTileClass::RoadRailCrossing &&
		       t.tile_class != Godot3DTileClass::BridgeRamp &&
		       pop_count4(t.road_bits) == 3 &&
		       ((t.road_bits & diag_bits) == diag_bits);
	};
	auto is_road_diag_match = [&](int dx, int dy, uint8_t my_bits, uint8_t opp_bits) -> bool {
		const Godot3DTileData &nbr = get_neighbor(dx, dy);
		if (is_pure_diag_corner(nbr, opp_bits)) return true;
		if (tbits == 0 && !td.has_tram && is_diag_tjunc_tile(nbr, opp_bits)) {
			const DiagCornerSpec *opp_sp = find_diag_corner(opp_bits);
			if (opp_sp == nullptr) return false;
			int odx = 0, ody = 0;
			if (dx + opp_sp->e0_dx == 0 && dy + opp_sp->e0_dy == 0) {
				odx = opp_sp->e1_dx; ody = opp_sp->e1_dy;
			} else if (dx + opp_sp->e1_dx == 0 && dy + opp_sp->e1_dy == 0) {
				odx = opp_sp->e0_dx; ody = opp_sp->e0_dy;
			} else {
				return false;
			}
			const Godot3DTileData &other_nbr = get_neighbor(dx + odx, dy + ody);
			return is_pure_diag_corner(other_nbr, my_bits) && !other_nbr.has_tram;
		}
		return false;
	};
	auto is_tram_only_diag_match = [&](int dx, int dy, uint8_t opp_bits) -> bool {
		const Godot3DTileData &nbr = get_neighbor(dx, dy);
		return !nbr.has_road && nbr.has_tram && nbr.tram_bits == opp_bits;
	};
	auto eval_diag_fiber = [&](const DiagCornerSpec &sp, bool d0, bool d1, float s, float t) -> Vector2 {
		float sc0 = d0 ? kSqrt2 : 1.0f;
		float sc1 = d1 ? kSqrt2 : 1.0f;
		Vector2 q0(sp.p0u + s * sc0 * sp.v0u, sp.p0v + s * sc0 * sp.v0v);
		Vector2 q1(sp.p1u + s * sc1 * sp.v1u, sp.p1v + s * sc1 * sp.v1v);
		if (d0 && d1) {
			return q0.lerp(q1, t);
		}
		float chord = (q1 - q0).length();
		float k_tan = 0.62f * chord;
		Vector2 t_start = d0 ? Vector2(sp.du, sp.dv) : Vector2(sp.t0u, sp.t0v);
		Vector2 t_end = d1 ? Vector2(sp.du, sp.dv) : Vector2(sp.t1u, sp.t1v);
		Vector2 m0 = t_start * k_tan;
		Vector2 m1 = t_end * k_tan;
		float t2 = t * t;
		float t3 = t2 * t;
		float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
		float h10 = t3 - 2.0f * t2 + t;
		float h01 = -2.0f * t3 + 3.0f * t2;
		float h11 = t3 - t2;
		return q0 * h00 + m0 * h10 + q1 * h01 + m1 * h11;
	};
	auto emit_diag_strip = [&](const DiagCornerSpec &sp, bool d0, bool d1, float s_in, float s_out,
		float t_start, float t_end, int segs, float y_top, float y_bot, bool add_walls,
		const Color &col, float mat_id, float det) {
		for (int i = 0; i < segs; i++) {
			float f0 = static_cast<float>(i) / static_cast<float>(segs);
			float f1 = static_cast<float>(i + 1) / static_cast<float>(segs);
			float ta = t_start + (t_end - t_start) * f0;
			float tb = t_start + (t_end - t_start) * f1;
			Vector2 p00 = eval_diag_fiber(sp, d0, d1, s_in, ta);
			Vector2 p01 = eval_diag_fiber(sp, d0, d1, s_out, ta);
			Vector2 p11 = eval_diag_fiber(sp, d0, d1, s_out, tb);
			Vector2 p10 = eval_diag_fiber(sp, d0, d1, s_in, tb);
			emit_patch(p00.x, p00.y, p01.x, p01.y, p11.x, p11.y, p10.x, p10.y, y_top, y_bot, 0, col, mat_id, det);
			if (add_walls) {
				Vector2 seg_d = p10 - p00;
				Vector3 out_r(-seg_d.y, 0.0f, seg_d.x);
				if (out_r.length_squared() < 1e-8f) continue;
				out_r.normalize();
				Vector3 b01 = pt(p01.x, p01.y, y_bot), b11 = pt(p11.x, p11.y, y_bot);
				Vector3 t01 = pt(p01.x, p01.y, y_top), t11 = pt(p11.x, p11.y, y_top);
				terrain.add_quad_facing(b01, b11, t11, t01, out_r, ShadeCol(col, 0.90f),
					Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), mat_id, det);
				Vector3 b10 = pt(p10.x, p10.y, y_bot), b00 = pt(p00.x, p00.y, y_bot);
				Vector3 t10 = pt(p10.x, p10.y, y_top), t00 = pt(p00.x, p00.y, y_top);
				terrain.add_quad_facing(b10, b00, t00, t10, -out_r, ShadeCol(col, 0.86f),
					Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), mat_id, det);
			}
		}
	};

	const DiagCornerSpec *road_diag_sp = nullptr;
	bool road_d0 = false;
	bool road_d1 = false;
	bool road_diag_active = false;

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
				emit_rect(0.0f, 0.5f, kH1, kH2, kRoadY, kBaseY, 1 | 4, asphalt, 6.0f, road_det);
				emit_rect(0.5f, 1.0f, kH1, kH2, kRoadY, kBaseY, 1 | 4, asphalt, 6.0f, road_det);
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
				if (draw_stripes && (tbits & rbits) == 0) {
					emit_rect(0.12f, 0.38f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
					emit_rect(0.62f, 0.88f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				}
			} else {
				emit_rect(kH1, kH2, 0.0f, 0.5f, kRoadY, kBaseY, 2 | 8, asphalt, 6.0f, road_det);
				emit_rect(kH1, kH2, 0.5f, 1.0f, kRoadY, kBaseY, 2 | 8, asphalt, 6.0f, road_det);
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
				if (draw_stripes && (tbits & rbits) == 0) {
					emit_rect(0.487f, 0.513f, 0.12f, 0.38f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
					emit_rect(0.487f, 0.513f, 0.62f, 0.88f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				}
			}
		} else if (r_cnt == 2) {
			// 1b. Smooth 45-degree diagonal road (or transition) when neighbor continues diagonally, else 90-degree arc
			const DiagCornerSpec *sp = (t_only == 0) ? find_diag_corner(rbits) : nullptr;
			bool d0 = sp ? is_road_diag_match(sp->e0_dx, sp->e0_dy, sp->bits, sp->opp_bits) : false;
			bool d1 = sp ? is_road_diag_match(sp->e1_dx, sp->e1_dy, sp->bits, sp->opp_bits) : false;
			if (sp && (d0 || d1)) {
				road_diag_sp = sp;
				road_d0 = d0;
				road_d1 = d1;
				road_diag_active = true;
				int segs = (d0 && d1) ? 4 : 8;
				emit_diag_strip(*sp, d0, d1, -kHw, kHw, 0.0f, 1.0f, segs, kRoadY, kBaseY, false, asphalt, 6.0f, road_det);
				emit_diag_strip(*sp, d0, d1, -kHw - kCw, -kHw, 0.0f, 1.0f, segs, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);
				emit_diag_strip(*sp, d0, d1, kHw, kHw + kCw, 0.0f, 1.0f, segs, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);
				if (draw_stripes && (tbits & rbits) == 0) {
					emit_diag_strip(*sp, d0, d1, -0.013f, 0.013f, 0.22f, 0.78f, 4, kStripeY, kRoadY, false, stripe, 9.0f, 0.0f);
				}
			} else {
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

					emit_arc_ring(cu, cv, ang0, ang1, 0.5f - kHw, 0.5f + kHw, kRoadY, kBaseY, false, asphalt, 6.0f, road_det);
					emit_arc_ring(cu, cv, ang0, ang1, 0.5f - kHw - kCw, 0.5f - kHw, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);
					emit_arc_ring(cu, cv, ang0, ang1, 0.5f + kHw, 0.5f + kHw + kCw, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);

					if (draw_stripes && (tbits & rbits) == 0 && (i == 1 || i == 2 || i == 5 || i == 6)) {
						emit_arc_ring(cu, cv, ang0, ang1, 0.5f - 0.013f, 0.5f + 0.013f, kStripeY, kRoadY, false, stripe, 9.0f, 0.0f);
					}
				}
			}
		} else {
			// 1c. Check for mitered diagonal-through T-junction first (pure road, symmetric with corner match)
			const DiagCornerSpec *tj_sp = nullptr;
			if (r_cnt == 3 && tbits == 0 && td.tile_class != Godot3DTileClass::BridgeRamp) {
				for (int i = 0; i < 4; i++) {
					const DiagCornerSpec &cand = kDiagCorners[i];
					if ((rbits & cand.bits) != cand.bits) continue;
					const Godot3DTileData &n0 = get_neighbor(cand.e0_dx, cand.e0_dy);
					const Godot3DTileData &n1 = get_neighbor(cand.e1_dx, cand.e1_dy);
					if (is_pure_diag_corner(n0, cand.opp_bits) && !n0.has_tram &&
					    is_pure_diag_corner(n1, cand.opp_bits) && !n1.has_tram) {
						tj_sp = &cand;
						break;
					}
				}
			}

			if (tj_sp != nullptr) {
				const DiagCornerSpec &sp = *tj_sp;
				uint8_t oe = static_cast<uint8_t>(rbits & ~sp.bits);
				Vector2 p0(sp.p0u, sp.p0v);
				Vector2 v0(sp.v0u, sp.v0v);
				Vector2 p1(sp.p1u, sp.p1v);
				Vector2 v1(sp.v1u, sp.v1v);
				Vector2 d_dir(sp.du, sp.dv);
				Vector2 n_dir(-sp.dv, sp.du);

				Vector2 ep(0.5f, 0.0f), tin(0.0f, 1.0f), et(-1.0f, 0.0f);
				if (oe == 2U) { ep = Vector2(1.0f, 0.5f); tin = Vector2(-1.0f, 0.0f); et = Vector2(0.0f, -1.0f); }
				else if (oe == 4U) { ep = Vector2(0.5f, 1.0f); tin = Vector2(0.0f, -1.0f); et = Vector2(1.0f, 0.0f); }
				else if (oe == 8U) { ep = Vector2(0.0f, 0.5f); tin = Vector2(1.0f, 0.0f); et = Vector2(0.0f, 1.0f); }

				float ss = ((ep - p0).dot(n_dir) > 0.0f) ? 1.0f : -1.0f;
				float sa = ss * kHw;
				float sc = ss * (kHw + kCw);

				auto emit_wall_seg = [&](const Vector2 &pa, const Vector2 &pb, float y_top, float y_bot,
					const Vector3 &out_n, const Color &col, float mat_id, float det) {
					terrain.add_quad_facing(
						pt(pa.x, pa.y, y_bot), pt(pb.x, pb.y, y_bot),
						pt(pb.x, pb.y, y_top), pt(pa.x, pa.y, y_top),
						out_n, col, Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), mat_id, det);
				};
				auto hit_line = [&](float w, float s_tgt) -> Vector2 {
					Vector2 s0 = ep + et * w;
					float denom = tin.dot(n_dir);
					float l_val = (s_tgt - (s0 - p0).dot(n_dir)) / denom;
					return s0 + tin * l_val;
				};

				// 1. Main diagonal asphalt + centerline dash + opposite continuous curb
				emit_diag_strip(sp, true, true, -kHw, kHw, 0.0f, 1.0f, 4, kRoadY, kBaseY, false, asphalt, 6.0f, road_det);
				if (draw_stripes) emit_diag_strip(sp, true, true, -0.013f, 0.013f, 0.22f, 0.78f, 4, kStripeY, kRoadY, false, stripe, 9.0f, 0.0f);
				if (ss > 0.0f) {
					emit_diag_strip(sp, true, true, -kHw - kCw, -kHw, 0.0f, 1.0f, 4, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);
				} else {
					emit_diag_strip(sp, true, true, kHw, kHw + kCw, 0.0f, 1.0f, 4, kCurbY, kBaseY, true, curb, 5.0f, 0.0f);
				}

				// 2. Branch asphalt flush along s = sa + branch center yellow dash
				Vector2 ha_neg = hit_line(-kHw, sa);
				Vector2 ha_pos = hit_line(kHw, sa);
				Vector2 hc_neg = hit_line(-kHw - kCw, sc);
				Vector2 hc_pos = hit_line(kHw + kCw, sc);
				Vector2 ba_neg = ep - et * kHw;
				Vector2 ba_pos = ep + et * kHw;
				Vector2 bc_neg = ep - et * (kHw + kCw);
				Vector2 bc_pos = ep + et * (kHw + kCw);
				emit_patch(ba_neg.x, ba_neg.y, ba_pos.x, ba_pos.y, ha_pos.x, ha_pos.y, ha_neg.x, ha_neg.y,
					kRoadY, kBaseY, 0, asphalt, 6.0f, road_det);
				if (draw_stripes) {
					Vector2 ds0 = ep + tin * 0.06f;
					Vector2 ds1 = ep + tin * 0.24f;
					emit_patch(
						ds0.x - et.x * 0.013f, ds0.y - et.y * 0.013f,
						ds0.x + et.x * 0.013f, ds0.y + et.y * 0.013f,
						ds1.x + et.x * 0.013f, ds1.y + et.y * 0.013f,
						ds1.x - et.x * 0.013f, ds1.y - et.y * 0.013f,
						kStripeY, kRoadY, 0, stripe, 9.0f, 0.0f);
				}

				// 3. Branch mitered curb quads + outward side walls
				Vector3 et3(et.x, 0.0f, et.y);
				Vector3 n3_out(n_dir.x * ss, 0.0f, n_dir.y * ss);
				emit_patch(bc_neg.x, bc_neg.y, ba_neg.x, ba_neg.y, ha_neg.x, ha_neg.y, hc_neg.x, hc_neg.y,
					kCurbY, kBaseY, 0, curb, 5.0f, 0.0f);
				emit_wall_seg(bc_neg, hc_neg, kCurbY, kBaseY, -et3, ShadeCol(curb, 0.90f), 5.0f, 0.0f);
				emit_wall_seg(ba_neg, ha_neg, kCurbY, kBaseY,  et3, ShadeCol(curb, 0.86f), 5.0f, 0.0f);

				emit_patch(ba_pos.x, ba_pos.y, bc_pos.x, bc_pos.y, hc_pos.x, hc_pos.y, ha_pos.x, ha_pos.y,
					kCurbY, kBaseY, 0, curb, 5.0f, 0.0f);
				emit_wall_seg(bc_pos, hc_pos, kCurbY, kBaseY,  et3, ShadeCol(curb, 0.90f), 5.0f, 0.0f);
				emit_wall_seg(ba_pos, ha_pos, kCurbY, kBaseY, -et3, ShadeCol(curb, 0.86f), 5.0f, 0.0f);

				// 4. Split branch-side diagonal curb (exact flush segments from q0->lo and hi->q1)
				Vector2 q0a = p0 + v0 * (sa * kSqrt2);
				Vector2 q1a = p1 + v1 * (sa * kSqrt2);
				Vector2 q0c = p0 + v0 * (sc * kSqrt2);
				Vector2 q1c = p1 + v1 * (sc * kSqrt2);
				bool neg_first = ((ha_neg - q0a).dot(d_dir) < (ha_pos - q0a).dot(d_dir));
				Vector2 ha_lo = neg_first ? ha_neg : ha_pos;
				Vector2 hc_lo = neg_first ? hc_neg : hc_pos;
				Vector2 ha_hi = neg_first ? ha_pos : ha_neg;
				Vector2 hc_hi = neg_first ? hc_pos : hc_neg;

				emit_patch(q0a.x, q0a.y, q0c.x, q0c.y, hc_lo.x, hc_lo.y, ha_lo.x, ha_lo.y,
					kCurbY, kBaseY, 0, curb, 5.0f, 0.0f);
				emit_wall_seg(q0c, hc_lo, kCurbY, kBaseY,  n3_out, ShadeCol(curb, 0.90f), 5.0f, 0.0f);
				emit_wall_seg(q0a, ha_lo, kCurbY, kBaseY, -n3_out, ShadeCol(curb, 0.86f), 5.0f, 0.0f);

				emit_patch(ha_hi.x, ha_hi.y, hc_hi.x, hc_hi.y, q1c.x, q1c.y, q1a.x, q1a.y,
					kCurbY, kBaseY, 0, curb, 5.0f, 0.0f);
				emit_wall_seg(hc_hi, q1c, kCurbY, kBaseY,  n3_out, ShadeCol(curb, 0.90f), 5.0f, 0.0f);
				emit_wall_seg(ha_hi, q1a, kCurbY, kBaseY, -n3_out, ShadeCol(curb, 0.86f), 5.0f, 0.0f);
			} else {
			// Standard road T-junction, 4-way intersection, or dead-end: strictly disjoint rects!
			emit_rect(kH1, kH2, kH1, kH2, kRoadY, kBaseY, 0, asphalt, 6.0f, road_det);

			Color crosswalk(0.88f, 0.88f, 0.86f);
			if (r_nw) {
				emit_rect(kH1, kH2, 0.0f, kH1, kRoadY, kBaseY, 0, asphalt, 6.0f, road_det);
				emit_rect(kC1, kH1, 0.0f, kH1, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				emit_rect(kH2, kC2, 0.0f, kH1, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				if (draw_stripes && (tbits & 1U) == 0) emit_rect(0.487f, 0.513f, 0.04f, 0.19f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				if (draw_stripes && r_cnt >= 3 && (tbits & 1U) == 0) {
					for (int bar = 0; bar < 4; bar++) {
						float u0 = 0.315f + static_cast<float>(bar) * 0.105f;
						emit_rect(u0, u0 + 0.055f, 0.215f, 0.268f, kStripeY, kRoadY, 15, crosswalk, 9.0f, 0.0f);
					}
				}
			} else if ((t_only & 1U) != 0) {
				emit_rect(kH1, kTE1, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kTE2, kH2, kC1, kH1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kH1, kH2, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
			}

			if (r_sw) {
				emit_rect(kH2, 1.0f, kH1, kH2, kRoadY, kBaseY, 0, asphalt, 6.0f, road_det);
				emit_rect(kH2, 1.0f, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				emit_rect(kH2, 1.0f, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				if (draw_stripes && (tbits & 2U) == 0) emit_rect(0.81f, 0.96f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				if (draw_stripes && r_cnt >= 3 && (tbits & 2U) == 0) {
					for (int bar = 0; bar < 4; bar++) {
						float v0 = 0.315f + static_cast<float>(bar) * 0.105f;
						emit_rect(0.732f, 0.785f, v0, v0 + 0.055f, kStripeY, kRoadY, 15, crosswalk, 9.0f, 0.0f);
					}
				}
			} else if ((t_only & 2U) != 0) {
				emit_rect(kH2, kC2, kH1, kTE1, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kH2, kC2, kTE2, kH2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kH2, kC2, kH1, kH2, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
			}

			if (r_se) {
				emit_rect(kH1, kH2, kH2, 1.0f, kRoadY, kBaseY, 0, asphalt, 6.0f, road_det);
				emit_rect(kC1, kH1, kH2, 1.0f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				emit_rect(kH2, kC2, kH2, 1.0f, kCurbY, kBaseY, 2 | 8, curb, 5.0f, 0.0f);
				if (draw_stripes && (tbits & 4U) == 0) emit_rect(0.487f, 0.513f, 0.81f, 0.96f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				if (draw_stripes && r_cnt >= 3 && (tbits & 4U) == 0) {
					for (int bar = 0; bar < 4; bar++) {
						float u0 = 0.315f + static_cast<float>(bar) * 0.105f;
						emit_rect(u0, u0 + 0.055f, 0.732f, 0.785f, kStripeY, kRoadY, 15, crosswalk, 9.0f, 0.0f);
					}
				}
			} else if ((t_only & 4U) != 0) {
				emit_rect(kH1, kTE1, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
				emit_rect(kTE2, kH2, kH2, kC2, kCurbY, kBaseY, 1 | 2 | 4 | 8, curb, 5.0f, 0.0f);
			} else {
				emit_rect(kH1, kH2, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
			}

			if (r_ne) {
				emit_rect(0.0f, kH1, kH1, kH2, kRoadY, kBaseY, 0, asphalt, 6.0f, road_det);
				emit_rect(0.0f, kH1, kC1, kH1, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				emit_rect(0.0f, kH1, kH2, kC2, kCurbY, kBaseY, 1 | 4, curb, 5.0f, 0.0f);
				if (draw_stripes && (tbits & 8U) == 0) emit_rect(0.04f, 0.19f, 0.487f, 0.513f, kStripeY, kRoadY, 15, stripe, 9.0f, 0.0f);
				if (draw_stripes && r_cnt >= 3 && (tbits & 8U) == 0) {
					for (int bar = 0; bar < 4; bar++) {
						float v0 = 0.315f + static_cast<float>(bar) * 0.105f;
						emit_rect(0.215f, 0.268f, v0, v0 + 0.055f, kStripeY, kRoadY, 15, crosswalk, 9.0f, 0.0f);
					}
				}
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
	}

	// Pass 2 & Pass 3: Grass-inlaid tram turf bed (ONLY where there is NO road) + Twin steel tram rails
	if (tbits != 0) {
		bool t_nw = (tbits & 1U) != 0;
		bool t_sw = (tbits & 2U) != 0;
		bool t_se = (tbits & 4U) != 0;
		bool t_ne = (tbits & 8U) != 0;
		int t_cnt = (t_nw ? 1 : 0) + (t_sw ? 1 : 0) + (t_se ? 1 : 0) + (t_ne ? 1 : 0);
		bool is_curved_tram = (t_cnt == 2 && !((t_ne && t_sw) || (t_nw && t_se)));
		const DiagCornerSpec *tram_diag_sp = nullptr;
		bool tram_d0 = false;
		bool tram_d1 = false;
		bool tram_diag_active = false;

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
				const DiagCornerSpec *sp = find_diag_corner(tbits);
				bool td0 = sp ? is_tram_only_diag_match(sp->e0_dx, sp->e0_dy, sp->opp_bits) : false;
				bool td1 = sp ? is_tram_only_diag_match(sp->e1_dx, sp->e1_dy, sp->opp_bits) : false;
				if (sp && (td0 || td1)) {
					tram_diag_sp = sp;
					tram_d0 = td0;
					tram_d1 = td1;
					tram_diag_active = true;
					int segs = (td0 && td1) ? 4 : 8;
					emit_diag_strip(*sp, td0, td1, -kTramTurfHw, kTramTurfHw, 0.0f, 1.0f, segs, kTurfTopY, kTurfBotY, false, green_bed, 2.0f, 0.0f);
					emit_diag_strip(*sp, td0, td1, -kTramTurfHw - kTramEdgeW, -kTramTurfHw, 0.0f, 1.0f, segs, kEdgeTopY, kTurfBotY, true, tram_edge, 5.0f, 0.0f);
					emit_diag_strip(*sp, td0, td1, kTramTurfHw, kTramTurfHw + kTramEdgeW, 0.0f, 1.0f, segs, kEdgeTopY, kTurfBotY, true, tram_edge, 5.0f, 0.0f);
				} else {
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
			const DiagCornerSpec *rail_sp = nullptr;
			bool rail_d0 = false;
			bool rail_d1 = false;
			if (rbits == tbits && t_only == 0 && road_diag_active) {
				rail_sp = road_diag_sp;
				rail_d0 = road_d0;
				rail_d1 = road_d1;
			} else if (rbits == 0 && tram_diag_active) {
				rail_sp = tram_diag_sp;
				rail_d0 = tram_d0;
				rail_d1 = tram_d1;
			}
			if (rail_sp != nullptr) {
				int segs = (rail_d0 && rail_d1) ? 4 : 8;
				std::vector<Vector3> pc, tl, tr, ts;
				pc.reserve(static_cast<size_t>(segs + 1));
				tl.reserve(static_cast<size_t>(segs + 1));
				tr.reserve(static_cast<size_t>(segs + 1));
				ts.reserve(static_cast<size_t>(segs + 1));
				for (int i = 0; i <= segs; i++) {
					float t = static_cast<float>(i) / static_cast<float>(segs);
					Vector2 uc = eval_diag_fiber(*rail_sp, rail_d0, rail_d1, 0.0f, t);
					Vector2 ul = eval_diag_fiber(*rail_sp, rail_d0, rail_d1, -0.068f, t);
					Vector2 ur = eval_diag_fiber(*rail_sp, rail_d0, rail_d1, 0.068f, t);
					pc.push_back(pt(uc.x, uc.y, 0.0f));
					tl.push_back(pt(ul.x, ul.y, 0.0f));
					tr.push_back(pt(ur.x, ur.y, 0.0f));
				}
				for (int i = 0; i <= segs; i++) {
					Vector3 tang = pc[std::min(i + 1, segs)] - pc[std::max(i - 1, 0)];
					tang.y = 0.0f;
					if (tang.length_squared() < 1e-8f) tang = Vector3(rail_sp->du, 0.0f, rail_sp->dv);
					Vector3 s = tang.cross(Vector3(0, 1, 0)).normalized();
					ts.push_back(s);
				}
				AddExtrudedRibbon(terrain, tl, ts, 0.014f, 0.011f, 0.024f, 0.036f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f);
				AddExtrudedRibbon(terrain, tr, ts, 0.014f, 0.011f, 0.024f, 0.036f, rail_col, ShadeCol(rail_col, 0.85f), 9.0f, 0.8f);
			} else {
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
			}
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

	{ // Diesel/Electric Locomotive (rich bogies, plow skirt, buffers, sloped cab brow, mullions, roof fans, folded pantograph, 3-lamp headlight)
		MeshData m;
		Color iron(0.14f, 0.14f, 0.16f, 0.0f);
		Color dark_iron(0.10f, 0.11f, 0.13f, 0.0f);
		Color steel(0.70f, 0.72f, 0.77f, 0.0f);
		Color buffer_red(0.78f, 0.17f, 0.13f, 0.0f);
		Color hazard_y(0.95f, 0.80f, 0.22f, 0.0f);
		Color copper(0.72f, 0.48f, 0.28f, 0.0f);

		// Heavy underframe chassis + central fuel tank + twin air brake reservoirs
		m.add_box(Vector3(0, 0.068f, 0), Vector3(0.235f, 0.044f, 0.635f), iron, 3.0f);
		m.add_box(Vector3(0, 0.046f, 0.0f), Vector3(0.205f, 0.040f, 0.17f), dark_iron, 3.0f);
		m.add_cylinder_h(Vector3(-0.108f, 0.054f, -0.055f), Vector3(-0.108f, 0.054f, 0.055f), 0.017f, 8, steel, 1.0f);
		m.add_cylinder_h(Vector3( 0.108f, 0.054f, -0.055f), Vector3( 0.108f, 0.054f, 0.055f), 0.017f, 8, steel, 1.0f);

		// Front & rear buffer beams + 4 round steel buffers + screw couplers + angled front cowcatcher/plow
		m.add_box(Vector3(0, 0.068f, -0.324f), Vector3(0.252f, 0.052f, 0.024f), buffer_red, 0.0f);
		m.add_box(Vector3(0, 0.068f,  0.324f), Vector3(0.252f, 0.052f, 0.024f), buffer_red, 0.0f);
		for (int end_s : {-1, 1}) {
			float ez = static_cast<float>(end_s) * 0.340f;
			for (int bx : {-1, 1}) {
				float x_b = static_cast<float>(bx) * 0.082f;
				m.add_cylinder_h(Vector3(x_b, 0.068f, static_cast<float>(end_s) * 0.330f), Vector3(x_b, 0.068f, ez), 0.013f, 8, iron, 3.0f);
				m.add_cylinder_h(Vector3(x_b, 0.068f, ez), Vector3(x_b, 0.068f, ez + static_cast<float>(end_s) * 0.008f), 0.020f, 8, steel, 1.0f);
			}
			m.add_box(Vector3(0, 0.060f, static_cast<float>(end_s) * 0.342f), Vector3(0.024f, 0.020f, 0.026f), steel, 1.0f);
		}
		// Front snowplow / cowcatcher skirt with hazard chevron stripe
		m.add_beam(Vector3(-0.118f, 0.032f, -0.328f), Vector3(0.0f, 0.032f, -0.354f), 0.022f, 0.032f, dark_iron, 3.0f);
		m.add_beam(Vector3( 0.118f, 0.032f, -0.328f), Vector3(0.0f, 0.032f, -0.354f), 0.022f, 0.032f, dark_iron, 3.0f);
		m.add_box(Vector3(0, 0.044f, -0.338f), Vector3(0.220f, 0.012f, 0.014f), hazard_y, 0.0f);

		// Bogie side frames + coil spring housings + 4 pairs of steel wheels
		for (float bz : {-0.17f, 0.17f}) {
			m.add_box(Vector3(-0.120f, 0.048f, bz), Vector3(0.016f, 0.030f, 0.170f), dark_iron, 3.0f);
			m.add_box(Vector3( 0.120f, 0.048f, bz), Vector3(0.016f, 0.030f, 0.170f), dark_iron, 3.0f);
			m.add_box(Vector3(-0.128f, 0.048f, bz), Vector3(0.010f, 0.028f, 0.038f), steel, 1.0f);
			m.add_box(Vector3( 0.128f, 0.048f, bz), Vector3(0.010f, 0.028f, 0.038f), steel, 1.0f);
		}
		m.add_wheel_axle(Vector3(0, 0.042f, -0.22f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.042f, -0.12f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.042f,  0.12f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.042f,  0.22f), 0.23f, 0.042f, 0.028f, iron, steel, 1.0f, 1.0f);

		// Main painted carbody + lower brushed-steel sill pin-stripe + bold visibility stripe + crisp cream cheatline
		m.add_box(Vector3(0, 0.162f, 0.005f), Vector3(0.242f, 0.145f, 0.610f), LiveryColor(1.0f), 0.0f);
		m.add_box(Vector3(0, 0.100f, 0.005f), Vector3(0.247f, 0.012f, 0.616f), steel, 1.0f);
		m.add_box(Vector3(0, 0.188f, 0.005f), Vector3(0.250f, 0.036f, 0.620f), hazard_y, 0.0f);
		m.add_box(Vector3(0, 0.214f, 0.005f), Vector3(0.247f, 0.014f, 0.616f), MatColor(0.95f, 0.94f, 0.90f), 0.0f);
		// Brass builder plates on both flanks
		m.add_box(Vector3(-0.125f, 0.156f, -0.02f), Vector3(0.006f, 0.026f, 0.056f), MatColor(0.86f, 0.68f, 0.26f), 1.0f);
		m.add_box(Vector3( 0.125f, 0.156f, -0.02f), Vector3(0.006f, 0.026f, 0.056f), MatColor(0.86f, 0.68f, 0.26f), 1.0f);
		// Upper body & slightly tapered brow ends
		m.add_box(Vector3(0, 0.272f, 0.010f), Vector3(0.228f, 0.088f, 0.548f), LiveryColor(0.96f), 0.0f);
		// Yellow nose safety panels on front and rear ends with dark chevron bar
		m.add_box(Vector3(0, 0.162f, -0.304f), Vector3(0.220f, 0.120f, 0.014f), hazard_y, 0.0f);
		m.add_box(Vector3(0, 0.162f,  0.314f), Vector3(0.220f, 0.120f, 0.014f), hazard_y, 0.0f);
		m.add_box(Vector3(0, 0.118f, -0.312f), Vector3(0.180f, 0.012f, 0.006f), buffer_red, 0.0f);

		// Front & rear recessed wraparound cab glazing (lighter sky-reflective glass + warm backlit cab console!) + center mullion + sun visors
		Color cab_glass(0.20f, 0.34f, 0.48f, 0.0f);
		m.add_box(Vector3(0, 0.268f, -0.232f), Vector3(0.218f, 0.068f, 0.088f), cab_glass, 2.0f);
		m.add_box(Vector3(0, 0.244f, -0.275f), Vector3(0.175f, 0.016f, 0.008f), MatColor(1.0f, 0.80f, 0.44f), 5.0f); // warm cab desk glow
		m.add_box(Vector3(0, 0.268f, -0.277f), Vector3(0.014f, 0.072f, 0.010f), steel, 1.0f); // bright center windshield divider
		m.add_box(Vector3(0, 0.308f, -0.276f), Vector3(0.224f, 0.014f, 0.030f), MatColor(0.88f, 0.88f, 0.86f), 1.0f); // crisp brow visor
		m.add_box(Vector3(0, 0.266f,  0.252f), Vector3(0.216f, 0.062f, 0.074f), cab_glass, 2.0f);
		m.add_box(Vector3(0, 0.266f,  0.290f), Vector3(0.014f, 0.066f, 0.010f), steel, 1.0f);
		// Brushed steel corrugated engine room radiator louvres (readable even on dark liveries!)
		m.add_box(Vector3(-0.123f, 0.252f, 0.01f), Vector3(0.010f, 0.064f, 0.28f), MatColor(0.48f, 0.51f, 0.56f), 4.0f);
		m.add_box( Vector3(0.123f, 0.252f, 0.01f), Vector3(0.010f, 0.064f, 0.28f), MatColor(0.48f, 0.51f, 0.56f), 4.0f);
		for (int sx : {-1, 1}) {
			float xf = static_cast<float>(sx);
			// Boarding handrails beside cab doors + long walkway handrail
			m.add_box(Vector3(xf * 0.127f, 0.118f, 0.01f), Vector3(0.010f, 0.012f, 0.56f), steel, 1.0f);
			m.add_box(Vector3(xf * 0.128f, 0.185f, -0.175f), Vector3(0.010f, 0.095f, 0.010f), steel, 1.0f);
			m.add_box(Vector3(xf * 0.128f, 0.185f,  0.195f), Vector3(0.010f, 0.095f, 0.010f), steel, 1.0f);
			// Footsteps below cab doors
			m.add_box(Vector3(xf * 0.124f, 0.056f, -0.245f), Vector3(0.020f, 0.028f, 0.036f), dark_iron, 3.0f);
			m.add_box(Vector3(xf * 0.124f, 0.056f,  0.245f), Vector3(0.020f, 0.028f, 0.036f), dark_iron, 3.0f);
			// Cab side mirrors
			m.add_box(Vector3(xf * 0.129f, 0.268f, -0.245f), Vector3(0.024f, 0.030f, 0.012f), dark_iron, 3.0f);
		}

		// Roof radiator housing, twin fan cowls, exhaust stack (aligned with live puffs at z=-0.13, y=0.405), air horns & sleek folded pantograph frame
		m.add_box(Vector3(0, 0.328f, 0.005f), Vector3(0.192f, 0.030f, 0.49f), MatColor(0.52f, 0.54f, 0.58f), 1.0f);
		m.add_prism_cone(Vector3(0, 0.343f, -0.13f), 0.044f, 0.033f, 0.062f, 10, MatColor(0.24f, 0.25f, 0.28f), 1.0f);
		m.add_prism_cone(Vector3(0, 0.402f, -0.13f), 0.035f, 0.035f, 0.010f, 10, dark_iron, 3.0f);
		m.add_prism_cone(Vector3(0, 0.343f,  0.03f), 0.052f, 0.052f, 0.022f, 10, steel, 1.0f);
		m.add_prism_cone(Vector3(0, 0.343f,  0.15f), 0.052f, 0.052f, 0.022f, 10, steel, 1.0f);
		// Low-profile folded roof pantograph frame + copper insulators at rear roof
		m.add_box(Vector3(0, 0.358f, 0.22f), Vector3(0.135f, 0.012f, 0.080f), steel, 1.0f);
		m.add_box(Vector3(-0.045f, 0.349f, 0.22f), Vector3(0.018f, 0.016f, 0.018f), copper, 1.0f);
		m.add_box(Vector3( 0.045f, 0.349f, 0.22f), Vector3(0.018f, 0.016f, 0.018f), copper, 1.0f);
		// Twin air horns & radio antenna on front cab roof
		m.add_cylinder_h(Vector3(-0.032f, 0.342f, -0.22f), Vector3(-0.032f, 0.342f, -0.265f), 0.010f, 6, steel, 1.0f);
		m.add_cylinder_h(Vector3( 0.032f, 0.342f, -0.22f), Vector3( 0.032f, 0.342f, -0.265f), 0.010f, 6, steel, 1.0f);
		m.add_box(Vector3(0, 0.365f, -0.205f), Vector3(0.006f, 0.046f, 0.006f), dark_iron, 3.0f);

		// Crisp 3-lamp triangular front headlight cluster with chrome bezels + twin rear red tail markers
		for (int hx : {-1, 1}) {
			m.add_box(Vector3(static_cast<float>(hx) * 0.072f, 0.145f, -0.312f), Vector3(0.048f, 0.048f, 0.018f), steel, 1.0f);
			m.add_box(Vector3(static_cast<float>(hx) * 0.072f, 0.145f, -0.320f), Vector3(0.034f, 0.034f, 0.014f), MatColor(1.0f, 0.96f, 0.72f), 5.0f);
			m.add_box(Vector3(static_cast<float>(hx) * 0.072f, 0.145f,  0.320f), Vector3(0.040f, 0.040f, 0.016f), steel, 1.0f);
			m.add_box(Vector3(static_cast<float>(hx) * 0.072f, 0.145f,  0.326f), Vector3(0.028f, 0.028f, 0.012f), MatColor(1.0f, 0.18f, 0.12f), 5.0f);
		}
		m.add_box(Vector3(0, 0.304f, -0.276f), Vector3(0.046f, 0.032f, 0.016f), steel, 1.0f);
		m.add_box(Vector3(0, 0.304f, -0.281f), Vector3(0.034f, 0.024f, 0.014f), MatColor(1.0f, 0.96f, 0.74f), 5.0f);
		loco = m.build_mesh();
	}
	{ // City Bus (bumper, mudguards, mirrors, amber route headsign, door seams, AC pod, hatches, bezels)
		MeshData m;
		Color tire(0.10f, 0.10f, 0.11f, 0.0f);
		Color chrome(0.76f, 0.78f, 0.82f, 0.0f);
		Color dark_trim(0.16f, 0.17f, 0.20f, 0.0f);
		Color cream(0.93f, 0.91f, 0.85f, 0.0f);
		Color glass(0.10f, 0.20f, 0.32f, 0.0f);

		m.add_box(Vector3(0, 0.044f, 0), Vector3(0.172f, 0.038f, 0.422f), dark_trim, 3.0f);
		// Front & rear bumpers
		m.add_box(Vector3(0, 0.056f, -0.219f), Vector3(0.194f, 0.024f, 0.018f), dark_trim, 3.0f);
		m.add_box(Vector3(0, 0.056f,  0.219f), Vector3(0.194f, 0.024f, 0.018f), dark_trim, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.036f, -0.135f), 0.192f, 0.036f, 0.024f, tire, chrome, 3.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.036f,  0.135f), 0.192f, 0.036f, 0.024f, tire, chrome, 3.0f, 1.0f);

		// Painted lower skirt + subtle chrome beltline + cream upper greenhouse
		m.add_box(Vector3(0, 0.114f, 0), Vector3(0.186f, 0.104f, 0.432f), LiveryColor(0.96f), 0.0f);
		m.add_box(Vector3(0, 0.160f, 0), Vector3(0.190f, 0.010f, 0.435f), chrome, 1.0f);
		m.add_box(Vector3(0, 0.198f, 0), Vector3(0.184f, 0.068f, 0.426f), cream, 0.0f);
		// Side passenger windows + folding right-side entry door frame
		for (int w = 0; w < 4; w++) {
			float wz = -0.135f + static_cast<float>(w) * 0.092f;
			m.add_box(Vector3(0, 0.198f, wz), Vector3(0.190f, 0.048f, 0.072f), glass, 2.0f);
		}
		m.add_box(Vector3(0.096f, 0.138f, -0.162f), Vector3(0.008f, 0.148f, 0.046f), dark_trim, 3.0f);
		m.add_box(Vector3(0.099f, 0.165f, -0.162f), Vector3(0.005f, 0.090f, 0.034f), glass, 2.0f);
		// Wraparound front & rear windshields + center pillar + side mirrors
		m.add_box(Vector3(0, 0.198f, -0.200f), Vector3(0.168f, 0.052f, 0.032f), glass, 2.0f);
		m.add_box(Vector3(0, 0.198f, -0.217f), Vector3(0.010f, 0.054f, 0.008f), dark_trim, 3.0f);
		m.add_box(Vector3(0, 0.200f,  0.214f), Vector3(0.156f, 0.042f, 0.010f), glass, 2.0f);
		// Side wing mirrors
		for (int sx : {-1, 1}) {
			m.add_box(Vector3(static_cast<float>(sx) * 0.106f, 0.192f, -0.204f), Vector3(0.022f, 0.026f, 0.010f), dark_trim, 3.0f);
		}
		// Illuminated amber front destination headsign box
		m.add_box(Vector3(0, 0.233f, -0.208f), Vector3(0.118f, 0.020f, 0.014f), dark_trim, 3.0f);
		m.add_box(Vector3(0, 0.233f, -0.216f), Vector3(0.102f, 0.013f, 0.008f), MatColor(1.0f, 0.78f, 0.24f), 5.0f);
		// Crowned roof + AC unit + rear escape hatch + engine louvre
		m.add_box(Vector3(0, 0.238f, 0), Vector3(0.174f, 0.022f, 0.408f), MatColor(0.92f, 0.92f, 0.94f), 0.0f);
		m.add_box(Vector3(0, 0.258f, -0.025f), Vector3(0.116f, 0.022f, 0.145f), MatColor(0.76f, 0.78f, 0.82f), 1.0f);
		m.add_box(Vector3(0, 0.269f, -0.025f), Vector3(0.092f, 0.006f, 0.112f), dark_trim, 4.0f);
		m.add_box(Vector3(0, 0.252f,  0.115f), Vector3(0.068f, 0.010f, 0.062f), chrome, 1.0f);
		m.add_box(Vector3(0, 0.125f,  0.217f), Vector3(0.120f, 0.056f, 0.008f), dark_trim, 4.0f);
		// Headlights, grille & rear brake lamps + amber turn blinkers
		m.add_box(Vector3(0, 0.088f, -0.218f), Vector3(0.082f, 0.024f, 0.008f), dark_trim, 4.0f);
		for (int hx : {-1, 1}) {
			float xf = static_cast<float>(hx);
			m.add_box(Vector3(xf * 0.064f, 0.088f, -0.219f), Vector3(0.030f, 0.024f, 0.012f), MatColor(1.0f, 0.94f, 0.66f), 5.0f);
			m.add_box(Vector3(xf * 0.064f, 0.092f,  0.219f), Vector3(0.028f, 0.022f, 0.012f), MatColor(1.0f, 0.16f, 0.12f), 5.0f);
			m.add_box(Vector3(xf * 0.083f, 0.088f, -0.216f), Vector3(0.012f, 0.016f, 0.012f), MatColor(1.0f, 0.62f, 0.10f), 5.0f);
		}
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
	{ // Cargo Ship / Container Vessel (boot-topping band, railings, forecastle windlass, twin cranes, bridge wings, radar, radomes, lifeboats, portholes)
		MeshData m;
		Color anti_foul(0.64f, 0.18f, 0.14f, 0.0f);
		Color boot_stripe(0.92f, 0.92f, 0.90f, 0.0f);
		Color naval(0.18f, 0.23f, 0.30f, 0.0f);
		Color deck(0.46f, 0.42f, 0.34f, 0.0f);
		Color white_br(0.94f, 0.94f, 0.92f, 0.0f);
		Color glass(0.10f, 0.20f, 0.32f, 0.0f);
		Color steel(0.76f, 0.78f, 0.82f, 0.0f);
		Color crane_y(0.90f, 0.70f, 0.18f, 0.0f);

		// Main hull + crisp waterline boot-topping band + bulwark coaming + pointed bow wedge
		m.add_box(Vector3(0, 0.032f, 0.02f), Vector3(0.30f, 0.064f, 0.71f), anti_foul, 0.0f);
		m.add_box(Vector3(0, 0.068f, 0.02f), Vector3(0.312f, 0.012f, 0.72f), boot_stripe, 0.0f);
		m.add_box(Vector3(0, 0.108f, 0.02f), Vector3(0.322f, 0.072f, 0.72f), naval, 0.0f);
		m.add_box(Vector3(0, 0.146f, 0.02f), Vector3(0.304f, 0.014f, 0.70f), deck, 4.0f);
		// Side deck railings / white gunwale coaming
		m.add_box(Vector3(-0.156f, 0.158f, 0.02f), Vector3(0.012f, 0.022f, 0.70f), white_br, 0.0f);
		m.add_box(Vector3( 0.156f, 0.158f, 0.02f), Vector3(0.012f, 0.022f, 0.70f), white_br, 0.0f);
		// Pointed flared bow + raised forecastle deck + anchor windlass
		m.add_pitched_roof(Vector3(0, 0.00f, -0.415f), 0.155f, 0.28f, 0.165f, false, anti_foul, 0.0f, 0.0f, &naval, 0.0f, 0.0f);
		m.add_pitched_roof(Vector3(0, 0.072f, -0.415f), 0.165f, 0.28f, 0.092f, false, naval, 0.0f);
		m.add_box(Vector3(0, 0.168f, -0.315f), Vector3(0.24f, 0.022f, 0.08f), white_br, 0.0f);
		m.add_cylinder_h(Vector3(-0.07f, 0.188f, -0.32f), Vector3(0.07f, 0.188f, -0.32f), 0.014f, 8, MatColor(0.22f, 0.24f, 0.26f), 3.0f);
		// Stern mooring bollards
		m.add_box(Vector3(-0.12f, 0.164f, 0.355f), Vector3(0.022f, 0.024f, 0.022f), crane_y, 1.0f);
		m.add_box(Vector3( 0.12f, 0.164f, 0.355f), Vector3(0.022f, 0.024f, 0.022f), crane_y, 1.0f);

		// Multi-tier stacked corrugated shipping containers with varied authentic hues
		m.add_box(Vector3(-0.076f, 0.186f, -0.15f), Vector3(0.106f, 0.066f, 0.205f), MatColor(0.80f, 0.25f, 0.17f), 4.0f);
		m.add_box(Vector3( 0.076f, 0.186f, -0.15f), Vector3(0.106f, 0.066f, 0.205f), MatColor(0.18f, 0.48f, 0.66f), 4.0f);
		m.add_box(Vector3(-0.076f, 0.186f,  0.09f), Vector3(0.106f, 0.066f, 0.205f), MatColor(0.22f, 0.56f, 0.34f), 4.0f);
		m.add_box(Vector3( 0.076f, 0.186f,  0.09f), Vector3(0.106f, 0.066f, 0.205f), MatColor(0.84f, 0.64f, 0.20f), 4.0f);
		m.add_box(Vector3(-0.072f, 0.252f, -0.14f), Vector3(0.100f, 0.064f, 0.195f), MatColor(0.90f, 0.90f, 0.88f), 4.0f);
		m.add_box(Vector3( 0.072f, 0.252f,  0.08f), Vector3(0.100f, 0.064f, 0.195f), LiveryColor(0.95f), 4.0f);
		m.add_box(Vector3( 0.000f, 0.252f, -0.03f), Vector3(0.096f, 0.064f, 0.180f), MatColor(0.24f, 0.36f, 0.54f), 4.0f);

		// Twin pedestal cargo cranes (forward bow crane + midships crane)
		m.add_box(Vector3(0, 0.21f, -0.275f), Vector3(0.032f, 0.115f, 0.032f), crane_y, 1.0f);
		m.add_beam(Vector3(0, 0.25f, -0.275f), Vector3(0, 0.33f, -0.11f), 0.018f, 0.018f, crane_y, 1.0f);
		m.add_box(Vector3(0, 0.20f, -0.03f), Vector3(0.028f, 0.115f, 0.028f), crane_y, 1.0f);
		m.add_beam(Vector3(0, 0.24f, -0.03f), Vector3(0, 0.32f, 0.12f), 0.016f, 0.016f, crane_y, 1.0f);

		// Multi-tier superstructure accommodation + porthole strips + cantilevered bridge wings + wheelhouse glass
		m.add_box(Vector3(0, 0.212f, 0.268f), Vector3(0.246f, 0.128f, 0.152f), white_br, 0.0f);
		m.add_box(Vector3(0, 0.198f, 0.268f), Vector3(0.252f, 0.022f, 0.125f), glass, 2.0f); // lower deck cabin windows
		m.add_box(Vector3(0, 0.244f, 0.268f), Vector3(0.252f, 0.022f, 0.125f), glass, 2.0f); // upper deck cabin windows
		m.add_box(Vector3(0, 0.302f, 0.258f), Vector3(0.320f, 0.052f, 0.088f), white_br, 0.0f); // wide bridge wings
		m.add_box(Vector3(0, 0.304f, 0.218f), Vector3(0.300f, 0.034f, 0.030f), glass, 2.0f);
		m.add_box(Vector3(0, 0.332f, 0.258f), Vector3(0.270f, 0.012f, 0.095f), MatColor(0.84f, 0.86f, 0.89f), 1.0f);
		// Twin orange enclosed free-fall lifeboats + davits
		for (int sx : {-1, 1}) {
			float xf = static_cast<float>(sx);
			m.add_box(Vector3(xf * 0.138f, 0.192f, 0.268f), Vector3(0.032f, 0.032f, 0.086f), MatColor(0.96f, 0.42f, 0.10f), 0.0f);
			m.add_box(Vector3(xf * 0.132f, 0.214f, 0.240f), Vector3(0.026f, 0.014f, 0.012f), steel, 1.0f);
			m.add_box(Vector3(xf * 0.132f, 0.214f, 0.296f), Vector3(0.026f, 0.014f, 0.012f), steel, 1.0f);
		}
		// Sloped livery funnel with black soot rim + twin satcom radomes + lattice radar mast + nav lights
		m.add_prism_cone(Vector3(0, 0.28f, 0.32f), 0.052f, 0.038f, 0.115f, 10, LiveryColor(0.95f), 0.0f);
		m.add_prism_cone(Vector3(0, 0.395f, 0.32f), 0.039f, 0.034f, 0.022f, 10, MatColor(0.14f, 0.14f, 0.16f), 3.0f);
		m.add_sphere_tank(Vector3(-0.07f, 0.348f, 0.265f), 0.018f, 0.018f, 0.018f, 8, white_br, 0.0f);
		m.add_sphere_tank(Vector3( 0.07f, 0.348f, 0.265f), 0.018f, 0.018f, 0.018f, 8, white_br, 0.0f);
		m.add_box(Vector3(0, 0.382f, 0.258f), Vector3(0.018f, 0.105f, 0.018f), steel, 1.0f);
		m.add_box(Vector3(0, 0.415f, 0.258f), Vector3(0.092f, 0.012f, 0.014f), steel, 1.0f);
		m.add_box(Vector3(0, 0.438f, 0.258f), Vector3(0.014f, 0.014f, 0.014f), MatColor(1.0f, 0.96f, 0.78f), 5.0f); // white masthead lamp
		m.add_box(Vector3(-0.162f, 0.304f, 0.218f), Vector3(0.022f, 0.020f, 0.020f), MatColor(1.0f, 0.16f, 0.12f), 5.0f); // port red
		m.add_box(Vector3( 0.162f, 0.304f, 0.218f), Vector3(0.022f, 0.020f, 0.020f), MatColor(0.14f, 0.98f, 0.30f), 5.0f); // starboard green
		ship = m.build_mesh();
	}
	{ // Helicopter Main Rotor (hub mast + swashplate collar + 4 tapered blades + warning tips)
		MeshData m;
		Color blade_dark(0.14f, 0.15f, 0.18f, 0.0f);
		Color tip_y(0.96f, 0.84f, 0.14f, 0.0f);
		Color hub_steel(0.64f, 0.66f, 0.70f, 0.0f);
		m.add_prism_cone(Vector3(0, -0.024f, 0), 0.044f, 0.036f, 0.042f, 10, hub_steel, 1.0f);
		m.add_prism_cone(Vector3(0, 0.018f, 0), 0.056f, 0.030f, 0.022f, 10, MatColor(0.28f, 0.30f, 0.34f), 1.0f);
		for (int i = 0; i < 4; i++) {
			float a = static_cast<float>(i) * (0.5f * kPi);
			Vector3 dir(std::cos(a), 0.0f, std::sin(a));
			m.add_beam(dir * 0.045f + Vector3(0, 0.022f, 0), dir * 0.33f + Vector3(0, 0.018f, 0), 0.044f, 0.012f, blade_dark, 3.0f);
			m.add_beam(dir * 0.33f + Vector3(0, 0.018f, 0), dir * 0.40f + Vector3(0, 0.016f, 0), 0.038f, 0.013f, tip_y, 0.0f);
		}
		rotor = m.build_mesh();
	}
	{ // Exhaust / Steam Puff (soft multi-lobed cluster)
		MeshData m;
		m.add_foliage_cluster(Vector3(0, 0, 0), 0.095f, 0.075f, 0.095f, 7, MatColor(0.84f, 0.86f, 0.89f), 3.0f);
		m.add_foliage_cluster(Vector3(0.045f, 0.035f, -0.025f), 0.068f, 0.058f, 0.068f, 6, MatColor(0.90f, 0.91f, 0.93f), 3.0f);
		effect = m.build_mesh();
	}
}

#include "openttd_houses_3d.inl"
#include "openttd_amsterdam_3d.inl"

void AddDetailedTrees(MeshData &buildings, const Godot3DTileData &td, Godot3DClimate climate, int tx, int ty, float x0, float z0, uint8_t river_nbr_mask = 0)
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

	float u_min = (river_nbr_mask & (1u << 3)) ? 0.34f : 0.1f; // East neighbor (-x)
	float u_max = (river_nbr_mask & (1u << 1)) ? 0.66f : 0.9f; // West neighbor (+x)
	float v_min = (river_nbr_mask & (1u << 0)) ? 0.34f : 0.1f; // North neighbor (-z)
	float v_max = (river_nbr_mask & (1u << 2)) ? 0.66f : 0.9f; // South neighbor (+z)

	for (int ti = 0; ti < count; ti++) {
		uint32_t trnd = HashTileCoord(tx, ty, static_cast<uint32_t>(ti + 1));
		float ox = kTreeOff[ti][0] + ((trnd & 15) / 15.0f - 0.5f) * 0.14f;
		float oz = kTreeOff[ti][1] + (((trnd >> 4) & 15) / 15.0f - 0.5f) * 0.14f;
		float scale = 0.82f + (((trnd >> 8) & 15) / 15.0f) * 0.52f;
		float u = std::clamp(0.5f + ox, u_min, u_max);
		float v = std::clamp(0.5f + oz, v_min, v_max);
		Vector3 base(x0 + u, BilinearHeight(td, u, v, false), z0 + v);

		float tint = 0.85f + (((trnd >> 12) & 15) / 15.0f) * 0.30f;
		float rot0 = static_cast<float>((trnd >> 16) & 63) * 0.1f;

		if (climate == Godot3DClimate::Tropic && !conifer) {
			// Tropical palm: curved 4-segment ringed trunk + root flare + 9 two-tier arching fronds + coconuts
			Color trunk(0.46f, 0.32f, 0.19f);
			float lean_a = rot0;
			Vector3 lean_dir(std::cos(lean_a) * 0.052f * scale, 0.0f, std::sin(lean_a) * 0.052f * scale);
			Vector3 t1 = base + lean_dir * 0.30f + Vector3(0, 0.13f * scale, 0);
			Vector3 t2 = base + lean_dir * 0.85f + Vector3(0, 0.27f * scale, 0);
			Vector3 t3 = base + lean_dir * 1.45f + Vector3(0, 0.40f * scale, 0);
			Vector3 crown = base + lean_dir * 1.85f + Vector3(0, 0.52f * scale, 0);
			buildings.add_prism_cone(base, 0.068f * scale, 0.042f * scale, 0.08f * scale, 6, ShadeCol(trunk, 0.80f), 4.0f, 0.2f);
			buildings.add_beam(base, t1, 0.060f * scale, 0.056f * scale, ShadeCol(trunk, 0.86f), 4.0f, 0.2f);
			buildings.add_beam(t1, t2, 0.050f * scale, 0.046f * scale, trunk, 4.0f, 0.2f);
			buildings.add_beam(t2, t3, 0.042f * scale, 0.038f * scale, ShadeCol(trunk, 1.04f), 4.0f, 0.2f);
			buildings.add_beam(t3, crown, 0.036f * scale, 0.034f * scale, ShadeCol(trunk, 1.10f), 4.0f, 0.2f);
			// Keep palm fronds strictly matching shader `is_palm` contract (r < g*0.35 && g >= 0.402)
			auto palm_col = [&](float shade) {
				float g = std::clamp(0.49f * tint * shade, 0.405f, 0.68f);
				return Color(g * 0.28f, g, g * 0.27f);
			};
			for (int f = 0; f < 5; f++) { // Lower drooping broad fronds
				float ang = rot0 + f * (2.0f * kPi / 5.0f);
				Vector3 rad(std::cos(ang), 0.0f, std::sin(ang));
				Vector3 mid = crown + rad * (0.155f * scale) + Vector3(0, 0.030f * scale, 0);
				Vector3 tip = crown + rad * (0.295f * scale) + Vector3(0, -0.095f * scale, 0);
				buildings.add_beam(crown, mid, 0.070f * scale, 0.015f * scale, palm_col(0.88f), 3.0f, 0.5f);
				buildings.add_beam(mid, tip, 0.046f * scale, 0.011f * scale, palm_col(0.96f), 3.0f, 0.5f);
			}
			for (int f = 0; f < 4; f++) { // Upper sunlit arching crown fronds
				float ang = rot0 + 0.38f + f * (2.0f * kPi / 4.0f);
				Vector3 rad(std::cos(ang), 0.0f, std::sin(ang));
				Vector3 mid = crown + rad * (0.115f * scale) + Vector3(0, 0.090f * scale, 0);
				Vector3 tip = crown + rad * (0.235f * scale) + Vector3(0, 0.015f * scale, 0);
				buildings.add_beam(crown + Vector3(0, 0.02f * scale, 0), mid, 0.056f * scale, 0.014f * scale, palm_col(1.06f), 3.0f, 0.5f);
				buildings.add_beam(mid, tip, 0.036f * scale, 0.010f * scale, palm_col(1.16f), 3.0f, 0.5f);
			}
			for (int c = 0; c < 3; c++) {
				float ca = rot0 + c * 2.1f;
				buildings.add_sphere_tank(crown + Vector3(std::cos(ca) * 0.044f * scale, -0.020f * scale, std::sin(ca) * 0.044f * scale),
					0.025f * scale, 0.022f * scale, 0.025f * scale, 5, Color(0.30f, 0.20f, 0.10f), 4.0f, 0.2f);
			}
		} else if (conifer) {
			// Layered Spruce / Alpine Pine: root flare + bark trunk + 6 staggered notched bough whorls + dark inner AO (+ Arctic snow caps)
			Color bark(0.27f, 0.16f, 0.10f);
			bool snowy = (climate == Godot3DClimate::Arctic && td.ground_kind == 4);
			float lean_x = ((static_cast<float>(trnd & 7u) / 7.0f) - 0.5f) * 0.026f * scale;
			float lean_z = ((static_cast<float>((trnd >> 3) & 7u) / 7.0f) - 0.5f) * 0.026f * scale;
			buildings.add_prism_cone(base, 0.072f * scale, 0.038f * scale, 0.09f * scale, 6, ShadeCol(bark, 0.80f), 4.0f, 0.2f);
			buildings.add_prism_cone(base + Vector3(0, 0.07f * scale, 0), 0.040f * scale, 0.016f * scale, 0.42f * scale, 6, bark, 4.0f, 0.2f);
			// Strictly preserve shader `is_conifer` contract (r < g*0.34 && g < 0.402, or snowy blue-green b > g*0.62)
			auto pine_col = [&](float shade) {
				if (snowy) {
					float g = std::clamp(0.31f * tint * shade, 0.16f, 0.38f);
					return Color(g * 0.42f, g, g * 0.86f);
				}
				float g = std::clamp(0.28f * tint * shade, 0.14f, 0.39f);
				return Color(g * 0.28f, g, g * 0.40f);
			};
			Color snow_cap(0.76f, 0.82f, 0.90f);
			static constexpr float kTierY[6]  = {0.11f, 0.20f, 0.29f, 0.39f, 0.48f, 0.57f};
			static constexpr float kTierRb[6] = {0.235f, 0.200f, 0.168f, 0.132f, 0.096f, 0.060f};
			static constexpr float kTierRt[6] = {0.062f, 0.048f, 0.036f, 0.024f, 0.014f, 0.004f};
			static constexpr float kTierH[6]  = {0.17f, 0.165f, 0.16f, 0.15f, 0.145f, 0.16f};
			static constexpr float kShade[6]  = {0.74f, 0.82f, 0.90f, 0.99f, 1.08f, 1.18f};
			for (int k = 0; k < 6; k++) {
				float frac = static_cast<float>(k) / 5.0f;
				Vector3 tpos = base + Vector3(lean_x * frac, kTierY[k] * scale, lean_z * frac);
				float ang = rot0 + k * 0.61f;
				int segs = (k < 2) ? 7 : (k < 4 ? 6 : 5);
				buildings.add_prism_cone(tpos,
					kTierRb[k] * scale, kTierRt[k] * scale, kTierH[k] * scale, segs,
					pine_col(kShade[k]), 3.0f, 0.18f + k * 0.14f, ang);
				// Offset secondary jagged bough whorl on lower tiers breaks rigid cone symmetry
				if (k < 4) {
					Vector3 boff(std::cos(ang + 1.1f) * 0.026f * scale, 0.024f * scale, std::sin(ang + 1.1f) * 0.026f * scale);
					buildings.add_prism_cone(tpos + boff,
						kTierRb[k] * 0.86f * scale, kTierRt[k] * 0.90f * scale, kTierH[k] * 0.78f * scale, 5,
						pine_col(kShade[k] * 0.86f), 3.0f, 0.35f + k * 0.10f, ang + 0.52f);
				}
				if (snowy && k >= 1) {
					buildings.add_prism_cone(tpos + Vector3(0, kTierH[k] * 0.56f * scale, 0),
						kTierRb[k] * 0.60f * scale, kTierRt[k] * 1.18f * scale, kTierH[k] * 0.44f * scale, segs,
						snow_cap, 3.0f, 0.8f, ang);
				}
			}
		} else {
			// Broadleaf Oak / Maple / Birch: root flare + curved 2-seg trunk + 3 spreading boughs + 7 layered asymmetric puffs with inner core AO
			bool is_birch = ((trnd >> 20) & 3) == 0;
			Color bark = is_birch ? Color(0.84f, 0.82f, 0.78f) : Color(0.30f, 0.19f, 0.11f);
			float b_det = is_birch ? 0.45f : 0.2f;
			float lean_x = ((static_cast<float>(trnd & 7u) / 7.0f) - 0.5f) * 0.045f * scale;
			float lean_z = ((static_cast<float>((trnd >> 3) & 7u) / 7.0f) - 0.5f) * 0.045f * scale;
			Vector3 t_mid = base + Vector3(lean_x * 0.45f, 0.14f * scale, lean_z * 0.45f);
			Vector3 fork  = base + Vector3(lean_x, 0.25f * scale, lean_z);
			buildings.add_prism_cone(base, 0.072f * scale, 0.036f * scale, 0.09f * scale, 6, ShadeCol(bark, 0.84f), 4.0f, b_det);
			buildings.add_beam(base + Vector3(0, 0.04f * scale, 0), t_mid, 0.040f * scale, 0.034f * scale, bark, 4.0f, b_det);
			buildings.add_beam(t_mid, fork, 0.032f * scale, 0.028f * scale, ShadeCol(bark, 1.05f), 4.0f, b_det);
			if (is_birch) {
				buildings.add_box(t_mid + Vector3(0.015f * scale, 0.02f * scale, 0.0f), Vector3(0.042f * scale, 0.014f * scale, 0.042f * scale), Color(0.20f, 0.19f, 0.18f), 4.0f, 0.2f);
			}
			// 3 spreading primary boughs
			Vector3 bough_tip[3];
			for (int b = 0; b < 3; b++) {
				float ba = rot0 + static_cast<float>(b) * (2.0f * kPi / 3.0f) + 0.2f;
				bough_tip[b] = fork + Vector3(std::cos(ba) * 0.115f * scale, (0.09f + (b == 1 ? 0.03f : 0.0f)) * scale, std::sin(ba) * 0.115f * scale);
				buildings.add_beam(fork, bough_tip[b], 0.022f * scale, 0.018f * scale, bark, 4.0f, b_det);
			}
			// Keep deciduous leaf colors safely inside shader broadleaf branch (r >= g * 0.36)
			Color leaf = Color(0.20f * tint, 0.44f * tint, 0.13f * tint);
			uint32_t autumn_roll = (trnd >> 22) & 15;
			if (autumn_roll == 0) {
				leaf = Color(0.50f * tint, 0.41f * tint, 0.13f * tint);
			} else if (autumn_roll == 1 && !is_birch) {
				leaf = Color(0.44f * tint, 0.32f * tint, 0.12f * tint);
			}
			// Dark cool inner crown core for deep volumetric AO + 3 bough lobe clusters + 2 shoulder puffs + sunlit crest crown
			buildings.add_foliage_cluster(fork + Vector3(0.0f, 0.085f * scale, 0.0f), 0.140f * scale, 0.105f * scale, 0.140f * scale, 6, ShadeCol(leaf, 0.72f), 3.0f, 0.08f, rot0);
			for (int b = 0; b < 3; b++) {
				float sh = (b == 1) ? 1.08f : (b == 0 ? 0.90f : 0.98f);
				buildings.add_foliage_cluster(bough_tip[b] + Vector3(0, 0.03f * scale, 0),
					0.135f * scale, 0.110f * scale, 0.130f * scale, 6, ShadeCol(leaf, sh), 3.0f, 0.25f + b * 0.18f, rot0 + b * 0.9f);
			}
			buildings.add_foliage_cluster(fork + Vector3(std::cos(rot0 + 2.4f) * 0.085f * scale, 0.185f * scale, std::sin(rot0 + 2.4f) * 0.085f * scale),
				0.118f * scale, 0.095f * scale, 0.112f * scale, 5, ShadeCol(leaf, 1.12f), 3.0f, 0.7f, rot0 + 1.4f);
			buildings.add_foliage_cluster(fork + Vector3(std::cos(rot0 + 5.2f) * 0.072f * scale, 0.205f * scale, std::sin(rot0 + 5.2f) * 0.072f * scale),
				0.102f * scale, 0.086f * scale, 0.102f * scale, 5, ShadeCol(leaf, 1.15f), 3.0f, 0.8f, rot0 + 2.2f);
			buildings.add_foliage_cluster(fork + Vector3(0.01f * scale, 0.245f * scale, -0.01f * scale),
				0.095f * scale, 0.078f * scale, 0.092f * scale, 5, ShadeCol(leaf, 1.20f), 3.0f, 0.9f, rot0 + 3.0f);
		}

		// Natural forest undergrowth: mossy boulders, low bush clumps, fern tufts & occasional fallen mossy log
		if (ti == 0 && td.ground_kind != 4 && ((trnd >> 26) & 3) != 3) {
			float ru = std::clamp(u + ((trnd & 1) ? 0.17f : -0.17f), 0.12f, 0.88f);
			float rv = std::clamp(v + ((trnd & 2) ? 0.16f : -0.16f), 0.12f, 0.88f);
			Vector3 rbase(x0 + ru, BilinearHeight(td, ru, rv, false), z0 + rv);
			uint32_t kind = (trnd >> 24) & 3u;
			if (kind == 0) { // Layered mossy shrub clump
				buildings.add_foliage_cluster(rbase + Vector3(0, 0.044f, 0), 0.078f, 0.052f, 0.070f, 6,
					Color(0.18f * tint, 0.37f * tint, 0.12f * tint), 3.0f, 0.4f, rot0);
				buildings.add_foliage_cluster(rbase + Vector3(0.042f, 0.032f, -0.025f), 0.052f, 0.038f, 0.048f, 5,
					Color(0.22f * tint, 0.42f * tint, 0.13f * tint), 3.0f, 0.6f, rot0 + 0.8f);
			} else if (kind == 1) { // Granite boulder with subtle moss cap
				buildings.add_sphere_tank(rbase + Vector3(0, 0.030f, 0), 0.068f, 0.042f, 0.054f, 6,
					Color(0.45f, 0.44f, 0.40f), 7.0f, 0.0f);
				buildings.add_sphere_tank(rbase + Vector3(0.01f, 0.052f, 0.005f), 0.044f, 0.020f, 0.036f, 5,
					Color(0.20f * tint, 0.39f * tint, 0.13f * tint), 3.0f, 0.5f);
			} else if (kind == 2) { // Fallen mossy log resting along ground
				Vector3 ld(std::cos(rot0), 0.0f, std::sin(rot0));
				Vector3 lp0 = rbase - ld * 0.10f + Vector3(0, 0.022f, 0);
				Vector3 lp1 = rbase + ld * 0.10f + Vector3(0, 0.020f, 0);
				buildings.add_cylinder_h(lp0, lp1, 0.028f, 6, Color(0.28f, 0.19f, 0.11f), 4.0f, 0.2f);
			} else { // Small fern rosette
				for (int f = 0; f < 4; f++) {
					float fa = rot0 + f * 1.57f;
					Vector3 fd(std::cos(fa), 0.0f, std::sin(fa));
					buildings.add_beam(rbase + Vector3(0, 0.015f, 0), rbase + fd * 0.085f + Vector3(0, 0.042f, 0),
						0.028f, 0.008f, Color(0.19f * tint, 0.43f * tint, 0.13f * tint), 3.0f, 0.4f);
				}
			}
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
		// Open-front Ship Boathouse straddling the recessed water channel + mooring pilings + entry lantern + lifebuoy
		Vector3 depot_base = tile_center + Vector3(0, kWaterSurfaceOffset - 0.02f, 0);
		Color timber(0.56f, 0.42f, 0.28f);
		Color pier_stone(0.46f, 0.46f, 0.45f);
		Color dark_iron(0.18f, 0.19f, 0.22f);
		Color roof_col = own_col.lerp(Color(0.28f, 0.36f, 0.46f), 0.45f);
		// Side piers & walls extending below water bed
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f, -0.36f, -0.24f, -0.14f, 0.44f, pier_stone, 7.0f, 0.0f);
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f,  0.24f,  0.36f, -0.14f, 0.44f, pier_stone, 7.0f, 0.0f);
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f, -0.35f, -0.25f,  0.08f, 0.46f, timber, 4.0f, 0.8f);
		add_local_box(depot_base, fdir, side, -0.40f, 0.36f,  0.25f,  0.35f,  0.08f, 0.46f, timber, 4.0f, 0.8f);
		add_local_box(depot_base, fdir, side, -0.40f, -0.30f, -0.25f, 0.25f, 0.08f, 0.46f, timber, 4.0f, 0.8f);
		add_local_box(depot_base, fdir, side,  0.26f,  0.36f, -0.25f, 0.25f, 0.36f, 0.46f, own_col, 2.0f, 0.8f);
		// Harbor mooring pilings flanking exit mouth
		for (int s : {-1, 1}) {
			Vector3 pile = depot_base + fdir * 0.42f + side * (static_cast<float>(s) * 0.31f);
			buildings.add_cylinder_h(pile + Vector3(0, -0.18f, 0), pile + Vector3(0, 0.24f, 0), 0.036f, 8, ShadeCol(timber, 0.72f), 4.0f, 0.2f);
			buildings.add_cylinder_h(pile + Vector3(0, 0.24f, 0), pile + Vector3(0, 0.26f, 0), 0.042f, 8, dark_iron, 5.0f, 0.8f);
		}
		// Warm amber doorway navigation lantern & red-white lifebuoy mounted on starboard pier wall
		add_local_box(depot_base, fdir, side, 0.36f, 0.41f, -0.035f, 0.035f, 0.38f, 0.44f, Color(1.0f, 0.82f, 0.34f), 6.0f, 0.9f);
		add_local_box(depot_base, fdir, side, 0.26f, 0.32f,  0.352f, 0.372f, 0.22f, 0.30f, Color(0.92f, 0.22f, 0.16f), 5.0f, 0.8f);
		add_local_box(depot_base, fdir, side, 0.275f, 0.305f, 0.366f, 0.376f, 0.235f, 0.285f, Color(0.94f, 0.94f, 0.92f), 5.0f, 0.8f);
		Vector3 roof_c = depot_base - fdir * 0.02f + Vector3(0, 0.46f, 0);
		buildings.add_pitched_roof(roof_c, along_x ? 0.82f : 0.78f, along_x ? 0.78f : 0.82f, 0.22f, along_x, roof_col, 2.0f, 0.8f, &timber, 4.0f, 0.8f);
		// Ridge cap beam
		Vector3 r_cap = roof_c + Vector3(0, 0.22f, 0);
		buildings.add_beam(r_cap - fdir * 0.40f, r_cap + fdir * 0.40f, 0.045f, 0.032f, dark_iron, 5.0f, 0.8f);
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
		// Corner stone pilasters framing depot bays
		for (float pl : {-0.415f, -0.14f, 0.11f, 0.325f}) {
			add_local_box(tile_center, fdir, side, pl - 0.022f, pl + 0.022f, -0.352f, -0.328f, 0.00f, 0.52f, plinth_c, 7.0f, 0.0f);
			add_local_box(tile_center, fdir, side, pl - 0.022f, pl + 0.022f,  0.328f,  0.352f, 0.00f, 0.52f, plinth_c, 7.0f, 0.0f);
		}

		// Rear wall + dark interior liner so looking through the portal shows shed depth
		add_local_box(tile_center, fdir, side, -0.42f, -0.34f, -0.23f, 0.23f, 0.00f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side, -0.34f, -0.32f, -0.22f, 0.22f, 0.02f, 0.43f, interior_c, 5.0f, 0.1f);
		add_local_box(tile_center, fdir, side, -0.32f,  0.26f, -0.22f, 0.22f, 0.43f, 0.45f, interior_c, 5.0f, 0.1f);
		// Warm overhead bay work light visible inside shed ceiling
		add_local_box(tile_center, fdir, side, 0.14f, 0.22f, -0.08f, 0.08f, 0.41f, 0.43f, Color(1.0f, 0.86f, 0.48f), 6.0f, 0.85f);

		// Front portal jamb piers & overhead lintel framing open 0.36w x 0.42h locomotive entrance
		add_local_box(tile_center, fdir, side,  0.26f, 0.36f, -0.33f, -0.18f, 0.00f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side,  0.26f, 0.36f,  0.18f,  0.33f, 0.00f, 0.52f, wall_c, wall_mat, wall_det);
		add_local_box(tile_center, fdir, side,  0.26f, 0.37f, -0.23f,  0.23f, 0.42f, 0.46f, plinth_c, 7.0f, 0.0f);
		add_local_box(tile_center, fdir, side,  0.26f, 0.37f, -0.34f,  0.34f, 0.46f, 0.52f, own_col, 0.0f, 0.2f);
		if (td.rail_type == 1) {
			// Electric catenary portal beam across doorway top
			add_local_box(tile_center, fdir, side, 0.34f, 0.38f, -0.22f, 0.22f, 0.395f, 0.412f, Color(0.68f, 0.72f, 0.78f), 5.0f, 0.8f);
		}
		// Warm illuminated doorway canopy fixture
		add_local_box(tile_center, fdir, side, 0.368f, 0.405f, -0.06f, 0.06f, 0.455f, 0.485f, Color(1.0f, 0.88f, 0.52f), 6.0f, 0.9f);

		// Yellow/black safety clearance posts flanking the portal opening
		add_local_box(tile_center, fdir, side, 0.35f, 0.38f, -0.19f, -0.165f, 0.00f, 0.38f, Color(0.95f, 0.78f, 0.16f), 5.0f, 0.8f);
		add_local_box(tile_center, fdir, side, 0.35f, 0.38f,  0.165f, 0.19f, 0.00f, 0.38f, Color(0.95f, 0.78f, 0.16f), 5.0f, 0.8f);

		// 3 industrial workshop windows along both side walls with sills & stone lintels
		for (int w = 0; w < 3; w++) {
			float l0 = -0.28f + static_cast<float>(w) * 0.21f;
			float l1 = l0 + 0.13f;
			add_local_box(tile_center, fdir, side, l0, l1, -0.338f, -0.325f, 0.21f, 0.40f, glass_c, 6.0f, 0.2f);
			add_local_box(tile_center, fdir, side, l0, l1,  0.325f,  0.338f, 0.21f, 0.40f, glass_c, 6.0f, 0.2f);
			add_local_box(tile_center, fdir, side, l0 - 0.01f, l1 + 0.01f, -0.348f, -0.325f, 0.18f, 0.21f, plinth_c, 7.0f, 0.0f);
			add_local_box(tile_center, fdir, side, l0 - 0.01f, l1 + 0.01f,  0.325f,  0.348f, 0.18f, 0.21f, plinth_c, 7.0f, 0.0f);
			add_local_box(tile_center, fdir, side, l0 - 0.012f, l1 + 0.012f, -0.346f, -0.325f, 0.40f, 0.43f, plinth_c, 7.0f, 0.0f);
			add_local_box(tile_center, fdir, side, l0 - 0.012f, l1 + 0.012f,  0.325f,  0.346f, 0.40f, 0.43f, plinth_c, 7.0f, 0.0f);
		}
		// Side service barrels & small coal/sand supply bunker
		Vector3 prop_p = tile_center - fdir * 0.22f - side * 0.39f;
		buildings.add_prism_cone(prop_p, 0.032f, 0.032f, 0.088f, 8, Color(0.24f, 0.44f, 0.62f), 5.0f, 0.8f);
		buildings.add_prism_cone(prop_p + fdir * 0.075f, 0.032f, 0.032f, 0.088f, 8, Color(0.76f, 0.26f, 0.18f), 5.0f, 0.8f);
		if (!is_futuristic) {
			add_local_box(tile_center, fdir, side, -0.05f, 0.16f, -0.44f, -0.35f, 0.0f, 0.09f, Color(0.36f, 0.26f, 0.16f), 4.0f, 0.8f);
			add_local_box(tile_center, fdir, side, -0.03f, 0.14f, -0.43f, -0.36f, 0.05f, 0.11f, Color(0.11f, 0.11f, 0.13f), 7.0f, 0.0f);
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

		// Pitched engine-shed roof + raised clerestory smoke monitor + ridge vents + fascia gutters
		Vector3 shed_c = tile_center - fdir * 0.035f;
		buildings.add_pitched_roof(shed_c + Vector3(0, 0.52f, 0),
			along_x ? 0.84f : 0.72f, along_x ? 0.72f : 0.84f, 0.21f, along_x, roof_c, 2.0f, 0.8f, &wall_c, wall_mat, wall_det);
		add_local_box(shed_c, fdir, side, -0.42f, 0.40f, -0.37f, -0.345f, 0.50f, 0.53f, iron_c, 5.0f, 0.8f);
		add_local_box(shed_c, fdir, side, -0.42f, 0.40f,  0.345f, 0.37f, 0.50f, 0.53f, iron_c, 5.0f, 0.8f);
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
		// Open-front Road / Tram Garage Depot with rolled-up shutter, clearance bollards, barrels, mullions & roof cowl
		Vector3 p_edge = tile_center + fdir * 0.50f;
		Vector3 p_door = tile_center + fdir * 0.05f;
		EmitRoadSegment3D(terrain, p_edge, p_door, td.has_tram, true, false, 0.0f);

		Color wall_c(0.66f, 0.52f, 0.44f);
		Color trim_c(0.54f, 0.53f, 0.50f);
		Color shutter_c(0.42f, 0.46f, 0.52f);
		Color interior_c(0.07f, 0.07f, 0.09f);
		Color glass_c(0.20f, 0.34f, 0.50f);
		Color iron_c(0.18f, 0.20f, 0.23f);

		add_local_box(tile_center, fdir, side, -0.38f, 0.30f, -0.33f, -0.23f, 0.00f, 0.46f, wall_c, 0.0f, 0.15f);
		add_local_box(tile_center, fdir, side, -0.38f, 0.30f,  0.23f,  0.33f, 0.00f, 0.46f, wall_c, 0.0f, 0.15f);
		add_local_box(tile_center, fdir, side, -0.38f, -0.30f, -0.23f,  0.23f, 0.00f, 0.46f, wall_c, 0.0f, 0.15f);
		add_local_box(tile_center, fdir, side, -0.30f, -0.28f, -0.22f,  0.22f, 0.02f, 0.36f, interior_c, 5.0f, 0.1f);
		add_local_box(tile_center, fdir, side,  0.22f,  0.31f, -0.23f,  0.23f, 0.34f, 0.42f, shutter_c, 2.0f, 0.8f);
		add_local_box(tile_center, fdir, side,  0.22f,  0.31f, -0.34f,  0.34f, 0.42f, 0.46f, own_col, 0.0f, 0.2f);
		// Clearance yellow bollards flanking garage entrance
		add_local_box(tile_center, fdir, side, 0.31f, 0.345f, -0.255f, -0.22f, 0.00f, 0.14f, Color(0.95f, 0.78f, 0.16f), 5.0f, 0.8f);
		add_local_box(tile_center, fdir, side, 0.31f, 0.345f,  0.22f,  0.255f, 0.00f, 0.14f, Color(0.95f, 0.78f, 0.16f), 5.0f, 0.8f);
		// Workshop bay windows + sills + doorway light
		add_local_box(tile_center, fdir, side, -0.18f,  0.14f, -0.338f, -0.325f, 0.20f, 0.35f, glass_c, 6.0f, 0.2f);
		add_local_box(tile_center, fdir, side, -0.18f,  0.14f,  0.325f,  0.338f, 0.20f, 0.35f, glass_c, 6.0f, 0.2f);
		add_local_box(tile_center, fdir, side, -0.19f,  0.15f, -0.348f, -0.325f, 0.175f, 0.20f, trim_c, 7.0f, 0.0f);
		add_local_box(tile_center, fdir, side, -0.19f,  0.15f,  0.325f,  0.348f, 0.175f, 0.20f, trim_c, 7.0f, 0.0f);
		add_local_box(tile_center, fdir, side,  0.305f, 0.335f, -0.04f,  0.04f,  0.425f, 0.45f, Color(1.0f, 0.88f, 0.50f), 6.0f, 0.9f);
		// Side service oil drums
		Vector3 dr_p = tile_center - fdir * 0.18f + side * 0.39f;
		buildings.add_prism_cone(dr_p, 0.030f, 0.030f, 0.082f, 8, Color(0.24f, 0.48f, 0.68f), 5.0f, 0.8f);
		buildings.add_prism_cone(dr_p + fdir * 0.072f, 0.030f, 0.030f, 0.082f, 8, Color(0.82f, 0.64f, 0.16f), 5.0f, 0.8f);

		Vector3 shed_c = tile_center - fdir * 0.04f;
		buildings.add_pitched_roof(shed_c + Vector3(0, 0.46f, 0),
			along_x ? 0.76f : 0.74f, along_x ? 0.74f : 0.76f, 0.20f, along_x,
			own_col.lerp(Color(0.45f, 0.26f, 0.22f), 0.42f), 2.0f, 0.8f, &trim_c, 5.0f, 0.1f);
		buildings.add_prism_cone(shed_c + Vector3(0, 0.64f, 0) - fdir * 0.16f, 0.040f, 0.040f, 0.095f, 8, iron_c, 5.0f, 0.8f);
		buildings.add_prism_cone(shed_c + Vector3(0, 0.735f, 0) - fdir * 0.16f, 0.062f, 0.01f, 0.035f, 8, iron_c, 5.0f, 0.8f);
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
			Vector3 side_n = along_x ? Vector3(0, 0, 1.0f) : Vector3(1.0f, 0, 0);
			Vector3 along = along_x ? Vector3(1, 0, 0) : Vector3(0, 0, 1);
			Color plat(0.72f, 0.71f, 0.68f);
			Color plat_edge(0.60f, 0.59f, 0.56f);
			Color stripe_y(0.94f, 0.80f, 0.18f);
			Color steel(0.30f, 0.34f, 0.40f);
			Color wood_b(0.50f, 0.32f, 0.18f);
			Vector3 ps = along_x ? Vector3(0.98f, 0.14f, 0.25f) : Vector3(0.25f, 0.14f, 0.98f);
			buildings.add_box(tile_center + side + Vector3(0, 0.07f, 0), ps, plat, 5.0f, 0.1f);
			buildings.add_box(tile_center - side + Vector3(0, 0.07f, 0), ps, plat, 5.0f, 0.1f);
			// Tactile stone coping & bright yellow safety strips on both platform edges
			Vector3 sy = along_x ? Vector3(0.98f, 0.012f, 0.028f) : Vector3(0.028f, 0.012f, 0.98f);
			Vector3 sc = along_x ? Vector3(0.98f, 0.018f, 0.048f) : Vector3(0.048f, 0.018f, 0.98f);
			buildings.add_box(tile_center + side * 0.68f + Vector3(0, 0.142f, 0), sc, plat_edge, 7.0f, 0.0f);
			buildings.add_box(tile_center - side * 0.68f + Vector3(0, 0.142f, 0), sc, plat_edge, 7.0f, 0.0f);
			buildings.add_box(tile_center + side * 0.72f + Vector3(0, 0.153f, 0), sy, stripe_y, 0.0f);
			buildings.add_box(tile_center - side * 0.72f + Vector3(0, 0.153f, 0), sy, stripe_y, 0.0f);

			// Platform wooden benches & blue waste bins
			for (int s : {-1, 1}) {
				Vector3 bp = tile_center + side * (static_cast<float>(s) * 1.06f) - along * 0.24f;
				buildings.add_box(bp + Vector3(0, 0.168f, 0), along_x ? Vector3(0.18f, 0.022f, 0.055f) : Vector3(0.055f, 0.022f, 0.18f), wood_b, 4.0f, 0.8f);
				buildings.add_box(bp + Vector3(0, 0.195f, 0) + side_n * (static_cast<float>(s) * 0.022f),
					along_x ? Vector3(0.18f, 0.036f, 0.014f) : Vector3(0.014f, 0.036f, 0.18f), wood_b, 4.0f, 0.8f);
				Vector3 bin_p = tile_center + side * (static_cast<float>(s) * 1.08f) + along * 0.34f;
				buildings.add_prism_cone(bin_p + Vector3(0, 0.14f, 0), 0.026f, 0.028f, 0.068f, 6, own_col.lerp(Color(0.2f, 0.4f, 0.6f), 0.5f), 5.0f, 0.8f);
			}

			if (td.station_kind == Godot3DStationKind::Rail) {
				// Steel support columns + transverse truss ribs + company fascia + vaulted glass canopy roof
				for (int s = -1; s <= 1; s += 2) {
					for (float ax : {-0.32f, 0.32f}) {
						Vector3 col_pos = tile_center + side * (static_cast<float>(s) * 1.02f) + along * ax;
						buildings.add_box(col_pos + Vector3(0, 0.27f, 0), Vector3(0.045f, 0.28f, 0.045f), steel, 5.0f, 0.8f);
					}
					Vector3 fascia_p = tile_center + side * (static_cast<float>(s) * 1.18f) + Vector3(0, 0.41f, 0);
					buildings.add_box(fascia_p, along_x ? Vector3(0.96f, 0.045f, 0.032f) : Vector3(0.032f, 0.045f, 0.96f), own_col, 0.0f);
				}
				// Overhead cross truss beams + hanging warm station lamps + hanging double-sided clock/sign
				for (float ax : {-0.32f, 0.32f}) {
					buildings.add_beam(tile_center - side * 1.02f + along * ax + Vector3(0, 0.395f, 0),
						tile_center + side * 1.02f + along * ax + Vector3(0, 0.395f, 0), 0.028f, 0.028f, steel, 5.0f, 0.8f);
					buildings.add_box(tile_center + along * ax + Vector3(0, 0.382f, 0),
						along_x ? Vector3(0.045f, 0.018f, 0.30f) : Vector3(0.30f, 0.018f, 0.045f), Color(1.0f, 0.92f, 0.66f), 6.0f, 0.85f);
				}
				// Center hanging station clock housing with bright dial
				buildings.add_box(tile_center + Vector3(0, 0.42f, 0), Vector3(0.02f, 0.06f, 0.02f), steel, 5.0f, 0.8f);
				buildings.add_box(tile_center + Vector3(0, 0.37f, 0), along_x ? Vector3(0.09f, 0.07f, 0.03f) : Vector3(0.03f, 0.07f, 0.09f), Color(0.18f, 0.20f, 0.24f), 5.0f, 0.8f);
				buildings.add_box(tile_center + Vector3(0, 0.37f, 0), along_x ? Vector3(0.068f, 0.052f, 0.036f) : Vector3(0.036f, 0.052f, 0.068f), Color(0.98f, 0.96f, 0.88f), 6.0f, 0.85f);

				Color roof_col = own_col.lerp(Color(0.32f, 0.36f, 0.42f), 0.55f);
				buildings.add_pitched_roof(tile_center + Vector3(0, 0.41f, 0), along_x ? 0.96f : 0.88f, along_x ? 0.88f : 0.96f, 0.16f, along_x,
					Color(0.30f, 0.42f, 0.52f), 6.0f, 0.2f, &roof_col, 5.0f, 0.8f);
				// Ticket kiosk house with awning & warm window on alternating tiles
				if ((rnd & 1) == 0) {
					Vector3 kp = tile_center + side * 1.08f + along * 0.14f;
					buildings.add_box(kp + Vector3(0, 0.24f, 0),
						along_x ? Vector3(0.32f, 0.20f, 0.16f) : Vector3(0.16f, 0.20f, 0.32f), Color(0.74f, 0.44f, 0.34f), 0.0f, 0.15f);
					buildings.add_box(kp - side_n * 0.085f + Vector3(0, 0.25f, 0),
						along_x ? Vector3(0.20f, 0.09f, 0.02f) : Vector3(0.02f, 0.09f, 0.20f), Color(1.0f, 0.88f, 0.56f), 6.0f, 0.65f);
					buildings.add_box(kp + Vector3(0, 0.35f, 0),
						along_x ? Vector3(0.36f, 0.03f, 0.20f) : Vector3(0.20f, 0.03f, 0.36f), own_col, 2.0f, 0.8f);
				}
			} else {
				// Slim platform lamp posts on rail waypoints
				for (int s : {-1, 1}) {
					Vector3 lp = tile_center + side * (static_cast<float>(s) * 1.08f);
					buildings.add_box(lp + Vector3(0, 0.24f, 0), Vector3(0.022f, 0.20f, 0.022f), steel, 5.0f, 0.8f);
					buildings.add_box(lp + Vector3(0, 0.35f, 0), Vector3(0.045f, 0.030f, 0.045f), Color(1.0f, 0.90f, 0.60f), 6.0f, 0.9f);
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
				Vector3 along_v = along_x ? Vector3(1, 0, 0) : Vector3(0, 0, 1);
				Vector3 side_v = along_x ? Vector3(0, 0, 0.37f) : Vector3(0.37f, 0, 0);
				Vector3 plat_sz = along_x ? Vector3(0.94f, 0.08f, 0.16f) : Vector3(0.16f, 0.08f, 0.94f);
				Vector3 booth_sz = along_x ? Vector3(0.56f, 0.24f, 0.11f) : Vector3(0.11f, 0.24f, 0.56f);
				Vector3 roof_sz = along_x ? Vector3(0.66f, 0.04f, 0.22f) : Vector3(0.22f, 0.04f, 0.66f);
				buildings.add_box(tile_center + side_v + Vector3(0, 0.04f, 0), plat_sz, Color(0.66f, 0.65f, 0.62f), 5.0f, 0.1f);
				buildings.add_box(tile_center - side_v + Vector3(0, 0.04f, 0), plat_sz, Color(0.66f, 0.65f, 0.62f), 5.0f, 0.1f);
				if (td.station_kind != Godot3DStationKind::RoadWaypoint) {
					Color steel(0.24f, 0.27f, 0.32f);
					Color booth_col = (td.station_kind == Godot3DStationKind::Bus) ? Color(0.30f, 0.56f, 0.74f) : Color(0.72f, 0.50f, 0.38f);
					buildings.add_box(tile_center + side_v * 1.04f + Vector3(0, 0.20f, 0), booth_sz, booth_col, 6.0f, 0.2f);
					buildings.add_box(tile_center + side_v * 0.96f + Vector3(0, 0.34f, 0), roof_sz, own_col, 2.0f, 0.8f);
					// Shelter corner mullions, waiting bench & bus stop sign totem
					for (float ax : {-0.26f, 0.26f}) {
						buildings.add_box(tile_center + side_v * 0.96f + along_v * ax + Vector3(0, 0.20f, 0), Vector3(0.025f, 0.26f, 0.025f), steel, 5.0f, 0.8f);
					}
					buildings.add_box(tile_center + side_v * 0.94f + Vector3(0, 0.312f, 0),
						along_x ? Vector3(0.36f, 0.016f, 0.045f) : Vector3(0.045f, 0.016f, 0.36f), Color(1.0f, 0.90f, 0.58f), 6.0f, 0.85f);
					if (td.station_kind == Godot3DStationKind::Bus) {
						buildings.add_box(tile_center + side_v * 0.98f + Vector3(0, 0.12f, 0),
							along_x ? Vector3(0.28f, 0.022f, 0.06f) : Vector3(0.06f, 0.022f, 0.28f), Color(0.54f, 0.34f, 0.18f), 4.0f, 0.8f);
						Vector3 sign_p = tile_center - side_v * 0.98f + along_v * 0.30f;
						buildings.add_box(sign_p + Vector3(0, 0.20f, 0), Vector3(0.024f, 0.28f, 0.024f), steel, 5.0f, 0.8f);
						buildings.add_box(sign_p + Vector3(0, 0.35f, 0), Vector3(0.075f, 0.075f, 0.028f), own_col, 6.0f, 0.85f);
					}
				}
			} else {
				// Bay stop: entrance arm faces DiagDir(td.dir); terminal/loading shed + bumpers + pallets/crates + timetable pole
				Vector3 fdir = DiagDirToVec3(td.dir);
				Vector3 side_v = fdir.cross(Vector3(0, 1, 0)).normalized();
				bool along_x = std::abs(fdir.x) > 0.5f;
				Vector3 back_c = tile_center - fdir * 0.18f;
				terrain.add_box(tile_center + Vector3(0, 0.014f, 0), Vector3(0.88f, 0.028f, 0.88f), Color(0.24f, 0.25f, 0.28f), 6.0f);
				buildings.add_box(back_c + Vector3(0, 0.18f, 0),
					along_x ? Vector3(0.42f, 0.30f, 0.68f) : Vector3(0.68f, 0.30f, 0.42f), Color(0.72f, 0.50f, 0.38f), 0.0f, 0.15f);
				buildings.add_box(tile_center + Vector3(0, 0.35f, 0) - fdir * 0.08f,
					along_x ? Vector3(0.64f, 0.05f, 0.76f) : Vector3(0.76f, 0.05f, 0.64f), own_col, 2.0f, 0.8f);
				buildings.add_box(back_c + fdir * 0.21f + Vector3(0, 0.15f, 0),
					along_x ? Vector3(0.03f, 0.20f, 0.38f) : Vector3(0.38f, 0.20f, 0.03f), Color(0.32f, 0.56f, 0.74f), 6.0f, 0.2f);
				// Warm canopy strip light & yellow bumper curb
				buildings.add_box(tile_center + fdir * 0.18f + Vector3(0, 0.32f, 0),
					along_x ? Vector3(0.04f, 0.016f, 0.42f) : Vector3(0.42f, 0.016f, 0.04f), Color(1.0f, 0.90f, 0.58f), 6.0f, 0.85f);
				buildings.add_box(back_c + fdir * 0.22f + Vector3(0, 0.045f, 0),
					along_x ? Vector3(0.04f, 0.045f, 0.60f) : Vector3(0.60f, 0.045f, 0.04f), Color(0.95f, 0.78f, 0.18f), 5.0f, 0.8f);
				if (td.station_kind == Godot3DStationKind::Truck) {
					Vector3 cr_p = back_c + fdir * 0.28f + side_v * 0.26f;
					buildings.add_box(cr_p + Vector3(0, 0.07f, 0), Vector3(0.11f, 0.09f, 0.11f), Color(0.76f, 0.58f, 0.34f), 4.0f, 0.8f);
					buildings.add_box(cr_p + Vector3(0, 0.145f, 0), Vector3(0.085f, 0.06f, 0.085f), Color(0.62f, 0.44f, 0.24f), 4.0f, 0.8f);
				}
			}
			break;
		}
		case Godot3DStationKind::Airport:
			AddDetailedAirportTile(buildings, terrain, td, tile_center, tx, ty, get_neighbor);
			break;
		case Godot3DStationKind::Dock: {
			// Wooden pier decking + pilings down to seabed with waterline algae + bollards + lifebuoy + warehouse + lattice crane + containers
			Color timber(0.52f, 0.40f, 0.26f);
			Color algae_timber(0.24f, 0.28f, 0.20f);
			Color steel(0.32f, 0.36f, 0.42f);
			float deck_y = tile_center.y;
			buildings.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.86f, 0.16f, 0.86f), timber, 4.0f, 0.8f);
			for (int px : {-1, 1}) {
				for (int pz : {-1, 1}) {
					Vector3 pp(tile_center.x + px * 0.36f, deck_y, tile_center.z + pz * 0.36f);
					buildings.add_cylinder_h(pp + Vector3(0, kWaterBedOffset - 0.06f, 0), pp + Vector3(0, kWaterSurfaceOffset + 0.02f, 0), 0.048f, 8, algae_timber, 4.0f, 0.2f);
					buildings.add_cylinder_h(pp + Vector3(0, kWaterSurfaceOffset + 0.02f, 0), pp + Vector3(0, 0.22f, 0), 0.046f, 8, timber, 4.0f, 0.2f);
					buildings.add_cylinder_h(pp + Vector3(0, 0.26f, 0), pp + Vector3(0, 0.32f, 0), 0.026f, 6, steel, 5.0f, 0.8f); // mooring bollard
				}
			}
			// Harbor warehouse + awning + warm loading lantern
			buildings.add_box(tile_center + Vector3(-0.14f, 0.36f, -0.12f), Vector3(0.44f, 0.20f, 0.42f), Color(0.68f, 0.36f, 0.28f), 0.0f, 0.15f);
			buildings.add_pitched_roof(tile_center + Vector3(-0.14f, 0.46f, -0.12f), 0.48f, 0.46f, 0.14f, true, own_col, 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.14f, 0.36f, 0.105f), Vector3(0.28f, 0.025f, 0.09f), Color(0.46f, 0.48f, 0.52f), 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.14f, 0.40f, 0.105f), Vector3(0.06f, 0.03f, 0.03f), Color(1.0f, 0.86f, 0.44f), 6.0f, 0.9f);
			// Red/white lifebuoy ring on warehouse front
			buildings.add_box(tile_center + Vector3(-0.31f, 0.34f, 0.095f), Vector3(0.06f, 0.06f, 0.02f), Color(0.92f, 0.20f, 0.16f), 0.0f);
			buildings.add_box(tile_center + Vector3(-0.31f, 0.34f, 0.100f), Vector3(0.032f, 0.032f, 0.022f), Color(0.94f, 0.94f, 0.92f), 0.0f);
			// Detailed cargo crane with operator cab, jib boom & dangling hoist cable
			buildings.add_box(tile_center + Vector3(0.24f, 0.44f, 0.18f), Vector3(0.068f, 0.36f, 0.068f), own_col, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.21f, 0.58f, 0.18f), Vector3(0.11f, 0.09f, 0.09f), Color(0.90f, 0.72f, 0.18f), 5.0f, 0.8f);
			buildings.add_beam(tile_center + Vector3(0.24f, 0.60f, 0.18f), tile_center + Vector3(-0.07f, 0.74f, 0.37f), 0.042f, 0.040f, own_col, 5.0f, 0.8f);
			buildings.add_beam(tile_center + Vector3(-0.07f, 0.74f, 0.37f), tile_center + Vector3(-0.07f, 0.50f, 0.37f), 0.012f, 0.012f, steel, 5.0f, 0.8f);
			// Stacked shipping containers & wooden cargo crate
			buildings.add_box(tile_center + Vector3(0.19f, 0.305f, -0.18f), Vector3(0.18f, 0.09f, 0.28f), Color(0.22f, 0.52f, 0.66f), 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.19f, 0.395f, -0.18f), Vector3(0.17f, 0.085f, 0.27f), Color(0.82f, 0.30f, 0.18f), 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.22f, 0.29f, 0.26f), Vector3(0.12f, 0.06f, 0.10f), Color(0.76f, 0.58f, 0.32f), 4.0f, 0.8f);
			break;
		}
		case Godot3DStationKind::Buoy: {
			// Maritime buoy: submerged ballast skirt, red conical float, steel lattice tower, solar panel & glowing amber lantern
			Vector3 wb = tile_center + Vector3(0, kWaterSurfaceOffset - 0.02f, 0);
			Color buoy_red(0.92f, 0.22f, 0.16f);
			Color steel(0.74f, 0.76f, 0.80f);
			buildings.add_prism_cone(wb + Vector3(0, -0.06f, 0), 0.18f, 0.16f, 0.09f, 10, Color(0.18f, 0.20f, 0.24f), 5.0f, 0.8f);
			buildings.add_prism_cone(wb + Vector3(0, 0.02f, 0), 0.16f, 0.095f, 0.15f, 10, buoy_red, 5.0f, 0.8f);
			buildings.add_prism_cone(wb + Vector3(0, 0.17f, 0), 0.095f, 0.042f, 0.16f, 4, steel, 5.0f, 0.8f);
			buildings.add_box(wb + Vector3(0.055f, 0.25f, 0.0f), Vector3(0.025f, 0.05f, 0.07f), Color(0.10f, 0.24f, 0.46f), 6.0f, 0.2f);
			buildings.add_box(wb + Vector3(0, 0.34f, 0), Vector3(0.068f, 0.072f, 0.068f), Color(1.0f, 0.88f, 0.24f), 6.0f, 0.95f);
			break;
		}
		default:
			break;
	}
}

#include "openttd_industries_3d.inl"
#include "openttd_wildlife_3d.inl"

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

void UpdateMultiMeshListColored(MultiMeshInstance3D *node, const std::vector<std::pair<Transform3D, Color>> &items)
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
		mm->set_instance_color(i, items[i].second);
	}
}

struct SmokeEmitter {
	Vector3 pos;
	float radius = 0.08f;
	float height = 1.2f;
	float speed = 0.25f;
	float alpha = 0.55f;
	Color color = Color(0.88f, 0.90f, 0.92f, 1.0f);
	float phase = 0.0f;
	uint8_t count = 5;
};

struct GlowAnchor {
	Vector3 pos;
	float radius = 0.18f;
	Color color = Color(1.0f, 0.80f, 0.35f, 1.0f);
	float phase = 0.0f;
	uint8_t mode = 0; // 0=flare flicker, 1=aviation red strobe, 2=steady warm lamp, 3=buoy blink, 4=lighthouse rotating beam
};

struct WaterRippleAnchor {
	Vector3 pos;
	float phase = 0.0f;
};

struct LifeVehicleSnap {
	Vector3 pos;
	Vector3 fwd;
	uint8_t kind = 0; // 0=loco, 1=ship
	uint8_t emit_smoke = 1;
	float phase = 0.0f;
};

struct CropAnchor {
	Vector3 pos;
	Vector3 normal;
	uint8_t variant = 0; // ground_density % 5 (0,1,3,4)
	float phase = 0.0f;
};

struct SeasonWeights {
	float winter = 0.0f;
	float spring = 0.0f;
	float summer = 1.0f;
	float autumn = 0.0f;
	float crop_growth = 1.0f;
};

struct WildlifeTileHeights {
	float hn = 0.0f;
	float hw = 0.0f;
	float he = 0.0f;
	float hs = 0.0f;
	uint8_t valid = 0;         ///< 1 once tile height/flags are populated
	uint8_t built = 0;         ///< 1 for urban, transport, industry, object, bridge_above
	uint8_t is_flat_water = 0; ///< 1 for flat non-lock open Water tile (safe for ducks/swans/dolphins)
};

struct WaterfallMistAnchor {
	Vector3 pos;
	Vector3 flow_dir;
	float drop = 0.35f;
	float phase = 0.0f;
};

struct ChunkLifeAnchors {
	std::vector<SmokeEmitter> smokes;
	std::vector<GlowAnchor> glows;
	std::vector<WaterRippleAnchor> ripples;
	std::vector<WaterfallMistAnchor> waterfall_mists;
	std::vector<Vector3> bird_spots;
	std::vector<CropAnchor> crops;
	std::vector<WildlifeAnchor> wl_candidates;
	std::array<WildlifeTileHeights, OpenTTDWorld3D::CHUNK_SIZE * OpenTTDWorld3D::CHUNK_SIZE> wl_tiles{};
};

struct CloudSeed {
	float angle = 0.0f;
	float radius = 64.0f;
	float height = 18.0f;
	float scale_x = 6.0f;
	float scale_y = 1.8f;
	float scale_z = 4.2f;
	float drift_speed = 0.45f;
	float alpha = 0.22f;
};

// Pure POD/STL only: ZERO Godot Ref<> handles in static storage so __cxa_finalize_ranges never touches RenderingServer/ObjectDB!
struct WorldLifeState {
	double time = 0.0;
	std::unordered_map<uint64_t, ChunkLifeAnchors> chunk_anchors;
	std::vector<LifeVehicleSnap> vehicles;
	std::vector<CloudSeed> clouds;
	bool clouds_init = false;
	SeasonWeights season;
	WildlifeState wildlife;
	std::vector<WildlifeAnchor> filtered_wildlife_anchors;
	std::vector<Vector3> waterfowl_wakes;
	bool wildlife_filter_dirty = true;
	int wildlife_last_chunks_rebuilt = -1;
	int wildlife_last_climate = -1;
	int wildlife_last_cam_cx = -999;
	int wildlife_last_cam_cy = -999;
};

float SeasonBell(float phase, float peak, float half_width)
{
	float d = std::abs(phase - peak);
	d = std::min(d, 1.0f - d);
	if (d >= half_width) return 0.0f;
	return 0.5f * (1.0f + std::cos(kPi * (d / half_width)));
}

float SeasonSmoothCurve(float phase, const float (*keys)[2], int count)
{
	if (count <= 0) return 0.0f;
	float p = std::fmod(phase, 1.0f);
	if (p < 0.0f) p += 1.0f;
	for (int i = 0; i < count - 1; i++) {
		float p0 = keys[i][0];
		float p1 = keys[i + 1][0];
		if (p >= p0 && p <= p1) {
			float t = (p - p0) / std::max(p1 - p0, 1e-6f);
			float s = t * t * (3.0f - 2.0f * t);
			return keys[i][1] + (keys[i + 1][1] - keys[i][1]) * s;
		}
	}
	return keys[0][1];
}

SeasonWeights ComputeSeasonWeights(float phase, Godot3DClimate climate)
{
	float p = std::fmod(phase, 1.0f);
	if (p < 0.0f) p += 1.0f;

	float w_raw = SeasonBell(p, 0.04f, 0.25f);
	float sp_raw = SeasonBell(p, 0.29f, 0.25f);
	float su_raw = SeasonBell(p, 0.54f, 0.25f);
	float au_raw = SeasonBell(p, 0.79f, 0.25f);

	SeasonWeights out;
	switch (climate) {
		case Godot3DClimate::Arctic: {
			// Harsher, longer winter snow cover with brief crisp summer and quick shoulder seasons
			float w_long = SeasonBell(p, 0.04f, 0.31f);
			out.winter = std::clamp(w_long * 1.18f, 0.0f, 1.0f);
			float rem = std::max(0.0f, 1.0f - out.winter);
			float sum_s = std::max(sp_raw + su_raw + au_raw, 1e-5f);
			out.spring = sp_raw / sum_s * rem;
			out.summer = su_raw / sum_s * rem;
			out.autumn = au_raw / sum_s * rem;
			static constexpr float kArcticCrops[][2] = {
				{0.00f, 0.00f}, {0.26f, 0.00f}, {0.36f, 0.36f}, {0.50f, 0.88f},
				{0.60f, 0.96f}, {0.72f, 0.42f}, {0.82f, 0.14f}, {0.88f, 0.00f}, {1.00f, 0.00f},
			};
			out.crop_growth = SeasonSmoothCurve(p, kArcticCrops, 9);
			break;
		}
		case Godot3DClimate::Tropic: {
			// Zero snow; gentle wet-vs-dry tropical cycle keeping lush greens and steady crops year-round
			out.winter = 0.0f;
			float sp = sp_raw * 0.55f;
			float su = 0.45f + 0.55f * su_raw;
			float au = au_raw * 0.48f + w_raw * 0.32f;
			float sum = std::max(sp + su + au, 1e-5f);
			out.spring = sp / sum;
			out.summer = su / sum;
			out.autumn = au / sum;
			out.crop_growth = 0.62f + 0.38f * (0.5f + 0.5f * std::cos(2.0f * kPi * (p - 0.50f)));
			break;
		}
		case Godot3DClimate::Toyland: {
			// Whimsical mild cycle with zero muddy snow so bright Toyland colors stay crisp
			out.winter = 0.0f;
			float sp = sp_raw * 0.60f;
			float su = 0.55f + 0.45f * su_raw + 0.25f * w_raw;
			float au = au_raw * 0.40f;
			float sum = std::max(sp + su + au, 1e-5f);
			out.spring = sp / sum;
			out.summer = su / sum;
			out.autumn = au / sum;
			out.crop_growth = 0.72f + 0.28f * (0.5f + 0.5f * std::cos(2.0f * kPi * (p - 0.52f)));
			break;
		}
		case Godot3DClimate::Temperate:
		default: {
			out.winter = std::clamp(std::pow(w_raw, 0.85f) * 0.92f, 0.0f, 0.92f);
			float rem = std::max(0.0f, 1.0f - out.winter);
			float sum_s = std::max(sp_raw + su_raw + au_raw, 1e-5f);
			// Only redistribute shoulder excess when winter is scaled subtly so peak spring/summer/autumn still hit 1.0
			if (w_raw < 0.001f) {
				out.spring = sp_raw;
				out.summer = su_raw;
				out.autumn = au_raw;
			} else {
				out.spring = sp_raw / sum_s * rem;
				out.summer = su_raw / sum_s * rem;
				out.autumn = au_raw / sum_s * rem;
			}
			static constexpr float kTempCrops[][2] = {
				{0.00f, 0.00f}, {0.16f, 0.00f}, {0.29f, 0.38f}, {0.42f, 0.78f},
				{0.54f, 1.00f}, {0.65f, 1.00f}, {0.78f, 0.32f}, {0.88f, 0.06f},
				{0.94f, 0.00f}, {1.00f, 0.00f},
			};
			out.crop_growth = SeasonSmoothCurve(p, kTempCrops, 10);
			break;
		}
	}
	return out;
}

const char *SeasonNameFromPhase(float phase)
{
	float p = std::fmod(phase, 1.0f);
	if (p < 0.0f) p += 1.0f;
	if (p >= 0.9167f || p < 0.1667f) return "Winter";
	if (p < 0.4167f) return "Spring";
	if (p < 0.6667f) return "Summer";
	return "Autumn";
}

struct ClimateBaseAtmosphere {
	Color sky_top;
	Color sky_horizon;
	Color fog_color;
	float fog_density;
	Color sun_color;
	float sun_energy;
	Color fill_color;
	float fill_energy;
};

ClimateBaseAtmosphere GetClimateBaseAtmosphere(Godot3DClimate climate)
{
	switch (climate) {
		case Godot3DClimate::Arctic:
			return {
				Color(0.18f, 0.46f, 0.86f), Color(0.76f, 0.88f, 0.99f),
				Color(0.78f, 0.88f, 0.98f), 0.0019f,
				Color(0.98f, 0.96f, 0.94f), 1.44f,
				Color(0.64f, 0.80f, 1.00f), 0.36f,
			};
		case Godot3DClimate::Tropic:
			return {
				Color(0.08f, 0.39f, 0.92f), Color(0.89f, 0.84f, 0.67f),
				Color(0.88f, 0.82f, 0.66f), 0.0015f,
				Color(1.00f, 0.92f, 0.76f), 1.66f,
				Color(0.60f, 0.80f, 0.99f), 0.32f,
			};
		case Godot3DClimate::Toyland:
			return {
				Color(0.22f, 0.60f, 0.99f), Color(0.83f, 0.93f, 1.00f),
				Color(0.82f, 0.91f, 0.99f), 0.0011f,
				Color(1.00f, 0.96f, 0.88f), 1.58f,
				Color(0.72f, 0.86f, 1.00f), 0.36f,
			};
		case Godot3DClimate::Temperate:
		default:
			return {
				Color(0.11f, 0.36f, 0.85f), Color(0.69f, 0.84f, 0.98f),
				Color(0.70f, 0.83f, 0.96f), 0.0014f,
				Color(1.00f, 0.94f, 0.81f), 1.64f,
				Color(0.62f, 0.78f, 1.00f), 0.32f,
			};
	}
}

std::unordered_map<uint64_t, WorldLifeState> &GetWorldLifeRegistry()
{
	static std::unordered_map<uint64_t, WorldLifeState> s_reg;
	return s_reg;
}

WorldLifeState &GetWorldLifeState(uint64_t inst_id)
{
	return GetWorldLifeRegistry()[inst_id];
}

void AddRoadsideProps(MeshData &buildings, ChunkLifeAnchors &anchors, int tx, int ty, const Godot3DTileData &td, Godot3DClimate climate)
{
	if (!td.has_road) return;
	if (td.tile_class == Godot3DTileClass::RoadRailCrossing ||
	    td.tile_class == Godot3DTileClass::Station ||
	    td.tile_class == Godot3DTileClass::Depot ||
	    td.tile_class == Godot3DTileClass::Tunnel ||
	    td.tile_class == Godot3DTileClass::BridgeRamp) {
		return;
	}
	bool straight_x = (td.road_bits == 10U); // NE(8) + SW(2)
	bool straight_z = (td.road_bits == 5U);  // NW(1) + SE(4)
	if (!straight_x && !straight_z) return;

	float side_sign = (((tx + ty) & 1) == 0) ? -1.0f : 1.0f;
	float u = straight_x ? 0.50f : (0.50f + side_sign * 0.252f);
	float v = straight_x ? (0.50f + side_sign * 0.252f) : 0.50f;
	float y = TerrainSurfaceHeight(td, u, v, true) + 0.044f;
	Vector3 base(static_cast<float>(tx) + u, y, static_cast<float>(ty) + v);
	Vector3 inward = straight_x ? Vector3(0.0f, 0.0f, -side_sign) : Vector3(-side_sign, 0.0f, 0.0f);

	if (td.roadside == 3) { // Town streetlights (molded cast-iron plinth + curved bracket + warm lantern head)
		Color pole_col(0.18f, 0.20f, 0.24f);
		Color cap_col(0.28f, 0.30f, 0.34f);
		Color lamp_col(1.0f, 0.89f, 0.56f);
		buildings.add_box(base + Vector3(0, 0.025f, 0), Vector3(0.036f, 0.050f, 0.036f), pole_col, 5.0f, 0.8f);
		buildings.add_box(base + Vector3(0, 0.175f, 0), Vector3(0.018f, 0.31f, 0.018f), pole_col, 5.0f, 0.8f);
		buildings.add_beam(base + Vector3(0, 0.31f, 0), base + inward * 0.072f + Vector3(0, 0.34f, 0), 0.015f, 0.012f, pole_col, 5.0f, 0.8f);
		buildings.add_beam(base + Vector3(0, 0.285f, 0), base + inward * 0.042f + Vector3(0, 0.325f, 0), 0.009f, 0.008f, pole_col, 5.0f, 0.8f);
		Vector3 lp = base + inward * 0.074f + Vector3(0, 0.324f, 0);
		buildings.add_box(lp + Vector3(0, 0.014f, 0), Vector3(0.044f, 0.012f, 0.044f), cap_col, 5.0f, 0.8f);
		buildings.add_box(lp, Vector3(0.034f, 0.020f, 0.034f), lamp_col, 6.0f, 0.85f);
		(void)anchors;
	} else if (td.roadside == 5) { // Boulevard stone planter beds with layered deciduous/palm crown
		Color curb_c(0.62f, 0.60f, 0.56f);
		Color soil_c(0.24f, 0.17f, 0.11f);
		Color leaf = (climate == Godot3DClimate::Tropic) ? Color(0.15f, 0.48f, 0.14f) : Color(0.21f, 0.45f, 0.14f);
		buildings.add_box(base + Vector3(0, 0.018f, 0), Vector3(0.082f, 0.036f, 0.082f), curb_c, 7.0f, 0.0f);
		buildings.add_box(base + Vector3(0, 0.034f, 0), Vector3(0.064f, 0.010f, 0.064f), soil_c, 0.0f, 0.6f);
		buildings.add_prism_cone(base + Vector3(0, 0.036f, 0), 0.014f, 0.009f, 0.15f, 6, Color(0.30f, 0.19f, 0.11f), 4.0f, 0.2f);
		buildings.add_foliage_cluster(base + Vector3(0, 0.205f, 0), 0.072f, 0.060f, 0.072f, 6, ShadeCol(leaf, 0.88f), 3.0f, 0.2f, static_cast<float>(tx + ty) * 0.5f);
		buildings.add_foliage_cluster(base + Vector3(0.018f, 0.255f, -0.012f), 0.056f, 0.048f, 0.056f, 5, ShadeCol(leaf, 1.12f), 3.0f, 0.7f, static_cast<float>(tx + ty) * 0.8f);
	} else if (td.roadside == 7) { // Roadworks cones, striped barrier & amber warning beacon
		Color orange_c(0.96f, 0.36f, 0.10f);
		Color white_c(0.94f, 0.94f, 0.92f);
		Vector3 along = straight_x ? Vector3(1, 0, 0) : Vector3(0, 0, 1);
		buildings.add_prism_cone(base - along * 0.16f, 0.026f, 0.006f, 0.068f, 6, orange_c, 0.0f);
		buildings.add_prism_cone(base + along * 0.16f, 0.026f, 0.006f, 0.068f, 6, orange_c, 0.0f);
		buildings.add_beam(base - along * 0.12f + Vector3(0, 0.055f, 0), base + along * 0.12f + Vector3(0, 0.055f, 0), 0.022f, 0.024f, white_c, 0.0f);
		buildings.add_beam(base - along * 0.06f + Vector3(0, 0.056f, 0), base + along * 0.06f + Vector3(0, 0.056f, 0), 0.024f, 0.024f, orange_c, 0.0f);
		buildings.add_box(base - along * 0.11f + Vector3(0, 0.082f, 0), Vector3(0.024f, 0.024f, 0.024f), Color(1.0f, 0.68f, 0.12f), 6.0f, 0.9f);
	}
}

float SmoothStepF(float e0, float e1, float x)
{
	float t = std::clamp((x - e0) / std::max(e1 - e0, 1e-6f), 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

Ref<ImageTexture> MakeRadialGlowTexture(int sz = 64)
{
	Ref<Image> img = Image::create_empty(sz, sz, false, Image::FORMAT_RGBA8);
	float inv = 1.0f / static_cast<float>(sz - 1);
	for (int y = 0; y < sz; y++) {
		float dy = static_cast<float>(y) * inv * 2.0f - 1.0f;
		for (int x = 0; x < sz; x++) {
			float dx = static_cast<float>(x) * inv * 2.0f - 1.0f;
			float r = std::sqrt(dx * dx + dy * dy);
			float a = std::exp(-r * r * 6.2f) * (1.0f - SmoothStepF(0.66f, 1.0f, r));
			img->set_pixel(x, y, Color(1.0f, 1.0f, 1.0f, std::clamp(a, 0.0f, 1.0f)));
		}
	}
	return ImageTexture::create_from_image(img);
}

Ref<ImageTexture> MakeSoftSmokeTexture(int sz = 64)
{
	Ref<Image> img = Image::create_empty(sz, sz, false, Image::FORMAT_RGBA8);
	float inv = 1.0f / static_cast<float>(sz - 1);
	// Organic 4-lobe soft Gaussian puff falling cleanly to zero at texture borders (zero polygon edges!)
	static constexpr float kLobes[4][4] = {
		{ 0.00f,  0.00f, 0.56f, 0.85f},
		{-0.22f,  0.14f, 0.44f, 0.62f},
		{ 0.24f,  0.10f, 0.42f, 0.58f},
		{ 0.04f, -0.22f, 0.40f, 0.55f},
	};
	for (int y = 0; y < sz; y++) {
		float dy = static_cast<float>(y) * inv * 2.0f - 1.0f;
		for (int x = 0; x < sz; x++) {
			float dx = static_cast<float>(x) * inv * 2.0f - 1.0f;
			float r_outer = std::sqrt(dx * dx + dy * dy);
			float density = 0.0f;
			for (int l = 0; l < 4; l++) {
				float lx = (dx - kLobes[l][0]) / kLobes[l][2];
				float ly = (dy - kLobes[l][1]) / kLobes[l][2];
				density = std::max(density, std::exp(-(lx * lx + ly * ly) * 2.4f) * kLobes[l][3]);
			}
			float edge = 1.0f - SmoothStepF(0.68f, 1.0f, r_outer);
			float a = std::clamp(density * edge, 0.0f, 1.0f);
			// Subtle sunlit top-to-cool-bottom self-shading baked softly into RGB
			float shade = std::clamp(0.84f + 0.16f * (1.0f - (dy * 0.5f + 0.5f)), 0.80f, 1.0f);
			img->set_pixel(x, y, Color(shade, shade * 1.005f, std::min(1.0f, shade * 1.02f), a));
		}
	}
	return ImageTexture::create_from_image(img);
}

Ref<ImageTexture> MakeSoftBeamTexture(int sz = 64)
{
	Ref<Image> img = Image::create_empty(sz, sz, false, Image::FORMAT_RGBA8);
	float inv = 1.0f / static_cast<float>(sz - 1);
	for (int y = 0; y < sz; y++) {
		float v = static_cast<float>(y) * inv; // 0=origin, 1=far end
		float len_fade = SmoothStepF(0.0f, 0.07f, v) * std::pow(std::max(0.0f, 1.0f - v), 2.15f);
		for (int x = 0; x < sz; x++) {
			float u = static_cast<float>(x) * inv; // 0..1 across fan width
			float d = std::abs(u - 0.5f) * 2.0f;
			float side_fade = std::exp(-d * d * 4.5f) * (1.0f - SmoothStepF(0.62f, 1.0f, d));
			float a = std::clamp(len_fade * side_fade, 0.0f, 1.0f);
			img->set_pixel(x, y, Color(1.0f, 1.0f, 1.0f, a));
		}
	}
	return ImageTexture::create_from_image(img);
}

// Fast integer-masked periodic noise for 100% seamless procedural PBR textures
inline float PeriodicHash(int x, int y, int period, uint32_t seed)
{
	int wx = ((x % period) + period) % period;
	int wy = ((y % period) + period) % period;
	uint32_t h = static_cast<uint32_t>(wx) * 374761393u + static_cast<uint32_t>(wy) * 668265263u + seed * 1442695041u;
	h = (h ^ (h >> 13)) * 1274126177u;
	h = h ^ (h >> 16);
	return static_cast<float>(h & 0xFFFFu) / 65535.0f;
}

inline float PeriodicNoise(float u, float v, int period, uint32_t seed)
{
	float px = u * static_cast<float>(period);
	float py = v * static_cast<float>(period);
	int ix = static_cast<int>(std::floor(px));
	int iy = static_cast<int>(std::floor(py));
	float fx = px - static_cast<float>(ix);
	float fy = py - static_cast<float>(iy);
	fx = fx * fx * (3.0f - 2.0f * fx);
	fy = fy * fy * (3.0f - 2.0f * fy);
	float a = PeriodicHash(ix,     iy,     period, seed);
	float b = PeriodicHash(ix + 1, iy,     period, seed);
	float c = PeriodicHash(ix,     iy + 1, period, seed);
	float d = PeriodicHash(ix + 1, iy + 1, period, seed);
	return (a + (b - a) * fx) * (1.0f - fy) + (c + (d - c) * fx) * fy;
}

inline float PeriodicFbm(float u, float v, int base_period, int octaves, uint32_t seed)
{
	float sum = 0.0f;
	float norm = 0.0f;
	float amp = 1.0f;
	int p = base_period;
	for (int o = 0; o < octaves; o++) {
		sum += PeriodicNoise(u, v, p, seed + static_cast<uint32_t>(o) * 97u) * amp;
		norm += amp;
		amp *= 0.5f;
		p *= 2;
	}
	return (norm > 0.0f) ? (sum / norm) : 0.5f;
}

Ref<ImageTexture> MakeSeamlessDetailAtlas(int sz = 512)
{
	// R=grass blades/turf, G=asphalt/concrete aggregate grit, B=brick/stucco/stone grain, A=cumulus cloud density
	PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(sz) * sz * 4);
	uint8_t *ptr = bytes.ptrw();
	float inv = 1.0f / static_cast<float>(sz);
	for (int y = 0; y < sz; y++) {
		float v = static_cast<float>(y) * inv;
		for (int x = 0; x < sz; x++) {
			float u = static_cast<float>(x) * inv;
			float grass = PeriodicFbm(u, v, 8, 5, 11u) * 0.60f + PeriodicNoise(u * 2.0f, v * 0.5f, 32, 23u) * 0.40f;
			float agg_b = PeriodicFbm(u, v, 16, 4, 37u);
			float agg_s = PeriodicHash(x, y, sz, 53u);
			float asphalt = agg_b * 0.58f + agg_s * 0.42f;
			float stone = PeriodicFbm(u, v, 8, 5, 71u) * 0.72f + PeriodicNoise(u * 1.5f, v * 1.5f, 32, 89u) * 0.28f;
			// Warped soft cumulus cloud density shared across sky, terrain, water & buildings
			float wx = (PeriodicFbm(u, v, 4, 3, 101u) - 0.5f) * 0.09f;
			float wy = (PeriodicFbm(u, v, 4, 3, 131u) - 0.5f) * 0.09f;
			float cloud = PeriodicFbm(u + wx, v + wy, 4, 5, 163u);
			size_t o = (static_cast<size_t>(y) * sz + x) * 4;
			ptr[o + 0] = static_cast<uint8_t>(std::clamp(grass * 255.0f, 0.0f, 255.0f));
			ptr[o + 1] = static_cast<uint8_t>(std::clamp(asphalt * 255.0f, 0.0f, 255.0f));
			ptr[o + 2] = static_cast<uint8_t>(std::clamp(stone * 255.0f, 0.0f, 255.0f));
			ptr[o + 3] = static_cast<uint8_t>(std::clamp(cloud * 255.0f, 0.0f, 255.0f));
		}
	}
	Ref<Image> img = Image::create_from_data(sz, sz, false, Image::FORMAT_RGBA8, bytes);
	img->generate_mipmaps();
	return ImageTexture::create_from_image(img);
}

Ref<ImageTexture> MakeSeamlessWaterNormalMap(int sz = 512)
{
	std::vector<float> h(static_cast<size_t>(sz) * sz);
	float inv = 1.0f / static_cast<float>(sz);
	for (int y = 0; y < sz; y++) {
		float v = static_cast<float>(y) * inv;
		for (int x = 0; x < sz; x++) {
			float u = static_cast<float>(x) * inv;
			float w1 = PeriodicFbm(u, v, 4, 4, 211u);
			float w2 = PeriodicNoise(u + v * 0.5f, v - u * 0.5f, 16, 239u);
			float w3 = PeriodicNoise(u * 1.0f, v * 2.0f, 32, 263u);
			h[static_cast<size_t>(y) * sz + x] = w1 * 0.56f + w2 * 0.28f + w3 * 0.16f;
		}
	}
	PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(sz) * sz * 3);
	uint8_t *ptr = bytes.ptrw();
	const float strength = 6.2f;
	for (int y = 0; y < sz; y++) {
		int ym = (y + sz - 1) % sz;
		int yp = (y + 1) % sz;
		for (int x = 0; x < sz; x++) {
			int xm = (x + sz - 1) % sz;
			int xp = (x + 1) % sz;
			float dx = (h[static_cast<size_t>(y) * sz + xp] - h[static_cast<size_t>(y) * sz + xm]) * strength;
			float dy = (h[static_cast<size_t>(yp) * sz + x] - h[static_cast<size_t>(ym) * sz + x]) * strength;
			Vector3 n(-dx, -dy, 1.0f);
			n.normalize();
			size_t o = (static_cast<size_t>(y) * sz + x) * 3;
			ptr[o + 0] = static_cast<uint8_t>(std::clamp((n.x * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
			ptr[o + 1] = static_cast<uint8_t>(std::clamp((n.y * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
			ptr[o + 2] = static_cast<uint8_t>(std::clamp((n.z * 0.5f + 0.5f) * 255.0f, 0.0f, 255.0f));
		}
	}
	Ref<Image> img = Image::create_from_data(sz, sz, false, Image::FORMAT_RGB8, bytes);
	img->generate_mipmaps();
	return ImageTexture::create_from_image(img);
}

Ref<ImageTexture> MakeSeamlessFoamTexture(int sz = 256)
{
	// Cellular lacy seafoam web (bright bubble rims, clear dark water cells)
	constexpr int kCells = 12;
	std::vector<Vector2> pts(kCells * kCells);
	for (int cy = 0; cy < kCells; cy++) {
		for (int cx = 0; cx < kCells; cx++) {
			float rx = PeriodicHash(cx, cy, kCells, 307u);
			float ry = PeriodicHash(cx, cy, kCells, 353u);
			pts[static_cast<size_t>(cy) * kCells + cx] = Vector2((static_cast<float>(cx) + rx * 0.85f + 0.075f) / kCells,
				(static_cast<float>(cy) + ry * 0.85f + 0.075f) / kCells);
		}
	}
	PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(sz) * sz);
	uint8_t *ptr = bytes.ptrw();
	float inv = 1.0f / static_cast<float>(sz);
	for (int y = 0; y < sz; y++) {
		float v = static_cast<float>(y) * inv;
		int gy = static_cast<int>(v * kCells) % kCells;
		for (int x = 0; x < sz; x++) {
			float u = static_cast<float>(x) * inv;
			int gx = static_cast<int>(u * kCells) % kCells;
			float d1 = 99.0f, d2 = 99.0f;
			for (int oy = -1; oy <= 1; oy++) {
				for (int ox = -1; ox <= 1; ox++) {
					int nx = (gx + ox + kCells) % kCells;
					int ny = (gy + oy + kCells) % kCells;
					Vector2 q = pts[static_cast<size_t>(ny) * kCells + nx];
					float dx = u - q.x; if (dx > 0.5f) dx -= 1.0f; if (dx < -0.5f) dx += 1.0f;
					float dy = v - q.y; if (dy > 0.5f) dy -= 1.0f; if (dy < -0.5f) dy += 1.0f;
					float d = std::sqrt(dx * dx + dy * dy);
					if (d < d1) { d2 = d1; d1 = d; }
					else if (d < d2) { d2 = d; }
				}
			}
			float web = 1.0f - SmoothStepF(0.0f, 0.032f, d2 - d1);
			float brk = PeriodicFbm(u, v, 8, 3, 401u);
			float val = std::clamp(web * (0.55f + 0.65f * brk), 0.0f, 1.0f);
			ptr[static_cast<size_t>(y) * sz + x] = static_cast<uint8_t>(val * 255.0f);
		}
	}
	Ref<Image> img = Image::create_from_data(sz, sz, false, Image::FORMAT_L8, bytes);
	img->generate_mipmaps();
	return ImageTexture::create_from_image(img);
}

Ref<ArrayMesh> BuildBillboardQuadMesh()
{
	MeshData m;
	m.add_quad_facing(
		Vector3(-0.5f, -0.5f, 0.0f), Vector3( 0.5f, -0.5f, 0.0f),
		Vector3( 0.5f,  0.5f, 0.0f), Vector3(-0.5f,  0.5f, 0.0f),
		Vector3(0.0f, 0.0f, 1.0f), Color(1.0f, 1.0f, 1.0f, 1.0f),
		Vector2(0.0f, 1.0f), Vector2(1.0f, 1.0f), Vector2(1.0f, 0.0f), Vector2(0.0f, 0.0f));
	return m.build_mesh();
}

Ref<StandardMaterial3D> MakeSoftSmokeMaterial(const Ref<Texture2D> &smoke_tex)
{
	Ref<StandardMaterial3D> mat;
	mat.instantiate();
	mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	mat->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED);
	mat->set_billboard_mode(BaseMaterial3D::BILLBOARD_ENABLED);
	mat->set_flag(BaseMaterial3D::FLAG_BILLBOARD_KEEP_SCALE, true);
	mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	mat->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
	mat->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, smoke_tex);
	mat->set_render_priority(1);
	return mat;
}

void BuildWorldLifeResources(Node3D *life_root)
{
	if (life_root == nullptr) return;

	Ref<ImageTexture> smoke_tex = MakeSoftSmokeTexture(64);
	Ref<ImageTexture> glow_tex = MakeRadialGlowTexture(64);
	Ref<ImageTexture> beam_tex = MakeSoftBeamTexture(64);

	Ref<ArrayMesh> quad_mesh = BuildBillboardQuadMesh();
	Ref<ArrayMesh> beam_mesh;
	{ // Crossed horizontal+vertical fan quads pointing along -Z with smooth Gaussian UV falloff (zero cone edges!)
		MeshData m;
		Vector2 uv0(0.0f, 0.0f), uv1(1.0f, 0.0f), uv2(1.0f, 1.0f), uv3(0.0f, 1.0f);
		Color w(1.0f, 1.0f, 1.0f, 1.0f);
		// Horizontal XZ fan
		m.add_quad_facing(Vector3(-0.08f, 0.0f, 0.0f), Vector3(0.08f, 0.0f, 0.0f),
			Vector3(0.55f, 0.0f, -1.0f), Vector3(-0.55f, 0.0f, -1.0f), Vector3(0, 1, 0), w, uv0, uv1, uv2, uv3);
		// Vertical XY fan
		m.add_quad_facing(Vector3(0.0f, -0.06f, 0.0f), Vector3(0.0f, 0.06f, 0.0f),
			Vector3(0.0f, 0.42f, -1.0f), Vector3(0.0f, -0.42f, -1.0f), Vector3(1, 0, 0), w, uv0, uv1, uv2, uv3);
		beam_mesh = m.build_mesh();
	}
	Ref<ArrayMesh> wake_mesh;
	{ // V-shaped stern boat wake foam chevrons (extending toward +Z behind stern)
		MeshData m;
		for (int s : {-1, 1}) {
			float xf = static_cast<float>(s);
			Vector3 a0(xf * 0.08f, 0.0f, 0.0f);
			Vector3 b0(xf * 0.16f, 0.0f, 0.0f);
			Vector3 a1(xf * 0.34f, 0.0f, 0.85f);
			Vector3 b1(xf * 0.48f, 0.0f, 0.85f);
			m.add_quad_facing(a0, b0, b1, a1, Vector3(0, 1, 0), Color(0.95f, 0.98f, 1.0f, 0.62f));
			Vector3 c1(xf * 0.62f, 0.0f, 0.85f);
			m.add_quad_facing(b0, b0 + Vector3(xf * 0.05f, 0.0f, 0.0f), c1, b1, Vector3(0, 1, 0), Color(0.92f, 0.97f, 1.0f, 0.22f));
		}
		wake_mesh = m.build_mesh();
	}
	Ref<ArrayMesh> ripple_mesh;
	{ // Concentric circular water ripple ring for buoys
		MeshData m;
		constexpr int kSegs = 20;
		for (int i = 0; i < kSegs; i++) {
			float a0 = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(kSegs);
			float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(kSegs);
			Vector3 i0(std::cos(a0) * 0.82f, 0.0f, std::sin(a0) * 0.82f);
			Vector3 o0(std::cos(a0) * 1.00f, 0.0f, std::sin(a0) * 1.00f);
			Vector3 o1(std::cos(a1) * 1.00f, 0.0f, std::sin(a1) * 1.00f);
			Vector3 i1(std::cos(a1) * 0.82f, 0.0f, std::sin(a1) * 0.82f);
			m.add_quad_facing(i0, o0, o1, i1, Vector3(0, 1, 0), Color(0.92f, 0.97f, 1.0f, 0.56f));
		}
		ripple_mesh = m.build_mesh();
	}
	Ref<ArrayMesh> bird_body_mesh;
	{ // Sleek soaring gull body + fanned tail
		MeshData m;
		m.add_box(Vector3(0, 0, 0), Vector3(0.055f, 0.040f, 0.16f), Color(0.94f, 0.95f, 0.97f, 1.0f));
		m.add_prism_cone(Vector3(0, 0.008f, -0.09f), 0.025f, 0.006f, 0.05f, 6, Color(0.96f, 0.96f, 0.98f, 1.0f));
		m.add_quad_facing(Vector3(-0.035f, 0.0f, 0.07f), Vector3(0.035f, 0.0f, 0.07f), Vector3(0.058f, 0.0f, 0.16f), Vector3(-0.058f, 0.0f, 0.16f),
			Vector3(0, 1, 0), Color(0.86f, 0.88f, 0.92f, 1.0f));
		bird_body_mesh = m.build_mesh();
	}
	Ref<ArrayMesh> bird_wing_mesh;
	{ // Gull wing half extending +X (used twice per bird for crisp flapping strokes!)
		MeshData m;
		Vector3 r0(0.0f, 0.0f, -0.048f);
		Vector3 r1(0.0f, 0.0f,  0.040f);
		Vector3 m0(0.14f, 0.035f, -0.036f);
		Vector3 m1(0.14f, 0.035f,  0.038f);
		Vector3 t0(0.28f, 0.008f,  0.018f);
		Vector3 t1(0.26f, 0.008f,  0.068f);
		m.add_quad_facing(r0, m0, m1, r1, Vector3(0, 1, 0), Color(0.96f, 0.96f, 0.98f, 1.0f));
		m.add_quad_facing(m0, t0, t1, m1, Vector3(0, 1, 0), Color(0.32f, 0.36f, 0.42f, 1.0f));
		bird_wing_mesh = m.build_mesh();
	}
	Ref<ArrayMesh> petal_mesh;
	{ // Delicate rounded 6-sided curved leaf / cherry-blossom petal (~0.58x smaller, softer silhouette)
		MeshData m;
		Vector3 c(0.0f, 0.005f, 0.0f);
		static constexpr float kPx[6] = { -0.044f, -0.018f,  0.022f,  0.045f,  0.020f, -0.019f };
		static constexpr float kPy[6] = {  0.000f,  0.007f,  0.008f,  0.002f,  0.006f,  0.007f };
		static constexpr float kPz[6] = {  0.000f, -0.023f, -0.021f,  0.000f,  0.021f,  0.022f };
		for (int i = 0; i < 6; i++) {
			int j = (i + 1) % 6;
			m.add_tri_facing(c, Vector3(kPx[i], kPy[i], kPz[i]), Vector3(kPx[j], kPy[j], kPz[j]),
				Vector3(0, 1, 0), Color(1.0f, 1.0f, 1.0f, 1.0f));
		}
		petal_mesh = m.build_mesh();
	}
	Ref<ArrayMesh> crop_mesh;
	{ // Organic broken clusters of tapered wheat/crop tufts aligned to exact shader ridge pitch (0.2118 along Z)
		MeshData m;
		static constexpr float kRowZ[4] = { -0.3177f, -0.1059f, 0.1059f, 0.3177f };
		static constexpr int kRowCount[4] = { 3, 5, 5, 3 }; // tighter outer rows keep 19.3-deg rotated tiles strictly inside tile bounds
		Color bot_col(0.42f, 0.38f, 0.30f, 1.0f);
		Color top_col(0.86f, 0.84f, 0.76f, 1.0f);
		auto add_tuft_clump = [&](float cx, float cz, float h_mul, float w_sc, float yaw) {
			// 3 intersecting tapered blades angled outward slightly for lush organic silhouette from any angle
			for (int b = 0; b < 3; b++) {
				float ang = yaw + static_cast<float>(b) * (kPi / 3.0f);
				float dx = std::cos(ang) * 0.048f * w_sc;
				float dz = std::sin(ang) * 0.048f * w_sc;
				float lean_x = -std::sin(ang) * 0.020f * w_sc;
				float lean_z =  std::cos(ang) * 0.020f * w_sc;
				float bh = h_mul * (b == 1 ? 1.05f : (b == 0 ? 0.90f : 0.97f));
				Vector3 bl(cx - dx, -0.08f, cz - dz);
				Vector3 br(cx + dx, -0.08f, cz + dz);
				Vector3 tip(cx + lean_x, bh, cz + lean_z);
				Vector3 n = (tip - bl).cross(br - bl);
				if (n.length_squared() < 1e-6f) n = Vector3(0.0f, 0.0f, 1.0f);
				else n.normalize();
				// Split vertically once? Single crisp tapered triangular blade + darker base edge reads cleanly at distance & close-up
				m.add_tri_facing(bl, br, tip, n, bot_col.lerp(top_col, 0.68f));
			}
			// Tiny fuller secondary stalk tuft offset slightly for broken clumpy organic texture
			float sdx = std::cos(yaw + 0.8f) * 0.028f * w_sc;
			float sdz = std::sin(yaw + 0.8f) * 0.028f * w_sc;
			Vector3 p0(cx + sdx - 0.026f * w_sc, -0.08f, cz + sdz);
			Vector3 p1(cx + sdx + 0.026f * w_sc, -0.08f, cz + sdz);
			Vector3 pt(cx + sdx * 1.3f, h_mul * 0.72f, cz + sdz * 1.3f);
			m.add_tri_facing(p0, p1, pt, Vector3(0.0f, 0.3f, 0.95f), bot_col.lerp(top_col, 0.35f));
		};
		for (int r = 0; r < 4; r++) {
			int cnt = kRowCount[r];
			float span = (cnt == 3) ? 0.36f : 0.60f;
			for (int i = 0; i < cnt; i++) {
				uint32_t h = HashTileCoord(r * 13 + i, i * 29 + r, 4391u);
				float fx = -span * 0.5f + span * (static_cast<float>(i) / static_cast<float>(cnt - 1));
				float jx = (((h & 15u) / 15.0f) - 0.5f) * 0.042f;
				float jz = ((((h >> 4) & 15u) / 15.0f) - 0.5f) * 0.024f;
			float hm = 0.78f + (((h >> 8) & 15u) / 15.0f) * 0.30f;
			float ws = 0.96f + (((h >> 12) & 15u) / 15.0f) * 0.30f;
			float yw = static_cast<float>((h >> 16) & 63u) * 0.1f;
			add_tuft_clump(fx + jx, kRowZ[r] + jz, hm, ws, yw);
			}
		}
		crop_mesh = m.build_mesh();
	}

	Ref<StandardMaterial3D> smoke_mat = MakeSoftSmokeMaterial(smoke_tex);

	Ref<StandardMaterial3D> mist_mat = MakeSoftSmokeMaterial(smoke_tex);
	mist_mat->set_render_priority(2);

	Ref<StandardMaterial3D> glow_mat;
	glow_mat.instantiate();
	glow_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	glow_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	glow_mat->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED);
	glow_mat->set_blend_mode(BaseMaterial3D::BLEND_MODE_ADD);
	glow_mat->set_billboard_mode(BaseMaterial3D::BILLBOARD_ENABLED);
	glow_mat->set_flag(BaseMaterial3D::FLAG_BILLBOARD_KEEP_SCALE, true);
	glow_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	glow_mat->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
	glow_mat->set_flag(BaseMaterial3D::FLAG_DISABLE_FOG, true);
	glow_mat->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, glow_tex);
	glow_mat->set_render_priority(3);

	Ref<StandardMaterial3D> beam_mat;
	beam_mat.instantiate();
	beam_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	beam_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	beam_mat->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED);
	beam_mat->set_blend_mode(BaseMaterial3D::BLEND_MODE_ADD);
	beam_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	beam_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	beam_mat->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
	beam_mat->set_flag(BaseMaterial3D::FLAG_DISABLE_FOG, true);
	beam_mat->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, beam_tex);
	beam_mat->set_render_priority(3);

	Ref<StandardMaterial3D> wake_mat;
	wake_mat.instantiate();
	wake_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	wake_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	wake_mat->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED);
	wake_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	wake_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	wake_mat->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
	wake_mat->set_render_priority(0);

	Ref<StandardMaterial3D> cloud_mat = MakeSoftSmokeMaterial(smoke_tex);
	cloud_mat->set_flag(BaseMaterial3D::FLAG_DISABLE_FOG, true);
	cloud_mat->set_render_priority(0);

	Ref<StandardMaterial3D> bird_mat;
	bird_mat.instantiate();
	bird_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_PER_PIXEL);
	bird_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	bird_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);

	Ref<StandardMaterial3D> snow_mat = MakeSoftSmokeMaterial(glow_tex);
	snow_mat->set_flag(BaseMaterial3D::FLAG_DISABLE_FOG, true);
	snow_mat->set_render_priority(2);

	Ref<StandardMaterial3D> petal_mat;
	petal_mat.instantiate();
	petal_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	petal_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	petal_mat->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED);
	petal_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	petal_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	petal_mat->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
	petal_mat->set_flag(BaseMaterial3D::FLAG_DISABLE_FOG, true);
	petal_mat->set_render_priority(2);

	Ref<StandardMaterial3D> crop_mat;
	crop_mat.instantiate();
	crop_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_PER_PIXEL);
	crop_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	crop_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	crop_mat->set_roughness(0.88f);
	crop_mat->set_specular(0.24f);

	auto make_life_mm = [&](const char *name, const Ref<ArrayMesh> &mesh, const Ref<StandardMaterial3D> &mat, int cap, bool cast_shadows) {
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(true);
		mm->set_use_custom_data(false);
		mm->set_mesh(mesh);
		mm->set_instance_count(cap);
		mm->set_visible_instance_count(0);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_name(name);
		inst->set_multimesh(mm);
		inst->set_material_override(mat);
		inst->set_layer_mask(1u); // Strict Layer 1 surface only — never bleed into Layer 2 MetroPreviewVP!
		inst->set_cast_shadows_setting(cast_shadows ? GeometryInstance3D::SHADOW_CASTING_SETTING_ON : GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
		life_root->add_child(inst);
	};

	make_life_mm("LifeSmoke", quad_mesh, smoke_mat, 768, false);
	make_life_mm("LifeWaterfallMist", quad_mesh, mist_mat, 256, false);
	make_life_mm("LifeGlows", quad_mesh, glow_mat, 384, false);
	make_life_mm("LifeBeams", beam_mesh, beam_mat, 128, false);
	make_life_mm("LifeWakes", wake_mesh, wake_mat, 160, false);
	make_life_mm("LifeRipples", ripple_mesh, wake_mat, 192, false);
	make_life_mm("LifeBirdBodies", bird_body_mesh, bird_mat, 48, true);
	make_life_mm("LifeBirdWings", bird_wing_mesh, bird_mat, 96, true);
	make_life_mm("LifeClouds", quad_mesh, cloud_mat, 40, false);
	make_life_mm("LifeSnow", quad_mesh, snow_mat, 320, false);
	make_life_mm("LifeAmbientSeason", petal_mesh, petal_mat, 140, false);
	make_life_mm("LifeCrops", crop_mesh, crop_mat, 1024, false);
}

void RecordChunkLifeAnchors(ChunkLifeAnchors &anchors, int tx, int ty, const Godot3DTileData &td, const Vector3 &tc)
{
	uint32_t rnd = HashTileCoord(tx, ty, 313u);
	float ph = static_cast<float>(rnd & 1023u) / 1024.0f;

	if (td.tile_class == Godot3DTileClass::Industry && td.construction_stage >= 3) {
		uint16_t it = td.extra_id;
		uint8_t gfx = td.variant;
		if (it == 1 && gfx == 7) { // Power Station hyperbolic cooling tower soft steam plume
			anchors.smokes.push_back({tc + Vector3(0.0f, 1.16f, 0.0f), 0.24f, 2.35f, 0.19f, 0.42f, Color(0.96f, 0.97f, 0.99f, 1.0f), ph, 7});
		} else if (it == 1 && gfx == 8) { // Power Station twin red/white smokestacks
			anchors.smokes.push_back({tc + Vector3(-0.22f, 1.40f, -0.24f), 0.12f, 2.10f, 0.23f, 0.38f, Color(0.54f, 0.56f, 0.60f, 1.0f), ph, 6});
			anchors.smokes.push_back({tc + Vector3( 0.22f, 1.40f, -0.24f), 0.12f, 2.10f, 0.23f, 0.38f, Color(0.58f, 0.60f, 0.64f, 1.0f), ph + 0.37f, 6});
		} else if (it == 0 && gfx == 2) { // Coal Mine winding house brick chimney
			anchors.smokes.push_back({tc + Vector3(0.30f, 0.90f, -0.26f), 0.09f, 1.45f, 0.24f, 0.38f, Color(0.40f, 0.41f, 0.44f, 1.0f), ph, 5});
		} else if (it == 2 && gfx == 11) { // Sawmill cyclone sawdust/steam vent
			anchors.smokes.push_back({tc + Vector3(0.28f, 0.96f, -0.24f), 0.085f, 1.05f, 0.26f, 0.34f, Color(0.94f, 0.92f, 0.86f, 1.0f), ph, 4});
		} else if (it == 2 && gfx == 12) { // Sawmill kiln twin steam vents
			anchors.smokes.push_back({tc + Vector3(-0.20f, 0.74f, -0.06f), 0.07f, 0.90f, 0.28f, 0.32f, Color(0.95f, 0.96f, 0.97f, 1.0f), ph, 3});
			anchors.smokes.push_back({tc + Vector3( 0.04f, 0.74f, -0.06f), 0.07f, 0.90f, 0.28f, 0.32f, Color(0.95f, 0.96f, 0.97f, 1.0f), ph + 0.45f, 3});
		} else if (it == 4 && gfx == 22) { // Oil Refinery flare stack soft flame glow + wisps
			Vector3 fl = tc + Vector3(0.08f, 1.48f, 0.12f);
			anchors.glows.push_back({fl, 0.28f, Color(1.0f, 0.56f, 0.16f, 0.42f), ph, 0});
			anchors.smokes.push_back({fl + Vector3(0, 0.10f, 0), 0.08f, 1.25f, 0.32f, 0.30f, Color(0.32f, 0.31f, 0.33f, 1.0f), ph, 4});
		} else if (it == 5 && gfx == 28) { // Offshore Oil Rig flare boom
			Vector3 fl = tc + Vector3(0.60f, 1.04f, 0.58f);
			anchors.glows.push_back({fl, 0.26f, Color(1.0f, 0.54f, 0.14f, 0.40f), ph, 0});
			anchors.smokes.push_back({fl + Vector3(0, 0.10f, 0), 0.075f, 1.15f, 0.32f, 0.28f, Color(0.34f, 0.34f, 0.36f, 1.0f), ph, 4});
		} else if ((it == 6 && gfx == 40) || (it == 23 && gfx == 122)) { // Factory boiler stack
			anchors.smokes.push_back({tc + Vector3(0.24f, 1.09f, -0.22f), 0.10f, 1.65f, 0.23f, 0.38f, Color(0.60f, 0.62f, 0.65f, 1.0f), ph, 5});
		} else if (it == 8 && gfx == 52) { // Steel Mill blast furnace glow + heat steam
			anchors.glows.push_back({tc + Vector3(0.0f, 0.20f, 0.43f), 0.24f, Color(1.0f, 0.44f, 0.10f, 0.30f), ph, 0});
			anchors.smokes.push_back({tc + Vector3(0.0f, 1.28f, 0.0f), 0.135f, 1.75f, 0.22f, 0.38f, Color(0.70f, 0.66f, 0.62f, 1.0f), ph, 5});
		} else if (it == 8 && gfx == 53) { // Steel Mill Cowper stove stack
			anchors.smokes.push_back({tc + Vector3(0.24f, 1.17f, 0.28f), 0.10f, 1.75f, 0.23f, 0.38f, Color(0.50f, 0.50f, 0.53f, 1.0f), ph, 5});
		} else if (it == 10 && gfx == 49) { // Copper Ore Mine smelter stack
			anchors.smokes.push_back({tc + Vector3(0.24f, 0.98f, -0.22f), 0.09f, 1.50f, 0.24f, 0.36f, Color(0.64f, 0.64f, 0.62f, 1.0f), ph, 5});
		} else if (it == 13 && gfx == 62) { // Food Processing clean steam stack
			anchors.smokes.push_back({tc + Vector3(0.28f, 0.94f, -0.24f), 0.085f, 1.25f, 0.25f, 0.36f, Color(0.96f, 0.97f, 0.98f, 1.0f), ph, 4});
		} else if (it == 14 && (gfx == 64 || gfx == 65)) { // Paper Mill tall concrete chimney
			anchors.smokes.push_back({tc + Vector3(0.26f, 1.20f, -0.22f), 0.12f, 1.85f, 0.21f, 0.40f, Color(0.92f, 0.93f, 0.95f, 1.0f), ph, 6});
		} else if (it == 27 || it == 31 || it == 33) { // Toyland factory cheerful steam
			anchors.smokes.push_back({tc + Vector3(0.22f, 1.00f, -0.20f), 0.09f, 1.15f, 0.25f, 0.36f, Color(0.98f, 0.96f, 0.99f, 1.0f), ph, 4});
		}
	} else if (td.tile_class == Godot3DTileClass::Depot && td.water_kind != 3 && td.variant == 0 && td.rail_type < 2) {
		Vector3 fdir = DiagDirToVec3(td.dir);
		Vector3 side = fdir.cross(Vector3(0, 1, 0)).normalized();
		Vector3 chim_top = tc - fdir * 0.26f + side * 0.20f + Vector3(0, 1.07f, 0);
		anchors.smokes.push_back({chim_top, 0.055f, 0.85f, 0.28f, 0.28f, Color(0.78f, 0.80f, 0.84f, 1.0f), ph, 3});
	} else if (td.tile_class == Godot3DTileClass::Station && td.station_kind == Godot3DStationKind::Buoy) {
		Vector3 wp(tc.x, tc.y + kWaterSurfaceOffset + 0.015f, tc.z);
		anchors.ripples.push_back({wp, ph});
		anchors.glows.push_back({tc + Vector3(0, kWaterSurfaceOffset + 0.34f, 0), 0.16f, Color(1.0f, 0.84f, 0.24f, 0.38f), ph, 3});
	} else if (td.tile_class == Godot3DTileClass::Object) {
		if (td.extra_id == 0) { // Transmitter aviation red strobe beacon
			anchors.glows.push_back({tc + Vector3(0, 1.69f, 0), 0.22f, Color(1.0f, 0.16f, 0.10f, 0.62f), ph, 1});
		} else if (td.extra_id == 1) { // Lighthouse sweeping beams + warm Fresnel glow
			anchors.glows.push_back({tc + Vector3(0, 1.16f, 0), 0.24f, Color(1.0f, 0.90f, 0.42f, 0.42f), ph, 4});
		}
	}

	// Waterfall spray mist anchor at downstream base of sloped flowing water tiles
	if (td.tile_class == Godot3DTileClass::Water && td.water_kind != 2) {
		uint8_t min_wh = std::min({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
		uint8_t max_wh = std::max({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
		if (max_wh > min_wh) {
			Vector3 wn;
			Vector2 wf;
			ComputeWaterTileNormalAndFlow(td, wn, wf);
			Vector3 fdir(wf.x, 0.0f, wf.y);
			if (fdir.length_squared() > 1e-4f) fdir.normalize();
			float drop = static_cast<float>(max_wh - min_wh) * OpenTTDWorld3D::HEIGHT_SCALE;
			float base_y = static_cast<float>(min_wh) * OpenTTDWorld3D::HEIGHT_SCALE + kWaterSurfaceOffset + 0.08f;
			Vector3 mp = Vector3(tc.x, base_y, tc.z) + fdir * 0.34f;
			anchors.waterfall_mists.push_back({mp, fdir, drop, ph});
		}
	}

	// Sparse bird circling anchor candidates (coasts, open water, forests, parks)
	if ((rnd & 31u) == 0 && anchors.bird_spots.size() < 4) {
		if (td.tile_class == Godot3DTileClass::Coast || td.tile_class == Godot3DTileClass::Water ||
		    (td.tile_class == Godot3DTileClass::Trees && td.tree_count >= 2)) {
			anchors.bird_spots.push_back(tc);
		}
	}

	// Physical 3D growing farm crop rows on unbuilt farm field tiles (skip bare plowed soil variant == 2)
	// Align exactly onto terrain shader's sunlit furrow ridges:
	//   coord = (v_detail < 0.4) ? (wp.x + wp.y * 0.35) : (wp.y - wp.x * 0.35), sin(coord * 28.0) == +1
	if (td.tile_class == Godot3DTileClass::Clear && td.ground_kind == 3) {
		uint8_t fv = static_cast<uint8_t>(td.ground_density % 5);
		if (fv != 2) {
			float hn = static_cast<float>(td.corner_n) * OpenTTDWorld3D::HEIGHT_SCALE;
			float hw = static_cast<float>(td.corner_w) * OpenTTDWorld3D::HEIGHT_SCALE;
			float he = static_cast<float>(td.corner_e) * OpenTTDWorld3D::HEIGHT_SCALE;
			float hs = static_cast<float>(td.corner_s) * OpenTTDWorld3D::HEIGHT_SCALE;
			float dh_dx = ((hw - hn) + (hs - he)) * 0.5f;
			float dh_dz = ((he - hn) + (hs - hw)) * 0.5f;
			Vector3 cnorm = Vector3(-dh_dx, 1.0f, -dh_dz).normalized();

			bool first_orient = (fv < 2); // v_detail = fv * 0.25 -> < 0.4 iff fv == 0 || fv == 1
			float c_val = first_orient ? (tc.x + tc.z * 0.35f) : (tc.z - tc.x * 0.35f);
			// Rows sit at half-period offsets (±0.1059) from tile center, so match coord*(28) - 3*pi/2 == 0 (mod 2pi)
			float phase_err = std::remainder((c_val * 28.0f) - (1.5f * kPi), 2.0f * kPi);
			float coord_shift = -phase_err / 28.0f;
			Vector3 grad_c = first_orient ? Vector3(1.0f, 0.0f, 0.35f) : Vector3(-0.35f, 0.0f, 1.0f);
			Vector3 shift = grad_c * (coord_shift / 1.1225f);
			float sx = tc.x + shift.x;
			float sz = tc.z + shift.z;
			float cu = std::clamp(sx - static_cast<float>(tx), 0.1f, 0.9f);
			float cv = std::clamp(sz - static_cast<float>(ty), 0.1f, 0.9f);
			float cy = TerrainSurfaceHeight(td, cu, cv, false) - 0.012f;
			anchors.crops.push_back({Vector3(sx, cy, sz), cnorm, fv, ph});
		}
	}

	// Store compact per-tile height/built/water grid & rural wildlife anchor candidates (filtered >=3 tiles from built tiles later)
	{
		constexpr int CS = OpenTTDWorld3D::CHUNK_SIZE;
		int cx = tx / CS;
		int cy = ty / CS;
		int lx = tx - cx * CS;
		int ly = ty - cy * CS;
		if (lx >= 0 && ly >= 0 && lx < CS && ly < CS) {
			float hn = static_cast<float>(td.corner_n) * OpenTTDWorld3D::HEIGHT_SCALE;
			float hw = static_cast<float>(td.corner_w) * OpenTTDWorld3D::HEIGHT_SCALE;
			float he = static_cast<float>(td.corner_e) * OpenTTDWorld3D::HEIGHT_SCALE;
			float hs = static_cast<float>(td.corner_s) * OpenTTDWorld3D::HEIGHT_SCALE;
			bool built = td.bridge_above || td.has_road || td.has_tram || (td.rail_bits != 0) || IsSquarePlazaTile(td);
			if (td.tile_class != Godot3DTileClass::Clear &&
			    td.tile_class != Godot3DTileClass::Trees &&
			    td.tile_class != Godot3DTileClass::Water &&
			    td.tile_class != Godot3DTileClass::Coast &&
			    td.tile_class != Godot3DTileClass::Void) {
				built = true;
			}
			bool flat_water = (!built && td.tile_class == Godot3DTileClass::Water && td.water_kind != 2 &&
			                   td.corner_n == td.corner_w && td.corner_n == td.corner_e && td.corner_n == td.corner_s);
			WildlifeTileHeights &th = anchors.wl_tiles[static_cast<size_t>(ly) * CS + lx];
			th = {hn, hw, he, hs, 1u, static_cast<uint8_t>(built ? 1u : 0u), static_cast<uint8_t>(flat_water ? 1u : 0u)};

			if (!built) {
				uint8_t min_h = std::min({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
				uint8_t max_h = std::max({td.corner_n, td.corner_w, td.corner_e, td.corner_s});
				int h_span = static_cast<int>(max_h) - static_cast<int>(min_h);
				float avg_h = (hn + hw + he + hs) * 0.25f;
				float dh_dx = ((hw - hn) + (hs - he)) * 0.5f;
				float dh_dz = ((he - hn) + (hs - hw)) * 0.5f;
				Vector3 nrm = Vector3(-dh_dx, 1.0f, -dh_dz).normalized();
				float surf_y = TerrainSurfaceHeight(td, 0.5f, 0.5f, false);
				uint32_t wseed = HashTileCoord(tx, ty, 7919u);

				if (td.tile_class == Godot3DTileClass::Clear) {
					if (h_span <= 1) {
						if (td.ground_kind == 4) {
							anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, WILDLIFE_HAB_SNOW, wseed});
						} else if (td.ground_kind == 5) {
							anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, WILDLIFE_HAB_DESERT, wseed});
						} else if (td.ground_kind == 0 || td.ground_kind == 1) {
							anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, WILDLIFE_HAB_MEADOW, wseed});
						}
					}
					if (avg_h >= 2.2f * OpenTTDWorld3D::HEIGHT_SCALE && (td.ground_kind == 0 || td.ground_kind == 1 || td.ground_kind == 2 || td.ground_kind == 4) && (wseed & 3u) == 0) {
						anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, WILDLIFE_HAB_RIDGE, wseed ^ 0x5A31u});
					}
				} else if (td.tile_class == Godot3DTileClass::Trees) {
					if (h_span <= 1) {
						uint8_t hab = (td.ground_kind == 4) ? WILDLIFE_HAB_SNOW : WILDLIFE_HAB_FOREST;
						anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, hab, wseed});
						if (td.ground_kind == 4) {
							anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, WILDLIFE_HAB_FOREST, wseed ^ 0x1337u});
						}
					}
					if (avg_h >= 1.8f * OpenTTDWorld3D::HEIGHT_SCALE && (wseed & 3u) == 0) {
						anchors.wl_candidates.push_back({Vector3(tc.x, surf_y, tc.z), nrm, tx, ty, WILDLIFE_HAB_RIDGE, wseed ^ 0x5A31u});
					}
				} else if (flat_water) {
					float water_y = hn + kWaterSurfaceOffset;
					uint8_t hab = (td.water_class == 0) ? WILDLIFE_HAB_DEEP_SEA : WILDLIFE_HAB_CALM_WTR;
					anchors.wl_candidates.push_back({Vector3(tc.x, water_y, tc.z), Vector3(0.0f, 1.0f, 0.0f), tx, ty, hab, wseed});
				}
			}
		}
	}
}

void UpdateWorldLife(Node3D *owner, uint64_t inst_id, const Vector3 &cam_target, float cam_dist, bool underground_enabled, double delta)
{
	WorldLifeState &st = GetWorldLifeState(inst_id);
	st.time += std::clamp(delta, 0.0, 0.1);
	double t = st.time;

	Node3D *life_root = Object::cast_to<Node3D>(owner->get_node_or_null("WorldLifeRoot"));
	if (life_root == nullptr) {
		life_root = memnew(Node3D);
		life_root->set_name("WorldLifeRoot");
		owner->add_child(life_root);
		BuildWorldLifeResources(life_root);
	}
	life_root->set_visible(!underground_enabled);
	if (underground_enabled) return;

	MultiMeshInstance3D *mm_smoke = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeSmoke"));
	MultiMeshInstance3D *mm_mist = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeWaterfallMist"));
	MultiMeshInstance3D *mm_glows = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeGlows"));
	MultiMeshInstance3D *mm_beams = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeBeams"));
	MultiMeshInstance3D *mm_wakes = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeWakes"));
	MultiMeshInstance3D *mm_ripples = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeRipples"));
	MultiMeshInstance3D *mm_bird_b = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeBirdBodies"));
	MultiMeshInstance3D *mm_bird_w = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeBirdWings"));
	MultiMeshInstance3D *mm_clouds = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeClouds"));
	MultiMeshInstance3D *mm_snow = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeSnow"));
	MultiMeshInstance3D *mm_season_amb = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeAmbientSeason"));
	MultiMeshInstance3D *mm_crops = Object::cast_to<MultiMeshInstance3D>(life_root->get_node_or_null("LifeCrops"));

	const SeasonWeights sw = st.season;
	const float cold_steam_diam = 1.0f + 0.16f * sw.winter;
	const float cold_steam_alpha = 1.0f + 0.30f * sw.winter;

	if (!st.clouds_init) {
		st.clouds_init = true;
		st.clouds.reserve(28);
		for (int i = 0; i < 28; i++) {
			uint32_t h = HashTileCoord(i, i * 17 + 5, 901u);
			CloudSeed cs;
			cs.angle = (2.0f * kPi * static_cast<float>(i)) / 28.0f + ((h & 15) / 15.0f - 0.5f) * 0.14f;
			cs.radius = 48.0f + static_cast<float>((h >> 4) & 63) * 0.95f;
			cs.height = 14.0f + static_cast<float>((h >> 10) & 31) * 0.42f;
			float sc = 0.78f + static_cast<float>((h >> 15) & 15) * 0.08f;
			cs.scale_x = 9.0f * sc;
			cs.scale_y = 3.2f * sc;
			cs.scale_z = 9.0f * sc;
			cs.drift_speed = 0.008f + static_cast<float>((h >> 19) & 15) * 0.0012f;
			cs.alpha = 0.16f + static_cast<float>((h >> 23) & 15) * 0.008f;
			st.clouds.push_back(cs);
		}
	}

	float max_r = std::clamp(cam_dist + 44.0f, 52.0f, 118.0f);
	float max_r_sq = max_r * max_r;
	// Consistent gentle breeze drifting +X / +Z across smoke & clouds
	const Vector3 wind(0.56f, 0.0f, 0.24f);

	std::vector<std::pair<Transform3D, Color>> out_smoke, out_mist, out_glows, out_beams, out_wakes, out_ripples, out_bird_b, out_bird_w, out_clouds;
	std::vector<std::pair<Transform3D, Color>> out_snow, out_amb_season, out_crops;
	out_smoke.reserve(512);
	out_mist.reserve(192);
	out_glows.reserve(192);
	out_beams.reserve(64);
	out_wakes.reserve(96);
	out_ripples.reserve(128);
	out_bird_b.reserve(40);
	out_bird_w.reserve(80);
	out_clouds.reserve(32);
	out_snow.reserve(320);
	out_amb_season.reserve(140);
	out_crops.reserve(512);

	struct CropCand {
		const CropAnchor *anchor;
		float dist_sq;
	};
	std::vector<CropCand> crop_cands;
	if (sw.crop_growth > 0.04f) {
		crop_cands.reserve(1024);
	}

	std::vector<Vector3> bird_pool;
	bird_pool.reserve(64);

	auto dxz_sq = [](const Vector3 &a, const Vector3 &b) {
		float dx = a.x - b.x, dz = a.z - b.z;
		return dx * dx + dz * dz;
	};

	// Gather chunk anchors near camera
	int smoke_emitters_done = 0;
	for (const auto &kv : st.chunk_anchors) {
		const ChunkLifeAnchors &ca = kv.second;
		for (const SmokeEmitter &em : ca.smokes) {
			if (smoke_emitters_done >= 64 || out_smoke.size() >= 600) break;
			if (dxz_sq(em.pos, cam_target) > max_r_sq) continue;
			smoke_emitters_done++;
			int cnt = static_cast<int>(em.count);
			for (int i = 0; i < cnt; i++) {
				float raw = static_cast<float>(t * em.speed + em.phase + static_cast<float>(i) / static_cast<float>(cnt));
				float age = raw - std::floor(raw);
				float swirl_x = std::sin(age * 6.28318f + em.phase * 11.0f + i * 1.4f) * (0.09f + age * 0.20f);
				float swirl_z = std::cos(age * 5.20f + em.phase * 7.0f + i * 0.9f) * (0.09f + age * 0.18f);
				Vector3 p = em.pos + wind * (std::pow(age, 1.32f) * em.height * 0.92f) + Vector3(swirl_x, em.height * std::pow(age, 0.86f), swirl_z);
				float diam = em.radius * (1.25f + age * 5.10f) * cold_steam_diam;
				float fade_in = std::min(1.0f, age / 0.12f);
				float fade_out = std::pow(std::max(0.0f, 1.0f - age), 1.35f);
				float a = std::min(0.78f, em.alpha * fade_in * fade_out * cold_steam_alpha);
				if (a < 0.012f) continue;
				Basis b = Basis().scaled(Vector3(diam, diam * (0.90f + age * 0.25f), diam));
				out_smoke.emplace_back(Transform3D(b, p), Color(em.color.r, em.color.g, em.color.b, a));
			}
		}

		for (const GlowAnchor &gl : ca.glows) {
			if (out_glows.size() >= 340) break;
			float d2 = dxz_sq(gl.pos, cam_target);
			if (d2 > max_r_sq) continue;
			float dist_fade = std::clamp(1.0f - std::sqrt(d2) / max_r, 0.0f, 1.0f);
			if (gl.mode == 0) { // Flickering flare / blast furnace (soft radial Gaussian billboard)
				float flick = 0.80f + 0.20f * static_cast<float>(std::sin(t * 11.3 + gl.phase * 17.0) * 0.6 + std::sin(t * 23.1 + gl.phase * 9.0) * 0.4);
				float diam = gl.radius * 2.0f * (0.90f + flick * 0.20f);
				out_glows.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam * 1.15f, diam)), gl.pos),
					Color(gl.color.r, gl.color.g, gl.color.b, gl.color.a * flick * dist_fade));
			} else if (gl.mode == 1) { // Sharp aviation red strobe
				float cyc = static_cast<float>(std::fmod(t * 0.85 + gl.phase, 1.0));
				float pulse = (cyc < 0.14f) ? (1.0f - cyc / 0.14f) : ((cyc > 0.20f && cyc < 0.28f) ? 0.65f * (1.0f - (cyc - 0.20f) / 0.08f) : 0.05f);
				float diam = gl.radius * 2.0f * (0.70f + pulse * 0.70f);
				out_glows.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam, diam)), gl.pos),
					Color(gl.color.r, gl.color.g, gl.color.b, gl.color.a * pulse * dist_fade));
			} else if (gl.mode == 3) { // Buoy amber maritime blink
				float cyc = static_cast<float>(std::fmod(t * 0.62 + gl.phase, 1.0));
				float pulse = (cyc < 0.22f) ? std::sin(cyc / 0.22f * kPi) : 0.06f;
				float diam = gl.radius * 2.0f * (0.72f + pulse * 0.55f);
				out_glows.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam, diam)), gl.pos),
					Color(gl.color.r, gl.color.g, gl.color.b, gl.color.a * pulse * dist_fade));
			} else if (gl.mode == 4) { // Lighthouse Fresnel lantern + twin sweeping feathered beams
				float diam = gl.radius * 2.0f;
				out_glows.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam, diam)), gl.pos),
					Color(gl.color.r, gl.color.g, gl.color.b, gl.color.a * dist_fade));
				if (out_beams.size() + 2 <= 120) {
					float sweep = static_cast<float>(t * 1.15 + gl.phase * 6.28318);
					for (int b_i = 0; b_i < 2; b_i++) {
						Basis bb = Basis(Vector3(0, 1, 0), sweep + b_i * kPi) * Basis(Vector3(1, 0, 0), -0.05f);
						bb = bb.scaled(Vector3(1.15f, 1.05f, 3.85f));
						out_beams.emplace_back(Transform3D(bb, gl.pos), Color(1.0f, 0.93f, 0.58f, 0.22f * dist_fade));
					}
				}
			}
		}

		for (const WaterRippleAnchor &wr : ca.ripples) {
			if (out_ripples.size() >= 110) break;
			if (dxz_sq(wr.pos, cam_target) > max_r_sq) continue;
			for (int k = 0; k < 2; k++) {
				float raw = static_cast<float>(t * 0.42 + wr.phase + k * 0.5f);
				float age = raw - std::floor(raw);
				float rad = 0.16f + age * 0.48f;
				float a = 0.42f * std::sin(age * kPi) * (1.0f - age * 0.4f);
				out_ripples.emplace_back(Transform3D(Basis().scaled(Vector3(rad, 1.0f, rad)), wr.pos),
					Color(0.90f, 0.97f, 1.0f, a));
			}
		}

		for (const WaterfallMistAnchor &wm : ca.waterfall_mists) {
			if (out_mist.size() + 3 > 220) break;
			if (dxz_sq(wm.pos, cam_target) > max_r_sq) continue;
			float sc_drop = std::clamp(wm.drop / 0.35f, 0.75f, 1.55f);
			for (int k = 0; k < 3; k++) {
				float raw = static_cast<float>(t * 0.48 + wm.phase + k * 0.333f);
				float age = raw - std::floor(raw);
				float spread = std::sin(age * 6.28318f + wm.phase * 13.0f + k * 2.1f) * 0.16f;
				Vector3 lat(-wm.flow_dir.z, 0.0f, wm.flow_dir.x);
				Vector3 p = wm.pos + wm.flow_dir * (age * 0.42f) + lat * spread + Vector3(0.0f, age * 0.44f * sc_drop, 0.0f);
				float diam = (0.34f + age * 0.72f) * sc_drop;
				float fade = std::min(1.0f, age / 0.18f) * std::pow(std::max(0.0f, 1.0f - age), 1.35f);
				float a = std::min(0.40f, 0.34f * fade);
				if (a < 0.014f) continue;
				out_mist.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam * 0.76f, diam)), p),
					Color(0.90f, 0.96f, 1.00f, a));
			}
		}

		for (const Vector3 &bs : ca.bird_spots) {
			if (bird_pool.size() < 32 && dxz_sq(bs, cam_target) < (max_r * 0.85f) * (max_r * 0.85f)) {
				bird_pool.push_back(bs);
			}
		}

		if (sw.crop_growth > 0.04f) {
			float crop_r = std::clamp(cam_dist * 1.45f + 16.0f, 36.0f, 82.0f);
			float crop_r_sq = crop_r * crop_r;
			for (const CropAnchor &cr : ca.crops) {
				float d2 = dxz_sq(cr.pos, cam_target);
				if (d2 <= crop_r_sq) {
					crop_cands.push_back({&cr, d2});
				}
			}
		}
	}

	// Dynamic trails for live moving trains (smoke only on steam/diesel normal rail; subtle headlight cones on all) and ships
	for (const LifeVehicleSnap &lv : st.vehicles) {
		if (dxz_sq(lv.pos, cam_target) > max_r_sq) continue;
		float yaw = std::atan2(-lv.fwd.x, -lv.fwd.z);
		if (lv.kind == 0) { // Locomotive
			if (lv.emit_smoke != 0 && out_smoke.size() + 3 <= 750) {
				Vector3 stack_pos = lv.pos + lv.fwd * 0.13f + Vector3(0.0f, 0.415f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float raw = static_cast<float>(t * 1.45 + lv.phase + i * 0.333f);
					float age = raw - std::floor(raw);
					Vector3 p = stack_pos - lv.fwd * (age * 0.58f) + wind * (age * 0.28f) + Vector3(0.0f, 0.04f + age * 0.42f, 0.0f);
					float diam = (0.085f + age * 0.21f) * cold_steam_diam;
					float a = std::min(0.72f, 0.34f * std::min(1.0f, age / 0.12f) * (1.0f - age) * cold_steam_alpha);
					out_smoke.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam, diam)), p), Color(0.88f, 0.90f, 0.93f, a));
				}
			}
			// Subtle warm locomotive headlight pool ahead along -Z
			if (out_beams.size() < 126) {
				Vector3 hl_pos = lv.pos + lv.fwd * 0.33f + Vector3(0.0f, 0.135f, 0.0f);
				Basis hb = Basis(Vector3(0, 1, 0), yaw) * Basis(Vector3(1, 0, 0), -0.09f);
				hb = hb.scaled(Vector3(0.45f, 0.26f, 0.96f));
				out_beams.emplace_back(Transform3D(hb, hl_pos), Color(1.0f, 0.92f, 0.62f, 0.12f));
			}
		} else if (lv.kind == 1) { // Ship
			Vector3 funnel_top = lv.pos - lv.fwd * 0.32f + Vector3(0.0f, 0.425f, 0.0f);
			if (out_smoke.size() + 4 <= 750) {
				for (int i = 0; i < 4; i++) {
					float raw = static_cast<float>(t * 0.72 + lv.phase + i * 0.25f);
					float age = raw - std::floor(raw);
					Vector3 p = funnel_top - lv.fwd * (age * 0.56f) + wind * (age * 0.36f) + Vector3(0.0f, 0.03f + age * 0.55f, 0.0f);
					float diam = 0.095f + age * 0.26f;
					float a = 0.36f * std::min(1.0f, age / 0.12f) * (1.0f - age);
					out_smoke.emplace_back(Transform3D(Basis().scaled(Vector3(diam, diam, diam)), p), Color(0.86f, 0.88f, 0.91f, a));
				}
			}
			// Expanding fading V-shaped white foam wake behind ship stern
			if (out_wakes.size() + 2 <= 156) {
				Vector3 stern_w = lv.pos - lv.fwd * 0.38f + Vector3(0.0f, 0.068f, 0.0f);
				for (int wi = 0; wi < 2; wi++) {
					float raw = static_cast<float>(t * 0.85 + lv.phase + wi * 0.5f);
					float age = raw - std::floor(raw);
					Vector3 wp = stern_w - lv.fwd * (age * 0.52f);
					float sx = 0.85f + age * 0.95f;
					float sz = 0.72f + age * 0.65f;
					float a = 0.48f * std::sin(age * kPi) * (1.0f - age * 0.35f);
					Basis wb = Basis(Vector3(0, 1, 0), yaw).scaled(Vector3(sx, 1.0f, sz));
					out_wakes.emplace_back(Transform3D(wb, wp), Color(0.95f, 0.98f, 1.0f, a));
				}
			}
		}
	}

	// Soaring circling birds with animated wing-flaps (anchored over coasts/water/forests or view neighborhood)
	int flock_count = 36;
	for (int i = 0; i < flock_count; i++) {
		Vector3 center = cam_target;
		if (!bird_pool.empty()) {
			center = bird_pool[static_cast<size_t>(i / 3) % bird_pool.size()];
		} else {
			float ca = static_cast<float>(i / 4) * 0.85f;
			center += Vector3(std::cos(ca) * 9.0f, 0.0f, std::sin(ca) * 9.0f);
		}
		float grp_phase = static_cast<float>(i) * 1.61803f;
		float orb_r = 2.6f + static_cast<float>(i % 5) * 0.78f;
		float orb_spd = (i % 2 == 0 ? 1.0f : -1.0f) * (0.28f + static_cast<float>(i % 4) * 0.045f);
		float ang = static_cast<float>(t) * orb_spd + grp_phase;
		float dir_sign = (orb_spd >= 0.0f) ? 1.0f : -1.0f;
		float alt = 2.35f + static_cast<float>(i % 4) * 0.52f + std::sin(static_cast<float>(t) * 0.8f + grp_phase) * 0.24f;
		Vector3 bp = center + Vector3(std::cos(ang) * orb_r, alt, std::sin(ang) * orb_r);
		Vector3 tang(-std::sin(ang) * dir_sign, 0.0f, std::cos(ang) * dir_sign);
		float byaw = std::atan2(-tang.x, -tang.z);
		float bank = dir_sign * 0.28f;
		float flap_wave = std::sin(static_cast<float>(t) * (5.8f + (i % 3) * 0.6f) + grp_phase * 3.0f);
		float glide_mix = std::clamp(std::sin(static_cast<float>(t) * 0.55f + grp_phase) * 1.5f + 0.3f, 0.0f, 1.0f);
		float flap_ang = (0.14f + 0.48f * flap_wave) * glide_mix + 0.16f * (1.0f - glide_mix);
		float bsc = 0.85f + static_cast<float>(i % 3) * 0.14f;
		Basis bb = Basis(Vector3(0, 1, 0), byaw) * Basis(Vector3(0, 0, 1), bank);
		Color bcol(0.95f, 0.96f, 0.98f, 1.0f);
		out_bird_b.emplace_back(Transform3D(bb.scaled(Vector3(bsc, bsc, bsc)), bp), bcol);
		Basis wr = bb * Basis(Vector3(0, 0, 1), flap_ang);
		Basis wl = bb * Basis(Vector3(0, 0, 1), kPi - flap_ang);
		out_bird_w.emplace_back(Transform3D(wr.scaled(Vector3(bsc, bsc, bsc)), bp), bcol);
		out_bird_w.emplace_back(Transform3D(wl.scaled(Vector3(bsc, bsc, bsc)), bp), bcol);
	}

	// Drifting soft horizon clouds surrounding the play view (soft billboard puffs, never blocking overhead tiles)
	for (const CloudSeed &cs : st.clouds) {
		float ang = cs.angle + static_cast<float>(t) * cs.drift_speed;
		Vector3 cp = cam_target + Vector3(std::cos(ang) * cs.radius, cs.height, std::sin(ang) * cs.radius);
		Basis cb = Basis().scaled(Vector3(cs.scale_x, cs.scale_y, cs.scale_z));
		out_clouds.emplace_back(Transform3D(cb, cp), Color(0.97f, 0.98f, 1.0f, cs.alpha));
	}

	// Winter falling snow flakes (pooled soft radial billboards, strictly zero on Tropic/Toyland where winter == 0)
	if (sw.winter > 0.15f) {
		float snow_w = SmoothStepF(0.15f, 0.85f, sw.winter);
		int snow_cnt = std::clamp(static_cast<int>(std::lround(320.0f * snow_w)), 0, 320);
		float box_r = std::clamp(cam_dist * 0.72f, 18.0f, 44.0f);
		float span_x = box_r * 2.0f;
		float span_y = std::clamp(cam_dist * 0.52f, 12.0f, 26.0f);
		for (int i = 0; i < snow_cnt; i++) {
			uint32_t h = HashTileCoord(i, i * 29 + 7, 1703u);
			float rx = static_cast<float>(h & 1023u) / 1023.0f;
			float ry = static_cast<float>((h >> 10) & 1023u) / 1023.0f;
			float rz = static_cast<float>((h >> 20) & 1023u) / 1023.0f;
			float spd = 0.085f + static_cast<float>((h >> 5) & 31u) * 0.0022f;
			float age = static_cast<float>(std::fmod(t * spd + ry, 1.0));
			float px = std::fmod(rx * span_x + static_cast<float>(t) * wind.x * 2.1f + span_x * 64.0f, span_x) - box_r;
			float pz = std::fmod(rz * span_x + static_cast<float>(t) * wind.z * 2.1f + span_x * 64.0f, span_x) - box_r;
			float sway = std::sin(static_cast<float>(t) * 1.4f + static_cast<float>(i) * 1.73f) * 0.55f;
			float py = (1.0f - age) * span_y - 0.5f;
			float fade = std::min(1.0f, age / 0.14f) * std::min(1.0f, (1.0f - age) / 0.16f);
			float diam = 0.068f + static_cast<float>(i % 5) * 0.016f;
			float a = (0.46f + 0.34f * static_cast<float>((h >> 12) & 7u) / 7.0f) * fade * snow_w;
			if (a < 0.015f) continue;
			out_snow.emplace_back(
				Transform3D(Basis().scaled(Vector3(diam, diam, diam)), cam_target + Vector3(px + sway, py, pz)),
				Color(0.92f, 0.96f, 1.0f, a));
		}
	}

	// Sparse fluttering spring cherry-blossom petals & autumn golden/crimson leaves
	float spring_amb = SmoothStepF(0.25f, 0.85f, sw.spring);
	float autumn_amb = SmoothStepF(0.25f, 0.85f, sw.autumn);
	if (spring_amb > 0.01f || autumn_amb > 0.01f) {
		bool do_spring = (spring_amb >= autumn_amb);
		float str = do_spring ? spring_amb : autumn_amb;
		int cnt = std::clamp(static_cast<int>(std::lround((do_spring ? 104.0f : 132.0f) * str)), 0, 140);
		float box_r = std::clamp(cam_dist * 0.65f, 16.0f, 38.0f);
		float span_x = box_r * 2.0f;
		float span_y = std::clamp(cam_dist * 0.42f, 9.0f, 18.0f);
		static constexpr Color kBlossoms[4] = {
			Color(1.00f, 0.82f, 0.88f, 1.0f), Color(0.99f, 0.92f, 0.94f, 1.0f),
			Color(0.98f, 0.72f, 0.82f, 1.0f), Color(1.00f, 0.88f, 0.90f, 1.0f),
		};
		static constexpr Color kLeaves[4] = {
			Color(0.92f, 0.68f, 0.14f, 1.0f), Color(0.86f, 0.42f, 0.12f, 1.0f),
			Color(0.76f, 0.20f, 0.14f, 1.0f), Color(0.78f, 0.56f, 0.16f, 1.0f),
		};
		for (int i = 0; i < cnt; i++) {
			uint32_t h = HashTileCoord(i * 3 + 1, i * 19 + 11, do_spring ? 2411u : 2909u);
			float rx = static_cast<float>(h & 1023u) / 1023.0f;
			float ry = static_cast<float>((h >> 10) & 1023u) / 1023.0f;
			float rz = static_cast<float>((h >> 20) & 1023u) / 1023.0f;
			float spd = (do_spring ? 0.062f : 0.088f) + static_cast<float>((h >> 4) & 15u) * 0.0028f;
			float age = static_cast<float>(std::fmod(t * spd + ry, 1.0));
			float px = std::fmod(rx * span_x + static_cast<float>(t) * wind.x * 1.9f + span_x * 64.0f, span_x) - box_r;
			float pz = std::fmod(rz * span_x + static_cast<float>(t) * wind.z * 1.9f + span_x * 64.0f, span_x) - box_r;
			float flut = static_cast<float>(t) * (do_spring ? 1.8f : 2.5f) + static_cast<float>(i) * 1.91f;
			float py = (1.0f - age) * span_y - 0.2f;
			float fade = std::min(1.0f, age / 0.15f) * std::min(1.0f, (1.0f - age) / 0.18f);
			float a = (do_spring ? 0.72f : 0.78f) * fade * str;
			if (a < 0.02f) continue;
			float sc = (do_spring ? 0.72f : 0.80f) + static_cast<float>(i % 4) * 0.09f;
			Basis lb = Basis(Vector3(0, 1, 0), flut * 0.9f) * Basis(Vector3(1, 0, 0), std::sin(flut * 1.3f) * 0.85f) * Basis(Vector3(0, 0, 1), std::cos(flut) * 0.65f);
			Color c = do_spring ? kBlossoms[i & 3] : kLeaves[i & 3];
			c.a = a;
			out_amb_season.emplace_back(Transform3D(lb.scaled(Vector3(sc, sc, sc)), cam_target + Vector3(px + std::sin(flut) * 0.52f, py, pz + std::cos(flut * 0.8f) * 0.42f)), c);
		}
	}

	// Physical 3D growing farm crops (nearest up to 1024 field tiles around camera; zero chunk rebuilds!)
	if (sw.crop_growth > 0.04f && !crop_cands.empty()) {
		constexpr size_t kMaxCrops = 1024;
		if (crop_cands.size() > kMaxCrops) {
			std::partial_sort(crop_cands.begin(), crop_cands.begin() + kMaxCrops, crop_cands.end(),
				[](const CropCand &a, const CropCand &b) { return a.dist_sq < b.dist_sq; });
			crop_cands.resize(kMaxCrops);
		}
		float g = sw.crop_growth;
		for (const CropCand &cc : crop_cands) {
			const CropAnchor &cr = *cc.anchor;
			float max_h = (cr.variant == 1 || cr.variant == 4) ? 0.125f : 0.095f;
			float h = g * max_h;
			if (h < 0.012f) continue;

			// Align local +X EXACTLY along terrain shader furrow ridge direction:
			//   v_detail < 0.4 (variant 0,1): x + 0.35*z = const -> (-0.35, 0, 1)
			//   v_detail >= 0.4 (variant 3,4): z - 0.35*x = const -> (1, 0, 0.35)
			Vector3 up = cr.normal;
			Vector3 furrow_dir = (cr.variant < 2)
				? Vector3(-0.35f, 0.0f, 1.0f).normalized()
				: Vector3( 1.0f, 0.0f, 0.35f).normalized();
			Vector3 tangent_z = furrow_dir.cross(up).normalized();
			Vector3 tangent_x = up.cross(tangent_z).normalized();
			float sway = std::sin(static_cast<float>(t) * 1.9f + cr.pos.x * 0.45f + cr.pos.z * 0.35f + cr.phase * 6.283f) * (0.045f + 0.085f * g);
			Vector3 swayed_up = (up + (tangent_x * 0.55f + tangent_z * 0.80f) * sway).normalized();
			Vector3 s_tan_z = tangent_x.cross(swayed_up).normalized();
			Vector3 s_tan_x = swayed_up.cross(s_tan_z).normalized();
			Basis cb(s_tan_x, swayed_up * h, s_tan_z);

			// Deeper natural seasonal colors (avoid ACES sunlit blowout & keep autumn stubble unmistakably golden-amber)
			Color sprout(0.14f, 0.36f, 0.08f);
			Color summer_c = (cr.variant == 1) ? Color(0.58f, 0.43f, 0.10f)
				: (cr.variant == 4 ? Color(0.46f, 0.36f, 0.11f)
				: (cr.variant == 3 ? Color(0.10f, 0.28f, 0.07f) : Color(0.16f, 0.36f, 0.08f)));
			Color autumn_c = (cr.variant == 1 || cr.variant == 4) ? Color(0.48f, 0.32f, 0.09f) : Color(0.40f, 0.27f, 0.09f);
			float w_sum = std::max(sw.spring + sw.summer + sw.autumn, 1e-5f);
			Color col = (sprout * sw.spring + summer_c * sw.summer + autumn_c * sw.autumn) * (1.0f / w_sum);
			// Only tint toward bright spring sprouts when actually growing in spring/early summer (never overwrite autumn stubble!)
			float mat_t = std::max(SmoothStepF(0.15f, 0.60f, g), sw.autumn * 0.96f);
			col = sprout.lerp(col, mat_t).lerp(Color(0.62f, 0.66f, 0.72f), sw.winter * 0.42f);
			out_crops.emplace_back(Transform3D(cb, cr.pos), col);
		}
	}

	// Subtle expanding concentric water ripples around swimming swans & ducks
	for (size_t wi = 0; wi < st.waterfowl_wakes.size() && out_ripples.size() + 1 < 192; wi++) {
		const Vector3 &wp = st.waterfowl_wakes[wi];
		if (dxz_sq(wp, cam_target) > max_r_sq) continue;
		float wph = static_cast<float>((wi * 37u) & 255u) / 256.0f;
		float raw = static_cast<float>(t * 0.55 + wph);
		float age = raw - std::floor(raw);
		float rad = 0.075f + age * 0.24f;
		float a = 0.34f * std::sin(age * kPi) * (1.0f - age * 0.35f);
		if (a < 0.015f) continue;
		out_ripples.emplace_back(Transform3D(Basis().scaled(Vector3(rad, 1.0f, rad)), Vector3(wp.x, wp.y + 0.012f, wp.z)),
			Color(0.92f, 0.98f, 1.00f, a));
	}

	UpdateMultiMeshListColored(mm_smoke, out_smoke);
	UpdateMultiMeshListColored(mm_mist, out_mist);
	UpdateMultiMeshListColored(mm_glows, out_glows);
	UpdateMultiMeshListColored(mm_beams, out_beams);
	UpdateMultiMeshListColored(mm_wakes, out_wakes);
	UpdateMultiMeshListColored(mm_ripples, out_ripples);
	UpdateMultiMeshListColored(mm_bird_b, out_bird_b);
	UpdateMultiMeshListColored(mm_bird_w, out_bird_w);
	UpdateMultiMeshListColored(mm_clouds, out_clouds);
	UpdateMultiMeshListColored(mm_snow, out_snow);
	UpdateMultiMeshListColored(mm_season_amb, out_amb_season);
	UpdateMultiMeshListColored(mm_crops, out_crops);
}

void BuildWorldWildlifeResources(Node3D *wildlife_root)
{
	if (wildlife_root == nullptr) return;
	WildlifeSpeciesMeshes meshes = BuildWildlifeSpeciesMeshes();

	Ref<StandardMaterial3D> body_mat;
	body_mat.instantiate();
	body_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_PER_PIXEL);
	body_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	body_mat->set_roughness(0.86f);
	body_mat->set_specular(0.18f);

	Ref<StandardMaterial3D> aux_mat;
	aux_mat.instantiate();
	aux_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_PER_PIXEL);
	aux_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	aux_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	aux_mat->set_roughness(0.86f);
	aux_mat->set_specular(0.18f);

	Ref<StandardMaterial3D> splash_mat;
	splash_mat.instantiate();
	splash_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	splash_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	splash_mat->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED);
	splash_mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
	splash_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	splash_mat->set_flag(BaseMaterial3D::FLAG_DONT_RECEIVE_SHADOWS, true);
	splash_mat->set_render_priority(1);

	auto make_wl_mm = [&](const String &name, const Ref<ArrayMesh> &mesh, const Ref<StandardMaterial3D> &mat, int cap, bool cast_shadows) {
		if (mesh.is_null()) return;
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(true);
		mm->set_use_custom_data(false);
		mm->set_mesh(mesh);
		mm->set_instance_count(std::max(16, cap));
		mm->set_visible_instance_count(0);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_name(name);
		inst->set_multimesh(mm);
		inst->set_material_override(mat);
		inst->set_layer_mask(1u); // Strict Layer 1 surface only — never bleed into Layer 2 MetroPreviewVP!
		inst->set_cast_shadows_setting(cast_shadows ? GeometryInstance3D::SHADOW_CASTING_SETTING_ON : GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
		wildlife_root->add_child(inst);
	};

	for (int s = 0; s < WILDLIFE_SPECIES_COUNT; s++) {
		String sp_name = String::utf8(WildlifeSpeciesName(static_cast<uint8_t>(s)));
		Ref<StandardMaterial3D> bm = (s == WILDLIFE_BUTTERFLY) ? aux_mat : body_mat;
		make_wl_mm(String("Wildlife_") + sp_name, meshes.body[s], bm, meshes.recommended_cap[s], meshes.cast_shadows[s]);
		if (meshes.aux_mode[s] != WILDLIFE_AUX_NONE && meshes.aux[s].is_valid()) {
			int aux_cap = meshes.recommended_cap[s] * (meshes.aux_mode[s] == WILDLIFE_AUX_WING_PAIR ? 2 : 1);
			make_wl_mm(String("WildlifeAux_") + sp_name, meshes.aux[s], aux_mat, aux_cap, meshes.cast_shadows[s]);
		}
	}
	make_wl_mm(String("WildlifeSplashes"), meshes.splash_ring, splash_mat, 64, false);
}

float QueryWildlifeTerrainHeight(float wx, float wz, void *user)
{
	const auto *anchors = static_cast<const std::unordered_map<uint64_t, ChunkLifeAnchors> *>(user);
	int tx = static_cast<int>(std::floor(wx));
	int ty = static_cast<int>(std::floor(wz));
	if (tx < 0 || ty < 0) return 0.0f;
	constexpr int CS = OpenTTDWorld3D::CHUNK_SIZE;
	int cx = tx / CS;
	int cy = ty / CS;
	uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(cx)) << 32) | static_cast<uint64_t>(static_cast<uint32_t>(cy));
	auto it = anchors->find(key);
	if (it == anchors->end()) return 0.0f;
	int lx = tx - cx * CS;
	int ly = ty - cy * CS;
	const WildlifeTileHeights &th = it->second.wl_tiles[static_cast<size_t>(ly) * CS + lx];
	if (!th.valid) return 0.0f;
	float u = std::clamp(wx - static_cast<float>(tx), 0.0f, 1.0f);
	float v = std::clamp(wz - static_cast<float>(ty), 0.0f, 1.0f);
	if (std::abs(th.hn - th.hs) < std::abs(th.hw - th.he)) {
		if (u >= v) return th.hn + u * (th.hw - th.hn) + v * (th.hs - th.hw);
		return th.hn + u * (th.hs - th.he) + v * (th.he - th.hn);
	}
	if (u + v <= 1.0f) return th.hn + u * (th.hw - th.hn) + v * (th.he - th.hn);
	return th.hs + (1.0f - u) * (th.he - th.hs) + (1.0f - v) * (th.hw - th.hs);
}

void UpdateWorldWildlife(Node3D *owner, uint64_t inst_id, const Vector3 &cam_target, float cam_dist,
	int climate, int map_size_x, int map_size_y, int chunks_rebuilt_total, bool underground_enabled, double delta)
{
	WorldLifeState &st = GetWorldLifeState(inst_id);
	Node3D *wl_root = Object::cast_to<Node3D>(owner->get_node_or_null("WorldWildlifeRoot"));
	if (wl_root == nullptr) {
		wl_root = memnew(Node3D);
		wl_root->set_name("WorldWildlifeRoot");
		owner->add_child(wl_root);
		BuildWorldWildlifeResources(wl_root);
	}
	wl_root->set_visible(!underground_enabled);
	if (underground_enabled) return;

	constexpr int CS = OpenTTDWorld3D::CHUNK_SIZE;
	int cam_cx = static_cast<int>(std::floor(cam_target.x / CS));
	int cam_cy = static_cast<int>(std::floor(cam_target.z / CS));
	bool need_filter = st.wildlife_filter_dirty ||
		st.wildlife_last_chunks_rebuilt != chunks_rebuilt_total ||
		st.wildlife_last_climate != climate ||
		std::abs(cam_cx - st.wildlife_last_cam_cx) >= 1 ||
		std::abs(cam_cy - st.wildlife_last_cam_cy) >= 1;

	float view_dist = std::clamp(cam_dist * 1.15f + 16.0f, 36.0f, 68.0f);
	if (need_filter) {
		st.wildlife_filter_dirty = false;
		st.wildlife_last_chunks_rebuilt = chunks_rebuilt_total;
		st.wildlife_last_climate = climate;
		st.wildlife_last_cam_cx = cam_cx;
		st.wildlife_last_cam_cy = cam_cy;
		st.filtered_wildlife_anchors.clear();
		st.filtered_wildlife_anchors.reserve(2048);

		float filter_r = view_dist + 18.0f;
		float filter_r_sq = filter_r * filter_r;

		uint64_t cached_key = UINT64_MAX;
		const ChunkLifeAnchors *cached_ca = nullptr;
		auto lookup_tile = [&](int qx, int qy) -> const WildlifeTileHeights * {
			if (qx < 0 || qy < 0 || qx >= map_size_x || qy >= map_size_y) return nullptr;
			int qcx = qx / CS;
			int qcy = qy / CS;
			uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(qcx)) << 32) | static_cast<uint64_t>(static_cast<uint32_t>(qcy));
			if (key != cached_key) {
				cached_key = key;
				auto it = st.chunk_anchors.find(key);
				cached_ca = (it == st.chunk_anchors.end()) ? nullptr : &it->second;
			}
			if (cached_ca == nullptr) return nullptr;
			int qlx = qx - qcx * CS;
			int qly = qy - qcy * CS;
			const WildlifeTileHeights &th = cached_ca->wl_tiles[static_cast<size_t>(qly) * CS + qlx];
			return th.valid ? &th : nullptr;
		};

		int min_cx = std::max(0, static_cast<int>(std::floor((cam_target.x - filter_r) / CS)));
		int max_cx = static_cast<int>(std::floor((cam_target.x + filter_r) / CS));
		int min_cy = std::max(0, static_cast<int>(std::floor((cam_target.z - filter_r) / CS)));
		int max_cy = static_cast<int>(std::floor((cam_target.z + filter_r) / CS));

		for (const auto &kv : st.chunk_anchors) {
			int kcx = static_cast<int>(static_cast<uint32_t>(kv.first >> 32));
			int kcy = static_cast<int>(static_cast<uint32_t>(kv.first & 0xFFFFFFFFu));
			if (kcx < min_cx || kcx > max_cx || kcy < min_cy || kcy > max_cy) continue;
			for (const WildlifeAnchor &cand : kv.second.wl_candidates) {
				float dx = cand.pos.x - cam_target.x;
				float dz = cand.pos.z - cam_target.z;
				if (dx * dx + dz * dz > filter_r_sq) continue;

				// Enforce strict >= 3-tile exclusion buffer around any city/house/road/rail/station/airport/industry/bridge/tunnel/object!
				bool clear_of_cities = true;
				for (int oy = -3; oy <= 3 && clear_of_cities; oy++) {
					int qy = cand.ty + oy;
					if (qy < 0 || qy >= map_size_y) continue;
					for (int ox = -3; ox <= 3; ox++) {
						int qx = cand.tx + ox;
						if (qx < 0 || qx >= map_size_x) continue;
						const WildlifeTileHeights *nt = lookup_tile(qx, qy);
						if (nt == nullptr || nt->built != 0) {
							clear_of_cities = false;
							break;
						}
					}
				}
				if (!clear_of_cities) continue;

				if (cand.habitat == WILDLIFE_HAB_DEEP_SEA) {
					// Dolphins strictly require open flat water >=2 tiles from shore/land/waterfalls
					bool open_sea = true;
					for (int oy = -2; oy <= 2 && open_sea; oy++) {
						int qy = cand.ty + oy;
						if (qy < 0 || qy >= map_size_y) continue;
						for (int ox = -2; ox <= 2; ox++) {
							int qx = cand.tx + ox;
							if (qx < 0 || qx >= map_size_x) continue;
							const WildlifeTileHeights *nt = lookup_tile(qx, qy);
							if (nt == nullptr || nt->is_flat_water == 0) {
								open_sea = false;
								break;
							}
						}
					}
					if (!open_sea) {
						// Sheltered flat sea adjacent to coast can still host swans/ducks calmly
						int flat_nbrs = 0;
						for (int oy = -1; oy <= 1; oy++) {
							for (int ox = -1; ox <= 1; ox++) {
								if (ox == 0 && oy == 0) continue;
								const WildlifeTileHeights *nt = lookup_tile(cand.tx + ox, cand.ty + oy);
								if (nt != nullptr && nt->is_flat_water != 0) flat_nbrs++;
							}
						}
						if (flat_nbrs >= 5) {
							WildlifeAnchor calm = cand;
							calm.habitat = WILDLIFE_HAB_CALM_WTR;
							st.filtered_wildlife_anchors.push_back(calm);
						}
						continue;
					}
				} else if (cand.habitat == WILDLIFE_HAB_CALM_WTR) {
					int flat_nbrs = 0;
					for (int oy = -1; oy <= 1; oy++) {
						for (int ox = -1; ox <= 1; ox++) {
							if (ox == 0 && oy == 0) continue;
							const WildlifeTileHeights *nt = lookup_tile(cand.tx + ox, cand.ty + oy);
							if (nt != nullptr && nt->is_flat_water != 0) flat_nbrs++;
						}
					}
					if (flat_nbrs < 3) continue;
				}
				st.filtered_wildlife_anchors.push_back(cand);
			}
		}
	}

	const SeasonWeights &sw = st.season;
	UpdateWildlifeSim(st.wildlife, st.filtered_wildlife_anchors, cam_target, climate,
		sw.winter, sw.spring, sw.summer, sw.autumn,
		delta, view_dist, &QueryWildlifeTerrainHeight, &st.chunk_anchors);

	for (int s = 0; s < WILDLIFE_SPECIES_COUNT; s++) {
		String sp_name = String::utf8(WildlifeSpeciesName(static_cast<uint8_t>(s)));
		MultiMeshInstance3D *mm_b = Object::cast_to<MultiMeshInstance3D>(wl_root->get_node_or_null(String("Wildlife_") + sp_name));
		UpdateMultiMeshListColored(mm_b, st.wildlife.out_body[s]);
		MultiMeshInstance3D *mm_a = Object::cast_to<MultiMeshInstance3D>(wl_root->get_node_or_null(String("WildlifeAux_") + sp_name));
		if (mm_a != nullptr) {
			UpdateMultiMeshListColored(mm_a, st.wildlife.out_aux[s]);
		}
	}
	MultiMeshInstance3D *mm_sp = Object::cast_to<MultiMeshInstance3D>(wl_root->get_node_or_null("WildlifeSplashes"));
	UpdateMultiMeshListColored(mm_sp, st.wildlife.out_splashes);

	st.waterfowl_wakes.clear();
	for (const auto &it : st.wildlife.out_body[WILDLIFE_SWAN]) {
		if (st.waterfowl_wakes.size() >= 64) break;
		st.waterfowl_wakes.push_back(it.first.origin);
	}
	for (const auto &it : st.wildlife.out_body[WILDLIFE_DUCK]) {
		if (st.waterfowl_wakes.size() >= 64) break;
		st.waterfowl_wakes.push_back(it.first.origin);
	}
}

void SetWorldLifeVisible(Node3D *owner, bool visible)
{
	if (Node *lr = owner->get_node_or_null("WorldLifeRoot"); lr != nullptr) {
		if (Node3D *n3 = Object::cast_to<Node3D>(lr); n3 != nullptr) {
			n3->set_visible(visible);
		}
	}
	if (Node *wr = owner->get_node_or_null("WorldWildlifeRoot"); wr != nullptr) {
		if (Node3D *n3 = Object::cast_to<Node3D>(wr); n3 != nullptr) {
			n3->set_visible(visible);
		}
	}
}

void EmitCompanyHQ2x2(MeshData &buildings, const Vector3 &origin_tile_center, int hq_lvl, const Color &raw_own_col, bool include_plaza)
{
	Color own_col = raw_own_col.lerp(Color(0.28f, 0.34f, 0.42f), 0.28f);
	Color brand_dark = own_col.lerp(Color(0.10f, 0.12f, 0.16f), 0.45f);
	Color brand_soft = own_col.lerp(Color(0.86f, 0.88f, 0.92f), 0.55f);
	Color stone_c(0.76f, 0.74f, 0.70f);
	Color dark_stone(0.46f, 0.46f, 0.48f);
	Color plaza_c(0.68f, 0.67f, 0.64f);
	Color metal_c(0.24f, 0.27f, 0.32f);
	Color chrome_c(0.78f, 0.81f, 0.85f);
	Color glass_dark(0.18f, 0.32f, 0.46f);
	Color lobby_glow(0.78f, 0.64f, 0.36f);
	Color pool_c(0.16f, 0.48f, 0.66f);
	Color hedge_c(0.18f, 0.45f, 0.17f);
	Color beacon_c(1.0f, 0.16f, 0.12f);

	if (hq_lvl < 0) hq_lvl = 0;
	if (hq_lvl > 4) hq_lvl = 4;

	Vector3 c = origin_tile_center + Vector3(0.5f, 0.064f, 0.5f);
	// Solid deep stone retaining plinth so sloped ground never leaves overhanging HQ corners
	buildings.add_box(origin_tile_center + Vector3(0.5f, -0.22f, 0.5f), Vector3(1.94f, 0.48f, 1.94f), dark_stone, 7.0f, 0.0f);
	if (include_plaza) {
		buildings.add_box(origin_tile_center + Vector3(0.5f, 0.032f, 0.5f), Vector3(1.96f, 0.064f, 1.96f), plaza_c, 7.0f, 0.0f);
		buildings.add_box(origin_tile_center + Vector3(0.5f, 0.048f, -0.47f), Vector3(1.96f, 0.032f, 0.06f), stone_c, 7.0f, 0.0f);
		buildings.add_box(origin_tile_center + Vector3(0.5f, 0.048f,  1.47f), Vector3(1.96f, 0.032f, 0.06f), stone_c, 7.0f, 0.0f);
		buildings.add_box(origin_tile_center + Vector3(-0.47f, 0.048f, 0.5f), Vector3(0.06f, 0.032f, 1.96f), stone_c, 7.0f, 0.0f);
		buildings.add_box(origin_tile_center + Vector3( 1.47f, 0.048f, 0.5f), Vector3(0.06f, 0.032f, 1.96f), stone_c, 7.0f, 0.0f);
	}

	auto add_hq_flagpole = [&](float fx, float fz, float fh, const Color &flag_c) {
		buildings.add_box(c + Vector3(fx, 0.025f, fz), Vector3(0.06f, 0.05f, 0.06f), dark_stone, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(fx, fh * 0.5f, fz), Vector3(0.020f, fh, 0.020f), chrome_c, 5.0f, 0.8f);
		buildings.add_box(c + Vector3(fx + 0.075f, fh - 0.05f, fz), Vector3(0.14f, 0.082f, 0.014f), flag_c, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(fx, fh + 0.018f, fz), Vector3(0.032f, 0.032f, 0.032f), Color(0.90f, 0.78f, 0.34f), 5.0f, 0.8f);
	};
	auto add_hq_car = [&](float cx, float cz, const Color &car_c, bool along_z) {
		Vector3 body_sz = along_z ? Vector3(0.095f, 0.048f, 0.19f) : Vector3(0.19f, 0.048f, 0.095f);
		Vector3 cab_sz = along_z ? Vector3(0.084f, 0.040f, 0.105f) : Vector3(0.105f, 0.040f, 0.084f);
		buildings.add_box(c + Vector3(cx, 0.032f, cz), body_sz, car_c, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(cx, 0.070f, cz), cab_sz, Color(0.18f, 0.28f, 0.38f), 6.0f, 0.2f);
	};
	auto add_hq_fountain = [&](float fx, float fz, float fw, float fd) {
		buildings.add_box(c + Vector3(fx, 0.032f, fz), Vector3(fw, 0.064f, fd), stone_c, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(fx, 0.060f, fz), Vector3(fw - 0.08f, 0.020f, fd - 0.08f), pool_c, 6.0f, 0.2f);
		buildings.add_prism_cone(c + Vector3(fx, 0.065f, fz), 0.032f, 0.020f, 0.09f, 8, stone_c, 7.0f, 0.0f);
		buildings.add_prism_cone(c + Vector3(fx, 0.155f, fz), 0.014f, 0.042f, 0.07f, 8, Color(0.84f, 0.94f, 1.0f), 6.0f, 0.2f);
	};
	auto add_hq_helipad = [&](float hx, float hy, float hz, float hs) {
		buildings.add_box(c + Vector3(hx, hy, hz), Vector3(hs, 0.022f, hs), Color(0.24f, 0.26f, 0.30f), 5.0f, 0.1f);
		float ring_r = hs * 0.39f;
		for (int s = 0; s < 12; s++) {
			float a = s * (6.283185f / 12.0f);
			buildings.add_box(c + Vector3(hx + std::cos(a) * ring_r, hy + 0.014f, hz + std::sin(a) * ring_r), Vector3(0.055f, 0.008f, 0.055f), Color(0.92f, 0.78f, 0.18f), 5.0f, 0.1f);
		}
		float bar = hs * 0.34f;
		buildings.add_box(c + Vector3(hx - bar * 0.36f, hy + 0.015f, hz), Vector3(0.034f, 0.008f, bar), Color(0.94f, 0.94f, 0.92f), 5.0f, 0.1f);
		buildings.add_box(c + Vector3(hx + bar * 0.36f, hy + 0.015f, hz), Vector3(0.034f, 0.008f, bar), Color(0.94f, 0.94f, 0.92f), 5.0f, 0.1f);
		buildings.add_box(c + Vector3(hx, hy + 0.015f, hz), Vector3(bar * 0.72f, 0.008f, 0.034f), Color(0.94f, 0.94f, 0.92f), 5.0f, 0.1f);
		for (int sx : {-1, 1}) {
			for (int sz : {-1, 1}) {
				buildings.add_box(c + Vector3(hx + sx * (hs * 0.44f), hy + 0.022f, hz + sz * (hs * 0.44f)), Vector3(0.024f, 0.020f, 0.024f), Color(0.26f, 0.90f, 0.42f), 6.0f, 0.72f);
			}
		}
	};

	for (int sx : {-1, 1}) {
		buildings.add_box(c + Vector3(sx * 0.72f, 0.035f, 0.72f), Vector3(0.24f, 0.07f, 0.24f), stone_c, 7.0f, 0.0f);
		buildings.add_foliage_cluster(c + Vector3(sx * 0.72f, 0.13f, 0.72f), 0.10f, 0.09f, 0.10f, 7, hedge_c, 3.0f);
		buildings.add_box(c + Vector3(sx * 0.72f, 0.035f, -0.72f), Vector3(0.24f, 0.07f, 0.24f), stone_c, 7.0f, 0.0f);
		buildings.add_foliage_cluster(c + Vector3(sx * 0.72f, 0.13f, -0.72f), 0.09f, 0.08f, 0.09f, 7, hedge_c, 3.0f);
	}

	if (hq_lvl == 0) {
		buildings.add_box(c + Vector3(0, 0.24f, -0.18f), Vector3(1.16f, 0.48f, 0.76f), Color(0.68f, 0.36f, 0.26f), 0.0f, 0.15f);
		buildings.add_box(c + Vector3(0, 0.05f, -0.18f), Vector3(1.20f, 0.10f, 0.80f), stone_c, 7.0f, 0.0f);
		buildings.add_pitched_roof(c + Vector3(0, 0.48f, -0.18f), 1.24f, 0.84f, 0.22f, true, Color(0.28f, 0.31f, 0.37f), 2.0f, 0.52f);
		buildings.add_box(c + Vector3(0, 0.21f, 0.23f), Vector3(0.36f, 0.038f, 0.18f), own_col, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 0.11f, 0.205f), Vector3(0.26f, 0.20f, 0.024f), lobby_glow, 6.0f, 0.72f);
		buildings.add_box(c + Vector3(0, 0.11f, 0.22f), Vector3(0.022f, 0.20f, 0.018f), metal_c, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(-0.42f, 0.62f, -0.26f), Vector3(0.10f, 0.22f, 0.10f), stone_c, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(-0.45f, 0.008f, 0.48f), Vector3(0.62f, 0.016f, 0.38f), Color(0.26f, 0.27f, 0.30f), 5.0f, 0.1f);
		add_hq_car(-0.56f, 0.48f, own_col, true);
		add_hq_car(-0.34f, 0.48f, Color(0.76f, 0.78f, 0.80f), true);
		add_hq_flagpole(0.56f, 0.44f, 0.68f, own_col);
	} else if (hq_lvl == 1) {
		buildings.add_box(c + Vector3(0, 0.36f, -0.28f), Vector3(1.36f, 0.72f, 0.66f), Color(0.82f, 0.79f, 0.72f), 0.0f, 0.45f);
		buildings.add_box(c + Vector3(-0.42f, 0.30f, 0.22f), Vector3(0.52f, 0.60f, 0.56f), Color(0.80f, 0.77f, 0.70f), 0.0f, 0.45f);
		buildings.add_box(c + Vector3(0, 0.73f, -0.28f), Vector3(1.42f, 0.05f, 0.72f), stone_c, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(0, 0.77f, -0.28f), Vector3(1.30f, 0.05f, 0.60f), brand_dark, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(-0.42f, 0.61f, 0.22f), Vector3(0.57f, 0.045f, 0.61f), stone_c, 7.0f, 0.0f);
		for (int i = -2; i <= 2; i++) {
			buildings.add_box(c + Vector3(i * 0.30f, 0.36f, 0.055f), Vector3(0.05f, 0.70f, 0.04f), stone_c, 7.0f, 0.0f);
		}
		buildings.add_box(c + Vector3(0.16f, 0.24f, 0.12f), Vector3(0.46f, 0.045f, 0.22f), own_col, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0.16f, 0.11f, 0.06f), Vector3(0.36f, 0.22f, 0.025f), lobby_glow, 6.0f, 0.72f);
		add_hq_fountain(0.24f, 0.48f, 0.46f, 0.36f);
		add_hq_flagpole(0.62f, 0.48f, 0.82f, own_col);
		add_hq_car(-0.18f, 0.62f, own_col, false);
	} else if (hq_lvl == 2) {
		buildings.add_box(c + Vector3(0, 0.15f, -0.06f), Vector3(1.42f, 0.30f, 1.06f), stone_c, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(0, 0.74f, -0.18f), Vector3(1.18f, 0.90f, 0.68f), brand_soft, 1.0f, 0.2f);
		for (int sx : {-1, 1}) {
			buildings.add_box(c + Vector3(sx * 0.59f, 0.74f, -0.18f), Vector3(0.08f, 0.92f, 0.72f), stone_c, 7.0f, 0.0f);
		}
		buildings.add_box(c + Vector3(0, 1.21f, -0.18f), Vector3(1.22f, 0.07f, 0.72f), brand_dark, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 1.31f, -0.18f), Vector3(0.56f, 0.14f, 0.34f), metal_c, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 0.32f, 0.36f), Vector3(0.64f, 0.045f, 0.28f), glass_dark, 6.0f, 0.2f);
		buildings.add_box(c + Vector3(0, 0.14f, 0.475f), Vector3(0.56f, 0.26f, 0.03f), lobby_glow, 6.0f, 0.72f);
		for (int m = -1; m <= 1; m++) {
			buildings.add_box(c + Vector3(m * 0.18f, 0.14f, 0.49f), Vector3(0.025f, 0.26f, 0.02f), metal_c, 5.0f, 0.1f);
		}
		for (int sx : {-1, 1}) {
			buildings.add_foliage_cluster(c + Vector3(sx * 0.48f, 0.36f, 0.32f), 0.10f, 0.08f, 0.09f, 6, hedge_c, 3.0f);
		}
		add_hq_fountain(0.0f, 0.64f, 0.66f, 0.24f);
		add_hq_flagpole(-0.48f, 0.66f, 0.90f, own_col);
		add_hq_flagpole( 0.48f, 0.66f, 0.90f, Color(0.92f, 0.92f, 0.90f));
	} else if (hq_lvl == 3) {
		buildings.add_box(c + Vector3(0, 0.16f, -0.02f), Vector3(1.50f, 0.32f, 1.18f), stone_c, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(0, 0.33f, -0.02f), Vector3(1.54f, 0.045f, 1.22f), dark_stone, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(-0.18f, 1.06f, -0.16f), Vector3(0.92f, 1.44f, 0.80f), brand_soft, 1.0f, 0.2f);
		buildings.add_box(c + Vector3(0.46f, 0.72f, -0.10f), Vector3(0.48f, 0.76f, 0.70f), Color(0.66f, 0.72f, 0.80f), 1.0f, 0.2f);
		buildings.add_box(c + Vector3(-0.18f, 1.12f, -0.16f), Vector3(0.95f, 0.10f, 0.83f), metal_c, 5.0f, 0.1f);
		for (int sx : {-1, 1}) {
			buildings.add_box(c + Vector3(-0.18f + sx * 0.46f, 1.06f, 0.24f), Vector3(0.07f, 1.46f, 0.07f), stone_c, 7.0f, 0.0f);
			buildings.add_box(c + Vector3(-0.18f + sx * 0.46f, 1.06f, -0.56f), Vector3(0.07f, 1.46f, 0.07f), stone_c, 7.0f, 0.0f);
		}
		buildings.add_box(c + Vector3(-0.18f, 1.81f, -0.16f), Vector3(0.96f, 0.09f, 0.84f), own_col, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(-0.18f, 1.93f, -0.16f), Vector3(0.48f, 0.16f, 0.34f), metal_c, 5.0f, 0.1f);
		add_hq_helipad(0.46f, 1.11f, -0.10f, 0.42f);
		for (int p = -2; p <= 2; p++) {
			buildings.add_box(c + Vector3(p * 0.28f, 0.16f, 0.56f), Vector3(0.06f, 0.32f, 0.06f), stone_c, 7.0f, 0.0f);
		}
		buildings.add_box(c + Vector3(-0.10f, 0.28f, 0.62f), Vector3(0.68f, 0.045f, 0.24f), own_col, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(-0.10f, 0.13f, 0.565f), Vector3(0.54f, 0.24f, 0.028f), lobby_glow, 6.0f, 0.72f);
		add_hq_fountain(0.0f, 0.76f, 0.72f, 0.22f);
		add_hq_flagpole(-0.56f, 0.74f, 0.96f, own_col);
		add_hq_flagpole( 0.56f, 0.74f, 0.96f, own_col);
		buildings.add_box(c + Vector3(-0.18f, 2.06f, -0.16f), Vector3(0.024f, 0.16f, 0.024f), chrome_c, 5.0f, 0.8f);
		buildings.add_sphere_tank(c + Vector3(-0.18f, 2.15f, -0.16f), 0.028f, 0.028f, 0.028f, 10, beacon_c, 6.0f, 0.92f);
	} else {
		buildings.add_box(c + Vector3(0, 0.17f, -0.02f), Vector3(1.56f, 0.34f, 1.24f), stone_c, 7.0f, 0.0f);
		buildings.add_box(c + Vector3(0, 0.355f, -0.02f), Vector3(1.60f, 0.045f, 1.28f), dark_stone, 7.0f, 0.0f);
		for (int p = -3; p <= 3; p++) {
			buildings.add_box(c + Vector3(p * 0.23f, 0.17f, 0.60f), Vector3(0.058f, 0.34f, 0.058f), stone_c, 7.0f, 0.0f);
		}
		buildings.add_box(c + Vector3(0, 1.38f, -0.14f), Vector3(0.84f, 2.04f, 0.78f), brand_soft, 1.0f, 0.2f);
		for (int sx : {-1, 1}) {
			buildings.add_box(c + Vector3(sx * 0.50f, 1.00f, -0.14f), Vector3(0.30f, 1.28f, 0.62f), Color(0.60f, 0.68f, 0.78f), 1.0f, 0.2f);
			buildings.add_box(c + Vector3(sx * 0.50f, 1.65f, -0.14f), Vector3(0.33f, 0.06f, 0.65f), own_col, 5.0f, 0.1f);
			buildings.add_box(c + Vector3(sx * 0.43f, 1.44f, 0.255f), Vector3(0.068f, 2.16f, 0.068f), chrome_c, 5.0f, 0.8f);
			buildings.add_box(c + Vector3(sx * 0.43f, 1.44f, -0.535f), Vector3(0.068f, 2.16f, 0.068f), chrome_c, 5.0f, 0.8f);
		}
		buildings.add_box(c + Vector3(0, 1.08f, -0.14f), Vector3(0.87f, 0.10f, 0.81f), metal_c, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 1.86f, -0.14f), Vector3(0.87f, 0.10f, 0.81f), metal_c, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 2.52f, -0.14f), Vector3(0.66f, 0.28f, 0.60f), brand_dark, 1.0f, 0.2f);
		buildings.add_box(c + Vector3(0, 2.68f, -0.14f), Vector3(0.72f, 0.07f, 0.66f), own_col, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 2.68f, 0.20f), Vector3(0.46f, 0.045f, 0.02f), Color(0.92f, 0.80f, 0.42f), 6.0f, 0.72f);
		buildings.add_prism_cone(c + Vector3(0, 2.71f, -0.14f), 0.14f, 0.055f, 0.26f, 8, chrome_c, 5.0f, 0.8f);
		buildings.add_prism_cone(c + Vector3(0, 2.97f, -0.14f), 0.026f, 0.008f, 0.56f, 8, chrome_c, 5.0f, 0.8f);
		buildings.add_sphere_tank(c + Vector3(0, 3.55f, -0.14f), 0.032f, 0.032f, 0.032f, 10, beacon_c, 6.0f, 0.92f);
		add_hq_helipad(0.46f, 0.39f, 0.38f, 0.42f);
		buildings.add_box(c + Vector3(0, 0.29f, 0.66f), Vector3(0.76f, 0.05f, 0.28f), own_col, 5.0f, 0.1f);
		buildings.add_box(c + Vector3(0, 0.15f, 0.595f), Vector3(0.62f, 0.26f, 0.03f), lobby_glow, 6.0f, 0.72f);
		add_hq_fountain(-0.10f, 0.80f, 0.76f, 0.20f);
		add_hq_flagpole(-0.62f, 0.78f, 1.02f, own_col);
		add_hq_flagpole( 0.62f, 0.78f, 1.02f, own_col);
		add_hq_flagpole( 0.42f, 0.78f, 0.92f, Color(0.92f, 0.92f, 0.90f));
		buildings.add_foliage_cluster(c + Vector3(-0.56f, 0.43f, 0.36f), 0.11f, 0.10f, 0.11f, 7, hedge_c, 3.0f);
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
	ClassDB::bind_method(D_METHOD("spawn_hq_showcase_at", "tx", "ty"), &OpenTTDWorld3D::spawn_hq_showcase_at);
	ClassDB::bind_method(D_METHOD("setup_urbanist_demo"), &OpenTTDWorld3D::setup_urbanist_demo);
	ClassDB::bind_method(D_METHOD("open_urbanist_window", "mode", "arg1", "arg2"), &OpenTTDWorld3D::open_urbanist_window);
	ClassDB::bind_method(D_METHOD("get_tile_info", "tx", "ty"), &OpenTTDWorld3D::get_tile_info);
	ClassDB::bind_method(D_METHOD("is_world_ready"), &OpenTTDWorld3D::is_world_ready);
	ClassDB::bind_method(D_METHOD("set_season_override", "phase"), &OpenTTDWorld3D::set_season_override);
	ClassDB::bind_method(D_METHOD("get_season_phase"), &OpenTTDWorld3D::get_season_phase);
	ClassDB::bind_method(D_METHOD("get_season_name"), &OpenTTDWorld3D::get_season_name);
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
	this->last_pushed_season_phase = -1.0f;
	this->UpdateSeasonVisuals(0.0);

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

	// Generate seamless procedural PBR micro-detail, wave normal & seafoam maps once
	if (this->surface_detail_tex.is_null()) this->surface_detail_tex = MakeSeamlessDetailAtlas(512);
	if (this->water_normal_tex.is_null()) this->water_normal_tex = MakeSeamlessWaterNormalMap(512);
	if (this->foam_tex.is_null()) this->foam_tex = MakeSeamlessFoamTexture(256);

	Ref<Shader> terrain_shader = loader->load("res://shaders/openttd_terrain_3d.gdshader");
	this->terrain_mat.instantiate();
	if (terrain_shader.is_valid()) this->terrain_mat->set_shader(terrain_shader);
	this->terrain_mat->set_shader_parameter("surface_detail_tex", this->surface_detail_tex);
	this->terrain_mat->set_shader_parameter("use_detail_textures", 1.0f);
	this->terrain_mat->set_shader_parameter("sea_level", kWaterSurfaceOffset);

	Ref<Shader> water_shader = loader->load("res://shaders/openttd_water_3d.gdshader");
	this->water_mat.instantiate();
	if (water_shader.is_valid()) this->water_mat->set_shader(water_shader);
	this->water_mat->set_shader_parameter("water_normal_tex", this->water_normal_tex);
	this->water_mat->set_shader_parameter("foam_tex", this->foam_tex);
	this->water_mat->set_shader_parameter("surface_detail_tex", this->surface_detail_tex);
	this->water_mat->set_shader_parameter("use_detail_textures", 1.0f);

	Ref<Shader> building_shader = loader->load("res://shaders/openttd_building_3d.gdshader");
	this->building_mat.instantiate();
	if (building_shader.is_valid()) this->building_mat->set_shader(building_shader);
	this->building_mat->set_shader_parameter("surface_detail_tex", this->surface_detail_tex);
	this->building_mat->set_shader_parameter("use_detail_textures", 1.0f);

	Ref<Shader> vehicle_shader = loader->load("res://shaders/openttd_vehicle_3d.gdshader");
	this->vehicle_mat.instantiate();
	if (vehicle_shader.is_valid()) this->vehicle_mat->set_shader(vehicle_shader);
	this->vehicle_mat->set_shader_parameter("surface_detail_tex", this->surface_detail_tex);
	this->vehicle_mat->set_shader_parameter("use_detail_textures", 1.0f);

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
	this->metro_active_mat->set_shader_parameter("surface_detail_tex", this->surface_detail_tex);
	this->metro_active_mat->set_shader_parameter("use_detail_textures", 1.0f);

	this->metro_dim_mat.instantiate();
	this->metro_dim_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	this->metro_dim_mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
	this->metro_dim_mat->set_albedo(Color(0.36f, 0.44f, 0.60f, 1.0f));
}

void OpenTTDWorld3D::SetupEnvironmentAndLights()
{
	ResourceLoader *loader = ResourceLoader::get_singleton();
	Ref<Shader> sky_shader = loader->load("res://shaders/openttd_sky.gdshader");
	this->sky_mat.instantiate();
	if (sky_shader.is_valid()) this->sky_mat->set_shader(sky_shader);
	this->sky_mat->set_shader_parameter("sky_top_color", Color(0.08f, 0.28f, 0.74f));
	this->sky_mat->set_shader_parameter("sky_horizon_color", Color(0.66f, 0.82f, 0.97f));
	this->sky_mat->set_shader_parameter("ground_horizon_color", Color(0.64f, 0.79f, 0.94f));
	this->sky_mat->set_shader_parameter("ground_bottom_color", Color(0.44f, 0.60f, 0.76f));
	this->sky_mat->set_shader_parameter("cloud_coverage", 0.48f);
	if (this->surface_detail_tex.is_valid()) {
		this->sky_mat->set_shader_parameter("surface_detail_tex", this->surface_detail_tex);
		this->sky_mat->set_shader_parameter("use_detail_textures", 1.0f);
	}

	Ref<Sky> sky;
	sky.instantiate();
	sky->set_material(this->sky_mat);

	this->env_res.instantiate();
	this->env_res->set_background(Environment::BG_SKY);
	this->env_res->set_sky(sky);
	this->env_res->set_ambient_source(Environment::AMBIENT_SOURCE_SKY);
	this->env_res->set_ambient_light_energy(0.34f);
	this->env_res->set_ambient_light_sky_contribution(0.66f);
	// Film-grade AgX tonemapping with crisp contrast & warm-vs-cool depth!
	this->env_res->set_tonemapper(Environment::TONE_MAPPER_AGX);
	this->env_res->set_tonemap_exposure(1.06f);
	this->env_res->set_tonemap_agx_white(11.5f);
	this->env_res->set_tonemap_agx_contrast(1.22f);
	// Rich contact occlusion in corners, under trees, retaining walls & curbs
	this->env_res->set_ssao_enabled(true);
	this->env_res->set_ssao_radius(0.85f);
	this->env_res->set_ssao_intensity(1.95f);
	this->env_res->set_ssao_power(1.45f);
	this->env_res->set_ssao_detail(0.85f);
	// Real Screen-Space Indirect Lighting: sunlit brick, meadows & timber bounce soft color into shadows!
	this->env_res->set_ssil_enabled(true);
	this->env_res->set_ssil_radius(3.4f);
	this->env_res->set_ssil_intensity(0.75f);
	this->env_res->set_ssil_sharpness(0.88f);
	this->env_res->set_ssil_normal_rejection(1.0f);
	// Subtle Screen-Space Reflections on skyscraper glass & calm coastal harbors
	this->env_res->set_ssr_enabled(true);
	this->env_res->set_ssr_max_steps(40);
	this->env_res->set_ssr_fade_in(0.18f);
	this->env_res->set_ssr_fade_out(2.0f);
	this->env_res->set_ssr_depth_tolerance(0.28f);
	// Restrained HDR glow so warm windows, beacons, headlights & flares softly bloom without washing out snow
	this->env_res->set_glow_enabled(true);
	this->env_res->set_glow_intensity(0.32f);
	this->env_res->set_glow_strength(0.72f);
	this->env_res->set_glow_bloom(0.03f);
	this->env_res->set_glow_hdr_bleed_threshold(1.15f);
	this->env_res->set_glow_blend_mode(Environment::GLOW_BLEND_MODE_SOFTLIGHT);
	this->env_res->set_glow_normalized(true);
	// Crisp sunlit atmospheric aerial haze (keeps sky clouds crisp!)
	this->env_res->set_fog_enabled(true);
	this->env_res->set_fog_mode(Environment::FOG_MODE_EXPONENTIAL);
	this->env_res->set_fog_density(0.00105f);
	this->env_res->set_fog_aerial_perspective(0.42f);
	this->env_res->set_fog_sun_scatter(0.28f);
	this->env_res->set_fog_sky_affect(0.08f);
	this->env_res->set_fog_light_color(Color(0.68f, 0.82f, 0.97f));
	// Balanced cinematic finish (vibrant sunlit meadows without oversaturating snow!)
	this->env_res->set_adjustment_enabled(true);
	this->env_res->set_adjustment_brightness(1.01f);
	this->env_res->set_adjustment_contrast(1.09f);
	this->env_res->set_adjustment_saturation(1.15f);

	this->world_env = memnew(WorldEnvironment);
	this->world_env->set_name("WorldEnvironment");
	this->world_env->set_environment(this->env_res);
	this->add_child(this->world_env);

	this->sun_light = memnew(DirectionalLight3D);
	this->sun_light->set_name("SunLight");
	this->sun_light->set_rotation_degrees(Vector3(-33.0f, 44.0f, 0.0f));
	this->sun_light->set_color(Color(1.0f, 0.92f, 0.78f));
	this->sun_light->set_param(Light3D::PARAM_ENERGY, 1.92f);
	this->sun_light->set_shadow(true);
	this->sun_light->set_shadow_mode(DirectionalLight3D::SHADOW_PARALLEL_4_SPLITS);
	this->sun_light->set_blend_splits(true);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, 125.0f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_SPLIT_1_OFFSET, 0.065f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_SPLIT_2_OFFSET, 0.19f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_SPLIT_3_OFFSET, 0.46f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_BLUR, 1.65f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_BIAS, 0.085f);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_NORMAL_BIAS, 1.85f);
	this->add_child(this->sun_light);

	this->fill_light = memnew(DirectionalLight3D);
	this->fill_light->set_name("FillLight");
	this->fill_light->set_rotation_degrees(Vector3(-30.0f, -136.0f, 0.0f));
	this->fill_light->set_color(Color(0.58f, 0.76f, 1.0f));
	this->fill_light->set_param(Light3D::PARAM_ENERGY, 0.30f);
	this->fill_light->set_shadow(false);
	this->add_child(this->fill_light);
}

void OpenTTDWorld3D::RebuildOceanSkirt()
{
	if (!this->meta.has_valid_map || this->meta.size_x == 0 || this->meta.size_y == 0) return;
	if (this->ocean_skirt_mesh == nullptr) {
		this->ocean_skirt_mesh = memnew(MeshInstance3D);
		this->ocean_skirt_mesh->set_name("HorizonOceanSkirt");
		this->ocean_skirt_mesh->set_layer_mask(1u);
		this->ocean_skirt_mesh->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
		if (this->water_mat.is_valid()) {
			this->ocean_skirt_mesh->set_material_override(this->water_mat);
		}
		this->add_child(this->ocean_skirt_mesh);
	}
	float mx = static_cast<float>(this->meta.size_x) - 1.0f;
	float mz = static_cast<float>(this->meta.size_y) - 1.0f;
	float y = kWaterSurfaceOffset - 0.002f;
	float ext = 280.0f;
	Color deep_c(0.11f, 0.44f, 0.68f);
	MeshData md;
	auto add_skirt = [&](float ax, float az, float bx, float bz) {
		Vector3 p0(ax, y, az), p1(bx, y, az), p2(bx, y, bz), p3(ax, y, bz);
		md.add_quad_facing(p0, p1, p2, p3, Vector3(0, 1, 0), deep_c,
			Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), 0.0f, 0.0f);
	};
	// OpenTTD keeps a 1-tile MP_VOID border on all 4 edges (tx==0, ty==0, max_x, max_y): tile flush to [1..mx] x [1..mz]
	add_skirt(-ext, -ext, mx + ext + 1.0f, 1.0f);
	add_skirt(-ext, mz,   mx + ext + 1.0f, mz + ext + 1.0f);
	add_skirt(-ext, 1.0f, 1.0f,            mz);
	add_skirt(mx,   1.0f, mx + ext + 1.0f, mz);
	this->ocean_skirt_mesh->set_mesh(md.build_mesh());
	this->ocean_skirt_mesh->set_visible(!this->underground_view_enabled);
}

void OpenTTDWorld3D::UpdateClimateVisuals(Godot3DClimate climate)
{
	(void)climate;
	this->last_pushed_season_phase = -1.0f;
	this->UpdateSeasonVisuals(0.0);
}

void OpenTTDWorld3D::set_season_override(float phase)
{
	if (phase < 0.0f) {
		this->season_override = -1.0f;
	} else {
		float p = std::fmod(phase, 1.0f);
		if (p < 0.0f) p += 1.0f;
		this->season_override = p;
	}
	this->last_pushed_season_phase = -1.0f;
	this->UpdateSeasonVisuals(0.0);
}

float OpenTTDWorld3D::get_season_phase() const
{
	return this->current_season_phase;
}

String OpenTTDWorld3D::get_season_name() const
{
	return String::utf8(SeasonNameFromPhase(this->current_season_phase));
}

void OpenTTDWorld3D::UpdateSeasonVisuals(double delta)
{
	(void)delta;
	float target_phase = (this->season_override >= 0.0f)
		? this->season_override
		: (this->meta.has_valid_map ? this->meta.season_phase : 0.45f);
	target_phase = std::fmod(target_phase, 1.0f);
	if (target_phase < 0.0f) target_phase += 1.0f;
	this->current_season_phase = target_phase;

	if (this->last_pushed_season_phase >= 0.0f) {
		float dp = std::abs(target_phase - this->last_pushed_season_phase);
		dp = std::min(dp, 1.0f - dp);
		if (dp <= 0.001f) return;
	}
	this->last_pushed_season_phase = target_phase;

	Godot3DClimate climate = this->meta.has_valid_map ? this->meta.climate : Godot3DClimate::Temperate;
	SeasonWeights sw = ComputeSeasonWeights(target_phase, climate);
	GetWorldLifeState(this->get_instance_id()).season = sw;

	auto push_uniforms = [&](const Ref<ShaderMaterial> &mat) {
		if (mat.is_null()) return;
		mat->set_shader_parameter("season_phase", target_phase);
		mat->set_shader_parameter("season_winter", sw.winter);
		mat->set_shader_parameter("season_spring", sw.spring);
		mat->set_shader_parameter("season_summer", sw.summer);
		mat->set_shader_parameter("season_autumn", sw.autumn);
		mat->set_shader_parameter("crop_growth", sw.crop_growth);
	};
	push_uniforms(this->terrain_mat);
	push_uniforms(this->building_mat);
	push_uniforms(this->water_mat);
	push_uniforms(this->vehicle_mat);

	if (this->sky_mat.is_null() || this->env_res.is_null()) return;
	const ClimateBaseAtmosphere base = GetClimateBaseAtmosphere(climate);

	Color sky_top = base.sky_top
		.lerp(Color(0.24f, 0.48f, 0.88f), sw.winter * 0.56f)
		.lerp(Color(0.14f, 0.46f, 0.94f), sw.spring * 0.40f)
		.lerp(Color(0.22f, 0.42f, 0.78f), sw.autumn * 0.46f);
	Color sky_hor = base.sky_horizon
		.lerp(Color(0.82f, 0.89f, 0.98f), sw.winter * 0.62f)
		.lerp(Color(0.76f, 0.89f, 0.99f), sw.spring * 0.38f)
		.lerp(Color(0.98f, 0.80f, 0.62f), sw.autumn * 0.78f);
	Color fog_col = base.fog_color
		.lerp(Color(0.82f, 0.89f, 0.98f), sw.winter * 0.62f)
		.lerp(Color(0.75f, 0.88f, 0.98f), sw.spring * 0.34f)
		.lerp(Color(0.96f, 0.78f, 0.60f), sw.autumn * 0.72f);
	// Match lower hemisphere (visible behind map edges from downward iso cameras!) cleanly per season — zero olive/khaki mud!
	Color gnd_hor = sky_hor
		.lerp(Color(0.96f, 0.80f, 0.62f), sw.autumn * 0.82f)
		.lerp(Color(0.80f, 0.88f, 0.97f), sw.winter * 0.55f);
	Color gnd_bot = Color(0.58f, 0.72f, 0.86f)
		.lerp(Color(0.86f, 0.68f, 0.52f), sw.autumn * 0.85f)
		.lerp(Color(0.72f, 0.82f, 0.93f), sw.winter * 0.65f)
		.lerp(Color(0.62f, 0.78f, 0.91f), sw.spring * 0.45f);
		float fog_dens = std::max(0.0007f, base.fog_density * 0.78f + 0.00042f * sw.winter - 0.00020f * sw.spring + 0.00032f * sw.autumn);

	this->sky_mat->set_shader_parameter("sky_top_color", sky_top);
	this->sky_mat->set_shader_parameter("sky_horizon_color", sky_hor);
	this->sky_mat->set_shader_parameter("ground_horizon_color", gnd_hor);
	this->sky_mat->set_shader_parameter("ground_bottom_color", gnd_bot);
	this->sky_mat->set_shader_parameter("cloud_coverage", std::clamp(0.48f + 0.14f * sw.winter + 0.06f * sw.autumn - 0.04f * sw.summer, 0.34f, 0.68f));
	Color cloud_lit = Color(1.00f, 0.98f, 0.94f)
		.lerp(Color(0.95f, 0.97f, 1.00f), sw.winter * 0.70f)
		.lerp(Color(1.00f, 0.89f, 0.76f), sw.autumn * 0.72f);
	Color cloud_shd = Color(0.54f, 0.63f, 0.78f)
		.lerp(Color(0.62f, 0.69f, 0.82f), sw.winter * 0.60f)
		.lerp(Color(0.64f, 0.56f, 0.56f), sw.autumn * 0.65f);
	this->sky_mat->set_shader_parameter("cloud_lit_color", cloud_lit);
	this->sky_mat->set_shader_parameter("cloud_shadow_color", cloud_shd);
	this->env_res->set_fog_light_color(fog_col);
	this->env_res->set_fog_density(fog_dens);
	this->env_res->set_fog_sun_scatter(0.26f + 0.20f * sw.autumn);

	// Crisp matte snow in Winter; bright golden warmth in Autumn; airy clarity in Spring/Summer (AgX tuned)
	this->env_res->set_tonemap_exposure(1.06f - 0.09f * sw.winter + 0.02f * sw.spring + 0.06f * sw.autumn);
	this->env_res->set_glow_intensity(0.32f - 0.08f * sw.winter + 0.04f * sw.autumn);
	this->env_res->set_glow_hdr_bleed_threshold(1.15f + 0.16f * sw.winter);

	if (this->sun_light != nullptr) {
		// Distinct season lighting: Summer crisp afternoon, Spring morning, Autumn golden-hour, Winter Nordic
		float sun_pitch = -34.0f + sw.winter * 8.0f + sw.spring * 3.0f + sw.autumn * 6.0f;
		float sun_yaw   =  44.0f - sw.winter * 16.0f - sw.spring * 8.0f + sw.autumn * 14.0f;
		this->sun_light->set_rotation_degrees(Vector3(sun_pitch, sun_yaw, 0.0f));
		Color sun_col = base.sun_color
			.lerp(Color(0.92f, 0.96f, 1.00f), sw.winter * 0.64f)
			.lerp(Color(1.00f, 0.96f, 0.88f), sw.spring * 0.42f)
			.lerp(Color(1.00f, 0.80f, 0.50f), sw.autumn * 0.82f);
		float sun_en = base.sun_energy * 1.18f * (1.0f - 0.14f * sw.winter + 0.12f * sw.autumn + 0.04f * sw.spring);
		this->sun_light->set_color(sun_col);
		this->sun_light->set_param(Light3D::PARAM_ENERGY, sun_en);
		Vector3 sun_dir = this->sun_light->get_global_transform().basis.get_column(2).normalized();
		this->sky_mat->set_shader_parameter("sun_dir", sun_dir);
		this->sky_mat->set_shader_parameter("sun_color", sun_col);
	}
	if (this->fill_light != nullptr) {
		Color fill_col = base.fill_color
			.lerp(Color(0.64f, 0.78f, 1.00f), sw.winter * 0.62f)
			.lerp(Color(0.68f, 0.84f, 1.00f), sw.spring * 0.25f)
			.lerp(Color(0.90f, 0.74f, 0.58f), sw.autumn * 0.58f);
		this->fill_light->set_color(fill_col);
		this->fill_light->set_param(Light3D::PARAM_ENERGY, base.fill_energy + 0.08f * sw.winter + 0.10f * sw.autumn);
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
	{ // Replace built-in Effects with soft shadowless radial billboard puffs on Layer 1 only!
		Ref<ImageTexture> eff_tex = MakeSoftSmokeTexture(64);
		Ref<StandardMaterial3D> eff_mat = MakeSoftSmokeMaterial(eff_tex);
		Ref<ArrayMesh> eff_quad = BuildBillboardQuadMesh();
		Ref<MultiMesh> mm;
		mm.instantiate();
		mm->set_transform_format(MultiMesh::TRANSFORM_3D);
		mm->set_use_colors(true);
		mm->set_use_custom_data(false);
		mm->set_mesh(eff_quad);
		mm->set_instance_count(64);
		mm->set_visible_instance_count(0);

		MultiMeshInstance3D *inst = memnew(MultiMeshInstance3D);
		inst->set_name("Effects");
		inst->set_multimesh(mm);
		inst->set_material_override(eff_mat);
		inst->set_layer_mask(1u);
		inst->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
		this->add_child(inst);
		this->mm_effect = inst;
	}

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
	WorldLifeState &life = GetWorldLifeState(this->get_instance_id());
	life.chunk_anchors.clear();
	life.vehicles.clear();
	ResetWildlifeState(life.wildlife);
	life.filtered_wildlife_anchors.clear();
	life.waterfowl_wakes.clear();
	life.wildlife_filter_dirty = true;
	life.wildlife_last_chunks_rebuilt = -1;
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
		this->RebuildOceanSkirt();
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
	this->UpdateSeasonVisuals(delta);
	UpdateWorldLife(this, this->get_instance_id(), this->cam_target, this->cam_distance, this->underground_view_enabled, delta);
	UpdateWorldWildlife(this, this->get_instance_id(), this->cam_target, this->cam_distance,
		static_cast<int>(this->meta.climate), static_cast<int>(this->meta.size_x), static_cast<int>(this->meta.size_y),
		this->chunks_rebuilt_total, this->underground_view_enabled, delta);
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
		WorldLifeState &life = GetWorldLifeState(this->get_instance_id());
		for (auto it = this->chunks.begin(); it != this->chunks.end(); ) {
			if (this->frame_seq - it->second.last_seen_frame > 180) {
				life.chunk_anchors.erase(it->first);
				life.wildlife_filter_dirty = true;
				if (it->second.root != nullptr) it->second.root->queue_free();
				it = this->chunks.erase(it);
			} else {
				++it;
			}
		}
	}
}

static float RiverHash2(int ix, int iz)
{
	uint32_t h = static_cast<uint32_t>(ix) * 374761393u + static_cast<uint32_t>(iz) * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return static_cast<float>((h ^ (h >> 16)) & 0xffffu) * (1.0f / 65535.0f);
}

static float RiverSmoothNoise(float x, float z)
{
	int ix = static_cast<int>(std::floor(x));
	int iz = static_cast<int>(std::floor(z));
	float fx = x - static_cast<float>(ix);
	float fz = z - static_cast<float>(iz);
	fx = fx * fx * (3.0f - 2.0f * fx);
	fz = fz * fz * (3.0f - 2.0f * fz);
	float a = RiverHash2(ix, iz);
	float b = RiverHash2(ix + 1, iz);
	float c = RiverHash2(ix, iz + 1);
	float d = RiverHash2(ix + 1, iz + 1);
	float ab = a + (b - a) * fx;
	float cd = c + (d - c) * fx;
	return ab + (cd - ab) * fz;
}

static bool IsNaturalRiverTile(const Godot3DTileData &td)
{
	return td.tile_class == Godot3DTileClass::Water && td.water_class == 2 && td.water_kind != 2;
}

static bool IsNaturalBankLandTile(const Godot3DTileData &nbr)
{
	if (nbr.foundation_type != 0 || nbr.has_road || nbr.has_tram || nbr.rail_bits != 0 || nbr.bridge_above || IsSquarePlazaTile(nbr)) return false;
	return nbr.tile_class == Godot3DTileClass::Clear || nbr.tile_class == Godot3DTileClass::Trees;
}

constexpr float kRiverLandRecess = 0.30f;

static bool CanCarveBankIntoLand(const Godot3DTileData &nbr)
{
	return IsNaturalBankLandTile(nbr) && nbr.ground_kind != 3;
}

static float RiverSmoothStep01(float x)
{
	float t = std::clamp(x, 0.0f, 1.0f);
	return t * t * (3.0f - 2.0f * t);
}

static float EvalRiverBankShoreOffset(float wx, float wz, const Vector3 &inward)
{
	// Sweeping river centerline meander (wavelength ~5-7 tiles) + asymmetric scalloped coves
	// Opposite banks shift in the same world direction so even 1-tile streams visibly snake across grid edges!
	float n_low = RiverSmoothNoise(wx * 0.28f + 3.1f, wz * 0.28f + 7.9f) - 0.5f;
	float n_mid = RiverSmoothNoise(wx * 0.62f + 11.4f, wz * 0.62f + 2.7f) - 0.5f;
	float phase_main = wx * 0.85f + wz * 0.72f + n_low * 3.2f;
	float phase_perp = wz * 0.92f - wx * 0.68f + n_low * 2.4f + 1.3f;
	float sway = (std::sin(phase_main) * 0.68f + std::sin(phase_perp) * 0.32f) * 0.24f;
	float dir_sign = ((inward.x + inward.z) >= 0.0f) ? 1.0f : -1.0f;
	float bank_phase = (wx * 1.18f - wz * 1.07f) * dir_sign + n_mid * 3.0f;
	float lobe = std::sin(bank_phase) * 0.078f + n_mid * 0.095f;
	// Smooth tanh soft-knee keeps bounds [-0.19, +0.26] with zero flat-clipped crests!
	float raw = (sway * dir_sign + lobe) / 0.225f;
	return 0.035f + 0.225f * std::tanh(raw);
}

static float EvalRiverEdgeRecess(float t, float t0, float t1, bool r0_active, bool r1_active, bool can_carve)
{
	if (!can_carve) return 0.0f;
	if (!r0_active && !r1_active && (t1 - t0) < 0.45f) return 0.0f;
	float w0 = r0_active ? 1.0f : RiverSmoothStep01((t - t0) / 0.36f);
	float w1 = r1_active ? 1.0f : RiverSmoothStep01((t1 - t) / 0.36f);
	return kRiverLandRecess * std::min(w0, w1);
}

static void EvalRiverBankProfile(float wx, float wz, const Vector3 &inward, float &out_grass, float &out_shore, float &out_toe)
{
	float s_w = std::clamp(EvalRiverBankShoreOffset(wx, wz, inward), 0.11f, 0.22f);
	out_grass = s_w - 0.04f;
	out_shore = s_w + 0.02f;
	out_toe   = s_w + 0.10f;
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

	ChunkLifeAnchors &life_anchors = GetWorldLifeState(this->get_instance_id()).chunk_anchors[MakeChunkKey(chunk.cx, chunk.cy)];
	life_anchors = ChunkLifeAnchors{};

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

	auto get_water_base_color = [](const Godot3DTileData &wt) -> Color {
		if (wt.tile_class == Godot3DTileClass::Coast) return Color(0.18f, 0.56f, 0.72f);
		if (wt.water_class == 1) return Color(0.14f, 0.50f, 0.72f); // Canal
		if (wt.water_class == 2) return Color(0.16f, 0.56f, 0.74f); // River
		return Color(0.11f, 0.44f, 0.68f); // Deep sea
	};

	auto sample_water_color_corner = [&](int gx, int gy, float target_y, const Color &fallback) -> Color {
		float r = 0.0f, g = 0.0f, b = 0.0f;
		int count = 0;
		const int offsets[4][3] = {
			{gx - 1, gy - 1, 2},
			{gx,     gy - 1, 3},
			{gx - 1, gy,     1},
			{gx,     gy,     0},
		};
		for (int i = 0; i < 4; i++) {
			const Godot3DTileData &nt = get_padded(offsets[i][0], offsets[i][1]);
			if (!IsWaterSurfaceTile(nt)) continue;
			float nwa = 0.0f, nwb = 0.0f, nwc = 0.0f, nwd = 0.0f;
			GetWaterCornerHeights(nt, nwa, nwb, nwc, nwd);
			float corner_y = (offsets[i][2] == 0) ? nwa : (offsets[i][2] == 1 ? nwb : (offsets[i][2] == 2 ? nwc : nwd));
			if (std::abs(corner_y - target_y) < 0.08f) {
				Color nc = get_water_base_color(nt);
				r += nc.r; g += nc.g; b += nc.b;
				count++;
			}
		}
		if (count == 0) return fallback;
		float inv = 1.0f / static_cast<float>(count);
		return Color(r * inv, g * inv, b * inv, 1.0f);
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

		Color wcA = sample_water_color_corner(lx,     ly,     wa,   wc);
		Color wcB = sample_water_color_corner(lx + 1, ly,     wb,   wc);
		Color wcC = sample_water_color_corner(lx + 1, ly + 1, wc_y, wc);
		Color wcD = sample_water_color_corner(lx,     ly + 1, wd,   wc);

		bool has_flow = (tile_f.length_squared() > 1e-4f || wfA.length_squared() > 1e-4f ||
		                 wfB.length_squared() > 1e-4f || wfC.length_squared() > 1e-4f || wfD.length_squared() > 1e-4f);
		if (has_flow) {
			bool is_flat_corners = (std::abs(wa - wb) < 1e-4f && std::abs(wa - wc_y) < 1e-4f && std::abs(wa - wd) < 1e-4f);
			float wm = is_flat_corners ? wa : (TerrainSurfaceHeight(td, 0.5f, 0.5f, false) + kWaterSurfaceOffset);
			Vector3 pM(x0 + 0.5f, wm, z0 + 0.5f);
			Vector2 uvM(0.5f, 0.5f);
			Color wcM((wcA.r + wcB.r + wcC.r + wcD.r) * 0.25f, (wcA.g + wcB.g + wcC.g + wcD.g) * 0.25f, (wcA.b + wcB.b + wcC.b + wcD.b) * 0.25f, 1.0f);
			water.add_tri_smooth_uv2_vcol(pA, pB, pM, wnA, wnB, tile_n, Vector3(0, 1, 0), wcA, wcB, wcM, uvA, uvB, uvM, wfA, wfB, tile_f);
			water.add_tri_smooth_uv2_vcol(pB, pC, pM, wnB, wnC, tile_n, Vector3(0, 1, 0), wcB, wcC, wcM, uvB, uvC, uvM, wfB, wfC, tile_f);
			water.add_tri_smooth_uv2_vcol(pC, pD, pM, wnC, wnD, tile_n, Vector3(0, 1, 0), wcC, wcD, wcM, uvC, uvD, uvM, wfC, wfD, tile_f);
			water.add_tri_smooth_uv2_vcol(pD, pA, pM, wnD, wnA, tile_n, Vector3(0, 1, 0), wcD, wcA, wcM, uvD, uvA, uvM, wfD, wfA, tile_f);
		} else if (std::abs(wa - wc_y) < std::abs(wb - wd)) {
			water.add_tri_smooth_uv2_vcol(pA, pB, pC, wnA, wnB, wnC, Vector3(0, 1, 0), wcA, wcB, wcC, uvA, uvB, uvC, wfA, wfB, wfC);
			water.add_tri_smooth_uv2_vcol(pA, pC, pD, wnA, wnC, wnD, Vector3(0, 1, 0), wcA, wcC, wcD, uvA, uvC, uvD, wfA, wfC, wfD);
		} else {
			water.add_tri_smooth_uv2_vcol(pA, pB, pD, wnA, wnB, wnD, Vector3(0, 1, 0), wcA, wcB, wcD, uvA, uvB, uvD, wfA, wfB, wfD);
			water.add_tri_smooth_uv2_vcol(pB, pC, pD, wnB, wnC, wnD, Vector3(0, 1, 0), wcB, wcC, wcD, uvB, uvC, uvD, wfB, wfC, wfD);
		}
	};

	auto sample_biome_corner = [&](int gx, int gy, const Color &fallback) -> Color {
		float r = 0.0f, g = 0.0f, b = 0.0f;
		int count = 0;
		const int offs[4][2] = {{gx - 1, gy - 1}, {gx, gy - 1}, {gx - 1, gy}, {gx, gy}};
		for (int i = 0; i < 4; i++) {
			int ox = offs[i][0];
			int oy = offs[i][1];
			const Godot3DTileData &nt = get_padded(ox, oy);
			if (!IsNaturalBlendTile(nt)) continue;
			Color nc = ComputeGroundColor(nt, this->meta.climate, base_tx + ox, base_ty + oy);
			r += nc.r; g += nc.g; b += nc.b;
			count++;
		}
		if (count == 0) return fallback;
		float inv = 1.0f / static_cast<float>(count);
		return Color(r * inv, g * inv, b * inv, 1.0f);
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

				// Watertight embankment walls: organic meandering sloped banks for natural rivers, crisp stone quays for canals/locks/towns
				const bool is_nat_river = IsNaturalRiverTile(td);
				bool edge_is_nat[4] = {false, false, false, false};
				bool edge_trim_c0[4] = {false, false, false, false};
				bool edge_trim_c1[4] = {false, false, false, false};
				constexpr float kCoveR = 0.40f;
				constexpr float kHeadlandR = 0.28f;

				if (is_nat_river) {
					for (int ei = 0; ei < 4; ei++) {
						const BankEdgeSpec &be = kBankEdges[ei];
						const Godot3DTileData &nbr = get_padded(lx + be.dx, ly + be.dy);
						if (!IsNaturalBankLandTile(nbr)) continue;
						// Ensure bank height matches top corners cleanly (skip sheer vertical cliffs)
						float top0y = g_corners[be.c0].y;
						float top1y = g_corners[be.c1].y;
						if (top0y > b_corners[be.c0].y + 1e-4f || top1y > b_corners[be.c1].y + 1e-4f) {
							edge_is_nat[ei] = true;
						}
					}
					// Detect convex headland corners on neighboring land tiles (so our bank trims cleanly to match the rounded peninsula!)
					for (int ei = 0; ei < 4; ei++) {
						if (!edge_is_nat[ei]) continue;
						const BankEdgeSpec &be = kBankEdges[ei];
						int nbx = lx + be.dx, nby = ly + be.dy;
						const Godot3DTileData &nbr = get_padded(nbx, nby);
						if (nbr.ground_kind == 3) continue; // keep farm field edges crisp
						int e_prev = (ei + 3) & 3;
						int e_next = (ei + 1) & 3;
						// Shared corner c0 meets nbr edge along dir of e_prev; c1 meets nbr edge along dir of e_next
						const Godot3DTileData &diag_prev = get_padded(nbx + kBankEdges[e_prev].dx, nby + kBankEdges[e_prev].dy);
						const Godot3DTileData &diag_next = get_padded(nbx + kBankEdges[e_next].dx, nby + kBankEdges[e_next].dy);
						if (!edge_is_nat[e_prev] && IsNaturalRiverTile(diag_prev) &&
						    IsNaturalRiverTile(get_padded(lx + kBankEdges[e_prev].dx, ly + kBankEdges[e_prev].dy))) {
							edge_trim_c0[ei] = true;
						}
						if (!edge_is_nat[e_next] && IsNaturalRiverTile(diag_next) &&
						    IsNaturalRiverTile(get_padded(lx + kBankEdges[e_next].dx, ly + kBankEdges[e_next].dy))) {
							edge_trim_c1[ei] = true;
						}
					}
				}

				auto emit_nat_river_strip = [&](const Vector3 &e0, const Vector3 &g0, const Vector3 &s0, const Vector3 &t0,
					const Vector3 &e1, const Vector3 &g1, const Vector3 &s1, const Vector3 &t1,
					const Vector3 &n_e0, const Vector3 &n_e1, const Vector3 &inward,
					const Color &col_grass0, const Color &col_grass1, float upper_mat, float upper_det,
					const Color &pebble_c) {
					Vector3 slope_n = (Vector3(0, 1, 0) + inward * 0.26f).normalized();
					Vector3 bed_n(0, 1, 0);
					// Band 0: upper grassy/snowy bank curving seamlessly from neighbor biome into slope
					terrain.add_tri_smooth_vcol(e0, e1, g1, n_e0, n_e1, slope_n, Vector3(0, 1, 0), col_grass0, col_grass1, col_grass1, uvA, uvB, uvC, upper_mat, upper_det);
					terrain.add_tri_smooth_vcol(e0, g1, g0, n_e0, slope_n, slope_n, Vector3(0, 1, 0), col_grass0, col_grass1, col_grass0, uvA, uvC, uvD, upper_mat, upper_det);
					// Band 1: use upper_mat with vertex-color blend into damp mossy earth (eliminates hard brown stripe & grey winter curb!)
					Color bank_wet0 = col_grass0.lerp(pebble_c, 0.72f);
					Color bank_wet1 = col_grass1.lerp(pebble_c, 0.72f);
					terrain.add_tri_smooth_vcol(g0, g1, s1, slope_n, slope_n, slope_n, Vector3(0, 1, 0), col_grass0, col_grass1, bank_wet1, uvA, uvB, uvC, upper_mat, upper_det);
					terrain.add_tri_smooth_vcol(g0, s1, s0, slope_n, slope_n, slope_n, Vector3(0, 1, 0), col_grass0, bank_wet1, bank_wet0, uvA, uvC, uvD, upper_mat, upper_det);
					// Band 2: submerged riverbed silt landing solidly on recessed bed
					terrain.add_tri_smooth_vcol(s0, s1, t1, slope_n, slope_n, bed_n, Vector3(0, 1, 0), seabed, seabed, seabed, uvA, uvB, uvC, 8.0f, 0.0f);
					terrain.add_tri_smooth_vcol(s0, t1, t0, slope_n, bed_n, bed_n, Vector3(0, 1, 0), seabed, seabed, seabed, uvA, uvC, uvD, 8.0f, 0.0f);
				};

				auto river_edge_col_at = [&](int ei, float t, const Godot3DTileData &nbr) -> Color {
					const BankEdgeSpec &be = kBankEdges[ei];
					Color ca_e = sample_biome_corner(lx + (be.c0 == 1 || be.c0 == 2 ? 1 : 0), ly + (be.c0 >= 2 ? 1 : 0),
						ComputeGroundColor(nbr, this->meta.climate, tx + be.dx, ty + be.dy));
					Color cb_e = sample_biome_corner(lx + (be.c1 == 1 || be.c1 == 2 ? 1 : 0), ly + (be.c1 >= 2 ? 1 : 0),
						ComputeGroundColor(nbr, this->meta.climate, tx + be.dx, ty + be.dy));
					return ca_e.lerp(cb_e, t);
				};

				auto river_upper_mat_for = [&](const Godot3DTileData &nbr, float &out_det) -> float {
					out_det = 0.0f;
					if (nbr.ground_kind == 2) return 2.0f;
					if (nbr.ground_kind == 4) return 3.0f;
					if (nbr.ground_kind == 5) return 4.0f;
					if (nbr.ground_kind == 1 && nbr.tile_class != Godot3DTileClass::Trees) out_det = 0.55f;
					return 0.0f;
				};

				auto edge_norm_at = [&](int ei, float t) -> Vector3 {
					const BankEdgeSpec &be = kBankEdges[ei];
					auto cn = [&](int c) -> Vector3 {
						int gx = lx + ((c == 1 || c == 2) ? 1 : 0);
						int gy = ly + (c >= 2 ? 1 : 0);
						return corner_accum[static_cast<size_t>(gy) * NGRID + gx];
					};
					return cn(be.c0).lerp(cn(be.c1), t).normalized();
				};

				const Color river_pebble_c(0.35f, 0.36f, 0.25f);

				for (int ei = 0; ei < 4; ei++) {
					const BankEdgeSpec &be = kBankEdges[ei];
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

					if (edge_is_nat[ei]) {
						int e_prev = (ei + 3) & 3;
						int e_next = (ei + 1) & 3;
						bool round_c0 = edge_is_nat[e_prev];
						bool round_c1 = edge_is_nat[e_next];
						bool coast_c0 = (get_padded(lx + kBankEdges[e_prev].dx, ly + kBankEdges[e_prev].dy).tile_class == Godot3DTileClass::Coast);
						bool coast_c1 = (get_padded(lx + kBankEdges[e_next].dx, ly + kBankEdges[e_next].dy).tile_class == Godot3DTileClass::Coast);
						float t0 = round_c0 ? kCoveR : (edge_trim_c0[ei] ? kHeadlandR : 0.0f);
						float t1 = round_c1 ? (1.0f - kCoveR) : (edge_trim_c1[ei] ? (1.0f - kHeadlandR) : 1.0f);
						if (t1 <= t0 + 1e-3f) continue;

						bool can_carve = CanCarveBankIntoLand(nbr);
						const Godot3DTileData &r_adj0 = get_padded(lx + kBankEdges[e_prev].dx, ly + kBankEdges[e_prev].dy);
						const Godot3DTileData &l_adj0 = get_padded(lx + be.dx + kBankEdges[e_prev].dx, ly + be.dy + kBankEdges[e_prev].dy);
						const Godot3DTileData &r_adj1 = get_padded(lx + kBankEdges[e_next].dx, ly + kBankEdges[e_next].dy);
						const Godot3DTileData &l_adj1 = get_padded(lx + be.dx + kBankEdges[e_next].dx, ly + be.dy + kBankEdges[e_next].dy);
						bool r0_active = can_carve && !round_c0 && !edge_trim_c0[ei] && !coast_c0 &&
						                 CanCarveBankIntoLand(l_adj0) && IsNaturalRiverTile(r_adj0);
						bool r1_active = can_carve && !round_c1 && !edge_trim_c1[ei] && !coast_c1 &&
						                 CanCarveBankIntoLand(l_adj1) && IsNaturalRiverTile(r_adj1);

						float upper_det = 0.0f;
						float upper_mat = river_upper_mat_for(nbr, upper_det);
						constexpr int N_SEG = 10;
						const Color coast_sand_c(0.74f, 0.69f, 0.49f);
						const Color water_base_c(0.16f, 0.56f, 0.74f);
						const int gc0x = lx + ((be.c0 == 1 || be.c0 == 2) ? 1 : 0);
						const int gc0y = ly + (be.c0 >= 2 ? 1 : 0);
						const int gc1x = lx + ((be.c1 == 1 || be.c1 == 2) ? 1 : 0);
						const int gc1y = ly + (be.c1 >= 2 ? 1 : 0);
						Vector3 wn_e0, wn_e1; Vector2 wf_e0, wf_e1;
						sample_water_corner(gc0x, gc0y, g_corners[be.c0].y + kWaterSurfaceOffset, wn_e0, wf_e0);
						sample_water_corner(gc1x, gc1y, g_corners[be.c1].y + kWaterSurfaceOffset, wn_e1, wf_e1);
						Color wc_e0 = sample_water_color_corner(gc0x, gc0y, g_corners[be.c0].y + kWaterSurfaceOffset, water_base_c);
						Color wc_e1 = sample_water_color_corner(gc1x, gc1y, g_corners[be.c1].y + kWaterSurfaceOffset, water_base_c);
						float nbr_x0 = static_cast<float>(tx + be.dx);
						float nbr_z0 = static_cast<float>(ty + be.dy);
						auto eval_nbr_y = [&](const Vector3 &p, float fallback_y) -> float {
							if (!can_carve) return fallback_y;
							float u = std::clamp(p.x - nbr_x0, 0.0f, 1.0f);
							float v = std::clamp(p.z - nbr_z0, 0.0f, 1.0f);
							return TerrainSurfaceHeight(nbr, u, v, false);
						};

						auto eval_pt = [&](float t, Vector3 &pe, Vector3 &p_bnd, Vector3 &p_lip, Vector3 &pg, Vector3 &ps, Vector3 &pt_v, float &out_d_shore, float &out_recess, float &out_sand_w) {
							pe = top0.lerp(top1, t);
							float recess = EvalRiverEdgeRecess(t, t0, t1, r0_active, r1_active, can_carve);
							float s_w_raw = EvalRiverBankShoreOffset(pe.x, pe.z, be.inward);
							float s_w_min = -recess + 0.11f;
							float s_w_max = (round_c0 || round_c1 || edge_trim_c0[ei] || edge_trim_c1[ei]) ? 0.22f : 0.26f;
							float s_w = std::clamp(s_w_raw, s_w_min, s_w_max);
							float sand_w = 0.0f;
							// Gently flare bank into sandy coastal mouth instead of cutting a hard notch
							if (coast_c0 && t < 0.40f) {
								float w = RiverSmoothStep01(t / 0.40f);
								s_w = s_w * w + 0.04f * (1.0f - w);
								sand_w = std::max(sand_w, (1.0f - w) * 0.85f);
							}
							if (coast_c1 && t > 0.60f) {
								float w = RiverSmoothStep01((1.0f - t) / 0.40f);
								s_w = s_w * w + 0.04f * (1.0f - w);
								sand_w = std::max(sand_w, (1.0f - w) * 0.85f);
							}
							float d_lip = std::max(-recess, s_w - 0.11f);
							float d_bank = std::max(-recess, s_w - 0.04f);
							float d_shore = s_w + 0.02f;
							float d_toe = s_w + 0.10f;
							p_bnd = pe - be.inward * recess; p_bnd.y = (recess > 1e-4f) ? eval_nbr_y(p_bnd, pe.y) : pe.y;
							p_lip = pe + be.inward * d_lip; p_lip.y = (d_lip < -1e-4f) ? eval_nbr_y(p_lip, pe.y) : pe.y;
							float bank_y = std::max(pe.y + kWaterSurfaceOffset + 0.026f, p_lip.y - 0.030f);
							pg = pe + be.inward * d_bank; pg.y = bank_y;
							ps = pe + be.inward * d_shore; ps.y = pe.y + kWaterSurfaceOffset - 0.016f;
							pt_v = pe + be.inward * d_toe; pt_v.y = pe.y + kWaterBedOffset;
							out_d_shore = d_shore;
							out_recess = recess;
							out_sand_w = sand_w;
						};

						Vector3 pe0, pbnd0, plip0, pg0, ps0, pt0; float ds0 = 0.0f, rec0 = 0.0f, sw0 = 0.0f;
						eval_pt(t0, pe0, pbnd0, plip0, pg0, ps0, pt0, ds0, rec0, sw0);
						Vector3 n0 = edge_norm_at(ei, t0);
						Color cg0 = river_edge_col_at(ei, t0, nbr).lerp(coast_sand_c, sw0);
						for (int si = 1; si <= N_SEG; si++) {
							float ts = t0 + (t1 - t0) * (static_cast<float>(si) / static_cast<float>(N_SEG));
							Vector3 pe1, pbnd1, plip1, pg1, ps1, pt1; float ds1 = 0.0f, rec1 = 0.0f, sw1 = 0.0f;
							eval_pt(ts, pe1, pbnd1, plip1, pg1, ps1, pt1, ds1, rec1, sw1);
							Vector3 n1 = edge_norm_at(ei, ts);
							Color cg1 = river_edge_col_at(ei, ts, nbr).lerp(coast_sand_c, sw1);
							// Flat meadow continuation from land recess seam to curved bank lip (zero gap when river carves into meadow!)
							if (plip0.distance_squared_to(pbnd0) > 1e-6f || plip1.distance_squared_to(pbnd1) > 1e-6f) {
								terrain.add_tri_smooth_vcol(pbnd0, pbnd1, plip1, n0, n1, n1, Vector3(0, 1, 0), cg0, cg1, cg1, uvA, uvB, uvC, upper_mat, upper_det);
								terrain.add_tri_smooth_vcol(pbnd0, plip1, plip0, n0, n1, n0, Vector3(0, 1, 0), cg0, cg1, cg0, uvA, uvC, uvD, upper_mat, upper_det);
							}
							emit_nat_river_strip(plip0, pg0, ps0, pt0, plip1, pg1, ps1, pt1, n0, n1, be.inward, cg0, cg1, upper_mat, upper_det, river_pebble_c);
							// Extend water sheet & riverbed seamlessly beneath any carved bay extending past grid line (d_shore < 0)
							float wext0 = std::min(0.0f, std::max(-rec0 + 0.02f, ds0 - 0.08f));
							float wext1 = std::min(0.0f, std::max(-rec1 + 0.02f, ds1 - 0.08f));
							if (wext0 < -1e-4f || wext1 < -1e-4f) {
								float t_prev = t0 + (t1 - t0) * (static_cast<float>(si - 1) / static_cast<float>(N_SEG));
								Vector3 wn0 = wn_e0.lerp(wn_e1, t_prev).normalized();
								Vector3 wn1 = wn_e0.lerp(wn_e1, ts).normalized();
								Vector2 wf0 = wf_e0.lerp(wf_e1, t_prev);
								Vector2 wf1 = wf_e0.lerp(wf_e1, ts);
								Color wc0 = wc_e0.lerp(wc_e1, t_prev);
								Color wc1 = wc_e0.lerp(wc_e1, ts);
								Vector3 wp0(pe0.x, pe0.y + kWaterSurfaceOffset, pe0.z);
								Vector3 wp1(pe1.x, pe1.y + kWaterSurfaceOffset, pe1.z);
								Vector3 wq0 = pe0 + be.inward * wext0; wq0.y = pe0.y + kWaterSurfaceOffset;
								Vector3 wq1 = pe1 + be.inward * wext1; wq1.y = pe1.y + kWaterSurfaceOffset;
								water.add_tri_smooth_uv2_vcol(wq0, wq1, wp1, wn0, wn1, wn1, Vector3(0, 1, 0), wc0, wc1, wc1, uvA, uvB, uvC, wf0, wf1, wf1);
								water.add_tri_smooth_uv2_vcol(wq0, wp1, wp0, wn0, wn1, wn0, Vector3(0, 1, 0), wc0, wc1, wc0, uvA, uvC, uvD, wf0, wf1, wf0);
								Vector3 bp0(pe0.x, pe0.y + kWaterBedOffset, pe0.z);
								Vector3 bp1(pe1.x, pe1.y + kWaterBedOffset, pe1.z);
								Vector3 bq0(wq0.x, pe0.y + kWaterBedOffset, wq0.z);
								Vector3 bq1(wq1.x, pe1.y + kWaterBedOffset, wq1.z);
								terrain.add_tri_smooth_vcol(bq0, bq1, bp1, Vector3(0, 1, 0), Vector3(0, 1, 0), Vector3(0, 1, 0), Vector3(0, 1, 0), seabed, seabed, seabed, uvA, uvB, uvC, 8.0f, 0.0f);
								terrain.add_tri_smooth_vcol(bq0, bp1, bp0, Vector3(0, 1, 0), Vector3(0, 1, 0), Vector3(0, 1, 0), Vector3(0, 1, 0), seabed, seabed, seabed, uvA, uvC, uvD, 8.0f, 0.0f);
							}
							// Close end-cap facing into the river at Coast mouth to prevent dark back-face culled gap
							if (coast_c0 && si == 1) {
								Vector3 tang_c = (top1 - top0).normalized();
								terrain.add_tri_facing(plip0, pg0, ps0, tang_c, coast_sand_c, uvA, uvB, uvC, 4.0f, 0.5f);
								terrain.add_tri_facing(plip0, ps0, pt0, tang_c, seabed, uvA, uvB, uvC, 8.0f, 0.0f);
							}
							if (coast_c1 && si == N_SEG) {
								Vector3 tang_c = (top0 - top1).normalized();
								terrain.add_tri_facing(plip1, ps1, pg1, tang_c, coast_sand_c, uvA, uvB, uvC, 4.0f, 0.5f);
								terrain.add_tri_facing(plip1, pt1, ps1, tang_c, seabed, uvA, uvB, uvC, 8.0f, 0.0f);
							}
							pe0 = pe1; pbnd0 = pbnd1; plip0 = plip1; pg0 = pg1; ps0 = ps1; pt0 = pt1;
							ds0 = ds1; rec0 = rec1; sw0 = sw1;
							n0 = n1; cg0 = cg1;
						}

						// Sparse natural riverbank dressing: water-worn mossy boulders & swaying reeds/sedge tufts
						uint32_t ernd = HashTileCoord(tx * 4 + ei, ty * 4 + ei * 7);
						float tm = 0.25f + static_cast<float>(ernd % 50u) * 0.01f;
						tm = std::clamp(tm, t0 + 0.06f, t1 - 0.06f);
						if (t1 - t0 > 0.24f && nbr.ground_kind != 4 && (ernd & 1u) == 0u) {
							Vector3 pm, pbm, plm, pgm, psm, ptm; float dsm = 0.0f, recm = 0.0f, swm = 0.0f;
							eval_pt(tm, pm, pbm, plm, pgm, psm, ptm, dsm, recm, swm);
							Vector3 bp = pgm.lerp(psm, 0.65f);
							float br = 0.062f + static_cast<float>((ernd >> 8) % 8u) * 0.008f;
							Color rock_c(0.42f, 0.43f, 0.41f);
							buildings.add_foliage_cluster(bp + Vector3(0, 0.008f, 0), br * 1.40f, br * 0.62f, br * 1.10f, 8, rock_c, 7.0f, 0.0f);
							if ((ernd & 4u) != 0u) {
								Vector3 tang = (top1 - top0).normalized();
								buildings.add_foliage_cluster(bp + tang * (br * 1.45f) + Vector3(0, -0.002f, 0), br * 0.88f, br * 0.46f, br * 0.76f, 7, ShadeCol(rock_c, 0.86f), 7.0f, 0.0f);
							}
						}
						if (t1 - t0 > 0.24f && nbr.ground_kind != 4 && nbr.ground_kind != 5 && (ernd % 3u) == 0u) {
							float tr = 0.22f + static_cast<float>((ernd >> 12) % 56u) * 0.01f;
							tr = std::clamp(tr, t0 + 0.08f, t1 - 0.08f);
							Vector3 pr, pbr, plr, pgr, psr, ptr; float dsr = 0.0f, recr = 0.0f, swr = 0.0f;
							eval_pt(tr, pr, pbr, plr, pgr, psr, ptr, dsr, recr, swr);
							Vector3 reed_base = pgr.lerp(psr, 0.48f);
							Vector3 tang = (top1 - top0).normalized();
							Color reed_col(0.24f, 0.42f, 0.16f);
							for (int ri = 0; ri < 7; ri++) {
								float ox = (static_cast<float>((ri * 37) % 13) - 6.0f) * 0.016f;
								float oz = (static_cast<float>((ri * 53) % 9) - 4.0f) * 0.015f;
								float rh = 0.11f + static_cast<float>((ernd >> (16 + ri)) & 3u) * 0.028f;
								Vector3 rp = reed_base + tang * ox + be.inward * oz;
								buildings.add_prism_cone(rp, 0.013f, 0.004f, rh, 5, (ri & 1) ? reed_col : ShadeCol(reed_col, 0.82f), 3.0f, 0.0f);
								if (ri == 1 || ri == 3 || ri == 5) {
									buildings.add_prism_cone(rp + Vector3(0, rh * 0.78f, 0), 0.014f, 0.010f, 0.036f, 5, Color(0.32f, 0.20f, 0.11f), 3.0f, 0.0f);
								}
							}
						}
						continue;
					}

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

				// Smooth quarter-circle concave cove fillets rounding 90-degree bends inside river tiles!
				if (is_nat_river) {
					for (int ci = 0; ci < 4; ci++) {
						int e_prev = (ci + 3) & 3;
						int e_curr = ci;
						if (!edge_is_nat[e_prev] || !edge_is_nat[e_curr]) continue;
						const BankEdgeSpec &bp = kBankEdges[e_prev];
						const BankEdgeSpec &bc = kBankEdges[e_curr];
						const Godot3DTileData &nbr_p = get_padded(lx + bp.dx, ly + bp.dy);
						const Godot3DTileData &nbr_c = get_padded(lx + bc.dx, ly + bc.dy);
						Vector3 corner_p = g_corners[ci];
						Vector3 arc_o = corner_p + (bp.inward + bc.inward) * kCoveR;
						// Match endpoint coordinates on bp (t=1-kCoveR) and bc (t=kCoveR) exactly!
						Vector3 end_p = g_corners[bp.c0].lerp(g_corners[bp.c1], 1.0f - kCoveR);
						Vector3 start_c = g_corners[bc.c0].lerp(g_corners[bc.c1], kCoveR);
						float sg_a, ss_a, st_a, sg_b, ss_b, st_b;
						EvalRiverBankProfile(end_p.x, end_p.z, bp.inward, sg_a, ss_a, st_a);
						EvalRiverBankProfile(start_c.x, start_c.z, bc.inward, sg_b, ss_b, st_b);
						Color col_a = river_edge_col_at(e_prev, 1.0f - kCoveR, nbr_p);
						Color col_b = river_edge_col_at(e_curr, kCoveR, nbr_c);
						float det_p = 0.0f;
						float mat_p = river_upper_mat_for(nbr_p, det_p);
						int cgx = lx + ((ci == 1 || ci == 2) ? 1 : 0);
						int cgy = ly + (ci >= 2 ? 1 : 0);
						Vector3 cn = corner_accum[static_cast<size_t>(cgy) * NGRID + cgx];

						constexpr int N_ARC = 5;
						auto eval_arc = [&](int step, Vector3 &pg, Vector3 &ps, Vector3 &pt_v, Vector3 &in_d, Color &col_g) {
							float u = static_cast<float>(step) / static_cast<float>(N_ARC);
							float ang = u * (0.5f * kPi);
							Vector3 rad_out = (-bp.inward * std::cos(ang) - bc.inward * std::sin(ang));
							in_d = -rad_out.normalized();
							float sg = sg_a + (sg_b - sg_a) * u;
							float ss = ss_a + (ss_b - ss_a) * u;
							float st = st_a + (st_b - st_a) * u;
							float base_y = end_p.y + (start_c.y - end_p.y) * u;
							pg = arc_o + rad_out * std::max(0.06f, kCoveR - sg); pg.y = base_y - 0.030f;
							ps = arc_o + rad_out * std::max(0.04f, kCoveR - ss); ps.y = base_y + kWaterSurfaceOffset - 0.016f;
							pt_v = arc_o + rad_out * std::max(0.02f, kCoveR - st); pt_v.y = base_y + kWaterBedOffset;
							col_g = col_a.lerp(col_b, u);
						};
						Vector3 pg0, ps0, pt0, in0; Color cg0;
						eval_arc(0, pg0, ps0, pt0, in0, cg0);
						for (int step = 1; step <= N_ARC; step++) {
							Vector3 pg1, ps1, pt1, in1; Color cg1;
							eval_arc(step, pg1, ps1, pt1, in1, cg1);
							Vector3 n0_s = (Vector3(0, 1, 0) + in0 * 0.26f).normalized();
							Vector3 n1_s = (Vector3(0, 1, 0) + in1 * 0.26f).normalized();
							// Upper grassy cove fan from corner_p (seamless fill with straight edges!)
							Vector3 ep0 = (step == 1) ? end_p : corner_p;
							Vector3 ep1 = (step == N_ARC) ? start_c : corner_p;
							terrain.add_tri_smooth_vcol(corner_p, pg0, pg1, cn, n0_s, n1_s, Vector3(0, 1, 0), cg0, cg0, cg1, uvA, uvB, uvC, mat_p, det_p);
							if (step == 1) terrain.add_tri_smooth_vcol(corner_p, end_p, pg0, cn, cn, n0_s, Vector3(0, 1, 0), col_a, col_a, cg0, uvA, uvB, uvC, mat_p, det_p);
							if (step == N_ARC) terrain.add_tri_smooth_vcol(corner_p, pg1, start_c, cn, n1_s, cn, Vector3(0, 1, 0), col_b, cg1, col_b, uvA, uvB, uvC, mat_p, det_p);
							// Seamlessly blended mossy-earth cove beach -> submerged silt toe (same mat_id as meadow/snow!)
							Color cw0 = cg0.lerp(river_pebble_c, 0.72f);
							Color cw1 = cg1.lerp(river_pebble_c, 0.72f);
							terrain.add_tri_smooth_vcol(pg0, pg1, ps1, n0_s, n1_s, n1_s, Vector3(0, 1, 0), cg0, cg1, cw1, uvA, uvB, uvC, mat_p, det_p);
							terrain.add_tri_smooth_vcol(pg0, ps1, ps0, n0_s, n1_s, n0_s, Vector3(0, 1, 0), cg0, cw1, cw0, uvA, uvC, uvD, mat_p, det_p);
							terrain.add_tri_smooth_vcol(ps0, ps1, pt1, n0_s, n1_s, Vector3(0, 1, 0), Vector3(0, 1, 0), seabed, seabed, seabed, uvA, uvB, uvC, 8.0f, 0.0f);
							terrain.add_tri_smooth_vcol(ps0, pt1, pt0, n0_s, Vector3(0, 1, 0), Vector3(0, 1, 0), Vector3(0, 1, 0), seabed, seabed, seabed, uvA, uvC, uvD, 8.0f, 0.0f);
							(void)ep0; (void)ep1;
							pg0 = pg1; ps0 = ps1; pt0 = pt1; in0 = in1; cg0 = cg1;
						}
					}
				}
			} else if (td.tile_class == Godot3DTileClass::Coast) {
				Color sand(0.76f, 0.71f, 0.50f);
				float t_mat = 4.0f, t_det = 1.0f;
				if (td.ground_kind == 2) { sand = Color(0.48f, 0.46f, 0.43f); t_mat = 2.0f; t_det = 0.5f; }
				float ca = 0.0f, cb = 0.0f, cc = 0.0f, cd = 0.0f;
				GetCoastCornerHeights(td, ca, cb, cc, cd);
				Vector3 cA(x0, ca, z0), cB(x1, cb, z0), cC(x1, cc, z1), cD(x0, cd, z1);
				const Vector3 c_corners[4] = {cA, cB, cC, cD};
				float cmin = std::min({ca, cb, cc, cd});
				auto coast_col = [&](int gx, int gy, float cy) -> Color {
					// Blend upland (land-side) coast corners seamlessly into adjacent meadow/rock — kills sharp sand sawtooth triangles!
					if (cy > cmin + 0.04f && td.ground_kind != 2) {
						Color land_c = sample_biome_corner(gx, gy, sand);
						return sand.lerp(land_c, 0.78f);
					}
					return sand;
				};
				Color ccA = coast_col(lx,     ly,     ca);
				Color ccB = coast_col(lx + 1, ly,     cb);
				Color ccC = coast_col(lx + 1, ly + 1, cc);
				Color ccD = coast_col(lx,     ly + 1, cd);
				if (std::abs(ca - cc) < std::abs(cb - cd)) {
					terrain.add_tri_smooth_vcol(cA, cB, cC, nA, nB, nC, Vector3(0, 1, 0), ccA, ccB, ccC, uvA, uvB, uvC, t_mat, t_det);
					terrain.add_tri_smooth_vcol(cA, cC, cD, nA, nC, nD, Vector3(0, 1, 0), ccA, ccC, ccD, uvA, uvC, uvD, t_mat, t_det);
				} else {
					terrain.add_tri_smooth_vcol(cA, cB, cD, nA, nB, nD, Vector3(0, 1, 0), ccA, ccB, ccD, uvA, uvB, uvD, t_mat, t_det);
					terrain.add_tri_smooth_vcol(cB, cC, cD, nB, nC, nD, Vector3(0, 1, 0), ccB, ccC, ccD, uvB, uvC, uvD, t_mat, t_det);
				}
				for (const BankEdgeSpec &be : kBankEdges) {
					const Godot3DTileData &nbr = get_padded(lx + be.dx, ly + be.dy);
					if (nbr.tile_class == Godot3DTileClass::Void || HasRecessedWaterBed(nbr) || nbr.tile_class == Godot3DTileClass::Coast) continue;
					const Vector3 &g0 = g_corners[be.c0];
					const Vector3 &g1 = g_corners[be.c1];
					const Vector3 &c0 = c_corners[be.c0];
					const Vector3 &c1 = c_corners[be.c1];
					if (c0.y < g0.y - 1e-4f || c1.y < g1.y - 1e-4f) {
						float max_drop = std::max(g0.y - c0.y, g1.y - c1.y);
						if (max_drop > 0.32f) {
							terrain.add_quad_facing(g0, g1, c1, c0, be.inward, Color(0.44f, 0.43f, 0.41f), uvA, uvB, uvC, uvD, 2.0f, 0.25f);
						} else {
							terrain.add_quad_facing(g0, g1, c1, c0, be.inward, sand, uvA, uvB, uvC, uvD, t_mat, t_det);
						}
					}
				}
				emit_water_surface(lx, ly, td, x0, x1, z0, z1, Color(0.18f, 0.56f, 0.72f));
				// Natural scattered coastal granite boulders tucked along wet/dry shoreline slopes
				if ((rnd % 3u) == 0u && td.ground_kind != 3) {
					float bu = 0.22f + static_cast<float>((rnd >> 6) % 57) * 0.01f;
					float bv = 0.22f + static_cast<float>((rnd >> 12) % 57) * 0.01f;
					float by_c = (ca + cb + cc + cd) * 0.25f;
					float b_rad = 0.085f + static_cast<float>((rnd >> 18) % 10) * 0.010f;
					Color rock_c(0.46f, 0.45f, 0.43f);
					buildings.add_foliage_cluster(Vector3(x0 + bu, by_c - 0.01f, z0 + bv), b_rad * 1.35f, b_rad * 0.62f, b_rad * 1.05f, 7, rock_c, 7.0f, 0.0f);
					if ((rnd & 1u) != 0u) {
						float bu2 = std::clamp(bu + 0.18f, 0.14f, 0.86f);
						float bv2 = std::clamp(bv - 0.14f, 0.14f, 0.86f);
						buildings.add_foliage_cluster(Vector3(x0 + bu2, by_c - 0.02f, z0 + bv2), b_rad * 0.85f, b_rad * 0.45f, b_rad * 0.75f, 6, ShadeCol(rock_c, 0.86f), 7.0f, 0.0f);
					}
				}
			} else {
				Color surf_col = g_col;
				float t_mat = 0.0f, t_det = 0.0f;
				if (td.ground_kind == 1) {
					// Soften rough-earth overlay under forest canopies so Woods don't stamp harsh brown squares
					t_mat = 0.0f;
					t_det = (td.tile_class == Godot3DTileClass::Trees) ? 0.0f : 0.55f;
				}
				else if (td.ground_kind == 2) { t_mat = 2.0f; t_det = 0.0f; }
				else if (td.ground_kind == 3) { t_mat = 1.0f; t_det = static_cast<float>(td.ground_density % 5) * 0.25f; }
				else if (td.ground_kind == 4) { t_mat = 3.0f; t_det = 0.0f; }
				else if (td.ground_kind == 5) { t_mat = 4.0f; t_det = 0.0f; }

				if (IsSquarePlazaTile(td)) {
					Amsterdam3D::GetSquareGroundStyle(td, surf_col, t_mat, t_det);
				} else if (td.tile_class == Godot3DTileClass::Road && !td.bridge_above) {
					// Continue paved square stone seamlessly under roads crossing or bordering Dam/Beursplein/Rokin
					static constexpr int kCard[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
					for (int ci = 0; ci < 4; ci++) {
						const Godot3DTileData &nbr = get_padded(lx + kCard[ci][0], ly + kCard[ci][1]);
						if (IsSquarePlazaTile(nbr) && (nbr.arch_facing & 0x0CU) == 0) {
							Amsterdam3D::GetSquareGroundStyle(nbr, surf_col, t_mat, t_det);
							break;
						}
					}
				} else if (td.tile_class == Godot3DTileClass::Station || td.tile_class == Godot3DTileClass::Depot) {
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

				bool blend_corners = use_smooth && IsNaturalBlendTile(td) && (t_mat == 0.0f || t_mat == 2.0f || t_mat == 3.0f || t_mat == 4.0f);
				Color cA = blend_corners ? sample_biome_corner(lx,     ly,     surf_col) : surf_col;
				Color cB = blend_corners ? sample_biome_corner(lx + 1, ly,     surf_col) : surf_col;
				Color cC = blend_corners ? sample_biome_corner(lx + 1, ly + 1, surf_col) : surf_col;
				Color cD = blend_corners ? sample_biome_corner(lx,     ly + 1, surf_col) : surf_col;

				auto emit_terr = [&](const Vector3 &p0, const Vector3 &p1, const Vector3 &p2,
					const Vector3 &vn0, const Vector3 &vn1, const Vector3 &vn2,
					const Color &vc0, const Color &vc1, const Color &vc2,
					const Vector2 &u0, const Vector2 &u1, const Vector2 &u2) {
					if (use_smooth) {
						terrain.add_tri_smooth_vcol(p0, p1, p2, vn0, vn1, vn2, Vector3(0, 1, 0), vc0, vc1, vc2, u0, u1, u2, t_mat, t_det);
					} else {
						terrain.add_tri_facing(p0, p1, p2, Vector3(0, 1, 0), surf_col, u0, u1, u2, t_mat, t_det);
					}
				};
				// Round protruding 90-degree grassy headland corners & recess edges bordering meandering rivers!
				bool convex_corner[4] = {false, false, false, false};
				bool any_convex = false;
				bool land_carved[4] = {false, false, false, false};
				bool land_r0[4] = {false, false, false, false};
				bool land_r1[4] = {false, false, false, false};
				bool land_round0[4] = {false, false, false, false};
				bool land_round1[4] = {false, false, false, false};
				bool any_carved = false;
				Vector3 land_corner_shift[4] = {Vector3(0, 0, 0), Vector3(0, 0, 0), Vector3(0, 0, 0), Vector3(0, 0, 0)};
				if (IsNaturalBankLandTile(td) && td.ground_kind != 3) {
					for (int ci = 0; ci < 4; ci++) {
						int e_prev = (ci + 3) & 3;
						int e_curr = ci;
						const Godot3DTileData &np = get_padded(lx + kBankEdges[e_prev].dx, ly + kBankEdges[e_prev].dy);
						const Godot3DTileData &nc = get_padded(lx + kBankEdges[e_curr].dx, ly + kBankEdges[e_curr].dy);
						const Godot3DTileData &nd = get_padded(lx + kBankEdges[e_prev].dx + kBankEdges[e_curr].dx,
						                                       ly + kBankEdges[e_prev].dy + kBankEdges[e_curr].dy);
						if (IsNaturalRiverTile(np) && IsNaturalRiverTile(nc) && IsNaturalRiverTile(nd)) {
							convex_corner[ci] = true;
							any_convex = true;
						}
					}
					for (int ei = 0; ei < 4; ei++) {
						const BankEdgeSpec &be = kBankEdges[ei];
						const Godot3DTileData &rn = get_padded(lx + be.dx, ly + be.dy);
						if (!IsNaturalRiverTile(rn)) continue;
						land_carved[ei] = true;
						any_carved = true;
						int e_prev = (ei + 3) & 3;
						int e_next = (ei + 1) & 3;
						const Godot3DTileData &l_adj0 = get_padded(lx + kBankEdges[e_prev].dx, ly + kBankEdges[e_prev].dy);
						const Godot3DTileData &r_adj0 = get_padded(lx + be.dx + kBankEdges[e_prev].dx, ly + be.dy + kBankEdges[e_prev].dy);
						const Godot3DTileData &l_adj1 = get_padded(lx + kBankEdges[e_next].dx, ly + kBankEdges[e_next].dy);
						const Godot3DTileData &r_adj1 = get_padded(lx + be.dx + kBankEdges[e_next].dx, ly + be.dy + kBankEdges[e_next].dy);
						if (CanCarveBankIntoLand(l_adj0) && IsNaturalRiverTile(r_adj0)) {
							land_r0[ei] = true;
							land_corner_shift[be.c0] += be.inward * kRiverLandRecess;
						} else if (!convex_corner[be.c0] && IsNaturalBankLandTile(r_adj0)) {
							land_round0[ei] = true;
						}
						if (CanCarveBankIntoLand(l_adj1) && IsNaturalRiverTile(r_adj1)) {
							land_r1[ei] = true;
							land_corner_shift[be.c1] += be.inward * kRiverLandRecess;
						} else if (!convex_corner[be.c1] && IsNaturalBankLandTile(r_adj1)) {
							land_round1[ei] = true;
						}
					}
				}

				if (any_convex || any_carved) {
					constexpr float kHR = 0.28f;
					constexpr float kLRoundR = 0.40f;
					constexpr int N_HARC = 4;
					constexpr int N_CARVE = 10;
					const Vector3 tc_pts[4] = {tA, tB, tC, tD};
					const Vector3 tn_pts[4] = {nA, nB, nC, nD};
					const Color tc_cols[4] = {cA, cB, cC, cD};
					const Vector2 tc_uvs[4] = {uvA, uvB, uvC, uvD};
					Vector3 center_p = (tA + tB + tC + tD) * 0.25f;
					Vector3 center_n = (nA + nB + nC + nD).normalized();
					Color center_c((cA.r + cB.r + cC.r + cD.r) * 0.25f, (cA.g + cB.g + cC.g + cD.g) * 0.25f, (cA.b + cB.b + cC.b + cD.b) * 0.25f, 1.0f);
					Vector2 center_uv(0.5f, 0.5f);
					const Color headland_pebble(0.35f, 0.36f, 0.25f);
					const Color headland_bed(0.20f, 0.27f, 0.25f);
					const Color headland_water(0.16f, 0.56f, 0.74f);

					auto eval_bilerp = [&](float px, float pz, Vector3 &out_p, Vector3 &out_n, Color &out_c, Vector2 &out_uv) {
						float u = std::clamp(px - x0, 0.0f, 1.0f);
						float v = std::clamp(pz - z0, 0.0f, 1.0f);
						out_p = Vector3(px, TerrainSurfaceHeight(td, u, v, false), pz);
						Vector3 nt = nA.lerp(nB, u); Vector3 nb = nD.lerp(nC, u);
						out_n = nt.lerp(nb, v).normalized();
						Color ct = cA.lerp(cB, u); Color cb = cD.lerp(cC, u);
						out_c = ct.lerp(cb, v);
						out_uv = Vector2(u, v);
					};

					for (int ei = 0; ei < 4; ei++) {
						const BankEdgeSpec &be = kBankEdges[ei];
						int ci0 = ei;
						int ci1 = (ei + 1) & 3;
						float u0 = convex_corner[ci0] ? kHR : 0.0f;
						float u1 = convex_corner[ci1] ? (1.0f - kHR) : 1.0f;
						if (land_carved[ei]) {
							float ur0 = convex_corner[ci0] ? kHR : (land_round0[ei] ? kLRoundR : 0.0f);
							float ur1 = convex_corner[ci1] ? (1.0f - kHR) : (land_round1[ei] ? (1.0f - kLRoundR) : 1.0f);
							auto emit_pt_seg = [&](float ua, float ub, float ra, float rb) {
								Vector3 p0, n0, p1, n1; Color col0, col1; Vector2 uv0, uv1;
								Vector3 q0 = tc_pts[ci0].lerp(tc_pts[ci1], ua) + be.inward * ra;
								Vector3 q1 = tc_pts[ci0].lerp(tc_pts[ci1], ub) + be.inward * rb;
								eval_bilerp(q0.x, q0.z, p0, n0, col0, uv0);
								eval_bilerp(q1.x, q1.z, p1, n1, col1, uv1);
								emit_terr(center_p, p0, p1, center_n, n0, n1, center_c, col0, col1, center_uv, uv0, uv1);
							};
							if (ur0 > u0 + 1e-4f) emit_pt_seg(u0, ur0, 0.0f, 0.0f);
							if (ur1 > ur0 + 1e-3f) {
								float prev_u = ur0;
								float prev_r = EvalRiverEdgeRecess(prev_u, ur0, ur1, land_r0[ei], land_r1[ei], true);
								for (int si = 1; si <= N_CARVE; si++) {
									float us = ur0 + (ur1 - ur0) * (static_cast<float>(si) / static_cast<float>(N_CARVE));
									float rs = EvalRiverEdgeRecess(us, ur0, ur1, land_r0[ei], land_r1[ei], true);
									emit_pt_seg(prev_u, us, prev_r, rs);
									prev_u = us;
									prev_r = rs;
								}
							}
							if (u1 > ur1 + 1e-4f) emit_pt_seg(ur1, u1, 0.0f, 0.0f);
						} else {
							Vector3 q0 = tc_pts[ci0].lerp(tc_pts[ci1], u0) + (convex_corner[ci0] ? Vector3(0, 0, 0) : land_corner_shift[ci0]);
							Vector3 q1 = tc_pts[ci0].lerp(tc_pts[ci1], u1) + (convex_corner[ci1] ? Vector3(0, 0, 0) : land_corner_shift[ci1]);
							Vector3 p0, n0, p1, n1; Color col0, col1; Vector2 uv0, uv1;
							eval_bilerp(q0.x, q0.z, p0, n0, col0, uv0);
							eval_bilerp(q1.x, q1.z, p1, n1, col1, uv1);
							emit_terr(center_p, p0, p1, center_n, n0, n1, center_c, col0, col1, center_uv, uv0, uv1);
						}
					}
					for (int ci = 0; ci < 4; ci++) {
						if (!convex_corner[ci]) continue;
						int e_prev = (ci + 3) & 3;
						int e_curr = ci;
						const BankEdgeSpec &bp = kBankEdges[e_prev];
						const BankEdgeSpec &bc = kBankEdges[e_curr];
						Vector3 c_pt = tc_pts[ci];
						Vector3 arc_o = c_pt + (bp.inward + bc.inward) * kHR;
						Vector3 a_start = tc_pts[bp.c0].lerp(tc_pts[bp.c1], 1.0f - kHR);
						Vector3 a_end = tc_pts[bc.c0].lerp(tc_pts[bc.c1], kHR);
						Color col_s = tc_cols[bp.c0].lerp(tc_cols[bp.c1], 1.0f - kHR);
						Color col_e = tc_cols[bc.c0].lerp(tc_cols[bc.c1], kHR);
						Vector2 uv_s = tc_uvs[bp.c0].lerp(tc_uvs[bp.c1], 1.0f - kHR);
						Vector2 uv_e = tc_uvs[bc.c0].lerp(tc_uvs[bc.c1], kHR);
						Vector3 cn = tn_pts[ci];

						auto eval_harc = [&](int step, Vector3 &p_top, Vector3 &p_gr, Vector3 &p_sh, Vector3 &p_bd, Vector3 &out_d, Color &col_t, Vector2 &uv_t) {
							float u = static_cast<float>(step) / static_cast<float>(N_HARC);
							float ang = u * (0.5f * kPi);
							out_d = (-bp.inward * std::cos(ang) - bc.inward * std::sin(ang)).normalized();
							float base_y = a_start.y + (a_end.y - a_start.y) * u;
							p_top = arc_o + out_d * kHR; p_top.y = base_y;
							float sg_s, ss_s, st_s, sg_e, ss_e, st_e;
							EvalRiverBankProfile(a_start.x, a_start.z, -bp.inward, sg_s, ss_s, st_s);
							EvalRiverBankProfile(a_end.x, a_end.z, -bc.inward, sg_e, ss_e, st_e);
							float sg = sg_s + (sg_e - sg_s) * u;
							float ss = ss_s + (ss_e - ss_s) * u;
							// Seamlessly continue the river bank cross-section right around the rounded peninsula headland!
							p_gr = p_top + out_d * sg; p_gr.y = base_y - 0.030f;
							p_sh = p_top + out_d * ss; p_sh.y = base_y + kWaterSurfaceOffset - 0.016f;
							p_bd = c_pt + out_d * std::max(ss + 0.06f, 0.24f); p_bd.y = base_y + kWaterBedOffset;
							col_t = col_s.lerp(col_e, u);
							uv_t  = uv_s.lerp(uv_e, u);
						};
						Vector3 wn_c; Vector2 wf_c;
						sample_water_corner(lx + ((ci == 1 || ci == 2) ? 1 : 0), ly + (ci >= 2 ? 1 : 0), c_pt.y + kWaterSurfaceOffset, wn_c, wf_c);
						Color wc_c = sample_water_color_corner(lx + ((ci == 1 || ci == 2) ? 1 : 0), ly + (ci >= 2 ? 1 : 0), c_pt.y + kWaterSurfaceOffset, headland_water);
						Vector3 pt0, pg0, ps0, pb0, od0; Color cl0; Vector2 u0;
						eval_harc(0, pt0, pg0, ps0, pb0, od0, cl0, u0);
						for (int step = 1; step <= N_HARC; step++) {
							Vector3 pt1, pg1, ps1, pb1, od1; Color cl1; Vector2 u1;
							eval_harc(step, pt1, pg1, ps1, pb1, od1, cl1, u1);
							Vector3 sn0 = (Vector3(0, 1, 0) + od0 * 0.26f).normalized();
							Vector3 sn1 = (Vector3(0, 1, 0) + od1 * 0.26f).normalized();
							// Rounded grassy headland cap + seamless grassy shoulder matching adjacent river edges!
							emit_terr(center_p, pt0, pt1, center_n, cn, cn, center_c, cl0, cl1, center_uv, u0, u1);
							terrain.add_tri_smooth_vcol(pt0, pt1, pg1, cn, cn, sn1, Vector3(0, 1, 0), cl0, cl1, cl1, u0, u1, u1, t_mat, t_det);
							terrain.add_tri_smooth_vcol(pt0, pg1, pg0, cn, sn1, sn0, Vector3(0, 1, 0), cl0, cl1, cl0, u0, u1, u0, t_mat, t_det);
							// Seamlessly blended mossy-earth slope down into waterline + submerged silt toe
							Color hc0 = cl0.lerp(headland_pebble, 0.72f);
							Color hc1 = cl1.lerp(headland_pebble, 0.72f);
							terrain.add_tri_smooth_vcol(pg0, pg1, ps1, sn0, sn1, sn1, Vector3(0, 1, 0), cl0, cl1, hc1, u0, u1, u1, t_mat, t_det);
							terrain.add_tri_smooth_vcol(pg0, ps1, ps0, sn0, sn1, sn0, Vector3(0, 1, 0), cl0, hc1, hc0, u0, u1, u0, t_mat, t_det);
							terrain.add_tri_smooth_vcol(ps0, ps1, pb1, sn0, sn1, Vector3(0, 1, 0), Vector3(0, 1, 0), headland_bed, headland_bed, headland_bed, u0, u1, u1, 8.0f, 0.0f);
							terrain.add_tri_smooth_vcol(ps0, pb1, pb0, sn0, Vector3(0, 1, 0), Vector3(0, 1, 0), Vector3(0, 1, 0), headland_bed, headland_bed, headland_bed, u0, u1, u0, 8.0f, 0.0f);
							// Matching water surface carrying neighboring river flow, normal & color!
							Vector3 w_pt0(pt0.x, pt0.y + kWaterSurfaceOffset, pt0.z);
							Vector3 w_pt1(pt1.x, pt1.y + kWaterSurfaceOffset, pt1.z);
							Vector3 w_cpt(c_pt.x, c_pt.y + kWaterSurfaceOffset, c_pt.z);
							water.add_tri_smooth_uv2_vcol(w_cpt, w_pt0, w_pt1, wn_c, wn_c, wn_c, Vector3(0, 1, 0),
								wc_c, wc_c, wc_c, u0, u0, u1, wf_c, wf_c, wf_c);
							pt0 = pt1; pg0 = pg1; ps0 = ps1; pb0 = pb1; od0 = od1; cl0 = cl1; u0 = u1;
						}
					}
				} else if (td.tile_class == Godot3DTileClass::Tunnel) {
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
					emit_terr(tA, tB, tC, nA, nB, nC, cA, cB, cC, uvA, uvB, uvC);
					emit_terr(tA, tC, tD, nA, nC, nD, cA, cC, cD, uvA, uvC, uvD);
				} else {
					emit_terr(tA, tB, tD, nA, nB, nD, cA, cB, cD, uvA, uvB, uvD);
					emit_terr(tB, tC, tD, nB, nC, nD, cB, cC, cD, uvB, uvC, uvD);
				}

				// Retaining ashlar stone foundation walls + coping capstone lip + damp moss base AO (terrain mat_id=7/5)
				if (td.foundation_type != 0) {
					Color stone(0.52f, 0.50f, 0.47f);
					Color coping(0.66f, 0.64f, 0.59f);
					Color base_ao(0.36f, 0.37f, 0.33f);
					auto emit_ret_wall = [&](const Vector3 &top0, const Vector3 &top1, const Vector3 &bot0, const Vector3 &bot1, const Vector3 &out_n) {
						terrain.add_quad_facing(top0, top1, bot1, bot0, out_n, stone, uvA, uvB, uvC, uvD, 7.0f, 0.0f);
						Vector3 c_out = out_n * 0.022f;
						terrain.add_quad_facing(top0 + c_out + Vector3(0, 0.018f, 0), top1 + c_out + Vector3(0, 0.018f, 0),
							top1 + c_out + Vector3(0, -0.026f, 0), top0 + c_out + Vector3(0, -0.026f, 0), out_n, coping, uvA, uvB, uvC, uvD, 5.0f, 0.1f);
						terrain.add_quad_facing(top0 + c_out + Vector3(0, 0.018f, 0), top1 + c_out + Vector3(0, 0.018f, 0),
							top1 + Vector3(0, 0.018f, 0), top0 + Vector3(0, 0.018f, 0), Vector3(0, 1, 0), coping, uvA, uvB, uvC, uvD, 5.0f, 0.1f);
						Vector3 m0 = Vector3(bot0.x, std::min(top0.y, bot0.y + 0.065f), bot0.z) + out_n * 0.004f;
						Vector3 m1 = Vector3(bot1.x, std::min(top1.y, bot1.y + 0.065f), bot1.z) + out_n * 0.004f;
						terrain.add_quad_facing(m0, m1, bot1 + out_n * 0.004f, bot0 + out_n * 0.004f, out_n, base_ao, uvA, uvB, uvC, uvD, 7.0f, 0.0f);
					};
					if (fn > hn || fw > hw) emit_ret_wall(tB, tA, gB, gA, Vector3( 0, 0, -1));
					if (fw > hw || fs > hs) emit_ret_wall(tC, tB, gC, gB, Vector3( 1, 0,  0));
					if (fs > hs || fe > he) emit_ret_wall(tD, tC, gD, gC, Vector3( 0, 0,  1));
					if (fe > he || fn > hn) emit_ret_wall(tA, tD, gA, gD, Vector3(-1, 0,  0));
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

				if (td.water_kind == 2) { // Ship Lock ashlar stone walls + coping caps + mooring bollards + miter-gate beams + railings + signal lamp
					Vector3 fdir = DiagDirToVec3(td.dir);
					Vector3 side = fdir.cross(Vector3(0, 1, 0)).normalized();
					Color lock_stone(0.56f, 0.55f, 0.52f);
					Color coping_stone(0.68f, 0.67f, 0.63f);
					Color iron_dark(0.20f, 0.22f, 0.25f);
					float u0 = 0.5f - fdir.x * 0.47f, v0 = 0.5f - fdir.z * 0.47f;
					float u1 = 0.5f + fdir.x * 0.47f, v1 = 0.5f + fdir.z * 0.47f;
					Vector3 lp0(x0 + u0, TerrainSurfaceHeight(td, u0, v0, false), z0 + v0);
					Vector3 lp1(x0 + u1, TerrainSurfaceHeight(td, u1, v1, false), z0 + v1);
					for (int s : {-1, 1}) {
						Vector3 soff = side * (0.42f * static_cast<float>(s));
						AddExtrudedRibbon(buildings, {lp0 + soff, lp1 + soff}, {side, side}, 0.075f, 0.075f, kWaterBedOffset, 0.20f, lock_stone, ShadeCol(lock_stone, 0.90f), 7.0f, 0.0f, true, true);
						AddExtrudedRibbon(buildings, {lp0 + soff, lp1 + soff}, {side, side}, 0.088f, 0.088f, 0.195f, 0.228f, coping_stone, ShadeCol(coping_stone, 0.90f), 5.0f, 0.1f, true, true);
						// Iron safety bollards along lock coping
						buildings.add_cylinder_h(lp0 + soff + fdir * 0.14f + Vector3(0, 0.225f, 0), lp0 + soff + fdir * 0.14f + Vector3(0, 0.295f, 0), 0.022f, 6, iron_dark, 5.0f, 0.8f);
						buildings.add_cylinder_h(lp1 + soff - fdir * 0.14f + Vector3(0, 0.225f, 0), lp1 + soff - fdir * 0.14f + Vector3(0, 0.295f, 0), 0.022f, 6, iron_dark, 5.0f, 0.8f);
					}
					// Wooden miter lock gate + cross-bracing iron straps + walkway handrail
					Color gate_wood(0.32f, 0.22f, 0.14f);
					buildings.add_box(tile_center + Vector3(0, 0.02f, 0), Vector3(0.06f + std::abs(side.x) * 0.68f, 0.24f, 0.06f + std::abs(side.z) * 0.68f), gate_wood, 4.0f, 0.8f);
					buildings.add_beam(tile_center - side * 0.34f + Vector3(0, 0.145f, 0), tile_center + side * 0.34f + Vector3(0, 0.145f, 0), 0.045f, 0.026f, iron_dark, 5.0f, 0.8f);
					buildings.add_beam(tile_center - side * 0.34f + Vector3(0, 0.245f, 0), tile_center + side * 0.34f + Vector3(0, 0.245f, 0), 0.018f, 0.018f, iron_dark, 5.0f, 0.8f);
					// Lock navigation signal bollard
					Vector3 lsig = lp0 + side * 0.42f + fdir * 0.08f;
					buildings.add_box(lsig + Vector3(0, 0.30f, 0), Vector3(0.025f, 0.15f, 0.025f), iron_dark, 5.0f, 0.8f);
					buildings.add_box(lsig + Vector3(0, 0.39f, 0), Vector3(0.045f, 0.045f, 0.045f), Color(1.0f, 0.78f, 0.20f), 6.0f, 0.9f);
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
				auto nbr_r = [&](int dx, int dy) -> const Godot3DTileData & {
					return get_padded(lx + dx, ly + dy);
				};
				BuildRoadAndTram(terrain, tx, ty, td, nbr_r);
				AddRoadsideProps(buildings, life_anchors, tx, ty, td, this->meta.climate);
				if (td.tile_class == Godot3DTileClass::RoadRailCrossing) {
					bool road_x = (td.dir == 0);
					bool barred = (td.variant != 0);
					Vector3 road_dir = road_x ? Vector3(1, 0, 0) : Vector3(0, 0, 1);
					Vector3 rail_dir = road_x ? Vector3(0, 0, 1) : Vector3(1, 0, 0);
					Color post_c(0.88f, 0.88f, 0.86f);
					Color dark_c(0.14f, 0.15f, 0.18f);
					Color lamp_c = barred ? Color(1.0f, 0.14f, 0.10f) : Color(0.95f, 0.82f, 0.18f);
					for (int s : {-1, 1}) {
						float sf = static_cast<float>(s);
						Vector3 base = tile_center + road_dir * (sf * 0.31f) + rail_dir * (sf * 0.28f);
						buildings.add_box(base + Vector3(0, 0.17f, 0), Vector3(0.036f, 0.34f, 0.036f), post_c, 5.0f, 0.8f);
						buildings.add_box(base + Vector3(0, 0.06f, 0), Vector3(0.044f, 0.06f, 0.044f), dark_c, 5.0f, 0.8f);
						// Signal head backing + glowing red/amber warning aspect
						buildings.add_box(base + Vector3(0, 0.32f, 0), Vector3(0.065f, 0.088f, 0.065f), dark_c, 5.0f, 0.8f);
						buildings.add_box(base + Vector3(0, 0.32f, 0) + road_dir * (sf * 0.025f), Vector3(0.042f, 0.042f, 0.042f), lamp_c, 6.0f, 0.95f);
						// Red/white striped barrier arm (horizontal across road when closed, raised ~68 deg when open)
						Vector3 pivot = base + Vector3(0, 0.15f, 0);
						Vector3 tip = barred
							? (pivot - rail_dir * (sf * 0.44f))
							: (pivot - rail_dir * (sf * 0.14f) + Vector3(0, 0.36f, 0));
						Vector3 mid = pivot.lerp(tip, 0.5f);
						buildings.add_beam(pivot, mid, 0.022f, 0.020f, Color(0.92f, 0.18f, 0.14f), 0.0f);
						buildings.add_beam(mid, tip, 0.022f, 0.020f, post_c, 0.0f);
					}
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
					bool is_brick_br = (td.arch_facing & 0x20U) != 0;
					EmitRoadSegment3D(terrain, p0, p1, td.bridge_above_has_tram, true, !is_brick_br, 0.0f, is_brick_br);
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
				Vector3 b_dir = axis_x ? Vector3(1, 0, 0) : Vector3(0, 0, 1);
				if (td.landmark_id == static_cast<uint8_t>(Godot3DLandmarkKind::MagereBrugMarker)) {
					const Godot3DTileData &nbr_neg = axis_x ? get_padded(lx - 1, ly) : get_padded(lx, ly - 1);
					const Godot3DTileData &nbr_pos = axis_x ? get_padded(lx + 1, ly) : get_padded(lx, ly + 1);
					bool draw_portal = (!nbr_neg.bridge_above && nbr_pos.bridge_above) || (!nbr_neg.bridge_above && !nbr_pos.bridge_above);
					if (draw_portal) {
						Vector3 p_span_end = p1;
						for (int k = 1; k <= 10; k++) {
							const Godot3DTileData &nt = axis_x ? get_padded(lx + k, ly) : get_padded(lx, ly + k);
							if (!nt.bridge_above || nt.landmark_id != td.landmark_id) break;
							p_span_end += b_dir;
						}
						Amsterdam3D::AddMagereBrugSpan(buildings, p0, p_span_end, b_dir, b_side, by);
					}
					// Subtle white side guardrails on every tile (keeps multi-tile decks crisp without duplicating portals)
					AddExtrudedRibbon(buildings, {p0 + side_v * 0.85f, p1 + side_v * 0.85f}, {b_side, b_side}, 0.018f, 0.018f, 0.0f, 0.11f, Color(0.94f, 0.93f, 0.89f), Color(0.84f, 0.84f, 0.80f), 4.0f, 0.65f);
					AddExtrudedRibbon(buildings, {p0 - side_v * 0.85f, p1 - side_v * 0.85f}, {b_side, b_side}, 0.018f, 0.018f, 0.0f, 0.11f, Color(0.94f, 0.93f, 0.89f), Color(0.84f, 0.84f, 0.80f), 4.0f, 0.65f);
				} else if (td.bridge_above_type <= 2) {
					Color stone(0.58f, 0.55f, 0.50f);
					Color coping(0.69f, 0.67f, 0.62f);
					AddExtrudedRibbon(buildings, {p0 + side_v, p1 + side_v}, {b_side, b_side}, 0.029f, 0.029f, -0.04f, 0.14f, stone, ShadeCol(stone, 0.90f), 7.0f, 0.0f);
					AddExtrudedRibbon(buildings, {p0 - side_v, p1 - side_v}, {b_side, b_side}, 0.029f, 0.029f, -0.04f, 0.14f, stone, ShadeCol(stone, 0.90f), 7.0f, 0.0f);
					AddExtrudedRibbon(buildings, {p0 + side_v, p1 + side_v}, {b_side, b_side}, 0.038f, 0.038f, 0.138f, 0.166f, coping, ShadeCol(coping, 0.90f), 5.0f, 0.1f);
					AddExtrudedRibbon(buildings, {p0 - side_v, p1 - side_v}, {b_side, b_side}, 0.038f, 0.038f, 0.138f, 0.166f, coping, ShadeCol(coping, 0.90f), 5.0f, 0.1f);
					// Sculpted stone arch spandrel ribs under viaduct deck
					for (int s : {-1, 1}) {
						Vector3 so = b_side * (static_cast<float>(s) * 0.28f);
						Vector3 q0 = p0 + so + Vector3(0, -0.26f, 0);
						Vector3 q1 = p0.lerp(p1, 0.25f) + so + Vector3(0, -0.14f, 0);
						Vector3 q2 = p0.lerp(p1, 0.50f) + so + Vector3(0, -0.10f, 0);
						Vector3 q3 = p0.lerp(p1, 0.75f) + so + Vector3(0, -0.14f, 0);
						Vector3 q4 = p1 + so + Vector3(0, -0.26f, 0);
						buildings.add_beam(q0, q1, 0.065f, 0.065f, ShadeCol(stone, 0.88f), 7.0f, 0.0f);
						buildings.add_beam(q1, q2, 0.065f, 0.055f, stone, 7.0f, 0.0f);
						buildings.add_beam(q2, q3, 0.065f, 0.055f, stone, 7.0f, 0.0f);
						buildings.add_beam(q3, q4, 0.065f, 0.065f, ShadeCol(stone, 0.88f), 7.0f, 0.0f);
					}
				} else {
					Color truss_col = (td.bridge_above_type >= 6) ? Color(0.32f, 0.53f, 0.76f) : Color(0.68f, 0.30f, 0.22f);
					const Godot3DTileData &nbr_neg = axis_x ? get_padded(lx - 1, ly) : get_padded(lx, ly - 1);
					const Godot3DTileData &nbr_pos = axis_x ? get_padded(lx + 1, ly) : get_padded(lx, ly + 1);
					bool start_end = !nbr_neg.bridge_above;
					bool stop_end = !nbr_pos.bridge_above;

					Vector3 pm = p0.lerp(p1, 0.5f);
					Vector3 t0 = start_end ? p0.lerp(p1, 0.22f) : p0;
					Vector3 t1 = stop_end ? p0.lerp(p1, 0.78f) : p1;

					// Lower steel deck fascia girders
					AddExtrudedRibbon(buildings, {p0 + side_v, p1 + side_v}, {b_side, b_side}, 0.024f, 0.024f, -0.105f, 0.03f, ShadeCol(truss_col, 0.84f), ShadeCol(truss_col, 0.78f), 5.0f, 0.8f);
					AddExtrudedRibbon(buildings, {p0 - side_v, p1 - side_v}, {b_side, b_side}, 0.024f, 0.024f, -0.105f, 0.03f, ShadeCol(truss_col, 0.84f), ShadeCol(truss_col, 0.78f), 5.0f, 0.8f);

					// Top truss chords + vertical posts + Warren/Pratt diagonals + overhead X-bracing + portal warning lamps
					buildings.add_beam(t0 + side_v + Vector3(0, 0.35f, 0), t1 + side_v + Vector3(0, 0.35f, 0), 0.042f, 0.040f, truss_col, 5.0f, 0.8f);
					buildings.add_beam(t0 - side_v + Vector3(0, 0.35f, 0), t1 - side_v + Vector3(0, 0.35f, 0), 0.042f, 0.040f, truss_col, 5.0f, 0.8f);
					for (int s = -1; s <= 1; s += 2) {
						Vector3 sv = side_v * static_cast<float>(s);
						buildings.add_beam(p0 + sv + Vector3(0, 0.01f, 0), t0 + sv + Vector3(0, 0.35f, 0), 0.032f, 0.032f, truss_col, 5.0f, 0.8f);
						buildings.add_beam(p1 + sv + Vector3(0, 0.01f, 0), t1 + sv + Vector3(0, 0.35f, 0), 0.032f, 0.032f, truss_col, 5.0f, 0.8f);
						buildings.add_beam(p0 + sv + Vector3(0, 0.01f, 0), pm + sv + Vector3(0, 0.35f, 0), 0.028f, 0.028f, truss_col, 5.0f, 0.8f);
						buildings.add_beam(p1 + sv + Vector3(0, 0.01f, 0), pm + sv + Vector3(0, 0.35f, 0), 0.028f, 0.028f, truss_col, 5.0f, 0.8f);
						buildings.add_box(pm + sv + Vector3(0, 0.175f, 0), Vector3(0.038f, 0.35f, 0.038f), truss_col, 5.0f, 0.8f);
						buildings.add_box(p0.lerp(p1, 0.25f) + sv + Vector3(0, 0.175f, 0), Vector3(0.024f, 0.35f, 0.024f), truss_col, 5.0f, 0.8f);
						buildings.add_box(p0.lerp(p1, 0.75f) + sv + Vector3(0, 0.175f, 0), Vector3(0.024f, 0.35f, 0.024f), truss_col, 5.0f, 0.8f);
					}
					buildings.add_beam(pm - side_v + Vector3(0, 0.35f, 0), pm + side_v + Vector3(0, 0.35f, 0), 0.04f, 0.038f, truss_col, 5.0f, 0.8f);
					buildings.add_beam(t0 - side_v + Vector3(0, 0.355f, 0), pm + side_v + Vector3(0, 0.355f, 0), 0.018f, 0.016f, ShadeCol(truss_col, 0.92f), 5.0f, 0.8f);
					buildings.add_beam(t0 + side_v + Vector3(0, 0.355f, 0), pm - side_v + Vector3(0, 0.355f, 0), 0.018f, 0.016f, ShadeCol(truss_col, 0.92f), 5.0f, 0.8f);
					if (start_end) {
						buildings.add_beam(t0 - side_v + Vector3(0, 0.35f, 0), t0 + side_v + Vector3(0, 0.35f, 0), 0.045f, 0.045f, truss_col, 5.0f, 0.8f);
						buildings.add_box(t0 + Vector3(0, 0.388f, 0) - b_dir * 0.02f, Vector3(0.042f, 0.032f, 0.042f), Color(1.0f, 0.78f, 0.20f), 6.0f, 0.9f);
					}
					if (stop_end) {
						buildings.add_beam(t1 - side_v + Vector3(0, 0.35f, 0), t1 + side_v + Vector3(0, 0.35f, 0), 0.045f, 0.045f, truss_col, 5.0f, 0.8f);
						buildings.add_box(t1 + Vector3(0, 0.388f, 0) + b_dir * 0.02f, Vector3(0.042f, 0.032f, 0.042f), Color(1.0f, 0.78f, 0.20f), 6.0f, 0.9f);
					}
				}

				float pier_top = by - 0.10f;
				float ground_min = std::min({fn, fw, fe, fs}) + kWaterBedOffset - 0.04f;
				float pillar_h = pier_top - ground_min;
				if (pillar_h > 0.08f) {
					Color pier_c(0.56f, 0.55f, 0.52f);
					Color pier_cap(0.66f, 0.64f, 0.60f);
					Color pier_plinth(0.46f, 0.45f, 0.42f);
					bool transport_under = (td.rail_bits != 0 || td.has_road || td.has_tram);
					if (transport_under) {
						// Twin outer bridge piers straddling track/road underneath with cap & plinth bands
						for (int s = -1; s <= 1; s += 2) {
							Vector3 sp_xz = Vector3(x0 + 0.5f, 0.0f, z0 + 0.5f) + b_side * (0.34f * static_cast<float>(s));
							buildings.add_box(sp_xz + Vector3(0, ground_min + pillar_h * 0.5f, 0), Vector3(0.11f, pillar_h, 0.11f), pier_c, 7.0f, 0.0f);
							buildings.add_box(sp_xz + Vector3(0, pier_top - 0.03f, 0), Vector3(0.145f, 0.055f, 0.145f), pier_cap, 5.0f, 0.1f);
							buildings.add_box(sp_xz + Vector3(0, ground_min + 0.06f, 0), Vector3(0.145f, 0.12f, 0.145f), pier_plinth, 7.0f, 0.0f);
						}
					} else if (((tx + ty) & 1) == 0 || td.bridge_above_type <= 2) {
						Vector3 pc(x0 + 0.5f, 0.0f, z0 + 0.5f);
						buildings.add_box(pc + Vector3(0, ground_min + pillar_h * 0.5f, 0), Vector3(0.18f, pillar_h, 0.18f), pier_c, 7.0f, 0.0f);
						buildings.add_box(pc + Vector3(0, pier_top - 0.032f, 0), Vector3(0.24f, 0.06f, 0.24f), pier_cap, 5.0f, 0.1f);
						buildings.add_box(pc + Vector3(0, ground_min + 0.07f, 0), Vector3(0.24f, 0.14f, 0.24f), pier_plinth, 7.0f, 0.0f);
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
					bool is_brick_br = (td.arch_facing & 0x20U) != 0;
					EmitRoadSegment3D(terrain, p_ent, p_exit, td.has_tram, true, !is_brick_br, 0.0f, is_brick_br);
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
				Color cope(0.68f, 0.66f, 0.62f);
				Vector3 pier_sz = along_x ? Vector3(0.22f, 0.30f, 0.14f) : Vector3(0.14f, 0.30f, 0.22f);
				Vector3 wing_cope_sz = along_x ? Vector3(0.28f, 0.038f, 0.18f) : Vector3(0.18f, 0.038f, 0.28f);
				Vector3 lintel_sz = along_x ? Vector3(0.24f, 0.10f, 0.68f) : Vector3(0.68f, 0.10f, 0.24f);
				Vector3 cope_sz = along_x ? Vector3(0.29f, 0.042f, 0.74f) : Vector3(0.74f, 0.042f, 0.29f);
				Vector3 bore_sz = along_x ? Vector3(0.26f, 0.28f, 0.38f) : Vector3(0.38f, 0.28f, 0.26f);

				buildings.add_box(p_mouth + t_side * 0.26f + Vector3(0, 0.15f, 0), pier_sz, arch, 7.0f, 0.0f);
				buildings.add_box(p_mouth - t_side * 0.26f + Vector3(0, 0.15f, 0), pier_sz, arch, 7.0f, 0.0f);
				buildings.add_box(p_mouth + t_side * 0.26f + Vector3(0, 0.31f, 0), wing_cope_sz, cope, 5.0f, 0.1f);
				buildings.add_box(p_mouth - t_side * 0.26f + Vector3(0, 0.31f, 0), wing_cope_sz, cope, 5.0f, 0.1f);
				// 5-segment dressed stone voussoir arch ring framing tunnel mouth + protruding keystone
				for (int ai = 0; ai < 5; ai++) {
					float ang = kPi * (0.14f + 0.72f * static_cast<float>(ai) / 4.0f);
					float s_off = std::cos(ang) * 0.20f;
					float y_off = 0.21f + std::sin(ang) * 0.135f;
					Color vc = (ai == 2) ? cope : ShadeCol(arch, 1.08f);
					float vsz = (ai == 2) ? 0.10f : 0.075f;
					buildings.add_box(p_mouth - fdir * 0.105f + t_side * s_off + Vector3(0, y_off, 0),
						Vector3(along_x ? 0.055f : vsz, (ai == 2) ? 0.095f : 0.068f, along_x ? vsz : 0.055f), vc, 7.0f, 0.0f);
				}
				buildings.add_box(p_mouth + Vector3(0, 0.35f, 0), lintel_sz, arch, 7.0f, 0.0f);
				buildings.add_box(p_mouth + Vector3(0, 0.42f, 0), cope_sz, cope, 5.0f, 0.1f);
				buildings.add_box(p_mouth + fdir * 0.10f + Vector3(0, 0.14f, 0), bore_sz, Color(0.05f, 0.05f, 0.07f), 5.0f, 0.1f);
				// Subtle amber portal warning light beside tunnel entrance
				buildings.add_box(p_mouth - fdir * 0.125f + t_side * 0.22f + Vector3(0, 0.24f, 0), Vector3(0.036f, 0.044f, 0.036f), Color(1.0f, 0.78f, 0.22f), 6.0f, 0.9f);

				if (td.variant == 0) {
					EmitRailAlongPolyline(terrain, buildings, {p_ent, p_inner}, {t_side, t_side}, td.rail_type, false, false, true, false, 1.0f, 0.0f);
				} else if (td.variant == 1) {
					EmitRoadSegment3D(terrain, p_ent, p_inner, td.has_tram, true, false, 0.0f);
				}
			}

			// Dedicated Real-World Squares / Plazas (e.g. Dam Square, Museumplein, Rembrandtplein, Nieuwmarkt)
			if (IsSquarePlazaTile(td)) {
				Amsterdam3D::AddSquareTile(buildings, terrain, td, tile_center, tx, ty);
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

			// Town Houses (with authentic Dutch architectural styles & bespoke Amsterdam landmarks)
			if (td.tile_class == Godot3DTileClass::House) {
				auto h_nbr = [&](int dx, int dy) -> const Godot3DTileData & {
					return get_padded(lx + dx, ly + dy);
				};
				bool handled_ams = false;
				if (td.construction_stage >= 3) {
					if (td.landmark_id != 0) {
						handled_ams = Amsterdam3D::TryAddLandmark(buildings, td, tile_center);
					}
					if (!handled_ams && td.arch_style != 0) {
						handled_ams = Amsterdam3D::TryAddDutchHouse(buildings, td, tile_center, tx, ty, h_nbr);
					}
				}
				if (!handled_ams) {
					AddHouseArchitecture(buildings, terrain, td, this->meta.climate, tile_center, tx, ty, x0, z0, h_nbr);
				}
			}

			// Industries
			if (td.tile_class == Godot3DTileClass::Industry) {
				AddDetailedIndustry(buildings, td, this->meta.climate, tile_center, tx, ty, x0, z0);
			}

			// Special Objects (Transmitters, Lighthouses, Statues, Company HQ)
			if (td.tile_class == Godot3DTileClass::Object) {
				if (td.extra_id == 0) { // Transmitter tower: equipment bunker + AC unit + braced red/white mast + microwave dish drums + red strobe beacon
					Color bunker_c(0.58f, 0.59f, 0.61f);
					Color red_c(0.88f, 0.24f, 0.20f);
					Color white_c(0.95f, 0.95f, 0.94f);
					buildings.add_box(tile_center + Vector3(0, 0.09f, 0), Vector3(0.46f, 0.18f, 0.46f), bunker_c, 5.0f, 0.1f);
					buildings.add_box(tile_center + Vector3(0.24f, 0.08f, 0.0f), Vector3(0.04f, 0.12f, 0.10f), Color(0.28f, 0.32f, 0.38f), 5.0f, 0.8f); // steel door
					buildings.add_box(tile_center + Vector3(-0.24f, 0.08f, 0.08f), Vector3(0.05f, 0.06f, 0.08f), Color(0.76f, 0.78f, 0.82f), 5.0f, 0.8f); // AC box
					buildings.add_prism_cone(tile_center + Vector3(0, 0.18f, 0), 0.145f, 0.082f, 0.57f, 4, red_c, 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.75f, 0), 0.082f, 0.042f, 0.45f, 4, white_c, 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 1.20f, 0), 0.042f, 0.012f, 0.45f, 4, red_c, 5.0f, 0.8f);
					// Maintenance platform ring & twin microwave drum dishes
					buildings.add_box(tile_center + Vector3(0, 0.74f, 0), Vector3(0.22f, 0.025f, 0.22f), Color(0.32f, 0.34f, 0.38f), 5.0f, 0.8f);
					buildings.add_cylinder_h(tile_center + Vector3(0.08f, 0.84f, 0.0f), tile_center + Vector3(0.16f, 0.84f, 0.0f), 0.065f, 10, white_c, 5.0f, 0.8f);
					buildings.add_cylinder_h(tile_center + Vector3(0.0f, 1.00f, -0.06f), tile_center + Vector3(0.0f, 1.00f, -0.14f), 0.055f, 10, white_c, 5.0f, 0.8f);
					buildings.add_sphere_tank(tile_center + Vector3(0, 1.68f, 0), 0.032f, 0.032f, 0.032f, 10, Color(1.0f, 0.16f, 0.12f), 6.0f, 0.95f);
				} else if (td.extra_id == 1) { // Lighthouse: stepped plinth + keeper's cottage + banded tower + iron gallery + Fresnel lantern + copper cupola
					Color stone_c(0.56f, 0.54f, 0.50f);
					Color white_c(0.95f, 0.94f, 0.92f);
					Color red_c(0.84f, 0.22f, 0.18f);
					Color iron_c(0.16f, 0.18f, 0.21f);
					buildings.add_prism_cone(tile_center, 0.32f, 0.27f, 0.14f, 10, stone_c, 7.0f, 0.0f);
					// Adjacent tiny whitewashed keeper's cottage
					buildings.add_box(tile_center + Vector3(-0.24f, 0.11f, 0.18f), Vector3(0.28f, 0.18f, 0.24f), white_c, 0.0f, 0.45f);
					buildings.add_pitched_roof(tile_center + Vector3(-0.24f, 0.20f, 0.18f), 0.31f, 0.27f, 0.10f, true, red_c, 2.0f, 0.2f);
					buildings.add_box(tile_center + Vector3(-0.33f, 0.26f, 0.14f), Vector3(0.045f, 0.10f, 0.045f), Color(0.52f, 0.28f, 0.22f), 0.0f, 0.15f);
					// Classic red/white tapered stone lighthouse shaft
					buildings.add_prism_cone(tile_center + Vector3(0, 0.14f, 0), 0.22f, 0.165f, 0.46f, 12, white_c, 0.0f, 0.45f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.60f, 0), 0.165f, 0.125f, 0.44f, 12, red_c, 0.0f, 0.45f);
					// Iron gallery catwalk & parapet ring + glazed lantern room + glowing Fresnel core
					buildings.add_prism_cone(tile_center + Vector3(0, 1.03f, 0), 0.185f, 0.185f, 0.04f, 12, iron_c, 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 1.07f, 0), 0.178f, 0.178f, 0.045f, 12, Color(0.26f, 0.28f, 0.32f), 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 1.08f, 0), 0.125f, 0.125f, 0.17f, 10, Color(1.0f, 0.94f, 0.48f), 6.0f, 0.95f);
					buildings.add_prism_cone(tile_center + Vector3(0, 1.25f, 0), 0.155f, 0.015f, 0.15f, 10, red_c, 2.0f, 0.8f);
					buildings.add_box(tile_center + Vector3(0, 1.45f, 0), Vector3(0.016f, 0.12f, 0.016f), iron_c, 5.0f, 0.8f);
				} else if (td.extra_id == 2) { // Company-funded town statue: stepped granite plinth + bronze obelisk/figure + corner hedges
					Color stone_c(0.72f, 0.70f, 0.66f);
					Color dark_stone(0.50f, 0.49f, 0.46f);
					Color bronze_c(0.62f, 0.48f, 0.24f);
					buildings.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.74f, 0.06f, 0.74f), stone_c, 7.0f, 0.0f);
					buildings.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.46f, 0.08f, 0.46f), dark_stone, 7.0f, 0.0f);
					buildings.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.28f, 0.30f, 0.28f), stone_c, 7.0f, 0.0f);
					buildings.add_box(tile_center + Vector3(0, 0.44f, 0), Vector3(0.32f, 0.04f, 0.32f), dark_stone, 7.0f, 0.0f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.46f, 0), 0.065f, 0.045f, 0.18f, 8, bronze_c, 5.0f, 0.8f);
					buildings.add_box(tile_center + Vector3(0, 0.66f, 0), Vector3(0.085f, 0.18f, 0.065f), bronze_c, 5.0f, 0.8f);
					buildings.add_prism_cone(tile_center + Vector3(0, 0.75f, 0), 0.042f, 0.032f, 0.08f, 8, bronze_c, 5.0f, 0.8f);
					for (int sx : {-1, 1}) {
						for (int sz : {-1, 1}) {
							buildings.add_foliage_cluster(tile_center + Vector3(sx * 0.28f, 0.10f, sz * 0.28f), 0.065f, 0.055f, 0.065f, 6, Color(0.18f, 0.44f, 0.16f), 3.0f);
						}
					}
				} else if (td.extra_id == 3) { // Owned land sign: corner boundary posts + company placard
					Color own_col = RgbToColor(td.owner_rgb);
					Color post_c(0.56f, 0.44f, 0.28f);
					for (int sx : {-1, 1}) {
						for (int sz : {-1, 1}) {
							buildings.add_box(tile_center + Vector3(sx * 0.42f, 0.06f, sz * 0.42f), Vector3(0.04f, 0.12f, 0.04f), post_c, 4.0f, 0.72f);
						}
					}
					buildings.add_box(tile_center + Vector3(0, 0.11f, 0), Vector3(0.03f, 0.22f, 0.03f), Color(0.32f, 0.34f, 0.38f), 5.0f, 0.8f);
					buildings.add_box(tile_center + Vector3(0, 0.21f, 0), Vector3(0.24f, 0.13f, 0.028f), own_col, 5.0f, 0.1f);
					buildings.add_box(tile_center + Vector3(0, 0.21f, 0.018f), Vector3(0.18f, 0.05f, 0.008f), Color(0.92f, 0.92f, 0.90f), 5.0f, 0.1f);
				} else if (td.extra_id == 4) { // Unified 2x2 Company HQ (5 upgrade levels 0..4!)
					Color own_col = RgbToColor(td.owner_rgb);
					Color stone_c(0.76f, 0.74f, 0.70f);
					Color plaza_c(0.68f, 0.67f, 0.64f);
					uint32_t qx = td.variant & 1u;
					uint32_t qy = (td.variant >> 1) & 1u;
					int hq_lvl = static_cast<int>((td.variant >> 2) & 0x7u);
					buildings.add_box(tile_center + Vector3(0, 0.032f, 0), Vector3(0.98f, 0.064f, 0.98f), plaza_c, 7.0f, 0.0f);
					if (qx == 0) buildings.add_box(tile_center + Vector3(-0.47f, 0.048f, 0), Vector3(0.05f, 0.032f, 0.98f), stone_c, 7.0f, 0.0f);
					else buildings.add_box(tile_center + Vector3(0.47f, 0.048f, 0), Vector3(0.05f, 0.032f, 0.98f), stone_c, 7.0f, 0.0f);
					if (qy == 0) buildings.add_box(tile_center + Vector3(0, 0.048f, -0.47f), Vector3(0.98f, 0.032f, 0.05f), stone_c, 7.0f, 0.0f);
					else buildings.add_box(tile_center + Vector3(0, 0.048f, 0.47f), Vector3(0.98f, 0.032f, 0.05f), stone_c, 7.0f, 0.0f);
					if (qx == 0 && qy == 0) {
						EmitCompanyHQ2x2(buildings, tile_center, hq_lvl, own_col, false);
					}
				}
			}

			// Detailed Multi-Species Trees
			if (td.tile_class == Godot3DTileClass::Trees && td.tree_count > 0) {
				uint8_t river_mask = 0;
				if (IsNaturalRiverTile(get_padded(lx,     ly - 1))) river_mask |= (1u << 0);
				if (IsNaturalRiverTile(get_padded(lx + 1, ly    ))) river_mask |= (1u << 1);
				if (IsNaturalRiverTile(get_padded(lx,     ly + 1))) river_mask |= (1u << 2);
				if (IsNaturalRiverTile(get_padded(lx - 1, ly    ))) river_mask |= (1u << 3);
				AddDetailedTrees(buildings, td, this->meta.climate, tx, ty, x0, z0, river_mask);
			}

			RecordChunkLifeAnchors(life_anchors, tx, ty, td, tile_center);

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
	WorldLifeState &life = GetWorldLifeState(this->get_instance_id());
	life.vehicles.clear();
	life.vehicles.reserve(64);

	constexpr size_t kWagonCount = static_cast<size_t>(Godot3DWagonKind::Count);
	constexpr size_t kTramCount = static_cast<size_t>(Godot3DTramKind::Count);
	constexpr size_t kAircraftCount = static_cast<size_t>(Godot3DAircraftKind::Count);
	std::vector<std::pair<Transform3D, Color>> v_loco, v_bus, v_ship, v_rotor, v_effect;
	std::array<std::vector<std::pair<Transform3D, Color>>, kTramCount> v_trams;
	std::array<std::vector<std::pair<Transform3D, Color>>, kWagonCount> v_wagons_empty, v_wagons_loaded;
	std::array<std::vector<std::pair<Transform3D, Color>>, kWagonCount> v_trucks_empty, v_trucks_loaded;
	std::array<std::vector<std::pair<Transform3D, Color>>, kAircraftCount> v_aircraft;
	float lerp_t = (delta >= 0.99) ? 1.0f : static_cast<float>(1.0 - std::exp(-delta * 18.0));

	auto sample_rail_type = [&](float gx, float gz) -> int {
		int tx = static_cast<int>(std::floor(gx));
		int ty = static_cast<int>(std::floor(gz));
		if (tx < 0 || ty < 0) return 0;
		int cx = tx / CHUNK_SIZE;
		int cy = ty / CHUNK_SIZE;
		auto it = this->chunks.find(MakeChunkKey(cx, cy));
		if (it == this->chunks.end() || it->second.tiles.empty()) return 0;
		int lx = tx - cx * CHUNK_SIZE;
		int ly = ty - cy * CHUNK_SIZE;
		if (lx < 0 || ly < 0 || lx >= CHUNK_SIZE || ly >= CHUNK_SIZE) return 0;
		const Godot3DTileData &td = it->second.tiles[static_cast<size_t>(ly) * CHUNK_SIZE + lx];
		if (td.rail_bits != 0 || td.tile_class == Godot3DTileClass::Depot || td.tile_class == Godot3DTileClass::Tunnel || td.tile_class == Godot3DTileClass::BridgeRamp) {
			return static_cast<int>(td.rail_type);
		}
		if (td.bridge_above && td.bridge_above_transport == 0) {
			return static_cast<int>(td.bridge_above_rail_type);
		}
		return 0;
	};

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
			if (this->underground_view_enabled) continue;
			if (sample_rail_type(pos.x, pos.z) >= 2) continue; // never emit stray smoke on monorail/maglev
			Transform3D t;
			t.basis = Basis().scaled(Vector3(0.28f, 0.28f, 0.28f));
			t.origin = pos + Vector3(0, 0.20f, 0);
			v_effect.emplace_back(t, Color(col.r, col.g, col.b, 0.36f));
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
					if (life.vehicles.size() < 96) {
						Vector3 sm_fwd(-std::sin(yaw), 0.0f, -std::cos(yaw));
						float vph = static_cast<float>((vd.id * 37) & 255) / 256.0f;
						uint8_t emit_sm = (sample_rail_type(pos.x, pos.z) == 0) ? 1u : 0u;
						life.vehicles.push_back({pos, sm_fwd, 0, emit_sm, vph});
					}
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
				if (life.vehicles.size() < 96) {
					Vector3 sm_fwd(-std::sin(yaw), 0.0f, -std::cos(yaw));
					float vph = static_cast<float>((vd.id * 53) & 255) / 256.0f;
					life.vehicles.push_back({tr.origin, sm_fwd, 1, 1u, vph});
				}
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
	if (this->mm_effect != nullptr) {
		this->mm_effect->set_visible(!this->underground_view_enabled && !v_effect.empty());
	}
	UpdateMultiMeshListColored(this->mm_effect, v_effect);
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

	auto acquire_label = [&](size_t idx) -> Label * {
		while (this->label_pool.size() <= idx) {
			Label *lbl = memnew(Label);
			lbl->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
			lbl->add_theme_font_override("font", this->label_font);
			lbl->add_theme_color_override("font_shadow_color", Color(0.0f, 0.0f, 0.0f, 0.55f));
			lbl->add_theme_constant_override("shadow_offset_y", 1);
			lbl->add_theme_constant_override("outline_size", 0);
			lbl->add_theme_font_size_override("font_size", label_px);
			Ref<StyleBoxFlat> pill;
			pill.instantiate();
			pill->set_bg_color(Color(0.055f, 0.082f, 0.125f, 0.72f));
			pill->set_border_color(Color(0.85f, 0.92f, 1.0f, 0.24f));
			pill->set_border_width_all(1);
			pill->set_corner_radius_all(6);
			pill->set_content_margin(SIDE_LEFT, 7.0f);
			pill->set_content_margin(SIDE_TOP, 2.0f);
			pill->set_content_margin(SIDE_RIGHT, 7.0f);
			pill->set_content_margin(SIDE_BOTTOM, 2.0f);
			pill->set_shadow_color(Color(0.0f, 0.0f, 0.0f, 0.28f));
			pill->set_shadow_size(3);
			lbl->add_theme_stylebox_override("normal", pill);
			this->labels_layer->add_child(lbl);
			this->label_pool.push_back(lbl);
		}
		return this->label_pool[idx];
	};

	size_t pool_idx = 0;
	if (this->cam_distance <= 85.0f) {
		// Prioritize Towns first, then closest Stations, then Signs/Industries so overlapping clusters declutter cleanly!
		std::vector<const Godot3DLabelData *> ordered;
		ordered.reserve(this->latest_labels.size());
		for (const Godot3DLabelData &ld : this->latest_labels) {
			ordered.push_back(&ld);
		}
		std::sort(ordered.begin(), ordered.end(), [&](const Godot3DLabelData *a, const Godot3DLabelData *b) {
			int pa = (a->kind == Godot3DLabelData::Kind::Town) ? 0 : (a->kind == Godot3DLabelData::Kind::Station ? 1 : 2);
			int pb = (b->kind == Godot3DLabelData::Kind::Town) ? 0 : (b->kind == Godot3DLabelData::Kind::Station ? 1 : 2);
			if (pa != pb) return pa < pb;
			float da = Vector3(a->gx, a->gy, a->gz).distance_squared_to(this->cam_target);
			float db = Vector3(b->gx, b->gy, b->gz).distance_squared_to(this->cam_target);
			return da < db;
		});
		std::vector<Rect2> placed_rects;
		placed_rects.reserve(64);
		for (const Godot3DLabelData *ldp : ordered) {
			const Godot3DLabelData &ld = *ldp;
			Vector3 wpos(ld.gx, ld.gy, ld.gz);
			if (this->camera->is_position_behind(wpos)) continue;
			float dist_sq = wpos.distance_squared_to(this->cam_target);
			if (dist_sq > 3600.0f) continue;
			bool is_hovered = this->hovered_label_valid && ld.kind == this->hovered_label_kind && ld.entity_id == this->hovered_label_id;
			// At wide vistas, suppress very distant minor station/buoy labels while preserving town headers
			if (!is_hovered && ld.kind != Godot3DLabelData::Kind::Town && dist_sq > 1444.0f) continue;

			Vector2 spos = this->camera->unproject_position(wpos);
			Label *lbl = acquire_label(pool_idx);
			lbl->add_theme_constant_override("outline_size", 0);
			int px = (ld.kind == Godot3DLabelData::Kind::Town) ? (label_px + 1) : std::max(label_px - 1, 12);
			lbl->add_theme_font_size_override("font_size", px);
			lbl->set_text(String::utf8(ld.text.c_str()));
			Vector2 min_sz = lbl->get_minimum_size();
			Vector2 pos = spos - Vector2(min_sz.x * 0.5f, min_sz.y * 0.5f);
			Rect2 label_rect(pos, min_sz);
			if (!vp_rect.intersects(label_rect.grow(12.0f))) {
				continue;
			}
			// Screen-space overlap decluttering (never hides hovered badge; major town names take priority)
			if (!is_hovered) {
				bool overlaps = false;
				Rect2 padded = label_rect.grow(3.0f);
				for (const Rect2 &pr : placed_rects) {
					if (pr.intersects(padded)) {
						overlaps = true;
						break;
					}
				}
				if (overlaps) continue;
			}
			placed_rects.push_back(label_rect);

			Color c = (ld.kind == Godot3DLabelData::Kind::Town) ? Color(0.99f, 0.96f, 0.86f) : RgbToColor(ld.colour_rgb).lerp(Color(0.95f, 0.97f, 1.0f), 0.35f);
			if (is_hovered) {
				c = Color(1.0f, 0.93f, 0.52f);
			}
			Ref<StyleBoxFlat> pill = lbl->get_theme_stylebox("normal");
			if (pill.is_valid()) {
				float alpha_fade = std::clamp(1.15f - std::sqrt(dist_sq) / 72.0f, 0.45f, 0.92f);
				Color bg = (ld.kind == Godot3DLabelData::Kind::Town)
					? Color(0.055f, 0.075f, 0.115f, (is_hovered ? 0.88f : 0.68f) * alpha_fade)
					: Color(0.045f, 0.068f, 0.105f, (is_hovered ? 0.90f : 0.72f) * alpha_fade);
				Color bc = is_hovered
					? Color(1.0f, 0.86f, 0.38f, 0.65f)
					: ((ld.kind == Godot3DLabelData::Kind::Town)
						? Color(0.98f, 0.93f, 0.76f, 0.24f * alpha_fade)
						: RgbToColor(ld.colour_rgb).lerp(Color(1.0f, 1.0f, 1.0f), 0.25f) * Color(1, 1, 1, 0.46f * alpha_fade));
				pill->set_bg_color(bg);
				pill->set_border_color(bc);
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
		case Godot3DTileClass::Object: tc_str = "object"; break;
		default: break;
	}
	d["tile_class"] = tc_str;
	if (td.tile_class == Godot3DTileClass::Object) {
		d["extra_id"] = static_cast<int64_t>(td.extra_id);
		d["variant"] = static_cast<int64_t>(td.variant);
	}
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

	auto sample_showcase_y = [&](float px, float pz) -> float {
		int stx = static_cast<int>(std::floor(px));
		int sty = static_cast<int>(std::floor(pz));
		if (stx >= 0 && sty >= 0) {
			std::vector<Godot3DTileData> ct;
			Godot3DFillChunk(stx / CHUNK_SIZE, sty / CHUNK_SIZE, CHUNK_SIZE, ct);
			size_t ci = static_cast<size_t>(sty % CHUNK_SIZE) * CHUNK_SIZE + static_cast<size_t>(stx % CHUNK_SIZE);
			if (ci < ct.size()) {
				return TerrainSurfaceHeight(ct[ci], px - static_cast<float>(stx), pz - static_cast<float>(sty), true);
			}
		}
		return this->SampleHeightAt(px, pz);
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
			float py0 = sample_showcase_y(px0, pz0) + 0.02f;
			add_item(this->wagon_empty_meshes[i], Vector3(px0, py0, pz0), liv);
			col++;

			float px1 = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float py1 = sample_showcase_y(px1, pz0) + 0.02f;
			add_item(this->wagon_loaded_meshes[i], Vector3(px1, py1, pz0), liv);
			col++;
		} else {
			float px = static_cast<float>(tx) + 0.5f + static_cast<float>(col) * 0.55f;
			float pz = static_cast<float>(ty) + 0.5f + static_cast<float>(row) * 0.85f;
			float py = sample_showcase_y(px, pz) + 0.02f;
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

void OpenTTDWorld3D::spawn_hq_showcase_at(int tx, int ty)
{
	if (this->hq_showcase_root != nullptr) {
		this->hq_showcase_root->queue_free();
		this->hq_showcase_root = nullptr;
	}
	this->hq_showcase_root = memnew(Node3D);
	this->hq_showcase_root->set_name("HQShowcase");
	this->add_child(this->hq_showcase_root);

	MeshData md;
	const Color kColors[5] = {
		Color(0.20f, 0.44f, 0.78f),
		Color(0.76f, 0.24f, 0.20f),
		Color(0.18f, 0.56f, 0.36f),
		Color(0.16f, 0.42f, 0.74f),
		Color(0.82f, 0.62f, 0.18f),
	};
	for (int lvl = 0; lvl < 5; lvl++) {
		float px = static_cast<float>(tx + lvl * 3) + 0.5f;
		float pz = static_cast<float>(ty) + 0.5f;
		float py = this->SampleHeightAt(px + 0.5f, pz + 0.5f);
		EmitCompanyHQ2x2(md, Vector3(px, py, pz), lvl, kColors[lvl], true);
	}
	MeshInstance3D *inst = memnew(MeshInstance3D);
	inst->set_mesh(md.build_mesh());
	inst->set_material_override(this->building_mat);
	this->hq_showcase_root->add_child(inst);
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
	SetWorldLifeVisible(this, !enabled);
	if (this->mm_effect != nullptr && enabled) {
		this->mm_effect->set_visible(false);
	}
	if (this->ocean_skirt_mesh != nullptr) {
		this->ocean_skirt_mesh->set_visible(!enabled);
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
