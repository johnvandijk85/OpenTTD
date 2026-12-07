#include "openttd_world_3d.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/label_settings.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/sky.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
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

	MeshData()
	{
		verts.reserve(1024);
		norms.reserve(1024);
		colors.reserve(1024);
	}

	bool empty() const { return verts.empty(); }

	void add_tri_facing(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Vector3 &outward, const Color &col)
	{
		Vector3 n = (c - a).cross(b - a);
		float len = n.length();
		if (len < 1e-6f) return;
		if (n.dot(outward) < 0.0f) {
			n = -n;
			n /= len;
			verts.push_back(a); verts.push_back(c); verts.push_back(b);
		} else {
			n /= len;
			verts.push_back(a); verts.push_back(b); verts.push_back(c);
		}
		norms.push_back(n); norms.push_back(n); norms.push_back(n);
		colors.push_back(col); colors.push_back(col); colors.push_back(col);
	}

	void add_quad_facing(const Vector3 &a, const Vector3 &b, const Vector3 &c, const Vector3 &d, const Vector3 &outward, const Color &col)
	{
		add_tri_facing(a, b, c, outward, col);
		add_tri_facing(a, c, d, outward, col);
	}

	void add_box(const Vector3 &center, const Vector3 &size, const Color &col)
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

		add_quad_facing(p010, p110, p111, p011, Vector3( 0,  1,  0), col); // +Y top
		add_quad_facing(p000, p001, p101, p100, Vector3( 0, -1,  0), ShadeCol(col, 0.65f)); // -Y bottom
		add_quad_facing(p011, p111, p101, p001, Vector3( 0,  0,  1), ShadeCol(col, 0.90f)); // +Z front
		add_quad_facing(p110, p010, p000, p100, Vector3( 0,  0, -1), ShadeCol(col, 0.85f)); // -Z back
		add_quad_facing(p111, p110, p100, p101, Vector3( 1,  0,  0), ShadeCol(col, 0.95f)); // +X right
		add_quad_facing(p010, p011, p001, p000, Vector3(-1,  0,  0), ShadeCol(col, 0.82f)); // -X left
	}

	void add_pitched_roof(const Vector3 &center_base, float w, float d, float ridge_h, bool ridge_along_x, const Color &col)
	{
		float hw = w * 0.5f;
		float hd = d * 0.5f;
		Vector3 p00(center_base.x - hw, center_base.y, center_base.z - hd);
		Vector3 p10(center_base.x + hw, center_base.y, center_base.z - hd);
		Vector3 p11(center_base.x + hw, center_base.y, center_base.z + hd);
		Vector3 p01(center_base.x - hw, center_base.y, center_base.z + hd);
		if (ridge_along_x) {
			Vector3 r0(center_base.x - hw, center_base.y + ridge_h, center_base.z);
			Vector3 r1(center_base.x + hw, center_base.y + ridge_h, center_base.z);
			add_quad_facing(p00, p10, r1, r0, Vector3(0, 1, -1), col);
			add_quad_facing(p11, p01, r0, r1, Vector3(0, 1,  1), ShadeCol(col, 0.92f));
			add_tri_facing(p01, p00, r0, Vector3(-1, 0, 0), ShadeCol(col, 0.80f));
			add_tri_facing(p10, p11, r1, Vector3( 1, 0, 0), ShadeCol(col, 0.80f));
		} else {
			Vector3 r0(center_base.x, center_base.y + ridge_h, center_base.z - hd);
			Vector3 r1(center_base.x, center_base.y + ridge_h, center_base.z + hd);
			add_quad_facing(p00, r0, r1, p01, Vector3(-1, 1, 0), col);
			add_quad_facing(r0, p10, p11, r1, Vector3( 1, 1, 0), ShadeCol(col, 0.92f));
			add_tri_facing(p00, p10, r0, Vector3(0, 0, -1), ShadeCol(col, 0.80f));
			add_tri_facing(p11, p01, r1, Vector3(0, 0,  1), ShadeCol(col, 0.80f));
		}
	}

	void add_prism_cone(const Vector3 &center_base, float radius_b, float radius_t, float height, int sides, const Color &col)
	{
		for (int i = 0; i < sides; i++) {
			float a0 = (2.0f * kPi * static_cast<float>(i)) / static_cast<float>(sides);
			float a1 = (2.0f * kPi * static_cast<float>(i + 1)) / static_cast<float>(sides);
			float c0 = std::cos(a0), s0 = std::sin(a0);
			float c1 = std::cos(a1), s1 = std::sin(a1);
			Vector3 b0(center_base.x + c0 * radius_b, center_base.y, center_base.z + s0 * radius_b);
			Vector3 b1(center_base.x + c1 * radius_b, center_base.y, center_base.z + s1 * radius_b);
			Vector3 out((c0 + c1) * 0.5f, 0.35f, (s0 + s1) * 0.5f);
			if (radius_t <= 0.002f) {
				Vector3 tip(center_base.x, center_base.y + height, center_base.z);
				add_tri_facing(b0, b1, tip, out, col);
			} else {
				Vector3 t0(center_base.x + c0 * radius_t, center_base.y + height, center_base.z + s0 * radius_t);
				Vector3 t1(center_base.x + c1 * radius_t, center_base.y + height, center_base.z + s1 * radius_t);
				add_quad_facing(b0, b1, t1, t0, out, col);
				Vector3 top_c(center_base.x, center_base.y + height, center_base.z);
				add_tri_facing(top_c, t1, t0, Vector3(0, 1, 0), ShadeCol(col, 1.05f));
			}
		}
	}

	void add_beam(const Vector3 &p0, const Vector3 &p1, float width, float thickness, const Color &col)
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

		add_quad_facing(a0t, b0t, b1t, a1t, up, col);
		add_quad_facing(a0, a0t, a1t, a1, -side, ShadeCol(col, 0.85f));
		add_quad_facing(b0t, b0, b1, b1t, side, ShadeCol(col, 0.90f));
		add_quad_facing(a0, b0, b0t, a0t, -dir, ShadeCol(col, 0.80f));
		add_quad_facing(b1, a1, a1t, b1t, dir, ShadeCol(col, 0.80f));
	}

	Ref<ArrayMesh> build_mesh() const
	{
		Ref<ArrayMesh> mesh;
		if (verts.empty()) return mesh;
		int64_t n = static_cast<int64_t>(verts.size());
		PackedVector3Array p_verts;
		PackedVector3Array p_norms;
		PackedColorArray p_colors;
		p_verts.resize(n);
		p_norms.resize(n);
		p_colors.resize(n);
		std::memcpy(p_verts.ptrw(), verts.data(), static_cast<size_t>(n) * sizeof(Vector3));
		std::memcpy(p_norms.ptrw(), norms.data(), static_cast<size_t>(n) * sizeof(Vector3));
		std::memcpy(p_colors.ptrw(), colors.data(), static_cast<size_t>(n) * sizeof(Color));

		mesh.instantiate();
		Array arrays;
		arrays.resize(Mesh::ARRAY_MAX);
		arrays[Mesh::ARRAY_VERTEX] = p_verts;
		arrays[Mesh::ARRAY_NORMAL] = p_norms;
		arrays[Mesh::ARRAY_COLOR] = p_colors;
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

Color ComputeGroundColor(const Godot3DTileData &td, Godot3DClimate climate, int tx, int ty)
{
	uint32_t rnd = HashTileCoord(tx, ty);
	float jitter = ((rnd & 0xFF) / 255.0f - 0.5f) * 0.06f;

	if (td.ground_kind == 4) { // Snow
		return Color(0.84f + jitter * 0.4f, 0.89f + jitter * 0.3f, 0.94f, 1.0f);
	}
	if (td.ground_kind == 5) { // Desert
		return Color(0.80f + jitter, 0.65f + jitter, 0.36f + jitter * 0.5f, 1.0f);
	}
	if (td.ground_kind == 2) { // Rocks
		return Color(0.38f + jitter, 0.36f + jitter, 0.34f + jitter, 1.0f);
	}
	if (td.ground_kind == 3) { // Farm fields
		static const Color kFields[5] = {
			Color(0.42f, 0.58f, 0.18f, 1.0f),
			Color(0.72f, 0.60f, 0.20f, 1.0f),
			Color(0.38f, 0.27f, 0.16f, 1.0f),
			Color(0.28f, 0.48f, 0.18f, 1.0f),
			Color(0.58f, 0.48f, 0.22f, 1.0f),
		};
		return kFields[td.ground_density % 5];
	}
	if (td.ground_kind == 1) { // Rough earth
		if (climate == Godot3DClimate::Tropic) return Color(0.20f + jitter, 0.42f + jitter, 0.15f, 1.0f);
		return Color(0.30f + jitter, 0.42f + jitter, 0.19f + jitter * 0.5f, 1.0f);
	}

	// Default grass per climate (richer natural sRGB saturation)
	switch (climate) {
		case Godot3DClimate::Arctic:
			return Color(0.22f + jitter, 0.42f + jitter, 0.20f, 1.0f);
		case Godot3DClimate::Tropic:
			return Color(0.18f + jitter, 0.46f + jitter, 0.15f, 1.0f);
		case Godot3DClimate::Toyland:
			return Color(0.35f + jitter, 0.68f + jitter, 0.32f, 1.0f);
		case Godot3DClimate::Temperate:
		default:
			return Color(0.23f + jitter, 0.49f + jitter, 0.18f + jitter * 0.5f, 1.0f);
	}
}

void BuildRailTracks(MeshData &m, int tx, int ty, const Godot3DTileData &td)
{
	auto pt = [&](float u, float v, float y_off) {
		return Vector3(static_cast<float>(tx) + u, BilinearHeight(td, u, v, true) + y_off, static_cast<float>(ty) + v);
	};

	struct TrackEndpoints {
		float u0, v0, u1, v1;
	};
	// Track::X(0): across X (u=0..1, v=0.5)
	// Track::Y(1): across Y (u=0.5, v=0..1)
	// Track::Upper(2): (0.5, 0) -> (1, 0.5)? Wait: Upper corner is North(0,0)! (0.5,0) to (0,0.5)
	// Let's map corners carefully:
	//   Corner N=(0,0), W=(1,0), S=(1,1), E=(0,1)
	//   Track::X (NE<->SW): u=0,v=0.5 <-> u=1,v=0.5
	//   Track::Y (NW<->SE): u=0.5,v=0 <-> u=0.5,v=1
	//   Track::Upper (N corner): u=0.5,v=0 <-> u=0,v=0.5? Wait in OpenTTD: Track::Upper connects NW edge (v=0) and NE edge (u=0)! Yes: (0.5,0) <-> (0,0.5)
	//   Track::Lower (S corner): connects SE edge (v=1) and SW edge (u=1)! (0.5,1) <-> (1,0.5)
	//   Track::Left  (W corner): connects SW edge (u=1) and NW edge (v=0)! (1,0.5) <-> (0.5,0)
	//   Track::Right (E corner): connects NE edge (u=0) and SE edge (v=1)! (0,0.5) <-> (0.5,1)
	static constexpr TrackEndpoints kEnds[6] = {
		{0.0f, 0.5f, 1.0f, 0.5f}, // Track::X
		{0.5f, 0.0f, 0.5f, 1.0f}, // Track::Y
		{0.5f, 0.0f, 0.0f, 0.5f}, // Track::Upper
		{0.5f, 1.0f, 1.0f, 0.5f}, // Track::Lower
		{1.0f, 0.5f, 0.5f, 0.0f}, // Track::Left
		{0.0f, 0.5f, 0.5f, 1.0f}, // Track::Right
	};

	Color ballast_col(0.36f, 0.34f, 0.32f, 1.0f);
	Color rail_col(0.76f, 0.78f, 0.82f, 1.0f);
	Color sleeper_col(0.32f, 0.22f, 0.14f, 1.0f);
	if (td.rail_type == 2) { // Monorail
		ballast_col = Color(0.58f, 0.60f, 0.63f, 1.0f);
		rail_col = Color(0.78f, 0.80f, 0.84f, 1.0f);
	} else if (td.rail_type == 3) { // Maglev
		ballast_col = Color(0.24f, 0.27f, 0.32f, 1.0f);
		rail_col = Color(0.25f, 0.82f, 0.96f, 1.0f);
	}

	for (int t = 0; t < 6; t++) {
		if ((td.rail_bits & (1U << t)) == 0) continue;
		const auto &ep = kEnds[t];
		Vector3 p0 = pt(ep.u0, ep.v0, 0.02f);
		Vector3 p1 = pt(ep.u1, ep.v1, 0.02f);
		Vector3 dir = (p1 - p0);
		float len = dir.length();
		if (len < 1e-4f) continue;
		dir /= len;
		Vector3 side = dir.cross(Vector3(0, 1, 0)).normalized();

		if (td.rail_type <= 1) {
			// Ballast bed
			m.add_beam(p0, p1, 0.36f, 0.03f, ballast_col);
			// Sleepers
			for (int s = 0; s < 5; s++) {
				float f = (static_cast<float>(s) + 0.5f) / 5.0f;
				Vector3 sc = p0.lerp(p1, f) + Vector3(0, 0.03f, 0);
				m.add_beam(sc - side * 0.14f, sc + side * 0.14f, 0.06f, 0.02f, sleeper_col);
			}
			// Twin steel rails
			m.add_beam(p0 - side * 0.085f + Vector3(0, 0.045f, 0), p1 - side * 0.085f + Vector3(0, 0.045f, 0), 0.035f, 0.03f, rail_col);
			m.add_beam(p0 + side * 0.085f + Vector3(0, 0.045f, 0), p1 + side * 0.085f + Vector3(0, 0.045f, 0), 0.035f, 0.03f, rail_col);

			if (td.rail_type == 1) { // Electrified catenary portal & wire
				Vector3 mid = (p0 + p1) * 0.5f;
				Vector3 pole_base = mid + side * 0.22f;
				m.add_box(pole_base + Vector3(0, 0.22f, 0), Vector3(0.035f, 0.44f, 0.035f), Color(0.55f, 0.58f, 0.62f));
				m.add_beam(pole_base + Vector3(0, 0.41f, 0), mid - side * 0.12f + Vector3(0, 0.41f, 0), 0.025f, 0.025f, Color(0.62f, 0.65f, 0.68f));
				m.add_beam(p0 + Vector3(0, 0.40f, 0), p1 + Vector3(0, 0.40f, 0), 0.015f, 0.015f, Color(0.75f, 0.80f, 0.85f));
			}
		} else {
			// Monorail / Maglev elevated beam + central strip
			m.add_beam(p0, p1, 0.28f, 0.09f, ballast_col);
			m.add_beam(p0 + Vector3(0, 0.09f, 0), p1 + Vector3(0, 0.09f, 0), 0.12f, 0.025f, rail_col);
		}

		// Signal post
		if ((td.signal_mask & (1U << t)) != 0) {
			bool is_red = (td.signal_red_mask & (1U << t)) != 0;
			Vector3 sp = (p0 + p1) * 0.5f + side * 0.25f;
			m.add_box(sp + Vector3(0, 0.18f, 0), Vector3(0.04f, 0.36f, 0.04f), Color(0.25f, 0.25f, 0.28f));
			Color lamp = is_red ? Color(0.95f, 0.15f, 0.12f) : Color(0.18f, 0.92f, 0.28f);
			m.add_box(sp + Vector3(0, 0.37f, 0), Vector3(0.09f, 0.11f, 0.09f), lamp);
		}
	}
}

void BuildRoadAndTram(MeshData &m, int tx, int ty, const Godot3DTileData &td)
{
	auto pt = [&](float u, float v, float y_off) {
		return Vector3(static_cast<float>(tx) + u, BilinearHeight(td, u, v, true) + y_off, static_cast<float>(ty) + v);
	};

	uint8_t bits = td.road_bits | td.tram_bits;
	if (bits == 0) return;

	Color asphalt(0.20f, 0.21f, 0.24f, 1.0f);
	Color curb(0.55f, 0.56f, 0.58f, 1.0f);
	Color stripe(0.88f, 0.84f, 0.58f, 1.0f);

	// Center intersection hub
	Vector3 center = pt(0.5f, 0.5f, 0.025f);
	m.add_beam(center - Vector3(0.21f, 0, 0), center + Vector3(0.21f, 0, 0), 0.42f, 0.028f, asphalt);

	// OpenTTD RoadBits: bit 0 = NW (1, v=0), bit 1 = SW (2, u=1), bit 2 = SE (4, v=1), bit 3 = NE (8, u=0)
	static constexpr float kArmU[4] = {0.5f, 1.0f, 0.5f, 0.0f};
	static constexpr float kArmV[4] = {0.0f, 0.5f, 1.0f, 0.5f};

	for (int d = 0; d < 4; d++) {
		if ((bits & (1U << d)) == 0) continue;
		Vector3 arm_end = pt(kArmU[d], kArmV[d], 0.025f);
		m.add_beam(center, arm_end, 0.42f, 0.028f, asphalt);
		Vector3 dir = (arm_end - center);
		float len = dir.length();
		if (len > 1e-4f) {
			dir /= len;
			Vector3 side = dir.cross(Vector3(0, 1, 0)).normalized();
			// Subtle curbs
			m.add_beam(center + side * 0.21f, arm_end + side * 0.21f, 0.05f, 0.036f, curb);
			m.add_beam(center - side * 0.21f, arm_end - side * 0.21f, 0.05f, 0.036f, curb);
			// Center stripe dash
			m.add_beam(center + dir * 0.14f + Vector3(0, 0.029f, 0), center + dir * 0.38f + Vector3(0, 0.029f, 0), 0.03f, 0.008f, stripe);
		}
		if (td.has_tram && (td.tram_bits & (1U << d)) != 0) {
			m.add_beam(center + Vector3(0, 0.031f, 0), arm_end + Vector3(0, 0.031f, 0), 0.14f, 0.012f, Color(0.68f, 0.72f, 0.76f));
		}
	}
}

void BuildVehicleMeshes(
	Ref<ArrayMesh> &loco,
	Ref<ArrayMesh> &wagon_pax,
	Ref<ArrayMesh> &wagon_freight,
	Ref<ArrayMesh> &truck,
	Ref<ArrayMesh> &bus,
	Ref<ArrayMesh> &tram,
	Ref<ArrayMesh> &ship,
	Ref<ArrayMesh> &plane,
	Ref<ArrayMesh> &heli,
	Ref<ArrayMesh> &rotor,
	Ref<ArrayMesh> &effect)
{
	// Note: All vehicle meshes face local -Z as forward!
	// alpha == 0.0 -> MatColor (true PBR material sRGB color, not tinted by company livery)
	// alpha == 1.0 -> LiveryColor (company livery paint via INSTANCE_CUSTOM)

	{ // Diesel/Electric Locomotive: dark bogies & iron skirt, glossy painted body, tinted cab glass, cream trim, lit headlights
		MeshData m;
		m.add_box(Vector3(0, 0.055f, 0), Vector3(0.25f, 0.07f, 0.64f), MatColor(0.14f, 0.14f, 0.16f)); // underframe & bogies
		m.add_box(Vector3(-0.11f, 0.045f, -0.18f), Vector3(0.04f, 0.07f, 0.14f), MatColor(0.22f, 0.22f, 0.24f)); // wheelsets
		m.add_box(Vector3( 0.11f, 0.045f, -0.18f), Vector3(0.04f, 0.07f, 0.14f), MatColor(0.22f, 0.22f, 0.24f));
		m.add_box(Vector3(-0.11f, 0.045f,  0.18f), Vector3(0.04f, 0.07f, 0.14f), MatColor(0.22f, 0.22f, 0.24f));
		m.add_box(Vector3( 0.11f, 0.045f,  0.18f), Vector3(0.04f, 0.07f, 0.14f), MatColor(0.22f, 0.22f, 0.24f));
		m.add_box(Vector3(0, 0.18f, 0.02f), Vector3(0.24f, 0.18f, 0.58f), LiveryColor(0.95f)); // painted lower hull
		m.add_box(Vector3(0, 0.21f, 0.02f), Vector3(0.248f, 0.045f, 0.59f), MatColor(0.92f, 0.88f, 0.72f)); // cream hazard stripe
		m.add_box(Vector3(0, 0.29f, 0.04f), Vector3(0.23f, 0.08f, 0.52f), LiveryColor(0.88f)); // upper hood
		m.add_box(Vector3(0, 0.28f, -0.22f), Vector3(0.21f, 0.08f, 0.11f), MatColor(0.14f, 0.22f, 0.32f)); // tinted cab windshield
		m.add_box(Vector3(0, 0.34f, -0.02f), Vector3(0.19f, 0.04f, 0.46f), MatColor(0.32f, 0.34f, 0.38f)); // metallic roof
		m.add_prism_cone(Vector3(0, 0.36f, -0.14f), 0.04f, 0.035f, 0.06f, 6, MatColor(0.18f, 0.18f, 0.20f)); // exhaust stack
		m.add_box(Vector3(-0.07f, 0.15f, -0.31f), Vector3(0.04f, 0.04f, 0.02f), MatColor(1.0f, 0.90f, 0.60f)); // headlights
		m.add_box(Vector3( 0.07f, 0.15f, -0.31f), Vector3(0.04f, 0.04f, 0.02f), MatColor(1.0f, 0.90f, 0.60f));
		loco = m.build_mesh();
	}
	{ // Passenger / Mail Coach: dark bogies, company livery skirt, cream window band, tinted glass windows, silver roof
		MeshData m;
		m.add_box(Vector3(0, 0.055f, 0), Vector3(0.22f, 0.07f, 0.54f), MatColor(0.15f, 0.15f, 0.17f));
		m.add_box(Vector3(0, 0.145f, 0), Vector3(0.23f, 0.11f, 0.54f), LiveryColor(0.95f));
		m.add_box(Vector3(0, 0.235f, 0), Vector3(0.23f, 0.09f, 0.54f), MatColor(0.90f, 0.87f, 0.78f));
		m.add_box(Vector3(0, 0.235f, 0), Vector3(0.238f, 0.055f, 0.44f), MatColor(0.14f, 0.22f, 0.32f));
		m.add_box(Vector3(0, 0.295f, 0), Vector3(0.21f, 0.035f, 0.52f), MatColor(0.56f, 0.58f, 0.62f));
		wagon_pax = m.build_mesh();
	}
	{ // Freight / Hopper Car: steel frame, weathered brown/steel siding, livery corner band, dark bulk/crate cargo
		MeshData m;
		m.add_box(Vector3(0, 0.055f, 0), Vector3(0.23f, 0.07f, 0.54f), MatColor(0.16f, 0.16f, 0.18f));
		m.add_box(Vector3(0, 0.155f, 0), Vector3(0.23f, 0.14f, 0.52f), MatColor(0.46f, 0.32f, 0.22f));
		m.add_box(Vector3(0, 0.135f, 0), Vector3(0.238f, 0.045f, 0.525f), LiveryColor(0.90f));
		m.add_box(Vector3(0, 0.22f, 0), Vector3(0.19f, 0.07f, 0.46f), MatColor(0.20f, 0.19f, 0.18f));
		wagon_freight = m.build_mesh();
	}
	{ // Freight Truck: black tires, livery cab, tinted windshield, warm headlights, canvas/metallic cargo trailer
		MeshData m;
		m.add_box(Vector3(0, 0.045f, 0), Vector3(0.18f, 0.06f, 0.38f), MatColor(0.11f, 0.11f, 0.12f));
		m.add_box(Vector3(0, 0.135f, -0.11f), Vector3(0.17f, 0.13f, 0.14f), LiveryColor(0.95f));
		m.add_box(Vector3(0, 0.155f, -0.16f), Vector3(0.15f, 0.06f, 0.05f), MatColor(0.14f, 0.22f, 0.32f));
		m.add_box(Vector3(0, 0.16f, 0.08f), Vector3(0.19f, 0.16f, 0.24f), MatColor(0.84f, 0.78f, 0.66f));
		m.add_box(Vector3(-0.055f, 0.10f, -0.185f), Vector3(0.03f, 0.03f, 0.02f), MatColor(1.0f, 0.90f, 0.60f));
		m.add_box(Vector3( 0.055f, 0.10f, -0.185f), Vector3(0.03f, 0.03f, 0.02f), MatColor(1.0f, 0.90f, 0.60f));
		truck = m.build_mesh();
	}
	{ // City Bus: black tires, livery body, cream upper band, dark wraparound windows, white roof
		MeshData m;
		m.add_box(Vector3(0, 0.045f, 0), Vector3(0.18f, 0.05f, 0.42f), MatColor(0.11f, 0.11f, 0.12f));
		m.add_box(Vector3(0, 0.125f, 0), Vector3(0.18f, 0.11f, 0.42f), LiveryColor(0.96f));
		m.add_box(Vector3(0, 0.205f, 0), Vector3(0.18f, 0.07f, 0.41f), MatColor(0.92f, 0.90f, 0.84f));
		m.add_box(Vector3(0, 0.205f, -0.02f), Vector3(0.186f, 0.05f, 0.36f), MatColor(0.14f, 0.22f, 0.32f));
		m.add_box(Vector3(0, 0.248f, 0), Vector3(0.17f, 0.025f, 0.39f), MatColor(0.88f, 0.88f, 0.90f));
		bus = m.build_mesh();
	}
	{ // Streetcar / Tram: steel bogie, livery skirt, cream/glass windows, roof pantograph
		MeshData m;
		m.add_box(Vector3(0, 0.045f, 0), Vector3(0.18f, 0.05f, 0.46f), MatColor(0.15f, 0.15f, 0.17f));
		m.add_box(Vector3(0, 0.125f, 0), Vector3(0.19f, 0.11f, 0.46f), LiveryColor(0.95f));
		m.add_box(Vector3(0, 0.205f, 0), Vector3(0.19f, 0.08f, 0.44f), MatColor(0.92f, 0.88f, 0.72f));
		m.add_box(Vector3(0, 0.205f, 0), Vector3(0.196f, 0.055f, 0.38f), MatColor(0.14f, 0.22f, 0.32f));
		m.add_box(Vector3(0, 0.295f, 0), Vector3(0.05f, 0.11f, 0.06f), MatColor(0.45f, 0.46f, 0.50f));
		tram = m.build_mesh();
	}
	{ // Cargo Ship / Ferry: brick-red hull below waterline, dark steel upper hull, colorful cargo containers, white bridge + livery funnel
		MeshData m;
		m.add_box(Vector3(0, 0.04f, 0.02f), Vector3(0.32f, 0.08f, 0.74f), MatColor(0.62f, 0.20f, 0.16f)); // brick-red lower hull
		m.add_box(Vector3(0, 0.12f, 0.02f), Vector3(0.33f, 0.09f, 0.76f), MatColor(0.22f, 0.25f, 0.30f)); // dark naval-grey hull
		m.add_pitched_roof(Vector3(0, 0.04f, -0.37f), 0.26f, 0.18f, 0.12f, false, MatColor(0.26f, 0.28f, 0.32f)); // bow prow
		m.add_box(Vector3(-0.07f, 0.20f, -0.10f), Vector3(0.11f, 0.08f, 0.22f), MatColor(0.78f, 0.28f, 0.20f)); // cargo container 1
		m.add_box(Vector3( 0.07f, 0.20f, -0.06f), Vector3(0.11f, 0.08f, 0.22f), MatColor(0.22f, 0.52f, 0.62f)); // cargo container 2
		m.add_box(Vector3(0.0f, 0.24f, 0.20f), Vector3(0.24f, 0.16f, 0.18f), MatColor(0.92f, 0.92f, 0.90f)); // white bridge tower
		m.add_box(Vector3(0.0f, 0.28f, 0.14f), Vector3(0.25f, 0.05f, 0.08f), MatColor(0.14f, 0.22f, 0.32f)); // bridge glass
		m.add_prism_cone(Vector3(0.0f, 0.32f, 0.24f), 0.05f, 0.04f, 0.11f, 6, LiveryColor(0.95f)); // company funnel
		ship = m.build_mesh();
	}
	{ // Jet Airliner: brushed white-silver fuselage & swept wings, dark jet nacelles, cockpit glass, livery tail & cheatline
		MeshData m;
		m.add_box(Vector3(0, 0.10f, 0), Vector3(0.16f, 0.15f, 0.78f), MatColor(0.92f, 0.93f, 0.95f));
		m.add_box(Vector3(0, 0.11f, 0), Vector3(0.166f, 0.035f, 0.74f), LiveryColor(0.95f)); // livery cheatline
		m.add_box(Vector3(0, 0.14f, -0.32f), Vector3(0.12f, 0.05f, 0.09f), MatColor(0.14f, 0.22f, 0.32f)); // cockpit glass
		m.add_box(Vector3(0, 0.09f, 0.02f), Vector3(0.86f, 0.035f, 0.20f), MatColor(0.84f, 0.86f, 0.90f)); // wings
		m.add_box(Vector3(-0.22f, 0.05f, -0.02f), Vector3(0.07f, 0.06f, 0.14f), MatColor(0.28f, 0.30f, 0.34f)); // engine L
		m.add_box(Vector3( 0.22f, 0.05f, -0.02f), Vector3(0.07f, 0.06f, 0.14f), MatColor(0.28f, 0.30f, 0.34f)); // engine R
		m.add_box(Vector3(0, 0.13f, 0.34f), Vector3(0.34f, 0.03f, 0.10f), MatColor(0.84f, 0.86f, 0.90f)); // tailplane
		m.add_box(Vector3(0, 0.25f, 0.33f), Vector3(0.04f, 0.19f, 0.13f), LiveryColor(0.95f)); // livery tail fin
		plane = m.build_mesh();
	}
	{ // Helicopter: black skids, painted fuselage, bubble glass canopy, livery tail boom & fin
		MeshData m;
		m.add_box(Vector3(-0.08f, 0.02f, -0.02f), Vector3(0.025f, 0.025f, 0.32f), MatColor(0.14f, 0.14f, 0.16f));
		m.add_box(Vector3( 0.08f, 0.02f, -0.02f), Vector3(0.025f, 0.025f, 0.32f), MatColor(0.14f, 0.14f, 0.16f));
		m.add_box(Vector3(0, 0.12f, -0.04f), Vector3(0.20f, 0.17f, 0.34f), LiveryColor(0.95f));
		m.add_box(Vector3(0, 0.14f, -0.17f), Vector3(0.17f, 0.09f, 0.09f), MatColor(0.14f, 0.24f, 0.35f));
		m.add_box(Vector3(0, 0.13f, 0.24f), Vector3(0.06f, 0.06f, 0.30f), LiveryColor(0.90f));
		m.add_box(Vector3(0, 0.20f, 0.38f), Vector3(0.04f, 0.12f, 0.07f), MatColor(0.94f, 0.84f, 0.20f));
		heli = m.build_mesh();
	}
	{ // Helicopter Main Rotor
		MeshData m;
		m.add_box(Vector3(0, 0.02f, 0), Vector3(0.78f, 0.02f, 0.05f), MatColor(0.18f, 0.18f, 0.20f));
		m.add_box(Vector3(0, 0.02f, 0), Vector3(0.05f, 0.02f, 0.78f), MatColor(0.18f, 0.18f, 0.20f));
		rotor = m.build_mesh();
	}
	{ // Exhaust / Steam Puff
		MeshData m;
		m.add_prism_cone(Vector3(0, -0.05f, 0), 0.11f, 0.08f, 0.11f, 6, MatColor(0.78f, 0.80f, 0.83f));
		effect = m.build_mesh();
	}
}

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
	ClassDB::bind_method(D_METHOD("get_stats"), &OpenTTDWorld3D::get_stats);
	ClassDB::bind_method(D_METHOD("is_world_ready"), &OpenTTDWorld3D::is_world_ready);
	ClassDB::bind_method(D_METHOD("get_active_subviewport_count"), &OpenTTDWorld3D::get_active_subviewport_count);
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
	this->selection_mat->set_albedo(Color(1.0f, 0.92f, 0.25f, 0.72f));

	this->selection_red_mat.instantiate();
	this->selection_red_mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
	this->selection_red_mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
	this->selection_red_mat->set_albedo(Color(1.0f, 0.22f, 0.18f, 0.78f));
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
	this->env_res->set_tonemap_exposure(0.95f);
	this->env_res->set_fog_enabled(true);
	this->env_res->set_fog_density(0.0014f);
	this->env_res->set_fog_light_color(Color(0.68f, 0.80f, 0.92f));

	this->world_env = memnew(WorldEnvironment);
	this->world_env->set_name("WorldEnvironment");
	this->world_env->set_environment(this->env_res);
	this->add_child(this->world_env);

	this->sun_light = memnew(DirectionalLight3D);
	this->sun_light->set_name("SunLight");
	this->sun_light->set_rotation_degrees(Vector3(-42.0f, 36.0f, 0.0f));
	this->sun_light->set_color(Color(1.0f, 0.95f, 0.88f));
	this->sun_light->set_param(Light3D::PARAM_ENERGY, 1.48f);
	this->sun_light->set_shadow(true);
	this->sun_light->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, 180.0f);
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
	Ref<ArrayMesh> loco, wagon_pax, wagon_freight, truck, bus, tram, ship, plane, heli, rotor, effect;
	BuildVehicleMeshes(loco, wagon_pax, wagon_freight, truck, bus, tram, ship, plane, heli, rotor, effect);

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
	this->mm_train_wagon = make_mm("TrainsWagon", wagon_pax);
	this->mm_train_freight = make_mm("TrainsFreight", wagon_freight);
	this->mm_road_truck = make_mm("RoadTrucks", truck);
	this->mm_road_bus = make_mm("RoadBuses", bus);
	this->mm_road_tram = make_mm("RoadTrams", tram);
	this->mm_ship = make_mm("Ships", ship);
	this->mm_plane = make_mm("Airplanes", plane);
	this->mm_heli = make_mm("Helicopters", heli);
	this->mm_rotor = make_mm("Rotors", rotor);
	this->mm_effect = make_mm("Effects", effect);
}

