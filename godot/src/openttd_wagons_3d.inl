// Detailed 3D Procedural Train Wagon Meshes for OpenTTD Godot Port
// Included by godot/src/openttd_world_3d.cpp inside the anonymous namespace after MeshData.

void AddWagonChassis(MeshData &m, float length = 0.56f, float width = 0.23f, float bed_h = 0.024f, bool end_buffers = true)
{
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color steel(0.60f, 0.62f, 0.67f, 0.0f);
	Color buffer_red(0.70f, 0.18f, 0.15f, 0.0f);

	// Steel axles & flanged wheels on rail head
	m.add_wheel_axle(Vector3(0.0f, 0.038f, -length * 0.34f), width - 0.01f, 0.038f, 0.024f, iron, steel, 1.0f, 1.0f);
	m.add_wheel_axle(Vector3(0.0f, 0.038f,  length * 0.34f), width - 0.01f, 0.038f, 0.024f, iron, steel, 1.0f, 1.0f);

	// Chassis sill & bogie sideframes
	m.add_box(Vector3(0.0f, 0.052f + bed_h * 0.5f, 0.0f), Vector3(width, bed_h, length), iron, 3.0f);
	for (float side : {-1.0f, 1.0f}) {
		m.add_box(Vector3(side * (width * 0.5f - 0.015f), 0.044f, -length * 0.34f), Vector3(0.022f, 0.026f, 0.12f), iron, 3.0f);
		m.add_box(Vector3(side * (width * 0.5f - 0.015f), 0.044f,  length * 0.34f), Vector3(0.022f, 0.026f, 0.12f), iron, 3.0f);
	}

	if (end_buffers) {
		float bz = length * 0.5f + 0.010f;
		m.add_box(Vector3(0.0f, 0.060f, -bz), Vector3(width + 0.01f, 0.028f, 0.018f), buffer_red, 0.0f);
		m.add_box(Vector3(0.0f, 0.060f,  bz), Vector3(width + 0.01f, 0.028f, 0.018f), buffer_red, 0.0f);
		// Coupler hooks & buffers
		m.add_box(Vector3(0.0f, 0.056f, -(bz + 0.012f)), Vector3(0.028f, 0.020f, 0.020f), steel, 1.0f);
		m.add_box(Vector3(0.0f, 0.056f,  (bz + 0.012f)), Vector3(0.028f, 0.020f, 0.020f), steel, 1.0f);
	}
}

void AddOpenHopperShell(MeshData &m, float length, float width, float wall_h, const Color &wall_col, float wall_mat,
	const Color &rib_col, float rim_thick = 0.022f, bool add_discharge_chutes = true)
{
	float deck_y = 0.076f;
	float cy = deck_y + wall_h * 0.5f;
	float inner_col_mul = 0.56f;
	Color dark_floor = ShadeCol(wall_col, 0.42f);

	// Sloped under-belly discharge hoppers between bogies
	if (add_discharge_chutes) {
		Color iron(0.14f, 0.14f, 0.16f, 0.0f);
		m.add_box(Vector3(0.0f, 0.054f, -0.065f), Vector3(width * 0.72f, 0.036f, 0.10f), iron, 3.0f);
		m.add_box(Vector3(0.0f, 0.054f,  0.065f), Vector3(width * 0.72f, 0.036f, 0.10f), iron, 3.0f);
	}

	// Hollow interior floor so empty hoppers show visible depth
	m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(width - rim_thick * 1.4f, 0.016f, length - rim_thick * 1.4f), dark_floor, 3.0f);

	// Four distinct walls leaving the top open
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (width * 0.5f - rim_thick * 0.5f), cy, 0.0f), Vector3(rim_thick, wall_h, length), wall_col, wall_mat);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, cy, sz * (length * 0.5f - rim_thick * 0.5f)), Vector3(width, wall_h, rim_thick), ShadeCol(wall_col, 0.94f), wall_mat);
	}

	// Inner floor liner highlight strip so interior bottom is distinct
	m.add_box(Vector3(0.0f, deck_y + 0.020f, 0.0f), Vector3(width - rim_thick * 2.2f, 0.008f, length - rim_thick * 2.2f), ShadeCol(wall_col, inner_col_mul), 3.0f);

	// Top rolled rim collar + company livery stripe along mid-hull + vertical side stanchion ribs
	float top_y = deck_y + wall_h;
	for (float sx : {-1.0f, 1.0f}) {
		m.add_box(Vector3(sx * (width * 0.5f - rim_thick * 0.5f), top_y + 0.008f, 0.0f), Vector3(rim_thick + 0.010f, 0.016f, length + 0.010f), rib_col, 1.0f);
		m.add_box(Vector3(sx * (width * 0.5f + 0.002f), deck_y + wall_h * 0.36f, 0.0f), Vector3(0.008f, wall_h * 0.24f, length * 0.92f), LiveryColor(0.92f), 0.0f);
	}
	for (float sz : {-1.0f, 1.0f}) {
		m.add_box(Vector3(0.0f, top_y + 0.008f, sz * (length * 0.5f - rim_thick * 0.5f)), Vector3(width + 0.010f, 0.016f, rim_thick + 0.010f), rib_col, 1.0f);
	}
	for (int i = 0; i < 4; i++) {
		float rz = -length * 0.36f + static_cast<float>(i) * (length * 0.24f);
		m.add_box(Vector3(0.0f, cy, rz), Vector3(width + 0.012f, wall_h + 0.006f, 0.018f), rib_col, 1.0f);
	}
}

