// Detailed 3D Procedural Road Truck Meshes for OpenTTD Godot Port
// Included by godot/src/openttd_world_3d.cpp inside the anonymous namespace after MeshData and AddBulkHeapMound.

namespace {

// cab_style: 0=standard cab-over, 1=mining dump cab w/ rock-guard & amber beacon, 2=heavy flatbed tractor w/ headache rack, 3=armored nose cab
void AddTruckChassisAndCab(MeshData &m, int cab_style, const Color &cab_col, float cab_mat = 0.0f)
{
	Color iron(0.14f, 0.14f, 0.16f, 0.0f);
	Color tire(0.10f, 0.10f, 0.11f, 0.0f);
	Color chrome(0.76f, 0.78f, 0.82f, 0.0f);
	Color glass(0.12f, 0.22f, 0.34f, 0.0f);

	// Chassis rail + side saddle fuel tanks
	m.add_box(Vector3(0.0f, 0.050f, 0.01f), Vector3(0.155f, 0.038f, 0.42f), iron, 3.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * 0.082f, 0.048f, -0.025f), Vector3(0.026f, 0.030f, 0.09f), chrome, 1.0f);
	}

	// 3 axles (steerable front + dual rear)
	m.add_wheel_axle(Vector3(0.0f, 0.036f, -0.135f), 0.194f, 0.036f, 0.024f, tire, chrome, 3.0f, 1.0f);
	m.add_wheel_axle(Vector3(0.0f, 0.036f,  0.065f), 0.198f, 0.036f, 0.026f, tire, chrome, 3.0f, 1.0f);
	m.add_wheel_axle(Vector3(0.0f, 0.036f,  0.165f), 0.198f, 0.036f, 0.026f, tire, chrome, 3.0f, 1.0f);

	// Cab body
	if (cab_style == 3) {
		// Riveted gunmetal armored cab integrated tightly with nose
		m.add_box(Vector3(0.0f, 0.118f, -0.125f), Vector3(0.184f, 0.112f, 0.145f), cab_col, 1.0f);
		m.add_box(Vector3(0.0f, 0.095f, -0.192f), Vector3(0.186f, 0.066f, 0.042f), cab_col, 1.0f);
		m.add_box(Vector3(0.0f, 0.144f, -0.172f), Vector3(0.145f, 0.024f, 0.036f), iron, 3.0f); // armored slit visor
		m.add_box(Vector3(0.0f, 0.068f, -0.214f), Vector3(0.194f, 0.032f, 0.020f), chrome, 1.0f); // ram bumper
		m.add_box(Vector3(0.0f, 0.182f, -0.120f), Vector3(0.036f, 0.018f, 0.036f), MatColor(0.24f, 0.62f, 0.98f), 5.0f); // blue beacon
	} else {
		m.add_box(Vector3(0.0f, 0.122f, -0.125f), Vector3(0.176f, 0.116f, 0.125f), cab_col, cab_mat);
		m.add_box(Vector3(0.0f, 0.142f, -0.160f), Vector3(0.162f, 0.052f, 0.064f), glass, 2.0f);
		m.add_box(Vector3(0.0f, 0.084f, -0.188f), Vector3(0.182f, 0.028f, 0.016f), chrome, 1.0f);
		m.add_box(Vector3(0.0f, 0.104f, -0.190f), Vector3(0.095f, 0.024f, 0.010f), iron, 3.0f); // grille

		if (cab_style == 1) {
			// Heavy mining dump truck overhead rock-guard canopy + amber warning beacon
			m.add_box(Vector3(0.0f, 0.192f, -0.110f), Vector3(0.188f, 0.016f, 0.140f), ShadeCol(cab_col, 0.78f), 1.0f);
			m.add_box(Vector3(0.0f, 0.208f, -0.125f), Vector3(0.034f, 0.016f, 0.034f), MatColor(0.98f, 0.68f, 0.12f), 5.0f);
			m.add_box(Vector3(0.082f, 0.162f, -0.058f), Vector3(0.016f, 0.115f, 0.016f), chrome, 1.0f);
		} else if (cab_style == 2) {
			// Heavy flatbed tractor w/ steel headache bulkhead rack & twin chrome exhaust stacks
			m.add_box(Vector3(0.0f, 0.148f, -0.052f), Vector3(0.190f, 0.145f, 0.016f), chrome, 1.0f);
			m.add_box(Vector3(-0.082f, 0.166f, -0.062f), Vector3(0.015f, 0.125f, 0.015f), chrome, 1.0f);
			m.add_box(Vector3( 0.082f, 0.166f, -0.062f), Vector3(0.015f, 0.125f, 0.015f), chrome, 1.0f);
		} else {
			m.add_box(Vector3(0.080f, 0.158f, -0.058f), Vector3(0.015f, 0.115f, 0.015f), chrome, 1.0f);
		}
	}

	// Headlights & rear tail lights
	float front_z = (cab_style == 3) ? -0.218f : -0.192f;
	m.add_box(Vector3(-0.062f, 0.092f, front_z), Vector3(0.028f, 0.022f, 0.014f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
	m.add_box(Vector3( 0.062f, 0.092f, front_z), Vector3(0.028f, 0.022f, 0.014f), MatColor(1.0f, 0.92f, 0.62f), 5.0f);
	m.add_box(Vector3(-0.062f, 0.080f,  0.226f), Vector3(0.028f, 0.022f, 0.014f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
	m.add_box(Vector3( 0.062f, 0.080f,  0.226f), Vector3(0.028f, 0.022f, 0.014f), MatColor(0.98f, 0.18f, 0.14f), 5.0f);
}

void AddTruckOpenBed(MeshData &m, float wall_h, const Color &wall_col, float wall_mat, const Color &rib_col, float rim_thick = 0.018f)
{
	float deck_y = 0.070f;
	float bed_w = 0.196f;
	float bed_d = 0.270f;
	float bed_zc = 0.088f;
	float cy = deck_y + wall_h * 0.5f;
	Color floor_col = ShadeCol(wall_col, 0.44f);

	// Hollow floor for clear empty depth
	m.add_box(Vector3(0.0f, deck_y + 0.006f, bed_zc), Vector3(bed_w - rim_thick * 1.3f, 0.012f, bed_d - rim_thick * 1.3f), floor_col, 3.0f);
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (bed_w * 0.5f - rim_thick * 0.5f), cy, bed_zc), Vector3(rim_thick, wall_h, bed_d), wall_col, wall_mat);
		m.add_box(Vector3(sx * (bed_w * 0.5f + 0.002f), deck_y + wall_h * 0.34f, bed_zc), Vector3(0.007f, wall_h * 0.22f, bed_d * 0.90f), LiveryColor(0.94f), 0.0f);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, cy, bed_zc + sz * (bed_d * 0.5f - rim_thick * 0.5f)), Vector3(bed_w, wall_h, rim_thick), ShadeCol(wall_col, 0.92f), wall_mat);
	}
	// Top rolled rim + side stanchion ribs
	float top_y = deck_y + wall_h;
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (bed_w * 0.5f - rim_thick * 0.5f), top_y + 0.006f, bed_zc), Vector3(rim_thick + 0.008f, 0.012f, bed_d + 0.008f), rib_col, 1.0f);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, top_y + 0.006f, bed_zc + sz * (bed_d * 0.5f - rim_thick * 0.5f)), Vector3(bed_w + 0.008f, 0.012f, rim_thick + 0.008f), rib_col, 1.0f);
	}
	for (int i = 0; i < 3; i++) {
		float rz = bed_zc - 0.088f + static_cast<float>(i) * 0.088f;
		m.add_box(Vector3(0.0f, cy, rz), Vector3(bed_w + 0.010f, wall_h + 0.004f, 0.015f), rib_col, 1.0f);
	}
}