void OpenTTDWorld3D::SetupSubViewports()
{
	Ref<World3D> shared_world = this->get_world_3d();
	for (int i = 0; i < GODOT_3D_MAX_SUBVIEWPORTS; i++) {
		SubViewport *sv = memnew(SubViewport);
		sv->set_name(String("EmbeddedVP_") + String::num_int64(i + 1));
		sv->set_world_3d(shared_world);
		sv->set_size(Vector2i(192, 128));
		sv->set_msaa_3d(Viewport::MSAA_2X);
		sv->set_handle_input_locally(false);
		sv->set_update_mode(SubViewport::UPDATE_DISABLED);
		this->add_child(sv);

		Camera3D *cam = memnew(Camera3D);
		cam->set_name("EmbeddedCamera");
		cam->set_fov(38.0f);
		cam->set_near(0.15f);
		cam->set_far(450.0f);
		cam->set_current(true);
		sv->add_child(cam);

		this->subvp_slots[i].vp = sv;
		this->subvp_slots[i].cam = cam;
		this->subvp_slots[i].has_smooth = false;
	}
}

void OpenTTDWorld3D::SetupSelectionHighlight()
{
	this->selection_mesh = memnew(MeshInstance3D);
	this->selection_mesh->set_name("SelectionHighlight");
	this->selection_mesh->set_visible(false);
	this->add_child(this->selection_mesh);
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
	} else if (new_meta.camera_jump_pending) {
		this->cam_target_goal = Vector3(new_meta.jump_target_gx, new_meta.jump_target_gy, new_meta.jump_target_gz);
	}
	if (new_meta.zoom_steps_pending != 0) {
		this->zoom_camera(std::pow(1.28f, static_cast<float>(new_meta.zoom_steps_pending)));
	}

	// Follow vehicle smoothly if OpenTTD viewport is following one
	if (new_meta.follow_vehicle_id >= 0) {
		auto it = this->vehicle_smooth.find(new_meta.follow_vehicle_id);
		if (it != this->vehicle_smooth.end()) {
			this->cam_target_goal = it->second.pos;
		}
	}

	this->UpdateCameraTransform(delta);
	Godot3DCollectSubViewports(this->active_subviewports);
	this->UpdateChunksAroundCamera();
	this->UpdateVehicles(delta);
	this->UpdateSubViewports(delta);
	this->UpdateSelectionHighlight();

	this->label_refresh_accum += delta;
	if (this->label_refresh_accum >= 0.25 || map_reset) {
		this->label_refresh_accum = 0.0;
		Godot3DCollectLabels(this->latest_labels, 64);
	}
	this->UpdateFloatingLabels();

	// Keep OpenTTD's SmallMap indicator & toolbar zoom state aligned with the 3D camera
	this->viewport_sync_accum += delta;
	if (this->viewport_sync_accum >= 0.12) {
		this->viewport_sync_accum = 0.0;
		Godot3DSyncViewportFocus(this->cam_target.x, this->cam_target.z, this->cam_distance);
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
	std::sort(list.begin(), list.end(), [](const Candidate &a, const Candidate &b) {
		return a.dist_sq < b.dist_sq;
	});

	int budget = 8;
	bool check_hashes = ((this->frame_seq % 4) == 0);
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
	Godot3DFillChunk(chunk.cx, chunk.cy, CHUNK_SIZE, chunk.tiles);
	if (chunk.tiles.empty()) return;

	MeshData terrain;
	MeshData water;
	MeshData buildings;

	int base_tx = chunk.cx * CHUNK_SIZE;
	int base_ty = chunk.cy * CHUNK_SIZE;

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

			bool is_plain_water = (td.tile_class == Godot3DTileClass::Water && td.water_kind != 2);

			// Terrain surface & slope triangulation
			Color g_col = ComputeGroundColor(td, this->meta.climate, tx, ty);
			if (is_plain_water) {
				// Seabed slightly below water surface
				Color seabed(0.16f, 0.24f, 0.26f);
				terrain.add_quad_facing(gA + Vector3(0, -0.06f, 0), gB + Vector3(0, -0.06f, 0), gC + Vector3(0, -0.06f, 0), gD + Vector3(0, -0.06f, 0), Vector3(0, 1, 0), seabed);
			} else if (td.tile_class == Godot3DTileClass::Coast) {
				Color sand(0.76f, 0.71f, 0.50f);
				if (td.ground_kind == 2) sand = Color(0.50f, 0.48f, 0.44f);
				terrain.add_quad_facing(tA, tB, tC, tD, Vector3(0, 1, 0), sand);
				// Coastal shallow water wedge at sea height 0.08
				float water_y = std::min({hn, hw, he, hs}) + 0.08f;
				water.add_quad_facing(Vector3(x0, water_y, z0), Vector3(x1, water_y, z0), Vector3(x1, water_y, z1), Vector3(x0, water_y, z1), Vector3(0, 1, 0), Color(0.18f, 0.56f, 0.72f));
			} else {
				Color surf_col = g_col;
				if (td.tile_class == Godot3DTileClass::Station || td.tile_class == Godot3DTileClass::Depot) {
					surf_col = Color(0.45f, 0.46f, 0.48f);
				} else if (td.tile_class == Godot3DTileClass::House || td.tile_class == Godot3DTileClass::Industry) {
					surf_col = Color(0.50f, 0.50f, 0.49f);
				}
				// Split along shorter diagonal / matching corner heights
				if (std::abs(fn - fs) < std::abs(fw - fe)) {
					terrain.add_tri_facing(tA, tB, tC, Vector3(0, 1, 0), surf_col);
					terrain.add_tri_facing(tA, tC, tD, Vector3(0, 1, 0), surf_col);
				} else {
					terrain.add_tri_facing(tA, tB, tD, Vector3(0, 1, 0), surf_col);
					terrain.add_tri_facing(tB, tC, tD, Vector3(0, 1, 0), surf_col);
				}

				// Retaining foundation walls when leveled/inclined above ground corners
				if (td.foundation_type != 0) {
					Color stone(0.52f, 0.50f, 0.47f);
					if (fn > hn || fw > hw) terrain.add_quad_facing(tB, tA, gA, gB, Vector3(0, 0, -1), stone);
					if (fw > hw || fs > hs) terrain.add_quad_facing(tC, tB, gB, gC, Vector3(1, 0, 0), stone);
					if (fs > hs || fe > he) terrain.add_quad_facing(tD, tC, gC, gD, Vector3(0, 0, 1), stone);
					if (fe > he || fn > hn) terrain.add_quad_facing(tA, tD, gD, gA, Vector3(-1, 0, 0), stone);
				}
			}

			float surf_mid_y = (fn + fw + fe + fs) * 0.25f;
			Vector3 tile_center(x0 + 0.5f, surf_mid_y, z0 + 0.5f);
			uint32_t rnd = HashTileCoord(tx, ty);

			// Water surfaces (Sea, Canal, River, Locks, Ship Depots)
			if (td.tile_class == Godot3DTileClass::Water || (td.tile_class == Godot3DTileClass::Depot && td.water_kind == 3) ||
			    (td.tile_class == Godot3DTileClass::Station && (td.station_kind == Godot3DStationKind::Buoy || td.station_kind == Godot3DStationKind::Dock))) {
				float wy = surf_mid_y + 0.08f;
				Color wc(0.11f, 0.44f, 0.68f);
				if (td.water_class == 1) wc = Color(0.14f, 0.50f, 0.72f); // Canal
				else if (td.water_class == 2) wc = Color(0.16f, 0.56f, 0.74f); // River
				water.add_quad_facing(Vector3(x0, wy, z0), Vector3(x1, wy, z0), Vector3(x1, wy, z1), Vector3(x0, wy, z1), Vector3(0, 1, 0), wc);

				if (td.water_kind == 2) { // Ship Lock walls
					Vector3 fdir = DiagDirToVec3(td.dir);
					Vector3 side = fdir.cross(Vector3(0, 1, 0)).normalized();
					Color lock_stone(0.56f, 0.55f, 0.52f);
					buildings.add_box(tile_center + side * 0.42f + Vector3(0, 0.14f, 0), Vector3(0.14f, 0.28f, 0.14f) + Vector3(std::abs(fdir.x) * 0.8f, 0, std::abs(fdir.z) * 0.8f), lock_stone);
					buildings.add_box(tile_center - side * 0.42f + Vector3(0, 0.14f, 0), Vector3(0.14f, 0.28f, 0.14f) + Vector3(std::abs(fdir.x) * 0.8f, 0, std::abs(fdir.z) * 0.8f), lock_stone);
				}
			}

			// Rails & Roads
			if (td.rail_bits != 0) {
				BuildRailTracks(terrain, tx, ty, td);
			}
			if (td.has_road || td.has_tram) {
				BuildRoadAndTram(terrain, tx, ty, td);
				if (td.tile_class == Godot3DTileClass::RoadRailCrossing) {
					Color bar_col = (td.variant != 0) ? Color(0.95f, 0.18f, 0.16f) : Color(0.95f, 0.85f, 0.20f);
					buildings.add_box(tile_center + Vector3(0.28f, 0.16f, 0.28f), Vector3(0.06f, 0.30f, 0.06f), bar_col);
					buildings.add_box(tile_center + Vector3(-0.28f, 0.16f, -0.28f), Vector3(0.06f, 0.30f, 0.06f), bar_col);
				}
			}

			// Bridges overhead
			if (td.bridge_above) {
				float by = static_cast<float>(td.bridge_above_height) * HEIGHT_SCALE + 0.12f;
				bool axis_x = (td.bridge_above_axis == 0);
				Vector3 p0 = axis_x ? Vector3(x0, by, z0 + 0.5f) : Vector3(x0 + 0.5f, by, z0);
				Vector3 p1 = axis_x ? Vector3(x1, by, z0 + 0.5f) : Vector3(x0 + 0.5f, by, z1);
				Color deck_col(0.46f, 0.47f, 0.50f);
				Color side_col(0.68f, 0.36f, 0.26f);
				if (td.bridge_above_type >= 6) side_col = Color(0.32f, 0.52f, 0.72f); // tubular/steel
				terrain.add_beam(p0, p1, 0.62f, 0.10f, deck_col);
				Vector3 side_v = axis_x ? Vector3(0, 0, 0.32f) : Vector3(0.32f, 0, 0);
				buildings.add_beam(p0 + side_v + Vector3(0, 0.10f, 0), p1 + side_v + Vector3(0, 0.10f, 0), 0.05f, 0.18f, side_col);
				buildings.add_beam(p0 - side_v + Vector3(0, 0.10f, 0), p1 - side_v + Vector3(0, 0.10f, 0), 0.05f, 0.18f, side_col);
				// Support pillars down to terrain/water
				float pillar_h = std::max(0.2f, by - surf_mid_y);
				buildings.add_box(Vector3(x0 + 0.5f, surf_mid_y + pillar_h * 0.5f, z0 + 0.5f), Vector3(0.18f, pillar_h, 0.18f), Color(0.55f, 0.54f, 0.52f));
			}

			// Bridge ramps & Tunnels
			if (td.tile_class == Godot3DTileClass::BridgeRamp) {
				Vector3 fdir = DiagDirToVec3(td.dir); // points onto bridge
				Vector3 entrance = tile_center - fdir * 0.5f;
				Vector3 top_exit = tile_center + fdir * 0.5f + Vector3(0, HEIGHT_SCALE, 0);
				terrain.add_beam(entrance, top_exit, 0.58f, 0.12f, Color(0.50f, 0.49f, 0.48f));
			} else if (td.tile_class == Godot3DTileClass::Tunnel) {
				Vector3 portal = tile_center;
				Color arch(0.45f, 0.43f, 0.40f);
				buildings.add_box(portal + Vector3(0, 0.24f, 0), Vector3(0.68f, 0.48f, 0.68f), arch);
				buildings.add_box(portal + Vector3(0, 0.16f, 0), Vector3(0.36f, 0.30f, 0.72f), Color(0.08f, 0.08f, 0.10f));
			}

			// Depots (Rail, Road, Ship)
			if (td.tile_class == Godot3DTileClass::Depot) {
				Color own_col = RgbToColor(td.owner_rgb);
				Vector3 fdir = DiagDirToVec3(td.dir);
				bool along_x = std::abs(fdir.x) > 0.5f;
				buildings.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.68f, 0.48f, 0.68f), Color(0.70f, 0.66f, 0.60f));
				buildings.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0), 0.72f, 0.72f, 0.20f, along_x, own_col.lerp(Color(0.55f, 0.28f, 0.22f), 0.4f));
				buildings.add_box(tile_center + fdir * 0.35f + Vector3(0, 0.16f, 0), Vector3(along_x ? 0.06f : 0.36f, 0.32f, along_x ? 0.36f : 0.06f), Color(0.12f, 0.12f, 0.14f));
			}

			// Stations
			if (td.tile_class == Godot3DTileClass::Station) {
				Color own_col = RgbToColor(td.owner_rgb);
				switch (td.station_kind) {
					case Godot3DStationKind::Rail:
					case Godot3DStationKind::RailWaypoint: {
						bool along_x = (td.dir == 0);
						Vector3 side = along_x ? Vector3(0, 0, 0.32f) : Vector3(0.32f, 0, 0);
						Color plat(0.74f, 0.73f, 0.70f);
						Vector3 ps = along_x ? Vector3(0.96f, 0.14f, 0.24f) : Vector3(0.24f, 0.14f, 0.96f);
						buildings.add_box(tile_center + side + Vector3(0, 0.07f, 0), ps, plat);
						buildings.add_box(tile_center - side + Vector3(0, 0.07f, 0), ps, plat);
						if (td.station_kind == Godot3DStationKind::Rail) {
							Vector3 rs = along_x ? Vector3(0.88f, 0.08f, 0.78f) : Vector3(0.78f, 0.08f, 0.88f);
							buildings.add_box(tile_center + Vector3(0, 0.42f, 0), rs, own_col.lerp(Color(0.88f, 0.88f, 0.90f), 0.45f));
						}
						break;
					}
					case Godot3DStationKind::Truck:
					case Godot3DStationKind::Bus:
					case Godot3DStationKind::RoadWaypoint:
						buildings.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.72f, 0.36f, 0.72f), Color(0.68f, 0.66f, 0.64f));
						buildings.add_box(tile_center + Vector3(0, 0.38f, 0), Vector3(0.76f, 0.06f, 0.76f), own_col);
						break;
					case Godot3DStationKind::Airport:
						if (td.variant == 1) { // Hangar
							buildings.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.82f, 0.56f, 0.82f), Color(0.74f, 0.76f, 0.80f));
							buildings.add_pitched_roof(tile_center + Vector3(0, 0.56f, 0), 0.84f, 0.84f, 0.22f, true, own_col);
						} else if (td.variant == 2) { // Single control tower per airport
							terrain.add_box(tile_center + Vector3(0, 0.02f, 0), Vector3(0.96f, 0.04f, 0.96f), Color(0.24f, 0.25f, 0.27f));
							buildings.add_box(tile_center + Vector3(0, 0.52f, 0), Vector3(0.26f, 1.04f, 0.26f), Color(0.80f, 0.80f, 0.83f));
							buildings.add_box(tile_center + Vector3(0, 1.10f, 0), Vector3(0.38f, 0.18f, 0.38f), Color(0.40f, 0.78f, 0.94f));
							buildings.add_box(tile_center + Vector3(0, 1.22f, 0), Vector3(0.42f, 0.05f, 0.42f), own_col);
						} else { // Apron/Runway
							terrain.add_box(tile_center + Vector3(0, 0.02f, 0), Vector3(0.96f, 0.04f, 0.96f), Color(0.24f, 0.25f, 0.27f));
							if ((rnd % 5) == 0) { // Runway centerline stripe
								terrain.add_box(tile_center + Vector3(0, 0.045f, 0), Vector3(0.55f, 0.01f, 0.12f), Color(0.92f, 0.92f, 0.94f));
							}
						}
						break;
					case Godot3DStationKind::Dock:
						buildings.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.78f, 0.24f, 0.78f), Color(0.56f, 0.48f, 0.36f));
						buildings.add_box(tile_center + Vector3(0, 0.36f, 0), Vector3(0.36f, 0.20f, 0.36f), own_col);
						break;
					case Godot3DStationKind::Buoy:
						buildings.add_prism_cone(tile_center + Vector3(0, 0.10f, 0), 0.16f, 0.04f, 0.34f, 6, Color(0.92f, 0.24f, 0.20f));
						break;
					default:
						break;
				}
			}

			// Town Houses
			if (td.tile_class == Godot3DTileClass::House) {
				float stage_scale = (td.construction_stage < 3) ? (0.30f + 0.22f * td.construction_stage) : 1.0f;
				uint32_t kind = (td.extra_id + (rnd & 0xFF)) % 6;
				float bh = (0.45f + (kind * 0.22f)) * stage_scale;
				float bw = 0.58f + ((rnd >> 8) & 3) * 0.06f;
				float bd = 0.58f + ((rnd >> 10) & 3) * 0.06f;

				static const Color kWallColors[6] = {
					Color(0.76f, 0.68f, 0.56f),
					Color(0.68f, 0.42f, 0.34f),
					Color(0.64f, 0.67f, 0.72f),
					Color(0.78f, 0.66f, 0.46f),
					Color(0.50f, 0.58f, 0.68f),
					Color(0.70f, 0.58f, 0.48f),
				};
				Color wcol = kWallColors[td.extra_id % 6];
				if (td.construction_stage < 3) wcol = Color(0.68f, 0.56f, 0.42f); // Scaffolding tone

				buildings.add_box(tile_center + Vector3(0, bh * 0.5f, 0), Vector3(bw, bh, bd), wcol);
				if (td.construction_stage >= 3) {
					if (kind >= 4) {
						// Skyscraper / modern flat roof + penthouse
						buildings.add_box(tile_center + Vector3(0, bh + 0.10f, 0), Vector3(bw * 0.65f, 0.20f, bd * 0.65f), wcol * 0.88f);
					} else {
						Color rcol = (kind % 2 == 0) ? Color(0.68f, 0.28f, 0.22f) : Color(0.36f, 0.39f, 0.44f);
						buildings.add_pitched_roof(tile_center + Vector3(0, bh, 0), bw + 0.04f, bd + 0.04f, 0.20f, (rnd & 1) != 0, rcol);
					}
				}
			}

			// Industries (100% deterministic per industry type + tile coordinate, never animated)
			if (td.tile_class == Godot3DTileClass::Industry) {
				uint32_t kind = (static_cast<uint32_t>(td.extra_id) * 3u + (rnd & 3u)) % 5u;
				if (kind == 0) { // Factory hall + twin smokestacks
					buildings.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.84f, 0.56f, 0.78f), Color(0.64f, 0.46f, 0.38f));
					buildings.add_prism_cone(tile_center + Vector3(0.26f, 0.56f, -0.22f), 0.08f, 0.05f, 0.72f, 6, Color(0.45f, 0.42f, 0.40f));
					buildings.add_prism_cone(tile_center + Vector3(0.05f, 0.56f, -0.22f), 0.08f, 0.05f, 0.64f, 6, Color(0.45f, 0.42f, 0.40f));
				} else if (kind == 1) { // Cooling tower / silo
					buildings.add_prism_cone(tile_center, 0.34f, 0.24f, 0.96f, 8, Color(0.74f, 0.74f, 0.76f));
				} else if (kind == 2) { // Storage tanks
					buildings.add_prism_cone(tile_center + Vector3(-0.20f, 0, -0.15f), 0.18f, 0.18f, 0.45f, 8, Color(0.84f, 0.85f, 0.88f));
					buildings.add_prism_cone(tile_center + Vector3( 0.20f, 0,  0.18f), 0.18f, 0.18f, 0.52f, 8, Color(0.80f, 0.82f, 0.85f));
				} else if (kind == 3) { // Mine headframe / derrick
					buildings.add_prism_cone(tile_center, 0.30f, 0.06f, 0.92f, 4, Color(0.42f, 0.44f, 0.48f));
					buildings.add_box(tile_center + Vector3(0, 0.18f, 0.24f), Vector3(0.48f, 0.36f, 0.32f), Color(0.54f, 0.38f, 0.30f));
				} else { // Warehouse / barn
					buildings.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.76f, 0.44f, 0.74f), Color(0.72f, 0.30f, 0.24f));
					buildings.add_pitched_roof(tile_center + Vector3(0, 0.44f, 0), 0.80f, 0.78f, 0.24f, true, Color(0.36f, 0.36f, 0.38f));
				}
			}

			// Special Objects (Transmitters, Lighthouses, Statues, Company HQ)
			if (td.tile_class == Godot3DTileClass::Object) {
				if (td.extra_id == 0) { // Transmitter tower
					buildings.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.42f, 0.20f, 0.42f), Color(0.55f, 0.55f, 0.58f));
					buildings.add_prism_cone(tile_center + Vector3(0, 0.20f, 0), 0.14f, 0.02f, 1.45f, 4, Color(0.86f, 0.28f, 0.24f));
				} else if (td.extra_id == 1) { // Lighthouse
					buildings.add_prism_cone(tile_center, 0.22f, 0.11f, 1.10f, 8, Color(0.95f, 0.94f, 0.92f));
					buildings.add_box(tile_center + Vector3(0, 1.15f, 0), Vector3(0.24f, 0.14f, 0.24f), Color(0.98f, 0.90f, 0.32f));
				} else { // HQ / Statue
					buildings.add_box(tile_center + Vector3(0, 0.35f, 0), Vector3(0.62f, 0.70f, 0.62f), RgbToColor(td.owner_rgb));
				}
			}

			// Trees (1..4 trees with trunk + multi-layer foliage)
			if (td.tile_class == Godot3DTileClass::Trees && td.tree_count > 0) {
				int count = std::min<int>(td.tree_count, 4);
				static constexpr float kTreeOff[4][2] = {
					{-0.22f, -0.22f}, {0.22f, 0.20f}, {-0.20f, 0.22f}, {0.22f, -0.20f}
				};
				bool conifer = (this->meta.climate == Godot3DClimate::Arctic) || ((td.tree_type & 1) != 0);
				for (int ti = 0; ti < count; ti++) {
					uint32_t trnd = HashTileCoord(tx, ty, static_cast<uint32_t>(ti + 1));
					float ox = kTreeOff[ti][0] + ((trnd & 15) / 15.0f - 0.5f) * 0.12f;
					float oz = kTreeOff[ti][1] + (((trnd >> 4) & 15) / 15.0f - 0.5f) * 0.12f;
					float scale = 0.85f + (((trnd >> 8) & 15) / 15.0f) * 0.45f;
					float u = std::clamp(0.5f + ox, 0.1f, 0.9f);
					float v = std::clamp(0.5f + oz, 0.1f, 0.9f);
					Vector3 base(x0 + u, BilinearHeight(td, u, v, false), z0 + v);

					buildings.add_box(base + Vector3(0, 0.12f * scale, 0), Vector3(0.06f, 0.24f * scale, 0.06f), Color(0.32f, 0.20f, 0.12f));
					float tree_tint = 0.88f + (((trnd >> 12) & 15) / 15.0f) * 0.24f;
					Color leaf = conifer ? Color(0.11f * tree_tint, 0.32f * tree_tint, 0.14f * tree_tint)
					                     : Color(0.16f * tree_tint, 0.42f * tree_tint, 0.15f * tree_tint);
					if (this->meta.climate == Godot3DClimate::Arctic && td.ground_kind == 4) {
						leaf = Color(0.24f * tree_tint, 0.42f * tree_tint, 0.36f * tree_tint);
					}
					if (conifer) {
						buildings.add_prism_cone(base + Vector3(0, 0.20f * scale, 0), 0.18f * scale, 0.01f, 0.44f * scale, 5, leaf);
						buildings.add_prism_cone(base + Vector3(0, 0.36f * scale, 0), 0.13f * scale, 0.01f, 0.34f * scale, 5, ShadeCol(leaf, 1.12f));
					} else {
						buildings.add_prism_cone(base + Vector3(0, 0.22f * scale, 0), 0.19f * scale, 0.14f * scale, 0.28f * scale, 6, leaf);
					}
				}
			}
		}
	}

	chunk.terrain_mesh->set_mesh(terrain.build_mesh());
	chunk.water_mesh->set_mesh(water.build_mesh());
	chunk.building_mesh->set_mesh(buildings.build_mesh());
}