void AddBulkHeapMound(MeshData &m, float base_y, float w, float d, float ridge_h, const Color &col, float mat_id, uint32_t seed)
{
	// Main continuous ridge mound seated nicely inside the hopper walls
	m.add_pitched_roof(Vector3(0.0f, base_y, 0.0f), w, d, ridge_h, false, col, mat_id, 0.3f, &col, mat_id, 0.3f);

	// Secondary lumpy ore / coal / grain heaps breaking up symmetry
	static constexpr float kOffsets[4][3] = {
		{-0.018f,  0.00f, -0.11f},
		{ 0.020f,  0.00f,  0.00f},
		{-0.015f,  0.00f,  0.11f},
		{ 0.010f, -0.01f, -0.05f},
	};
	for (int i = 0; i < 4; i++) {
		uint32_t h = seed * 747796405u + static_cast<uint32_t>(i) * 2891336453u;
		float sc = 0.85f + static_cast<float>(h & 7u) * 0.05f;
		float shade = 0.84f + static_cast<float>((h >> 4) & 7u) * 0.045f;
		Vector3 c(kOffsets[i][0], base_y + ridge_h * 0.42f + kOffsets[i][1], kOffsets[i][2]);
		m.add_foliage_cluster(c, w * 0.36f * sc, ridge_h * 0.56f * sc, d * 0.22f * sc, 7, ShadeCol(col, shade), mat_id, 0.35f, static_cast<float>(i) * 0.7f);
	}
}

void AddCylindricalTankerCar(MeshData &m, float cyl_r, float cyl_len, const Color &tank_col, float tank_mat,
	const Color &cap_col, const Color &band_col, float band_mat, const Color &stripe_col, bool twin_domes, bool fill_livery_stripe)
{
	AddWagonChassis(m, 0.56f, 0.23f, 0.020f, true);

	Color steel(0.62f, 0.65f, 0.70f, 0.0f);
	Color dark_iron(0.16f, 0.16f, 0.18f, 0.0f);
	float deck_y = 0.072f;
	float cy = deck_y + cyl_r + 0.016f;

	// Tank cradle saddles resting on chassis
	for (float sz : {-cyl_len * 0.30f, 0.0f, cyl_len * 0.30f}) {
		m.add_box(Vector3(0.0f, deck_y + 0.026f, sz), Vector3(cyl_r * 1.75f, 0.052f, 0.036f), dark_iron, 3.0f);
	}

	// Main horizontal cylindrical tank barrel along Z
	m.add_cylinder_h(Vector3(0.0f, cy, -cyl_len * 0.5f), Vector3(0.0f, cy, cyl_len * 0.5f),
		cyl_r, 16, tank_col, tank_mat, 0.2f, &cap_col, tank_mat, 0.2f);

	// Rounded tank dome ends
	m.add_sphere_tank(Vector3(0.0f, cy, -cyl_len * 0.5f), cyl_r * 0.99f, cyl_r * 0.99f, 0.036f, 14, cap_col, tank_mat, 0.2f);
	m.add_sphere_tank(Vector3(0.0f, cy,  cyl_len * 0.5f), cyl_r * 0.99f, cyl_r * 0.99f, 0.036f, 14, cap_col, tank_mat, 0.2f);

	// Circumferential tension strap rings around barrel
	for (float bz : {-cyl_len * 0.32f, 0.0f, cyl_len * 0.32f}) {
		m.add_cylinder_h(Vector3(0.0f, cy, bz - 0.011f), Vector3(0.0f, cy, bz + 0.011f),
			cyl_r + 0.005f, 16, band_col, band_mat, 0.1f, &band_col, band_mat, 0.1f);
	}

	// Mid-waist livery or hazard band along cylinder sides
	Color sc = fill_livery_stripe ? LiveryColor(0.95f) : stripe_col;
	float sm = fill_livery_stripe ? 0.0f : 0.0f;
	m.add_box(Vector3(0.0f, cy, 0.0f), Vector3(cyl_r * 2.04f, 0.032f, cyl_len * 0.88f), sc, sm);

	// Top cylindrical loading dome(s) + safety valve
	if (twin_domes) {
		for (float dz : {-0.11f, 0.11f}) {
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.010f, dz), 0.042f, 0.038f, 0.042f, 12, steel, 1.0f);
			m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.032f, dz), 0.020f, 0.018f, 0.018f, 8, band_col, band_mat);
		}
	} else {
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r - 0.010f, 0.0f), 0.048f, 0.044f, 0.046f, 12, band_col, band_mat);
		m.add_prism_cone(Vector3(0.0f, cy + cyl_r + 0.036f, 0.0f), 0.024f, 0.022f, 0.018f, 8, steel, 1.0f);
	}

	// Top walkway catwalk plank + side ladder
	m.add_box(Vector3(0.0f, cy + cyl_r + 0.008f, 0.0f), Vector3(0.056f, 0.008f, cyl_len * 0.84f), steel, 1.0f);
	for (float side : {-1.0f, 1.0f}) {
		float lx = side * (cyl_r + 0.008f);
		m.add_box(Vector3(lx, deck_y + cyl_r * 0.65f, -0.020f), Vector3(0.008f, cyl_r * 1.35f, 0.008f), steel, 1.0f);
		m.add_box(Vector3(lx, deck_y + cyl_r * 0.65f,  0.020f), Vector3(0.008f, cyl_r * 1.35f, 0.008f), steel, 1.0f);
		for (int r = 0; r < 4; r++) {
			float ry = deck_y + 0.03f + static_cast<float>(r) * 0.045f;
			m.add_box(Vector3(lx, ry, 0.0f), Vector3(0.006f, 0.006f, 0.042f), steel, 1.0f);
		}
	}
}

