/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/**
 * @file openttd_wildlife_3d.inl
 * Self-contained sculpted & animated wildlife meshes and simulation for OpenTTD 3D.
 *
 * Include strictly inside godot/src/openttd_world_3d.cpp AFTER `struct MeshData` is defined
 * (and inside the anonymous namespace where `using namespace godot;` is active).
 *
 * ============================================================================
 * PUBLIC API FOR `openttd_world_3d.cpp` (WorldWildlifeRoot owner)
 * ============================================================================
 * - Memory / Shutdown Safety:
 *   * ZERO static `Ref<...>`s live in this file.
 *   * `WildlifeState` is pure POD/STL only.
 *   * `BuildWildlifeSpeciesMeshes()` returns local `Ref<ArrayMesh>` values to be
 *     owned strictly by scene-tree `MultiMeshInstance3D` nodes under `"WorldWildlifeRoot"`.
 *
 * - Coordinate & Material Contract:
 *   * Forward axis: `+Z` (local `-X` = animal's right, `+X` = animal's left, `+Y` = up).
 *   * Origin `(0, 0, 0)`:
 *     - Land animals: ground contact plane at feet/hooves (`y = 0`).
 *     - Water animals (`Swan`, `Duck`, `Dolphin`): waterline (`y = 0`).
 *     - Flyers (`Hawk`, `Butterfly`): body/wing-root center (`y = 0`).
 *   * Aux meshes (`aux[s]`):
 *     - `WILDLIFE_AUX_NONE (0)`: unused (`aux[s]` is null).
 *     - `WILDLIFE_AUX_HEAD (1)`: head+neck mesh pivoted at `(0, 0, 0)` (neck base),
 *       1 transform per animal in `st.out_aux[s]`, grazing pitch rotates around `+X`.
 *     - `WILDLIFE_AUX_WING_PAIR (2)`: single wing half extending `+X` from root `(0, 0, 0)`,
 *       2 transforms per animal in `st.out_aux[s]` (left & right). Render with `CULL_DISABLED`!
 *   * Colors & Materials:
 *     - MultiMesh MUST set `use_colors(true)` and `use_custom_data(false)`.
 *     - Vertex colors are calibrated for `StandardMaterial3D` with:
 *       `FLAG_ALBEDO_FROM_VERTEX_COLOR = true`, `SHADING_MODE_PER_PIXEL`,
 *       `roughness = 0.86f`, `specular = 0.18f` (no albedo texture needed).
 *     - `Hawk` and `Butterfly` aux wings & `Butterfly` body should use `CULL_DISABLED`
 *       (safe to set `CULL_DISABLED` on all `aux` meshes; bodies are CW outward-wound).
 *     - `splash_ring` (breaching dolphin foam rings): `SHADING_MODE_UNSHADED`,
 *       `TRANSPARENCY_ALPHA`, `DEPTH_DRAW_DISABLED`, `CULL_DISABLED`,
 *       `FLAG_ALBEDO_FROM_VERTEX_COLOR = true`, `FLAG_DONT_RECEIVE_SHADOWS = true`.
 *     - Instance colors default to white `(1,1,1,1)` to preserve vertex colors, and tint
 *       brown cows, pastel Toyland bunnies, colorful butterflies, and alpha-fading splashes.
 *
 * - Entry Points:
 *   * `enum WildlifeSpecies : uint8_t` (`WILDLIFE_SPECIES_COUNT = 15`)
 *   * `enum WildlifeAuxMode : uint8_t` (`NONE`, `HEAD`, `WING_PAIR`)
 *   * `enum WildlifeHabitat : uint8_t` (`MEADOW`, `FOREST`, `SNOW`, `DESERT`, `CALM_WTR`, `DEEP_SEA`, `RIDGE`)
 *   * `struct WildlifeAnchor { Vector3 pos; Vector3 normal; int32_t tx, ty; uint8_t habitat; uint32_t seed; };`
 *   * `struct WildlifeSpeciesMeshes` + `WildlifeSpeciesMeshes BuildWildlifeSpeciesMeshes()`
 *   * `const char *WildlifeSpeciesName(uint8_t sp)`
 *   * `using WildlifeHeightQueryFn = float (*)(float wx, float wz, void *user);`
 *   * `struct WildlifeState` (plain POD/STL; outputs `out_body[N]`, `out_aux[N]`, `out_splashes`, `active_count`)
 *   * `void ResetWildlifeState(WildlifeState &st)`
 *   * `void UpdateWildlifeSim(WildlifeState &st, const std::vector<WildlifeAnchor> &anchors,
 *        const Vector3 &focus, int climate,
 *        float season_winter, float season_spring, float season_summer, float season_autumn,
 *        double delta, float view_dist,
 *        WildlifeHeightQueryFn height_query = nullptr, void *height_user = nullptr)`
 *   * `climate`: `0 = Temperate`, `1 = Arctic`, `2 = Tropic`, `3 = Toyland`.
 */

