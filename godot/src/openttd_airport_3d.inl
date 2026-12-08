// Detailed 3D Airport Tile Generator covering all 74 OpenTTD AirportTiles (APT_*) + NewGRF fallback.
// Included inside the anonymous namespace of openttd_world_3d.cpp.

inline bool IsAirportGrassTile(uint8_t agfx)
{
	switch (agfx) {
		case 29: // APT_EMPTY
		case 30: // APT_EMPTY_FENCE_NE
		case 31: // APT_RADAR_GRASS_FENCE_SW
		case 32: // APT_RADIO_TOWER_FENCE_NE
		case 36: // APT_GRASS_FENCE_SW
		case 37: // APT_GRASS_2
		case 38: // APT_GRASS_1
		case 39: // APT_GRASS_FENCE_NE_FLAG
		case 71: // APT_APRON_HALF_EAST
		case 72: // APT_APRON_HALF_WEST
		case 73: // APT_GRASS_FENCE_NE_FLAG_2
			return true;
		default:
			return false;
	}
}

inline bool IsAirportTerminalOrPier(uint8_t agfx)
{
	switch (agfx) {
		case 19: // APT_BUILDING_2
		case 21: // APT_ROUND_TERMINAL
		case 22: // APT_BUILDING_3
		case 23: // APT_BUILDING_1
		case 26: // APT_STAND_PIER_NE
		case 27: // APT_PIER_NW_NE
		case 28: // APT_PIER
		case 63: // APT_LOW_BUILDING_FENCE_N
		case 64: // APT_LOW_BUILDING_FENCE_NW
		case 69: // APT_LOW_BUILDING
			return true;
		default:
			return false;
	}
}

inline bool IsAirportRunwayTile(const Godot3DTileData &t)
{
	if (t.tile_class != Godot3DTileClass::Station || t.station_kind != Godot3DStationKind::Airport) return false;
	uint8_t v = t.variant;
	return (v >= 14 && v <= 18) || (v >= 40 && v <= 42) || v == 45 || v == 46 || v == 49 || v == 50 || (v >= 57 && v <= 60);
}

inline bool IsAirportApronOrStand(const Godot3DTileData &t)
{
	if (t.tile_class != Godot3DTileClass::Station || t.station_kind != Godot3DStationKind::Airport) return false;
	uint8_t v = t.variant;
	return (v <= 13) || v == 25 || v == 26 || v == 48 || v == 56 || v == 62 || v == 65 || v == 70 || v == 71 || v == 72;
}