void OpenTTDWorld3D::UpdateVehicles(double delta)
{
	Godot3DCollectVehicles(this->latest_vehicles);

	std::vector<std::pair<Transform3D, Color>> v_loco, v_wagon_pax, v_wagon_freight, v_truck, v_bus, v_tram, v_ship, v_plane, v_heli, v_rotor, v_effect;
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
				if (vd.subtype == 1) v_loco.emplace_back(tr, col);
				else if (vd.variant == 0) v_wagon_pax.emplace_back(tr, col);
				else v_wagon_freight.emplace_back(tr, col);
				break;
			case Godot3DVehicleKind::Road:
				if (vd.subtype == 1) v_bus.emplace_back(tr, col);
				else if (vd.subtype == 2) v_tram.emplace_back(tr, col);
				else v_truck.emplace_back(tr, col);
				break;
			case Godot3DVehicleKind::Ship:
				v_ship.emplace_back(tr, col);
				break;
			case Godot3DVehicleKind::Aircraft:
				if (vd.subtype == 1) v_heli.emplace_back(tr, col);
				else v_plane.emplace_back(tr, col);
				break;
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
	UpdateMultiMeshList(this->mm_train_wagon, v_wagon_pax);
	UpdateMultiMeshList(this->mm_train_freight, v_wagon_freight);
	UpdateMultiMeshList(this->mm_road_truck, v_truck);
	UpdateMultiMeshList(this->mm_road_bus, v_bus);
	UpdateMultiMeshList(this->mm_road_tram, v_tram);
	UpdateMultiMeshList(this->mm_ship, v_ship);
	UpdateMultiMeshList(this->mm_plane, v_plane);
	UpdateMultiMeshList(this->mm_heli, v_heli);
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
		return;
	}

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

	this->selection_mesh->set_material_override(sel.is_red ? this->selection_red_mat : this->selection_mat);
	this->selection_mesh->set_mesh(m.build_mesh());
}