namespace {

constexpr float kWlPi = 3.14159265358979323846f;
constexpr float kWlTwoPi = 6.28318530717958647692f;

enum WildlifeSpecies : uint8_t {
	WILDLIFE_DEER_STAG = 0,
	WILDLIFE_DEER_DOE,
	WILDLIFE_SHEEP,
	WILDLIFE_COW,
	WILDLIFE_RABBIT,
	WILDLIFE_MOOSE,
	WILDLIFE_ARCTIC_FOX,
	WILDLIFE_CAMEL,
	WILDLIFE_GAZELLE,
	WILDLIFE_SWAN,
	WILDLIFE_DUCK,
	WILDLIFE_DOLPHIN,
	WILDLIFE_HAWK,
	WILDLIFE_BUTTERFLY,
	WILDLIFE_TOYLAND_BUNNY,
	WILDLIFE_SPECIES_COUNT
};

enum WildlifeAuxMode : uint8_t {
	WILDLIFE_AUX_NONE = 0,
	WILDLIFE_AUX_HEAD = 1,
	WILDLIFE_AUX_WING_PAIR = 2,
};

enum WildlifeHabitat : uint8_t {
	WILDLIFE_HAB_MEADOW   = 0, ///< Unbuilt grass/roughland outside cities (>=3 tiles from built tiles)
	WILDLIFE_HAB_FOREST   = 1, ///< Forest/tree clearings outside cities
	WILDLIFE_HAB_SNOW     = 2, ///< Arctic snowfields & snowy tree edges outside cities
	WILDLIFE_HAB_DESERT   = 3, ///< Tropic desert/sand dunes outside cities
	WILDLIFE_HAB_CALM_WTR = 4, ///< Calm rivers, lakes, sheltered coastal water outside cities
	WILDLIFE_HAB_DEEP_SEA = 5, ///< Open sea/ocean tiles surrounded by water
	WILDLIFE_HAB_RIDGE    = 6, ///< Elevated hillsides/rocks/forest ridges for soaring hawks
};

struct WildlifeAnchor {
	Vector3 pos = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 normal = Vector3(0.0f, 1.0f, 0.0f);
	int32_t tx = 0;
	int32_t ty = 0;
	uint8_t habitat = WILDLIFE_HAB_MEADOW;
	uint32_t seed = 0;
};

struct WildlifeSpeciesMeshes {
	Ref<ArrayMesh> body[WILDLIFE_SPECIES_COUNT];
	Ref<ArrayMesh> aux[WILDLIFE_SPECIES_COUNT];
	uint8_t aux_mode[WILDLIFE_SPECIES_COUNT]{};
	bool cast_shadows[WILDLIFE_SPECIES_COUNT]{};
	int32_t recommended_cap[WILDLIFE_SPECIES_COUNT]{};
	Ref<ArrayMesh> splash_ring;
};

using WildlifeHeightQueryFn = float (*)(float wx, float wz, void *user);

inline const char *WildlifeSpeciesName(uint8_t sp)
{
	switch (sp) {
		case WILDLIFE_DEER_STAG:     return "DeerStag";
		case WILDLIFE_DEER_DOE:      return "DeerDoe";
		case WILDLIFE_SHEEP:         return "Sheep";
		case WILDLIFE_COW:           return "Cow";
		case WILDLIFE_RABBIT:        return "Rabbit";
		case WILDLIFE_MOOSE:         return "Moose";
		case WILDLIFE_ARCTIC_FOX:    return "ArcticFox";
		case WILDLIFE_CAMEL:         return "Camel";
		case WILDLIFE_GAZELLE:       return "Gazelle";
		case WILDLIFE_SWAN:          return "Swan";
		case WILDLIFE_DUCK:          return "Duck";
		case WILDLIFE_DOLPHIN:       return "Dolphin";
		case WILDLIFE_HAWK:          return "Hawk";
		case WILDLIFE_BUTTERFLY:     return "Butterfly";
		case WILDLIFE_TOYLAND_BUNNY: return "ToylandBunny";
		default:                     return "Unknown";
	}
}

// ----------------------------------------------------------------------------
// Tiny self-contained math & hash helpers
// ----------------------------------------------------------------------------

inline float WlClamp01(float x)
{
	return std::clamp(x, 0.0f, 1.0f);
}

inline float WlSmoothStep(float e0, float e1, float x)
{
	float denom = e1 - e0;
	if (std::abs(denom) < 1e-6f) return (x >= e1) ? 1.0f : 0.0f;
	float t = WlClamp01((x - e0) / denom);
	return t * t * (3.0f - 2.0f * t);
}

inline float WlLerpF(float a, float b, float t)
{
	return a + (b - a) * t;
}

inline Color WlShade(const Color &c, float f)
{
	return Color(std::clamp(c.r * f, 0.0f, 1.0f), std::clamp(c.g * f, 0.0f, 1.0f), std::clamp(c.b * f, 0.0f, 1.0f), c.a);
}

// Convert intuitive sRGB authoring values to linear RGB for Godot StandardMaterial3D vertex/instance colors.
inline float WlSrgbChannel(float x)
{
	float c = WlClamp01(x);
	return (c <= 0.04045f) ? (c / 12.92f) : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

inline Color WlSrgb(float r, float g, float b, float a = 1.0f)
{
	return Color(WlSrgbChannel(r), WlSrgbChannel(g), WlSrgbChannel(b), a);
}

inline float WlWrapAngle(float a)
{
	float r = std::fmod(a + kWlPi, kWlTwoPi);
	if (r < 0.0f) r += kWlTwoPi;
	return r - kWlPi;
}

inline float WlLerpAngle(float a, float b, float t)
{
	return a + WlWrapAngle(b - a) * t;
}

inline uint32_t WlHashU32(uint32_t x)
{
	x ^= x >> 16;
	x *= 0x7FEB352Du;
	x ^= x >> 15;
	x *= 0x846CA68Bu;
	x ^= x >> 16;
	return x;
}

inline uint32_t WlHash2(int32_t x, int32_t y, uint32_t salt)
{
	uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + salt * 2246822519u;
	return WlHashU32(h);
}

inline float WlRand01(uint32_t &state)
{
	state = WlHashU32(state + 0x9E3779B9u);
	return static_cast<float>(state & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

inline float WlRandRange(uint32_t &state, float lo, float hi)
{
	return lo + (hi - lo) * WlRand01(state);
}

inline float WlDistXZSq(const Vector3 &a, const Vector3 &b)
{
	float dx = a.x - b.x;
	float dz = a.z - b.z;
	return dx * dx + dz * dz;
}

// ----------------------------------------------------------------------------
// Sculpted CW-wound geometry primitives built cleanly on MeshData
// ----------------------------------------------------------------------------

inline void WlAddTaperedTube(MeshData &m,
	const Vector3 &p0, float rx0, float ry0,
	const Vector3 &p1, float rx1, float ry1,
	int segs, const Color &col_top, const Color &col_bot,
	bool cap0 = true, bool cap1 = true, float mat_id = 0.0f)
{
	Vector3 axis = p1 - p0;
	float len = axis.length();
	if (len < 1e-5f) return;
	Vector3 dir = axis / len;
	Vector3 ref = (std::abs(dir.y) > 0.90f) ? Vector3(0.0f, 0.0f, 1.0f) : Vector3(0.0f, 1.0f, 0.0f);
	Vector3 side = dir.cross(ref).normalized();
	Vector3 up = side.cross(dir).normalized();
	if (up.y < 0.0f && std::abs(dir.y) <= 0.90f) {
		up = -up;
		side = -side;
	}

	int n_segs = std::max(segs, 5);
	float avg_rx = (rx0 + rx1) * 0.5f;
	float avg_ry = (ry0 + ry1) * 0.5f;
	float slope_x = (rx0 - rx1) / len;
	float slope_y = (ry0 - ry1) / len;
	const Vector2 uv0(0.0f, 0.0f), uv1(1.0f, 0.0f), uv2(1.0f, 1.0f), uv3(0.0f, 1.0f);

	for (int i = 0; i < n_segs; i++) {
		float a0 = (kWlTwoPi * static_cast<float>(i)) / static_cast<float>(n_segs);
		float a1 = (kWlTwoPi * static_cast<float>(i + 1)) / static_cast<float>(n_segs);
		float c0 = std::cos(a0), s0 = std::sin(a0);
		float c1 = std::cos(a1), s1 = std::sin(a1);

		Vector3 v00 = p0 + side * (c0 * rx0) + up * (s0 * ry0);
		Vector3 v10 = p0 + side * (c1 * rx0) + up * (s1 * ry0);
		Vector3 v11 = p1 + side * (c1 * rx1) + up * (s1 * ry1);
		Vector3 v01 = p1 + side * (c0 * rx1) + up * (s0 * ry1);

		float sl0 = slope_x * c0 * c0 + slope_y * s0 * s0;
		float sl1 = slope_x * c1 * c1 + slope_y * s1 * s1;
		Vector3 rn0 = (side * (c0 / std::max(avg_rx, 1e-4f)) + up * (s0 / std::max(avg_ry, 1e-4f))).normalized();
		Vector3 rn1 = (side * (c1 / std::max(avg_rx, 1e-4f)) + up * (s1 / std::max(avg_ry, 1e-4f))).normalized();
		Vector3 n0 = (rn0 + dir * sl0).normalized();
		Vector3 n1 = (rn1 + dir * sl1).normalized();
		Vector3 out = (n0 + n1);
		if (out.length_squared() < 1e-6f) out = rn0;

		float mid_up = 0.5f + 0.25f * (s0 + s1);
		Color fc = col_bot.lerp(col_top, WlClamp01(mid_up));
		m.add_quad_smooth(v00, v10, v11, v01, n0, n1, n1, n0, out, fc, uv0, uv1, uv2, uv3, mat_id, 0.0f);

		if (cap0 && std::max(rx0, ry0) > 1e-4f) {
			Color cc0 = col_bot.lerp(col_top, 0.35f);
			m.add_tri_facing(p0, v10, v00, -dir, WlShade(cc0, 0.88f), uv0, uv1, uv2, mat_id, 0.0f);
		}
		if (cap1 && std::max(rx1, ry1) > 1e-4f) {
			Color cc1 = col_bot.lerp(col_top, 0.60f);
			m.add_tri_facing(p1, v01, v11, dir, WlShade(cc1, 0.96f), uv0, uv1, uv2, mat_id, 0.0f);
		}
	}
}

inline void WlAddEllipsoid(MeshData &m, const Vector3 &center, float rx, float ry, float rz,
	int rings, int segs, const Color &col_top, const Color &col_bot, float mat_id = 0.0f)
{
	int nr = std::max(rings, 4);
	int ns = std::max(segs, 6);
	const Vector2 uv0(0.0f, 0.0f), uv1(1.0f, 0.0f), uv2(1.0f, 1.0f), uv3(0.0f, 1.0f);
	for (int r = 0; r < nr; r++) {
		float p0 = -0.5f * kWlPi + kWlPi * static_cast<float>(r) / static_cast<float>(nr);
		float p1 = -0.5f * kWlPi + kWlPi * static_cast<float>(r + 1) / static_cast<float>(nr);
		float cp0 = std::cos(p0), sp0 = std::sin(p0);
		float cp1 = std::cos(p1), sp1 = std::sin(p1);
		float shade_t = WlClamp01(0.5f + 0.25f * (sp0 + sp1));
		Color rc = col_bot.lerp(col_top, shade_t);
		for (int s = 0; s < ns; s++) {
			float a0 = kWlTwoPi * static_cast<float>(s) / static_cast<float>(ns);
			float a1 = kWlTwoPi * static_cast<float>(s + 1) / static_cast<float>(ns);
			float ca0 = std::cos(a0), sa0 = std::sin(a0);
			float ca1 = std::cos(a1), sa1 = std::sin(a1);

			Vector3 d00(cp0 * ca0, sp0, cp0 * sa0);
			Vector3 d10(cp0 * ca1, sp0, cp0 * sa1);
			Vector3 d11(cp1 * ca1, sp1, cp1 * sa1);
			Vector3 d01(cp1 * ca0, sp1, cp1 * sa0);

			Vector3 n00 = Vector3(d00.x / std::max(rx, 1e-4f), d00.y / std::max(ry, 1e-4f), d00.z / std::max(rz, 1e-4f)).normalized();
			Vector3 n10 = Vector3(d10.x / std::max(rx, 1e-4f), d10.y / std::max(ry, 1e-4f), d10.z / std::max(rz, 1e-4f)).normalized();
			Vector3 n11 = Vector3(d11.x / std::max(rx, 1e-4f), d11.y / std::max(ry, 1e-4f), d11.z / std::max(rz, 1e-4f)).normalized();
			Vector3 n01 = Vector3(d01.x / std::max(rx, 1e-4f), d01.y / std::max(ry, 1e-4f), d01.z / std::max(rz, 1e-4f)).normalized();

			Vector3 v00 = center + Vector3(d00.x * rx, d00.y * ry, d00.z * rz);
			Vector3 v10 = center + Vector3(d10.x * rx, d10.y * ry, d10.z * rz);
			Vector3 v11 = center + Vector3(d11.x * rx, d11.y * ry, d11.z * rz);
			Vector3 v01 = center + Vector3(d01.x * rx, d01.y * ry, d01.z * rz);
			Vector3 out = (n00 + n10 + n11 + n01);

			if (r > 0) {
				m.add_tri_smooth(v00, v10, v11, n00, n10, n11, out, rc, uv0, uv1, uv2, mat_id, 0.0f);
			}
			if (r < nr - 1) {
				m.add_tri_smooth(v00, v11, v01, n00, n11, n01, out, rc, uv0, uv2, uv3, mat_id, 0.0f);
			}
		}
	}
}

struct WlLoftRing {
	float z;
	float y;
	float rx;
	float ry;
	Color top;
	Color mid;
	Color bot;
};

template <typename ColorFn>
inline void WlAddLoftedBodyFn(MeshData &m, const WlLoftRing *rings, int count, int segs,
	bool cap_back, bool cap_front, ColorFn &&color_fn, float puff_amp = 0.0f)
{
	if (count < 2) return;
	int ns = std::max(segs, 6);
	const Vector2 uv0(0.0f, 0.0f), uv1(1.0f, 0.0f), uv2(1.0f, 1.0f), uv3(0.0f, 1.0f);

	auto sample_pt = [&](int ri, int si) -> Vector3 {
		const WlLoftRing &rg = rings[ri];
		float a = kWlTwoPi * static_cast<float>(si) / static_cast<float>(ns);
		float ca = std::cos(a);
		float sa = std::sin(a);
		float puff = (puff_amp > 0.0f) ? (1.0f + puff_amp * std::sin(a * 3.0f + static_cast<float>(ri) * 1.4f)) : 1.0f;
		return Vector3(ca * rg.rx * puff, rg.y + sa * rg.ry * puff, rg.z);
	};

	auto sample_n = [&](int ri, int si) -> Vector3 {
		const WlLoftRing &rg = rings[ri];
		float a = kWlTwoPi * static_cast<float>(si) / static_cast<float>(ns);
		float ca = std::cos(a), sa = std::sin(a);
		float dz = 0.0f, dr = 0.0f;
		if (ri > 0 && ri < count - 1) {
			dz = rings[ri + 1].z - rings[ri - 1].z;
			dr = ((rings[ri + 1].rx + rings[ri + 1].ry) - (rings[ri - 1].rx + rings[ri - 1].ry)) * 0.5f;
		} else if (ri == 0) {
			dz = rings[1].z - rings[0].z;
			dr = ((rings[1].rx + rings[1].ry) - (rings[0].rx + rings[0].ry)) * 0.5f;
		} else {
			dz = rings[ri].z - rings[ri - 1].z;
			dr = ((rings[ri].rx + rings[ri].ry) - (rings[ri - 1].rx + rings[ri - 1].ry)) * 0.5f;
		}
		float sl = (std::abs(dz) > 1e-4f) ? (-dr / dz) : 0.0f;
		Vector3 rad(ca / std::max(rg.rx, 1e-4f), sa / std::max(rg.ry, 1e-4f), 0.0f);
		return (rad.normalized() + Vector3(0.0f, 0.0f, sl * 0.85f)).normalized();
	};

	for (int r = 0; r < count - 1; r++) {
		const WlLoftRing &r0 = rings[r];
		const WlLoftRing &r1 = rings[r + 1];
		float z_mid = 0.5f * (r0.z + r1.z);
		for (int s = 0; s < ns; s++) {
			int sn = (s + 1) % ns;
			float a_mid = kWlTwoPi * (static_cast<float>(s) + 0.5f) / static_cast<float>(ns);
			float x_mid = std::cos(a_mid);
			float y_mid = std::sin(a_mid);

			Color base_c;
			if (y_mid >= 0.0f) {
				Color tcol = r0.top.lerp(r1.top, 0.5f);
				Color mcol = r0.mid.lerp(r1.mid, 0.5f);
				base_c = mcol.lerp(tcol, y_mid);
			} else {
				Color bcol = r0.bot.lerp(r1.bot, 0.5f);
				Color mcol = r0.mid.lerp(r1.mid, 0.5f);
				base_c = mcol.lerp(bcol, -y_mid);
			}
			Color fc = color_fn(base_c, r, z_mid, x_mid, y_mid);

			Vector3 p00 = sample_pt(r, s);
			Vector3 p10 = sample_pt(r, sn);
			Vector3 p11 = sample_pt(r + 1, sn);
			Vector3 p01 = sample_pt(r + 1, s);
			Vector3 n00 = sample_n(r, s);
			Vector3 n10 = sample_n(r, sn);
			Vector3 n11 = sample_n(r + 1, sn);
			Vector3 n01 = sample_n(r + 1, s);
			Vector3 out = (n00 + n10 + n11 + n01);
			m.add_quad_smooth(p00, p10, p11, p01, n00, n10, n11, n01, out, fc, uv0, uv1, uv2, uv3, 0.0f, 0.0f);
		}
	}

	if (cap_back) {
		Vector3 cb(0.0f, rings[0].y, rings[0].z - std::max(rings[0].rx, rings[0].ry) * 0.25f);
		for (int s = 0; s < ns; s++) {
			int sn = (s + 1) % ns;
			float a_mid = kWlTwoPi * (static_cast<float>(s) + 0.5f) / static_cast<float>(ns);
			Color fc = color_fn(rings[0].mid.lerp(rings[0].top, WlClamp01(std::sin(a_mid) * 0.5f + 0.5f)), 0, rings[0].z, std::cos(a_mid), std::sin(a_mid));
			m.add_tri_facing(cb, sample_pt(0, sn), sample_pt(0, s), Vector3(0.0f, 0.0f, -1.0f), WlShade(fc, 0.92f), uv0, uv1, uv2);
		}
	}
	if (cap_front) {
		int last = count - 1;
		Vector3 cf(0.0f, rings[last].y, rings[last].z + std::max(rings[last].rx, rings[last].ry) * 0.25f);
		for (int s = 0; s < ns; s++) {
			int sn = (s + 1) % ns;
			float a_mid = kWlTwoPi * (static_cast<float>(s) + 0.5f) / static_cast<float>(ns);
			Color fc = color_fn(rings[last].mid.lerp(rings[last].top, WlClamp01(std::sin(a_mid) * 0.5f + 0.5f)), last, rings[last].z, std::cos(a_mid), std::sin(a_mid));
			m.add_tri_facing(cf, sample_pt(last, s), sample_pt(last, sn), Vector3(0.0f, 0.0f, 1.0f), WlShade(fc, 0.96f), uv0, uv1, uv2);
		}
	}
}

inline void WlAddLoftedBody(MeshData &m, const WlLoftRing *rings, int count, int segs,
	bool cap_back = true, bool cap_front = true, float puff_amp = 0.0f)
{
	WlAddLoftedBodyFn(m, rings, count, segs, cap_back, cap_front,
		[](const Color &c, int, float, float, float) { return c; }, puff_amp);
}

inline void WlAddQuadLeg(MeshData &m, float x, float z_hip, float y_hip, float z_knee, float y_knee,
	float r_top, float r_knee, float r_hoof, const Color &coat, const Color &lower_col, const Color &hoof_col)
{
	WlAddTaperedTube(m, Vector3(x, y_hip, z_hip), r_top, r_top * 1.12f, Vector3(x, y_knee, z_knee), r_knee, r_knee, 6, coat, WlShade(coat, 0.90f), false, true);
	WlAddTaperedTube(m, Vector3(x, y_knee + 0.002f, z_knee), r_knee * 0.94f, r_knee * 0.94f, Vector3(x, 0.012f, z_knee + 0.002f), r_hoof * 0.85f, r_hoof * 0.85f, 6, lower_col, WlShade(lower_col, 0.86f), false, false);
	WlAddTaperedTube(m, Vector3(x, 0.013f, z_knee + 0.002f), r_hoof * 0.98f, r_hoof * 0.98f, Vector3(x, 0.0f, z_knee + 0.004f), r_hoof * 1.12f, r_hoof * 1.12f, 6, hoof_col, WlShade(hoof_col, 0.78f), true, true);
}

inline void WlAddThinPlate(MeshData &m, const Vector3 &a, const Vector3 &b, const Vector3 &c, const Vector3 &d,
	const Vector3 &out_top, float half_thick, const Color &top_col, const Color &bot_col)
{
	Vector3 n = out_top.normalized();
	Vector3 off = n * half_thick;
	Vector3 a0 = a + off, b0 = b + off, c0 = c + off, d0 = d + off;
	Vector3 a1 = a - off, b1 = b - off, c1 = c - off, d1 = d - off;
	m.add_quad_facing(a0, b0, c0, d0, n, top_col);
	m.add_quad_facing(a1, d1, c1, b1, -n, bot_col);
	Color edge = top_col.lerp(bot_col, 0.5f);
	Vector3 e0 = (b - a).cross(-n); if (e0.length_squared() < 1e-6f) e0 = Vector3(0, 0, -1);
	Vector3 e1 = (c - b).cross(-n); if (e1.length_squared() < 1e-6f) e1 = Vector3(1, 0, 0);
	Vector3 e2 = (d - c).cross(-n); if (e2.length_squared() < 1e-6f) e2 = Vector3(0, 0, 1);
	Vector3 e3 = (a - d).cross(-n); if (e3.length_squared() < 1e-6f) e3 = Vector3(-1, 0, 0);
	m.add_quad_facing(a0, a1, b1, b0, e0, edge);
	m.add_quad_facing(b0, b1, c1, c0, e1, edge);
	m.add_quad_facing(c0, c1, d1, d0, e2, edge);
	m.add_quad_facing(d0, d1, a1, a0, e3, edge);
}

inline void WlAddEar(MeshData &m, const Vector3 &base, const Vector3 &tip, float width, const Color &outer_col, const Color &inner_col)
{
	Vector3 dir = tip - base;
	float len = dir.length();
	if (len < 1e-5f) return;
	Vector3 mid = base + dir * 0.52f;
	Vector3 side = dir.cross(Vector3(0.0f, 0.0f, 1.0f));
	if (side.length_squared() < 1e-6f) side = Vector3(1.0f, 0.0f, 0.0f);
	side.normalize();
	Vector3 front = side.cross(dir).normalized();
	if (front.z < 0.0f) front = -front;

	Vector3 l = mid - side * (width * 0.5f);
	Vector3 r = mid + side * (width * 0.5f);
	m.add_tri_facing(base, l, tip, front, inner_col);
	m.add_tri_facing(base, tip, r, front, inner_col);
	m.add_tri_facing(base, tip, l, -front, outer_col);
	m.add_tri_facing(base, r, tip, -front, outer_col);
}

inline void WlAddEyes(MeshData &m, float x_off, float y, float z, float r, const Color &eye_col = Color(0.07f, 0.06f, 0.06f, 1.0f))
{
	for (float s : {-1.0f, 1.0f}) {
		WlAddEllipsoid(m, Vector3(s * x_off, y, z), r, r, r, 4, 6, eye_col, eye_col);
	}
}

// ----------------------------------------------------------------------------
// 15 richly sculpted species builders (body + animated aux part)
// ----------------------------------------------------------------------------

inline void BuildDeerMesh(MeshData &body, MeshData &head, bool is_stag)
{
	const float sc = is_stag ? 1.0f : 0.87f;
	const Color coat_top = is_stag ? WlSrgb(0.39f, 0.26f, 0.18f) : WlSrgb(0.48f, 0.34f, 0.24f);
	const Color coat_mid = is_stag ? WlSrgb(0.49f, 0.34f, 0.24f) : WlSrgb(0.57f, 0.42f, 0.31f);
	const Color belly    = WlSrgb(0.84f, 0.78f, 0.67f);
	const Color rump_w   = WlSrgb(0.95f, 0.93f, 0.88f);
	const Color dark_leg = is_stag ? WlSrgb(0.24f, 0.17f, 0.12f) : WlSrgb(0.32f, 0.23f, 0.17f);
	const Color hoof     = WlSrgb(0.11f, 0.09f, 0.08f);
	const Color snout_d  = WlSrgb(0.15f, 0.11f, 0.09f);
	const Color antler_c = WlSrgb(0.76f, 0.66f, 0.49f);
	const Color mane_dk  = WlSrgb(0.24f, 0.17f, 0.12f);

	const WlLoftRing rings[] = {
		{-0.088f * sc, 0.118f * sc, 0.018f * sc, 0.021f * sc, rump_w, rump_w, rump_w},
		{-0.064f * sc, 0.116f * sc, 0.032f * sc, 0.031f * sc, coat_top, coat_mid, belly},
		{-0.020f * sc, 0.114f * sc, 0.035f * sc, 0.034f * sc, coat_top, coat_mid, belly},
		{ 0.032f * sc, 0.118f * sc, 0.034f * sc, 0.035f * sc, coat_top, coat_mid, belly},
		{ 0.068f * sc, 0.124f * sc, 0.030f * sc, 0.033f * sc, WlShade(coat_top, 0.92f), coat_mid, belly},
		{ 0.086f * sc, 0.128f * sc, 0.020f * sc, 0.024f * sc, WlShade(coat_top, 0.90f), coat_mid, WlShade(belly, 0.95f)},
	};
	WlAddLoftedBodyFn(body, rings, 6, 8, true, true, [&](const Color &c, int ri, float, float, float y_mid) {
		if (ri == 0 && y_mid < 0.45f) return rump_w;
		if (y_mid > 0.78f && ri >= 1 && ri <= 4) return WlShade(coat_top, 0.84f);
		return c;
	});

	// Short pert tail with bright white underside
	WlAddTaperedTube(body, Vector3(0.0f, 0.124f * sc, -0.082f * sc), 0.012f * sc, 0.012f * sc,
		Vector3(0.0f, 0.145f * sc, -0.106f * sc), 0.008f * sc, 0.006f * sc, 6, coat_top, rump_w);

	// 4 slender articulated legs
	for (float s : {-1.0f, 1.0f}) {
		WlAddQuadLeg(body, s * 0.021f * sc, -0.056f * sc, 0.098f * sc, -0.064f * sc, 0.052f * sc, 0.012f * sc, 0.008f * sc, 0.007f * sc, coat_mid, dark_leg, hoof);
		WlAddQuadLeg(body, s * 0.020f * sc,  0.052f * sc, 0.102f * sc,  0.054f * sc, 0.052f * sc, 0.011f * sc, 0.0075f * sc, 0.0065f * sc, coat_mid, dark_leg, hoof);
	}

	// Head + neck pivoted at (0, 0, 0) (attached at shoulder pivot (0, 0.130*sc, 0.072*sc))
	WlAddTaperedTube(head, Vector3(0.0f, -0.006f * sc, -0.006f * sc), 0.020f * sc, 0.023f * sc,
		Vector3(0.0f, 0.052f * sc, 0.026f * sc), 0.014f * sc, 0.017f * sc, 8, coat_top, belly);
	// Cranium & muzzle
	WlAddEllipsoid(head, Vector3(0.0f, 0.056f * sc, 0.032f * sc), 0.016f * sc, 0.016f * sc, 0.022f * sc, 4, 8, coat_top, coat_mid);
	WlAddTaperedTube(head, Vector3(0.0f, 0.052f * sc, 0.038f * sc), 0.013f * sc, 0.013f * sc,
		Vector3(0.0f, 0.044f * sc, 0.074f * sc), 0.007f * sc, 0.007f * sc, 6, coat_mid, belly);
	WlAddEllipsoid(head, Vector3(0.0f, 0.043f * sc, 0.076f * sc), 0.007f * sc, 0.006f * sc, 0.005f * sc, 4, 6, snout_d, snout_d);
	WlAddEyes(head, 0.014f * sc, 0.058f * sc, 0.042f * sc, 0.0034f * sc);

	// Large alert cupped ears
	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(head, Vector3(s * 0.012f * sc, 0.066f * sc, 0.024f * sc),
			Vector3(s * 0.034f * sc, 0.094f * sc, 0.016f * sc), 0.015f * sc, coat_top, belly);
	}

	if (is_stag) {
		// Subtle shaggy dark chest/throat stag mane ridge
		WlAddTaperedTube(head, Vector3(0.0f, -0.008f, 0.010f), 0.015f, 0.016f,
			Vector3(0.0f, 0.026f, 0.032f), 0.010f, 0.012f, 6, mane_dk, WlShade(mane_dk, 0.78f));
		// Majestic branching weathered-bone antlers (slightly bolder so tines read cleanly at gameplay zoom!)
		for (float s : {-1.0f, 1.0f}) {
			Vector3 a0(s * 0.009f, 0.070f, 0.026f);
			Vector3 a1(s * 0.030f, 0.098f, 0.018f);
			Vector3 a2(s * 0.050f, 0.126f, 0.010f);
			Vector3 a3(s * 0.054f, 0.150f, 0.024f);
			WlAddTaperedTube(head, a0, 0.0052f, 0.0052f, a1, 0.0044f, 0.0044f, 5, antler_c, WlShade(antler_c, 0.80f));
			WlAddTaperedTube(head, a1, 0.0044f, 0.0044f, a2, 0.0034f, 0.0034f, 5, antler_c, WlShade(antler_c, 0.82f));
			WlAddTaperedTube(head, a2, 0.0034f, 0.0034f, a3, 0.0018f, 0.0018f, 5, WlShade(antler_c, 1.06f), antler_c);
			// Brow tine & royal tines
			WlAddTaperedTube(head, a1, 0.0032f, 0.0032f, a1 + Vector3(s * 0.007f, 0.019f, 0.023f), 0.0015f, 0.0015f, 5, antler_c, antler_c);
			WlAddTaperedTube(head, a2, 0.0030f, 0.0030f, a2 + Vector3(s * 0.009f, 0.025f, 0.002f), 0.0014f, 0.0014f, 5, antler_c, antler_c);
			WlAddTaperedTube(head, a2, 0.0028f, 0.0028f, a2 + Vector3(s * 0.016f, 0.014f, -0.018f), 0.0014f, 0.0014f, 5, antler_c, antler_c);
		}
	}
}

inline void BuildSheepMesh(MeshData &body, MeshData &head)
{
	const Color wool_top = WlSrgb(0.93f, 0.90f, 0.83f);
	const Color wool_mid = WlSrgb(0.84f, 0.80f, 0.72f);
	const Color wool_bot = WlSrgb(0.68f, 0.63f, 0.56f);
	const Color face_dk  = WlSrgb(0.15f, 0.14f, 0.15f);
	const Color face_md  = WlSrgb(0.24f, 0.22f, 0.21f);

	// Multi-lobe fluffy rounded wool coat!
	const WlLoftRing rings[] = {
		{-0.062f, 0.064f, 0.026f, 0.024f, wool_top, wool_mid, wool_bot},
		{-0.036f, 0.067f, 0.039f, 0.034f, wool_top, wool_mid, wool_bot},
		{ 0.000f, 0.068f, 0.042f, 0.036f, wool_top, wool_mid, wool_bot},
		{ 0.036f, 0.067f, 0.038f, 0.033f, wool_top, wool_mid, wool_bot},
		{ 0.058f, 0.065f, 0.026f, 0.024f, wool_top, wool_mid, wool_bot},
	};
	WlAddLoftedBody(body, rings, 5, 10, true, true, 0.105f);
	// Extra puffy cloud tufts along back, shoulders, and flanks so it unmistakably reads as curly wool!
	WlAddEllipsoid(body, Vector3(0.0f, 0.089f, -0.018f), 0.027f, 0.018f, 0.029f, 4, 8, wool_top, wool_mid);
	WlAddEllipsoid(body, Vector3(0.0f, 0.088f,  0.022f), 0.025f, 0.017f, 0.025f, 4, 8, wool_top, wool_mid);
	WlAddEllipsoid(body, Vector3(0.0f, 0.084f,  0.046f), 0.022f, 0.014f, 0.018f, 4, 6, wool_top, wool_mid);
	for (float s : {-1.0f, 1.0f}) {
		WlAddEllipsoid(body, Vector3(s * 0.029f, 0.070f, -0.022f), 0.019f, 0.021f, 0.024f, 4, 8, wool_top, wool_bot);
		WlAddEllipsoid(body, Vector3(s * 0.028f, 0.070f,  0.020f), 0.019f, 0.020f, 0.022f, 4, 8, wool_top, wool_bot);
	}
	// Little wool tail puff
	WlAddEllipsoid(body, Vector3(0.0f, 0.066f, -0.068f), 0.014f, 0.015f, 0.016f, 4, 6, wool_top, wool_bot);

	// 4 slender dark charcoal legs
	for (float s : {-1.0f, 1.0f}) {
		WlAddQuadLeg(body, s * 0.021f, -0.036f, 0.044f, -0.038f, 0.022f, 0.0085f, 0.007f, 0.0065f, face_md, face_dk, face_dk);
		WlAddQuadLeg(body, s * 0.021f,  0.034f, 0.044f,  0.036f, 0.022f, 0.0085f, 0.007f, 0.0065f, face_md, face_dk, face_dk);
	}

	// Head pivoted at neck base (0, 0.068, 0.055)
	WlAddTaperedTube(head, Vector3(0.0f, 0.0f, -0.006f), 0.017f, 0.017f,
		Vector3(0.0f, 0.014f, 0.018f), 0.014f, 0.015f, 8, wool_top, wool_bot);
	WlAddEllipsoid(head, Vector3(0.0f, 0.014f, 0.026f), 0.016f, 0.016f, 0.020f, 4, 8, face_md, face_dk);
	WlAddTaperedTube(head, Vector3(0.0f, 0.012f, 0.034f), 0.012f, 0.012f,
		Vector3(0.0f, 0.005f, 0.052f), 0.0085f, 0.0075f, 6, face_md, face_dk);
	// Woolly topknot cap
	WlAddEllipsoid(head, Vector3(0.0f, 0.027f, 0.020f), 0.015f, 0.009f, 0.014f, 4, 6, wool_top, wool_mid);
	// Droopy dark ears
	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(head, Vector3(s * 0.013f, 0.020f, 0.020f), Vector3(s * 0.030f, 0.012f, 0.014f), 0.011f, face_md, face_dk);
	}
	WlAddEyes(head, 0.013f, 0.017f, 0.032f, 0.0028f, Color(0.04f, 0.04f, 0.04f));
}

inline void BuildCowMesh(MeshData &body, MeshData &head)
{
	// Base warm-cream coat with crisp charcoal Holstein patches (instance tinting shifts cleanly into Jersey/Hereford!)
	const Color cow_w   = WlSrgb(0.92f, 0.90f, 0.85f);
	const Color cow_b   = WlSrgb(0.14f, 0.13f, 0.14f);
	const Color belly   = WlSrgb(0.80f, 0.75f, 0.69f);
	const Color muzzle  = WlSrgb(0.86f, 0.62f, 0.59f);
	const Color udder_c = WlSrgb(0.90f, 0.66f, 0.66f);
	const Color horn_c  = WlSrgb(0.80f, 0.72f, 0.56f);
	const Color hoof_c  = WlSrgb(0.14f, 0.12f, 0.11f);

	const WlLoftRing rings[] = {
		{-0.098f, 0.096f, 0.028f, 0.032f, cow_w, cow_w, belly},
		{-0.068f, 0.098f, 0.044f, 0.044f, cow_w, cow_w, belly},
		{-0.012f, 0.097f, 0.047f, 0.046f, cow_w, cow_w, belly},
		{ 0.046f, 0.100f, 0.045f, 0.046f, cow_w, cow_w, belly},
		{ 0.082f, 0.103f, 0.034f, 0.038f, cow_w, cow_w, belly},
	};
	WlAddLoftedBodyFn(body, rings, 5, 10, true, true, [&](const Color &c, int ri, float, float x_mid, float y_mid) {
		// Organic Holstein saddle & flank patches
		if (y_mid > -0.15f) {
			if ((ri == 0 && x_mid < 0.25f) || (ri == 1 && y_mid > 0.18f && x_mid < 0.45f) ||
			    (ri == 2 && x_mid > -0.15f && y_mid > -0.05f) || (ri == 3 && x_mid < -0.10f && y_mid > 0.10f)) {
				return cow_b;
			}
		}
		return c;
	});

	// Subtle pink udder + dangling tufted tail
	WlAddEllipsoid(body, Vector3(0.0f, 0.050f, -0.054f), 0.019f, 0.012f, 0.020f, 4, 6, udder_c, WlShade(udder_c, 0.88f));
	WlAddTaperedTube(body, Vector3(0.0f, 0.112f, -0.098f), 0.006f, 0.006f,
		Vector3(0.004f, 0.044f, -0.112f), 0.004f, 0.004f, 5, cow_w, cow_w);
	WlAddEllipsoid(body, Vector3(0.005f, 0.036f, -0.114f), 0.008f, 0.012f, 0.008f, 4, 6, cow_b, cow_b);

	// 4 sturdy legs with dappled ankles
	WlAddQuadLeg(body, -0.029f, -0.070f, 0.078f, -0.072f, 0.040f, 0.014f, 0.010f, 0.009f, cow_b, cow_w, hoof_c);
	WlAddQuadLeg(body,  0.029f, -0.070f, 0.078f, -0.072f, 0.040f, 0.014f, 0.010f, 0.009f, cow_w, cow_w, hoof_c);
	WlAddQuadLeg(body, -0.028f,  0.058f, 0.080f,  0.058f, 0.040f, 0.013f, 0.0095f, 0.0085f, cow_w, cow_b, hoof_c);
	WlAddQuadLeg(body,  0.028f,  0.058f, 0.080f,  0.058f, 0.040f, 0.013f, 0.0095f, 0.0085f, cow_b, cow_w, hoof_c);

	// Head + thick neck pivoted at (0, 0.104, 0.082)
	WlAddTaperedTube(head, Vector3(0.0f, -0.004f, -0.008f), 0.026f, 0.029f,
		Vector3(0.0f, 0.014f, 0.026f), 0.021f, 0.023f, 8, cow_b, belly);
	WlAddEllipsoid(head, Vector3(0.0f, 0.016f, 0.036f), 0.021f, 0.020f, 0.024f, 4, 8, cow_w, cow_b);
	// Broad pale pinkish-tan muzzle
	WlAddTaperedTube(head, Vector3(0.0f, 0.010f, 0.042f), 0.018f, 0.016f,
		Vector3(0.0f, 0.002f, 0.068f), 0.015f, 0.013f, 6, cow_w, muzzle);
	WlAddEllipsoid(head, Vector3(0.0f, 0.001f, 0.070f), 0.015f, 0.011f, 0.008f, 4, 6, muzzle, WlShade(muzzle, 0.85f));
	WlAddEyes(head, 0.018f, 0.020f, 0.042f, 0.0036f);

	// Side ears & short curved cream horns
	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(head, Vector3(s * 0.016f, 0.026f, 0.026f), Vector3(s * 0.042f, 0.022f, 0.020f), 0.015f, cow_b, muzzle);
		Vector3 h0(s * 0.013f, 0.032f, 0.028f);
		Vector3 h1(s * 0.026f, 0.044f, 0.030f);
		WlAddTaperedTube(head, h0, 0.0042f, 0.0042f, h1, 0.0018f, 0.0018f, 5, horn_c, WlShade(horn_c, 0.86f));
	}
}

inline void BuildRabbitMesh(MeshData &body, bool is_toyland)
{
	const Color fur_top  = is_toyland ? WlSrgb(0.96f, 0.93f, 0.93f) : WlSrgb(0.54f, 0.37f, 0.23f);
	const Color fur_mid  = is_toyland ? WlSrgb(0.92f, 0.88f, 0.89f) : WlSrgb(0.64f, 0.46f, 0.30f);
	const Color belly    = is_toyland ? WlSrgb(0.98f, 0.96f, 0.95f) : WlSrgb(0.86f, 0.81f, 0.72f);
	const Color ear_in   = is_toyland ? WlSrgb(0.96f, 0.48f, 0.62f) : WlSrgb(0.84f, 0.60f, 0.56f);
	const Color tail_w   = WlSrgb(0.96f, 0.96f, 0.94f);
	const Color nose_p   = WlSrgb(0.92f, 0.48f, 0.54f);
	const float sc = is_toyland ? 1.12f : 1.0f;

	// Plump crouched body
	WlAddEllipsoid(body, Vector3(0.0f, 0.031f * sc, -0.008f * sc), 0.024f * sc, 0.025f * sc, 0.036f * sc, 5, 8, fur_top, belly);
	// Tucked muscular haunches & hind feet
	for (float s : {-1.0f, 1.0f}) {
		WlAddEllipsoid(body, Vector3(s * 0.018f * sc, 0.024f * sc, -0.018f * sc), 0.013f * sc, 0.017f * sc, 0.020f * sc, 4, 6, fur_mid, belly);
		WlAddEllipsoid(body, Vector3(s * 0.016f * sc, 0.006f * sc, -0.004f * sc), 0.008f * sc, 0.006f * sc, 0.018f * sc, 4, 6, belly, WlShade(belly, 0.86f));
		// Tiny front paws
		WlAddTaperedTube(body, Vector3(s * 0.011f * sc, 0.022f * sc, 0.019f * sc), 0.0065f * sc, 0.0065f * sc,
			Vector3(s * 0.010f * sc, 0.003f * sc, 0.026f * sc), 0.0055f * sc, 0.005f * sc, 5, fur_mid, belly);
	}
	// Fluffy bright-white cottontail!
	WlAddEllipsoid(body, Vector3(0.0f, 0.026f * sc, -0.044f * sc), 0.013f * sc, 0.013f * sc, 0.013f * sc, 4, 6, tail_w, WlShade(tail_w, 0.90f));
	// Cute round head + twitchy pink nose + dark bright eyes
	WlAddEllipsoid(body, Vector3(0.0f, 0.052f * sc, 0.022f * sc), 0.019f * sc, 0.018f * sc, 0.021f * sc, 5, 8, fur_top, belly);
	WlAddEllipsoid(body, Vector3(0.0f, 0.048f * sc, 0.042f * sc), 0.0045f * sc, 0.0036f * sc, 0.0036f * sc, 4, 6, nose_p, nose_p);
	WlAddEyes(body, 0.014f * sc, 0.056f * sc, 0.032f * sc, 0.0035f * sc);
	// Long iconic upright ears!
	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(body, Vector3(s * 0.008f * sc, 0.066f * sc, 0.018f * sc),
			Vector3(s * 0.015f * sc, 0.106f * sc, 0.008f * sc), 0.012f * sc, fur_top, ear_in);
	}
}

