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
	// Blend company color subtly with anodized titanium-slate so airports look architectural rather than toy cobalt blue
	Color own_col = RgbToColor(td.owner_rgb).lerp(Color(0.30f, 0.34f, 0.39f), 0.56f);
	uint32_t rnd = HashTileCoord(tx, ty, td.variant);
	uint8_t agfx = td.variant;

	float slab_var = 0.94f + static_cast<float>((rnd >> 4) % 13) * 0.01f;
	Color concrete_apron = ShadeCol(Color(0.39f, 0.40f, 0.43f), slab_var);
	Color concrete_light(0.47f, 0.48f, 0.51f);
	Color gravel_verge(0.42f, 0.41f, 0.37f);
	Color oil_stain(0.22f, 0.22f, 0.24f);
	Color dark_asphalt(0.24f, 0.25f, 0.28f);
	Color paint_black(0.11f, 0.11f, 0.13f);
	Color paint_white(0.86f, 0.86f, 0.84f);
	Color paint_yellow(0.88f, 0.72f, 0.18f);
	Color paint_amber(1.0f, 0.62f, 0.10f);
	Color paint_red(0.86f, 0.18f, 0.14f);
	Color steel_col(0.56f, 0.60f, 0.66f);
	Color dark_steel(0.26f, 0.28f, 0.32f);
	Color arch_conc(0.84f, 0.82f, 0.79f);
	Color term_glass(0.20f, 0.42f, 0.60f);
	Color radar_orange(0.92f, 0.36f, 0.11f);
	Color tire_col(0.12f, 0.12f, 0.14f);
	Color leaf_col(0.24f, 0.48f, 0.20f);
	Color bark_col(0.36f, 0.26f, 0.18f);
	Color solar_blue(0.12f, 0.20f, 0.38f);
	Color beacon_red(1.0f, 0.18f, 0.12f);
	Color lamp_warm(1.0f, 0.94f, 0.70f);
	Color lamp_green(0.16f, 0.98f, 0.38f);
	Color lamp_blue(0.20f, 0.68f, 1.0f);

	auto is_airport_tile = [](const Godot3DTileData &t) -> bool {
		return t.tile_class == Godot3DTileClass::Station && t.station_kind == Godot3DStationKind::Airport;
	};

	// Closed 6-face oriented beam so elevated jetways, canopies, trusses & catwalks never lack undersides.
	auto add_full_beam = [&](MeshData &md, const Vector3 &p0, const Vector3 &p1, float width, float thickness,
		const Color &col, float mat_id = 5.0f, float det = 0.8f) {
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

		Vector3 a0 = p0 - hs, b0 = p0 + hs, a1 = p1 - hs, b1 = p1 + hs;
		Vector3 a0t = a0 + hu, b0t = b0 + hu, a1t = a1 + hu, b1t = b1 + hu;

		md.add_quad_facing(a0t, b0t, b1t, a1t, up, col, Vector2(0, 0), Vector2(width, 0), Vector2(width, len), Vector2(0, len), mat_id, det);
		md.add_quad_facing(a0, a1, b1, b0, -up, ShadeCol(col, 0.72f), Vector2(0, 0), Vector2(0, len), Vector2(width, len), Vector2(width, 0), mat_id, det);
		md.add_quad_facing(a0, a0t, a1t, a1, -side, ShadeCol(col, 0.88f), Vector2(0, 0), Vector2(0, thickness), Vector2(len, thickness), Vector2(len, 0), mat_id, det);
		md.add_quad_facing(b0t, b0, b1, b1t, side, ShadeCol(col, 0.92f), Vector2(0, thickness), Vector2(0, 0), Vector2(len, 0), Vector2(len, thickness), mat_id, det);
		md.add_quad_facing(a0, b0, b0t, a0t, -dir, ShadeCol(col, 0.82f), Vector2(0, 0), Vector2(width, 0), Vector2(width, thickness), Vector2(0, thickness), mat_id, det);
		md.add_quad_facing(b1, a1, a1t, b1t, dir, ShadeCol(col, 0.82f), Vector2(0, 0), Vector2(width, 0), Vector2(width, thickness), Vector2(0, thickness), mat_id, det);
	};

	// Ground/edge light on dark stanchion base (never floating cubes!)
	auto add_edge_light = [&](const Vector3 &base, const Color &glow, float h = 0.022f, float sz = 0.030f) {
		buildings.add_box(base + Vector3(0, 0.008f, 0), Vector3(sz * 1.15f, 0.016f, sz * 1.15f), dark_steel, 5.0f, 0.8f);
		buildings.add_box(base + Vector3(0, 0.016f + h * 0.5f, 0), Vector3(sz, h, sz), glow, 6.0f, 0.9f);
	};

	// Chain-link perimeter fencing with concrete curb, vertical posts, horizontal rails & angled barbed outriggers
	auto add_fence = [&](bool f_ne, bool f_sw, bool f_nw, bool f_se) {
		Color post_col(0.46f, 0.50f, 0.55f);
		Color rail_col(0.68f, 0.72f, 0.77f);
		auto emit_edge = [&](const Vector3 &p0, const Vector3 &p1, const Vector3 &out_n) {
			// Concrete curb base strip
			add_full_beam(buildings, p0 + Vector3(0, 0.002f, 0), p1 + Vector3(0, 0.002f, 0), 0.024f, 0.018f, Color(0.56f, 0.56f, 0.54f), 5.0f, 0.1f);
			for (int k = 0; k <= 4; k++) {
				float f = static_cast<float>(k) / 4.0f;
				Vector3 p = p0.lerp(p1, f);
				buildings.add_box(p + Vector3(0, 0.072f, 0), Vector3(0.015f, 0.125f, 0.015f), post_col, 5.0f, 0.8f);
				// Outward angled top security arm
				if (k == 0 || k == 2 || k == 4) {
					add_full_beam(buildings, p + Vector3(0, 0.130f, 0), p + out_n * 0.028f + Vector3(0, 0.156f, 0), 0.008f, 0.008f, post_col, 5.0f, 0.8f);
				}
			}
			// Top, middle, lower tension rails + security wire along outriggers
			add_full_beam(buildings, p0 + Vector3(0, 0.125f, 0), p1 + Vector3(0, 0.125f, 0), 0.009f, 0.009f, rail_col, 5.0f, 0.8f);
			add_full_beam(buildings, p0 + Vector3(0, 0.072f, 0), p1 + Vector3(0, 0.072f, 0), 0.008f, 0.008f, rail_col, 5.0f, 0.8f);
			add_full_beam(buildings, p0 + Vector3(0, 0.032f, 0), p1 + Vector3(0, 0.032f, 0), 0.007f, 0.007f, rail_col, 5.0f, 0.8f);
			add_full_beam(buildings, p0 + out_n * 0.026f + Vector3(0, 0.152f, 0), p1 + out_n * 0.026f + Vector3(0, 0.152f, 0), 0.005f, 0.005f, rail_col, 5.0f, 0.8f);
		};
		if (f_ne) emit_edge(tile_center + Vector3(-0.47f, 0, -0.47f), tile_center + Vector3(-0.47f, 0,  0.47f), Vector3(-1, 0, 0));
		if (f_sw) emit_edge(tile_center + Vector3( 0.47f, 0, -0.47f), tile_center + Vector3( 0.47f, 0,  0.47f), Vector3( 1, 0, 0));
		if (f_nw) emit_edge(tile_center + Vector3(-0.47f, 0, -0.47f), tile_center + Vector3( 0.47f, 0, -0.47f), Vector3(0, 0, -1));
		if (f_se) emit_edge(tile_center + Vector3(-0.47f, 0,  0.47f), tile_center + Vector3( 0.47f, 0,  0.47f), Vector3(0, 0,  1));
	};

	// Crisp apron lamp post or tall twin-head apron floodlight mast for stands & perimeters
	auto add_apron_lamp = [&](const Vector3 &base, float h = 0.28f, bool flood_mast = false) {
		if (flood_mast) {
			buildings.add_box(base + Vector3(0, 0.018f, 0), Vector3(0.048f, 0.036f, 0.048f), arch_conc, 5.0f, 0.1f);
			buildings.add_prism_cone(base + Vector3(0, 0.036f, 0), 0.014f, 0.008f, h, 5, steel_col, 5.0f, 0.1f);
			buildings.add_box(base + Vector3(0, h + 0.038f, 0), Vector3(0.11f, 0.016f, 0.022f), dark_steel, 5.0f, 0.1f);
			for (float s : { -1.0f, 1.0f }) {
				buildings.add_box(base + Vector3(s * 0.036f, h + 0.034f, 0.014f), Vector3(0.032f, 0.020f, 0.024f), dark_steel, 5.0f, 0.1f);
				buildings.add_box(base + Vector3(s * 0.036f, h + 0.026f, 0.018f), Vector3(0.026f, 0.008f, 0.018f), lamp_warm, 6.0f, 0.85f);
			}
		} else {
			buildings.add_box(base + Vector3(0, h * 0.5f, 0), Vector3(0.014f, h, 0.014f), dark_steel, 5.0f, 0.1f);
			buildings.add_box(base + Vector3(0, h + 0.010f, 0), Vector3(0.056f, 0.016f, 0.036f), steel_col, 5.0f, 0.1f);
			buildings.add_box(base + Vector3(0, h, 0), Vector3(0.044f, 0.008f, 0.026f), lamp_warm, 6.0f, 0.85f);
		}
	};

	// Detailed parked passenger car oriented along X (along_x) or Z
	auto add_parked_car = [&](const Vector3 &base, bool along_x, const Color &body_col) {
		Vector3 sz_body = along_x ? Vector3(0.115f, 0.028f, 0.054f) : Vector3(0.054f, 0.028f, 0.115f);
		Vector3 sz_cab  = along_x ? Vector3(0.064f, 0.022f, 0.048f) : Vector3(0.048f, 0.022f, 0.064f);
		Vector3 sz_gl   = along_x ? Vector3(0.068f, 0.015f, 0.050f) : Vector3(0.050f, 0.015f, 0.068f);
		buildings.add_box(base + Vector3(0, 0.020f, 0), sz_body, body_col, 5.0f, 0.8f);
		buildings.add_box(base + Vector3(0, 0.042f, 0), sz_cab, ShadeCol(body_col, 0.96f), 5.0f, 0.8f);
		buildings.add_box(base + Vector3(0, 0.041f, 0), sz_gl, Color(0.16f, 0.28f, 0.40f), 6.0f, 0.2f);
		for (int a = -1; a <= 1; a += 2) {
			for (int b = -1; b <= 1; b += 2) {
				Vector3 wp = along_x ? Vector3(a * 0.036f, 0.010f, b * 0.024f) : Vector3(b * 0.024f, 0.010f, a * 0.036f);
				buildings.add_box(base + wp, Vector3(0.018f, 0.018f, 0.018f), tire_col, 5.0f, 0.8f);
			}
		}
	};

	// Small crisp planter bed + landscaping tree/shrub
	auto add_planter_tree = [&](const Vector3 &base, float scale, bool shrub_only) {
		buildings.add_box(base + Vector3(0, 0.018f, 0), Vector3(0.095f * scale, 0.036f, 0.095f * scale), arch_conc, 5.0f, 0.1f);
		buildings.add_box(base + Vector3(0, 0.037f, 0), Vector3(0.075f * scale, 0.006f, 0.075f * scale), Color(0.24f, 0.18f, 0.12f), 4.0f, 0.2f);
		if (shrub_only) {
			buildings.add_foliage_cluster(base + Vector3(0, 0.068f * scale, 0), 0.048f * scale, 0.038f * scale, 0.048f * scale, 8, leaf_col, 3.0f, 0.4f);
		} else {
			buildings.add_prism_cone(base + Vector3(0, 0.036f, 0), 0.013f * scale, 0.008f * scale, 0.095f * scale, 5, bark_col, 4.0f, 0.2f);
			buildings.add_foliage_cluster(base + Vector3(0, 0.145f * scale, 0), 0.068f * scale, 0.056f * scale, 0.068f * scale, 10, leaf_col, 3.0f, 0.4f);
		}
	};

	// Rooftop HVAC chiller bank with fan grilles + optional solar array
	auto add_rooftop_hvac = [&](const Vector3 &base, float w, float d) {
		buildings.add_box(base + Vector3(0, 0.025f, 0), Vector3(w, 0.050f, d), Color(0.68f, 0.71f, 0.76f), 5.0f, 0.8f);
		buildings.add_box(base + Vector3(-w * 0.24f, 0.052f, 0), Vector3(w * 0.34f, 0.008f, d * 0.65f), dark_steel, 5.0f, 0.8f);
		buildings.add_box(base + Vector3( w * 0.24f, 0.052f, 0), Vector3(w * 0.34f, 0.008f, d * 0.65f), dark_steel, 5.0f, 0.8f);
	};

	auto add_solar_array = [&](const Vector3 &base, int cols) {
		for (int i = 0; i < cols; i++) {
			float ox = (static_cast<float>(i) - static_cast<float>(cols - 1) * 0.5f) * 0.105f;
			buildings.add_box(base + Vector3(ox, 0.012f, 0), Vector3(0.088f, 0.012f, 0.14f), solar_blue, 6.0f, 0.2f);
			buildings.add_box(base + Vector3(ox, 0.006f, 0), Vector3(0.082f, 0.012f, 0.020f), steel_col, 5.0f, 0.8f);
		}
	};

	// Fuel farm horizontal cylindrical tank pair inside concrete containment bund wall + pipes
	auto add_fuel_farm = [&](const Vector3 &base, float scale) {
		float bw = 0.38f * scale, bd = 0.28f * scale;
		// Concrete containment bund floor + 4 perimeter walls
		buildings.add_box(base + Vector3(0, 0.010f, 0), Vector3(bw, 0.020f, bd), concrete_light, 5.0f, 0.1f);
		buildings.add_box(base + Vector3(0, 0.032f, -bd * 0.47f), Vector3(bw, 0.044f, 0.020f), arch_conc, 5.0f, 0.1f);
		buildings.add_box(base + Vector3(0, 0.032f,  bd * 0.47f), Vector3(bw, 0.044f, 0.020f), arch_conc, 5.0f, 0.1f);
		buildings.add_box(base + Vector3(-bw * 0.48f, 0.032f, 0), Vector3(0.020f, 0.044f, bd), arch_conc, 5.0f, 0.1f);
		buildings.add_box(base + Vector3( bw * 0.48f, 0.032f, 0), Vector3(0.020f, 0.044f, bd), arch_conc, 5.0f, 0.1f);
		// Twin white/amber-striped horizontal Jet-A fuel tanks on steel saddles
		for (int t = 0; t < 2; t++) {
			float oz = (t == 0 ? -0.062f : 0.062f) * scale;
			buildings.add_box(base + Vector3(-0.085f * scale, 0.042f, oz), Vector3(0.024f * scale, 0.044f, 0.072f * scale), dark_steel, 5.0f, 0.8f);
			buildings.add_box(base + Vector3( 0.085f * scale, 0.042f, oz), Vector3(0.024f * scale, 0.044f, 0.072f * scale), dark_steel, 5.0f, 0.8f);
			buildings.add_cylinder_h(
				base + Vector3(-0.135f * scale, 0.095f * scale, oz),
				base + Vector3( 0.135f * scale, 0.095f * scale, oz),
				0.048f * scale, 12, paint_white, 5.0f, 0.8f);
			buildings.add_cylinder_h(
				base + Vector3(-0.015f * scale, 0.095f * scale, oz),
				base + Vector3( 0.015f * scale, 0.095f * scale, oz),
				0.050f * scale, 12, radar_orange, 5.0f, 0.8f);
			// Top inspection hatch + yellow manifold pipe
			buildings.add_box(base + Vector3(0.06f * scale, 0.145f * scale, oz), Vector3(0.028f * scale, 0.016f, 0.028f * scale), steel_col, 5.0f, 0.8f);
		}
		buildings.add_cylinder_h(
			base + Vector3(0.140f * scale, 0.062f * scale, -0.065f * scale),
			base + Vector3(0.140f * scale, 0.062f * scale,  0.065f * scale),
			0.011f * scale, 8, paint_yellow, 5.0f, 0.8f);
	};

	// Helipad with double aiming rings, crisp "H", safety perimeter curb & 8 glowing green approach beacons
	auto add_helipad_pad = [&](const Vector3 &pad_base, float half_sz, bool rooftop) {
		Color pad_col = rooftop ? Color(0.28f, 0.30f, 0.34f) : concrete_apron;
		buildings.add_box(pad_base + Vector3(0, 0.022f, 0), Vector3(half_sz * 2.0f, 0.044f, half_sz * 2.0f), pad_col, 5.0f, 0.1f);
		float y_mark = pad_base.y + 0.047f;
		// Yellow outer safety border strips
		float bo = half_sz * 0.94f;
		float bw = half_sz * 1.92f;
		terrain.add_box(Vector3(pad_base.x, y_mark, pad_base.z - bo), Vector3(bw, 0.006f, 0.022f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x, y_mark, pad_base.z + bo), Vector3(bw, 0.006f, 0.022f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x - bo, y_mark, pad_base.z), Vector3(0.022f, 0.006f, bw), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x + bo, y_mark, pad_base.z), Vector3(0.022f, 0.006f, bw), paint_yellow, 9.0f, 0.0f);
		// Touchdown yellow outer circle + crisp white inner circle (16 segments each)
		float ring_r = half_sz * 0.70f;
		float inner_r = half_sz * 0.56f;
		for (int s = 0; s < 16; s++) {
			float a0 = (2.0f * kPi * static_cast<float>(s)) / 16.0f;
			float a1 = (2.0f * kPi * static_cast<float>(s + 1)) / 16.0f;
			terrain.add_beam(
				Vector3(pad_base.x + std::cos(a0) * ring_r, y_mark, pad_base.z + std::sin(a0) * ring_r),
				Vector3(pad_base.x + std::cos(a1) * ring_r, y_mark, pad_base.z + std::sin(a1) * ring_r),
				0.032f, 0.006f, paint_yellow, 9.0f, 0.0f);
			if ((s % 2) == 0) {
				terrain.add_beam(
					Vector3(pad_base.x + std::cos(a0) * inner_r, y_mark + 0.001f, pad_base.z + std::sin(a0) * inner_r),
					Vector3(pad_base.x + std::cos(a1) * inner_r, y_mark + 0.001f, pad_base.z + std::sin(a1) * inner_r),
					0.018f, 0.006f, paint_white, 9.0f, 0.0f);
			}
		}
		// High-contrast dark pad + bold white "H" in center
		float hh = half_sz * 0.35f;
		float hw = half_sz * 0.24f;
		terrain.add_box(Vector3(pad_base.x - hw, y_mark + 0.003f, pad_base.z), Vector3(0.052f, 0.007f, hh * 2.0f), paint_white, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x + hw, y_mark + 0.003f, pad_base.z), Vector3(0.052f, 0.007f, hh * 2.0f), paint_white, 9.0f, 0.0f);
		terrain.add_box(Vector3(pad_base.x,      y_mark + 0.003f, pad_base.z), Vector3(hw * 2.0f, 0.007f, 0.052f), paint_white, 9.0f, 0.0f);
		// 8 glowing green perimeter approach lights (4 corners + 4 midpoints)
		float lo = half_sz * 0.86f;
		for (int i = 0; i < 8; i++) {
			float ang = (2.0f * kPi * static_cast<float>(i)) / 8.0f + kPi * 0.125f;
			Vector3 lp(pad_base.x + std::clamp(std::cos(ang) * lo * 1.15f, -lo, lo), y_mark, pad_base.z + std::clamp(std::sin(ang) * lo * 1.15f, -lo, lo));
			add_edge_light(lp, lamp_green, 0.020f, 0.028f);
		}
		if (!rooftop) {
			// Compact red fire-suppression cabinet at corner
			buildings.add_box(Vector3(pad_base.x - half_sz * 0.82f, pad_base.y + 0.072f, pad_base.z + half_sz * 0.82f),
				Vector3(0.052f, 0.056f, 0.036f), paint_red, 5.0f, 0.8f);
		}
	};

	// ASR surveillance radar on X-braced lattice tower with catwalk, curved orange/white parabolic mesh dish & IFF bar
	auto add_radar_assembly = [&](const Vector3 &base, float tower_h) {
		// Concrete base + equipment shelter hut with door & AC unit
		buildings.add_box(base + Vector3(0, 0.06f, 0), Vector3(0.46f, 0.12f, 0.44f), Color(0.68f, 0.67f, 0.64f), 5.0f, 0.1f);
		buildings.add_box(base + Vector3(-0.10f, 0.16f, -0.10f), Vector3(0.22f, 0.10f, 0.20f), arch_conc, 5.0f, 0.1f);
		buildings.add_box(base + Vector3(-0.10f, 0.15f,  0.005f), Vector3(0.06f, 0.07f, 0.015f), dark_steel, 5.0f, 0.8f);
		// 4 tapered lattice legs + cross-bracing X-struts
		float b_off = 0.095f, t_off = 0.052f;
		float y0 = 0.12f, y1 = 0.12f + tower_h;
		for (int sx = -1; sx <= 1; sx += 2) {
			for (int sz = -1; sz <= 1; sz += 2) {
				Vector3 lb = base + Vector3(sx * b_off, y0, sz * b_off);
				Vector3 lt = base + Vector3(sx * t_off, y1, sz * t_off);
				add_full_beam(buildings, lb, lt, 0.018f, 0.018f, Color(0.76f, 0.78f, 0.82f), 5.0f, 0.8f);
			}
		}
		// Horizontal & diagonal lattice girts (2 tiers)
		for (int tier = 0; tier < 2; tier++) {
			float f0 = static_cast<float>(tier) * 0.5f;
			float f1 = f0 + 0.5f;
			float ya = y0 + tower_h * f0, yb = y0 + tower_h * f1;
			float oa = b_off + (t_off - b_off) * f0, ob = b_off + (t_off - b_off) * f1;
			for (int s = -1; s <= 1; s += 2) {
				add_full_beam(buildings, base + Vector3(-oa, ya, s * oa), base + Vector3( ob, yb, s * ob), 0.010f, 0.010f, steel_col, 5.0f, 0.8f);
				add_full_beam(buildings, base + Vector3( oa, ya, s * oa), base + Vector3(-ob, yb, s * ob), 0.010f, 0.010f, steel_col, 5.0f, 0.8f);
				add_full_beam(buildings, base + Vector3(s * oa, ya, -oa), base + Vector3(s * ob, yb,  ob), 0.010f, 0.010f, steel_col, 5.0f, 0.8f);
				add_full_beam(buildings, base + Vector3(s * oa, ya,  oa), base + Vector3(s * ob, yb, -ob), 0.010f, 0.010f, steel_col, 5.0f, 0.8f);
			}
		}
		// Maintenance catwalk platform + safety railing ring
		Vector3 head = base + Vector3(0, y1, 0);
		buildings.add_box(head, Vector3(0.22f, 0.022f, 0.22f), steel_col, 5.0f, 0.8f);
		for (int s = -1; s <= 1; s += 2) {
			add_full_beam(buildings, head + Vector3(-0.105f, 0.055f, s * 0.105f), head + Vector3(0.105f, 0.055f, s * 0.105f), 0.008f, 0.008f, paint_yellow, 5.0f, 0.8f);
			add_full_beam(buildings, head + Vector3(s * 0.105f, 0.055f, -0.105f), head + Vector3(s * 0.105f, 0.055f, 0.105f), 0.008f, 0.008f, paint_yellow, 5.0f, 0.8f);
		}
		// Turntable pedestal + curved multi-segment parabolic radar dish + feed horn + secondary IFF bar
		buildings.add_prism_cone(head + Vector3(0, 0.011f, 0), 0.058f, 0.048f, 0.075f, 8, dark_steel, 5.0f, 0.8f);
		Vector3 dish_c = head + Vector3(0, 0.165f, 0.0f);
		buildings.add_box(dish_c, Vector3(0.22f, 0.145f, 0.036f), radar_orange, 5.0f, 0.8f);
		buildings.add_box(dish_c + Vector3(0, 0, 0.018f), Vector3(0.18f, 0.115f, 0.016f), paint_white, 5.0f, 0.8f);
		for (float s : { -1.0f, 1.0f }) {
			add_full_beam(buildings, dish_c + Vector3(s * 0.105f, 0, 0.005f), dish_c + Vector3(s * 0.225f, 0, 0.058f), 0.028f, 0.135f, radar_orange, 5.0f, 0.8f);
			add_full_beam(buildings, dish_c + Vector3(s * 0.095f, 0, 0.022f), dish_c + Vector3(s * 0.205f, 0, 0.068f), 0.020f, 0.105f, paint_white, 5.0f, 0.8f);
		}
		// Feed horn boom arm + glowing feed tip + top IFF secondary bar + red beacon
		add_full_beam(buildings, dish_c + Vector3(0, -0.045f, 0.015f), dish_c + Vector3(0, 0.010f, 0.165f), 0.016f, 0.016f, steel_col, 5.0f, 0.8f);
		buildings.add_box(dish_c + Vector3(0, 0.015f, 0.168f), Vector3(0.032f, 0.026f, 0.022f), dark_steel, 5.0f, 0.8f);
		buildings.add_box(dish_c + Vector3(0, 0.105f, 0.008f), Vector3(0.32f, 0.026f, 0.024f), paint_white, 5.0f, 0.8f);
		buildings.add_box(dish_c + Vector3(0, 0.135f, 0), Vector3(0.034f, 0.034f, 0.034f), beacon_red, 6.0f, 0.9f);
	};

	// Windsock mast + segmented ground circle + 5-band tapered alternating orange/white sock with breeze droop
	auto add_windsock = [&](const Vector3 &base) {
		for (int s = 0; s < 12; s++) {
			float a0 = (2.0f * kPi * static_cast<float>(s)) / 12.0f;
			float a1 = (2.0f * kPi * static_cast<float>(s + 0.65f)) / 12.0f;
			Color seg_col = ((s % 2) == 0) ? paint_white : radar_orange;
			terrain.add_beam(base + Vector3(std::cos(a0) * 0.25f, 0.012f, std::sin(a0) * 0.25f),
				base + Vector3(std::cos(a1) * 0.25f, 0.012f, std::sin(a1) * 0.25f), 0.042f, 0.009f, seg_col, 9.0f, 0.0f);
		}
		buildings.add_box(base + Vector3(0, 0.022f, 0), Vector3(0.095f, 0.044f, 0.095f), arch_conc, 5.0f, 0.1f);
		// Alternating white/orange banded mast
		buildings.add_prism_cone(base + Vector3(0, 0.04f, 0), 0.024f, 0.020f, 0.16f, 6, paint_white, 5.0f, 0.8f);
		buildings.add_prism_cone(base + Vector3(0, 0.20f, 0), 0.020f, 0.017f, 0.16f, 6, radar_orange, 5.0f, 0.8f);
		buildings.add_prism_cone(base + Vector3(0, 0.36f, 0), 0.017f, 0.014f, 0.18f, 6, paint_white, 5.0f, 0.8f);
		buildings.add_box(base + Vector3(0, 0.56f, 0), Vector3(0.028f, 0.028f, 0.028f), beacon_red, 6.0f, 0.9f);
		// Swivel ring + 5-segment tapered fabric windsock
		Vector3 dir(0.86f, 0.0f, 0.50f);
		Vector3 s_p0 = base + Vector3(0.025f, 0.50f, 0.014f);
		for (int b = 0; b < 5; b++) {
			float f0 = static_cast<float>(b) * 0.068f;
			float f1 = f0 + 0.068f;
			float droop0 = f0 * f0 * 0.55f;
			float droop1 = f1 * f1 * 0.55f;
			float w0 = 0.062f - static_cast<float>(b) * 0.0085f;
			Color sc = ((b % 2) == 0) ? radar_orange : paint_white;
			add_full_beam(buildings,
				s_p0 + dir * f0 + Vector3(0, -droop0, 0),
				s_p0 + dir * f1 + Vector3(0, -droop1, 0),
				w0, w0 * 0.92f, sc, 5.0f, 0.8f);
		}
	};

	// Detailed passenger boarding jetway with rotunda pivot, corrugated bellows, glass window strip, wheeled bogie & docking cab
	auto add_jetway = [&](int dir_idx) {
		// dir_idx: 0=-X(NE), 1=+X(SW), 2=-Z(NW), 3=+Z(SE)
		static constexpr float kDx[4] = {-1.0f, 1.0f, 0.0f, 0.0f};
		static constexpr float kDz[4] = {0.0f, 0.0f, -1.0f, 1.0f};
		Vector3 d(kDx[dir_idx], 0.0f, kDz[dir_idx]);
		Vector3 bridge_start = tile_center + d * 0.49f + Vector3(0, 0.21f, 0);
		Vector3 bridge_end   = tile_center + d * 0.22f + Vector3(0, 0.195f, 0);
		Vector3 perp(-d.z, 0.0f, d.x);

		// Terminal-side rotunda pivot turret + support column
		buildings.add_prism_cone(tile_center + d * 0.47f + Vector3(0, 0.16f, 0), 0.072f, 0.072f, 0.145f, 10, arch_conc, 5.0f, 0.1f);
		buildings.add_prism_cone(tile_center + d * 0.47f + Vector3(0, 0.04f, 0), 0.032f, 0.032f, 0.12f, 6, steel_col, 5.0f, 0.8f);

		// Closed main tunnel cabin + upper window glazing strip + corrugated rubber bellows expansion rings
		add_full_beam(buildings, bridge_start, bridge_end, 0.122f, 0.112f, Color(0.86f, 0.88f, 0.91f), 5.0f, 0.8f);
		add_full_beam(buildings, bridge_start + Vector3(0, 0.032f, 0), bridge_end + Vector3(0, 0.032f, 0), 0.128f, 0.044f, term_glass, 6.0f, 0.2f);
		add_full_beam(buildings, bridge_start + Vector3(0, 0.112f, 0), bridge_end + Vector3(0, 0.112f, 0), 0.126f, 0.014f, own_col, 5.0f, 0.8f);
		for (int b = 1; b <= 2; b++) {
			Vector3 bp = bridge_start.lerp(bridge_end, static_cast<float>(b) * 0.33f);
			Vector3 bsz = (std::abs(d.x) > 0.5f) ? Vector3(0.022f, 0.124f, 0.132f) : Vector3(0.132f, 0.124f, 0.022f);
			buildings.add_box(bp + Vector3(0, 0.056f, 0), bsz, dark_steel, 5.0f, 0.8f);
		}
		// Aircraft-side docking cab + dark accordion bumper canopy
		Vector3 cab_sz = (std::abs(d.x) > 0.5f) ? Vector3(0.082f, 0.134f, 0.140f) : Vector3(0.140f, 0.134f, 0.082f);
		buildings.add_box(bridge_end - d * 0.018f + Vector3(0, 0.058f, 0), cab_sz, tire_col, 5.0f, 0.8f);

		// Wheeled steerable bogie leg (yellow bumper, dual rubber wheels, hydraulic jack column)
		Vector3 leg_pos = bridge_end + d * 0.04f;
		buildings.add_box(leg_pos + Vector3(0, -0.088f, 0), Vector3(0.030f, 0.175f, 0.030f), steel_col, 5.0f, 0.8f);
		buildings.add_box(leg_pos + Vector3(0, -0.140f, 0), Vector3(0.086f, 0.022f, 0.086f), paint_yellow, 5.0f, 0.8f);
		for (float s : { -1.0f, 1.0f }) {
			buildings.add_cylinder_h(
				leg_pos + perp * (s * 0.038f) - d * 0.016f + Vector3(0, -0.145f, 0),
				leg_pos + perp * (s * 0.038f) + d * 0.016f + Vector3(0, -0.145f, 0),
				0.022f, 8, tire_col, 5.0f, 0.8f);
		}
		// Tiny yellow underside warning beacon
		buildings.add_box(leg_pos + Vector3(0, -0.008f, 0), Vector3(0.022f, 0.018f, 0.022f), paint_amber, 6.0f, 0.9f);
	};

	// Terminal frontage props (entrance canopy, planters, lamp posts, parking bays & varied cars) on open non-airport sides
	auto add_landside_frontage = [&](float plaza_half, int side_mask_override = -1) {
		static constexpr int kNDx[4] = {-1, 1, 0, 0};
		static constexpr int kNDz[4] = {0, 0, -1, 1};
		static const Color kCarCols[5] = {
			Color(0.84f, 0.18f, 0.16f),
			Color(0.18f, 0.42f, 0.78f),
			Color(0.86f, 0.88f, 0.90f),
			Color(0.24f, 0.26f, 0.30f),
			Color(0.88f, 0.68f, 0.16f),
		};
		for (int i = 0; i < 4; i++) {
			if (side_mask_override >= 0 && ((side_mask_override >> i) & 1) == 0) continue;
			const Godot3DTileData &nb = get_neighbor(kNDx[i], kNDz[i]);
			if (is_airport_tile(nb) && (IsAirportTerminalOrPier(nb.variant) || nb.variant == 26)) continue;
			bool open_non_airport = !is_airport_tile(nb);
			Vector3 d(static_cast<float>(kNDx[i]), 0.0f, static_cast<float>(kNDz[i]));
			Vector3 perp(-d.z, 0.0f, d.x);
			bool along_x = (std::abs(d.z) > 0.5f);

			if (open_non_airport) {
				// Cantilevered glass-and-steel entrance canopy projecting outward from terminal wall
				Vector3 c_base = tile_center + d * (plaza_half + 0.042f) + Vector3(0, 0.165f, 0);
				Vector3 c_sz = along_x ? Vector3(0.32f, 0.018f, 0.105f) : Vector3(0.105f, 0.018f, 0.32f);
				buildings.add_box(c_base, c_sz, own_col, 5.0f, 0.1f);
				buildings.add_box(c_base + Vector3(0, -0.012f, 0), along_x ? Vector3(0.28f, 0.008f, 0.084f) : Vector3(0.084f, 0.008f, 0.28f), lamp_warm, 6.0f, 0.85f);
				for (float s : { -1.0f, 1.0f }) {
					add_full_beam(buildings,
						tile_center + d * plaza_half + perp * (s * 0.12f) + Vector3(0, 0.245f, 0),
						c_base + d * 0.036f + perp * (s * 0.12f) + Vector3(0, 0.008f, 0),
						0.008f, 0.008f, steel_col, 5.0f, 0.1f);
				}
				// Curbside drop-off safety bollards + glazed taxi-rank / bus shelter bench
				for (int b = -1; b <= 1; b += 2) {
					buildings.add_box(tile_center + d * 0.41f + perp * (static_cast<float>(b) * 0.20f) + Vector3(0, 0.056f, 0),
						Vector3(0.014f, 0.040f, 0.014f), paint_yellow, 5.0f, 0.1f);
				}
				if (((rnd >> 1) + i) % 2 == 0) {
					Vector3 sh = tile_center + d * 0.425f + perp * -0.24f + Vector3(0, 0.036f, 0);
					buildings.add_box(sh + Vector3(0, 0.046f, 0), along_x ? Vector3(0.11f, 0.008f, 0.046f) : Vector3(0.046f, 0.008f, 0.11f), steel_col, 5.0f, 0.1f);
					buildings.add_box(sh + Vector3(0, 0.022f, 0), along_x ? Vector3(0.09f, 0.038f, 0.008f) : Vector3(0.008f, 0.038f, 0.09f), term_glass, 6.0f, 0.2f);
				}
			}

			// Landscaping planters at outer flanking corners
			add_planter_tree(tile_center + d * 0.42f + perp * -0.36f + Vector3(0, 0.036f, 0), 0.84f, ((rnd + i) % 2) == 0);
			add_planter_tree(tile_center + d * 0.42f + perp *  0.36f + Vector3(0, 0.036f, 0), 0.80f, true);

			if (open_non_airport) {
				// Curbside painted parking bays + parked car + warm lamp post
				terrain.add_box(tile_center + d * 0.455f + Vector3(0, 0.039f, 0),
					along_x ? Vector3(0.56f, 0.005f, 0.018f) : Vector3(0.018f, 0.005f, 0.56f), paint_white, 9.0f, 0.0f);
				add_parked_car(tile_center + d * 0.435f + perp * 0.16f + Vector3(0, 0.036f, 0), along_x, kCarCols[(rnd + i) % 5]);
				if (((rnd >> 2) + i) % 2 == 0) {
					add_parked_car(tile_center + d * 0.435f + perp * -0.16f + Vector3(0, 0.036f, 0), along_x, kCarCols[(rnd + i + 2) % 5]);
				}
				add_apron_lamp(tile_center + d * 0.445f + perp * 0.27f + Vector3(0, 0.036f, 0), 0.23f);
			}
		}
	};

	auto add_terminal_building = [&](int kind) {
		terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
		// Check adjacent terminals/piers so connected wings fuse cleanly while outer edges show crisp plazas/curbs
		bool con_w = IsAirportTerminalOrPier(get_neighbor(-1, 0).variant) && is_airport_tile(get_neighbor(-1, 0));
		bool con_e = IsAirportTerminalOrPier(get_neighbor( 1, 0).variant) && is_airport_tile(get_neighbor( 1, 0));
		bool con_n = IsAirportTerminalOrPier(get_neighbor( 0,-1).variant) && is_airport_tile(get_neighbor( 0,-1));
		bool con_s = IsAirportTerminalOrPier(get_neighbor( 0, 1).variant) && is_airport_tile(get_neighbor( 0, 1));
		float x0 = con_w ? -0.50f : -0.37f, x1 = con_e ? 0.50f : 0.37f;
		float z0 = con_n ? -0.50f : -0.37f, z1 = con_s ? 0.50f : 0.37f;
		float bw = x1 - x0, bd = z1 - z0;
		Vector3 bc = tile_center + Vector3((x0 + x1) * 0.5f, 0.0f, (z0 + z1) * 0.5f);

		if (kind == 1) { // APT_BUILDING_1: Check-in concourse + curtain-wall mullions + glazed vault + solar panels
			buildings.add_box(bc + Vector3(0, 0.21f, 0), Vector3(bw, 0.34f, bd), Color(0.76f, 0.83f, 0.90f), 1.0f, 0.2f);
			buildings.add_box(bc + Vector3(0, 0.056f, 0), Vector3(bw + 0.04f, 0.072f, bd + 0.04f), arch_conc, 5.0f, 0.1f);
			// Vertical structural aluminum curtain-wall fins along facade
			for (int m = -2; m <= 2; m++) {
				float f = static_cast<float>(m) * 0.22f;
				buildings.add_box(bc + Vector3(f * bw, 0.21f, -bd * 0.50f), Vector3(0.020f, 0.34f, 0.022f), steel_col, 5.0f, 0.8f);
				buildings.add_box(bc + Vector3(f * bw, 0.21f,  bd * 0.50f), Vector3(0.020f, 0.34f, 0.022f), steel_col, 5.0f, 0.8f);
			}
			// Parapet fascia cornice + glazed vault skylight + rooftop HVAC + solar array
			buildings.add_box(bc + Vector3(0, 0.405f, 0), Vector3(bw + 0.05f, 0.050f, bd + 0.05f), own_col, 5.0f, 0.1f);
			buildings.add_pitched_roof(bc + Vector3(0, 0.430f, 0), bw * 0.84f, bd * 0.78f, 0.13f, true, Color(0.32f, 0.40f, 0.50f), 2.0f, 0.8f);
			buildings.add_box(bc + Vector3(0, 0.495f, 0), Vector3(bw * 0.64f, 0.048f, bd * 0.26f), Color(0.20f, 0.36f, 0.50f), 6.0f, 0.2f);
			add_rooftop_hvac(bc + Vector3(bw * 0.24f, 0.430f, bd * 0.28f), 0.18f, 0.14f);
			add_solar_array(bc + Vector3(-bw * 0.20f, 0.430f, -bd * 0.26f), 3);
		} else if (kind == 2) { // APT_BUILDING_2: Grand Main Terminal Atrium + clerestory lantern + mast
			buildings.add_box(bc + Vector3(0, 0.27f, 0), Vector3(bw, 0.46f, bd), Color(0.70f, 0.79f, 0.88f), 1.0f, 0.2f);
			buildings.add_box(bc + Vector3(0, 0.060f, 0), Vector3(bw + 0.05f, 0.080f, bd + 0.05f), arch_conc, 5.0f, 0.1f);
			for (int m = -2; m <= 2; m++) {
				float f = static_cast<float>(m) * 0.21f;
				buildings.add_box(bc + Vector3(f * bw, 0.27f, -bd * 0.50f), Vector3(0.024f, 0.46f, 0.026f), steel_col, 5.0f, 0.8f);
				buildings.add_box(bc + Vector3(f * bw, 0.27f,  bd * 0.50f), Vector3(0.024f, 0.46f, 0.026f), steel_col, 5.0f, 0.8f);
				buildings.add_box(bc + Vector3(-bw * 0.50f, 0.27f, f * bd), Vector3(0.026f, 0.46f, 0.024f), steel_col, 5.0f, 0.8f);
				buildings.add_box(bc + Vector3( bw * 0.50f, 0.27f, f * bd), Vector3(0.026f, 0.46f, 0.024f), steel_col, 5.0f, 0.8f);
			}
			// Mid-floor spandrel band + company crown cornice
			buildings.add_box(bc + Vector3(0, 0.27f, 0), Vector3(bw + 0.03f, 0.030f, bd + 0.03f), steel_col, 5.0f, 0.8f);
			buildings.add_box(bc + Vector3(0, 0.525f, 0), Vector3(bw + 0.06f, 0.058f, bd + 0.06f), own_col, 5.0f, 0.1f);
			// Elevated glazed atrium lantern + ribbed pitched skylight roof + antenna mast + beacon
			buildings.add_box(bc + Vector3(0, 0.605f, 0), Vector3(bw * 0.68f, 0.105f, bd * 0.60f), Color(0.20f, 0.36f, 0.50f), 6.0f, 0.2f);
			buildings.add_pitched_roof(bc + Vector3(0, 0.658f, 0), bw * 0.74f, bd * 0.66f, 0.14f, true, Color(0.42f, 0.48f, 0.56f), 2.0f, 0.8f);
			add_rooftop_hvac(bc + Vector3(-bw * 0.28f, 0.554f, -bd * 0.28f), 0.16f, 0.13f);
			buildings.add_box(bc + Vector3(bw * 0.28f, 0.67f, bd * 0.24f), Vector3(0.016f, 0.24f, 0.016f), steel_col, 5.0f, 0.8f);
			buildings.add_box(bc + Vector3(bw * 0.28f, 0.80f, bd * 0.24f), Vector3(0.030f, 0.030f, 0.030f), beacon_red, 6.0f, 0.9f);
		} else { // APT_BUILDING_3: Gate Concourse Wing + roof skylight spine + HVAC + solar
			buildings.add_box(bc + Vector3(0, 0.195f, 0), Vector3(bw, 0.32f, bd), Color(0.74f, 0.81f, 0.88f), 1.0f, 0.2f);
			buildings.add_box(bc + Vector3(0, 0.052f, 0), Vector3(bw + 0.04f, 0.064f, bd + 0.04f), arch_conc, 5.0f, 0.1f);
			for (int m = -2; m <= 2; m++) {
				float f = static_cast<float>(m) * 0.22f;
				buildings.add_box(bc + Vector3(f * bw, 0.195f, -bd * 0.50f), Vector3(0.018f, 0.32f, 0.022f), steel_col, 5.0f, 0.8f);
				buildings.add_box(bc + Vector3(f * bw, 0.195f,  bd * 0.50f), Vector3(0.018f, 0.32f, 0.022f), steel_col, 5.0f, 0.8f);
			}
			buildings.add_box(bc + Vector3(0, 0.378f, 0), Vector3(bw + 0.05f, 0.048f, bd + 0.05f), own_col, 5.0f, 0.1f);
			buildings.add_box(bc + Vector3(0, 0.422f, 0), Vector3(bw * 0.72f, 0.045f, bd * 0.42f), Color(0.20f, 0.36f, 0.50f), 6.0f, 0.2f);
			add_rooftop_hvac(bc + Vector3(bw * 0.22f, 0.402f, -bd * 0.26f), 0.16f, 0.14f);
			add_solar_array(bc + Vector3(-bw * 0.22f, 0.402f, bd * 0.26f), 2);
		}
		add_landside_frontage(0.37f);
	};

	auto add_atc_tower = [&](bool fence_sw) {
		terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
		// Ground operations bunker + glass lobby door + parked service van
		buildings.add_box(tile_center + Vector3(-0.14f, 0.12f, 0.14f), Vector3(0.56f, 0.20f, 0.56f), arch_conc, 5.0f, 0.1f);
		buildings.add_box(tile_center + Vector3(-0.14f, 0.23f, 0.14f), Vector3(0.59f, 0.030f, 0.59f), own_col, 5.0f, 0.1f);
		buildings.add_box(tile_center + Vector3(-0.14f, 0.10f, 0.422f), Vector3(0.18f, 0.11f, 0.020f), term_glass, 6.0f, 0.2f);
		add_rooftop_hvac(tile_center + Vector3(-0.26f, 0.245f, 0.22f), 0.14f, 0.12f);
		add_parked_car(tile_center + Vector3(0.28f, 0.036f, 0.34f), true, Color(0.92f, 0.92f, 0.94f));

		// Multi-ribbed tapered concrete ATC shaft + stair-core pilaster fin + aviation warning collar
		Vector3 sh_base = tile_center + Vector3(0.08f, 0.04f, -0.06f);
		buildings.add_prism_cone(sh_base, 0.155f, 0.118f, 0.98f, 8, Color(0.84f, 0.84f, 0.82f), 5.0f, 0.1f);
		for (int f = 0; f < 4; f++) {
			float ang = (2.0f * kPi * static_cast<float>(f)) / 4.0f;
			Vector3 fin_off(std::cos(ang) * 0.132f, 0.48f, std::sin(ang) * 0.132f);
			buildings.add_box(sh_base + fin_off, Vector3(0.032f, 0.86f, 0.032f), steel_col, 5.0f, 0.8f);
		}
		buildings.add_prism_cone(sh_base + Vector3(0, 0.84f, 0), 0.130f, 0.130f, 0.065f, 8, radar_orange, 5.0f, 0.8f);

		// Cantilevered steel catwalk balcony + perimeter railing posts/rails
		Vector3 cab_base = sh_base + Vector3(0, 0.98f, 0);
		buildings.add_prism_cone(cab_base - Vector3(0, 0.04f, 0), 0.27f, 0.27f, 0.04f, 12, steel_col, 5.0f, 0.8f);
		for (int s = 0; s < 12; s++) {
			float a0 = (2.0f * kPi * static_cast<float>(s)) / 12.0f;
			float a1 = (2.0f * kPi * static_cast<float>(s + 1)) / 12.0f;
			Vector3 p0 = cab_base + Vector3(std::cos(a0) * 0.258f, 0.0f, std::sin(a0) * 0.258f);
			Vector3 p1 = cab_base + Vector3(std::cos(a1) * 0.258f, 0.0f, std::sin(a1) * 0.258f);
			buildings.add_box(p0 + Vector3(0, 0.032f, 0), Vector3(0.010f, 0.064f, 0.010f), dark_steel, 5.0f, 0.8f);
			add_full_beam(buildings, p0 + Vector3(0, 0.062f, 0), p1 + Vector3(0, 0.062f, 0), 0.008f, 0.008f, paint_white, 5.0f, 0.8f);
		}
		// 12-sided flared panoramic ATC glass cab + angled window mullions/struts
		buildings.add_prism_cone(cab_base, 0.175f, 0.255f, 0.20f, 12, Color(0.18f, 0.52f, 0.70f), 6.0f, 0.2f);
		for (int s = 0; s < 8; s++) {
			float a = (2.0f * kPi * static_cast<float>(s)) / 8.0f;
			add_full_beam(buildings,
				cab_base + Vector3(std::cos(a) * 0.178f, 0.0f, std::sin(a) * 0.178f),
				cab_base + Vector3(std::cos(a) * 0.258f, 0.20f, std::sin(a) * 0.258f),
				0.012f, 0.012f, dark_steel, 5.0f, 0.8f);
		}
		// Overhanging sun-visor roof + radome + rotating-style surface movement radar bar + VHF masts + beacon
		buildings.add_prism_cone(cab_base + Vector3(0, 0.20f, 0), 0.29f, 0.26f, 0.055f, 12, own_col, 5.0f, 0.1f);
		buildings.add_sphere_tank(cab_base + Vector3(0.07f, 0.305f, -0.05f), 0.065f, 0.060f, 0.065f, 10, paint_white, 5.0f, 0.8f);
		buildings.add_box(cab_base + Vector3(-0.08f, 0.29f, 0.05f), Vector3(0.036f, 0.075f, 0.036f), dark_steel, 5.0f, 0.8f);
		buildings.add_box(cab_base + Vector3(-0.08f, 0.34f, 0.05f), Vector3(0.18f, 0.026f, 0.026f), radar_orange, 5.0f, 0.8f);
		buildings.add_box(cab_base + Vector3(-0.14f, 0.36f, -0.08f), Vector3(0.012f, 0.22f, 0.012f), steel_col, 5.0f, 0.8f);
		buildings.add_box(cab_base + Vector3(0.07f, 0.382f, -0.05f), Vector3(0.036f, 0.040f, 0.036f), beacon_red, 6.0f, 0.9f);
		if (fence_sw) add_fence(false, true, false, false);
	};

	auto add_runway_tile = [&](bool is_end, bool small_strip, bool aiming_mark, bool rubber_skids, bool fence_ne, bool fence_sw, bool fence_nw, bool fence_se) {
		terrain.add_box(tile_center + Vector3(0, 0.016f, 0), Vector3(1.005f, 0.032f, 1.005f),
			small_strip ? Color(0.26f, 0.44f, 0.20f) : concrete_apron, small_strip ? 0.0f : 6.0f, 0.0f);
		// Concrete drainage kerb / gravel shoulder strips on full runway borders
		if (!small_strip) {
			terrain.add_box(tile_center + Vector3(0, 0.034f, -0.468f), Vector3(1.00f, 0.005f, 0.060f), gravel_verge, 6.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(0, 0.034f,  0.468f), Vector3(1.00f, 0.005f, 0.060f), gravel_verge, 6.0f, 0.0f);
		}
		float rw_w = small_strip ? 0.64f : 0.88f;
		float edge_z = small_strip ? 0.28f : 0.39f;
		float lamp_z = small_strip ? 0.34f : 0.445f;

		terrain.add_box(tile_center + Vector3(0, 0.025f, 0), Vector3(1.005f, 0.036f, rw_w), dark_asphalt, 6.0f, 0.0f);
		// Solid runway side edge lines
		terrain.add_box(tile_center + Vector3(0, 0.046f, -edge_z), Vector3(1.00f, 0.006f, 0.034f), paint_white, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.046f,  edge_z), Vector3(1.00f, 0.006f, 0.034f), paint_white, 9.0f, 0.0f);

		// Automatic yellow taxiway exit lead-off stub stopping cleanly at the outer white runway edge line
		bool apron_n = IsAirportApronOrStand(get_neighbor(0, -1));
		bool apron_s = IsAirportApronOrStand(get_neighbor(0,  1));
		float stub_inner = edge_z + 0.017f;
		float stub_len = std::max(0.50f - stub_inner, 0.0f);
		float stub_mid = (0.50f + stub_inner) * 0.5f;
		if (stub_len > 0.01f && !is_end) {
			if (apron_n) terrain.add_box(tile_center + Vector3(0, 0.039f, -stub_mid), Vector3(0.034f, 0.014f, stub_len), paint_yellow, 9.0f, 0.0f);
			if (apron_s) terrain.add_box(tile_center + Vector3(0, 0.039f,  stub_mid), Vector3(0.034f, 0.014f, stub_len), paint_yellow, 9.0f, 0.0f);
		}

		if (is_end) {
			bool west_nbr = IsAirportRunwayTile(get_neighbor(-1, 0));
			bool east_nbr = IsAirportRunwayTile(get_neighbor( 1, 0));
			float dir_end = (!west_nbr && east_nbr) ? -1.0f : (west_nbr && !east_nbr ? 1.0f : -1.0f);
			// Transverse threshold bar
			terrain.add_box(tile_center + Vector3(dir_end * 0.415f, 0.0465f, 0), Vector3(0.036f, 0.006f, rw_w * 0.88f), paint_white, 9.0f, 0.0f);
			// Crisp threshold piano keys (8 bars on full runway, 4 on small strip)
			float pk_x = dir_end * 0.24f;
			int bars = small_strip ? 4 : 8;
			float span = rw_w * 0.78f;
			for (int b = 0; b < bars; b++) {
				float bz = -span * 0.5f + span * (static_cast<float>(b) + 0.5f) / static_cast<float>(bars);
				terrain.add_box(tile_center + Vector3(pk_x, 0.0465f, bz), Vector3(0.24f, 0.006f, small_strip ? 0.052f : 0.040f), paint_white, 9.0f, 0.0f);
			}
			// Crisp painted opposing runway designation numerals ("09" at west end, "27" at east end)
			auto add_rw_digit = [&](float cx, float cz, float ux, float rx, char ch) {
				float dw = 0.078f, dh = 0.132f, st = 0.017f;
				float y_d = 0.0470f;
				auto h_seg = [&](float u_off) {
					terrain.add_box(tile_center + Vector3(cx + ux * u_off, y_d, cz), Vector3(st, 0.006f, dw), paint_white, 9.0f, 0.0f);
				};
				auto v_seg = [&](float u_off, float r_off) {
					terrain.add_box(tile_center + Vector3(cx + ux * u_off, y_d, cz + rx * r_off), Vector3(dh * 0.52f, 0.006f, st), paint_white, 9.0f, 0.0f);
				};
				float hw = (dw - st) * 0.5f;
				float qh = (dh - st) * 0.25f;
				if (ch == '0') {
					h_seg( qh * 2.0f); h_seg(-qh * 2.0f);
					v_seg( qh, -hw); v_seg(-qh, -hw); v_seg( qh, hw); v_seg(-qh, hw);
				} else if (ch == '9') {
					h_seg( qh * 2.0f); h_seg(0.0f); h_seg(-qh * 2.0f);
					v_seg( qh, -hw); v_seg( qh, hw); v_seg(-qh, hw);
				} else if (ch == '2') {
					h_seg( qh * 2.0f); h_seg(0.0f); h_seg(-qh * 2.0f);
					v_seg( qh, hw); v_seg(-qh, -hw);
				} else if (ch == '7') {
					h_seg( qh * 2.0f);
					v_seg( qh, hw); v_seg(-qh, hw);
				}
			};
			float num_x = -dir_end * 0.14f;
			float ux_dir = -dir_end;          // points from threshold down the runway
			float rx_dir = (dir_end < 0.0f) ? 1.0f : -1.0f; // pilot's right-hand axis in +Z
			add_rw_digit(num_x, -rx_dir * 0.056f, ux_dir, rx_dir, (dir_end < 0.0f) ? '0' : '2');
			add_rw_digit(num_x,  rx_dir * 0.056f, ux_dir, rx_dir, (dir_end < 0.0f) ? '9' : '7');
			// Inner centerline dash
			terrain.add_box(tile_center + Vector3(-dir_end * 0.36f, 0.0465f, 0), Vector3(0.18f, 0.006f, 0.048f), paint_white, 9.0f, 0.0f);

			// Green threshold / red runway-end light bar + approach lead-in bar on outer lip
			float light_x = dir_end * 0.465f;
			Color t_col = (dir_end < 0.0f) ? lamp_green : beacon_red;
			for (int l = -3; l <= 3; l++) {
				add_edge_light(tile_center + Vector3(light_x, 0.038f, static_cast<float>(l) * (rw_w * 0.125f)), t_col, 0.022f, 0.028f);
			}
			// REIL flanking bright white strobe units at outer runway corners
			for (int s = -1; s <= 1; s += 2) {
				add_edge_light(tile_center + Vector3(dir_end * 0.455f, 0.038f, static_cast<float>(s) * (rw_w * 0.48f)), paint_white, 0.030f, 0.036f);
			}
			// Compact approach light crossbar strictly within tile outer blast pad
			if (dir_end < 0.0f && !small_strip) {
				for (int l = -2; l <= 2; l++) {
					buildings.add_box(tile_center + Vector3(-0.488f, 0.052f, static_cast<float>(l) * 0.07f),
						Vector3(0.018f, 0.018f, 0.024f), lamp_warm, 6.0f, 0.9f);
				}
			}
			// Amber caution edge lights on last runway end tile
			for (int s = -1; s <= 1; s += 2) {
				add_edge_light(tile_center + Vector3(-dir_end * 0.08f, 0.038f, static_cast<float>(s) * lamp_z), paint_amber, 0.022f, 0.028f);
				add_edge_light(tile_center + Vector3(-dir_end * 0.36f, 0.038f, static_cast<float>(s) * lamp_z), paint_amber, 0.022f, 0.028f);
			}
		} else {
			// Crisp twin dashed centerline
			terrain.add_box(tile_center + Vector3(-0.26f, 0.0465f, 0), Vector3(0.32f, 0.006f, 0.054f), paint_white, 9.0f, 0.0f);
			terrain.add_box(tile_center + Vector3( 0.26f, 0.0465f, 0), Vector3(0.32f, 0.006f, 0.054f), paint_white, 9.0f, 0.0f);
			if (aiming_mark) {
				// Bold twin aiming-point blocks + touchdown zone triple bars
				terrain.add_box(tile_center + Vector3(-0.08f, 0.0465f, -rw_w * 0.23f), Vector3(0.52f, 0.006f, 0.115f), paint_white, 9.0f, 0.0f);
				terrain.add_box(tile_center + Vector3(-0.08f, 0.0465f,  rw_w * 0.23f), Vector3(0.52f, 0.006f, 0.115f), paint_white, 9.0f, 0.0f);
				// Precision Approach Path Indicator (PAPI) 4-light unit (2 white, 2 red) on south shoulder!
				if (!small_strip) {
					for (int p = 0; p < 4; p++) {
						float pz = lamp_z + 0.025f;
						float px = -0.22f + static_cast<float>(p) * 0.12f;
						Color pcol = (p < 2) ? paint_white : beacon_red;
						add_edge_light(tile_center + Vector3(px, 0.036f, pz), pcol, 0.024f, 0.028f);
					}
				}
			} else if ((rnd % 3) == 0 && !small_strip) {
				// Touchdown Zone (TDZ) paired bars
				for (int s = -1; s <= 1; s += 2) {
					terrain.add_box(tile_center + Vector3(0, 0.0465f, s * rw_w * 0.20f), Vector3(0.42f, 0.006f, 0.042f), paint_white, 9.0f, 0.0f);
					terrain.add_box(tile_center + Vector3(0, 0.0465f, s * rw_w * 0.27f), Vector3(0.42f, 0.006f, 0.042f), paint_white, 9.0f, 0.0f);
				}
			}
			if (rubber_skids) {
				terrain.add_box(tile_center + Vector3(0, 0.045f, -rw_w * 0.11f), Vector3(0.84f, 0.005f, 0.075f), paint_black, 6.0f, 0.0f);
				terrain.add_box(tile_center + Vector3(0, 0.045f,  rw_w * 0.11f), Vector3(0.84f, 0.005f, 0.075f), paint_black, 6.0f, 0.0f);
			}
			// White high-intensity runway edge lamps on dark stanchions
			for (int s = -1; s <= 1; s += 2) {
				add_edge_light(tile_center + Vector3(-0.30f, 0.036f, static_cast<float>(s) * lamp_z), lamp_warm, 0.022f, 0.028f);
				add_edge_light(tile_center + Vector3( 0.30f, 0.036f, static_cast<float>(s) * lamp_z), lamp_warm, 0.022f, 0.028f);
			}
		}
		add_fence(fence_ne, fence_sw, fence_nw, fence_se);
	};

	auto add_apron_taxi = [&](bool line_x, bool line_z, bool blue_edge, bool fence_ne, bool fence_sw, bool fence_nw, bool fence_se) {
		// Poured concrete tarmac (mat 6 = natural fbm aggregate wear, zero checkerboard mortar grid!)
		terrain.add_box(tile_center + Vector3(0, 0.020f, 0), Vector3(1.005f, 0.040f, 1.005f), concrete_apron, 6.0f, 0.0f);
		// Subtle weathered tire-skid patches along active taxiways
		if ((line_x || line_z) && (rnd % 2) == 0) {
			terrain.add_box(tile_center + Vector3(0, 0.0410f, 0),
				line_x ? Vector3(0.84f, 0.004f, 0.16f) : Vector3(0.16f, 0.004f, 0.84f),
				oil_stain, 6.0f, 0.0f);
		}
		// Subtle perimeter gravel/drainage verge strip inside fenced apron edges
		if (fence_ne) terrain.add_box(tile_center + Vector3(-0.46f, 0.0410f, 0), Vector3(0.07f, 0.004f, 1.00f), gravel_verge, 6.0f, 0.0f);
		if (fence_sw) terrain.add_box(tile_center + Vector3( 0.46f, 0.0410f, 0), Vector3(0.07f, 0.004f, 1.00f), gravel_verge, 6.0f, 0.0f);
		if (fence_nw) terrain.add_box(tile_center + Vector3(0, 0.0410f, -0.46f), Vector3(1.00f, 0.004f, 0.07f), gravel_verge, 6.0f, 0.0f);
		if (fence_se) terrain.add_box(tile_center + Vector3(0, 0.0410f,  0.46f), Vector3(1.00f, 0.004f, 0.07f), gravel_verge, 6.0f, 0.0f);
		// Tall apron floodlight mast tucked strictly at fenced corners (clear of aircraft taxi lanes!)
		if ((fence_ne && fence_nw) || (fence_sw && fence_se) || (fence_ne && fence_se) || (fence_nw && fence_sw)) {
			float mx = fence_ne ? -0.42f : 0.42f;
			float mz = fence_nw ? -0.42f : 0.42f;
			add_apron_lamp(tile_center + Vector3(mx, 0.040f, mz), 0.42f, true);
		}
		// Crisp black-bordered yellow taxiway centerlines
		if (line_x) {
			terrain.add_box(tile_center + Vector3(0, 0.0425f, 0), Vector3(0.98f, 0.005f, 0.074f), paint_black, 9.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(0, 0.044f, 0),  Vector3(0.96f, 0.006f, 0.040f), paint_yellow, 9.0f, 0.0f);
		}
		if (line_z) {
			terrain.add_box(tile_center + Vector3(0, 0.0425f, 0), Vector3(0.074f, 0.005f, 0.98f), paint_black, 9.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(0, 0.044f, 0),  Vector3(0.040f, 0.006f, 0.96f), paint_yellow, 9.0f, 0.0f);
		}
		// Automatic hold-short double yellow lines (solid + dashed) + amber runway guard lights bordering ANY runway tile!
		static constexpr int kNDx[4] = {-1, 1, 0, 0};
		static constexpr int kNDz[4] = {0, 0, -1, 1};
		for (int i = 0; i < 4; i++) {
			if (!IsAirportRunwayTile(get_neighbor(kNDx[i], kNDz[i]))) continue;
			Vector3 d(static_cast<float>(kNDx[i]), 0.0f, static_cast<float>(kNDz[i]));
			Vector3 perp(-d.z, 0.0f, d.x);
			bool along_x = (std::abs(d.z) > 0.5f);
			Vector3 hs_sz = along_x ? Vector3(0.92f, 0.006f, 0.024f) : Vector3(0.024f, 0.006f, 0.92f);
			terrain.add_box(tile_center + d * 0.42f + Vector3(0, 0.045f, 0), hs_sz, paint_yellow, 9.0f, 0.0f);
			terrain.add_box(tile_center + d * 0.37f + Vector3(0, 0.045f, 0), hs_sz, paint_yellow, 9.0f, 0.0f);
			for (int k = -1; k <= 1; k++) {
				Vector3 d_sz = along_x ? Vector3(0.18f, 0.006f, 0.024f) : Vector3(0.024f, 0.006f, 0.18f);
				terrain.add_box(tile_center + d * 0.31f + perp * (static_cast<float>(k) * 0.28f) + Vector3(0, 0.045f, 0), d_sz, paint_yellow, 9.0f, 0.0f);
			}
			// Twin amber wig-wag runway guard lights
			add_edge_light(tile_center + d * 0.44f + perp * -0.40f + Vector3(0, 0.040f, 0), paint_amber, 0.024f, 0.030f);
			add_edge_light(tile_center + d * 0.44f + perp *  0.40f + Vector3(0, 0.040f, 0), paint_amber, 0.024f, 0.030f);
		}
		// Blue taxiway edge lights along fenced / outer edges
		if (blue_edge || fence_ne || fence_sw || fence_nw || fence_se) {
			if (fence_ne) {
				add_edge_light(tile_center + Vector3(-0.42f, 0.040f, -0.25f), lamp_blue, 0.020f, 0.026f);
				add_edge_light(tile_center + Vector3(-0.42f, 0.040f,  0.25f), lamp_blue, 0.020f, 0.026f);
			}
			if (fence_sw) {
				add_edge_light(tile_center + Vector3( 0.42f, 0.040f, -0.25f), lamp_blue, 0.020f, 0.026f);
				add_edge_light(tile_center + Vector3( 0.42f, 0.040f,  0.25f), lamp_blue, 0.020f, 0.026f);
			}
			if (fence_nw) {
				add_edge_light(tile_center + Vector3(-0.25f, 0.040f, -0.42f), lamp_blue, 0.020f, 0.026f);
				add_edge_light(tile_center + Vector3( 0.25f, 0.040f, -0.42f), lamp_blue, 0.020f, 0.026f);
			}
			if (fence_se) {
				add_edge_light(tile_center + Vector3(-0.25f, 0.040f,  0.42f), lamp_blue, 0.020f, 0.026f);
				add_edge_light(tile_center + Vector3( 0.25f, 0.040f,  0.42f), lamp_blue, 0.020f, 0.026f);
			}
		}
		add_fence(fence_ne, fence_sw, fence_nw, fence_se);
	};

	auto add_stand_tile = [&](bool has_pier_ne) {
		terrain.add_box(tile_center + Vector3(0, 0.020f, 0), Vector3(1.005f, 0.040f, 1.005f), concrete_apron, 6.0f, 0.0f);
		// Subtle oil/fuel stain pad & tire scuff under nose/main gear zone
		terrain.add_box(tile_center + Vector3(0, 0.0410f, 0.02f), Vector3(0.32f, 0.004f, 0.36f), oil_stain, 6.0f, 0.0f);
		// Parking T-line with black contrast outline + nose-wheel stop ticks + red/white safety restraint box
		terrain.add_box(tile_center + Vector3(0, 0.0425f, 0.14f), Vector3(0.068f, 0.005f, 0.70f), paint_black, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.044f, 0.14f),  Vector3(0.038f, 0.006f, 0.68f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.0425f, -0.18f), Vector3(0.30f, 0.005f, 0.068f), paint_black, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.044f, -0.18f),  Vector3(0.27f, 0.006f, 0.038f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0, 0.044f, -0.04f),  Vector3(0.18f, 0.006f, 0.026f), paint_yellow, 9.0f, 0.0f);
		// Red & white safety equipment restraint box + dashed wingtip clearance ticks
		for (float s : { -1.0f, 1.0f }) {
			terrain.add_box(tile_center + Vector3(s * 0.42f, 0.044f, 0.0f), Vector3(0.024f, 0.006f, 0.78f), paint_red, 9.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(s * 0.42f, 0.0448f, -0.26f), Vector3(0.024f, 0.006f, 0.09f), paint_white, 9.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(s * 0.42f, 0.0448f,  0.26f), Vector3(0.024f, 0.006f, 0.09f), paint_white, 9.0f, 0.0f);
		}
		// Painted GSE staging box in SE corner (clean separation from stand number pad)
		terrain.add_box(tile_center + Vector3(0.325f, 0.0432f, 0.34f), Vector3(0.19f, 0.005f, 0.16f), paint_white, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0.325f, 0.0440f, 0.34f), Vector3(0.16f, 0.005f, 0.13f), concrete_apron, 6.0f, 0.0f);
		// Yellow pedestrian crosswalk stripes leading from terminal/pier edge toward stand
		for (int c = 0; c < 4; c++) {
			float cz = -0.14f + static_cast<float>(c) * 0.085f;
			terrain.add_box(tile_center + Vector3(-0.22f, 0.0435f, cz), Vector3(0.085f, 0.005f, 0.036f), paint_yellow, 9.0f, 0.0f);
		}
		// Yellow stand number pad near apron lead-in
		terrain.add_box(tile_center + Vector3(0.13f, 0.044f, 0.36f), Vector3(0.13f, 0.006f, 0.085f), paint_yellow, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0.13f, 0.0460f, 0.36f), Vector3(0.085f, 0.005f, 0.045f), paint_black, 9.0f, 0.0f);
		terrain.add_box(tile_center + Vector3(0.11f, 0.0478f, 0.36f), Vector3(0.017f, 0.004f, 0.035f), paint_yellow, 9.0f, 0.0f);
		if ((rnd % 2) == 0) {
			terrain.add_box(tile_center + Vector3(0.15f, 0.0478f, 0.36f), Vector3(0.017f, 0.004f, 0.035f), paint_yellow, 9.0f, 0.0f);
		}

		if (has_pier_ne) {
			// Elevated glazed pier corridor on pilotis + mullions + HVAC + jetway
			buildings.add_box(tile_center + Vector3(-0.37f, 0.20f, 0), Vector3(0.22f, 0.16f, 0.98f), term_glass, 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(-0.37f, 0.295f, 0), Vector3(0.25f, 0.042f, 1.00f), own_col, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.37f, 0.08f, -0.32f), Vector3(0.09f, 0.12f, 0.09f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.37f, 0.08f,  0.32f), Vector3(0.09f, 0.12f, 0.09f), arch_conc, 5.0f, 0.1f);
			add_rooftop_hvac(tile_center + Vector3(-0.37f, 0.316f, -0.18f), 0.12f, 0.12f);
			add_jetway(0);
		} else {
			static constexpr int kNDx[4] = {-1, 1, 0, 0};
			static constexpr int kNDz[4] = {0, 0, -1, 1};
			for (int i = 0; i < 4; i++) {
				const Godot3DTileData &nb = get_neighbor(kNDx[i], kNDz[i]);
				if (is_airport_tile(nb) && IsAirportTerminalOrPier(nb.variant)) {
					add_jetway(i);
					break;
				}
			}
		}

		// Varied low-profile Ground Support Equipment (GSE) & airside vans tucked cleanly at outer apron corners
		uint32_t gse_kind = rnd % 6;
		if (gse_kind == 0) {
			// Baggage tug + towed cart loaded with colorful suitcases
			buildings.add_box(tile_center + Vector3(0.34f, 0.064f, 0.32f), Vector3(0.095f, 0.048f, 0.056f), paint_yellow, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.36f, 0.086f, 0.32f), Vector3(0.045f, 0.022f, 0.048f), Color(0.18f, 0.32f, 0.44f), 6.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0.22f, 0.056f, 0.37f), Vector3(0.090f, 0.024f, 0.056f), dark_steel, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.20f, 0.078f, 0.37f), Vector3(0.032f, 0.024f, 0.042f), paint_red, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.24f, 0.078f, 0.37f), Vector3(0.030f, 0.020f, 0.042f), Color(0.18f, 0.48f, 0.80f), 5.0f, 0.1f);
		} else if (gse_kind == 1) {
			// Jet-A fuel tanker truck
			buildings.add_box(tile_center + Vector3(0.35f, 0.068f, 0.32f), Vector3(0.068f, 0.052f, 0.062f), paint_white, 5.0f, 0.1f);
			buildings.add_cylinder_h(tile_center + Vector3(0.23f, 0.072f, 0.32f), tile_center + Vector3(0.31f, 0.072f, 0.32f), 0.030f, 10, paint_white, 5.0f, 0.1f);
			buildings.add_cylinder_h(tile_center + Vector3(0.26f, 0.072f, 0.32f), tile_center + Vector3(0.28f, 0.072f, 0.32f), 0.032f, 10, radar_orange, 5.0f, 0.1f);
		} else if (gse_kind == 2) {
			// Catering hi-lift truck + orange beacon
			buildings.add_box(tile_center + Vector3(0.31f, 0.082f, 0.34f), Vector3(0.14f, 0.066f, 0.064f), paint_white, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.36f, 0.064f, 0.34f), Vector3(0.05f, 0.044f, 0.056f), own_col, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.36f, 0.090f, 0.34f), Vector3(0.020f, 0.016f, 0.020f), paint_amber, 6.0f, 0.85f);
		} else if (gse_kind == 3) {
			// Squat yellow pushback tractor + towbar + mobile passenger stairs
			buildings.add_box(tile_center + Vector3(0.33f, 0.060f, 0.34f), Vector3(0.11f, 0.040f, 0.068f), paint_yellow, 5.0f, 0.1f);
			add_full_beam(buildings, tile_center + Vector3(0.27f, 0.050f, 0.34f), tile_center + Vector3(0.20f, 0.050f, 0.34f), 0.012f, 0.010f, dark_steel, 5.0f, 0.1f);
			add_full_beam(buildings, tile_center + Vector3(-0.37f, 0.050f, 0.34f), tile_center + Vector3(-0.27f, 0.110f, 0.34f), 0.042f, 0.016f, paint_white, 5.0f, 0.1f);
		} else if (gse_kind == 4) {
			// Blue/white airline crew shuttle van
			buildings.add_box(tile_center + Vector3(0.31f, 0.068f, 0.34f), Vector3(0.135f, 0.052f, 0.060f), Color(0.20f, 0.46f, 0.78f), 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.31f, 0.088f, 0.34f), Vector3(0.125f, 0.020f, 0.062f), Color(0.14f, 0.24f, 0.36f), 6.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0.34f, 0.104f, 0.34f), Vector3(0.020f, 0.012f, 0.020f), paint_amber, 6.0f, 0.85f);
		} else {
			// Follow-me ops van + green GPU ground-power cart
			buildings.add_box(tile_center + Vector3(0.33f, 0.064f, 0.34f), Vector3(0.105f, 0.046f, 0.056f), radar_orange, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.33f, 0.092f, 0.34f), Vector3(0.036f, 0.014f, 0.040f), paint_amber, 6.0f, 0.85f);
			buildings.add_box(tile_center + Vector3(0.22f, 0.060f, 0.34f), Vector3(0.062f, 0.040f, 0.048f), Color(0.18f, 0.56f, 0.28f), 5.0f, 0.1f);
		}
		// Orange safety cones marking wingtip restraint points
		buildings.add_prism_cone(tile_center + Vector3(-0.35f, 0.040f, 0.38f), 0.016f, 0.004f, 0.038f, 4, radar_orange, 5.0f, 0.1f);
		buildings.add_prism_cone(tile_center + Vector3( 0.35f, 0.040f, -0.34f), 0.016f, 0.004f, 0.038f, 4, radar_orange, 5.0f, 0.1f);
		// Tall twin-head apron floodlight mast at outer corner
		if ((rnd % 3) == 0 && !has_pier_ne) {
			add_apron_lamp(tile_center + Vector3(-0.42f, 0.040f, -0.42f), 0.38f, true);
		}
	};

	auto add_hangar = [&](bool small) {
		terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
		// Yellow taxi lead-in stripe entering hangar doorway
		terrain.add_box(tile_center + Vector3(0, 0.038f, 0.38f), Vector3(0.036f, 0.006f, 0.24f), paint_yellow, 9.0f, 0.0f);
		float w = small ? 0.68f : 0.86f;
		float d = small ? 0.62f : 0.78f;
		float h = small ? 0.34f : 0.45f;
		Vector3 ch = tile_center + Vector3(0, 0.036f, -0.05f);
		// Main corrugated steel hangar shell + dark open SE bay doorway
		buildings.add_box(ch + Vector3(0, h * 0.5f, 0), Vector3(w, h, d), Color(0.72f, 0.76f, 0.81f), 2.0f, 0.8f);
		buildings.add_box(ch + Vector3(0, h * 0.40f, d * 0.50f + 0.006f), Vector3(w * 0.72f, h * 0.76f, 0.028f), Color(0.07f, 0.08f, 0.10f), 5.0f, 0.8f);
		// Exposed steel doorway truss header chord + web struts!
		float dy_top = h * 0.78f;
		float dz_f = d * 0.515f;
		add_full_beam(buildings, ch + Vector3(-w * 0.36f, dy_top, dz_f), ch + Vector3(w * 0.36f, dy_top, dz_f), 0.022f, 0.022f, steel_col, 5.0f, 0.8f);
		add_full_beam(buildings, ch + Vector3(-w * 0.36f, dy_top - 0.048f, dz_f), ch + Vector3(w * 0.36f, dy_top - 0.048f, dz_f), 0.014f, 0.014f, steel_col, 5.0f, 0.8f);
		for (int t = -2; t <= 2; t++) {
			float tx_off = static_cast<float>(t) * (w * 0.12f);
			add_full_beam(buildings, ch + Vector3(tx_off, dy_top, dz_f), ch + Vector3(tx_off + w * 0.06f, dy_top - 0.048f, dz_f), 0.010f, 0.010f, steel_col, 5.0f, 0.8f);
		}
		// Stacked multi-leaf sliding apron doors with hazard base stripes
		for (float s : { -1.0f, 1.0f }) {
			buildings.add_box(ch + Vector3(s * w * 0.39f, h * 0.41f, d * 0.518f), Vector3(w * 0.14f, h * 0.78f, 0.028f), own_col, 5.0f, 0.8f);
			buildings.add_box(ch + Vector3(s * w * 0.39f, 0.045f, d * 0.530f), Vector3(w * 0.14f, 0.048f, 0.014f), paint_yellow, 5.0f, 0.8f);
			// Safety yellow bollards flanking apron bay
			buildings.add_prism_cone(tile_center + Vector3(s * w * 0.43f, 0.036f, 0.43f), 0.018f, 0.016f, 0.088f, 6, paint_yellow, 5.0f, 0.8f);
		}
		// Company fascia band + corrugated pitched roof + ridge louver vent monitor
		buildings.add_box(ch + Vector3(0, h * 0.94f, 0), Vector3(w + 0.04f, 0.056f, d + 0.04f), own_col, 5.0f, 0.1f);
		float ridge_h = small ? 0.13f : 0.19f;
		buildings.add_pitched_roof(ch + Vector3(0, h, 0), w + 0.05f, d + 0.05f, ridge_h, true, Color(0.32f, 0.39f, 0.48f), 2.0f, 0.8f, &own_col, 5.0f, 0.1f);
		buildings.add_box(ch + Vector3(0, h + ridge_h + 0.004f, 0), Vector3(w * 0.62f, 0.018f, 0.042f), Color(0.46f, 0.51f, 0.58f), 5.0f, 0.1f);
		if (!small) {
			// Side maintenance workshop annex + overhead roll-up door + parked service van
			buildings.add_box(ch + Vector3(-0.45f, 0.13f, -0.05f), Vector3(0.08f, 0.22f, 0.48f), arch_conc, 5.0f, 0.1f);
			add_parked_car(tile_center + Vector3(0.32f, 0.036f, 0.40f), true, Color(0.90f, 0.90f, 0.92f));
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
			float z_edge = (agfx == 71) ? 0.02f : -0.02f;
			terrain.add_box(tile_center + Vector3(0, 0.020f, z_off), Vector3(1.005f, 0.040f, 0.50f), concrete_apron, 6.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(0, 0.043f, z_edge), Vector3(0.98f, 0.006f, 0.056f), paint_black, 9.0f, 0.0f);
			terrain.add_box(tile_center + Vector3(0, 0.0445f, z_edge), Vector3(0.98f, 0.006f, 0.032f), paint_yellow, 9.0f, 0.0f);
			add_edge_light(tile_center + Vector3(-0.30f, 0.040f, z_edge * 2.2f), lamp_blue, 0.020f, 0.024f);
			add_edge_light(tile_center + Vector3( 0.30f, 0.040f, z_edge * 2.2f), lamp_blue, 0.020f, 0.024f);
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

		case 21: // APT_ROUND_TERMINAL: iconic 360-degree circular rotunda + radial fins + matte ribbed dome + landscaping
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.036f, 0), 0.44f, 0.44f, 0.058f, 16, arch_conc, 5.0f, 0.1f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.094f, 0), 0.39f, 0.42f, 0.28f, 16, Color(0.62f, 0.72f, 0.82f), 1.0f, 0.2f);
			// Radial structural buttress fins
			for (int f = 0; f < 8; f++) {
				float a = (2.0f * kPi * static_cast<float>(f)) / 8.0f;
				buildings.add_box(tile_center + Vector3(std::cos(a) * 0.41f, 0.23f, std::sin(a) * 0.41f), Vector3(0.026f, 0.28f, 0.026f), steel_col, 5.0f, 0.1f);
			}
			// Matte architectural crown ring + ribbed blue-slate dome (prevents harsh sun hotspot!)
			buildings.add_prism_cone(tile_center + Vector3(0, 0.374f, 0), 0.45f, 0.43f, 0.052f, 16, own_col, 5.0f, 0.1f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.426f, 0), 0.31f, 0.12f, 0.115f, 16, Color(0.18f, 0.32f, 0.46f), 5.0f, 0.1f);
			for (int f = 0; f < 8; f++) {
				float a = (2.0f * kPi * static_cast<float>(f)) / 8.0f;
				add_full_beam(buildings,
					tile_center + Vector3(std::cos(a) * 0.312f, 0.428f, std::sin(a) * 0.312f),
					tile_center + Vector3(std::cos(a) * 0.118f, 0.542f, std::sin(a) * 0.118f),
					0.014f, 0.014f, dark_steel, 5.0f, 0.1f);
			}
			buildings.add_prism_cone(tile_center + Vector3(0, 0.541f, 0), 0.024f, 0.008f, 0.12f, 6, steel_col, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.67f, 0), Vector3(0.040f, 0.040f, 0.040f), lamp_warm, 6.0f, 0.85f);
			add_planter_tree(tile_center + Vector3(0.39f, 0.036f, 0.39f), 0.82f, false);
			add_planter_tree(tile_center + Vector3(-0.39f, 0.036f, 0.39f), 0.78f, true);
			break;

		case 28: // APT_PIER: elevated glazed passenger corridor on T-piers + mullions + HVAC
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.10f, -0.32f), Vector3(0.11f, 0.14f, 0.11f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.10f,  0.32f), Vector3(0.11f, 0.14f, 0.11f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.32f, 0.16f, 1.00f), Color(0.62f, 0.73f, 0.83f), 1.0f, 0.2f);
			for (int m = -1; m <= 1; m++) {
				buildings.add_box(tile_center + Vector3(-0.162f, 0.24f, static_cast<float>(m) * 0.30f), Vector3(0.018f, 0.16f, 0.022f), steel_col, 5.0f, 0.1f);
				buildings.add_box(tile_center + Vector3( 0.162f, 0.24f, static_cast<float>(m) * 0.30f), Vector3(0.018f, 0.16f, 0.022f), steel_col, 5.0f, 0.1f);
			}
			buildings.add_box(tile_center + Vector3(0, 0.34f, 0), Vector3(0.36f, 0.042f, 1.00f), own_col, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.368f, 0), Vector3(0.14f, 0.020f, 0.86f), Color(0.20f, 0.36f, 0.50f), 6.0f, 0.2f);
			add_rooftop_hvac(tile_center + Vector3(0, 0.361f, -0.34f), 0.16f, 0.12f);
			break;
		case 27: // APT_PIER_NW_NE: elevated L-corner concourse junction + center support + skylight
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.15f, 0.14f, 0.15f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0, 0.24f, -0.17f), Vector3(0.32f, 0.16f, 0.66f), Color(0.62f, 0.73f, 0.83f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(-0.17f, 0.24f, 0), Vector3(0.66f, 0.16f, 0.32f), Color(0.62f, 0.73f, 0.83f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.34f, -0.17f), Vector3(0.36f, 0.042f, 0.68f), own_col, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.17f, 0.34f, 0), Vector3(0.68f, 0.042f, 0.36f), own_col, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.08f, 0.372f, -0.08f), Vector3(0.20f, 0.028f, 0.20f), Color(0.20f, 0.36f, 0.50f), 6.0f, 0.2f);
			break;

		case 63: // APT_LOW_BUILDING_FENCE_N
		case 64: // APT_LOW_BUILDING_FENCE_NW
		case 69: // APT_LOW_BUILDING: Airport ARFF fire station / ground ops + fuel mini-farm + fire tender
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(-0.08f, 0.145f, -0.10f), Vector3(0.68f, 0.22f, 0.52f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.08f, 0.268f, -0.10f), Vector3(0.72f, 0.042f, 0.56f), own_col, 5.0f, 0.1f);
			// Glazed watch room corner
			buildings.add_box(tile_center + Vector3(0.18f, 0.31f, 0.06f), Vector3(0.18f, 0.09f, 0.18f), Color(0.22f, 0.52f, 0.70f), 6.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0.18f, 0.365f, 0.06f), Vector3(0.21f, 0.020f, 0.21f), own_col, 5.0f, 0.1f);
			// 3 red bay overhead doors with yellow frame accents
			for (int b = -1; b <= 1; b++) {
				buildings.add_box(tile_center + Vector3(-0.08f + static_cast<float>(b) * 0.20f, 0.105f, 0.165f), Vector3(0.155f, 0.135f, 0.024f), paint_red, 5.0f, 0.8f);
			}
			// Mini aviation fuel farm tucked on NE side of ops pad
			add_fuel_farm(tile_center + Vector3(0.37f, 0.036f, -0.25f), 0.62f);
			// Detailed yellow ARFF crash tender fire truck + water cannon + blue lightbar
			buildings.add_box(tile_center + Vector3(0.06f, 0.080f, 0.35f), Vector3(0.21f, 0.068f, 0.092f), Color(0.86f, 0.90f, 0.18f), 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0.14f, 0.098f, 0.35f), Vector3(0.056f, 0.036f, 0.086f), Color(0.16f, 0.30f, 0.44f), 6.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0.12f, 0.128f, 0.35f), Vector3(0.036f, 0.022f, 0.044f), lamp_blue, 6.0f, 0.9f);
			buildings.add_box(tile_center + Vector3(-0.01f, 0.122f, 0.35f), Vector3(0.048f, 0.020f, 0.030f), dark_steel, 5.0f, 0.8f);
			for (int wx = -1; wx <= 1; wx++) {
				for (int wz = -1; wz <= 1; wz += 2) {
					buildings.add_box(tile_center + Vector3(0.06f + wx * 0.068f, 0.050f, 0.35f + wz * 0.044f), Vector3(0.028f, 0.028f, 0.020f), tire_col, 5.0f, 0.8f);
				}
			}
			if (agfx == 63 || agfx == 64) add_fence(false, false, true, false);
			break;

		case 47: add_atc_tower(false); break; // APT_TOWER
		case 20: add_atc_tower(true);  break; // APT_TOWER_FENCE_SW

		case 24: add_hangar(false); break; // APT_DEPOT_SE
		case 43: add_hangar(true);  break; // APT_SMALL_DEPOT_SE

		case 33: // APT_SMALL_BUILDING_3: flight-club & aviation fuel farm with bund walls!
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(0.96f, 0.036f, 0.96f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(-0.20f, 0.145f, -0.04f), Vector3(0.42f, 0.22f, 0.50f), Color(0.76f, 0.48f, 0.36f), 0.0f, 0.15f);
			buildings.add_pitched_roof(tile_center + Vector3(-0.20f, 0.255f, -0.04f), 0.48f, 0.56f, 0.15f, true, own_col, 2.0f, 0.5f);
			buildings.add_box(tile_center + Vector3(-0.20f, 0.125f, 0.24f), Vector3(0.32f, 0.016f, 0.10f), own_col, 5.0f, 0.1f);
			add_fuel_farm(tile_center + Vector3(0.24f, 0.036f, 0.02f), 1.05f);
			break;
		case 34: // APT_SMALL_BUILDING_2: country airfield tower cabin
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(0.94f, 0.036f, 0.94f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.21f, 0), Vector3(0.54f, 0.34f, 0.54f), Color(0.84f, 0.80f, 0.72f), 0.0f, 0.4f);
			buildings.add_box(tile_center + Vector3(0, 0.40f, 0), Vector3(0.60f, 0.030f, 0.60f), steel_col, 5.0f, 0.1f);
			buildings.add_prism_cone(tile_center + Vector3(0, 0.415f, 0), 0.22f, 0.26f, 0.16f, 8, Color(0.20f, 0.52f, 0.68f), 6.0f, 0.2f);
			buildings.add_pitched_roof(tile_center + Vector3(0, 0.575f, 0), 0.50f, 0.50f, 0.12f, true, own_col, 2.0f, 0.5f);
			buildings.add_box(tile_center + Vector3(0, 0.72f, 0), Vector3(0.032f, 0.036f, 0.032f), beacon_red, 6.0f, 0.9f);
			add_planter_tree(tile_center + Vector3(-0.34f, 0.036f, 0.34f), 0.85f, false);
			break;
		case 35: // APT_SMALL_BUILDING_1: country airfield brick passenger cottage + porch + bench + trees
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(0.94f, 0.036f, 0.94f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.165f, -0.02f), Vector3(0.70f, 0.26f, 0.52f), Color(0.78f, 0.52f, 0.40f), 0.0f, 0.15f);
			buildings.add_pitched_roof(tile_center + Vector3(0, 0.295f, -0.02f), 0.76f, 0.58f, 0.18f, true, own_col, 2.0f, 0.45f);
			buildings.add_box(tile_center + Vector3(0.22f, 0.43f, -0.10f), Vector3(0.075f, 0.14f, 0.075f), Color(0.62f, 0.36f, 0.28f), 0.0f, 0.15f);
			buildings.add_box(tile_center + Vector3(0, 0.13f, 0.29f), Vector3(0.28f, 0.016f, 0.12f), own_col, 5.0f, 0.1f);
			add_planter_tree(tile_center + Vector3(-0.35f, 0.036f, 0.35f), 0.82f, false);
			add_planter_tree(tile_center + Vector3( 0.35f, 0.036f, 0.35f), 0.76f, true);
			break;

		case 31: // APT_RADAR_GRASS_FENCE_SW
			add_radar_assembly(tile_center, 0.42f);
			add_fence(false, true, false, false);
			break;
		case 51: // APT_RADAR_FENCE_SW
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			add_radar_assembly(tile_center, 0.46f);
			add_fence(false, true, false, false);
			break;
		case 52: // APT_RADAR_FENCE_NE
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			add_radar_assembly(tile_center, 0.46f);
			add_fence(true, false, false, false);
			break;
		case 32: // APT_RADIO_TOWER_FENCE_NE: concrete transmitter hut + tall red/white lattice mast + guy wires + dishes
			buildings.add_box(tile_center + Vector3(0.18f, 0.08f, -0.18f), Vector3(0.32f, 0.16f, 0.32f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(0.18f, 0.168f, -0.18f), Vector3(0.34f, 0.018f, 0.34f), steel_col, 5.0f, 0.8f);
			// Tall red/white banded lattice mast
			buildings.add_prism_cone(tile_center + Vector3(-0.08f, 0.0f, 0.08f), 0.10f, 0.062f, 0.45f, 4, paint_red, 5.0f, 0.8f);
			buildings.add_prism_cone(tile_center + Vector3(-0.08f, 0.45f, 0.08f), 0.062f, 0.034f, 0.42f, 4, paint_white, 5.0f, 0.8f);
			buildings.add_prism_cone(tile_center + Vector3(-0.08f, 0.87f, 0.08f), 0.034f, 0.012f, 0.38f, 4, paint_red, 5.0f, 0.8f);
			// Dual microwave dish drums + 3 guy-wire tension cables
			buildings.add_cylinder_h(tile_center + Vector3(-0.08f, 0.62f, 0.08f), tile_center + Vector3(0.06f, 0.62f, 0.14f), 0.048f, 10, paint_white, 5.0f, 0.8f);
			buildings.add_cylinder_h(tile_center + Vector3(-0.08f, 0.78f, 0.08f), tile_center + Vector3(-0.20f, 0.78f, -0.02f), 0.042f, 10, paint_white, 5.0f, 0.8f);
			for (int g = 0; g < 3; g++) {
				float ang = (2.0f * kPi * static_cast<float>(g)) / 3.0f + 0.4f;
				Vector3 anchor = tile_center + Vector3(-0.08f + std::cos(ang) * 0.34f, 0.02f, 0.08f + std::sin(ang) * 0.34f);
				buildings.add_box(anchor, Vector3(0.045f, 0.04f, 0.045f), arch_conc, 5.0f, 0.1f);
				add_full_beam(buildings, tile_center + Vector3(-0.08f, 0.82f, 0.08f), anchor, 0.005f, 0.005f, dark_steel, 5.0f, 0.8f);
			}
			buildings.add_box(tile_center + Vector3(-0.08f, 1.27f, 0.08f), Vector3(0.040f, 0.044f, 0.040f), beacon_red, 6.0f, 0.9f);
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
			// Runway distance-remaining marker sign on dual dark steel legs + small guide reflector
			buildings.add_box(tile_center + Vector3(-0.06f, 0.025f, 0.38f), Vector3(0.014f, 0.050f, 0.014f), dark_steel, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3( 0.06f, 0.025f, 0.38f), Vector3(0.014f, 0.050f, 0.014f), dark_steel, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0, 0.068f, 0.38f), Vector3(0.19f, 0.080f, 0.026f), dark_steel, 5.0f, 0.8f);
			buildings.add_box(tile_center + Vector3(0, 0.068f, 0.394f), Vector3(0.055f, 0.048f, 0.008f), paint_white, 6.0f, 0.9f);
			break;
		case 39: // APT_GRASS_FENCE_NE_FLAG
		case 73: // APT_GRASS_FENCE_NE_FLAG_2
			add_windsock(tile_center);
			add_fence(true, false, false, false);
			break;

		case 44: // APT_HELIPORT: downtown multistory heliport tower + under-deck truss + safety net + beacon
			terrain.add_box(tile_center + Vector3(0, 0.018f, 0), Vector3(1.005f, 0.036f, 1.005f), concrete_apron, 6.0f, 0.0f);
			buildings.add_box(tile_center + Vector3(0, 0.34f, 0), Vector3(0.74f, 0.58f, 0.74f), Color(0.58f, 0.69f, 0.80f), 1.0f, 0.2f);
			buildings.add_box(tile_center + Vector3(0, 0.062f, 0), Vector3(0.84f, 0.084f, 0.84f), arch_conc, 5.0f, 0.1f);
			for (int m = -1; m <= 1; m++) {
				buildings.add_box(tile_center + Vector3(m * 0.22f, 0.34f, 0.375f), Vector3(0.024f, 0.58f, 0.024f), steel_col, 5.0f, 0.1f);
				buildings.add_box(tile_center + Vector3(m * 0.22f, 0.34f, -0.375f), Vector3(0.024f, 0.58f, 0.024f), steel_col, 5.0f, 0.1f);
			}
			// Diagonal steel truss brackets supporting cantilevered rooftop helideck
			for (int sx = -1; sx <= 1; sx += 2) {
				for (int sz = -1; sz <= 1; sz += 2) {
					add_full_beam(buildings,
						tile_center + Vector3(sx * 0.36f, 0.54f, sz * 0.36f),
						tile_center + Vector3(sx * 0.45f, 0.65f, sz * 0.45f),
						0.024f, 0.024f, steel_col, 5.0f, 0.1f);
					// Angled safety net corner outrigger stanchions + amber warning beacons
					add_full_beam(buildings,
						tile_center + Vector3(sx * 0.45f, 0.665f, sz * 0.45f),
						tile_center + Vector3(sx * 0.48f, 0.705f, sz * 0.48f),
						0.012f, 0.012f, dark_steel, 5.0f, 0.1f);
					buildings.add_box(tile_center + Vector3(sx * 0.48f, 0.715f, sz * 0.48f),
						Vector3(0.024f, 0.020f, 0.024f), paint_amber, 6.0f, 0.85f);
				}
			}
			buildings.add_box(tile_center + Vector3(0, 0.635f, 0), Vector3(0.86f, 0.048f, 0.86f), own_col, 5.0f, 0.1f);
			add_helipad_pad(tile_center + Vector3(0, 0.660f, 0), 0.45f, true);
			// Angled safety net railing frame around rooftop deck perimeter
			for (int s = -1; s <= 1; s += 2) {
				add_full_beam(buildings, tile_center + Vector3(-0.48f, 0.70f, s * 0.48f), tile_center + Vector3(0.48f, 0.70f, s * 0.48f), 0.012f, 0.012f, steel_col, 5.0f, 0.1f);
				add_full_beam(buildings, tile_center + Vector3(s * 0.48f, 0.70f, -0.48f), tile_center + Vector3(s * 0.48f, 0.70f, 0.48f), 0.012f, 0.012f, steel_col, 5.0f, 0.1f);
			}
			// Elevator bulkhead penthouse + mini windsock + red obstruction beacon
			buildings.add_box(tile_center + Vector3(-0.34f, 0.745f, -0.34f), Vector3(0.14f, 0.12f, 0.14f), arch_conc, 5.0f, 0.1f);
			buildings.add_box(tile_center + Vector3(-0.34f, 0.825f, -0.34f), Vector3(0.036f, 0.038f, 0.036f), beacon_red, 6.0f, 0.9f);
			buildings.add_prism_cone(tile_center + Vector3(0.38f, 0.70f, -0.38f), 0.012f, 0.008f, 0.18f, 5, paint_white, 5.0f, 0.8f);
			add_full_beam(buildings, tile_center + Vector3(0.38f, 0.86f, -0.38f), tile_center + Vector3(0.46f, 0.84f, -0.34f), 0.026f, 0.024f, radar_orange, 5.0f, 0.8f);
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
