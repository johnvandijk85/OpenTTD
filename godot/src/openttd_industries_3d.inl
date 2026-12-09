// Included inside anonymous namespace of godot/src/openttd_world_3d.cpp

inline void AddConstructionScaffold(MeshData &buildings, const Vector3 &tile_center, uint8_t stage)
{
	float h = 0.16f + 0.14f * static_cast<float>(stage);
	buildings.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.84f, 0.06f, 0.84f), Color(0.52f, 0.52f, 0.50f), 5.0f, 0.1f);
	if (stage >= 1) {
		buildings.add_box(tile_center + Vector3(0, h * 0.5f, 0), Vector3(0.54f, h, 0.54f), Color(0.62f, 0.54f, 0.44f), 0.0f, 0.45f);
		Color scaf(0.76f, 0.62f, 0.24f);
		for (int sx = -1; sx <= 1; sx += 2) {
			for (int sz = -1; sz <= 1; sz += 2) {
				buildings.add_box(tile_center + Vector3(sx * 0.34f, (h + 0.16f) * 0.5f, sz * 0.34f), Vector3(0.03f, h + 0.16f, 0.03f), scaf, 5.0f, 0.8f);
			}
		}
		buildings.add_beam(tile_center + Vector3(-0.34f, h + 0.14f, -0.34f), tile_center + Vector3(0.34f, h + 0.14f, -0.34f), 0.025f, 0.025f, scaf, 5.0f, 0.8f);
		buildings.add_beam(tile_center + Vector3(-0.34f, h + 0.14f,  0.34f), tile_center + Vector3(0.34f, h + 0.14f,  0.34f), 0.025f, 0.025f, scaf, 5.0f, 0.8f);
	}
}