void AddTruckTankerBody(MeshData &m, const Color &tank_col, float tank_mat, const Color &cap_col,
	const Color &band_col, float band_mat, const Color &stripe_col, bool twin_domes, bool use_livery_stripe)
{
	Color steel(0.64f, 0.66f, 0.72f, 0.0f);
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	float deck_y = 0.070f;
	float cyl_r = 0.080f;
	float cyl_len = 0.255f;
	float bed_zc = 0.088f;
	float cy = deck_y + cyl_r + 0.012f;

	for (float sz : {-0.085f, 0.0f, 0.085f}) {
		m.add_box(Vector3(0.0f, deck_y + 0.018f, bed_zc + sz), Vector3(0.145f, 0.036f, 0.028f), iron, 3.0f);
	}

	m.add_cylinder_h(Vector3(0.0f, cy, bed_zc - cyl_len * 0.5f), Vector3(0.0f, cy, bed_zc + cyl_len * 0.5f),
		cyl_r, 16, tank_col, tank_mat, 0.2f, &cap_col, tank_mat, 0.2f);
	m.add_sphere_tank(Vector3(0.0f, cy, bed_zc - cyl_len * 0.5f), cyl_r * 0.98f, cyl_r * 0.98f, 0.028f, 12, cap_col, tank_mat, 0.2f);
	m.add_sphere_tank(Vector3(0.0f, cy, bed_zc + cyl_len * 0.5f), cyl_r * 0.98f, cyl_r * 0.98f, 0.028f, 12, cap_col, tank_mat, 0.2f);

	for (float bz : {-0.080f, 0.0f, 0.080f}) {
		m.add_cylinder_h(Vector3(0.0f, cy, bed_zc + bz - 0.009f), Vector3(0.0f, cy, bed_zc + bz + 0.009f),
			cyl_r + 0.004f, 16, band_col, band_mat, 0.1f, &band_col, band_mat, 0.1f);
	}

	Color sc = use_livery_stripe ? LiveryColor(0.95f) : stripe_col;
	m.add_box(Vector3(0.0f, cy, bed_zc), Vector3(cyl_r * 2.04f, 0.024f, cyl_len * 0.86f), sc, 0.0f);

	if (twin_domes) {
		for (float dz : {-0.065f, 0.065f}) {
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.008f, bed_zc + dz), 0.030f, 0.028f, 0.028f, 10, steel, 1.0f);
		}
	} else {
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.008f, bed_zc), 0.034f, 0.032f, 0.032f, 10, band_col, band_mat);
	}
	m.add_box(Vector3(0.0f, cy + cyl_r + 0.005f, bed_zc), Vector3(0.044f, 0.006f, cyl_len * 0.80f), steel, 1.0f);
	// Rear manifold bar
	m.add_box(Vector3(0.0f, deck_y + 0.038f, bed_zc + cyl_len * 0.5f + 0.015f), Vector3(0.145f, 0.032f, 0.022f), steel, 1.0f);
}