inline void BuildMooseMesh(MeshData &body, MeshData &head)
{
	const Color coat_dk = WlSrgb(0.24f, 0.15f, 0.10f);
	const Color coat_md = WlSrgb(0.33f, 0.21f, 0.14f);
	const Color belly   = WlSrgb(0.25f, 0.17f, 0.12f);
	const Color leg_lt  = WlSrgb(0.55f, 0.46f, 0.36f);
	const Color hoof    = WlSrgb(0.10f, 0.08f, 0.07f);
	const Color antler  = WlSrgb(0.76f, 0.63f, 0.44f);

	// Towering sloped-shouldered hulking moose torso
	const WlLoftRing rings[] = {
		{-0.108f, 0.132f, 0.032f, 0.036f, coat_dk, coat_md, belly},
		{-0.068f, 0.140f, 0.044f, 0.044f, coat_dk, coat_md, belly},
		{-0.008f, 0.148f, 0.049f, 0.050f, coat_dk, coat_md, belly},
		{ 0.048f, 0.160f, 0.048f, 0.054f, WlShade(coat_dk, 0.88f), coat_md, belly}, // tall shoulder hump!
		{ 0.092f, 0.156f, 0.034f, 0.042f, coat_dk, coat_md, belly},
	};
	WlAddLoftedBody(body, rings, 5, 10, true, true);
	// Pronounced hump cap
	WlAddEllipsoid(body, Vector3(0.0f, 0.186f, 0.048f), 0.034f, 0.026f, 0.040f, 4, 8, WlShade(coat_dk, 0.84f), coat_md);
	// Stubby dark tail
	WlAddTaperedTube(body, Vector3(0.0f, 0.138f, -0.104f), 0.011f, 0.010f, Vector3(0.0f, 0.120f, -0.120f), 0.006f, 0.006f, 5, coat_dk, coat_dk);

	// Very long sturdy moose legs (dark thigh -> pale lower leg!)
	for (float s : {-1.0f, 1.0f}) {
		WlAddQuadLeg(body, s * 0.028f, -0.072f, 0.118f, -0.078f, 0.068f, 0.016f, 0.011f, 0.010f, coat_md, leg_lt, hoof);
		WlAddQuadLeg(body, s * 0.028f,  0.062f, 0.128f,  0.064f, 0.070f, 0.016f, 0.011f, 0.010f, coat_md, leg_lt, hoof);
	}

	// Head + bearded throat bell + broad palmate antlers pivoted at (0, 0.152, 0.095)
	WlAddTaperedTube(head, Vector3(0.0f, -0.004f, -0.008f), 0.029f, 0.033f,
		Vector3(0.0f, 0.028f, 0.036f), 0.022f, 0.024f, 8, coat_dk, belly);
	// Pendulous throat bell (dewlap)
	WlAddTaperedTube(head, Vector3(0.0f, 0.006f, 0.024f), 0.008f, 0.009f,
		Vector3(0.0f, -0.032f, 0.026f), 0.004f, 0.005f, 5, coat_dk, hoof);
	// Broad long overhanging muzzle
	WlAddEllipsoid(head, Vector3(0.0f, 0.030f, 0.044f), 0.020f, 0.020f, 0.026f, 4, 8, coat_dk, coat_md);
	WlAddTaperedTube(head, Vector3(0.0f, 0.026f, 0.052f), 0.018f, 0.018f,
		Vector3(0.0f, 0.010f, 0.098f), 0.015f, 0.015f, 6, coat_md, WlShade(coat_md, 0.85f));
	WlAddEllipsoid(head, Vector3(0.0f, 0.008f, 0.100f), 0.016f, 0.013f, 0.011f, 4, 6, coat_dk, hoof);
	WlAddEyes(head, 0.018f, 0.036f, 0.052f, 0.0035f, Color(0.05f, 0.04f, 0.04f));

	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(head, Vector3(s * 0.017f, 0.044f, 0.032f), Vector3(s * 0.040f, 0.068f, 0.024f), 0.016f, coat_dk, leg_lt);
		// Huge wide palmate antlers!
		Vector3 ped(s * 0.014f, 0.046f, 0.038f);
		Vector3 mid(s * 0.044f, 0.062f, 0.032f);
		WlAddTaperedTube(head, ped, 0.006f, 0.006f, mid, 0.0055f, 0.0055f, 6, antler, WlShade(antler, 0.86f));
		// Broad palmate paddle plate
		WlAddThinPlate(head,
			mid + Vector3(0.0f, -0.006f, 0.020f),
			mid + Vector3(s * 0.048f, 0.034f, 0.026f),
			mid + Vector3(s * 0.056f, 0.044f, -0.028f),
			mid + Vector3(s * 0.002f, 0.002f, -0.020f),
			Vector3(-s * 0.3f, 1.0f, 0.0f), 0.0045f, antler, WlShade(antler, 0.86f));
		// Signature palmate tines fanning along the outer rim
		for (int ti = 0; ti < 4; ti++) {
			float f = static_cast<float>(ti) / 3.0f;
			Vector3 tb = mid + Vector3(s * (0.044f + 0.008f * f), 0.032f + 0.008f * f, 0.022f - 0.044f * f);
			Vector3 tt = tb + Vector3(s * 0.020f, 0.022f, 0.012f - 0.024f * f);
			WlAddTaperedTube(head, tb, 0.0038f, 0.0038f, tt, 0.0014f, 0.0014f, 5, WlShade(antler, 1.05f), antler);
		}
	}
}