void OpenTTDWorld3D::UpdateFloatingLabels()
{
	if (this->labels_layer == nullptr || this->camera == nullptr) return;

	size_t needed = this->latest_labels.size();
	while (this->label_pool.size() < needed) {
		Label *lbl = memnew(Label);
		lbl->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
		lbl->add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.85f));
		lbl->add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.9f));
		lbl->add_theme_constant_override("outline_size", 3);
		lbl->add_theme_font_size_override("font_size", 13);
		this->labels_layer->add_child(lbl);
		this->label_pool.push_back(lbl);
	}

	for (size_t i = 0; i < this->label_pool.size(); i++) {
		Label *lbl = this->label_pool[i];
		if (i >= needed || this->cam_distance > 85.0f) {
			lbl->set_visible(false);
			continue;
		}
		const Godot3DLabelData &ld = this->latest_labels[i];
		Vector3 wpos(ld.gx, ld.gy, ld.gz);
		if (this->camera->is_position_behind(wpos) || wpos.distance_squared_to(this->cam_target) > 3600.0f) {
			lbl->set_visible(false);
			continue;
		}
		Vector2 spos = this->camera->unproject_position(wpos);
		lbl->set_text(String::utf8(ld.text.c_str()));
		Color c = RgbToColor(ld.colour_rgb);
		if (ld.kind == Godot3DLabelData::Kind::Town) c = Color(1.0f, 0.98f, 0.85f);
		lbl->add_theme_color_override("font_color", c);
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
	return BilinearHeight(td, u, v, true);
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

	if (this->camera == nullptr || !this->meta.has_valid_map) {
		Godot3DSetPick(false, -1, -1, -1, -1, -1);
		return res;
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
	this->cam_yaw_goal_deg = std::fmod(this->cam_yaw_goal_deg + delta_yaw_deg + 720.0f, 360.0f);
	this->cam_pitch_goal_deg = std::clamp(this->cam_pitch_goal_deg + delta_pitch_deg, 12.0f, 85.0f);
}

void OpenTTDWorld3D::rotate_camera_step(float step_deg)
{
	this->orbit_camera(step_deg, 0.0f);
}

void OpenTTDWorld3D::pan_camera_relative(float right_tiles, float forward_tiles)
{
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
	this->cam_distance_goal = std::clamp(this->cam_distance_goal * factor, 6.0f, 140.0f);
}

void OpenTTDWorld3D::set_camera_preset(const String &preset)
{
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
	return d;
}

Dictionary OpenTTDWorld3D::get_stats() const
{
	Dictionary d;
	d["chunks_loaded"] = static_cast<int64_t>(this->chunks.size());
	d["chunks_rebuilt"] = static_cast<int64_t>(this->chunks_rebuilt_total);
	d["vehicle_count"] = static_cast<int64_t>(this->latest_vehicles.size());
	d["label_count"] = static_cast<int64_t>(this->latest_labels.size());
	d["map_size_x"] = static_cast<int64_t>(this->meta.size_x);
	d["map_size_y"] = static_cast<int64_t>(this->meta.size_y);
	d["climate"] = static_cast<int64_t>(this->meta.climate);
	d["world_ready"] = this->meta.has_valid_map;
	d["yaw"] = this->cam_yaw_deg;
	d["pitch"] = this->cam_pitch_deg;
	d["distance"] = this->cam_distance;
	d["subviewport_count"] = static_cast<int64_t>(this->active_subviewports.size());
	return d;
}