void BuildSingleTrainWagonMesh(Godot3DWagonKind kind, bool loaded, Ref<ArrayMesh> &out_mesh)
{
	MeshData m;
	Color iron(0.15f, 0.15f, 0.17f, 0.0f);
	Color steel(0.64f, 0.66f, 0.72f, 0.0f);
	Color glass(0.12f, 0.22f, 0.34f, 0.0f);

	switch (kind) {
		case Godot3DWagonKind::Passenger: {
			AddWagonChassis(m, 0.56f, 0.22f, 0.024f, false);
			// Livery lower band + cream upper band
			m.add_box(Vector3(0.0f, 0.135f, 0.0f), Vector3(0.230f, 0.110f, 0.55f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.235f, 0.0f), Vector3(0.230f, 0.095f, 0.55f), MatColor(0.93f, 0.90f, 0.80f), 0.0f);
			for (int w = 0; w < 5; w++) {
				float wz = -0.18f + static_cast<float>(w) * 0.09f;
				m.add_box(Vector3(0.0f, 0.235f, wz), Vector3(0.238f, 0.055f, 0.062f), glass, 2.0f);
			}
			m.add_box(Vector3(0.0f, 0.180f, -0.28f), Vector3(0.14f, 0.18f, 0.03f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.180f,  0.28f), Vector3(0.14f, 0.18f, 0.03f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.292f, 0.0f), Vector3(0.215f, 0.028f, 0.54f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.312f, -0.10f), Vector3(0.14f, 0.018f, 0.11f), MatColor(0.76f, 0.78f, 0.82f), 1.0f);
			m.add_box(Vector3(0.0f, 0.312f,  0.10f), Vector3(0.14f, 0.018f, 0.11f), MatColor(0.76f, 0.78f, 0.82f), 1.0f);
			break;
		}

		case Godot3DWagonKind::Mail: {
			AddWagonChassis(m, 0.56f, 0.22f, 0.024f, false);
			// Full-height painted postal van w/ bright yellow Royal Mail belt & center sliding baggage doors
			m.add_box(Vector3(0.0f, 0.182f, 0.0f), Vector3(0.230f, 0.205f, 0.55f), LiveryColor(0.92f), 0.0f);
			m.add_box(Vector3(0.0f, 0.188f, 0.0f), Vector3(0.238f, 0.044f, 0.554f), MatColor(0.96f, 0.78f, 0.14f), 0.0f);
			// Double sliding baggage doors in center
			m.add_box(Vector3(0.0f, 0.175f, 0.0f), Vector3(0.240f, 0.165f, 0.14f), MatColor(0.84f, 0.66f, 0.12f), 4.0f);
			m.add_box(Vector3(0.0f, 0.175f, 0.0f), Vector3(0.243f, 0.160f, 0.012f), iron, 3.0f);
			// Small high barred postal clerestory windows near ends
			for (float wz : {-0.18f, 0.18f}) {
				m.add_box(Vector3(0.0f, 0.248f, wz), Vector3(0.236f, 0.032f, 0.056f), glass, 2.0f);
			}
			m.add_box(Vector3(0.0f, 0.180f, -0.28f), Vector3(0.14f, 0.18f, 0.03f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.180f,  0.28f), Vector3(0.14f, 0.18f, 0.03f), iron, 3.0f);
			m.add_box(Vector3(0.0f, 0.292f, 0.0f), Vector3(0.215f, 0.028f, 0.54f), steel, 1.0f);
			break;
		}

		case Godot3DWagonKind::Coal: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.235f, 0.145f, MatColor(0.28f, 0.27f, 0.28f), 4.0f, MatColor(0.22f, 0.22f, 0.24f));
			if (loaded) {
				AddBulkHeapMound(m, 0.185f, 0.188f, 0.46f, 0.085f, MatColor(0.09f, 0.09f, 0.10f), 3.0f, 101u);
			}
			break;
		}

		case Godot3DWagonKind::IronOre: {
			AddWagonChassis(m, 0.54f, 0.23f, 0.024f, true);
			// Heavy steel-grey short mineral ore jennies w/ rust-red hematite load
			AddOpenHopperShell(m, 0.48f, 0.242f, 0.135f, MatColor(0.46f, 0.48f, 0.52f), 1.0f, MatColor(0.30f, 0.32f, 0.35f));
			if (loaded) {
				AddBulkHeapMound(m, 0.175f, 0.194f, 0.42f, 0.090f, MatColor(0.62f, 0.23f, 0.14f), 3.0f, 202u);
			}
			break;
		}

		case Godot3DWagonKind::CopperOre: {
			AddWagonChassis(m, 0.54f, 0.23f, 0.024f, true);
			// Weathered bronze-slate hopper + oxidized verdigris teal-green copper ore mound
			AddOpenHopperShell(m, 0.48f, 0.240f, 0.135f, MatColor(0.44f, 0.36f, 0.28f), 4.0f, MatColor(0.28f, 0.25f, 0.22f));
			if (loaded) {
				AddBulkHeapMound(m, 0.175f, 0.192f, 0.42f, 0.088f, MatColor(0.22f, 0.58f, 0.46f), 3.0f, 303u);
				// Rich copper-brown raw rock chunks peeking out of the verdigris heap
				m.add_foliage_cluster(Vector3(-0.025f, 0.235f, -0.06f), 0.055f, 0.045f, 0.075f, 6, MatColor(0.60f, 0.30f, 0.16f), 3.0f);
				m.add_foliage_cluster(Vector3( 0.030f, 0.230f,  0.08f), 0.050f, 0.042f, 0.068f, 6, MatColor(0.64f, 0.34f, 0.18f), 3.0f);
			}
			break;
		}

		case Godot3DWagonKind::Oil: {
			// Sleek charcoal-black pressurized oil tanker w/ brushed steel bands & livery waist stripe
			AddCylindricalTankerCar(m, 0.098f, 0.47f, MatColor(0.14f, 0.14f, 0.16f), 0.0f,
				MatColor(0.18f, 0.18f, 0.20f), steel, 1.0f, LiveryColor(0.95f), false, true);
			break;
		}

		case Godot3DWagonKind::Water: {
			// Brushed stainless-steel & sky-blue water tanker car
			Color sky_blue = MatColor(0.16f, 0.56f, 0.88f);
			AddCylindricalTankerCar(m, 0.096f, 0.47f, MatColor(0.76f, 0.82f, 0.88f), 1.0f,
				sky_blue, sky_blue, 0.0f, sky_blue, false, false);
			break;
		}

		case Godot3DWagonKind::Rubber: {
			// Warm cream-latex horizontal tanker w/ matte black rubber tension rings & twin domes
			AddCylindricalTankerCar(m, 0.095f, 0.46f, MatColor(0.84f, 0.78f, 0.64f), 0.0f,
				MatColor(0.76f, 0.70f, 0.56f), MatColor(0.14f, 0.14f, 0.16f), 3.0f, LiveryColor(0.90f), true, true);
			break;
		}

		case Godot3DWagonKind::Livestock: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Ventilated timber-slatted cattle van w/ dark open air slots between slats
			Color oak(0.56f, 0.37f, 0.20f, 0.0f);
			Color frame(0.42f, 0.26f, 0.14f, 0.0f);
			Color interior(0.08f, 0.06f, 0.05f, 0.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.206f, 0.195f, 0.50f), interior, 3.0f);
			// Lower solid timber belly + corner posts + center sliding cattle gate
			m.add_box(Vector3(0.0f, 0.118f, 0.0f), Vector3(0.232f, 0.084f, 0.525f), frame, 4.0f);
			m.add_box(Vector3(0.0f, 0.118f, 0.0f), Vector3(0.236f, 0.026f, 0.528f), LiveryColor(0.92f), 0.0f);
			for (float sz : {-0.25f, -0.09f, 0.09f, 0.25f}) {
				m.add_box(Vector3(0.0f, 0.182f, sz), Vector3(0.236f, 0.205f, 0.022f), frame, 4.0f);
			}
			// 3 horizontal timber slats along upper walls leaving unmistakable ventilated gaps
			for (int s = 0; s < 3; s++) {
				float sy = 0.178f + static_cast<float>(s) * 0.042f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.112f, sy, 0.0f), Vector3(0.014f, 0.020f, 0.515f), oak, 4.0f);
				}
			}
			// Cross-braced cattle loading gate on both sides
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.238f, 0.190f, 0.14f), oak, 4.0f);
			m.add_box(Vector3(0.0f, 0.232f, 0.0f), Vector3(0.242f, 0.020f, 0.15f), steel, 1.0f);
			m.add_pitched_roof(Vector3(0.0f, 0.282f, 0.0f), 0.244f, 0.535f, 0.036f, false, MatColor(0.36f, 0.26f, 0.20f), 4.0f);
			break;
		}

		case Godot3DWagonKind::Goods: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Corrugated freight boxcar w/ full livery body, steel ribs & sliding cargo door
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.232f, 0.215f, 0.53f), LiveryColor(0.95f), 4.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.240f, 0.185f, 0.16f), MatColor(0.76f, 0.78f, 0.82f), 4.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.244f, 0.180f, 0.012f), iron, 3.0f);
			// Door track rails above & below sliding door
			m.add_box(Vector3(0.0f, 0.278f, 0.0f), Vector3(0.242f, 0.014f, 0.34f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.088f, 0.0f), Vector3(0.242f, 0.014f, 0.34f), steel, 1.0f);
			m.add_pitched_roof(Vector3(0.0f, 0.292f, 0.0f), 0.242f, 0.536f, 0.028f, false, steel, 1.0f);
			break;
		}

		case Godot3DWagonKind::Grain: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Warm ochre-tan high-sided agricultural grain hopper + bright golden grain heap
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.140f, MatColor(0.74f, 0.62f, 0.40f), 4.0f, MatColor(0.56f, 0.46f, 0.28f));
			if (loaded) {
				AddBulkHeapMound(m, 0.180f, 0.188f, 0.46f, 0.075f, MatColor(0.92f, 0.76f, 0.24f), 3.0f, 404u);
			}
			break;
		}

		case Godot3DWagonKind::Wood: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			float deck_y = 0.076f;
			Color timber_deck(0.46f, 0.34f, 0.22f, 0.0f);
			Color stake_col(0.72f, 0.24f, 0.16f, 0.0f);
			// Timber deck + tall steel end bulkheads + 4 pairs of orange-red side log stakes
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.235f, 0.016f, 0.53f), timber_deck, 4.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.012f, 0.0f), Vector3(0.238f, 0.014f, 0.50f), LiveryColor(0.90f), 0.0f);
			for (float sz : {-0.262f, 0.262f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.095f, sz), Vector3(0.232f, 0.175f, 0.018f), iron, 1.0f);
			}
			for (int i = 0; i < 4; i++) {
				float pz = -0.185f + static_cast<float>(i) * 0.123f;
				for (float sx : {-1.0f, 1.0f}) {
					m.add_box(Vector3(sx * 0.112f, deck_y + 0.095f, pz), Vector3(0.016f, 0.180f, 0.016f), stake_col, 0.0f);
				}
			}
			if (loaded) {
				// 6 stacked natural logs (bark sides + pale cream cut-wood end faces + black lashing straps)
				Color bark(0.36f, 0.22f, 0.12f, 0.0f);
				Color cut_wood(0.84f, 0.72f, 0.50f, 0.0f);
				static constexpr float kLogPos[6][2] = {
					{-0.062f, 0.120f}, { 0.000f, 0.120f}, { 0.062f, 0.120f},
					{-0.032f, 0.172f}, { 0.032f, 0.172f}, { 0.000f, 0.222f},
				};
				for (int i = 0; i < 6; i++) {
					float lx = kLogPos[i][0], ly = kLogPos[i][1];
					float Shade = (i & 1) ? 0.90f : 1.06f;
					m.add_cylinder_h(Vector3(lx, ly, -0.235f), Vector3(lx, ly, 0.235f), 0.030f, 12,
						ShadeCol(bark, Shade), 3.0f, 0.3f, &cut_wood, 4.0f, 0.6f);
				}
				// Lashing straps holding log stack
				for (float sz : {-0.12f, 0.12f}) {
					m.add_box(Vector3(0.0f, 0.170f, sz), Vector3(0.195f, 0.155f, 0.010f), iron, 3.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Steel: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.026f, true);
			float deck_y = 0.078f;
			Color hazard_yellow(0.92f, 0.76f, 0.18f, 0.0f);
			// Reinforced industrial coil flatcar w/ timber/steel saddle bolsters & low side curbs
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.240f, 0.016f, 0.54f), MatColor(0.32f, 0.34f, 0.38f), 1.0f);
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.114f, deck_y + 0.024f, 0.0f), Vector3(0.016f, 0.024f, 0.54f), LiveryColor(0.92f), 0.0f);
			}
			for (float sz : {-0.16f, 0.0f, 0.16f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.022f, sz), Vector3(0.19f, 0.020f, 0.065f), hazard_yellow, 0.0f);
			}
			if (loaded) {
				// 3 large gleaming brushed-metallic rolled steel coils oriented transverse (across X)
				Color coil_metal(0.76f, 0.79f, 0.84f, 0.0f);
				Color coil_core(0.22f, 0.24f, 0.28f, 0.0f);
				for (int i = 0; i < 3; i++) {
					float cz = -0.16f + static_cast<float>(i) * 0.16f;
					m.add_cylinder_h(Vector3(-0.088f, deck_y + 0.084f, cz), Vector3(0.088f, deck_y + 0.084f, cz),
						0.066f, 16, coil_metal, 1.0f, 0.3f, &coil_metal, 1.0f, 0.5f);
					// Dark hollow center eye on left/right coil ends + steel tie band
					m.add_cylinder_h(Vector3(-0.091f, deck_y + 0.084f, cz), Vector3(0.091f, deck_y + 0.084f, cz),
						0.024f, 12, coil_core, 3.0f, 0.0f, &coil_core, 3.0f, 0.0f);
					m.add_cylinder_h(Vector3(-0.012f, deck_y + 0.084f, cz), Vector3(0.012f, deck_y + 0.084f, cz),
						0.0685f, 16, iron, 1.0f, 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Paper: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			float deck_y = 0.076f;
			// Clean silver-grey bulkhead flatcar w/ tall protective end shields & low rails
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.232f, 0.016f, 0.53f), MatColor(0.58f, 0.60f, 0.64f), 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.010f, 0.0f), Vector3(0.236f, 0.012f, 0.48f), LiveryColor(0.92f), 0.0f);
			for (float sz : {-0.260f, 0.260f}) {
				m.add_box(Vector3(0.0f, deck_y + 0.092f, sz), Vector3(0.230f, 0.168f, 0.020f), steel, 1.0f);
			}
			for (float sx : {-1.0f, 1.0f}) {
				m.add_box(Vector3(sx * 0.112f, deck_y + 0.042f, 0.0f), Vector3(0.012f, 0.020f, 0.51f), steel, 1.0f);
			}
			if (loaded) {
				// 4 tall upright snow-white newsprint paper rolls w/ dark cardboard cores
				Color paper_white(0.96f, 0.95f, 0.92f, 0.0f);
				Color core_brown(0.32f, 0.22f, 0.14f, 0.0f);
				static constexpr float kRollPos[4][2] = {
					{-0.048f, -0.11f}, { 0.048f, -0.11f},
					{-0.048f,  0.11f}, { 0.048f,  0.11f},
				};
				for (int i = 0; i < 4; i++) {
					Vector3 base(kRollPos[i][0], deck_y + 0.016f, kRollPos[i][1]);
					m.add_prism_cone(base, 0.044f, 0.044f, 0.155f, 14, paper_white, 0.0f, 0.1f);
					m.add_prism_cone(base + Vector3(0.0f, 0.154f, 0.0f), 0.016f, 0.016f, 0.006f, 10, core_brown, 3.0f, 0.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Armoured: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.026f, true);
			// Heavy gunmetal-steel bullion vault van w/ gold stripe, center vault door & roof lookout cupola
			Color armor(0.30f, 0.33f, 0.38f, 0.0f);
			Color gold_trim(0.94f, 0.78f, 0.22f, 0.0f);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.234f, 0.205f, 0.53f), armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.190f, 0.0f), Vector3(0.240f, 0.032f, 0.535f), gold_trim, 1.0f);
			// Recessed reinforced center bullion door + brass wheel lock
			m.add_box(Vector3(0.0f, 0.175f, 0.0f), Vector3(0.244f, 0.155f, 0.12f), MatColor(0.22f, 0.24f, 0.28f), 1.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.250f, 0.038f, 0.038f), gold_trim, 1.0f);
			// Narrow armored observation slits & roof lookout turret
			for (float wz : {-0.16f, 0.16f}) {
				m.add_box(Vector3(0.0f, 0.248f, wz), Vector3(0.238f, 0.018f, 0.064f), iron, 3.0f);
			}
			m.add_box(Vector3(0.0f, 0.300f, 0.0f), Vector3(0.228f, 0.026f, 0.53f), MatColor(0.24f, 0.26f, 0.30f), 1.0f);
			m.add_box(Vector3(0.0f, 0.332f, 0.0f), Vector3(0.145f, 0.042f, 0.15f), armor, 1.0f);
			m.add_box(Vector3(0.0f, 0.335f, 0.0f), Vector3(0.150f, 0.016f, 0.07f), glass, 2.0f);
			break;
		}

		case Godot3DWagonKind::Food: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Glossy snow-white insulated reefer van w/ cold-blue stripe + front diesel cooling unit
			Color white_panel(0.95f, 0.96f, 0.98f, 0.0f);
			Color ice_blue(0.16f, 0.56f, 0.88f, 0.0f);
			m.add_box(Vector3(0.0f, 0.186f, 0.015f), Vector3(0.232f, 0.210f, 0.50f), white_panel, 0.0f);
			m.add_box(Vector3(0.0f, 0.152f, 0.015f), Vector3(0.236f, 0.036f, 0.505f), ice_blue, 0.0f);
			m.add_box(Vector3(0.0f, 0.195f, 0.015f), Vector3(0.236f, 0.020f, 0.505f), LiveryColor(0.92f), 0.0f);
			// Insulated heavy plug door w/ chrome hinges
			m.add_box(Vector3(0.0f, 0.175f, 0.015f), Vector3(0.240f, 0.160f, 0.12f), MatColor(0.88f, 0.91f, 0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.072f), Vector3(0.244f, 0.145f, 0.012f), steel, 1.0f);
			// Front-mounted diesel refrigeration unit & fan grille (-Z nose)
			m.add_box(Vector3(0.0f, 0.205f, -0.252f), Vector3(0.165f, 0.145f, 0.044f), steel, 1.0f);
			m.add_box(Vector3(0.0f, 0.228f, -0.275f), Vector3(0.110f, 0.075f, 0.012f), iron, 3.0f);
			m.add_pitched_roof(Vector3(0.0f, 0.291f, 0.015f), 0.238f, 0.506f, 0.024f, false, white_panel, 0.0f);
			break;
		}

		case Godot3DWagonKind::Fruit: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Slatted warm cedar produce crate gondola
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.095f, MatColor(0.68f, 0.46f, 0.24f), 4.0f, MatColor(0.50f, 0.34f, 0.18f), 0.018f, false);
			if (loaded) {
				// 6 colorful orchard crates filled with orange, apple red, pear green & lemon yellow fruit
				static constexpr float kCrateZ[3] = {-0.145f, 0.0f, 0.145f};
				static constexpr Color kFruitCols[6] = {
					Color(0.95f, 0.52f, 0.12f, 0.0f), Color(0.86f, 0.18f, 0.16f, 0.0f),
					Color(0.42f, 0.76f, 0.20f, 0.0f), Color(0.96f, 0.84f, 0.16f, 0.0f),
					Color(0.94f, 0.46f, 0.14f, 0.0f), Color(0.56f, 0.80f, 0.24f, 0.0f),
				};
				Color crate_wood(0.76f, 0.58f, 0.34f, 0.0f);
				int idx = 0;
				for (int r = 0; r < 3; r++) {
					for (float sx : {-0.046f, 0.046f}) {
						m.add_box(Vector3(sx, 0.145f, kCrateZ[r]), Vector3(0.082f, 0.075f, 0.125f), crate_wood, 4.0f);
						m.add_foliage_cluster(Vector3(sx, 0.185f, kCrateZ[r]), 0.038f, 0.028f, 0.056f, 6, kFruitCols[idx++], 3.0f);
					}
				}
			}
			break;
		}

		case Godot3DWagonKind::Sugar: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.140f, MatColor(0.46f, 0.74f, 0.90f), 0.0f, MatColor(0.30f, 0.56f, 0.74f));
			if (loaded) {
				AddBulkHeapMound(m, 0.180f, 0.188f, 0.46f, 0.078f, MatColor(0.97f, 0.98f, 1.00f), 0.0f, 505u);
			}
			break;
		}

		case Godot3DWagonKind::Toffee: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.135f, MatColor(0.88f, 0.76f, 0.54f), 0.0f, MatColor(0.60f, 0.42f, 0.22f));
			if (loaded) {
				AddBulkHeapMound(m, 0.175f, 0.188f, 0.46f, 0.072f, MatColor(0.76f, 0.44f, 0.14f), 2.0f, 606u);
			}
			break;
		}

		case Godot3DWagonKind::CottonCandy: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.115f, MatColor(0.94f, 0.88f, 0.94f), 0.0f, MatColor(0.82f, 0.50f, 0.72f), 0.018f, false);
			if (loaded) {
				Color pink(0.98f, 0.56f, 0.78f, 0.0f);
				Color lavender(0.82f, 0.64f, 0.96f, 0.0f);
				for (int i = 0; i < 4; i++) {
					float pz = -0.15f + static_cast<float>(i) * 0.10f;
					m.add_sphere_tank(Vector3((i & 1) ? 0.02f : -0.02f, 0.205f, pz), 0.072f, 0.068f, 0.074f, 10, (i & 1) ? lavender : pink, 3.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Cola: {
			// Cherry-cola red cylindrical soda tanker w/ crisp white stripe & twin chrome domes
			Color cola_red(0.84f, 0.12f, 0.15f, 0.0f);
			Color crisp_white(0.96f, 0.96f, 0.98f, 0.0f);
			AddCylindricalTankerCar(m, 0.096f, 0.47f, cola_red, 0.0f, cola_red, steel, 1.0f, crisp_white, true, false);
			break;
		}

		case Godot3DWagonKind::Plastic: {
			// Bright cyan chemical/pellet tank car w/ safety-yellow rings
			Color cyan_tank(0.16f, 0.70f, 0.84f, 0.0f);
			Color yellow_band(0.96f, 0.84f, 0.18f, 0.0f);
			AddCylindricalTankerCar(m, 0.095f, 0.47f, cyan_tank, 0.0f, cyan_tank, yellow_band, 0.0f, yellow_band, true, false);
			break;
		}

		case Godot3DWagonKind::Toys: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Playful bright red/yellow/blue Toyland Express boxcar
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.232f, 0.205f, 0.53f), MatColor(0.90f, 0.22f, 0.24f), 0.0f);
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.238f, 0.064f, 0.534f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0.0f, 0.180f, 0.0f), Vector3(0.242f, 0.175f, 0.14f), MatColor(0.96f, 0.82f, 0.18f), 0.0f);
			m.add_pitched_roof(Vector3(0.0f, 0.286f, 0.0f), 0.242f, 0.536f, 0.036f, false, MatColor(0.20f, 0.56f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Batteries: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			float deck_y = 0.076f;
			m.add_box(Vector3(0.0f, deck_y + 0.008f, 0.0f), Vector3(0.232f, 0.016f, 0.53f), iron, 1.0f);
			m.add_box(Vector3(0.0f, deck_y + 0.026f, 0.0f), Vector3(0.236f, 0.022f, 0.52f), MatColor(0.84f, 0.52f, 0.16f), 1.0f);
			if (loaded) {
				Color copper_top(0.86f, 0.48f, 0.18f, 0.0f);
				Color cell_black(0.14f, 0.14f, 0.16f, 0.0f);
				for (int i = 0; i < 4; i++) {
					float bz = -0.17f + static_cast<float>(i) * 0.113f;
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.016f, bz), 0.046f, 0.046f, 0.125f, 12, cell_black, 0.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.141f, bz), 0.046f, 0.046f, 0.048f, 12, copper_top, 1.0f);
					m.add_prism_cone(Vector3(0.0f, deck_y + 0.189f, bz), 0.018f, 0.018f, 0.016f, 10, steel, 1.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::Sweets: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			// Peppermint pink & cream candy boxcar
			m.add_box(Vector3(0.0f, 0.184f, 0.0f), Vector3(0.232f, 0.205f, 0.53f), MatColor(0.98f, 0.78f, 0.86f), 0.0f);
			for (int i = -2; i <= 2; i++) {
				float cz = static_cast<float>(i) * 0.10f;
				m.add_box(Vector3(0.0f, 0.184f, cz), Vector3(0.238f, 0.206f, 0.042f), MatColor(0.92f, 0.24f, 0.42f), 0.0f);
			}
			m.add_pitched_roof(Vector3(0.0f, 0.286f, 0.0f), 0.242f, 0.536f, 0.032f, false, MatColor(0.98f, 0.96f, 0.92f), 0.0f);
			break;
		}

		case Godot3DWagonKind::Bubbles: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.070f, MatColor(0.42f, 0.78f, 0.92f), 1.0f, steel, 0.016f, false);
			if (loaded) {
				Color bubble(0.58f, 0.92f, 1.00f, 0.0f);
				for (float bz : {-0.14f, 0.0f, 0.14f}) {
					m.add_sphere_tank(Vector3(0.0f, 0.175f, bz), 0.068f, 0.068f, 0.068f, 14, bubble, 2.0f);
				}
			}
			break;
		}

		case Godot3DWagonKind::FizzyDrinks: {
			AddWagonChassis(m, 0.56f, 0.23f, 0.024f, true);
			AddOpenHopperShell(m, 0.52f, 0.232f, 0.085f, MatColor(0.96f, 0.80f, 0.20f), 0.0f, steel, 0.018f, false);
			if (loaded) {
				Color green_glass(0.18f, 0.74f, 0.36f, 0.0f);
				Color amber_glass(0.88f, 0.46f, 0.12f, 0.0f);
				for (int r = 0; r < 3; r++) {
					float bz = -0.135f + static_cast<float>(r) * 0.135f;
					for (float bx : {-0.044f, 0.044f}) {
						Color gc = ((r + (bx > 0.0f ? 1 : 0)) & 1) ? amber_glass : green_glass;
						Vector3 base(bx, 0.095f, bz);
						m.add_prism_cone(base, 0.030f, 0.030f, 0.105f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.105f, 0.0f), 0.030f, 0.014f, 0.040f, 10, gc, 2.0f);
						m.add_prism_cone(base + Vector3(0.0f, 0.145f, 0.0f), 0.016f, 0.016f, 0.014f, 8, steel, 1.0f);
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

void BuildTrainWagonMeshes(
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &empty_meshes,
	std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DWagonKind::Count)> &loaded_meshes)
{
	constexpr size_t kCount = static_cast<size_t>(Godot3DWagonKind::Count);
	for (size_t i = 0; i < kCount; i++) {
		Godot3DWagonKind kind = static_cast<Godot3DWagonKind>(i);
		BuildSingleTrainWagonMesh(kind, false, empty_meshes[i]);
		if (Godot3DWagonHasOpenCargo(kind)) {
			BuildSingleTrainWagonMesh(kind, true, loaded_meshes[i]);
		} else {
			loaded_meshes[i] = empty_meshes[i];
		}
	}
}