inline void BuildArcticFoxMesh(MeshData &body)
{
	// Warm pearly-cream top + silver-slate flank shadow so foxes read crisply against Arctic winter snow!
	const Color fur_top = WlSrgb(0.90f, 0.87f, 0.80f);
	const Color fur_mid = WlSrgb(0.72f, 0.74f, 0.79f);
	const Color fur_bot = WlSrgb(0.54f, 0.58f, 0.66f);
	const Color tip_dk  = WlSrgb(0.18f, 0.20f, 0.26f);
	const Color paw_dk  = WlSrgb(0.32f, 0.35f, 0.42f);

	const WlLoftRing rings[] = {
		{-0.056f, 0.052f, 0.016f, 0.016f, fur_top, fur_mid, fur_bot},
		{-0.028f, 0.052f, 0.023f, 0.022f, fur_top, fur_mid, fur_bot},
		{ 0.014f, 0.053f, 0.023f, 0.022f, fur_top, fur_mid, fur_bot},
		{ 0.044f, 0.055f, 0.020f, 0.020f, fur_top, fur_mid, fur_bot},
	};
	WlAddLoftedBody(body, rings, 4, 8, true, true);
	// Sleek forward head + pointed muzzle
	WlAddEllipsoid(body, Vector3(0.0f, 0.068f, 0.052f), 0.018f, 0.016f, 0.020f, 4, 8, fur_top, fur_mid);
	WlAddTaperedTube(body, Vector3(0.0f, 0.065f, 0.060f), 0.011f, 0.011f,
		Vector3(0.0f, 0.060f, 0.086f), 0.0045f, 0.0045f, 6, fur_top, fur_mid);
	WlAddEllipsoid(body, Vector3(0.0f, 0.060f, 0.087f), 0.0045f, 0.004f, 0.004f, 4, 6, tip_dk, tip_dk);
	WlAddEyes(body, 0.011f, 0.072f, 0.062f, 0.0028f, Color(0.08f, 0.08f, 0.10f));
	// Perky dark-backed ears
	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(body, Vector3(s * 0.010f, 0.078f, 0.046f), Vector3(s * 0.020f, 0.098f, 0.046f), 0.011f, tip_dk, fur_mid);
	}
	// Big signature fluffy bushy tail!
	WlAddTaperedTube(body, Vector3(0.0f, 0.052f, -0.052f), 0.014f, 0.013f,
		Vector3(0.0f, 0.058f, -0.092f), 0.021f, 0.019f, 8, fur_top, fur_bot);
	WlAddTaperedTube(body, Vector3(0.0f, 0.058f, -0.090f), 0.020f, 0.018f,
		Vector3(0.0f, 0.050f, -0.122f), 0.007f, 0.007f, 8, fur_mid, tip_dk);
	// 4 nimble legs with slate paw tips
	for (float s : {-1.0f, 1.0f}) {
		WlAddQuadLeg(body, s * 0.014f, -0.036f, 0.040f, -0.040f, 0.018f, 0.0085f, 0.0065f, 0.0065f, fur_mid, fur_bot, paw_dk);
		WlAddQuadLeg(body, s * 0.014f,  0.030f, 0.041f,  0.032f, 0.018f, 0.008f, 0.006f, 0.006f, fur_mid, fur_bot, paw_dk);
	}
}

inline void BuildCamelMesh(MeshData &body, MeshData &head)
{
	// Rich warm cinnamon-ochre dromedary coat so caravans stand out cleanly against golden desert dunes!
	const Color sand_top = WlSrgb(0.60f, 0.38f, 0.18f);
	const Color sand_mid = WlSrgb(0.69f, 0.47f, 0.25f);
	const Color sand_bot = WlSrgb(0.50f, 0.33f, 0.18f);
	const Color hump_top = WlSrgb(0.42f, 0.25f, 0.12f);
	const Color hoof_dk  = WlSrgb(0.18f, 0.13f, 0.10f);

	const WlLoftRing rings[] = {
		{-0.094f, 0.130f, 0.026f, 0.030f, sand_top, sand_mid, sand_bot},
		{-0.056f, 0.136f, 0.040f, 0.041f, sand_top, sand_mid, sand_bot},
		{ 0.000f, 0.138f, 0.043f, 0.045f, hump_top, sand_mid, sand_bot},
		{ 0.052f, 0.139f, 0.039f, 0.044f, sand_top, sand_mid, sand_bot},
		{ 0.088f, 0.136f, 0.027f, 0.032f, sand_top, sand_mid, sand_bot},
	};
	WlAddLoftedBody(body, rings, 5, 10, true, true);
	// Prominent iconic dromedary hump with dark shaggy wool crest!
	WlAddEllipsoid(body, Vector3(0.0f, 0.180f, -0.004f), 0.031f, 0.038f, 0.042f, 5, 10, hump_top, sand_top);
	WlAddEllipsoid(body, Vector3(0.0f, 0.214f, -0.006f), 0.021f, 0.011f, 0.028f, 4, 8, WlShade(hump_top, 0.78f), hump_top);
	// Tufted tail
	WlAddTaperedTube(body, Vector3(0.0f, 0.136f, -0.092f), 0.006f, 0.006f,
		Vector3(0.0f, 0.072f, -0.106f), 0.004f, 0.004f, 5, sand_mid, sand_bot);
	WlAddEllipsoid(body, Vector3(0.0f, 0.064f, -0.108f), 0.008f, 0.011f, 0.008f, 4, 6, hoof_dk, hoof_dk);

	// Tall padded desert legs with subtle darker lower legs
	for (float s : {-1.0f, 1.0f}) {
		WlAddQuadLeg(body, s * 0.026f, -0.064f, 0.114f, -0.068f, 0.056f, 0.013f, 0.009f, 0.010f, sand_mid, WlShade(sand_bot, 0.76f), hoof_dk);
		WlAddQuadLeg(body, s * 0.025f,  0.054f, 0.118f,  0.056f, 0.056f, 0.013f, 0.009f, 0.010f, sand_mid, WlShade(sand_bot, 0.76f), hoof_dk);
	}

	// Long graceful S-curved neck, subtle throat mane & noble head pivoted at (0, 0.140, 0.092)
	WlAddTaperedTube(head, Vector3(0.0f, -0.010f, -0.008f), 0.022f, 0.025f,
		Vector3(0.0f, -0.008f, 0.036f), 0.017f, 0.020f, 8, sand_top, sand_bot);
	WlAddTaperedTube(head, Vector3(0.0f, -0.018f, 0.014f), 0.009f, 0.010f,
		Vector3(0.0f, 0.022f, 0.044f), 0.007f, 0.008f, 5, hump_top, WlShade(hump_top, 0.75f));
	WlAddTaperedTube(head, Vector3(0.0f, -0.008f, 0.032f), 0.017f, 0.019f,
		Vector3(0.0f, 0.062f, 0.056f), 0.014f, 0.016f, 8, sand_top, sand_mid);
	WlAddEllipsoid(head, Vector3(0.0f, 0.066f, 0.062f), 0.015f, 0.015f, 0.022f, 4, 8, sand_top, sand_mid);
	WlAddTaperedTube(head, Vector3(0.0f, 0.062f, 0.068f), 0.012f, 0.013f,
		Vector3(0.0f, 0.052f, 0.104f), 0.009f, 0.009f, 6, sand_mid, sand_bot);
	WlAddEllipsoid(head, Vector3(0.0f, 0.051f, 0.106f), 0.009f, 0.007f, 0.007f, 4, 6, hoof_dk, hoof_dk);
	WlAddEyes(head, 0.013f, 0.068f, 0.070f, 0.0030f, Color(0.08f, 0.06f, 0.05f));
	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(head, Vector3(s * 0.011f, 0.076f, 0.054f), Vector3(s * 0.022f, 0.088f, 0.048f), 0.010f, hump_top, sand_mid);
	}
}

inline void BuildGazelleMesh(MeshData &body, MeshData &head)
{
	const Color gold_top = WlSrgb(0.66f, 0.42f, 0.18f);
	const Color gold_mid = WlSrgb(0.76f, 0.52f, 0.25f);
	const Color stripe_d = WlSrgb(0.16f, 0.10f, 0.06f);
	const Color white_b  = WlSrgb(0.95f, 0.92f, 0.86f);
	const Color horn_d   = WlSrgb(0.13f, 0.11f, 0.10f);

	const WlLoftRing rings[] = {
		{-0.072f, 0.098f, 0.016f, 0.018f, gold_top, white_b, white_b},
		{-0.042f, 0.098f, 0.025f, 0.025f, gold_top, gold_mid, white_b},
		{ 0.006f, 0.098f, 0.026f, 0.026f, gold_top, gold_mid, white_b},
		{ 0.046f, 0.102f, 0.024f, 0.027f, gold_top, gold_mid, white_b},
		{ 0.068f, 0.106f, 0.017f, 0.020f, gold_top, gold_mid, white_b},
	};
	WlAddLoftedBodyFn(body, rings, 5, 8, true, true, [&](const Color &c, int ri, float, float, float y_mid) {
		// Signature crisp gazelle dark lateral flank stripe separating gold coat from white belly!
		if (ri >= 1 && ri <= 3 && y_mid > -0.26f && y_mid < 0.06f) return stripe_d;
		if (ri == 0 && y_mid < 0.5f) return white_b;
		return c;
	});
	// Dark twitching tail against white rump
	WlAddTaperedTube(body, Vector3(0.0f, 0.102f, -0.070f), 0.006f, 0.006f, Vector3(0.0f, 0.078f, -0.088f), 0.003f, 0.003f, 5, stripe_d, stripe_d);

	// Ultra-slender springy legs
	for (float s : {-1.0f, 1.0f}) {
		WlAddQuadLeg(body, s * 0.015f, -0.048f, 0.086f, -0.056f, 0.046f, 0.009f, 0.006f, 0.0055f, gold_mid, gold_mid, horn_d);
		WlAddQuadLeg(body, s * 0.014f,  0.042f, 0.088f,  0.044f, 0.046f, 0.0085f, 0.0058f, 0.0055f, gold_mid, gold_mid, horn_d);
	}

	// Graceful neck + swept-back ringed dark horns pivoted at (0, 0.105, 0.062)
	WlAddTaperedTube(head, Vector3(0.0f, -0.006f, -0.004f), 0.016f, 0.018f,
		Vector3(0.0f, 0.046f, 0.022f), 0.011f, 0.013f, 8, gold_top, white_b);
	WlAddEllipsoid(head, Vector3(0.0f, 0.050f, 0.028f), 0.013f, 0.013f, 0.018f, 4, 8, gold_top, white_b);
	WlAddTaperedTube(head, Vector3(0.0f, 0.046f, 0.034f), 0.010f, 0.010f,
		Vector3(0.0f, 0.038f, 0.064f), 0.006f, 0.006f, 6, gold_mid, white_b);
	WlAddEllipsoid(head, Vector3(0.0f, 0.037f, 0.066f), 0.0055f, 0.0045f, 0.0045f, 4, 6, horn_d, horn_d);
	WlAddEyes(head, 0.011f, 0.052f, 0.036f, 0.0028f, horn_d);

	for (float s : {-1.0f, 1.0f}) {
		WlAddEar(head, Vector3(s * 0.010f, 0.058f, 0.020f), Vector3(s * 0.028f, 0.078f, 0.012f), 0.011f, gold_top, white_b);
		// Swept-back graceful lyre horns
		Vector3 h0(s * 0.006f, 0.060f, 0.024f);
		Vector3 h1(s * 0.014f, 0.088f, 0.004f);
		Vector3 h2(s * 0.018f, 0.112f, -0.010f);
		WlAddTaperedTube(head, h0, 0.0036f, 0.0036f, h1, 0.0026f, 0.0026f, 5, horn_d, horn_d);
		WlAddTaperedTube(head, h1, 0.0026f, 0.0026f, h2, 0.0012f, 0.0012f, 5, horn_d, WlShade(horn_d, 1.25f));
	}
}