template <typename NeighborFn>
void AddDetailedAirportTile(
	MeshData &buildings,
	MeshData &terrain,
	const Godot3DTileData &td,
	const Vector3 &tile_center,
	int tx,
	int ty,
	const NeighborFn &get_neighbor)
{
	Color own_col = RgbToColor(td.owner_rgb);
	uint32_t rnd = HashTileCoord(tx, ty, td.variant);
	uint8_t agfx = td.variant;

	Color concrete_apron(0.32f, 0.33f, 0.36f);
	Color dark_asphalt(0.14f, 0.15f, 0.18f);
	Color paint_white(0.92f, 0.92f, 0.94f);
	Color paint_yellow(0.95f, 0.78f, 0.14f);
	Color paint_red(0.84f, 0.20f, 0.16f);
	Color steel_col(0.56f, 0.59f, 0.64f);
	Color arch_conc(0.82f, 0.81f, 0.78f);
	Color term_glass(0.24f, 0.44f, 0.60f);
	Color radar_orange(0.90f, 0.36f, 0.12f);

	auto add_fence = [&](bool f_ne, bool f_sw, bool f_nw, bool f_se) {
		Color post_col(0.46f, 0.49f, 0.53f);
		Color rail_col(0.68f, 0.71f, 0.75f);
		auto emit_edge = [&](const Vector3 &p0, const Vector3 &p1) {
			for (int k = 0; k <= 3; k++) {
				float f = static_cast<float>(k) / 3.0f;
				Vector3 p = p0.lerp(p1, f);
				buildings.add_box(p + Vector3(0, 0.065f, 0), Vector3(0.018f, 0.13f, 0.018f), post_col, 5.0f, 0.8f);
			}
			buildings.add_beam(p0 + Vector3(0, 0.115f, 0), p1 + Vector3(0, 0.115f, 0), 0.012f, 0.012f, rail_col, 5.0f, 0.8f);
			buildings.add_beam(p0 + Vector3(0, 0.060f, 0), p1 + Vector3(0, 0.060f, 0), 0.012f, 0.012f, rail_col, 5.0f, 0.8f);
		};
		if (f_ne) emit_edge(tile_center + Vector3(-0.47f, 0, -0.47f), tile_center + Vector3(-0.47f, 0,  0.47f));
		if (f_sw) emit_edge(tile_center + Vector3( 0.47f, 0, -0.47f), tile_center + Vector3( 0.47f, 0,  0.47f));
		if (f_nw) emit_edge(tile_center + Vector3(-0.47f, 0, -0.47f), tile_center + Vector3( 0.47f, 0, -0.47f));
		if (f_se) emit_edge(tile_center + Vector3(-0.47f, 0,  0.47f), tile_center + Vector3( 0.47f, 0,  0.47f));
	};

	auto add_helipad_pad = [&](const Vector3 &pad_base, float half_sz, bool rooftop) {
		Color pad_col = rooftop ? Color(0.28f, 0.30f, 0.34f) : concrete_apron;
		buildings.add_box(pad_base + Vector3(0, 0.025f, 0), Vector3(half_sz * 2.0f, 0.05f, half_sz * 2.0f), pad_col, 5.0f, 0.1f);
		float y_mark = pad_base.y + 0.053f;
		// Touchdown yellow circle (12 segments)
		float ring_r = half_sz * 0.68f;
		for (int s = 0; s < 12; s++) {
			float a0 = (2.0f * kPi * static_cast<float>(s)) / 12.0f;
			float a1 = (2.0f * kPi * static_cast<float>(s + 1)) / 12.0f;
			Vector3 r0(pad_base.x + std::cos(a0) * ring_r, y_mark, pad_base.z + std::sin(a0) * ring_r);
			Vector3 r1(pad_base.x + std::cos(a1) * ring_r, y_mark, pad_base.z + std::sin(a1) * ring_r);
			terrain.add_beam(r0, r1, 0.036f, 0.008f, paint_yellow, 9.0f, 0.0f);
		}
		// Bold white "H" in center
		float hh = half_sz * 0.36f;
		float hw = half_sz * 0.25f;
		terrain.add_box(Vector3(pad_base.x - hw, y_mark + 0.004f, pad_base.z), Vector3(0.048f, 0.008f, hh * 2.0f), paint_white, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x + hw, y_mark + 0.004f, pad_base.z), Vector3(0.048f, 0.008f, hh * 2.0f), paint_white, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x,      y_mark + 0.004f, pad_base.z), Vector3(hw * 2.0f, 0.008f, 0.048f), paint_white, 9.0f, 0.0f);
		// 4 green perimeter helipad approach beacons
		float lo = half_sz * 0.86f;
		for (int sx = -1; sx <= 1; sx += 2) {
			for (int sz = -1; sz <= 1; sz += 2) {
				buildings.add_box(Vector3(pad_base.x + sx * lo, y_mark + 0.015f, pad_base.z + sz * lo),
					Vector3(0.036f, 0.028f, 0.036f), Color(0.18f, 0.96f, 0.38f), 6.0f, 0.9f);
			}
		}
	};

	auto add_radar_assembly = [&](const Vector3 &base, float tower_h) {
		buildings.add_box(base + Vector3(0, 0.08f, 0), Vector3(0.36f, 0.16f, 0.36f), Color(0.66f, 0.65f, 0.62f), 5.0f, 0.1f);
		buildings.add_prism_cone(base + Vector3(0, 0.16f, 0), 0.11f, 0.06f, tower_h, 4, Color(0.76f, 0.78f, 0.82f), 5.0f, 0.8f, 0.4f);
		Vector3 head = base + Vector3(0, 0.16f + tower_h, 0);
		buildings.add_box(head + Vector3(0, 0.035f, 0), Vector3(0.11f, 0.07f, 0.11f), steel_col, 5.0f, 0.8f);
		// Wide curved aviation ASR surveillance radar reflector
		buildings.add_box(head + Vector3(0, 0.14f, 0.02f), Vector3(0.42f, 0.16f, 0.045f), radar_orange, 5.0f, 0.8f);
		buildings.add_box(head + Vector3(0, 0.14f, 0.04f), Vector3(0.36f, 0.12f, 0.025f), paint_white, 5.0f, 0.1f);
		buildings.add_beam(head + Vector3(0, 0.09f, 0.02f), head + Vector3(0, 0.15f, 0.15f), 0.02f, 0.02f, steel_col, 5.0f, 0.8f);
		buildings.add_box(head + Vector3(0, 0.25f, 0), Vector3(0.04f, 0.04f, 0.04f), Color(1.0f, 0.20f, 0.14f), 6.0f, 0.9f);
	};

	auto add_windsock = [&](const Vector3 &base) {
		// White segmented wind circle on grass + tall mast + orange/white windsock
		for (int s = 0; s < 8; s++) {
			float a0 = (2.0f * kPi * static_cast<float>(s)) / 8.0f;
			float a1 = (2.0f * kPi * static_cast<float>(s) + 0.55f) / 8.0f;
			terrain.add_beam(base + Vector3(std::cos(a0) * 0.24f, 0.014f, std::sin(a0) * 0.24f),
				base + Vector3(std::cos(a1) * 0.24f, 0.014f, std::sin(a1) * 0.24f), 0.045f, 0.010f, paint_white, 9.0f, 0.0f);
		}
		buildings.add_prism_cone(base, 0.024f, 0.015f, 0.52f, 6, paint_white, 5.0f, 0.8f);
		buildings.add_beam(base + Vector3(0, 0.49f, 0), base + Vector3(0.16f, 0.45f, 0.08f), 0.060f, 0.055f, radar_orange, 0.0f, 0.4f);
		buildings.add_beam(base + Vector3(0.15f, 0.45f, 0.075f), base + Vector3(0.28f, 0.42f, 0.14f), 0.042f, 0.040f, paint_white, 0.0f, 0.4f);
	};

	auto add_jetway = [&](int dir_idx) {
		//dir_idx: 0=-X(NE), 1=+X(SW), 2=-Z(NW), 3=+Z(SE)
		static constexpr float kDx[4] = {-1.0f, 1.0f, 0.0f, 0.0f};
		static constexpr float kDz[4] = {0.0f, 0.0f, -1.0f, 1.0f};
		Vector3 d(kDx[dir_idx], 0.0f, kDz[dir_idx]);
		Vector3 bridge_start = tile_center + d * 0.49f + Vector3(0, 0.21f, 0);
		Vector3 bridge_end   = tile_center + d * 0.23f + Vector3(0, 0.20f, 0);
		buildings.add_beam(bridge_start, bridge_end, 0.12f, 0.12f, Color(0.84f, 0.86f, 0.89f), 2.0f, 0.8f);
		buildings.add_beam(bridge_start + Vector3(0, 0.03f, 0), bridge_end + Vector3(0, 0.03f, 0), 0.126f, 0.045f, term_glass, 6.0f, 0.2f);
		buildings.add_box(bridge_end + d * (-0.015f) + Vector3(0, 0.055f, 0), Vector3(0.13f, 0.13f, 0.13f), Color(0.16f, 0.17f, 0.19f), 5.0f, 0.8f);
		buildings.add_box(bridge_end + Vector3(0, -0.10f, 0), Vector3(0.04f, 0.20f, 0.04f), steel_col, 5.0f, 0.8f);
	};

	auto add_terminal_building = [&](int kind) {
		// Concrete foundation plaza
		terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
		if (kind == 1) { // APT_BUILDING_1: Check-in concourse + glazed vault + canopy
			buildings.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.90f, 0.36f, 0.86f), Color(0.76f, 0.82f, 0.88f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.06f, 0), Vector3(0.94f, 0.08f, 0.90f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.41f, 0), Vector3(0.94f, 0.05f, 0.90f), own_col, 5.0f, 0.8f);
			buildings.add_pitched_roof(tile_center + Vector3(0, 0.435f, 0), 0.82f, 0.78f, 0.14f, true, Color(0.62f, 0.68f, 0.75f), 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0, 0.46f, 0.22f), Vector3(0.24f, 0.07f, 0.20f), steel_col, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.34f, 0.18f, 0.45f), Vector3(0.28f, 0.04f, 0.14f), own_col, 5.0f, 0.8f);
		} else if (kind == 2) { // APT_BUILDING_2: Grand Main Terminal Atrium
			buildings.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.92f, 0.50f, 0.92f), Color(0.70f, 0.78f, 0.86f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.06f, 0), Vector3(0.96f, 0.08f, 0.96f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.54f, 0), Vector3(0.96f, 0.06f, 0.96f), own_col, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0, 0.61f, 0), Vector3(0.68f, 0.10f, 0.58f), Color(0.50f, 0.72f, 0.86f), 6.0f, 0.2f);
			buildings.add_pitched_roof(tile_center + Vector3(0, 0.66f, 0), 0.72f, 0.62f, 0.13f, true, Color(0.82f, 0.84f, 0.88f), 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.32f, 0.58f, -0.32f), Vector3(0.14f, 0.08f, 0.14f), steel_col, 5.0f, 0.8f);
		} else { // APT_BUILDING_3: Gate Concourse Wing + boarding portals
			buildings.add_box(tile_center + Vector3(0, 0.20f, 0), Vector3(0.92f, 0.34f, 0.84f), Color(0.74f, 0.80f, 0.86f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.05f, 0), Vector3(0.96f, 0.06f, 0.88f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.38f, 0), Vector3(0.96f, 0.05f, 0.90f), own_col, 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0, 0.43f, 0), Vector3(0.72f, 0.06f, 0.50f), Color(0.62f, 0.66f, 0.72f), 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.22f, 0.43f, -0.22f), Vector3(0.14f, 0.06f, 0.14f), Color(0.86f, 0.88f, 0.90f), 5.0f, 0.1f);
		}
	};

	auto add_atc_tower = [&](bool fence_sw) {
		terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
		// Ground operations base + shaft + panoramic flared cab + radar dome + beacon
		buildings.add_box(tile_center + Vector3(-0.14f, 0.12f, 0.14f), Vector3(0.56f, 0.20f, 0.56f), arch_conc, 5.0f, 0.1f);
		buildings.add_prism_cone(tile_center + Vector3(0.08f, 0.04f, -0.06f), 0.15f, 0.12f, 0.98f, 8, Color(0.84f, 0.84f, 0.82f), 5.0f, 0.1f);
		Vector3 cab_base = tile_center + Vector3(0.08f, 1.02f, -0.06f);
		buildings.add_prism_cone(cab_base - Vector3(0, 0.04f, 0), 0.24f, 0.24f, 0.04f, 8, steel_col, 5.0f, 0.8f);
		buildings.add_prism_cone(cab_base, 0.17f, 0.25f, 0.19f, 8, Color(0.20f, 0.56f, 0.72f), 6.0f, 0.2f);
		buildings.add_prism_cone(cab_base + Vector3(0, 0.19f, 0), 0.28f, 0.26f, 0.055f, 8, own_col, 5.0f, 0.8f);
		buildings.add_prism_cone(cab_base + Vector3(0, 0.245f, 0), 0.12f, 0.03f, 0.09f, 8, paint_white, 5.0f, 0.1f);
		buildings.add_box(cab_base + Vector3(-0.14f, 0.34f, 0.06f), Vector3(0.018f, 0.20f, 0.018f), steel_col, 5.0f, 0.8f);
		buildings.add_box(cab_base + Vector3(0, 0.35f, 0), Vector3(0.04f, 0.05f, 0.04f), Color(1.0f, 0.20f, 0.14f), 6.0f, 0.9f);
		if (fence_sw) add_fence(false, true, false, false);
	};

	auto add_runway_tile = [&](bool is_end, bool small_strip, bool aiming_mark, bool rubber_skids, bool fence_ne, bool fence_sw, bool fence_nw, bool fence_se) {
		terrain.add_box(tile_center + Vector3(0, 0.016f, 0), Vector3(1.005f, 0.032f, 1.005f),
			small_strip ? Color(0.26f, 0.44f, 0.20f) : concrete_apron, small_strip ? 0.0f : 5.0f, 0.0f);
		float rw_w = small_strip ? 0.64f : 0.88f;
		float edge_z = small_strip ? 0.28f : 0.39f;
		float lamp_z = small_strip ? 0.34f : 0.44f;

		terrain.add_box(tile_center + Vector3(0, 0.025f, 0), Vector3(1.005f, 0.036f, rw_w), dark_asphalt, 6.0f, 0.0f);
		// Solid runway side edge lines
		terrain.add_box(tile_center + Vector3(0, 0.044f, -edge_z), Vector3(1.00f, 0.008f, 0.035f), paint_white, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.044f,  edge_z), Vector3(1.00f, 0.008f, 0.035f), paint_white, 9.0f, 0.0f);

		if (is_end) {
			bool west_nbr = IsAirportRunwayTile(get_neighbor(-1, 0));
			bool east_nbr = IsAirportRunwayTile(get_neighbor( 1, 0));
			float dir_end = (!west_nbr && east_nbr) ? -1.0f : (west_nbr && !east_nbr ? 1.0f : -1.0f);
			// Threshold piano keys toward the outer approach edge + green/red threshold light bar
			float pk_x = dir_end * 0.26f;
			int bars = small_strip ? 4 : 6;
			float span = rw_w * 0.72f;
			for (int b = 0; b < bars; b++) {
				float bz = -span * 0.5f + span * (static_cast<float>(b) + 0.5f) / static_cast<float>(bars);
				terrain.add_box(tile_center + Vector3(pk_x, 0.045f, bz), Vector3(0.32f, 0.008f, 0.055f), paint_white, 9.0f, 0.0f);
			}
			float light_x = dir_end * 0.46f;
			Color t_col = (!west_nbr) ? Color(0.18f, 0.96f, 0.36f) : Color(1.0f, 0.20f, 0.14f);
			for (int l = -2; l <= 2; l++) {
				buildings.add_box(tile_center + Vector3(light_x, 0.058f, static_cast<float>(l) * (rw_w * 0.21f)),
					Vector3(0.036f, 0.026f, 0.036f), t_col, 6.0f, 0.9f);
			}
			terrain.add_box(tile_center + Vector3(-dir_end * 0.24f, 0.045f, 0), Vector3(0.28f, 0.008f, 0.055f), paint_white, 9.0f, 0.0f);
		} else {
			terrain.add_box(tile_center + Vector3(0, 0.045f, 0), Vector3(0.68f, 0.008f, 0.060f), paint_white, 9.0f, 0.0f);
			if (aiming_mark) {
				terrain.add_box(tile_center + Vector3(0, 0.045f, -rw_w * 0.22f), Vector3(0.56f, 0.008f, 0.11f), paint_white, 9.0f, 0.0f);
				terrain.add_box(tile_center + Vector3(0, 0.045f,  rw_w * 0.22f), Vector3(0.56f, 0.008f, 0.11f), paint_white, 9.0f, 0.0f);
			}
			if (rubber_skids) {
				terrain.add_box(tile_center + Vector3(0, 0.0445f, -rw_w * 0.12f), Vector3(0.80f, 0.006f, 0.08f), Color(0.09f, 0.09f, 0.11f), 6.0f, 0.0f);
				terrain.add_box(tile_center + Vector3(0, 0.0445f,  rw_w * 0.12f), Vector3(0.80f, 0.006f, 0.08f), Color(0.09f, 0.09f, 0.11f), 6.0f, 0.0f);
			}
		}
		// Warm runway edge lamps
		for (int s = -1; s <= 1; s += 2) {
			buildings.add_box(tile_center + Vector3(-0.30f, 0.055f, static_cast<float>(s) * lamp_z), Vector3(0.032f, 0.024f, 0.032f), Color(1.0f, 0.92f, 0.62f), 6.0f, 0.9f);
			buildings.add_box(tile_center + Vector3( 0.30f, 0.055f, static_cast<float>(s) * lamp_z), Vector3(0.032f, 0.024f, 0.032f), Color(1.0f, 0.92f, 0.62f), 6.0f, 0.9f);
		}
		add_fence(fence_ne, fence_sw, fence_nw, fence_se);
	};

	auto add_apron_taxi = [&](bool line_x, bool line_z, bool blue_edge, bool fence_ne, bool fence_sw, bool fence_nw, bool fence_se) {
		terrain.add_box(tile_center + Vector3(0, 0.020f, 0), Vector3(1.005f, 0.040f, 1.005f), concrete_apron, 5.0f, 0.0f);
		if (line_x) {
			terrain.add_box(tile_center + Vector3(0, 0.043f, 0), Vector3(0.96f, 0.007f, 0.042f), paint_yellow, 9.0f, 0.0f);
		}
		if (line_z) {
			terrain.add_box(tile_center + Vector3(0, 0.043f, 0), Vector3(0.042f, 0.007f, 0.96f), paint_yellow, 9.0f, 0.0f);
		}
		if (blue_edge || fence_ne || fence_sw || fence_nw || fence_se) {
			if (fence_ne) buildings.add_box(tile_center + Vector3(-0.42f, 0.054f, 0.0f), Vector3(0.03f, 0.022f, 0.03f), Color(0.24f, 0.72f, 1.0f), 6.0f, 0.9f);
			if (fence_sw) buildings.add_box(tile_center + Vector3( 0.42f, 0.054f, 0.0f), Vector3(0.03f, 0.022f, 0.03f), Color(0.24f, 0.72f, 1.0f), 6.0f, 0.9f);
			if (fence_nw) buildings.add_box(tile_center + Vector3(0.0f, 0.054f, -0.42f), Vector3(0.03f, 0.022f, 0.03f), Color(0.24f, 0.72f, 1.0f), 6.0f, 0.9f);
			if (fence_se) buildings.add_box(tile_center + Vector3(0.0f, 0.054f,  0.42f), Vector3(0.03f, 0.022f, 0.03f), Color(0.24f, 0.72f, 1.0f), 6.0f, 0.9f);
		}
		add_fence(fence_ne, fence_sw, fence_nw, fence_se);
	};

	auto add_stand_tile = [&](bool has_pier_ne) {
		terrain.add_box(tile_center + Vector3(0, 0.020f, 0), Vector3(1.005f, 0.040f, 1.005f), concrete_apron, 5.0f, 0.0f);
		// Parking yellow lead-in + stop bar + red clearance lines
		terrain.add_box(tile_center + Vector3(0, 0.043f, 0.14f), Vector3(0.040f, 0.007f, 0.68f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.043f, -0.18f), Vector3(0.26f, 0.007f, 0.040f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(-0.42f, 0.043f, 0.0f), Vector3(0.025f, 0.006f, 0.76f), paint_red, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3( 0.42f, 0.043f, 0.0f), Vector3(0.025f, 0.006f, 0.76f), paint_red, 9.0f, 0.0f);

		if (has_pier_ne) {
			buildings.add_box(tile_center + Vector3(-0.37f, 0.20f, 0), Vector3(0.22f, 0.16f, 0.98f), term_glass, 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(-0.37f, 0.29f, 0), Vector3(0.24f, 0.04f, 1.00f), own_col, 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.37f, 0.08f, -0.32f), Vector3(0.08f, 0.12f, 0.08f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.37f, 0.08f,  0.32f), Vector3(0.08f, 0.12f, 0.08f), arch_conc, 5.0f, 0.1f);
			add_jetway(0);
		} else {
			// Check adjacent neighbors for any terminal/pier to extend a passenger boarding bridge from
			static constexpr int kNDx[4] = {-1, 1, 0, 0};
			static constexpr int kNDz[4] = {0, 0, -1, 1};
			for (int i = 0; i < 4; i++) {
				const Godot3DTileData &nb = get_neighbor(kNDx[i], kNDz[i]);
				if (nb.tile_class == Godot3DTileClass::Station && nb.station_kind == Godot3DStationKind::Airport &&
				    IsAirportTerminalOrPier(nb.variant)) {
					add_jetway(i);
					break;
				}
			}
		}

		// Ground Support Equipment (yellow baggage tractor + cart tucked neatly near outer corner)
		buildings.add_box(tile_center + Vector3(0.32f, 0.075f, 0.34f), Vector3(0.11f, 0.065f, 0.07f), paint_yellow, 5.0f, 0.8f);
		buildings.add_box(tile_center + Vector3(0.22f, 0.070f, 0.36f), Vector3(0.09f, 0.055f, 0.06f), paint_white, 5.0f, 0.1f);
		buildings.add_box(tile_center + Vector3(-0.33f, 0.055f, 0.36f), Vector3(0.03f, 0.04f, 0.03f), radar_orange, 6.0f, 0.9f);
	};

	auto add_hangar = [&](bool small) {
		terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
		float w = small ? 0.66f : 0.86f;
		float d = small ? 0.62f : 0.80f;
		float h = small ? 0.34f : 0.46f;
		Vector3 center_h = tile_center + Vector3(0, 0.036f, -0.04f);
		// Main corrugated steel hangar hull + dark open SE doorway + stacked sliding door panels + pitched roof + safety bollards
		buildings.add_box(center_h + Vector3(0, h * 0.5f, 0), Vector3(w, h, d), Color(0.72f, 0.75f, 0.80f), 2.0f, 0.8f);
		buildings.add_box(center_h + Vector3(0, h * 0.42f, d * 0.50f + 0.01f), Vector3(w * 0.72f, h * 0.78f, 0.04f), Color(0.08f, 0.09f, 0.11f), 5.0f, 0.8f);
		buildings.add_box(center_h + Vector3(-w * 0.38f, h * 0.42f, d * 0.52f), Vector3(w * 0.14f, h * 0.78f, 0.03f), own_col, 5.0f, 0.8f);
		buildings.add_box(center_h + Vector3( w * 0.38f, h * 0.42f, d * 0.52f), Vector3(w * 0.14f, h * 0.78f, 0.03f), own_col, 5.0f, 0.8f);
		buildings.add_box(center_h + Vector3(0, h * 0.94f, 0), Vector3(w + 0.03f, 0.06f, d + 0.03f), own_col, 0.0f);
		buildings.add_pitched_roof(center_h + Vector3(0, h, 0), w + 0.04f, d + 0.04f, small ? 0.14f : 0.20f, true, Color(0.56f, 0.60f, 0.66f), 2.0f, 0.8f, &own_col, 0.0f);
		buildings.add_box(tile_center + Vector3(-w * 0.44f, 0.075f, 0.43f), Vector3(0.035f, 0.08f, 0.035f), paint_yellow, 5.0f, 0.8f);
		buildings.add_box(tile_center + Vector3( w * 0.44f, 0.075f, 0.43f), Vector3(0.035f, 0.08f, 0.035f), paint_yellow, 5.0f, 0.8f);
		if (!small) {
			// Side maintenance workshop annex
			buildings.add_box(center_h + Vector3(-0.46f, 0.14f, -0.05f), Vector3(0.08f, 0.22f, 0.46f), arch_conc, 5.0f, 0.1f);
		}
	};

	switch (agfx) {
		case 0: // APT_APRON
			add_apron_taxi(false, false, false, false, false, false, false);
			break;
		case 1: // APT_APRON_FENCE_NW
			add_apron_taxi(false, false, true, false, false, true, false);
			break;
		case 2: // APT_APRON_FENCE_SW
			add_apron_taxi(false, false, true, false, true, false, false);
			break;
		case 48: // APT_APRON_FENCE_NE
			add_apron_taxi(false, false, true, true, false, false, false);
			break;
		case 65: // APT_APRON_FENCE_SE
			add_apron_taxi(false, false, true, false, false, false, true);
			break;
		case 56: // APT_APRON_FENCE_NE_SW
			add_apron_taxi(false, false, true, true, true, false, false);
			break;
		case 62: // APT_APRON_FENCE_SE_SW
			add_apron_taxi(false, false, true, false, true, false, true);
			break;
		case 70: // APT_APRON_FENCE_NE_SE
			add_apron_taxi(false, false, true, true, false, false, true);
			break;

		case 4:  // APT_APRON_W
		case 5:  // APT_APRON_S
		case 10: // APT_APRON_E
		case 11: // APT_ARPON_N
			add_apron_taxi(agfx == 5 || agfx == 11, agfx == 4 || agfx == 10, false, false, false, false, false);
			break;
		case 12: // APT_APRON_HOR
			add_apron_taxi(true, false, false, false, false, false, false);
			break;
		case 13: // APT_APRON_N_FENCE_SW
			add_apron_taxi(true, false, true, false, true, false, false);
			break;
		case 6: // APT_APRON_VER_CROSSING_S
		case 7: // APT_APRON_HOR_CROSSING_W
		case 8: // APT_APRON_VER_CROSSING_N
		case 9: // APT_APRON_HOR_CROSSING_E
			add_apron_taxi(true, true, false, false, false, false, false);
			break;
		case 71: // APT_APRON_HALF_EAST
		case 72: { // APT_APRON_HALF_WEST
			float z_off = (agfx == 71) ? 0.25f : -0.25f;
			terrain.add_box(tile_center + Vector3(0, 0.020f, z_off), Vector3(1.005f, 0.040f, 0.50f), concrete_apron, 5.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(0, 0.042f, (agfx == 71) ? 0.02f : -0.02f), Vector3(0.98f, 0.007f, 0.036f), paint_yellow, 9.0f, 0.0f);
			break;
		}

		case 3:  // APT_STAND
		case 25: // APT_STAND_1
			add_stand_tile(false);
			break;
		case 26: // APT_STAND_PIER_NE
			add_stand_tile(true);
			break;

		case 14: // APT_RUNWAY_1
		case 17: // APT_RUNWAY_4
			add_runway_tile(false, false, true, false, false, false, false, false);
			break;
		case 15: // APT_RUNWAY_2
		case 16: // APT_RUNWAY_3
		case 46: // APT_RUNWAY_5
			add_runway_tile(false, false, false, (rnd % 2) == 0, false, false, false, false);
			break;
		case 50: // APT_RUNWAY_FENCE_NW
			add_runway_tile(false, false, false, false, false, false, true, false);
			break;
		case 18: // APT_RUNWAY_END_FENCE_SE
			add_runway_tile(true, false, false, false, false, false, false, true);
			break;
		case 45: // APT_RUNWAY_END
			add_runway_tile(true, false, false, false, false, false, false, false);
			break;
		case 49: // APT_RUNWAY_END_FENCE_NW
			add_runway_tile(true, false, false, false, false, false, true, false);
			break;
		case 57: // APT_RUNWAY_END_FENCE_NW_SW
			add_runway_tile(true, false, false, false, false, true, true, false);
			break;
		case 58: // APT_RUNWAY_END_FENCE_SE_SW
			add_runway_tile(true, false, false, false, false, true, false, true);
			break;
		case 59: // APT_RUNWAY_END_FENCE_NE_NW
			add_runway_tile(true, false, false, false, true, false, true, false);
			break;
		case 60: // APT_RUNWAY_END_FENCE_NE_SE
			add_runway_tile(true, false, false, false, true, false, false, true);
			break;
		case 40: // APT_RUNWAY_SMALL_NEAR_END
		case 42: // APT_RUNWAY_SMALL_FAR_END
			add_runway_tile(true, true, false, false, false, false, false, false);
			break;
		case 41: // APT_RUNWAY_SMALL_MIDDLE
			add_runway_tile(false, true, false, false, false, false, false, false);
			break;

		case 23: add_terminal_building(1); break; // APT_BUILDING_1
		case 19: add_terminal_building(2); break; // APT_BUILDING_2
		case 22: add_terminal_building(3); break; // APT_BUILDING_3

		case 21: // APT_ROUND_TERMINAL: iconic 360-degree circular rotunda + dome + 4 canopies
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.036f, 0), 0.45f, 0.45f, 0.06f, 12, arch_conc, 5.0f, 0.1f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.096f, 0), 0.41f, 0.43f, 0.28f, 12, Color(0.68f, 0.78f, 0.88f), 1.0f, 0.2f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.376f, 0), 0.46f, 0.44f, 0.05f, 12, own_col, 5.0f, 0.8f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.426f, 0), 0.32f, 0.12f, 0.11f, 12, Color(0.56f, 0.74f, 0.86f), 6.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.55f, 0), Vector3(0.05f, 0.04f, 0.05f), Color(0.96f, 0.86f, 0.40f), 6.0f, 0.9f);
			break;

		case 28: // APT_PIER: elevated glazed passenger corridor on columns
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.10f, -0.32f), Vector3(0.10f, 0.14f, 0.10f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.10f,  0.32f), Vector3(0.10f, 0.14f, 0.10f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.32f, 0.16f, 1.00f), Color(0.68f, 0.78f, 0.88f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.34f, 0), Vector3(0.36f, 0.04f, 1.00f), own_col, 2.0f, 0.8f);
			break;
		case 27: // APT_PIER_NW_NE: elevated L-corner concourse junction + center support
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.14f, 0.14f, 0.14f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.24f, -0.17f), Vector3(0.32f, 0.16f, 0.66f), Color(0.68f, 0.78f, 0.88f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(-0.17f, 0.24f, 0), Vector3(0.66f, 0.16f, 0.32f), Color(0.68f, 0.78f, 0.88f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.34f, -0.17f), Vector3(0.36f, 0.04f, 0.68f), own_col, 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.17f, 0.34f, 0), Vector3(0.68f, 0.04f, 0.36f), own_col, 2.0f, 0.8f);
			break;

		case 63: // APT_LOW_BUILDING_FENCE_N
		case 64: // APT_LOW_BUILDING_FENCE_NW
		case 69: // APT_LOW_BUILDING: Airport fire station / ground ops hall + fire truck
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(-0.04f, 0.15f, -0.06f), Vector3(0.76f, 0.22f, 0.60f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.04f, 0.27f, -0.06f), Vector3(0.80f, 0.04f, 0.64f), own_col, 2.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.18f, 0.11f, 0.25f), Vector3(0.18f, 0.14f, 0.03f), paint_red, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3( 0.10f, 0.11f, 0.25f), Vector3(0.18f, 0.14f, 0.03f), paint_red, 5.0f, 0.8f);
			// Parked yellow airport rescue/fire truck on apron
			buildings.add_box(tile_center + Vector3(0.18f, 0.08f, 0.38f), Vector3(0.18f, 0.08f, 0.09f), paint_yellow, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.18f, 0.13f, 0.38f), Vector3(0.04f, 0.025f, 0.04f), Color(0.25f, 0.65f, 1.0f), 6.0f, 0.9f);
			if (agfx == 63 || agfx == 64) add_fence(false, false, true, false);
			break;

		case 47: add_atc_tower(false); break; // APT_TOWER
		case 20: add_atc_tower(true);  break; // APT_TOWER_FENCE_SW

		case 24: add_hangar(false); break; // APT_DEPOT_SE
		case 43: add_hangar(true);  break; // APT_SMALL_DEPOT_SE

		case 33: // APT_SMALL_BUILDING_3: small airfield flight-club & fuel shed
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(0.94f, 0.036f, 0.94f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(-0.10f, 0.15f, 0), Vector3(0.56f, 0.22f, 0.56f), Color(0.76f, 0.48f, 0.36f), 0.0f, 0.15f);
			buildings.add_pitched_roof(tile_center + Vector3(-0.10f, 0.26f, 0), 0.60f, 0.60f, 0.16f, true, own_col, 2.0f, 0.5f);
			buildings.add_prism_cone(tile_center + Vector3(0.28f, 0.04f, 0.12f), 0.09f, 0.09f, 0.18f, 8, radar_orange, 5.0f, 0.8f);
			break;
		case 34: // APT_SMALL_BUILDING_2: country airfield tower cabin
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(0.94f, 0.036f, 0.94f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.56f, 0.36f, 0.56f), Color(0.84f, 0.80f, 0.72f), 0.0f, 0.4f);
			buildings.add_box(tile_center + Vector3(0, 0.48f, 0), Vector3(0.36f, 0.16f, 0.36f), Color(0.22f, 0.52f, 0.68f), 6.0f, 0.2f);
			buildings.add_pitched_roof(tile_center + Vector3(0, 0.56f, 0), 0.42f, 0.42f, 0.12f, true, own_col, 2.0f, 0.5f);
			buildings.add_box(tile_center + Vector3(0, 0.72f, 0), Vector3(0.03f, 0.04f, 0.03f), Color(1.0f, 0.20f, 0.14f), 6.0f, 0.9f);
			break;
		case 35: // APT_SMALL_BUILDING_1: country airfield brick passenger cottage
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(0.94f, 0.036f, 0.94f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.17f, 0), Vector3(0.72f, 0.26f, 0.58f), Color(0.78f, 0.52f, 0.40f), 0.0f, 0.15f);
			buildings.add_pitched_roof(tile_center + Vector3(0, 0.30f, 0), 0.76f, 0.64f, 0.18f, true, own_col, 2.0f, 0.2f);
			break;

		case 31: // APT_RADAR_GRASS_FENCE_SW
			add_radar_assembly(tile_center, 0.42f);
			add_fence(false, true, false, false);
			break;
		case 51: // APT_RADAR_FENCE_SW
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			add_radar_assembly(tile_center, 0.46f);
			add_fence(false, true, false, false);
			break;
		case 52: // APT_RADAR_FENCE_NE
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			add_radar_assembly(tile_center, 0.46f);
			add_fence(true, false, false, false);
			break;
		case 32: // APT_RADIO_TOWER_FENCE_NE: concrete transmitter hut + tall red/white mast
			buildings.add_box(tile_center + Vector3(0.18f, 0.08f, -0.18f), Vector3(0.32f, 0.16f, 0.32f), arch_conc, 5.0f, 0.1f);
			buildings.add_prism_cone(tile_center + Vector3(-0.08f, 0.0f, 0.08f), 0.10f, 0.06f, 0.45f, 4, paint_red, 5.0f, 0.8f);
			buildings.add_prism_cone(tile_center + Vector3(-0.08f, 0.45f, 0.08f), 0.06f, 0.03f, 0.42f, 4, paint_white, 5.0f, 0.8f);
			buildings.add_prism_cone(tile_center + Vector3(-0.08f, 0.87f, 0.08f), 0.03f, 0.01f, 0.38f, 4, paint_red, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(-0.08f, 1.27f, 0.08f), Vector3(0.04f, 0.045f, 0.04f), Color(1.0f, 0.20f, 0.14f), 6.0f, 0.9f);
			add_fence(true, false, false, false);
			break;

		case 29: // APT_EMPTY
			break;
		case 30: // APT_EMPTY_FENCE_NE
			add_fence(true, false, false, false);
			break;
		case 36: // APT_GRASS_FENCE_SW
			add_fence(false, true, false, false);
			break;
		case 37: // APT_GRASS_2
		case 38: // APT_GRASS_1
			// Subtle airfield distance marker board along edge of turf
			buildings.add_box(tile_center + Vector3(0, 0.05f, 0.38f), Vector3(0.18f, 0.08f, 0.03f), Color(0.12f, 0.12f, 0.14f), 5.0f, 0.8f);
			break;
		case 39: // APT_GRASS_FENCE_NE_FLAG
		case 73: // APT_GRASS_FENCE_NE_FLAG_2
			add_windsock(tile_center);
			add_fence(true, false, false, false);
			break;

		case 44: // APT_HELIPORT: downtown multistory heliport tower + cantilevered rooftop helipad
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.00f, 0.036f, 1.00f), concrete_apron, 5.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.34f, 0), Vector3(0.76f, 0.60f, 0.76f), Color(0.62f, 0.72f, 0.82f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.06f, 0), Vector3(0.84f, 0.08f, 0.84f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.64f, 0), Vector3(0.84f, 0.05f, 0.84f), own_col, 5.0f, 0.8f);
			add_helipad_pad(tile_center + Vector3(0, 0.665f, 0), 0.45f, true);
			buildings.add_box(tile_center + Vector3(-0.34f, 0.74f, -0.34f), Vector3(0.14f, 0.12f, 0.14f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.34f, 0.82f, -0.34f), Vector3(0.035f, 0.04f, 0.035f), Color(1.0f, 0.20f, 0.14f), 6.0f, 0.9f);
			break;

		case 53: // APT_HELIPAD_1
		case 55: // APT_HELIPAD_2
			add_helipad_pad(tile_center, 0.49f, false);
			break;
		case 54: // APT_HELIPAD_2_FENCE_NW
		case 68: // APT_HELIPAD_3_FENCE_NW
			add_helipad_pad(tile_center, 0.49f, false);
			add_fence(false, false, true, false);
			break;
		case 61: // APT_HELIPAD_2_FENCE_NE_SE
			add_helipad_pad(tile_center, 0.49f, false);
			add_fence(true, false, false, true);
			break;
		case 66: // APT_HELIPAD_3_FENCE_SE_SW
			add_helipad_pad(tile_center, 0.49f, false);
			add_fence(false, true, false, true);
			break;
		case 67: // APT_HELIPAD_3_FENCE_NW_SW
			add_helipad_pad(tile_center, 0.49f, false);
			add_fence(false, true, true, false);
			break;

		default: // NewGRF or extended airport tiles (agfx >= 74)
			if (td.dir == 1) add_hangar(false);
			else add_apron_taxi((rnd % 2) == 0, false, false, false, false, false, false);
			break;
	}
}