inline void AddLogStack(MeshData &b, const Vector3 &base, float len, float r, bool along_x, const Color &bark, const Color &cut_end, int rows = 3)
{
	Vector3 axis = along_x ? Vector3(len * 0.5f, 0, 0) : Vector3(0, 0, len * 0.5f);
	Vector3 perp = along_x ? Vector3(0, 0, 1) : Vector3(1, 0, 0);
	for (int row = 0; row < rows; row++) {
		int n = rows - row;
		float y = base.y + r + static_cast<float>(row) * (r * 1.65f);
		for (int i = 0; i < n; i++) {
			float off = (static_cast<float>(i) - 0.5f * static_cast<float>(n - 1)) * (r * 2.05f);
			Vector3 c = Vector3(base.x, y, base.z) + perp * off;
			b.add_cylinder_h(c - axis, c + axis, r, 7, bark, 4.0f, 0.25f, &cut_end, 4.0f, 0.7f);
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
	Color steel(0.56f, 0.59f, 0.64f);
	Color dark_steel(0.24f, 0.26f, 0.30f);
	Color slate_roof(0.28f, 0.31f, 0.36f);
	Color rust_steel(0.62f, 0.34f, 0.22f);
	Color hazard_red(0.84f, 0.22f, 0.16f);
	Color hazard_yellow(0.92f, 0.74f, 0.18f);
	Color white_tank(0.88f, 0.89f, 0.91f);
	Color timber_wall(0.50f, 0.32f, 0.18f);
	Color lumber_blonde(0.84f, 0.70f, 0.42f);
	Color bark_brown(0.32f, 0.20f, 0.11f);
	Color sky_glass(0.28f, 0.48f, 0.64f);

	switch (itype) {
		case 0: { // Coal Mine (gfx 0..6): headframe, winding house, sorting tipple, coal heaps
			if (gfx == 0 || gfx == 1) {
				// Steel lattice winding tower / shaft headframe + twin cable sheave wheels
				Vector3 top_c = tile_center + Vector3(0, 1.05f, 0);
				b.add_box(tile_center + Vector3(0, 0.08f, 0), Vector3(0.68f, 0.16f, 0.68f), dark_steel, 7.0f, 0.0f);
				b.add_beam(tile_center + Vector3(-0.28f, 0.14f, -0.28f), top_c + Vector3(-0.10f, 0, -0.10f), 0.055f, 0.055f, dark_steel, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3( 0.28f, 0.14f, -0.28f), top_c + Vector3( 0.10f, 0, -0.10f), 0.055f, 0.055f, dark_steel, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.28f, 0.14f,  0.28f), top_c + Vector3(-0.10f, 0,  0.10f), 0.055f, 0.055f, dark_steel, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3( 0.28f, 0.14f,  0.28f), top_c + Vector3( 0.10f, 0,  0.10f), 0.055f, 0.055f, dark_steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.56f, 0), Vector3(0.38f, 0.04f, 0.38f), dark_steel, 5.0f, 0.8f);
				// Sheave wheelhouse + twin winding wheels
				b.add_box(top_c + Vector3(0, 0.10f, 0), Vector3(0.34f, 0.18f, 0.30f), rust_steel, 2.0f, 0.8f);
				b.add_cylinder_h(top_c + Vector3(-0.14f, 0.18f, -0.06f), top_c + Vector3(-0.08f, 0.18f, -0.06f), 0.12f, 10, dark_steel, 5.0f, 0.8f);
				b.add_cylinder_h(top_c + Vector3( 0.08f, 0.18f,  0.06f), top_c + Vector3( 0.14f, 0.18f,  0.06f), 0.12f, 10, dark_steel, 5.0f, 0.8f);
				// Diagonal hoist cables descending to winding engine house
				b.add_beam(top_c + Vector3(0, 0.15f, 0.12f), tile_center + Vector3(0, 0.22f, 0.46f), 0.02f, 0.02f, steel, 5.0f, 0.8f);
			} else if (gfx == 2) {
				// Soot-stained brick winding engine house + tall brick chimney
				b.add_box(tile_center + Vector3(-0.04f, 0.26f, 0), Vector3(0.72f, 0.52f, 0.74f), dark_brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(-0.04f, 0.52f, 0), 0.76f, 0.78f, 0.20f, false, slate_roof, 2.0f, 0.52f, &dark_brick, 0.0f, 0.15f);
				b.add_prism_cone(tile_center + Vector3(0.30f, 0.0f, -0.26f), 0.08f, 0.055f, 0.88f, 8, dark_brick, 0.0f, 0.15f);
			} else if (gfx == 3 || gfx == 4) {
				// Huge black coal stockpile mounds + wooden bunker wall
				b.add_box(tile_center + Vector3(0, 0.07f, 0.40f), Vector3(0.88f, 0.14f, 0.06f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.40f, 0.07f, 0), Vector3(0.06f, 0.14f, 0.84f), timber_wall, 4.0f, 0.8f);
				Color coal(0.11f, 0.11f, 0.13f);
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.10f), 0.30f, 0.04f, 0.36f, 7, coal, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.16f, 0,  0.14f), 0.28f, 0.04f, 0.30f, 7, coal, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.14f, 0, -0.18f), 0.22f, 0.03f, 0.24f, 6, ShadeCol(coal, 1.15f), 7.0f, 0.0f);
			} else {
				// Coal tipple / conveyor gantry / office shed
				b.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.70f, 0.44f, 0.64f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.44f, 0), 0.74f, 0.68f, 0.16f, true, slate_roof, 2.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.44f, 0.12f, 0.22f), tile_center + Vector3(0.32f, 0.48f, -0.16f), 0.16f, 0.07f, dark_steel, 5.0f, 0.8f);
			}
			break;
		}

		case 1: { // Power Station (gfx 7..10): cooling tower, turbine hall + tall stacks, coal crusher, transformer yard
			if (gfx == 7) {
				// Monumental hyperbolic concrete cooling tower on diagonal stilts
				b.add_prism_cone(tile_center, 0.42f, 0.34f, 0.14f, 12, dark_steel, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 0.14f, 0), 0.36f, 0.24f, 0.68f, 12, concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 0.82f, 0), 0.24f, 0.29f, 0.32f, 12, ShadeCol(concrete, 1.04f), 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 1.12f, 0), 0.24f, 0.24f, 0.025f, 12, Color(0.10f, 0.10f, 0.12f), 5.0f, 0.1f);
			} else if (gfx == 8) {
				// Brick & glass turbine hall + twin towering red/white smokestacks
				b.add_box(tile_center + Vector3(0, 0.30f, 0.06f), Vector3(0.84f, 0.60f, 0.68f), brick, 0.0f, 0.15f);
				b.add_box(tile_center + Vector3(0, 0.64f, 0.06f), Vector3(0.74f, 0.08f, 0.56f), slate_roof, 2.0f, 0.8f);
				for (int s = -1; s <= 1; s += 2) {
					Vector3 sb = tile_center + Vector3(s * 0.22f, 0.58f, -0.24f);
					b.add_prism_cone(sb, 0.085f, 0.065f, 0.52f, 8, concrete, 5.0f, 0.1f);
					b.add_prism_cone(sb + Vector3(0, 0.52f, 0), 0.065f, 0.055f, 0.16f, 8, hazard_red, 0.0f, 0.45f);
					b.add_prism_cone(sb + Vector3(0, 0.68f, 0), 0.055f, 0.048f, 0.12f, 8, white_tank, 0.0f, 0.45f);
				}
			} else if (gfx == 9) {
				// Boiler house + coal bunker & feed conveyor
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.76f, 0.48f, 0.72f), Color(0.52f, 0.50f, 0.48f), 5.0f, 0.1f);
				b.add_beam(tile_center + Vector3(-0.42f, 0.12f, 0.34f), tile_center + Vector3(0.24f, 0.52f, -0.18f), 0.18f, 0.08f, dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(-0.26f, 0, 0.26f), 0.22f, 0.04f, 0.22f, 6, Color(0.12f, 0.12f, 0.14f), 7.0f, 0.0f);
			} else {
				// High-voltage electrical transformer substation + pylons & glowing insulators
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.86f, 0.08f, 0.86f), Color(0.50f, 0.52f, 0.54f), 5.0f, 0.1f);
				for (int i = -1; i <= 1; i += 2) {
					b.add_box(tile_center + Vector3(i * 0.22f, 0.20f, 0.14f), Vector3(0.24f, 0.24f, 0.26f), Color(0.36f, 0.42f, 0.38f), 5.0f, 0.8f);
					b.add_prism_cone(tile_center + Vector3(i * 0.22f, 0.32f, 0.14f), 0.03f, 0.02f, 0.14f, 6, sky_glass, 6.0f, 0.2f);
					b.add_box(tile_center + Vector3(i * 0.32f, 0.34f, -0.22f), Vector3(0.05f, 0.60f, 0.05f), steel, 5.0f, 0.8f);
				}
				b.add_beam(tile_center + Vector3(-0.34f, 0.60f, -0.22f), tile_center + Vector3(0.34f, 0.60f, -0.22f), 0.04f, 0.04f, steel, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.22f, 0.46f, 0.14f), tile_center + Vector3(-0.22f, 0.58f, -0.22f), 0.02f, 0.02f, hazard_yellow, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3( 0.22f, 0.46f, 0.14f), tile_center + Vector3( 0.22f, 0.58f, -0.22f), 0.02f, 0.02f, hazard_yellow, 5.0f, 0.8f);
			}
			break;
		}

		case 2: { // SAWMILL (gfx 11..15): Saw hall + log intake roller + sawdust cyclone, kiln, open plank shed, raw log piles, sawdust mound!
			if (gfx == 11) {
				// Main Timber Saw Hall: dark plank walls, corrugated roof, cyclone sawdust collector, log-intake conveyor with bark log entering!
				b.add_box(tile_center + Vector3(0.06f, 0.24f, 0), Vector3(0.68f, 0.48f, 0.72f), timber_wall, 4.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0.06f, 0.48f, 0), 0.78f, 0.78f, 0.22f, true, rust_steel, 2.0f, 0.8f, &timber_wall, 4.0f, 0.8f);
				// Intake roller chute + raw timber log entering west doorway
				b.add_beam(tile_center + Vector3(-0.46f, 0.10f, 0.0f), tile_center + Vector3(-0.18f, 0.18f, 0.0f), 0.22f, 0.05f, dark_steel, 5.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(-0.46f, 0.19f, 0.0f), tile_center + Vector3(-0.16f, 0.24f, 0.0f), 0.065f, 8, bark_brown, 4.0f, 0.2f, &lumber_blonde, 4.0f, 0.7f);
				// Galvanized steel sawdust cyclone hopper on roof side
				b.add_prism_cone(tile_center + Vector3(0.28f, 0.54f, -0.24f), 0.04f, 0.13f, 0.24f, 8, steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0.28f, 0.78f, -0.24f), 0.13f, 0.13f, 0.16f, 8, steel, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3(0.10f, 0.62f, -0.12f), tile_center + Vector3(0.28f, 0.86f, -0.24f), 0.06f, 0.06f, steel, 5.0f, 0.8f);
			} else if (gfx == 12) {
				// Brick Timber Drying Kiln Shed + twin silver kiln exhaust vents + golden board stacks (no house windows)
				b.add_box(tile_center + Vector3(-0.08f, 0.20f, -0.06f), Vector3(0.62f, 0.40f, 0.56f), Color(0.58f, 0.30f, 0.22f), 7.0f, 0.0f);
				b.add_pitched_roof(tile_center + Vector3(-0.08f, 0.40f, -0.06f), 0.68f, 0.62f, 0.18f, true, slate_roof, 2.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(-0.20f, 0.48f, -0.06f), 0.045f, 0.045f, 0.24f, 8, steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3( 0.04f, 0.48f, -0.06f), 0.045f, 0.045f, 0.24f, 8, steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0.16f, 0.10f, 0.26f), Vector3(0.42f, 0.16f, 0.20f), lumber_blonde, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.24f, 0.08f, 0.28f), Vector3(0.28f, 0.12f, 0.18f), ShadeCol(lumber_blonde, 0.90f), 4.0f, 0.8f);
			} else if (gfx == 13) {
				// Open-Sided Covered Lumber Storage Shed (posts + corrugated roof over golden sawn plank stacks)
				for (int px = -1; px <= 1; px += 2) {
					for (int pz = -1; pz <= 1; pz += 2) {
						b.add_box(tile_center + Vector3(px * 0.34f, 0.20f, pz * 0.34f), Vector3(0.05f, 0.40f, 0.05f), timber_wall, 4.0f, 0.8f);
					}
				}
				b.add_pitched_roof(tile_center + Vector3(0, 0.40f, 0), 0.86f, 0.86f, 0.16f, true, rust_steel, 2.0f, 0.8f);
				for (int tier = 0; tier < 3; tier++) {
					float y = 0.06f + tier * 0.09f;
					b.add_box(tile_center + Vector3(0, y, -0.14f), Vector3(0.56f, 0.065f, 0.22f), lumber_blonde, 4.0f, 0.8f);
					b.add_box(tile_center + Vector3(0, y,  0.14f), Vector3(0.56f, 0.065f, 0.22f), ShadeCol(lumber_blonde, 0.92f), 4.0f, 0.8f);
				}
			} else if (gfx == 14) {
				// Raw Felled Timber Log Yard (pyramids of horizontal round bark logs with bright cut wood ends!)
				AddLogStack(b, tile_center + Vector3(0, 0, -0.20f), 0.72f, 0.058f, true, bark_brown, lumber_blonde, 3);
				AddLogStack(b, tile_center + Vector3(0, 0,  0.22f), 0.68f, 0.055f, true, bark_brown, lumber_blonde, 3);
			} else {
				// Golden Sawdust Pile + Sawn Timber Stacks + Wooden Yard Fence
				Color sawdust(0.86f, 0.74f, 0.40f);
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.12f), 0.30f, 0.03f, 0.34f, 8, sawdust, 4.0f, 0.2f);
				b.add_box(tile_center + Vector3(0.22f, 0.09f, 0.16f), Vector3(0.32f, 0.18f, 0.36f), lumber_blonde, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(-0.22f, 0.06f, 0.28f), Vector3(0.28f, 0.12f, 0.18f), timber_wall, 4.0f, 0.8f);
			}
			break;
		}

		case 3: { // Forest (gfx 16..17): Managed timber stand + occasional logging clearings with stumps & felled logs
			bool is_clearing = ((rnd % 5) == 0);
			if (td.construction_stage < 3) {
				// Growing sapling pines
				for (int i = 0; i < 3; i++) {
					Vector3 bp = Vector3(x0 + 0.25f + i * 0.24f, BilinearHeight(td, 0.25f + i * 0.24f, 0.5f, false), z0 + 0.35f + (i % 2) * 0.28f);
					b.add_prism_cone(bp, 0.08f, 0.005f, 0.20f + td.construction_stage * 0.06f, 6, Color(0.14f, 0.38f, 0.14f), 3.0f, 0.3f);
				}
			} else if (is_clearing) {
				// Tree stumps + felled log stack waiting for timber trucks
				for (int s = 0; s < 3; s++) {
					float sx = 0.22f + s * 0.26f, sz = (s % 2 == 0) ? 0.26f : 0.72f;
					Vector3 sp(x0 + sx, BilinearHeight(td, sx, sz, true), z0 + sz);
					b.add_cylinder_h(sp, sp + Vector3(0, 0.09f, 0), 0.065f, 7, bark_brown, 4.0f, 0.2f, &lumber_blonde, 4.0f, 0.7f);
				}
				AddLogStack(b, tile_center + Vector3(0, 0, -0.02f), 0.56f, 0.052f, (rnd & 1) != 0, bark_brown, lumber_blonde, 2);
			} else {
				// 4 dense tall harvestable commercial conifers
				static constexpr float kOff[4][2] = {{-0.23f, -0.21f}, {0.22f, 0.22f}, {-0.21f, 0.23f}, {0.23f, -0.20f}};
				for (int ti = 0; ti < 4; ti++) {
					uint32_t trnd = HashTileCoord(tx, ty, static_cast<uint32_t>(ti + 7));
					float u = std::clamp(0.5f + kOff[ti][0], 0.12f, 0.88f);
					float v = std::clamp(0.5f + kOff[ti][1], 0.12f, 0.88f);
					Vector3 base(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					float sc = 0.92f + ((trnd >> 8) & 15) / 30.0f;
					float rot0 = static_cast<float>((trnd >> 16) & 63) * 0.1f;
					b.add_prism_cone(base, 0.045f * sc, 0.022f * sc, 0.42f * sc, 6, bark_brown, 4.0f, 0.2f);
					Color leaf = (climate == Godot3DClimate::Arctic && td.ground_kind == 4)
						? Color(0.18f, 0.38f, 0.32f)
						: Color(0.09f, 0.29f, 0.12f);
					b.add_prism_cone(base + Vector3(0, 0.16f * sc, 0), 0.20f * sc, 0.05f * sc, 0.26f * sc, 8, ShadeCol(leaf, 0.88f), 3.0f, 0.2f, rot0);
					b.add_prism_cone(base + Vector3(0, 0.30f * sc, 0), 0.16f * sc, 0.03f * sc, 0.24f * sc, 8, leaf, 3.0f, 0.4f, rot0 + 0.4f);
					b.add_prism_cone(base + Vector3(0, 0.44f * sc, 0), 0.10f * sc, 0.004f, 0.20f * sc, 6, ShadeCol(leaf, 1.14f), 3.0f, 0.7f, rot0 + 0.8f);
				}
			}
			break;
		}

		case 4: { // OIL REFINERY (gfx 18..23): storage tanks, fractional distillation towers, overhead pipe rack, Horton LPG spheres, flare stack, control gantry!
			if (gfx == 18) {
				// Floating-roof cylindrical crude storage tank inside concrete bund
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.90f, 0.08f, 0.90f), Color(0.56f, 0.56f, 0.54f), 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0, 0.08f, 0), 0.36f, 0.36f, 0.38f, 12, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.34f, 0), 0.366f, 0.366f, 0.05f, 12, hazard_red, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.46f, 0), 0.37f, 0.04f, 0.08f, 12, steel, 5.0f, 0.8f);
			} else if (gfx == 19) {
				// Twin Silver Fractional Distillation & Catalytic Cracking Towers + catwalk rings & exchanger drums
				for (int i = 0; i < 2; i++) {
					Vector3 tp = tile_center + Vector3(i == 0 ? -0.18f : 0.20f, 0, i == 0 ? -0.12f : 0.16f);
					float th = (i == 0) ? 1.24f : 1.02f;
					float r = (i == 0) ? 0.14f : 0.115f;
					b.add_prism_cone(tp, r, r, th, 10, white_tank, 5.0f, 0.8f);
					b.add_prism_cone(tp + Vector3(0, th, 0), r, 0.02f, 0.08f, 10, steel, 5.0f, 0.8f);
					// Walkways / tray rings around tower
					b.add_prism_cone(tp + Vector3(0, th * 0.45f, 0), r + 0.04f, r + 0.04f, 0.03f, 10, dark_steel, 5.0f, 0.8f);
					b.add_prism_cone(tp + Vector3(0, th * 0.78f, 0), r + 0.04f, r + 0.04f, 0.03f, 10, hazard_yellow, 5.0f, 0.8f);
				}
				b.add_cylinder_h(tile_center + Vector3(-0.34f, 0.20f, 0.24f), tile_center + Vector3(0.06f, 0.20f, 0.24f), 0.09f, 8, steel, 5.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.18f, 0.82f, -0.12f), tile_center + Vector3(0.20f, 0.82f, 0.16f), 0.05f, 0.05f, steel, 5.0f, 0.8f);
			} else if (gfx == 20) {
				// Overhead Steel Pipe Rack + Horizontal Process Drums & Valve Manifold
				b.add_box(tile_center + Vector3(-0.34f, 0.24f, 0), Vector3(0.06f, 0.48f, 0.68f), dark_steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3( 0.34f, 0.24f, 0), Vector3(0.06f, 0.48f, 0.68f), dark_steel, 5.0f, 0.8f);
				for (int p = -1; p <= 1; p++) {
					Color pc = (p == 0) ? hazard_yellow : white_tank;
					b.add_cylinder_h(tile_center + Vector3(-0.48f, 0.42f, p * 0.16f), tile_center + Vector3(0.48f, 0.42f, p * 0.16f), 0.055f, 8, pc, 5.0f, 0.8f);
				}
				b.add_cylinder_h(tile_center + Vector3(-0.24f, 0.14f, 0.18f), tile_center + Vector3(0.24f, 0.14f, 0.18f), 0.11f, 8, steel, 5.0f, 0.8f);
			} else if (gfx == 21) {
				// Iconic Gleaming White LPG Horton Spherical Pressure Tank on 6 steel legs
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.84f, 0.08f, 0.84f), Color(0.54f, 0.54f, 0.54f), 5.0f, 0.1f);
				Vector3 sc = tile_center + Vector3(0, 0.42f, 0);
				for (int leg = 0; leg < 6; leg++) {
					float a = (2.0f * kPi * leg) / 6.0f;
					b.add_box(Vector3(tile_center.x + std::cos(a) * 0.30f, tile_center.y + 0.24f, tile_center.z + std::sin(a) * 0.30f),
						Vector3(0.045f, 0.42f, 0.045f), steel, 5.0f, 0.8f);
				}
				b.add_sphere_tank(sc, 0.31f, 0.30f, 0.31f, 12, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.40f, 0), 0.33f, 0.33f, 0.04f, 12, hazard_red, 0.0f);
			} else if (gfx == 22) {
				// Tall Lattice Refinery Flare Stack with glowing orange flame!
				b.add_box(tile_center + Vector3(0, 0.14f, -0.18f), Vector3(0.54f, 0.28f, 0.44f), Color(0.45f, 0.46f, 0.48f), 5.0f, 0.1f);
				Vector3 fc = tile_center + Vector3(0.08f, 0, 0.12f);
				b.add_prism_cone(fc, 0.14f, 0.045f, 1.32f, 4, dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(fc + Vector3(0, 0.04f, 0), 0.055f, 0.032f, 1.38f, 8, steel, 5.0f, 0.8f);
				b.add_box(fc + Vector3(0, 1.44f, 0), Vector3(0.09f, 0.14f, 0.09f), Color(1.0f, 0.56f, 0.12f), 6.0f, 0.9f);
				b.add_box(fc + Vector3(0, 1.54f, 0), Vector3(0.05f, 0.08f, 0.05f), Color(1.0f, 0.88f, 0.30f), 6.0f, 0.9f);
			} else {
				// Refinery Control Room + Truck/Rail Tanker Loading Gantry
				b.add_box(tile_center + Vector3(-0.14f, 0.20f, -0.14f), Vector3(0.56f, 0.40f, 0.52f), concrete, 1.0f, 0.2f);
				b.add_box(tile_center + Vector3(0.22f, 0.26f, 0.20f), Vector3(0.40f, 0.04f, 0.42f), hazard_yellow, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0.22f, 0.13f, 0.20f), Vector3(0.06f, 0.26f, 0.06f), dark_steel, 5.0f, 0.8f);
			}
			break;
		}

		case 5: { // Offshore Oil Rig (gfx 24..28): yellow steel jacket legs above ocean + deck + derrick/helipad/quarters/crane/flare
			float dy = tile_center.y + 0.34f;
			Vector3 deck_c(tile_center.x, dy, tile_center.z);
			// Yellow jacket legs into sea + main steel deck grating
			for (int lx = -1; lx <= 1; lx += 2) {
				for (int lz = -1; lz <= 1; lz += 2) {
					b.add_box(Vector3(tile_center.x + lx * 0.36f, tile_center.y + 0.06f, tile_center.z + lz * 0.36f),
						Vector3(0.08f, 0.58f, 0.08f), hazard_yellow, 5.0f, 0.8f);
				}
			}
			b.add_box(deck_c, Vector3(0.98f, 0.09f, 0.98f), dark_steel, 5.0f, 0.8f);

			if (gfx == 24) {
				// Helipad Deck with white/yellow safety ring & red beacons
				b.add_prism_cone(deck_c + Vector3(0, 0.045f, 0), 0.46f, 0.46f, 0.03f, 8, Color(0.20f, 0.22f, 0.25f), 5.0f, 0.8f);
				b.add_box(deck_c + Vector3(-0.10f, 0.08f, 0), Vector3(0.05f, 0.015f, 0.34f), Color(0.94f, 0.94f, 0.95f), 0.0f);
				b.add_box(deck_c + Vector3( 0.10f, 0.08f, 0), Vector3(0.05f, 0.015f, 0.34f), Color(0.94f, 0.94f, 0.95f), 0.0f);
				b.add_box(deck_c + Vector3(0, 0.08f, 0), Vector3(0.20f, 0.015f, 0.05f), Color(0.94f, 0.94f, 0.95f), 0.0f);
			} else if (gfx == 25) {
				// Towering red & white Offshore Drilling Derrick + drill pipe string
				b.add_prism_cone(deck_c + Vector3(0, 0.04f, 0), 0.30f, 0.15f, 0.65f, 4, hazard_red, 5.0f, 0.8f);
				b.add_prism_cone(deck_c + Vector3(0, 0.69f, 0), 0.15f, 0.06f, 0.65f, 4, white_tank, 5.0f, 0.8f);
				b.add_box(deck_c + Vector3(0, 1.38f, 0), Vector3(0.14f, 0.08f, 0.14f), hazard_red, 5.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(0, -0.22f, 0), deck_c + Vector3(0, 0.60f, 0), 0.035f, 8, steel, 5.0f, 0.8f);
			} else if (gfx == 26) {
				// White & orange marine Crew Quarters + wheelhouse + orange lifeboat
				b.add_box(deck_c + Vector3(0, 0.24f, 0), Vector3(0.76f, 0.38f, 0.72f), white_tank, 0.0f, 0.45f);
				b.add_box(deck_c + Vector3(0, 0.46f, 0), Vector3(0.56f, 0.14f, 0.52f), Color(0.95f, 0.46f, 0.12f), 0.0f);
				b.add_box(deck_c + Vector3(0.42f, 0.12f, 0.22f), Vector3(0.10f, 0.10f, 0.28f), Color(0.96f, 0.38f, 0.10f), 0.0f);
			} else if (gfx == 27) {
				// Offshore Pedestal Crane + stacked drill pipes
				b.add_box(deck_c + Vector3(-0.20f, 0.26f, -0.20f), Vector3(0.16f, 0.42f, 0.16f), hazard_yellow, 5.0f, 0.8f);
				b.add_beam(deck_c + Vector3(-0.20f, 0.44f, -0.20f), deck_c + Vector3(0.38f, 0.86f, 0.34f), 0.06f, 0.06f, hazard_yellow, 5.0f, 0.8f);
				b.add_cylinder_h(deck_c + Vector3(-0.20f, 0.10f, 0.22f), deck_c + Vector3(0.32f, 0.10f, 0.22f), 0.045f, 8, rust_steel, 5.0f, 0.8f);
			} else {
				// Separator tanks + cantilevered over-water flare boom
				b.add_cylinder_h(deck_c + Vector3(-0.28f, 0.16f, -0.14f), deck_c + Vector3(0.24f, 0.16f, -0.14f), 0.11f, 8, white_tank, 5.0f, 0.8f);
				b.add_beam(deck_c + Vector3(0, 0.16f, 0.12f), deck_c + Vector3(0.58f, 0.62f, 0.56f), 0.05f, 0.05f, dark_steel, 5.0f, 0.8f);
				b.add_box(deck_c + Vector3(0.60f, 0.66f, 0.58f), Vector3(0.08f, 0.11f, 0.08f), Color(1.0f, 0.55f, 0.12f), 6.0f, 0.9f);
			}
			break;
		}

		case 6:    // Factory (Temperate)
		case 23: { // Tropic Factory (gfx 39..42, 121..124)
			int sub = (itype == 6) ? (gfx - 39) : (gfx - 121);
			if (sub <= 0) {
				// Brick manufacturing hall with twin sawtooth glass skylights
				b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.86f, 0.52f, 0.82f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(-0.21f, 0.52f, 0), 0.42f, 0.82f, 0.18f, false, slate_roof, 2.0f, 0.8f, &brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3( 0.21f, 0.52f, 0), 0.42f, 0.82f, 0.18f, false, sky_glass, 6.0f, 0.2f, &brick, 0.0f, 0.15f);
			} else if (sub == 1) {
				// Boiler plant + tall banded brick smokestack + steam pipes
				b.add_box(tile_center + Vector3(-0.08f, 0.24f, 0.06f), Vector3(0.68f, 0.48f, 0.68f), dark_brick, 0.0f, 0.15f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0.0f, -0.22f), 0.10f, 0.06f, 1.08f, 8, brick, 0.0f, 0.15f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0.96f, -0.22f), 0.068f, 0.068f, 0.10f, 8, white_tank, 0.0f, 0.45f);
			} else if (sub == 2) {
				// Shipping / receiving warehouse bays + stacked wooden crates
				b.add_box(tile_center + Vector3(0, 0.22f, -0.08f), Vector3(0.84f, 0.44f, 0.64f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.44f, -0.08f), 0.86f, 0.66f, 0.14f, true, slate_roof, 2.0f, 0.52f);
				b.add_box(tile_center + Vector3(-0.22f, 0.08f, 0.30f), Vector3(0.16f, 0.14f, 0.16f), lumber_blonde, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3( 0.08f, 0.08f, 0.30f), Vector3(0.16f, 0.14f, 0.16f), Color(0.62f, 0.44f, 0.28f), 4.0f, 0.8f);
			} else {
				// Factory administration & water tower on trestle
				b.add_box(tile_center + Vector3(-0.14f, 0.28f, 0), Vector3(0.54f, 0.56f, 0.66f), Color(0.76f, 0.68f, 0.56f), 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(0.26f, 0.48f, 0.22f), Vector3(0.20f, 0.18f, 0.20f), steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0.26f, 0.22f, 0.22f), Vector3(0.14f, 0.36f, 0.14f), dark_steel, 5.0f, 0.8f);
			}
			break;
		}

		case 7: { // Printing Works (gfx 43..46): modern press halls, giant white newsprint paper reels, CMYK ink tanks
			int sub = gfx - 43;
			Color press_cream(0.86f, 0.84f, 0.78f);
			Color press_blue(0.22f, 0.40f, 0.68f);
			if (sub <= 0) {
				b.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.84f, 0.56f, 0.78f), press_cream, 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(0, 0.58f, 0), Vector3(0.86f, 0.06f, 0.80f), press_blue, 2.0f, 0.8f);
			} else if (sub == 1) {
				// Stacked giant white cylindrical newsprint paper rolls + shipping shed
				b.add_box(tile_center + Vector3(0, 0.18f, -0.18f), Vector3(0.80f, 0.36f, 0.42f), press_cream, 0.0f, 0.45f);
				for (int i = 0; i < 3; i++) {
					Vector3 p = tile_center + Vector3(-0.24f + i * 0.24f, 0.10f, 0.20f);
					b.add_cylinder_h(p + Vector3(0, 0, -0.12f), p + Vector3(0, 0, 0.12f), 0.095f, 10, white_tank, 4.0f, 0.7f, &lumber_blonde, 4.0f, 0.7f);
				}
			} else if (sub == 2) {
				// Cyan/Magenta/Yellow/Black ink storage tanks
				static const Color kCmyk[4] = {
					Color(0.16f, 0.68f, 0.86f), Color(0.82f, 0.22f, 0.58f), Color(0.92f, 0.80f, 0.18f), Color(0.18f, 0.19f, 0.22f)
				};
				b.add_box(tile_center + Vector3(0, 0.04f, 0), Vector3(0.82f, 0.08f, 0.82f), concrete, 5.0f, 0.1f);
				for (int i = 0; i < 4; i++) {
					float ox = (i % 2 == 0) ? -0.18f : 0.18f;
					float oz = (i < 2) ? -0.18f : 0.18f;
					b.add_prism_cone(tile_center + Vector3(ox, 0.08f, oz), 0.12f, 0.12f, 0.44f, 8, kCmyk[i], 5.0f, 0.8f);
				}
			} else {
				// Modern glass-and-concrete publishing office annex + dispatch loading dock
				b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.72f, 0.52f, 0.72f), press_blue, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.74f, 0.18f, 0.74f), sky_glass, 6.0f, 0.2f);
				b.add_box(tile_center + Vector3(0, 0.54f, 0), Vector3(0.76f, 0.05f, 0.76f), press_cream, 5.0f, 0.1f);
			}
			break;
		}

		case 8: { // Steel Mill (gfx 52..57): Blast furnace with glowing molten core, Cowper hot-blast stoves, rolling hall, gantry & steel coils!
			if (gfx == 52) {
				// Blast Furnace Tower + glowing orange molten hearth + skip hoist
				b.add_box(tile_center + Vector3(0, 0.12f, 0), Vector3(0.84f, 0.24f, 0.84f), dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.24f, 0), 0.32f, 0.22f, 0.72f, 10, rust_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.96f, 0), 0.24f, 0.14f, 0.32f, 10, dark_steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.18f, 0.42f), Vector3(0.32f, 0.18f, 0.05f), Color(1.0f, 0.45f, 0.08f), 6.0f, 0.9f);
			} else if (gfx == 53) {
				// Trio of Hot-Blast Cowper Stoves + tall soot chimney
				for (int i = 0; i < 3; i++) {
					Vector3 p = tile_center + Vector3(-0.24f + i * 0.24f, 0, -0.06f);
					b.add_prism_cone(p, 0.105f, 0.105f, 0.76f, 10, rust_steel, 5.0f, 0.8f);
					b.add_sphere_tank(p + Vector3(0, 0.76f, 0), 0.105f, 0.10f, 0.105f, 10, dark_steel, 5.0f, 0.8f);
				}
				b.add_prism_cone(tile_center + Vector3(0.24f, 0, 0.28f), 0.09f, 0.06f, 1.15f, 8, dark_brick, 0.0f, 0.15f);
			} else if (gfx == 54 || gfx == 55) {
				// Long Dark Iron Rolling Mill Hall + glowing roof vent monitor
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.88f, 0.48f, 0.84f), dark_steel, 2.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0), 0.90f, 0.86f, 0.16f, true, Color(0.32f, 0.34f, 0.38f), 2.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.62f, 0), Vector3(0.60f, 0.06f, 0.14f), Color(1.0f, 0.48f, 0.10f), 6.0f, 0.9f);
			} else {
				// Yellow Overhead Gantry Bridge Crane + rows of gleaming Steel Coils!
				for (int sx = -1; sx <= 1; sx += 2) {
					b.add_box(tile_center + Vector3(sx * 0.38f, 0.28f, -0.34f), Vector3(0.06f, 0.56f, 0.06f), hazard_yellow, 5.0f, 0.8f);
					b.add_box(tile_center + Vector3(sx * 0.38f, 0.28f,  0.34f), Vector3(0.06f, 0.56f, 0.06f), hazard_yellow, 5.0f, 0.8f);
				}
				b.add_beam(tile_center + Vector3(-0.38f, 0.54f, 0), tile_center + Vector3(0.38f, 0.54f, 0), 0.10f, 0.08f, hazard_yellow, 5.0f, 0.8f);
				for (int c = 0; c < 3; c++) {
					Vector3 cp = tile_center + Vector3(-0.22f + c * 0.22f, 0.095f, 0);
					b.add_cylinder_h(cp + Vector3(0, 0, -0.22f), cp + Vector3(0, 0, 0.22f), 0.09f, 10, steel, 5.0f, 0.8f);
				}
			}
			break;
		}

		case 9:    // Farm
		case 24: { // Tropic Farm (gfx 33..38): red barn, white grain silos, farmhouse, fenced cattle paddock, hay barn, windmill
			if (gfx == 33) {
				// Iconic Big Red Timber Barn with white trim & dark slate roof
				Color barn_red(0.70f, 0.22f, 0.16f);
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.72f, 0.48f, 0.78f), barn_red, 4.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0), 0.78f, 0.82f, 0.26f, false, slate_roof, 2.0f, 0.52f, &barn_red, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.16f, 0.395f), Vector3(0.28f, 0.28f, 0.02f), Color(0.92f, 0.90f, 0.86f), 4.0f, 0.8f);
			} else if (gfx == 34) {
				// Twin White Grain Silos with red dome tops + chute
				for (int s = 0; s < 2; s++) {
					Vector3 sp = tile_center + Vector3(s == 0 ? -0.18f : 0.20f, 0, s == 0 ? -0.12f : 0.14f);
					float sh = (s == 0) ? 0.70f : 0.58f;
					b.add_prism_cone(sp, 0.15f, 0.15f, sh, 10, white_tank, 5.0f, 0.1f);
					b.add_prism_cone(sp + Vector3(0, sh, 0), 0.155f, 0.01f, 0.14f, 10, Color(0.74f, 0.24f, 0.18f), 2.0f, 0.8f);
				}
			} else if (gfx == 35) {
				// Farmhouse with terracotta roof & chimney
				Color stucco(0.86f, 0.80f, 0.68f);
				b.add_box(tile_center + Vector3(0, 0.20f, 0), Vector3(0.56f, 0.40f, 0.52f), stucco, 0.0f, 0.45f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.40f, 0), 0.62f, 0.58f, 0.20f, true, Color(0.62f, 0.28f, 0.20f), 2.0f, 0.15f, &stucco, 0.0f, 0.45f);
				b.add_box(tile_center + Vector3(0.16f, 0.54f, -0.12f), Vector3(0.08f, 0.18f, 0.08f), brick, 0.0f, 0.15f);
			} else if (gfx == 36) {
				// Wooden Fenced Livestock Paddock + watering trough + grazing cows
				b.add_beam(tile_center + Vector3(-0.40f, 0.08f, -0.40f), tile_center + Vector3( 0.40f, 0.08f, -0.40f), 0.04f, 0.05f, timber_wall, 4.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.40f, 0.08f,  0.40f), tile_center + Vector3( 0.40f, 0.08f,  0.40f), 0.04f, 0.05f, timber_wall, 4.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.40f, 0.08f, -0.40f), tile_center + Vector3(-0.40f, 0.08f,  0.40f), 0.04f, 0.05f, timber_wall, 4.0f, 0.8f);
				b.add_beam(tile_center + Vector3( 0.40f, 0.08f, -0.40f), tile_center + Vector3( 0.40f, 0.08f,  0.40f), 0.04f, 0.05f, timber_wall, 4.0f, 0.8f);
				for (int c = 0; c < 3; c++) {
					Vector3 cp = tile_center + Vector3(-0.20f + c * 0.20f, 0.05f, (c % 2 == 0) ? -0.14f : 0.16f);
					b.add_box(cp, Vector3(0.11f, 0.08f, 0.07f), (c == 1) ? Color(0.45f, 0.28f, 0.16f) : Color(0.90f, 0.88f, 0.84f), 0.0f);
				}
			} else if (gfx == 37) {
				// Hay Shed + Golden Cylindrical Hay Bales
				Color hay(0.84f, 0.68f, 0.24f);
				b.add_cylinder_h(tile_center + Vector3(-0.20f, 0.08f, -0.18f), tile_center + Vector3(-0.02f, 0.08f, -0.18f), 0.085f, 8, hay, 4.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3( 0.14f, 0.08f,  0.16f), tile_center + Vector3( 0.32f, 0.08f,  0.16f), 0.085f, 8, hay, 4.0f, 0.8f);
				b.add_cylinder_h(tile_center + Vector3(-0.18f, 0.08f,  0.18f), tile_center + Vector3( 0.00f, 0.08f,  0.18f), 0.085f, 8, ShadeCol(hay, 0.92f), 4.0f, 0.8f);
			} else {
				// Farm lattice Windmill with 4-arm rotor vanes + green crop garden beds
				Vector3 wm = tile_center + Vector3(-0.18f, 0, -0.18f);
				b.add_prism_cone(wm, 0.14f, 0.04f, 0.68f, 4, steel, 5.0f, 0.8f);
				Vector3 hub = wm + Vector3(0, 0.68f, -0.05f);
				b.add_beam(hub + Vector3(-0.16f, -0.16f, 0), hub + Vector3(0.16f, 0.16f, 0), 0.032f, 0.015f, white_tank, 5.0f, 0.8f);
				b.add_beam(hub + Vector3(-0.16f,  0.16f, 0), hub + Vector3(0.16f, -0.16f, 0), 0.032f, 0.015f, white_tank, 5.0f, 0.8f);
				// Wooden garden bed rows
				b.add_box(tile_center + Vector3(0.18f, 0.04f,  0.16f), Vector3(0.36f, 0.06f, 0.14f), Color(0.22f, 0.48f, 0.16f), 3.0f);
				b.add_box(tile_center + Vector3(0.18f, 0.04f, -0.04f), Vector3(0.36f, 0.06f, 0.14f), Color(0.26f, 0.54f, 0.18f), 3.0f);
			}
			break;
		}

		case 10: { // Copper Ore Mine (gfx 47..51): red/ochre headframe, smelter stack, verdigris green-teal & copper ore mounds
			if (gfx == 47 || gfx == 48) {
				Vector3 top_c = tile_center + Vector3(0, 0.98f, 0);
				for (int sx = -1; sx <= 1; sx += 2) {
					for (int sz = -1; sz <= 1; sz += 2) {
						b.add_beam(tile_center + Vector3(sx * 0.28f, 0, sz * 0.28f), top_c, 0.05f, 0.05f, rust_steel, 5.0f, 0.8f);
					}
				}
				b.add_box(top_c, Vector3(0.24f, 0.16f, 0.24f), brick, 2.0f, 0.8f);
			} else if (gfx == 49) {
				// Copper Smelter Stack & Furnace House
				b.add_box(tile_center + Vector3(-0.08f, 0.22f, 0), Vector3(0.66f, 0.44f, 0.68f), brick, 0.0f, 0.15f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0, -0.22f), 0.09f, 0.055f, 0.96f, 8, brick, 0.0f, 0.15f);
			} else {
				// Oxidized turquoise-verdigris & reddish-copper ore heaps + crusher shed
				b.add_prism_cone(tile_center + Vector3(-0.18f, 0, -0.12f), 0.26f, 0.04f, 0.30f, 7, Color(0.32f, 0.58f, 0.48f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.14f), 0.26f, 0.04f, 0.28f, 7, Color(0.68f, 0.36f, 0.20f), 7.0f, 0.0f);
			}
			break;
		}

		case 11: { // Oil Wells (gfx 29..32): Classic nodding-donkey pumpjack!
			b.add_box(tile_center + Vector3(0, 0.03f, 0), Vector3(0.76f, 0.06f, 0.56f), concrete, 5.0f, 0.1f);
			// Black/yellow A-frame Samson post
			b.add_beam(tile_center + Vector3(-0.16f, 0.05f, -0.10f), tile_center + Vector3(-0.02f, 0.48f, 0), 0.045f, 0.045f, dark_steel, 5.0f, 0.8f);
			b.add_beam(tile_center + Vector3( 0.16f, 0.05f, -0.10f), tile_center + Vector3(-0.02f, 0.48f, 0), 0.045f, 0.045f, dark_steel, 5.0f, 0.8f);
			// Tilted yellow-and-black Walking Beam
			bool nod = (rnd & 1) != 0;
			Vector3 b0 = tile_center + Vector3(-0.32f, nod ? 0.62f : 0.40f, 0);
			Vector3 b1 = tile_center + Vector3( 0.30f, nod ? 0.36f : 0.58f, 0);
			b.add_beam(b0, b1, 0.07f, 0.065f, hazard_yellow, 5.0f, 0.8f);
			// Curved horsehead & polished vertical drill rod
			b.add_box(b0 + Vector3(-0.02f, -0.06f, 0), Vector3(0.08f, 0.16f, 0.08f), hazard_red, 5.0f, 0.8f);
			b.add_box(Vector3(b0.x, tile_center.y + 0.24f, tile_center.z), Vector3(0.025f, 0.40f, 0.025f), steel, 5.0f, 0.8f);
			// Counterweight motor box & olive green flow tank
			b.add_box(tile_center + Vector3(0.24f, 0.16f, 0), Vector3(0.16f, 0.20f, 0.18f), dark_steel, 5.0f, 0.8f);
			b.add_cylinder_h(tile_center + Vector3(-0.22f, 0.13f, 0.28f), tile_center + Vector3(0.22f, 0.13f, 0.28f), 0.09f, 8, Color(0.26f, 0.42f, 0.28f), 5.0f, 0.8f);
			break;
		}

		case 12:   // Temperate Bank
		case 16: { // Tropic/Arctic Bank (gfx 58..59, 89..90): Neoclassical Marble Columns + Green Copper Dome + Vault Wing
			Color marble(0.88f, 0.86f, 0.80f);
			Color copper_dome(0.28f, 0.56f, 0.48f);
			b.add_box(tile_center + Vector3(0, 0.05f, 0), Vector3(0.86f, 0.10f, 0.86f), Color(0.76f, 0.74f, 0.70f), 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(0, 0.30f, 0), Vector3(0.72f, 0.42f, 0.72f), marble, 7.0f, 0.0f);
			if (gfx == 58 || gfx == 89) {
				// Front classical columns + pediment + copper dome
				for (int c = -2; c <= 2; c++) {
					b.add_prism_cone(tile_center + Vector3(c * 0.14f, 0.10f, 0.38f), 0.032f, 0.028f, 0.38f, 8, marble, 7.0f, 0.0f);
				}
				b.add_pitched_roof(tile_center + Vector3(0, 0.51f, 0.06f), 0.76f, 0.74f, 0.16f, false, copper_dome, 2.0f, 0.52f, &marble, 7.0f, 0.0f);
				b.add_sphere_tank(tile_center + Vector3(0, 0.66f, -0.06f), 0.22f, 0.20f, 0.22f, 10, copper_dome, 2.0f, 0.52f);
			} else {
				b.add_pitched_roof(tile_center + Vector3(0, 0.51f, 0), 0.76f, 0.76f, 0.14f, true, slate_roof, 2.0f, 0.52f);
			}
			break;
		}

		case 13: { // Food Processing Plant (gfx 60..63): Varied clean white/green halls, cold-storage bays, stainless silos & pipe bridges
			Color clean_white(0.88f, 0.89f, 0.90f);
			Color food_green(0.18f, 0.54f, 0.34f);
			if (gfx == 61) {
				// Tall gleaming stainless grain/dairy silos with conical caps & overhead auger bridge
				for (int i = 0; i < 3; i++) {
					Vector3 sp = tile_center + Vector3(-0.24f + i * 0.24f, 0, (i % 2 == 0) ? -0.14f : 0.14f);
					float sh = 0.54f + static_cast<float>(i % 2) * 0.18f;
					b.add_prism_cone(sp, 0.125f, 0.125f, sh, 10, steel, 5.0f, 0.8f);
					b.add_prism_cone(sp + Vector3(0, sh, 0), 0.13f, 0.01f, 0.11f, 10, food_green, 2.0f, 0.8f);
				}
				b.add_beam(tile_center + Vector3(-0.26f, 0.58f, -0.14f), tile_center + Vector3(0.24f, 0.58f, -0.14f), 0.06f, 0.05f, steel, 5.0f, 0.8f);
			} else if (gfx == 62) {
				// Clean boiler chimney & cold-storage loading dock
				b.add_box(tile_center + Vector3(-0.10f, 0.20f, 0), Vector3(0.68f, 0.40f, 0.76f), clean_white, 5.0f, 0.1f);
				b.add_pitched_roof(tile_center + Vector3(-0.10f, 0.40f, 0), 0.70f, 0.78f, 0.14f, false, food_green, 2.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0.28f, 0, -0.24f), 0.075f, 0.05f, 0.92f, 8, steel, 5.0f, 0.8f);
			} else if (gfx == 63) {
				// Packaging hall with pitched green corrugated roof
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.84f, 0.48f, 0.78f), clean_white, 5.0f, 0.1f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0), 0.86f, 0.80f, 0.20f, true, food_green, 2.0f, 0.8f);
			} else {
				// Main processing hall varied across adjacent tiles using rnd
				if ((rnd & 1) == 0) {
					b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.84f, 0.52f, 0.80f), clean_white, 5.0f, 0.1f);
					b.add_box(tile_center + Vector3(0, 0.52f, 0), Vector3(0.86f, 0.06f, 0.82f), food_green, 2.0f, 0.8f);
					b.add_box(tile_center + Vector3(0, 0.58f, 0), Vector3(0.36f, 0.08f, 0.36f), steel, 5.0f, 0.8f);
				} else {
					b.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.86f, 0.36f, 0.82f), clean_white, 5.0f, 0.1f);
					b.add_pitched_roof(tile_center + Vector3(0, 0.36f, 0), 0.88f, 0.84f, 0.16f, (rnd & 2) != 0, food_green, 2.0f, 0.8f);
				}
			}
			break;
		}

		case 14: { // Paper Mill (gfx 64..71): tall digester silos, concrete chimney, long paper halls, woodchip mound & pulpwood logs, white paper reels!
			if (gfx == 64 || gfx == 65) {
				b.add_box(tile_center + Vector3(-0.10f, 0.26f, 0.08f), Vector3(0.64f, 0.52f, 0.68f), concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(0.26f, 0, -0.22f), 0.10f, 0.06f, 1.18f, 8, concrete, 5.0f, 0.1f);
				b.add_prism_cone(tile_center + Vector3(-0.24f, 0, -0.22f), 0.14f, 0.14f, 0.72f, 10, white_tank, 5.0f, 0.8f);
			} else if (gfx == 68 || gfx == 69) {
				// Pale woodchip conical heap + stacks of felled pulpwood logs
				b.add_prism_cone(tile_center + Vector3(-0.16f, 0, -0.14f), 0.30f, 0.03f, 0.36f, 8, lumber_blonde, 4.0f, 0.2f);
				AddLogStack(b, tile_center + Vector3(0.18f, 0, 0.18f), 0.46f, 0.05f, true, bark_brown, lumber_blonde, 3);
			} else if (gfx == 70 || gfx == 71) {
				// Loading bay + stacked giant white paper reels
				b.add_box(tile_center + Vector3(0, 0.20f, -0.16f), Vector3(0.82f, 0.40f, 0.44f), concrete, 5.0f, 0.1f);
				for (int i = 0; i < 3; i++) {
					Vector3 p = tile_center + Vector3(-0.24f + i * 0.24f, 0.10f, 0.22f);
					b.add_cylinder_h(p + Vector3(0, 0, -0.14f), p + Vector3(0, 0, 0.14f), 0.095f, 10, white_tank, 4.0f, 0.7f, &lumber_blonde, 4.0f, 0.7f);
				}
			} else {
				// Long paper-machine hall + pipe bridge
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.86f, 0.48f, 0.76f), Color(0.76f, 0.78f, 0.80f), 0.0f, 0.45f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0), 0.88f, 0.78f, 0.15f, true, Color(0.28f, 0.42f, 0.56f), 2.0f, 0.8f);
			}
			break;
		}

		case 15: { // Gold Mine (gfx 72..88): timber-steel headframe, water-powered stamp mill, elevated sluice flumes & golden tailings
			int sub = gfx - 72;
			if (gfx == 79 || gfx == 88) {
				Vector3 top_c = tile_center + Vector3(0, 1.02f, 0);
				for (int sx = -1; sx <= 1; sx += 2) {
					for (int sz = -1; sz <= 1; sz += 2) {
						b.add_beam(tile_center + Vector3(sx * 0.28f, 0, sz * 0.28f), top_c, 0.055f, 0.055f, timber_wall, 4.0f, 0.8f);
					}
				}
				b.add_box(top_c, Vector3(0.24f, 0.18f, 0.24f), hazard_yellow, 2.0f, 0.8f);
				b.add_cylinder_h(top_c + Vector3(-0.15f, 0.10f, 0), top_c + Vector3(0.15f, 0.10f, 0), 0.12f, 10, dark_steel, 5.0f, 0.8f);
			} else if (sub % 5 == 0) {
				// Stepped timber stamp mill + crusher hopper + stack
				b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.70f, 0.48f, 0.66f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.54f, -0.12f), Vector3(0.42f, 0.22f, 0.36f), rust_steel, 2.0f, 0.8f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.48f, 0.10f), 0.74f, 0.44f, 0.16f, true, slate_roof, 2.0f, 0.8f);
			} else if (sub % 5 == 1) {
				// Wooden elevated gold-washing sluice flume on trestles + turquoise water stream
				b.add_box(tile_center + Vector3(-0.24f, 0.14f, 0), Vector3(0.06f, 0.28f, 0.22f), timber_wall, 4.0f, 0.8f);
				b.add_box(tile_center + Vector3( 0.24f, 0.14f, 0), Vector3(0.06f, 0.28f, 0.22f), timber_wall, 4.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.46f, 0.26f, 0), tile_center + Vector3(0.46f, 0.22f, 0), 0.22f, 0.08f, lumber_blonde, 4.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.46f, 0.34f, 0), tile_center + Vector3(0.46f, 0.30f, 0), 0.14f, 0.02f, Color(0.18f, 0.62f, 0.82f), 6.0f, 0.2f);
			} else if (sub % 5 == 2) {
				// Mine rock tunnel entrance cut into hillside spoil heap
				b.add_prism_cone(tile_center + Vector3(0, 0, -0.10f), 0.42f, 0.12f, 0.36f, 7, Color(0.54f, 0.46f, 0.36f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(0, 0.14f, 0.18f), Vector3(0.30f, 0.28f, 0.26f), dark_steel, 7.0f, 0.0f);
			} else {
				// Ochre spoil tailings & sparkling golden ore piles
				b.add_prism_cone(tile_center + Vector3(-0.12f, 0, -0.06f), 0.30f, 0.05f, 0.28f, 7, Color(0.56f, 0.48f, 0.36f), 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.14f), 0.18f, 0.02f, 0.20f, 6, Color(0.92f, 0.74f, 0.16f), 5.0f, 0.8f);
			}
			break;
		}

		case 17: { // Diamond Mine (gfx 91..99): stepped kimberlite pit rock + sorting tower + sparkle glints
			if (gfx == 95) {
				b.add_box(tile_center + Vector3(0, 0.38f, 0), Vector3(0.46f, 0.76f, 0.46f), steel, 5.0f, 0.8f);
				b.add_box(tile_center + Vector3(0, 0.78f, 0), Vector3(0.52f, 0.12f, 0.52f), Color(0.32f, 0.66f, 0.84f), 6.0f, 0.2f);
			} else {
				Color pit_rock(0.36f, 0.40f, 0.46f);
				b.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.76f, 0.20f, 0.76f), pit_rock, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3(0, 0.20f, 0), 0.24f, 0.05f, 0.24f, 7, ShadeCol(pit_rock, 1.15f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(0.14f, 0.30f, 0.14f), Vector3(0.06f, 0.06f, 0.06f), Color(0.76f, 0.94f, 1.0f), 6.0f, 0.9f);
			}
			break;
		}

		case 18: { // Iron Ore Mine (gfx 100..115): open-pit crusher headframe, rust-red hematite mounds, loading gantry & hopper bins
			Color hematite(0.58f, 0.22f, 0.14f);
			int sub = gfx - 100;
			if (gfx == 104 || gfx == 105) {
				// Tall open-frame steel ore crusher & gantry tower
				Vector3 top_c = tile_center + Vector3(0, 0.98f, 0);
				for (int sx = -1; sx <= 1; sx += 2) {
					for (int sz = -1; sz <= 1; sz += 2) {
						b.add_beam(tile_center + Vector3(sx * 0.32f, 0, sz * 0.32f), tile_center + Vector3(sx * 0.20f, 0.92f, sz * 0.20f), 0.05f, 0.05f, dark_steel, 5.0f, 0.8f);
					}
				}
				b.add_box(tile_center + Vector3(0, 0.42f, 0), Vector3(0.52f, 0.34f, 0.52f), rust_steel, 2.0f, 0.8f);
				b.add_box(top_c, Vector3(0.46f, 0.20f, 0.46f), hazard_yellow, 2.0f, 0.8f);
			} else if (sub % 4 == 0 || sub % 4 == 2) {
				// Dramatic layered rust-red hematite ore stockpiles + retaining timber bunker
				b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.10f), 0.34f, 0.04f, 0.40f, 7, hematite, 7.0f, 0.0f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.14f), 0.28f, 0.03f, 0.30f, 7, ShadeCol(hematite, 0.84f), 7.0f, 0.0f);
				b.add_box(tile_center + Vector3(-0.36f, 0.07f, 0), Vector3(0.06f, 0.14f, 0.72f), dark_steel, 5.0f, 0.8f);
			} else if (sub % 4 == 1) {
				// Elevated domed iron-ore loading hopper silo + trestle frame
				b.add_box(tile_center + Vector3(0, 0.16f, 0), Vector3(0.42f, 0.32f, 0.42f), dark_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.32f, 0), 0.24f, 0.24f, 0.34f, 10, rust_steel, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0, 0.66f, 0), 0.25f, 0.02f, 0.14f, 10, dark_steel, 2.0f, 0.8f);
			} else {
				// Long inclined steel ore conveyor gallery + screening house
				b.add_box(tile_center + Vector3(0.18f, 0.20f, -0.14f), Vector3(0.46f, 0.40f, 0.48f), rust_steel, 2.0f, 0.8f);
				b.add_beam(tile_center + Vector3(-0.44f, 0.10f, 0.32f), tile_center + Vector3(0.24f, 0.42f, -0.14f), 0.16f, 0.07f, steel, 5.0f, 0.8f);
			}
			break;
		}

		case 19: { // Fruit Plantation (gfx 116): orderly orchard trees dotted with colorful fruit clusters + wooden harvest crates
			for (int ix = 0; ix < 2; ix++) {
				for (int iz = 0; iz < 2; iz++) {
					float u = 0.28f + ix * 0.44f, v = 0.28f + iz * 0.44f;
					Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					b.add_prism_cone(bp, 0.035f, 0.025f, 0.20f, 6, bark_brown, 4.0f, 0.2f);
					b.add_foliage_cluster(bp + Vector3(0, 0.28f, 0), 0.15f, 0.13f, 0.15f, 7, Color(0.18f, 0.52f, 0.16f), 3.0f);
					// Bright citrus/fruit dots on orchard crown
					b.add_sphere_tank(bp + Vector3(0.08f, 0.30f, 0.06f), 0.038f, 0.038f, 0.038f, 5, Color(0.95f, 0.54f, 0.12f), 0.0f);
					b.add_sphere_tank(bp + Vector3(-0.07f, 0.32f, -0.05f), 0.036f, 0.036f, 0.036f, 5, Color(0.92f, 0.24f, 0.16f), 0.0f);
				}
			}
			break;
		}

		case 20: { // Rubber Plantation (gfx 117): tall pale-barked rubber trees with white latex cups
			for (int ix = 0; ix < 2; ix++) {
				for (int iz = 0; iz < 2; iz++) {
					float u = 0.28f + ix * 0.44f, v = 0.28f + iz * 0.44f;
					Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
					b.add_prism_cone(bp, 0.036f, 0.024f, 0.34f, 6, Color(0.62f, 0.58f, 0.52f), 4.0f, 0.4f);
					b.add_box(bp + Vector3(0.03f, 0.14f, 0), Vector3(0.03f, 0.04f, 0.03f), white_tank, 0.0f);
					b.add_foliage_cluster(bp + Vector3(0, 0.40f, 0), 0.15f, 0.13f, 0.15f, 7, Color(0.14f, 0.42f, 0.18f), 3.0f);
				}
			}
			break;
		}

		case 21: { // Water Supply (gfx 118..119): desert bore derrick + bright turquoise concrete water reservoir basin
			if (gfx == 118) {
				b.add_box(tile_center + Vector3(0, 0.06f, 0), Vector3(0.84f, 0.12f, 0.84f), concrete, 5.0f, 0.1f);
				b.add_box(tile_center + Vector3(0, 0.125f, 0), Vector3(0.68f, 0.02f, 0.68f), Color(0.14f, 0.68f, 0.84f), 6.0f, 0.2f);
				b.add_prism_cone(tile_center + Vector3(0.28f, 0.12f, -0.28f), 0.08f, 0.015f, 0.56f, 4, steel, 5.0f, 0.8f);
			} else {
				b.add_box(tile_center + Vector3(-0.14f, 0.16f, 0), Vector3(0.46f, 0.32f, 0.56f), Color(0.90f, 0.88f, 0.84f), 0.0f, 0.45f);
				b.add_prism_cone(tile_center + Vector3(0.22f, 0, 0.14f), 0.16f, 0.16f, 0.42f, 10, Color(0.32f, 0.66f, 0.84f), 5.0f, 0.8f);
			}
			break;
		}

		case 22: { // Water Tower (gfx 120): tall steel 4-leg lattice trestle + sky-blue domed tank!
			Color wt_blue(0.34f, 0.68f, 0.88f);
			for (int sx = -1; sx <= 1; sx += 2) {
				for (int sz = -1; sz <= 1; sz += 2) {
					b.add_beam(tile_center + Vector3(sx * 0.26f, 0, sz * 0.26f), tile_center + Vector3(sx * 0.16f, 0.72f, sz * 0.16f), 0.045f, 0.045f, steel, 5.0f, 0.8f);
				}
			}
			b.add_cylinder_h(tile_center, tile_center + Vector3(0, 0.72f, 0), 0.06f, 8, dark_steel, 5.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3(0, 0.70f, 0), 0.28f, 0.28f, 0.32f, 12, wt_blue, 5.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3(0, 1.02f, 0), 0.29f, 0.02f, 0.12f, 12, ShadeCol(wt_blue, 0.88f), 2.0f, 0.8f);
			break;
		}

		case 25: { // Tropic Lumber Mill (gfx 125..128): rainforest timber pavilion, mahogany logs & planks
			b.add_box(tile_center + Vector3(0, 0.20f, -0.10f), Vector3(0.76f, 0.40f, 0.56f), Color(0.54f, 0.28f, 0.16f), 4.0f, 0.8f);
			b.add_pitched_roof(tile_center + Vector3(0, 0.40f, -0.10f), 0.82f, 0.62f, 0.20f, true, rust_steel, 2.0f, 0.8f);
			AddLogStack(b, tile_center + Vector3(0, 0, 0.28f), 0.64f, 0.055f, true, Color(0.36f, 0.18f, 0.10f), lumber_blonde, 2);
			break;
		}

		// === TOYLAND INDUSTRIES (26..36): Whimsical, Vivid & Unmistakable ===
		case 26: { // Cotton Candy Forest (gfx 129..130)
			for (int i = 0; i < 3; i++) {
				float u = 0.26f + i * 0.24f, v = (i % 2 == 0) ? 0.32f : 0.68f;
				Vector3 bp(x0 + u, BilinearHeight(td, u, v, false), z0 + v);
				Color stick(0.92f, 0.90f, 0.88f);
				Color puff = (i % 2 == 0) ? Color(0.96f, 0.54f, 0.78f) : Color(0.56f, 0.82f, 0.96f);
				b.add_prism_cone(bp, 0.03f, 0.025f, 0.24f, 6, stick, 0.0f);
				b.add_sphere_tank(bp + Vector3(0, 0.34f, 0), 0.16f, 0.17f, 0.16f, 8, puff, 0.0f);
			}
			break;
		}
		case 27: // Candy Factory
		case 31: // Toy Factory
		case 33: { // Fizzy Drink Factory
			Color wall = (itype == 27) ? Color(0.92f, 0.58f, 0.78f) : (itype == 31 ? Color(0.34f, 0.66f, 0.92f) : Color(0.94f, 0.62f, 0.22f));
			Color roof = (itype == 27) ? Color(0.96f, 0.24f, 0.30f) : (itype == 31 ? Color(0.94f, 0.80f, 0.18f) : Color(0.24f, 0.72f, 0.44f));
			b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.82f, 0.52f, 0.76f), wall, 0.0f, 0.45f);
			b.add_pitched_roof(tile_center + Vector3(0, 0.52f, 0), 0.86f, 0.80f, 0.20f, true, roof, 2.0f, 0.8f);
			b.add_prism_cone(tile_center + Vector3(0.22f, 0.52f, -0.20f), 0.08f, 0.06f, 0.46f, 8, white_tank, 0.0f);
			b.add_prism_cone(tile_center + Vector3(0.22f, 0.75f, -0.20f), 0.085f, 0.065f, 0.12f, 8, roof, 0.0f);
			break;
		}
		case 28: { // Battery Farm: giant copper-top AA battery stalks!
			for (int i = 0; i < 3; i++) {
				Vector3 bp = tile_center + Vector3(-0.24f + i * 0.24f, 0, (i % 2 == 0) ? -0.16f : 0.16f);
				b.add_prism_cone(bp, 0.085f, 0.085f, 0.28f, 8, Color(0.18f, 0.18f, 0.22f), 5.0f, 0.8f);
				b.add_prism_cone(bp + Vector3(0, 0.28f, 0), 0.086f, 0.086f, 0.14f, 8, Color(0.84f, 0.52f, 0.18f), 5.0f, 0.8f);
				b.add_prism_cone(bp + Vector3(0, 0.42f, 0), 0.032f, 0.032f, 0.04f, 8, steel, 5.0f, 0.8f);
			}
			break;
		}
		case 29: // Cola Wells
		case 32: { // Plastic Fountains
			Color pool = (itype == 29) ? Color(0.32f, 0.16f, 0.08f) : Color(0.92f, 0.28f, 0.64f);
			b.add_prism_cone(tile_center, 0.34f, 0.30f, 0.16f, 10, white_tank, 5.0f, 0.1f);
			b.add_prism_cone(tile_center + Vector3(0, 0.16f, 0), 0.24f, 0.24f, 0.03f, 10, pool, 6.0f, 0.2f);
			b.add_prism_cone(tile_center + Vector3(0, 0.16f, 0), 0.05f, 0.09f, 0.36f, 8, Color(0.94f, 0.90f, 0.82f), 6.0f, 0.2f);
			break;
		}
		case 30: { // Toy Shop: colorful building with stacked giant alphabet blocks on roof
			b.add_box(tile_center + Vector3(0, 0.24f, 0), Vector3(0.76f, 0.48f, 0.76f), Color(0.92f, 0.78f, 0.24f), 0.0f, 0.45f);
			b.add_box(tile_center + Vector3(-0.16f, 0.56f, 0), Vector3(0.22f, 0.18f, 0.22f), hazard_red, 0.0f);
			b.add_box(tile_center + Vector3( 0.16f, 0.56f, 0), Vector3(0.22f, 0.18f, 0.22f), Color(0.20f, 0.64f, 0.92f), 0.0f);
			break;
		}
		case 34: { // Bubble Generator: chrome machine + floating pastel bubbles!
			b.add_box(tile_center + Vector3(0, 0.18f, 0), Vector3(0.68f, 0.36f, 0.68f), steel, 5.0f, 0.8f);
			b.add_sphere_tank(tile_center + Vector3(-0.14f, 0.54f, -0.10f), 0.16f, 0.16f, 0.16f, 10, Color(0.70f, 0.90f, 1.0f), 6.0f, 0.2f);
			b.add_sphere_tank(tile_center + Vector3( 0.18f, 0.66f,  0.14f), 0.13f, 0.13f, 0.13f, 10, Color(0.96f, 0.76f, 0.94f), 6.0f, 0.2f);
			break;
		}
		case 35: { // Toffee Quarry: stepped golden-caramel quarry terraces
			Color toffee(0.76f, 0.46f, 0.18f);
			b.add_box(tile_center + Vector3(0, 0.10f, 0), Vector3(0.84f, 0.20f, 0.84f), toffee, 7.0f, 0.0f);
			b.add_box(tile_center + Vector3(-0.10f, 0.28f, -0.10f), Vector3(0.56f, 0.18f, 0.56f), ShadeCol(toffee, 1.12f), 7.0f, 0.0f);
			break;
		}
		case 36: { // Sugar Mine: sparkling white sugar crystal pyramids + sieve
			b.add_prism_cone(tile_center + Vector3(-0.14f, 0, -0.10f), 0.30f, 0.02f, 0.42f, 4, Color(0.95f, 0.95f, 0.97f), 3.0f, 0.0f);
			b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.16f), 0.24f, 0.02f, 0.32f, 4, Color(0.92f, 0.94f, 0.98f), 3.0f, 0.0f);
			break;
		}

		default: { // Custom NewGRF / Fallback multi-part industrial complex
			uint32_t kind = (static_cast<uint32_t>(itype) * 3u + (rnd & 3u)) % 4u;
			if (kind == 0) {
				b.add_box(tile_center + Vector3(0, 0.26f, 0), Vector3(0.84f, 0.52f, 0.78f), brick, 0.0f, 0.15f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.52f, 0), 0.86f, 0.80f, 0.18f, true, slate_roof, 2.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3(0.24f, 0.52f, -0.22f), 0.08f, 0.055f, 0.58f, 8, brick, 0.0f, 0.15f);
			} else if (kind == 1) {
				b.add_prism_cone(tile_center + Vector3(-0.16f, 0, -0.14f), 0.20f, 0.20f, 0.46f, 10, white_tank, 5.0f, 0.8f);
				b.add_prism_cone(tile_center + Vector3( 0.18f, 0,  0.16f), 0.18f, 0.18f, 0.52f, 10, steel, 5.0f, 0.8f);
			} else if (kind == 2) {
				b.add_box(tile_center + Vector3(0, 0.22f, 0), Vector3(0.76f, 0.44f, 0.74f), concrete, 5.0f, 0.1f);
				b.add_pitched_roof(tile_center + Vector3(0, 0.44f, 0), 0.80f, 0.78f, 0.18f, false, rust_steel, 2.0f, 0.8f);
			} else {
				b.add_box(tile_center + Vector3(0, 0.28f, 0), Vector3(0.66f, 0.56f, 0.66f), Color(0.68f, 0.62f, 0.52f), 0.0f, 0.45f);
			}
			break;
		}
	}
}