inline void BuildSwanMesh(MeshData &body)
{
	const Color white_hi = WlSrgb(0.96f, 0.96f, 0.93f);
	const Color white_lo = WlSrgb(0.70f, 0.74f, 0.79f);
	const Color bill_org = WlSrgb(0.96f, 0.44f, 0.06f);
	const Color knob_dk  = WlSrgb(0.11f, 0.11f, 0.12f);

	// Graceful floating hull at waterline y=0
	const WlLoftRing rings[] = {
		{-0.062f, 0.024f, 0.008f, 0.012f, white_hi, white_hi, white_lo},
		{-0.036f, 0.014f, 0.027f, 0.020f, white_hi, white_hi, white_lo},
		{ 0.004f, 0.012f, 0.031f, 0.022f, white_hi, white_hi, white_lo},
		{ 0.042f, 0.016f, 0.022f, 0.020f, white_hi, white_hi, white_lo},
		{ 0.056f, 0.022f, 0.012f, 0.014f, white_hi, white_hi, white_lo},
	};
	WlAddLoftedBody(body, rings, 5, 10, true, true);
	// Arched layered ruffled wing shells lifted slightly for an iconic regal mute-swan profile
	for (float s : {-1.0f, 1.0f}) {
		WlAddEllipsoid(body, Vector3(s * 0.021f, 0.032f, -0.010f), 0.013f, 0.020f, 0.040f, 4, 8, white_hi, white_lo);
	}
	// Iconic graceful S-curved swan neck!
	WlAddTaperedTube(body, Vector3(0.0f, 0.020f, 0.044f), 0.012f, 0.013f, Vector3(0.0f, 0.048f, 0.038f), 0.009f, 0.009f, 7, white_hi, white_lo);
	WlAddTaperedTube(body, Vector3(0.0f, 0.046f, 0.038f), 0.009f, 0.009f, Vector3(0.0f, 0.072f, 0.050f), 0.008f, 0.008f, 7, white_hi, white_lo);
	// Head, dark knob & bright orange bill
	WlAddEllipsoid(body, Vector3(0.0f, 0.074f, 0.055f), 0.010f, 0.009f, 0.013f, 4, 8, white_hi, white_lo);
	WlAddEllipsoid(body, Vector3(0.0f, 0.075f, 0.066f), 0.0045f, 0.004f, 0.0045f, 4, 6, knob_dk, knob_dk);
	WlAddTaperedTube(body, Vector3(0.0f, 0.071f, 0.065f), 0.0055f, 0.0042f, Vector3(0.0f, 0.065f, 0.084f), 0.0032f, 0.0022f, 6, bill_org, WlShade(bill_org, 0.85f));
	WlAddEyes(body, 0.007f, 0.076f, 0.059f, 0.0020f, knob_dk);
}

inline void BuildDuckMesh(MeshData &body)
{
	const Color back_br  = WlSrgb(0.42f, 0.31f, 0.22f);
	const Color wing_gr  = WlSrgb(0.58f, 0.54f, 0.49f);
	const Color breast_c = WlSrgb(0.44f, 0.20f, 0.11f);
	const Color head_em  = WlSrgb(0.06f, 0.38f, 0.20f);
	const Color collar_w = WlSrgb(0.95f, 0.94f, 0.90f);
	const Color bill_org = WlSrgb(0.95f, 0.64f, 0.08f);
	const Color spec_bl  = WlSrgb(0.12f, 0.32f, 0.72f);

	const WlLoftRing rings[] = {
		{-0.036f, 0.018f, 0.008f, 0.008f, back_br, wing_gr, wing_gr},
		{-0.018f, 0.012f, 0.022f, 0.016f, back_br, wing_gr, wing_gr},
		{ 0.008f, 0.011f, 0.023f, 0.017f, back_br, wing_gr, breast_c},
		{ 0.028f, 0.014f, 0.017f, 0.016f, breast_c, breast_c, breast_c},
	};
	WlAddLoftedBodyFn(body, rings, 4, 8, true, true, [&](const Color &c, int ri, float, float x_mid, float y_mid) {
		if (ri == 1 && std::abs(x_mid) > 0.78f && y_mid > -0.1f && y_mid < 0.35f) return spec_bl; // mallard blue wing patch!
		return c;
	});
	// Crisp white neck ring + glossy emerald head + flat orange bill
	WlAddTaperedTube(body, Vector3(0.0f, 0.022f, 0.022f), 0.012f, 0.012f, Vector3(0.0f, 0.029f, 0.024f), 0.0115f, 0.0115f, 8, collar_w, collar_w);
	WlAddEllipsoid(body, Vector3(0.0f, 0.041f, 0.027f), 0.0125f, 0.0115f, 0.0145f, 4, 8, head_em, WlShade(head_em, 0.80f));
	WlAddTaperedTube(body, Vector3(0.0f, 0.037f, 0.038f), 0.0068f, 0.0036f, Vector3(0.0f, 0.035f, 0.056f), 0.0052f, 0.0024f, 6, bill_org, WlShade(bill_org, 0.86f));
	WlAddEyes(body, 0.009f, 0.044f, 0.032f, 0.0022f, Color(0.05f, 0.05f, 0.05f));
}

inline void BuildDolphinMesh(MeshData &body)
{
	const Color top_col = WlSrgb(0.18f, 0.32f, 0.46f);
	const Color mid_col = WlSrgb(0.36f, 0.50f, 0.64f);
	const Color bel_col = WlSrgb(0.88f, 0.91f, 0.94f);

	// Sleek hydro-streamlined body facing +Z (centered vertically around y=0 waterline)
	const WlLoftRing rings[] = {
		{-0.106f, 0.002f, 0.007f, 0.008f, top_col, mid_col, bel_col},
		{-0.068f, 0.004f, 0.016f, 0.019f, top_col, mid_col, bel_col},
		{-0.020f, 0.005f, 0.026f, 0.028f, top_col, mid_col, bel_col},
		{ 0.028f, 0.006f, 0.030f, 0.031f, top_col, mid_col, bel_col},
		{ 0.066f, 0.005f, 0.024f, 0.025f, top_col, mid_col, bel_col},
		{ 0.088f, 0.000f, 0.014f, 0.013f, top_col, mid_col, bel_col},
	};
	WlAddLoftedBody(body, rings, 6, 10, true, true);
	// Tapered signature dolphin rostrum (beak)
	WlAddTaperedTube(body, Vector3(0.0f, -0.002f, 0.086f), 0.010f, 0.008f,
		Vector3(0.0f, -0.004f, 0.120f), 0.004f, 0.0035f, 6, mid_col, bel_col);
	// Curved falcate dorsal fin
	WlAddThinPlate(body,
		Vector3(0.0f, 0.028f, 0.022f),
		Vector3(0.0f, 0.062f, -0.012f),
		Vector3(0.0f, 0.056f, -0.026f),
		Vector3(0.0f, 0.024f, -0.018f),
		Vector3(1.0f, 0.0f, 0.0f), 0.0042f, top_col, WlShade(top_col, 0.90f));
	// Swept pectoral flippers & wide horizontal tail flukes
	for (float s : {-1.0f, 1.0f}) {
		WlAddThinPlate(body,
			Vector3(s * 0.024f, -0.008f, 0.046f),
			Vector3(s * 0.056f, -0.020f, 0.016f),
			Vector3(s * 0.046f, -0.020f, 0.002f),
			Vector3(s * 0.020f, -0.010f, 0.018f),
			Vector3(0.0f, 1.0f, 0.0f), 0.0035f, top_col, bel_col);
		WlAddThinPlate(body,
			Vector3(0.0f, 0.002f, -0.096f),
			Vector3(s * 0.048f, 0.002f, -0.124f),
			Vector3(s * 0.042f, 0.002f, -0.136f),
			Vector3(0.0f, 0.002f, -0.112f),
			Vector3(0.0f, 1.0f, 0.0f), 0.0032f, top_col, bel_col);
	}
	WlAddEyes(body, 0.016f, 0.008f, 0.080f, 0.0025f, Color(0.06f, 0.08f, 0.12f));
}

inline void BuildHawkMesh(MeshData &body, MeshData &wing)
{
	const Color umber_dk = WlSrgb(0.20f, 0.13f, 0.08f);
	const Color umber_md = WlSrgb(0.34f, 0.21f, 0.12f);
	const Color chest_bf = WlSrgb(0.68f, 0.53f, 0.34f);
	const Color tail_rf  = WlSrgb(0.56f, 0.22f, 0.10f);
	const Color beak_gl  = WlSrgb(0.94f, 0.68f, 0.12f);
	const Color tip_blk  = WlSrgb(0.10f, 0.08f, 0.07f);

	// Compact streamlined soaring raptor torso facing +Z
	const WlLoftRing rings[] = {
		{-0.072f, 0.000f, 0.013f, 0.011f, umber_dk, umber_md, chest_bf},
		{-0.032f, 0.000f, 0.025f, 0.022f, umber_dk, umber_md, chest_bf},
		{ 0.022f, 0.004f, 0.029f, 0.024f, umber_dk, umber_md, chest_bf},
		{ 0.062f, 0.008f, 0.020f, 0.018f, umber_dk, umber_md, chest_bf},
	};
	WlAddLoftedBody(body, rings, 4, 8, true, true);
	// Head & sharp golden hooked beak
	WlAddEllipsoid(body, Vector3(0.0f, 0.014f, 0.074f), 0.016f, 0.014f, 0.019f, 4, 8, umber_dk, umber_md);
	WlAddTaperedTube(body, Vector3(0.0f, 0.013f, 0.088f), 0.0065f, 0.0065f,
		Vector3(0.0f, 0.007f, 0.108f), 0.0020f, 0.0020f, 5, beak_gl, WlShade(beak_gl, 0.85f));
	// Broad fanned rufous red-tailed-hawk tail!
	WlAddThinPlate(body,
		Vector3(-0.018f, 0.002f, -0.064f),
		Vector3( 0.018f, 0.002f, -0.064f),
		Vector3( 0.052f, 0.000f, -0.146f),
		Vector3(-0.052f, 0.000f, -0.146f),
		Vector3(0.0f, 1.0f, 0.0f), 0.0032f, tail_rf, WlShade(tail_rf, 0.85f));

	// Wing half extending +X from root (0, 0, 0): matched top/bottom color so kPi-flap symmetry stays clean!
	WlAddThinPlate(wing,
		Vector3(0.000f, 0.000f,  0.038f),
		Vector3(0.095f, 0.010f,  0.032f),
		Vector3(0.095f, 0.008f, -0.034f),
		Vector3(0.000f, 0.000f, -0.042f),
		Vector3(0.0f, 1.0f, 0.0f), 0.0038f, umber_md, umber_md);
	WlAddThinPlate(wing,
		Vector3(0.095f, 0.010f,  0.032f),
		Vector3(0.175f, 0.004f,  0.018f),
		Vector3(0.168f, 0.002f, -0.032f),
		Vector3(0.095f, 0.008f, -0.034f),
		Vector3(0.0f, 1.0f, 0.0f), 0.0028f, umber_dk, umber_dk);
	// Slotted dark soaring wingtip feathers ("fingers")
	for (int f = 0; f < 3; f++) {
		float z0 = 0.014f - static_cast<float>(f) * 0.016f;
		float len = 0.026f + (f == 1 ? 0.008f : 0.0f);
		WlAddThinPlate(wing,
			Vector3(0.166f, 0.003f, z0 + 0.004f),
			Vector3(0.166f + len, 0.008f, z0 + 0.002f - f * 0.006f),
			Vector3(0.166f + len * 0.94f, 0.007f, z0 - 0.007f - f * 0.006f),
			Vector3(0.166f, 0.003f, z0 - 0.007f),
			Vector3(0.0f, 1.0f, 0.0f), 0.0018f, tip_blk, tip_blk);
	}
}

inline void BuildButterflyMesh(MeshData &body, MeshData &wing)
{
	const Color thorax_d = WlSrgb(0.12f, 0.10f, 0.12f);
	// Tiny slender body facing +Z
	WlAddTaperedTube(body, Vector3(0.0f, 0.0f, -0.018f), 0.0025f, 0.0025f, Vector3(0.0f, 0.0f, 0.014f), 0.0035f, 0.0035f, 6, thorax_d, thorax_d);
	WlAddEllipsoid(body, Vector3(0.0f, 0.001f, 0.017f), 0.0038f, 0.0038f, 0.0038f, 4, 6, thorax_d, thorax_d);
	for (float s : {-1.0f, 1.0f}) {
		WlAddTaperedTube(body, Vector3(s * 0.002f, 0.003f, 0.018f), 0.0008f, 0.0008f,
			Vector3(s * 0.008f, 0.010f, 0.028f), 0.0006f, 0.0006f, 5, thorax_d, thorax_d);
	}

	// White-based delicate forewing + scalloped hindwing extending +X (instance color tints Monarch orange, sky blue, lemon yellow!)
	const Color w_in  = WlSrgb(0.98f, 0.98f, 0.98f);
	const Color w_out = WlSrgb(0.90f, 0.90f, 0.90f);
	const Color w_rim = WlSrgb(0.24f, 0.20f, 0.20f); // dark border blends gracefully with any tint!
	// Forewing
	wing.add_quad_facing(Vector3(0.002f, 0.0f, 0.010f), Vector3(0.029f, 0.0f, 0.020f),
		Vector3(0.032f, 0.0f, -0.002f), Vector3(0.002f, 0.0f, -0.004f), Vector3(0, 1, 0), w_in);
	wing.add_quad_facing(Vector3(0.029f, 0.0f, 0.020f), Vector3(0.035f, 0.0f, 0.022f),
		Vector3(0.036f, 0.0f, -0.004f), Vector3(0.032f, 0.0f, -0.002f), Vector3(0, 1, 0), w_rim);
	// Hindwing
	wing.add_quad_facing(Vector3(0.002f, 0.0f, -0.003f), Vector3(0.023f, 0.0f, -0.002f),
		Vector3(0.020f, 0.0f, -0.021f), Vector3(0.002f, 0.0f, -0.015f), Vector3(0, 1, 0), w_out);
	wing.add_tri_facing(Vector3(0.023f, 0.0f, -0.002f), Vector3(0.026f, 0.0f, -0.016f),
		Vector3(0.020f, 0.0f, -0.021f), Vector3(0, 1, 0), w_rim);
}

inline Ref<ArrayMesh> BuildSplashRingMesh()
{
	// Smooth 36-segment circular ripple with true per-vertex radial alpha fade (0 -> crest -> 0, zero hard steps!)
	MeshData m;
	constexpr int kSegs = 36;
	const Vector3 up(0.0f, 1.0f, 0.0f);
	const Vector2 uv0(0.0f, 0.0f);
	auto push_tri_vc = [&](const Vector3 &a, const Vector3 &b, const Vector3 &c,
		const Color &ca, const Color &cb, const Color &cc) {
		Vector3 n = (c - a).cross(b - a);
		if (n.y >= 0.0f) {
			m.verts.push_back(a); m.verts.push_back(b); m.verts.push_back(c);
			m.colors.push_back(ca); m.colors.push_back(cb); m.colors.push_back(cc);
		} else {
			m.verts.push_back(a); m.verts.push_back(c); m.verts.push_back(b);
			m.colors.push_back(ca); m.colors.push_back(cc); m.colors.push_back(cb);
		}
		m.norms.push_back(up); m.norms.push_back(up); m.norms.push_back(up);
		m.uvs.push_back(uv0); m.uvs.push_back(uv0); m.uvs.push_back(uv0);
		m.uv2s.push_back(uv0); m.uv2s.push_back(uv0); m.uv2s.push_back(uv0);
	};
	auto push_band = [&](const Vector3 &c0, const Vector3 &c1, float r0, float r1, const Color &col0, const Color &col1) {
		Vector3 a = c0 * r0, b = c0 * r1, c = c1 * r1, d = c1 * r0;
		push_tri_vc(a, b, c, col0, col1, col1);
		push_tri_vc(a, c, d, col0, col1, col0);
	};
	const Color fade_in(0.72f, 0.88f, 1.00f, 0.00f);
	const Color crest_hi(0.96f, 0.99f, 1.00f, 0.78f);
	const Color crest_lo(0.90f, 0.96f, 1.00f, 0.44f);
	const Color fade_out(0.68f, 0.86f, 1.00f, 0.00f);
	for (int i = 0; i < kSegs; i++) {
		float a0 = kWlTwoPi * static_cast<float>(i) / static_cast<float>(kSegs);
		float a1 = kWlTwoPi * static_cast<float>(i + 1) / static_cast<float>(kSegs);
		Vector3 c0(std::cos(a0), 0.0f, std::sin(a0));
		Vector3 c1(std::cos(a1), 0.0f, std::sin(a1));
		push_band(c0, c1, 0.54f, 0.70f, fade_in, crest_hi);
		push_band(c0, c1, 0.70f, 0.79f, crest_hi, crest_lo);
		push_band(c0, c1, 0.79f, 1.02f, crest_lo, fade_out);
	}
	return m.build_mesh();
}