void AddTruckHeap(MeshData &m, float base_y, float ridge_h, const Color &col, float mat_id, uint32_t seed)
{
	float bed_zc = 0.088f;
	m.add_pitched_roof(Vector3(0.0f, base_y, bed_zc), 0.155f, 0.230f, ridge_h, false, col, mat_id, 0.3f, &col, mat_id, 0.3f);
	static constexpr float kOff[4][2] = {
		{-0.016f, -0.065f}, { 0.018f,  0.000f},
		{-0.014f,  0.065f}, { 0.012f, -0.025f},
	};
	for (int i = 0; i < 4; i++) {
		uint32_t h = seed * 747796405u + static_cast<uint32_t>(i) * 2891336453u;
		float sc = 0.85f + static_cast<float>(h & 7u) * 0.045f;
		float shade = 0.84f + static_cast<float>((h >> 4) & 7u) * 0.045f;
		Vector3 c(kOff[i][0], base_y + ridge_h * 0.42f, bed_zc + kOff[i][1]);
		m.add_foliage_cluster(c, 0.048f * sc, ridge_h * 0.55f * sc, 0.052f * sc, 6, ShadeCol(col, shade), mat_id, 0.35f, static_cast<float>(i) * 0.6f);
	}
}

void BuildSingleRoadTruckMesh(Godot3DWagonKind kind, bool loaded, Ref<ArrayMesh> &out_mesh)
{
	MeshData m;
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color steel(0.64f, 0.66f, 0.72f, 0.0f);
	Color glass(0.12f, 0.22f, 0.34f, 0.0f);
	float bed_zc = 0.088f;

	switch (kind) {
		case Godot3DWagonKind::Passenger: {
			// Compact express passenger shuttle van w/ side window row & livery belt
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			m.add_box(Vector3(0.0f, 0.140f, bed_zc), Vector3(0.184f, 0.132f, 0.265f), LiveryColor(0.94f), 0.0f);
			m.add_box(Vector3(0.0f, 0.172f, bed_zc), Vector3(0.182f, 0.056f, 0.262f), MatColor(0.93f, 0.90f, 0.82f), 0.0f);
			for (int w = 0; w < 3; w++) {
				float wz = bed_zc - 0.080f + static_cast<float>(w) * 0.080f;
				m.add_box(Vector3(0.0f, 0.174f, wz), Vector3(0.190f, 0.038f, 0.058f), glass, 2.0f);
			}
			m.add_box(Vector3(0.0f, 0.212f, bed_zc), Vector3(0.174f, 0.018f, 0.255f), steel, 1.0f);
			break;
		}

		case Godot3DWagonKind::Mail: {
			// High-roof Royal Mail / postal parcel van w/ bright yellow postal stripe & amber beacon
			AddTruckChassisAndCab(m, 0, LiveryColor(0.94f));
			Color postal_yellow(0.96f, 0.78f, 0.14f, 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, bed_zc), Vector3(0.188f, 0.152f, 0.270f), LiveryColor(0.92f), 0.0f);
			m.add_box(Vector3(0.0f, 0.150f, bed_zc), Vector3(0.194f, 0.036f, 0.274f), postal_yellow, 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, bed_zc + 0.136f), Vector3(0.150f, 0.130f, 0.012f), postal_yellow, 4.0f); // rear double doors
			m.add_box(Vector3(0.0f, 0.152f, bed_zc + 0.139f), Vector3(0.012f, 0.128f, 0.010f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.198f, -0.125f), Vector3(0.032f, 0.018f, 0.032f), MatColor(0.98f, 0.68f, 0.12f), 5.0f);
			m.add_box(Vector3(0.0f, 0.232f, bed_zc), Vector3(0.178f, 0.018f, 0.260f), steel, 1.0f);
			break;
		}

		case Godot3DWagonKind::Coal: {
			// Heavy dark-slate mining dump truck w/ cab rock-guard + matte jet-black coal pile
			AddTruckChassisAndCab(m, 1, MatColor(0.28f, 0.30f, 0.34f), 1.0f);
			AddTruckOpenBed(m, 0.112f, MatColor(0.26f, 0.26f, 0.28f), 4.0f, MatColor(0.20f, 0.20f, 0.22f));
			if (loaded) {
				AddTruckHeap(m, 0.165f, 0.068f, MatColor(0.09f, 0.09f, 0.10f), 3.0f, 101u);
			}
			break;
		}

		case Godot3DWagonKind::IronOre: {
			// Heavy quarry dump truck w/ cab rock-guard + rugged rust-red hematite iron ore mound
			AddTruckChassisAndCab(m, 1, MatColor(0.76f, 0.42f, 0.16f), 0.0f);
			AddTruckOpenBed(m, 0.105f, MatColor(0.46f, 0.48f, 0.52f), 1.0f, MatColor(0.32f, 0.34f, 0.38f));
			if (loaded) {
				AddTruckHeap(m, 0.160f, 0.072f, MatColor(0.64f, 0.22f, 0.13f), 3.0f, 202u);
			}
			break;
		}

		case Godot3DWagonKind::CopperOre: {
			// Weathered bronze mining dump truck + oxidized verdigris teal & raw copper ore mound
			AddTruckChassisAndCab(m, 1, MatColor(0.48f, 0.38f, 0.26f), 0.0f);
			AddTruckOpenBed(m, 0.105f, MatColor(0.42f, 0.35f, 0.28f), 4.0f, MatColor(0.28f, 0.25f, 0.22f));
			if (loaded) {
				AddTruckHeap(m, 0.160f, 0.070f, MatColor(0.22f, 0.58f, 0.46f), 3.0f, 303u);
				m.add_foliage_cluster(Vector3(-0.022f, 0.208f, bed_zc - 0.035f), 0.042f, 0.034f, 0.048f, 6, MatColor(0.62f, 0.30f, 0.16f), 3.0f);
				m.add_foliage_cluster(Vector3( 0.024f, 0.204f, bed_zc + 0.045f), 0.038f, 0.032f, 0.046f, 6, MatColor(0.66f, 0.34f, 0.18f), 3.0f);
			}
			break;
		}

		case Godot3DWagonKind::Oil: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckTankerBody(m, MatColor(0.14f, 0.14f, 0.16f), 0.0f, MatColor(0.18f, 0.18f, 0.20f), steel, 1.0f, LiveryColor(0.95f), false, true);
			break;
		}

		case Godot3DWagonKind::Water: {
			AddTruckChassisAndCab(m, 0, MatColor(0.16f, 0.56f, 0.88f));
			Color sky_blue = MatColor(0.16f, 0.56f, 0.88f);
			AddTruckTankerBody(m, MatColor(0.78f, 0.84f, 0.90f), 1.0f, sky_blue, sky_blue, 0.0f, sky_blue, false, false);
			break;
		}

		case Godot3DWagonKind::Rubber: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckTankerBody(m, MatColor(0.84f, 0.78f, 0.64f), 0.0f, MatColor(0.76f, 0.70f, 0.56f), iron, 3.0f, LiveryColor(0.90f), true, true);
			break;
		}

		case Godot3DWagonKind::Livestock: {
			// Ventilated timber-slatted cattle hauler w/ dark open air gaps & rear ramp
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			Color oak(0.56f, 0.37f, 0.20f, 0.0f);
			Color frame(0.42f, 0.26f, 0.14f, 0.0f);
			Color dark_inside(0.08f, 0.06f, 0.05f, 0.0f);
			m.add_box(Vector3(0.0f, 0.148f, bed_zc), Vector3(0.168f, 0.140f, 0.255f), dark_inside, 3.0f);
			m.add_box(Vector3(0.0f, 0.100f, bed_zc), Vector3(0.194f, 0.058f, 0.268f), frame, 4.0f);
			m.add_box(Vector3(0.0f, 0.100f, bed_zc), Vector3(0.198f, 0.020f, 0.270f), LiveryColor(0.92f), 0.0f);
			for (float sz : {-0.125f, -0.042f, 0.042f, 0.125f}) {
				m.add_box(Vector3(0.0f, 0.148f, bed_zc + sz), Vector3(0.196f, 0.148f, 0.018f), frame, 4.0f);
			}
			for (int s = 0; s < 3; s++) {
				float sy = 0.142f + static_cast<float>(s) * 0.032f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.092f, sy, bed_zc), Vector3(0.012f, 0.016f, 0.262f), oak, 4.0f);
				}
			}
			m.add_pitched_roof(Vector3(0.0f, 0.220f, bed_zc), 0.200f, 0.272f, 0.028f, false, MatColor(0.38f, 0.28f, 0.20f), 4.0f);
			break;
		}

		case Godot3DWagonKind::Goods: {
			// Classic corrugated freight box truck w/ bold company livery stripe
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.192f, 0.155f, 0.265f), MatColor(0.88f, 0.86f, 0.80f), 4.0f);
			m.add_box(Vector3(0.0f, 0.130f, bed_zc), Vector3(0.198f, 0.032f, 0.258f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.150f, bed_zc), Vector3(0.199f, 0.125f, 0.085f), MatColor(0.76f, 0.78f, 0.82f), 1.0f);
			break;
		}

		case Godot3DWagonKind::Grain: {
			// Tall agricultural grain tipper w/ golden wheat mound
			AddTruckChassisAndCab(m, 0, MatColor(0.72f, 0.56f, 0.28f), 0.0f);
			AddTruckOpenBed(m, 0.112f, MatColor(0.74f, 0.62f, 0.40f), 4.0f, MatColor(0.56f, 0.46f, 0.28f));
			if (loaded) {
				AddTruckHeap(m, 0.165f, 0.062f, MatColor(0.94f, 0.78f, 0.24f), 3.0f, 404u);
			}
			break;
		}

		case Godot3DWagonKind::Wood: {
			// Stripped-down timber logging tractor w/ bulkhead rack & 3 pairs of tall orange-red log stakes
			AddTruckChassisAndCab(m, 2, LiveryColor(0.94f));
			float deck_y = 0.070f;
			Color timber_deck(0.46f, 0.34f, 0.22f, 0.0f);
			Color stake_col(0.76f, 0.24f, 0.16f, 0.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.192f, 0.014f, 0.270f), timber_deck, 4.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.072f, bed_zc + 0.130f), Vector3(0.190f, 0.130f, 0.014f), iron, 1.0f);
			for (int i = 0; i < 3; i++) {
				float pz = bed_zc - 0.085f + static_cast<float>(i) * 0.085f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.090f, deck_y + 0.074f, pz), Vector3(0.014f, 0.136f, 0.014f), stake_col, 0.0f);
				}
			}
			if (loaded) {
				Color bark(0.36f, 0.22f, 0.12f, 0.0f);
				Color cut_wood(0.84f, 0.72f, 0.50f, 0.0f);
				static constexpr float kLogPos[6][2] = {
					{-0.050f, 0.106f}, { 0.000f, 0.106f}, { 0.050f, 0.106f},
					{-0.026f, 0.148f}, { 0.026f, 0.148f}, { 0.000f, 0.188f},
				};
				for (int i = 0; i < 6; i++) {
					float lx = kLogPos[i][0], ly = kLogPos[i][1];
					float sh = (i & 1) ? 0.90f : 1.06f;
					m.add_cylinder_h(Vector3(lx, ly, bed_zc - 0.118f), Vector3(lx, ly, bed_zc + 0.118f), 0.024f, 12,
						ShadeCol(bark, sh), 3.0f, 0.3f, &cut_wood, 4.0f, 0.6f);
				}
				for (float sz : {-0.055f, 0.055f}) {
					m.add_box(Vector3(0.0f, 0.148f, bed_zc + sz), Vector3(0.160f, 0.125f, 0.009f), iron, 3.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Steel: {
			// Heavy low-deck steel coil flatbed tractor w/ headache rack & gleaming metallic steel coils!
			AddTruckChassisAndCab(m, 2, MatColor(0.24f, 0.34f, 0.48f), 0.0f);
			float deck_y = 0.072f;
			Color hazard_orange(0.92f, 0.48f, 0.14f, 0.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.198f, 0.014f, 0.274f), MatColor(0.32f, 0.34f, 0.38f), 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.094f, deck_y + 0.020f, bed_zc), Vector3(0.014f, 0.020f, 0.274f), hazard_orange, 0.0f);
			}
			for (float sz : {-0.082f, 0.0f, 0.082f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.018f, bed_zc + sz), Vector3(0.162f, 0.016f, 0.044f), MatColor(0.92f, 0.76f, 0.18f), 0.0f);
			}
			if (loaded) {
				// 3 large gleaming metallic brushed silver-blue steel coils mounted transverse across X
				Color coil_metal(0.76f, 0.80f, 0.86f, 0.0f);
				Color coil_core(0.20f, 0.22f, 0.26f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float cz = bed_zc - 0.082f + static_cast<float>(i) * 0.082f;
					m.add_cylinder_h(Vector3(-0.072f, deck_y + 0.068f, cz), Vector3(0.072f, deck_y + 0.068f, cz),
						0.052f, 16, coil_metal, 1.0f, 0.3f, &coil_metal, 1.0f, 0.5f);
					m.add_cylinder_h(Vector3(-0.075f, deck_y + 0.068f, cz), Vector3(0.075f, deck_y + 0.068f, cz),
						0.019f, 10, coil_core, 3.0f, 0.0f, &coil_core, 3.0f, 0.0f);
					m.add_cylinder_h(Vector3(-0.010f, deck_y + 0.068f, cz), Vector3(0.010f, deck_y + 0.068f, cz),
						0.0545f, 16, iron, 1.0f, 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Paper: {
			// Silver-grey flatbed w/ protective rails + 4 upright white newsprint paper rolls
			AddTruckChassisAndCab(m, 2, LiveryColor(0.95f));
			float deck_y = 0.070f;
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.192f, 0.014f, 0.270f), MatColor(0.58f, 0.60f, 0.64f), 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.068f, bed_zc + 0.130f), Vector3(0.188f, 0.120f, 0.016f), steel, 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.092f, deck_y + 0.034f, bed_zc), Vector3(0.010f, 0.016f, 0.260f), steel, 1.0f);
			}
			if (loaded) {
				Color paper_white(0.96f, 0.95f, 0.92f, 0.0f);
				Color core_brown(0.32f, 0.22f, 0.14f, 0.0f);
				static constexpr float kRollPos[4][2] = {
					{-0.038f, -0.056f}, { 0.038f, -0.056f},
					{-0.038f,  0.056f}, { 0.038f,  0.056f},
				};
				for (int i = 0; i < 4; i++) {
					Vector3 base(kRollPos[i][0], deck_y + 0.014f, bed_zc + kRollPos[i][1]);
					m.add_prism_cone(base, 0.036f, 0.036f, 0.125f, 14, paper_white, 0.0f, 0.1f);
					m.add_prism_cone(base + Vector3(0.0f, 0.124f, 0.0f), 0.013f, 0.013f, 0.005f, 10, core_brown, 3.0f, 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Armoured: {
			// Gunmetal riveted armoured security bank van w/ gold stripe & blue strobe
			Color armor(0.28f, 0.31f, 0.36f, 0.0f);
			Color gold_trim(0.94f, 0.78f, 0.22f, 0.0f);
			AddTruckChassisAndCab(m, 3, armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.148f, bed_zc), Vector3(0.188f, 0.156f, 0.268f), armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.145f, bed_zc), Vector3(0.194f, 0.026f, 0.270f), gold_trim, 1.0f);
			m.add_box(Vector3(0.0f, 0.140f, bed_zc), Vector3(0.198f, 0.118f, 0.085f), MatColor(0.20f, 0.22f, 0.26f), 1.0f);
			m.add_box(Vector3(0.0f, 0.194f, bed_zc - 0.055f), Vector3(0.192f, 0.016f, 0.045f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.194f, bed_zc + 0.055f), Vector3(0.192f, 0.016f, 0.045f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.232f, bed_zc), Vector3(0.178f, 0.018f, 0.260f), MatColor(0.22f, 0.24f, 0.28f), 1.0f);
			break;
		}

		case Godot3DWagonKind::Food: {
			// Gleaming snow-white insulated reefer van w/ front over-cab diesel cooler & ice-blue stripe
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			Color white_panel(0.95f, 0.96f, 0.98f, 0.0f);
			Color ice_blue(0.16f, 0.58f, 0.90f, 0.0f);
			m.add_box(Vector3(0.0f, 0.158f, bed_zc), Vector3(0.190f, 0.162f, 0.265f), white_panel, 0.0f);
			m.add_box(Vector3(0.0f, 0.132f, bed_zc), Vector3(0.194f, 0.030f, 0.268f), ice_blue, 0.0f);
			m.add_box(Vector3(0.0f, 0.165f, bed_zc), Vector3(0.194f, 0.018f, 0.268f), LiveryColor(0.92f), 0.0f);
			// Prominent rooftop refrigeration unit jutting forward over cab roof!
			m.add_box(Vector3(0.0f, 0.212f, -0.068f), Vector3(0.132f, 0.055f, 0.056f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.212f, -0.098f), Vector3(0.092f, 0.042f, 0.010f), iron, 3.0f);
			m.add_pitched_roof(Vector3(0.0f, 0.239f, bed_zc), 0.194f, 0.268f, 0.018f, false, white_panel, 0.0f);
			break;
		}

		case Godot3DWagonKind::Fruit: {
			// Cedar orchard crate truck + colorful stacked fruit crates
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.072f, MatColor(0.68f, 0.46f, 0.24f), 4.0f, MatColor(0.50f, 0.34f, 0.18f), 0.015f);
			if (loaded) {
				static constexpr float kCrateZ[2] = {-0.058f, 0.058f};
				static constexpr Color kFruitCols[4] = {
					Color(0.95f, 0.52f, 0.12f, 0.0f), Color(0.86f, 0.18f, 0.16f, 0.0f),
					Color(0.42f, 0.76f, 0.20f, 0.0f), Color(0.96f, 0.84f, 0.16f, 0.0f),
				};
				Color crate_wood(0.76f, 0.58f, 0.34f, 0.0f);
				int idx = 0;
				for (int r = 0; r < 2; r++) {
					for (float sx : {-0.038f, 0.038f}) {
						m.add_box(Vector3(sx, 0.122f, bed_zc + kCrateZ[r]), Vector3(0.068f, 0.062f, 0.098f), crate_wood, 4.0f);
						m.add_foliage_cluster(Vector3(sx, 0.156f, bed_zc + kCrateZ[r]), 0.032f, 0.025f, 0.044f, 6, kFruitCols[idx++], 3.0f);
					}
				}
			}
			break;
		}

		case Godot3DWagonKind::Sugar: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.110f, MatColor(0.46f, 0.74f, 0.90f), 0.0f, MatColor(0.30f, 0.56f, 0.74f));
			if (loaded) {
				AddTruckHeap(m, 0.162f, 0.062f, MatColor(0.97f, 0.98f, 1.00f), 0.0f, 505u);
			}
			break;
		}

		case Godot3DWagonKind::Toffee: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.105f, MatColor(0.88f, 0.76f, 0.54f), 0.0f, MatColor(0.60f, 0.42f, 0.22f));
			if (loaded) {
				AddTruckHeap(m, 0.158f, 0.060f, MatColor(0.76f, 0.44f, 0.14f), 2.0f, 606u);
			}
			break;
		}

		case Godot3DWagonKind::CottonCandy: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.090f, MatColor(0.94f, 0.88f, 0.94f), 0.0f, MatColor(0.82f, 0.50f, 0.72f), 0.015f);
			if (loaded) {
				Color pink(0.98f, 0.56f, 0.78f, 0.0f);
				Color lavender(0.82f, 0.64f, 0.96f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float pz = bed_zc - 0.070f + static_cast<float>(i) * 0.070f;
					m.add_sphere_tank(Vector3((i & 1) ? 0.016f : -0.016f, 0.175f, pz), 0.056f, 0.052f, 0.058f, 10, (i & 1) ? lavender : pink, 3.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Cola: {
			Color cola_red(0.84f, 0.12f, 0.15f, 0.0f);
			Color crisp_white(0.96f, 0.96f, 0.98f, 0.0f);
			AddTruckChassisAndCab(m, 0, cola_red);
			AddTruckTankerBody(m, cola_red, 0.0f, cola_red, steel, 1.0f, crisp_white, true, false);
			break;
		}

		case Godot3DWagonKind::Plastic: {
			Color cyan_tank(0.16f, 0.70f, 0.84f, 0.0f);
			Color yellow_band(0.96f, 0.84f, 0.18f, 0.0f);
			AddTruckChassisAndCab(m, 0, cyan_tank);
			AddTruckTankerBody(m, cyan_tank, 0.0f, cyan_tank, yellow_band, 0.0f, yellow_band, true, false);
			break;
		}

		case Godot3DWagonKind::Toys: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.190f, 0.155f, 0.265f), MatColor(0.90f, 0.22f, 0.24f), 0.0f);
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.196f, 0.048f, 0.268f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, bed_zc), Vector3(0.200f, 0.130f, 0.085f), MatColor(0.96f, 0.82f, 0.18f), 0.0f);
			m.add_pitched_roof(Vector3(0.0f, 0.232f, bed_zc), 0.196f, 0.268f, 0.026f, false, MatColor(0.20f, 0.56f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Batteries: {
			AddTruckChassisAndCab(m, 2, LiveryColor(0.95f));
			float deck_y = 0.070f;
			m.add_box(Vector3(0.0f, deck_y + 0.007f, bed_zc), Vector3(0.192f, 0.014f, 0.270f), iron, 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.020f, bed_zc), Vector3(0.196f, 0.018f, 0.264f), MatColor(0.84f, 0.52f, 0.16f), 1.0f);
			if (loaded) {
				Color copper_top(0.86f, 0.48f, 0.18f, 0.0f);
				Color cell_black(0.14f, 0.14f, 0.16f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float bz = bed_zc - 0.080f + static_cast<float>(i) * 0.080f;
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.014f, bz), 0.036f, 0.036f, 0.105f, 12, cell_black, 0.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.119f, bz), 0.036f, 0.036f, 0.038f, 12, copper_top, 1.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.157f, bz), 0.014f, 0.014f, 0.014f, 8, steel, 1.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Sweets: {
			AddTruckChassisAndCab(m, 0, MatColor(0.94f, 0.34f, 0.52f));
			m.add_box(Vector3(0.0f, 0.155f, bed_zc), Vector3(0.190f, 0.155f, 0.265f), MatColor(0.98f, 0.78f, 0.86f), 0.0f);
			for (int i = -1; i <= 1; i++) {
				float cz = bed_zc + static_cast<float>(i) * 0.082f;
				m.add_box(Vector3(0.0f, 0.155f, cz), Vector3(0.196f, 0.156f, 0.034f), MatColor(0.92f, 0.24f, 0.42f), 0.0f);
			}
			m.add_pitched_roof(Vector3(0.0f, 0.232f, bed_zc), 0.196f, 0.268f, 0.024f, false, MatColor(0.98f, 0.96f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Bubbles: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.062f, MatColor(0.42f, 0.78f, 0.92f), 1.0f, steel, 0.014f);
			if (loaded) {
				Color bubble(0.58f, 0.92f, 1.00f, 0.0f);
				for (float bz : {-0.075f, 0.075f}) {
					m.add_sphere_tank(Vector3(0.0f, 0.152f, bed_zc + bz), 0.056f, 0.056f, 0.056f, 14, bubble, 2.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::FizzyDrinks: {
			AddTruckChassisAndCab(m, 0, LiveryColor(0.95f));
			AddTruckOpenBed(m, 0.072f, MatColor(0.96f, 0.80f, 0.20f), 0.0f, steel, 0.015f);
			if (loaded) {
				Color green_glass(0.18f, 0.74f, 0.36f, 0.0f);
				Color amber_glass(0.88f, 0.46f, 0.12f, 0.0f);
				for (int r = 0; r < 2; r++) {
					float bz = bed_zc - 0.062f + static_cast<float>(r) * 0.124f;
					for (float bx : {-0.036f, 0.036f}) {
						Color gc = ((r + (bx > 0.0f ? 1 : 0)) & 1) ? amber_glass : green_glass;
						Vector3 base(bx, 0.084f, bz);
						m.add_prism_cone(base, 0.026f, 0.026f, 0.088f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.088f, 0.0f), 0.026f, 0.012f, 0.034f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.122f, 0.0f), 0.014f, 0.014f, 0.012f, 8, steel, 1.0f);
					}
				}
			}
			break;
		}

		default:
			break;
	}

	out_mesh = m.build_mesh();
}

} // namespace

void BuildRoadTruckMeshes(
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &empty_meshes,
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &loaded_meshes)
{
	constexpr size_t kCount = static_cast<size_t>(Godot3DWagonKind::Count);
	for (size_t i = 0; i < kCount; i++) {
		Godot3DWagonKind kind = static_cast<Godot3DWagonKind>(i);
		BuildSingleRoadTruckMesh(kind, false, empty_meshes[i]);
		if (Godot3DWagonHasOpenCargo(kind)) {
			BuildSingleRoadTruckMesh(kind, true, loaded_meshes[i]);
		} else {
			loaded_meshes[i] = empty_meshes[i];
		}
	}
}