inline WildlifeSpeciesMeshes BuildWildlifeSpeciesMeshes()
{
	WildlifeSpeciesMeshes out;
	for (int i = 0; i < WILDLIFE_SPECIES_COUNT; i++) {
		out.aux_mode[i] = WILDLIFE_AUX_NONE;
		out.cast_shadows[i] = true;
		out.recommended_cap[i] = 32;
	}

	auto make_pair = [&](WildlifeSpecies sp, uint8_t mode, int32_t cap, bool shadows, auto &&fn) {
		MeshData bm, am;
		fn(bm, am);
		out.body[sp] = bm.build_mesh();
		out.aux_mode[sp] = mode;
		out.recommended_cap[sp] = cap;
		out.cast_shadows[sp] = shadows;
		if (mode != WILDLIFE_AUX_NONE && !am.empty()) {
			out.aux[sp] = am.build_mesh();
		}
	};

	make_pair(WILDLIFE_DEER_STAG,     WILDLIFE_AUX_HEAD,      24, true,  [](MeshData &b, MeshData &a) { BuildDeerMesh(b, a, true); });
	make_pair(WILDLIFE_DEER_DOE,      WILDLIFE_AUX_HEAD,      48, true,  [](MeshData &b, MeshData &a) { BuildDeerMesh(b, a, false); });
	make_pair(WILDLIFE_SHEEP,         WILDLIFE_AUX_HEAD,      64, true,  [](MeshData &b, MeshData &a) { BuildSheepMesh(b, a); });
	make_pair(WILDLIFE_COW,           WILDLIFE_AUX_HEAD,      48, true,  [](MeshData &b, MeshData &a) { BuildCowMesh(b, a); });
	make_pair(WILDLIFE_RABBIT,        WILDLIFE_AUX_NONE,      48, true,  [](MeshData &b, MeshData &)  { BuildRabbitMesh(b, false); });
	make_pair(WILDLIFE_MOOSE,         WILDLIFE_AUX_HEAD,      24, true,  [](MeshData &b, MeshData &a) { BuildMooseMesh(b, a); });
	make_pair(WILDLIFE_ARCTIC_FOX,    WILDLIFE_AUX_NONE,      24, true,  [](MeshData &b, MeshData &)  { BuildArcticFoxMesh(b); });
	make_pair(WILDLIFE_CAMEL,         WILDLIFE_AUX_HEAD,      32, true,  [](MeshData &b, MeshData &a) { BuildCamelMesh(b, a); });
	make_pair(WILDLIFE_GAZELLE,       WILDLIFE_AUX_HEAD,      48, true,  [](MeshData &b, MeshData &a) { BuildGazelleMesh(b, a); });
	make_pair(WILDLIFE_SWAN,          WILDLIFE_AUX_NONE,      32, true,  [](MeshData &b, MeshData &)  { BuildSwanMesh(b); });
	make_pair(WILDLIFE_DUCK,          WILDLIFE_AUX_NONE,      48, true,  [](MeshData &b, MeshData &)  { BuildDuckMesh(b); });
	make_pair(WILDLIFE_DOLPHIN,       WILDLIFE_AUX_NONE,      32, true,  [](MeshData &b, MeshData &)  { BuildDolphinMesh(b); });
	make_pair(WILDLIFE_HAWK,          WILDLIFE_AUX_WING_PAIR, 24, true,  [](MeshData &b, MeshData &a) { BuildHawkMesh(b, a); });
	make_pair(WILDLIFE_BUTTERFLY,     WILDLIFE_AUX_WING_PAIR, 64, false, [](MeshData &b, MeshData &a) { BuildButterflyMesh(b, a); });
	make_pair(WILDLIFE_TOYLAND_BUNNY, WILDLIFE_AUX_NONE,      48, true,  [](MeshData &b, MeshData &)  { BuildRabbitMesh(b, true); });

	out.splash_ring = BuildSplashRingMesh();
	return out;
}

inline Vector3 WildlifeHeadPivot(uint8_t sp)
{
	switch (sp) {
		case WILDLIFE_DEER_STAG: return Vector3(0.0f, 0.130f, 0.072f);
		case WILDLIFE_DEER_DOE:  return Vector3(0.0f, 0.113f, 0.063f);
		case WILDLIFE_SHEEP:     return Vector3(0.0f, 0.068f, 0.055f);
		case WILDLIFE_COW:       return Vector3(0.0f, 0.104f, 0.082f);
		case WILDLIFE_MOOSE:     return Vector3(0.0f, 0.152f, 0.095f);
		case WILDLIFE_CAMEL:     return Vector3(0.0f, 0.140f, 0.092f);
		case WILDLIFE_GAZELLE:   return Vector3(0.0f, 0.105f, 0.062f);
		case WILDLIFE_HAWK:      return Vector3(0.0f, 0.010f, 0.020f);
		case WILDLIFE_BUTTERFLY: return Vector3(0.0f, 0.004f, 0.002f);
		default:                 return Vector3(0.0f, 0.0f, 0.0f);
	}
}

// ----------------------------------------------------------------------------
// Pure POD/STL Simulation (NO Godot Ref<> handles anywhere!)
// ----------------------------------------------------------------------------

enum WildlifeGroupKind : uint8_t {
	WLG_SHEEP = 0,
	WLG_COW,
	WLG_DEER,
	WLG_RABBIT,
	WLG_MOOSE,
	WLG_FOX,
	WLG_CAMEL,
	WLG_GAZELLE,
	WLG_WATERFOWL,
	WLG_DOLPHIN,
	WLG_HAWK,
	WLG_BUTTERFLY,
	WLG_TOYLAND_BUNNY,
	WLG_KIND_COUNT
};

struct WildlifeSplash {
	Vector3 pos = Vector3(0.0f, 0.0f, 0.0f);
	float age = 0.0f;
	float life = 0.9f;
	float max_radius = 0.34f;
};

struct WildlifeAgent {
	uint8_t species = WILDLIFE_SHEEP;
	uint8_t state = 0; ///< 0=graze/idle, 1=walk/glide, 2=breach/hop
	Vector3 pos = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 home = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 target = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 normal = Vector3(0.0f, 1.0f, 0.0f);
	float yaw = 0.0f;
	float speed = 0.12f;
	float scale = 1.0f;
	float state_timer = 2.0f;
	float anim_phase = 0.0f;
	float head_pitch = 0.0f;
	float head_yaw = 0.0f;
	float spawn_fade = 0.0f;
	float aux_timer = 0.0f;   ///< Breach cooldown (dolphins) / hop phase
	float orbit_r = 2.8f;
	float orbit_spd = 0.30f;
	float orbit_alt = 2.6f;
	Color tint = Color(1.0f, 1.0f, 1.0f, 1.0f);
	uint32_t rng = 1u;
};

struct WildlifeGroup {
	uint32_t id = 0;
	uint8_t kind = WLG_SHEEP;
	uint8_t habitat = WILDLIFE_HAB_MEADOW;
	Vector3 center = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 normal = Vector3(0.0f, 1.0f, 0.0f);
	float roam_radius = 0.55f;
	std::vector<WildlifeAgent> agents;
};

struct WildlifeState {
	double time = 0.0;
	int last_climate = -1;
	uint32_t spawn_cooldown = 0;
	std::vector<WildlifeGroup> groups;
	std::vector<WildlifeSplash> splashes;
	std::vector<std::pair<Transform3D, Color>> out_body[WILDLIFE_SPECIES_COUNT];
	std::vector<std::pair<Transform3D, Color>> out_aux[WILDLIFE_SPECIES_COUNT];
	std::vector<std::pair<Transform3D, Color>> out_splashes;
	int32_t active_count = 0;
};

inline void ResetWildlifeState(WildlifeState &st)
{
	st.time = 0.0;
	st.last_climate = -1;
	st.spawn_cooldown = 0;
	st.groups.clear();
	st.splashes.clear();
	for (int i = 0; i < WILDLIFE_SPECIES_COUNT; i++) {
		st.out_body[i].clear();
		st.out_aux[i].clear();
	}
	st.out_splashes.clear();
	st.active_count = 0;
}

inline int WildlifeGroupMax(uint8_t kind, int climate)
{
	switch (kind) {
		case WLG_SHEEP:         return (climate == 0) ? 6 : 0;
		case WLG_COW:           return (climate == 0) ? 5 : 0;
		case WLG_DEER:          return (climate == 0) ? 5 : (climate == 1 ? 4 : 0);
		case WLG_RABBIT:        return (climate == 0) ? 5 : (climate == 1 ? 3 : 0);
		case WLG_MOOSE:         return (climate == 1) ? 5 : 0;
		case WLG_FOX:           return (climate == 1) ? 5 : 0;
		case WLG_CAMEL:         return (climate == 2) ? 5 : 0;
		case WLG_GAZELLE:       return (climate == 2) ? 6 : 0;
		case WLG_WATERFOWL:     return (climate == 2) ? 0 : 6;
		case WLG_DOLPHIN:       return (climate == 3) ? 0 : 4;
		case WLG_HAWK:          return (climate == 3) ? 0 : 4;
		case WLG_BUTTERFLY:     return 7;
		case WLG_TOYLAND_BUNNY: return (climate == 3) ? 7 : 0;
		default:                return 0;
	}
}

inline bool WildlifeAnchorMatchesGroup(uint8_t kind, uint8_t hab, int climate)
{
	switch (kind) {
		case WLG_SHEEP:         return (climate == 0) && (hab == WILDLIFE_HAB_MEADOW);
		case WLG_COW:           return (climate == 0) && (hab == WILDLIFE_HAB_MEADOW);
		case WLG_DEER:          return (hab == WILDLIFE_HAB_FOREST) || (climate == 0 && hab == WILDLIFE_HAB_MEADOW) || (climate == 1 && hab == WILDLIFE_HAB_SNOW);
		case WLG_RABBIT:        return (hab == WILDLIFE_HAB_MEADOW) || (climate == 1 && hab == WILDLIFE_HAB_SNOW);
		case WLG_MOOSE:         return (climate == 1) && (hab == WILDLIFE_HAB_FOREST || hab == WILDLIFE_HAB_SNOW);
		case WLG_FOX:           return (climate == 1) && (hab == WILDLIFE_HAB_SNOW || hab == WILDLIFE_HAB_MEADOW);
		case WLG_CAMEL:         return (climate == 2) && (hab == WILDLIFE_HAB_DESERT);
		case WLG_GAZELLE:       return (climate == 2) && (hab == WILDLIFE_HAB_MEADOW || hab == WILDLIFE_HAB_DESERT);
		case WLG_WATERFOWL:     return (climate != 2) && (hab == WILDLIFE_HAB_CALM_WTR);
		case WLG_DOLPHIN:       return (climate != 3) && (hab == WILDLIFE_HAB_DEEP_SEA);
		case WLG_HAWK:          return (climate != 3) && (hab == WILDLIFE_HAB_RIDGE || hab == WILDLIFE_HAB_FOREST);
		case WLG_BUTTERFLY:     return (hab == WILDLIFE_HAB_MEADOW);
		case WLG_TOYLAND_BUNNY: return (climate == 3) && (hab == WILDLIFE_HAB_MEADOW);
		default:                return false;
	}
}

inline float WildlifeMinGroupSpacingSq(uint8_t kind)
{
	float d = 4.2f;
	switch (kind) {
		case WLG_HAWK:          d = 10.5f; break;
		case WLG_DOLPHIN:       d = 8.0f;  break;
		case WLG_WATERFOWL:     d = 3.8f;  break;
		case WLG_BUTTERFLY:     d = 3.2f;  break;
		case WLG_RABBIT:
		case WLG_TOYLAND_BUNNY: d = 3.5f;  break;
		default:                d = 4.8f;  break;
	}
	return d * d;
}

inline Vector3 WlSampleGround(const Vector3 &wxz, const Vector3 &anchor_pos, const Vector3 &anchor_norm,
	WildlifeHeightQueryFn height_query, void *height_user, bool is_water)
{
	if (is_water) {
		return Vector3(wxz.x, anchor_pos.y, wxz.z);
	}
	if (height_query != nullptr) {
		return Vector3(wxz.x, height_query(wxz.x, wxz.z, height_user), wxz.z);
	}
	// Fallback: project tightly onto the anchor tile's exact terrain tangent plane
	float ny = std::max(anchor_norm.y, 0.35f);
	float dy = -((wxz.x - anchor_pos.x) * anchor_norm.x + (wxz.z - anchor_pos.z) * anchor_norm.z) / ny;
	dy = std::clamp(dy, -0.35f, 0.35f);
	return Vector3(wxz.x, anchor_pos.y + dy, wxz.z);
}

inline bool WlHasNearbyHabitat(const std::vector<const WildlifeAnchor *> &same_hab, const Vector3 &p, float max_dist_sq)
{
	for (const WildlifeAnchor *a : same_hab) {
		if (WlDistXZSq(a->pos, p) <= max_dist_sq) return true;
	}
	return false;
}

inline WildlifeGroup MakeWildlifeGroup(uint8_t kind, const WildlifeAnchor &anchor, uint32_t id, int climate, bool instant_spawn)
{
	WildlifeGroup g;
	g.id = id;
	g.kind = kind;
	g.habitat = anchor.habitat;
	g.center = anchor.pos;
	g.normal = anchor.normal;
	uint32_t rng = WlHashU32(anchor.seed ^ (static_cast<uint32_t>(kind) * 2654435761u) ^ id);

	int count = 1;
	g.roam_radius = 0.42f;
	switch (kind) {
		case WLG_SHEEP:         count = 4 + static_cast<int>(rng % 3u); g.roam_radius = 0.80f; break;
		case WLG_COW:           count = 3 + static_cast<int>(rng % 3u); g.roam_radius = 0.78f; break;
		case WLG_DEER:          count = 3 + static_cast<int>(rng % 2u); g.roam_radius = 0.86f; break;
		case WLG_RABBIT:        count = 2 + static_cast<int>(rng % 3u); g.roam_radius = 0.65f; break;
		case WLG_MOOSE:         count = 1 + static_cast<int>(rng % 2u); g.roam_radius = 0.78f; break;
		case WLG_FOX:           count = 1 + static_cast<int>(rng % 2u); g.roam_radius = 0.74f; break;
		case WLG_CAMEL:         count = 2 + static_cast<int>(rng % 3u); g.roam_radius = 0.88f; break;
		case WLG_GAZELLE:       count = 3 + static_cast<int>(rng % 3u); g.roam_radius = 0.96f; break;
		case WLG_WATERFOWL:     count = 2 + static_cast<int>(rng % 3u); g.roam_radius = 0.68f; break;
		case WLG_DOLPHIN:       count = 2 + static_cast<int>(rng % 2u); g.roam_radius = 1.90f; break;
		case WLG_HAWK:          count = 1 + static_cast<int>(rng % 2u); g.roam_radius = 3.50f; break;
		case WLG_BUTTERFLY:     count = 3 + static_cast<int>(rng % 3u); g.roam_radius = 1.15f; break;
		case WLG_TOYLAND_BUNNY: count = 3 + static_cast<int>(rng % 3u); g.roam_radius = 0.72f; break;
		default: break;
	}

	static const Color kButterflyTints[5] = {
		WlSrgb(0.98f, 0.40f, 0.06f), // Monarch orange
		WlSrgb(0.14f, 0.58f, 0.98f), // Morpho sky blue
		WlSrgb(0.98f, 0.84f, 0.12f), // Sulphur yellow
		WlSrgb(0.98f, 0.36f, 0.66f), // Meadow rose
		WlSrgb(0.95f, 0.93f, 0.90f), // Cabbage white
	};
	static const Color kToyBunnyTints[4] = {
		WlSrgb(0.98f, 0.70f, 0.82f), // Candy pink
		WlSrgb(0.64f, 0.82f, 0.98f), // Sky blue
		WlSrgb(0.98f, 0.86f, 0.48f), // Buttercup lemon
		WlSrgb(0.78f, 0.66f, 0.98f), // Soft lavender
	};

	bool use_swans = (kind == WLG_WATERFOWL) && ((rng & 3u) == 0u || (climate == 1 && (rng & 1u) == 0u));
	bool cow_herd_brown = (kind == WLG_COW) && ((rng & 3u) == 0u);
	float shared_dir = WlRandRange(rng, 0.0f, kWlTwoPi);
	int dir_sign = (rng & 1u) ? 1 : -1;

	g.agents.reserve(static_cast<size_t>(count));
	for (int i = 0; i < count; i++) {
		WildlifeAgent a;
		a.rng = WlHashU32(rng + static_cast<uint32_t>(i + 1) * 747796405u);
		a.anim_phase = WlRandRange(a.rng, 0.0f, kWlTwoPi);
		a.spawn_fade = instant_spawn ? 1.0f : 0.28f;
		a.normal = anchor.normal;
		a.yaw = shared_dir + WlRandRange(a.rng, -0.7f, 0.7f);
		a.scale = WlRandRange(a.rng, 0.91f, 1.11f);
		a.tint = Color(1.0f, 1.0f, 1.0f, 1.0f);

		float off_ang = kWlTwoPi * static_cast<float>(i) / static_cast<float>(std::max(count, 1)) + WlRandRange(a.rng, -0.35f, 0.35f);
		float min_off = (kind == WLG_WATERFOWL) ? 0.14f : 0.20f;
		float max_off = (kind == WLG_WATERFOWL) ? 0.36f : 0.58f;
		float off_r = (i == 0 && count == 1) ? 0.0f : WlRandRange(a.rng, min_off, max_off);
		Vector3 p0 = anchor.pos + Vector3(std::cos(off_ang) * off_r, 0.0f, std::sin(off_ang) * off_r);
		Vector3 init_target = p0;

		switch (kind) {
			case WLG_SHEEP:
				a.species = WILDLIFE_SHEEP;
				a.speed = 0.11f;
				a.tint = (a.rng & 7u) == 0u ? WlSrgb(0.80f, 0.74f, 0.66f) : Color(1.0f, 1.0f, 1.0f);
				a.state = (i % 2);
				a.state_timer = WlRandRange(a.rng, 1.5f, 5.2f);
				break;
			case WLG_COW:
				a.species = WILDLIFE_COW;
				a.speed = 0.095f;
				if (cow_herd_brown || (a.rng % 5u) == 0u) {
					a.tint = WlSrgb(0.68f, 0.52f, 0.40f); // natural warm chocolate-brown Hereford variant
				}
				a.state = (i % 2);
				a.state_timer = WlRandRange(a.rng, 2.2f, 6.2f);
				break;
			case WLG_DEER:
				a.species = (i == 0) ? WILDLIFE_DEER_STAG : WILDLIFE_DEER_DOE;
				a.speed = (i == 0) ? 0.18f : 0.20f;
				a.scale = (i == 0) ? WlRandRange(a.rng, 0.98f, 1.12f) : WlRandRange(a.rng, 0.92f, 1.05f);
				a.state = (i == 0) ? 0 : (i % 2);
				a.state_timer = WlRandRange(a.rng, 2.0f, 5.5f);
				break;
			case WLG_RABBIT:
				a.species = WILDLIFE_RABBIT;
				a.speed = 0.34f;
				a.state = 0;
				a.state_timer = WlRandRange(a.rng, 0.6f, 2.8f);
				break;
			case WLG_TOYLAND_BUNNY:
				a.species = WILDLIFE_TOYLAND_BUNNY;
				a.speed = 0.36f;
				a.tint = kToyBunnyTints[a.rng & 3u];
				a.state = 0;
				a.state_timer = WlRandRange(a.rng, 0.5f, 2.2f);
				break;
			case WLG_MOOSE:
				a.species = WILDLIFE_MOOSE;
				a.speed = 0.13f;
				a.scale = (i == 0) ? WlRandRange(a.rng, 1.04f, 1.16f) : WlRandRange(a.rng, 0.94f, 1.02f);
				a.state = (i % 2);
				a.state_timer = WlRandRange(a.rng, 2.5f, 6.0f);
				break;
			case WLG_FOX:
				a.species = WILDLIFE_ARCTIC_FOX;
				a.speed = 0.26f;
				a.state = (i % 2);
				a.state_timer = WlRandRange(a.rng, 1.5f, 4.0f);
				break;
			case WLG_CAMEL: {
				a.species = WILDLIFE_CAMEL;
				a.speed = 0.14f;
				// Loose caravan line with clean nose-to-tail breathing room!
				Vector3 line_dir(std::sin(shared_dir), 0.0f, std::cos(shared_dir));
				p0 = anchor.pos - line_dir * (static_cast<float>(i) * 0.44f) + Vector3(WlRandRange(a.rng, -0.07f, 0.07f), 0.0f, WlRandRange(a.rng, -0.07f, 0.07f));
				init_target = p0 + line_dir * 0.56f;
				a.tint = (a.rng & 3u) == 0u ? WlSrgb(0.86f, 0.74f, 0.62f) : Color(1.0f, 1.0f, 1.0f);
				a.yaw = shared_dir;
				a.state = 1;
				a.state_timer = WlRandRange(a.rng, 3.0f, 6.5f);
				break;
			}
			case WLG_GAZELLE:
				a.species = WILDLIFE_GAZELLE;
				a.speed = 0.32f;
				a.state = (i % 2);
				a.state_timer = WlRandRange(a.rng, 1.5f, 4.2f);
				break;
			case WLG_WATERFOWL:
				a.species = use_swans ? WILDLIFE_SWAN : WILDLIFE_DUCK;
				a.speed = use_swans ? 0.12f : 0.15f;
				a.state = 1;
				a.state_timer = WlRandRange(a.rng, 0.2f, 1.0f);
				break;
			case WLG_DOLPHIN:
				a.species = WILDLIFE_DOLPHIN;
				a.orbit_r = 1.15f + static_cast<float>(i) * 0.35f;
				a.orbit_spd = static_cast<float>(dir_sign) * WlRandRange(a.rng, 0.44f, 0.56f);
				a.anim_phase = shared_dir + static_cast<float>(i) * 0.55f;
				a.aux_timer = WlRandRange(a.rng, 1.4f, 5.8f);
				a.state = 1;
				p0 = anchor.pos + Vector3(std::cos(a.anim_phase) * a.orbit_r, -0.015f, std::sin(a.anim_phase) * a.orbit_r);
				break;
			case WLG_HAWK:
				a.species = WILDLIFE_HAWK;
				a.orbit_r = 2.4f + static_cast<float>(i) * 1.0f;
				a.orbit_spd = static_cast<float>(dir_sign) * WlRandRange(a.rng, 0.24f, 0.34f);
				a.orbit_alt = WlRandRange(a.rng, 1.55f, 2.30f);
				a.anim_phase = shared_dir + static_cast<float>(i) * 2.1f;
				a.scale = WlRandRange(a.rng, 0.98f, 1.18f);
				a.state = 1;
				p0 = anchor.pos + Vector3(std::cos(a.anim_phase) * a.orbit_r, a.orbit_alt, std::sin(a.anim_phase) * a.orbit_r);
				break;
			case WLG_BUTTERFLY:
				a.species = WILDLIFE_BUTTERFLY;
				a.tint = kButterflyTints[(a.rng >> 4) % 5u];
				a.scale = WlRandRange(a.rng, 0.85f, 1.22f);
				a.speed = WlRandRange(a.rng, 0.40f, 0.62f);
				a.orbit_alt = WlRandRange(a.rng, 0.12f, 0.36f);
				a.state = 1;
				a.state_timer = WlRandRange(a.rng, 0.8f, 2.2f);
				p0 = anchor.pos + Vector3(WlRandRange(a.rng, -0.45f, 0.45f), a.orbit_alt, WlRandRange(a.rng, -0.45f, 0.45f));
				break;
		}
		a.pos = p0;
		a.home = anchor.pos;
		a.target = init_target;
		g.agents.push_back(a);
	}

	// Lightweight soft separation pass so herd/flock members never clump or overlap shoulder-to-shoulder
	if (kind != WLG_DOLPHIN && kind != WLG_HAWK && kind != WLG_CAMEL && g.agents.size() > 1) {
		float min_d = (kind == WLG_COW || kind == WLG_MOOSE || kind == WLG_DEER) ? 0.36f :
			((kind == WLG_WATERFOWL || kind == WLG_RABBIT || kind == WLG_TOYLAND_BUNNY) ? 0.26f : 0.30f);
		float min_d_sq = min_d * min_d;
		for (int iter = 0; iter < 3; iter++) {
			for (size_t i = 0; i < g.agents.size(); i++) {
				for (size_t j = i + 1; j < g.agents.size(); j++) {
					Vector3 delta = g.agents[j].pos - g.agents[i].pos;
					delta.y = 0.0f;
					float d2 = delta.length_squared();
					if (d2 >= min_d_sq) continue;
					float d = std::sqrt(std::max(d2, 1e-6f));
					Vector3 push = (d > 1e-4f) ? (delta / d) : Vector3(1.0f, 0.0f, 0.0f);
					float amt = (min_d - d) * 0.55f;
					g.agents[i].pos -= push * amt;
					g.agents[j].pos += push * amt;
				}
			}
		}
		for (WildlifeAgent &a : g.agents) {
			if (kind != WLG_BUTTERFLY) a.target = a.pos;
		}
	}
	return g;
}

inline void UpdateWildlifeSim(WildlifeState &st,
	const std::vector<WildlifeAnchor> &anchors,
	const Vector3 &focus,
	int climate,
	float season_winter,
	float season_spring,
	float season_summer,
	float season_autumn,
	double delta,
	float view_dist,
	WildlifeHeightQueryFn height_query = nullptr,
	void *height_user = nullptr)
{
	float dt = static_cast<float>(std::clamp(delta, 0.0, 0.08));
	st.time += static_cast<double>(dt);

	if (st.last_climate != climate) {
		st.groups.clear();
		st.splashes.clear();
		st.last_climate = climate;
	}

	for (int i = 0; i < WILDLIFE_SPECIES_COUNT; i++) {
		st.out_body[i].clear();
		st.out_aux[i].clear();
	}
	st.out_splashes.clear();
	st.active_count = 0;

	const float spawn_r = std::clamp(view_dist * 0.96f, 20.0f, 74.0f);
	const float despawn_r_sq = (spawn_r * 1.24f) * (spawn_r * 1.24f);
	const float spawn_r_sq = spawn_r * spawn_r;

	// Season gates
	const float butterfly_vis = (climate == 3)
		? 1.0f
		: WlSmoothStep(0.18f, 0.55f, season_spring + season_summer) * (1.0f - WlSmoothStep(0.10f, 0.35f, season_winter));
	const float rabbit_vis = (climate == 3) ? 1.0f : (1.0f - WlSmoothStep(0.45f, 0.85f, season_winter));
	const float waterfowl_vis = (climate == 2) ? 0.0f : (1.0f - 0.35f * WlSmoothStep(0.35f, 0.95f, season_winter));

	// Fast lookup of valid in-range anchors grouped by habitat
	std::vector<const WildlifeAnchor *> by_hab[7];
	for (const WildlifeAnchor &an : anchors) {
		if (an.habitat >= 7) continue;
		if (WlDistXZSq(an.pos, focus) > despawn_r_sq) continue;
		by_hab[an.habitat].push_back(&an);
	}

	// Prune out-of-range or seasonally retired groups
	int active_per_kind[WLG_KIND_COUNT]{};
	for (size_t gi = 0; gi < st.groups.size(); ) {
		WildlifeGroup &g = st.groups[gi];
		bool drop = (WlDistXZSq(g.center, focus) > despawn_r_sq);
		if (!drop && g.kind == WLG_BUTTERFLY && butterfly_vis < 0.02f) drop = true;
		if (!drop && g.kind == WLG_RABBIT && rabbit_vis < 0.02f) drop = true;
		if (!drop && g.habitat < 7 && !by_hab[g.habitat].empty()) {
			// Verify anchor still exists (e.g. player didn't build a city on top of the group!)
			if (!WlHasNearbyHabitat(by_hab[g.habitat], g.center, 2.25f)) drop = true;
		} else if (!drop && (g.habitat >= 7 || by_hab[g.habitat].empty())) {
			drop = true;
		}

		if (drop) {
			st.groups[gi] = std::move(st.groups.back());
			st.groups.pop_back();
		} else {
			if (g.kind < WLG_KIND_COUNT) active_per_kind[g.kind]++;
			gi++;
		}
	}

	// Spawn missing groups deterministically from habitat anchors near focus
	const uint8_t try_order[WLG_KIND_COUNT] = {
		WLG_SHEEP, WLG_COW, WLG_DEER, WLG_MOOSE, WLG_FOX,
		WLG_CAMEL, WLG_GAZELLE, WLG_WATERFOWL, WLG_DOLPHIN,
		WLG_HAWK, WLG_RABBIT, WLG_TOYLAND_BUNNY, WLG_BUTTERFLY
	};
	for (uint8_t kind : try_order) {
		int cap = WildlifeGroupMax(kind, climate);
		if (kind == WLG_BUTTERFLY) cap = static_cast<int>(std::lround(static_cast<float>(cap) * butterfly_vis));
		if (kind == WLG_RABBIT) cap = static_cast<int>(std::lround(static_cast<float>(cap) * rabbit_vis));
		if (kind == WLG_WATERFOWL) cap = static_cast<int>(std::lround(static_cast<float>(cap) * waterfowl_vis));
		if (active_per_kind[kind] >= cap) continue;

		float min_sp_sq = WildlifeMinGroupSpacingSq(kind);
		// Build a quick candidate list from compatible habitats (moose prefer snow clearings / forest edges over deep canopy!)
		int tried = 0;
		static const uint8_t kHabDefault[7] = {0, 1, 2, 3, 4, 5, 6};
		static const uint8_t kHabMoose[7]   = {2, 1, 0, 3, 4, 5, 6};
		const uint8_t *hab_order = (kind == WLG_MOOSE) ? kHabMoose : kHabDefault;
		for (int hi = 0; hi < 7 && active_per_kind[kind] < cap; hi++) {
			uint8_t hab = hab_order[hi];
			if (!WildlifeAnchorMatchesGroup(kind, hab, climate)) continue;
			const auto &list = by_hab[hab];
			if (list.empty()) continue;
			size_t step = std::max<size_t>(1, list.size() / 24);
			size_t offset = static_cast<size_t>(WlHash2(static_cast<int32_t>(kind), static_cast<int32_t>(hab), static_cast<uint32_t>(st.time * 0.2))) % list.size();
			for (size_t k = 0; k < list.size() && active_per_kind[kind] < cap && tried < 32; k += step) {
				const WildlifeAnchor *an = list[(offset + k) % list.size()];
				if (WlDistXZSq(an->pos, focus) > spawn_r_sq) continue;
				tried++;
				bool too_close = false;
				for (const WildlifeGroup &eg : st.groups) {
					float req = (eg.kind == kind) ? min_sp_sq : 2.6f * 2.6f;
					if (kind == WLG_HAWK || eg.kind == WLG_HAWK) {
						if (eg.kind != kind) continue;
					}
					if (kind == WLG_BUTTERFLY || eg.kind == WLG_BUTTERFLY) {
						if (eg.kind != kind) continue;
					}
					if (WlDistXZSq(eg.center, an->pos) < req) {
						too_close = true;
						break;
					}
				}
				if (too_close) continue;
				// For moose inside forest tiles, nudge toward the clearest local forest edge if surrounded by dense canopy
				if (kind == WLG_MOOSE && hab == WILDLIFE_HAB_FOREST && !by_hab[WILDLIFE_HAB_FOREST].empty()) {
					int best_n = 99;
					const auto &flist = by_hab[WILDLIFE_HAB_FOREST];
					size_t fstep = std::max<size_t>(1, flist.size() / 48);
					auto count_forest = [&](const WildlifeAnchor *cand) {
						int cnt = 0;
						for (size_t fi = 0; fi < flist.size(); fi += fstep) {
							if (WlDistXZSq(flist[fi]->pos, cand->pos) < 4.84f) cnt++;
						}
						return cnt;
					};
					best_n = count_forest(an);
					if (best_n > 3) {
						for (size_t alt_i = 1; alt_i <= 4 && k + alt_i * step < list.size(); alt_i++) {
							const WildlifeAnchor *alt_an = list[(offset + k + alt_i * step) % list.size()];
							if (WlDistXZSq(alt_an->pos, focus) > spawn_r_sq) continue;
							int alt_n = count_forest(alt_an);
							if (alt_n < best_n) {
								bool alt_close = false;
								for (const WildlifeGroup &eg : st.groups) {
									if (eg.kind == WLG_HAWK || eg.kind == WLG_BUTTERFLY) continue;
									if (WlDistXZSq(eg.center, alt_an->pos) < ((eg.kind == kind) ? min_sp_sq : 2.6f * 2.6f)) {
										alt_close = true;
										break;
									}
								}
								if (!alt_close) {
									an = alt_an;
									best_n = alt_n;
									if (best_n <= 2) break;
								}
							}
						}
					}
				}
				uint32_t gid = WlHash2(an->tx, an->ty, static_cast<uint32_t>(kind) * 97u + 13u);
				bool instant = (st.time < 0.25);
				st.groups.push_back(MakeWildlifeGroup(kind, *an, gid, climate, instant));
				active_per_kind[kind]++;
			}
		}
	}

	// Simulate & emit transforms for every active agent
	const float t_f = static_cast<float>(st.time);
	(void)season_autumn;

	for (WildlifeGroup &g : st.groups) {
		const bool is_water = (g.kind == WLG_WATERFOWL || g.kind == WLG_DOLPHIN);
		const float group_vis = (g.kind == WLG_BUTTERFLY) ? butterfly_vis : (g.kind == WLG_RABBIT ? rabbit_vis : 1.0f);

		for (WildlifeAgent &a : g.agents) {
			a.spawn_fade = std::min(1.0f, a.spawn_fade + dt * 1.4f);
			float final_sc = a.scale * WlSmoothStep(0.0f, 1.0f, a.spawn_fade) * group_vis;
			if (final_sc < 0.04f) continue;

			const uint8_t sp = a.species;
			Vector3 pos_out = a.pos;
			Basis body_basis;
			bool has_aux_head = (sp == WILDLIFE_DEER_STAG || sp == WILDLIFE_DEER_DOE || sp == WILDLIFE_SHEEP ||
			                     sp == WILDLIFE_COW || sp == WILDLIFE_MOOSE || sp == WILDLIFE_CAMEL || sp == WILDLIFE_GAZELLE);

			if (g.kind == WLG_HAWK) {
				a.anim_phase += a.orbit_spd * dt;
				float dir_sign = (a.orbit_spd >= 0.0f) ? 1.0f : -1.0f;
				float ang = a.anim_phase;
				float alt = a.orbit_alt + std::sin(t_f * 0.65f + static_cast<float>(a.rng & 31u)) * 0.28f;
				pos_out = g.center + Vector3(std::cos(ang) * a.orbit_r, alt, std::sin(ang) * a.orbit_r);
				a.pos = pos_out;

				Vector3 tang(-std::sin(ang) * dir_sign, 0.0f, std::cos(ang) * dir_sign);
				a.yaw = std::atan2(tang.x, tang.z);
				// In right-handed coords facing +Z: +X is LEFT wing, so left turn (dir_sign < 0) banks -roll!
				float bank = dir_sign * 0.30f;
				body_basis = Basis(Vector3(0.0f, 1.0f, 0.0f), a.yaw) * Basis(Vector3(0.0f, 0.0f, 1.0f), bank);
				float flap_gate = WlClamp01(std::sin(t_f * 0.55f + static_cast<float>(a.rng & 15u)) * 1.6f + 0.25f);
				float flap = (0.08f + 0.44f * std::sin(t_f * 4.8f + static_cast<float>(a.rng & 63u))) * flap_gate + 0.14f * (1.0f - flap_gate);
				Vector3 pivot = body_basis.xform(WildlifeHeadPivot(sp) * final_sc);
				Basis wr = body_basis * Basis(Vector3(0.0f, 0.0f, 1.0f), flap);
				Basis wl = body_basis * Basis(Vector3(0.0f, 0.0f, 1.0f), kWlPi - flap);
				st.out_aux[sp].emplace_back(Transform3D(wr.scaled(Vector3(final_sc, final_sc, final_sc)), pos_out + pivot), a.tint);
				st.out_aux[sp].emplace_back(Transform3D(wl.scaled(Vector3(final_sc, final_sc, final_sc)), pos_out + pivot), a.tint);
			} else if (g.kind == WLG_BUTTERFLY) {
				a.state_timer -= dt;
				if (a.state_timer <= 0.0f) {
					float ta = WlRandRange(a.rng, 0.0f, kWlTwoPi);
					float tr = WlRandRange(a.rng, 0.12f, g.roam_radius);
					a.target = g.center + Vector3(std::cos(ta) * tr, WlRandRange(a.rng, 0.10f, 0.36f), std::sin(ta) * tr);
					a.state_timer = WlRandRange(a.rng, 0.9f, 2.4f);
				}
				Vector3 to = a.target - a.pos;
				float d = to.length();
				if (d > 0.02f) {
					Vector3 step = to / d * std::min(d, a.speed * dt);
					a.pos += step;
					a.yaw = WlLerpAngle(a.yaw, std::atan2(to.x, to.z), std::min(1.0f, dt * 6.0f));
				}
				a.anim_phase += dt * 15.5f;
				float flutter = std::sin(a.anim_phase);
				Vector3 ground_p = WlSampleGround(a.pos, g.center, g.normal, height_query, height_user, false);
				pos_out = Vector3(a.pos.x, ground_p.y + std::clamp(a.pos.y - g.center.y, 0.09f, 0.42f) + flutter * 0.016f, a.pos.z);
				body_basis = Basis(Vector3(0.0f, 1.0f, 0.0f), a.yaw) * Basis(Vector3(1.0f, 0.0f, 0.0f), 0.12f);
				float flap = 0.28f + 0.88f * flutter;
				Vector3 pivot = body_basis.xform(WildlifeHeadPivot(sp) * final_sc);
				Basis wr = body_basis * Basis(Vector3(0.0f, 0.0f, 1.0f), flap);
				Basis wl = body_basis * Basis(Vector3(0.0f, 0.0f, 1.0f), kWlPi - flap);
				st.out_aux[sp].emplace_back(Transform3D(wr.scaled(Vector3(final_sc, final_sc, final_sc)), pos_out + pivot), a.tint);
				st.out_aux[sp].emplace_back(Transform3D(wl.scaled(Vector3(final_sc, final_sc, final_sc)), pos_out + pivot), a.tint);
			} else if (g.kind == WLG_DOLPHIN) {
				a.anim_phase += a.orbit_spd * dt;
				float dir_sign = (a.orbit_spd >= 0.0f) ? 1.0f : -1.0f;
				float ang = a.anim_phase;
				Vector3 base_p = g.center + Vector3(std::cos(ang) * a.orbit_r, 0.0f, std::sin(ang) * a.orbit_r);
				Vector3 tang(-std::sin(ang) * dir_sign, 0.0f, std::cos(ang) * dir_sign);
				a.yaw = std::atan2(tang.x, tang.z);

				float y_off = -0.022f + std::sin(t_f * 2.2f + static_cast<float>(a.rng & 15u)) * 0.016f;
				float pitch = 0.0f;
				if (a.state == 2) {
					a.state_timer += dt;
					constexpr float kBreachDur = 1.35f;
					float u = a.state_timer / kBreachDur;
					if (u >= 1.0f) {
						a.state = 1;
						a.aux_timer = WlRandRange(a.rng, 3.8f, 8.2f);
						st.splashes.push_back({Vector3(base_p.x, g.center.y + 0.015f, base_p.z), 0.0f, 0.95f, 0.36f});
					} else {
						y_off = -0.075f + std::sin(u * kWlPi) * 0.255f;
						float dy_du = std::cos(u * kWlPi) * 0.255f * kWlPi;
						float horiz_du = a.orbit_r * std::abs(a.orbit_spd) * kBreachDur;
						pitch = -std::atan2(dy_du, std::max(horiz_du, 0.1f));
					}
				} else {
					a.aux_timer -= dt;
					if (a.aux_timer <= 0.0f) {
						a.state = 2;
						a.state_timer = 0.0f;
						st.splashes.push_back({Vector3(base_p.x, g.center.y + 0.015f, base_p.z), 0.0f, 0.85f, 0.30f});
					}
				}
				pos_out = Vector3(base_p.x, g.center.y + y_off, base_p.z);
				a.pos = pos_out;
				float bank = dir_sign * 0.14f;
				body_basis = Basis(Vector3(0.0f, 1.0f, 0.0f), a.yaw) *
				             Basis(Vector3(1.0f, 0.0f, 0.0f), pitch) *
				             Basis(Vector3(0.0f, 0.0f, 1.0f), bank);
			} else if (g.kind == WLG_RABBIT || g.kind == WLG_TOYLAND_BUNNY) {
				float hop_y = 0.0f;
				float hop_pitch = 0.0f;
				if (a.state == 0) {
					a.state_timer -= dt;
					if (a.state_timer <= 0.0f) {
						float ta = WlRandRange(a.rng, 0.0f, kWlTwoPi);
						float tr = WlRandRange(a.rng, 0.12f, g.roam_radius);
						Vector3 cand = g.center + Vector3(std::cos(ta) * tr, 0.0f, std::sin(ta) * tr);
						if (tr <= 0.38f || WlHasNearbyHabitat(by_hab[g.habitat], cand, 0.55f * 0.55f)) {
							a.target = cand;
							a.state = 2;
							a.aux_timer = 0.0f;
						} else {
							a.state_timer = 1.0f;
						}
					}
					a.anim_phase += dt * 3.0f;
				} else {
					Vector3 diff = a.target - a.pos;
					diff.y = 0.0f;
					float dist = diff.length();
					if (dist < 0.03f) {
						a.state = 0;
						a.state_timer = WlRandRange(a.rng, 0.7f, 2.8f);
					} else {
						Vector3 dir = diff / dist;
						a.yaw = WlLerpAngle(a.yaw, std::atan2(dir.x, dir.z), std::min(1.0f, dt * 10.0f));
						a.aux_timer += dt;
						constexpr float kHopDur = 0.42f;
						float u = std::fmod(a.aux_timer, kHopDur) / kHopDur;
						a.pos += dir * std::min(dist, a.speed * dt);
						hop_y = std::sin(u * kWlPi) * 0.064f;
						hop_pitch = -std::cos(u * kWlPi) * 0.24f;
					}
				}
				Vector3 gp = WlSampleGround(a.pos, g.center, g.normal, height_query, height_user, false);
				pos_out = Vector3(gp.x, gp.y + hop_y, gp.z);
				body_basis = Basis(Vector3(0.0f, 1.0f, 0.0f), a.yaw) * Basis(Vector3(1.0f, 0.0f, 0.0f), hop_pitch);
			} else {
				// Walking/grazing land herd species + swimming swans/ducks
				float walk_bob = 0.0f;
				float walk_roll = 0.0f;
				float walk_pitch = 0.0f;
				float tgt_head_pitch = 0.0f;
				float tgt_head_yaw = 0.0f;

				a.state_timer -= dt;
				if (a.state == 0) {
					// Calm grazing / scanning pause
					a.anim_phase += dt * 4.2f;
					if (has_aux_head) {
						float base_dip = 0.90f;
						switch (g.kind) {
							case WLG_DEER:    base_dip = 1.08f; break;
							case WLG_GAZELLE: base_dip = 1.05f; break;
							case WLG_CAMEL:   base_dip = 0.94f; break;
							case WLG_COW:     base_dip = 0.90f; break;
							case WLG_MOOSE:   base_dip = 0.88f; break;
							case WLG_SHEEP:   base_dip = 0.78f; break;
							default:          break;
						}
						tgt_head_pitch = base_dip + std::sin(a.anim_phase) * 0.08f;
						tgt_head_yaw = std::sin(t_f * 0.55f + static_cast<float>(a.rng & 63u)) * 0.20f;
					}
					if (a.state_timer <= 0.0f) {
						float ta = WlRandRange(a.rng, 0.0f, kWlTwoPi);
						float tr = WlRandRange(a.rng, 0.14f, g.roam_radius);
						Vector3 cand = g.center + Vector3(std::cos(ta) * tr, 0.0f, std::sin(ta) * tr);
						if (tr <= 0.36f || WlHasNearbyHabitat(by_hab[g.habitat], cand, 0.55f * 0.55f)) {
							a.target = cand;
							a.state = 1;
							a.state_timer = WlRandRange(a.rng, 2.2f, 5.4f);
						} else {
							a.state_timer = WlRandRange(a.rng, 1.2f, 2.6f);
						}
					}
				} else {
					Vector3 diff = a.target - a.pos;
					diff.y = 0.0f;
					float dist = diff.length();
					if (dist < 0.04f || a.state_timer <= 0.0f) {
						if (is_water) {
							float ta = WlRandRange(a.rng, 0.0f, kWlTwoPi);
							float tr = WlRandRange(a.rng, 0.16f, g.roam_radius);
							Vector3 cand = g.center + Vector3(std::cos(ta) * tr, 0.0f, std::sin(ta) * tr);
							a.target = (tr <= 0.38f || WlHasNearbyHabitat(by_hab[g.habitat], cand, 0.55f * 0.55f)) ? cand : g.center;
							a.state_timer = WlRandRange(a.rng, 2.5f, 5.5f);
						} else {
							a.state = 0;
							a.state_timer = WlRandRange(a.rng, 2.4f, 6.2f);
						}
					} else {
						Vector3 dir = diff / dist;
						a.yaw = WlLerpAngle(a.yaw, std::atan2(dir.x, dir.z), std::min(1.0f, dt * 3.8f));
						a.pos += dir * std::min(dist, a.speed * dt);
						float gait_freq = (g.kind == WLG_GAZELLE) ? 9.5f : (g.kind == WLG_FOX ? 8.8f : (is_water ? 2.2f : 5.4f));
						a.anim_phase += dt * gait_freq;
						if (is_water) {
							walk_bob = std::sin(a.anim_phase) * 0.007f;
							walk_roll = std::cos(a.anim_phase * 0.7f) * 0.045f;
						} else if (g.kind == WLG_GAZELLE) {
							walk_bob = std::abs(std::sin(a.anim_phase)) * 0.042f;
							walk_pitch = -std::cos(a.anim_phase) * 0.16f;
						} else {
							walk_bob = std::abs(std::sin(a.anim_phase)) * 0.011f;
							walk_roll = std::sin(a.anim_phase) * 0.048f;
							walk_pitch = std::cos(a.anim_phase * 2.0f) * 0.025f;
						}
						if (has_aux_head) {
							tgt_head_pitch = -0.06f + std::sin(a.anim_phase) * 0.06f;
							tgt_head_yaw = std::sin(t_f * 0.9f + static_cast<float>(a.rng & 31u)) * 0.12f;
						}
					}
				}

				Vector3 gp = WlSampleGround(a.pos, g.center, g.normal, height_query, height_user, is_water);
				pos_out = Vector3(gp.x, gp.y + walk_bob, gp.z);
				// Subtle terrain slope alignment (clamped gently so animals stay upright on steep hills)
				float slope_pitch = 0.0f;
				if (!is_water && height_query == nullptr) {
					Vector3 fwd(std::sin(a.yaw), 0.0f, std::cos(a.yaw));
					float up_dot = -(g.normal.x * fwd.x + g.normal.z * fwd.z) / std::max(g.normal.y, 0.35f);
					slope_pitch = std::clamp(-std::atan(up_dot), -0.32f, 0.32f);
				}
				body_basis = Basis(Vector3(0.0f, 1.0f, 0.0f), a.yaw) *
				             Basis(Vector3(1.0f, 0.0f, 0.0f), slope_pitch + walk_pitch) *
				             Basis(Vector3(0.0f, 0.0f, 1.0f), walk_roll);

				if (has_aux_head) {
					a.head_pitch = WlLerpF(a.head_pitch, tgt_head_pitch, std::min(1.0f, dt * 4.5f));
					a.head_yaw = WlLerpF(a.head_yaw, tgt_head_yaw, std::min(1.0f, dt * 3.5f));
					Vector3 pivot = body_basis.xform(WildlifeHeadPivot(sp) * final_sc);
					Basis hb = body_basis * Basis(Vector3(0.0f, 1.0f, 0.0f), a.head_yaw) * Basis(Vector3(1.0f, 0.0f, 0.0f), a.head_pitch);
					st.out_aux[sp].emplace_back(Transform3D(hb.scaled(Vector3(final_sc, final_sc, final_sc)), pos_out + pivot), a.tint);
				}
			}

			st.out_body[sp].emplace_back(Transform3D(body_basis.scaled(Vector3(final_sc, final_sc, final_sc)), pos_out), a.tint);
			st.active_count++;
		}
	}

	// Update dolphin breach splash rings
	for (size_t i = 0; i < st.splashes.size(); ) {
		WildlifeSplash &sp = st.splashes[i];
		sp.age += dt;
		if (sp.age >= sp.life) {
			st.splashes[i] = st.splashes.back();
			st.splashes.pop_back();
			continue;
		}
		float u = sp.age / sp.life;
		float rad = 0.06f + sp.max_radius * WlSmoothStep(0.0f, 1.0f, u);
		float alpha = (1.0f - u) * (1.0f - u * 0.25f) * 0.76f;
		st.out_splashes.emplace_back(
			Transform3D(Basis().scaled(Vector3(rad, 1.0f, rad)), sp.pos),
			Color(0.95f, 0.98f, 1.0f, alpha));
		i++;
	}
}

} // namespace
