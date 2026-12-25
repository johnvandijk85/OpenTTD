// Included inside namespace Amsterdam3D in godot/src/openttd_amsterdam_3d.inl (right after openttd_amsterdam_100_ext.inl)
// Bespoke 3D architecture for all real-world buildings at Overhoeks (landmark_id 210..225 + OverhoeksWaterfront = 9).

// Helper: wrap vertical mullions / window grid cleanly around all 4 street-facing sides of a rectangular tower.
inline void AddOHFourSideGrid(MeshData &b, const Vector3 &c, float sx, float sz, float y0, float y1, int nx, int ny, const Color &glass_c, const Color &rib_c, float w_box = 0.14f, float h_box = 0.10f)
{
	const float hx = sx * 0.5f;
	const float hz = sz * 0.5f;
	for (int f = 0; f < 4; f++) {
		const float span = (f & 1) ? sz : sx;
		const float dist = (f & 1) ? hx : hz;
		AddExtWindowGrid(b, c, f, dist + 0.008f, span * 0.78f, y0, y1, nx, ny, glass_c, w_box, h_box, 6.0f, 0.28f);
		for (int ri = 0; ri < 2; ri++) {
			float rx = (ri == 0) ? -span * 0.44f : span * 0.44f;
			RBox(b, c, f, rx, (y0 + y1) * 0.5f, dist + 0.012f, 0.042f, (y1 - y0) + 0.16f, 0.032f, rib_c, 5.0f, 0.78f);
		}
	}
}

// Helper: build a refined Overhoeks Strip residential highrise (211..215) with distinct facade palette, bands, balconies & rooftop penthouse.
inline void BuildOverhoeksStripTower(MeshData &b, const Vector3 &c, int rot, float h, const Color &wall, const Color &band, const Color &accent, const Color &glass_c, int style_var)
{
	const Color leaf_c(0.20f, 0.48f, 0.22f);
	const Color white_rail(0.92f, 0.92f, 0.90f);
	// Dark basalt waterfront plinth & glazed lobby colonnade
	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.46f, 0.48f, 0.50f), 7.0f, 0.0f);
	RBox(b, c, rot, 0.0f, 0.19f, 0.0f, 1.62f, 0.26f, 1.62f, glass_c, 6.0f, 0.30f);
	RBox(b, c, rot, 0.0f, 0.32f, 0.0f, 1.72f, 0.045f, 1.72f, band, 7.0f, 0.0f);

	// Main tower shaft (strictly inside 2x2 footprint)
	const float tw = 1.24f;
	const float td = 1.18f;
	const float y_base = 0.34f;
	const float shaft_h = h - 0.52f;
	RBox(b, c, rot, 0.0f, y_base + shaft_h * 0.5f, 0.0f, tw, shaft_h, td, wall, (style_var & 1) ? 7.0f : 0.0f, (style_var & 1) ? 0.0f : 0.42f);

	// Wrap-around window bays & crisp horizontal balcony/slab bands on ALL 4 facades
	const int n_bands = 6;
	for (int k = 1; k <= n_bands; k++) {
		float by = y_base + shaft_h * (static_cast<float>(k) / static_cast<float>(n_bands + 1));
		float proj = (style_var == 2 || style_var == 3) ? 0.12f : 0.06f;
		RBox(b, c, rot, 0.0f, by, 0.0f, tw + proj, 0.036f, td + proj, band, 5.0f, 0.78f);
		if (style_var == 2 || style_var == 3) {
			// Crisp white-railed panoramic glass balconies wrapping all 4 corners
			RBox(b, c, rot, 0.0f, by + 0.038f, 0.0f, tw + proj + 0.01f, 0.032f, td + proj + 0.01f, white_rail, 6.0f, 0.34f);
		}
	}
	AddOHFourSideGrid(b, c, tw, td, y_base + 0.14f, y_base + shaft_h - 0.10f, 4, 6, glass_c, accent, 0.15f, 0.11f);

	// Recessed corner loggia accent fins
	for (float sx : {-tw * 0.50f, tw * 0.50f}) {
		for (float sz : {-td * 0.50f, td * 0.50f}) {
			RBox(b, c, rot, sx, y_base + shaft_h * 0.5f, sz, 0.09f, shaft_h, 0.09f, accent, 5.0f, 0.80f);
		}
	}

	// Setback penthouse crown & lush Overhoeks rooftop terrace garden
	const float y_top = y_base + shaft_h;
	RBox(b, c, rot, 0.0f, y_top + 0.09f, 0.0f, tw * 0.72f, 0.18f, td * 0.70f, accent, 5.0f, 0.80f);
	RBox(b, c, rot, 0.0f, y_top + 0.10f, 0.0f, tw * 0.74f, 0.10f, td * 0.72f, glass_c, 6.0f, 0.32f);
	RBox(b, c, rot, 0.0f, y_top + 0.19f, 0.0f, tw * 0.78f, 0.035f, td * 0.76f, band, 5.0f, 0.82f);
	b.add_foliage_cluster(RPos(c, rot, -tw * 0.36f, y_top + 0.06f, td * 0.32f), 0.13f, 0.07f, 0.13f, 5, leaf_c, 3.0f);
	b.add_foliage_cluster(RPos(c, rot,  tw * 0.36f, y_top + 0.06f, -td * 0.32f), 0.13f, 0.07f, 0.13f, 5, leaf_c, 3.0f);
}

// Helper: build a lush contemporary Overhoeks campus courtyard block (220..225).
inline void BuildOverhoeksCourtyardBlock(MeshData &b, const Vector3 &c, int rot, float h_main, const Color &wall, const Color &trim, const Color &accent, bool twin_wings = false)
{
	const Color glass_c(0.24f, 0.42f, 0.58f);
	const Color leaf_c(0.20f, 0.48f, 0.20f);
	const Color white_rail(0.92f, 0.92f, 0.89f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.52f, 0.54f, 0.54f), 7.0f, 0.0f);
	if (twin_wings) {
		// Twin stepped waterfront blocks framing a landscaped green canal lane
		for (int w = 0; w < 2; w++) {
			float wx = (w == 0) ? -0.48f : 0.48f;
			float wh = (w == 0) ? h_main : h_main * 0.80f;
			RBox(b, c, rot, wx, 0.06f + wh * 0.5f, 0.0f, 0.72f, wh, 1.66f, wall, 0.0f, 0.42f);
			for (int k = 1; k <= 3; k++) {
				RBox(b, c, rot, wx, 0.06f + wh * (0.25f * k), 0.0f, 0.78f, 0.032f, 1.72f, trim, 5.0f, 0.78f);
			}
			AddOHFourSideGrid(b, c + RotVecY(wx, 0.0f, 0.0f, rot), 0.72f, 1.66f, 0.20f, wh - 0.06f, 3, 3, glass_c, accent, 0.12f, 0.10f);
			RBox(b, c, rot, wx, 0.06f + wh + 0.025f, 0.0f, 0.66f, 0.045f, 1.56f, leaf_c, 3.0f, 0.0f);
		}
		b.add_foliage_cluster(RPos(c, rot, 0.0f, 0.18f, 0.0f), 0.18f, 0.14f, 0.22f, 5, leaf_c, 3.0f);
		return;
	}

	// Perimeter U/courtyard block with stepped corner heights & lush green interior garden
	const float h_low = h_main * 0.72f;
	RBox(b, c, rot, 0.0f, 0.06f + h_low * 0.5f, -0.62f, 1.78f, h_low, 0.50f, wall, 0.0f, 0.42f);
	RBox(b, c, rot, 0.0f, 0.06f + h_low * 0.5f,  0.62f, 1.78f, h_low, 0.50f, wall, 0.0f, 0.42f);
	RBox(b, c, rot, -0.66f, 0.06f + h_main * 0.5f, 0.0f, 0.48f, h_main, 1.72f, wall, 0.0f, 0.42f);
	RBox(b, c, rot,  0.66f, 0.06f + h_main * 0.44f, 0.0f, 0.48f, h_main * 0.88f, 1.72f, ShadeCol(wall, 0.92f), 0.0f, 0.42f);

	// Crisp white horizontal balcony ribbons & timber accent frames on all 4 outer sides
	for (int k = 1; k <= 3; k++) {
		float by = 0.06f + h_low * (0.28f * k);
		RBox(b, c, rot, 0.0f, by, 0.0f, 1.84f, 0.034f, 1.80f, trim, 5.0f, 0.78f);
	}
	for (int f = 0; f < 4; f++) {
		AddExtWindowGrid(b, c, f, 0.88f, 1.44f, 0.22f, h_low - 0.06f, 5, 3, glass_c, 0.16f, 0.10f, 6.0f, 0.28f);
	}
	// Cantilevered white corner balconies
	RBox(b, c, rot, -0.66f, 0.06f + h_main, 0.0f, 0.52f, 0.04f, 1.76f, white_rail, 5.0f, 0.80f);
	RBox(b, c, rot, -0.66f, 0.10f + h_main, 0.0f, 0.40f, 0.05f, 1.56f, leaf_c, 3.0f, 0.0f);
	// Lush central courtyard trees & green sedum roof accents
	b.add_foliage_cluster(RPos(c, rot, 0.0f, 0.22f, 0.0f), 0.28f, 0.18f, 0.28f, 6, leaf_c, 3.0f);
	RBox(b, c, rot, 0.66f, 0.06f + h_main * 0.88f + 0.03f, 0.0f, 0.42f, 0.05f, 1.56f, accent, 5.0f, 0.78f);
}

inline bool TryAddOverhoeksLandmark(MeshData &b, const Godot3DTileData &td, const Vector3 &tile_center, int rot)
{
	const auto kind = static_cast<Godot3DLandmarkKind>(td.landmark_id);
	const Vector3 c2x2 = tile_center + Vector3(0.5f, 0.0f, 0.5f);
	const Vector3 c2x1 = tile_center + Vector3(0.5f, 0.0f, 0.0f);
	const Color glass_blue(0.24f, 0.44f, 0.64f);
	const Color glass_dark(0.12f, 0.18f, 0.26f);
	const Color sandstone(0.84f, 0.79f, 0.68f);
	const Color pale_stone(0.90f, 0.88f, 0.82f);
	const Color bronze(0.58f, 0.46f, 0.30f);
	const Color white_c(0.94f, 0.94f, 0.92f);
	const Color dark_slate(0.20f, 0.22f, 0.26f);
	const Color brick_red(0.56f, 0.22f, 0.16f);
	const Color timber(0.64f, 0.44f, 0.26f);
	const Color gold_champ(0.84f, 0.72f, 0.46f);

	switch (kind) {
		case Godot3DLandmarkKind::OverhoeksYTowers: { // 2x2 Y-Towers (110m Maritim Hotel & 101m Y-Residences — tallest in Noord!)
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.50f, 0.52f, 0.56f), 7.0f, 0.0f);
			// Broad 2-story glazed congress podium linking both twin skyscrapers
			RBox(b, c2x2, rot, 0.0f, 0.22f, 0.0f, 1.84f, 0.32f, 1.82f, glass_dark, 6.0f, 0.32f);
			RBox(b, c2x2, rot, 0.0f, 0.39f, 0.0f, 1.88f, 0.055f, 1.86f, pale_stone, 7.0f, 0.0f);
			for (int f = 0; f < 4; f++) {
				AddExtWindowGrid(b, c2x2, f, 0.92f, 1.62f, 0.22f, 0.22f, 5, 1, Color(1.0f, 0.88f, 0.56f), 0.22f, 0.16f, 6.0f, 0.82f);
			}
			// Twin soaring stepped sandstone & bronze-fin skyscrapers (2.65m Maritim Hotel + 2.35m Residential)
			RBox(b, c2x2, rot, -0.44f, 0.42f + 1.12f, -0.10f, 0.76f, 2.24f, 0.96f, pale_stone, 7.0f, 0.0f);
			AddOHFourSideGrid(b, c2x2 + RotVecY(-0.44f, 0.0f, -0.10f, rot), 0.76f, 0.96f, 0.56f, 2.48f, 3, 8, glass_blue, bronze, 0.14f, 0.11f);
			// Glowing Skybar crown on Maritim Hotel
			RBox(b, c2x2, rot, -0.44f, 2.58f, -0.10f, 0.80f, 0.11f, 1.00f, Color(1.0f, 0.88f, 0.58f), 6.0f, 0.90f);
			RBox(b, c2x2, rot, -0.44f, 2.66f, -0.10f, 0.82f, 0.05f, 1.02f, dark_slate, 5.0f, 0.84f);

			RBox(b, c2x2, rot,  0.46f, 0.42f + 0.96f,  0.14f, 0.74f, 1.92f, 0.92f, sandstone, 7.0f, 0.0f);
			AddOHFourSideGrid(b, c2x2 + RotVecY(0.46f, 0.0f, 0.14f, rot), 0.74f, 0.92f, 0.56f, 2.22f, 3, 7, glass_dark, pale_stone, 0.14f, 0.11f);
			RBox(b, c2x2, rot,  0.46f, 2.35f,  0.14f, 0.64f, 0.06f, 0.82f, bronze, 5.0f, 0.82f);
			return true;
		}
		case Godot3DLandmarkKind::OverhoeksDeWillem: // 75m warm red-brown brick tower + cream sandstone bands
			BuildOverhoeksStripTower(b, c2x2, rot, 1.85f, brick_red, pale_stone, sandstone, glass_blue, 0);
			return true;
		case Godot3DLandmarkKind::OverhoeksDeJakoba: // 75m sleek cream limestone & dark bronze gridded tower
			BuildOverhoeksStripTower(b, c2x2, rot, 1.90f, pale_stone, bronze, dark_slate, glass_dark, 1);
			return true;
		case Godot3DLandmarkKind::OverhoeksDeEuropa: // 68m warm terracotta-ochre brick + wrap-around white balconies
			BuildOverhoeksStripTower(b, c2x2, rot, 1.68f, Color(0.68f, 0.42f, 0.24f), white_c, sandstone, glass_blue, 2);
			return true;
		case Godot3DLandmarkKind::OverhoeksDeGriet: // 72m sculptural dark-slate & crisp white-ribbon tower
			BuildOverhoeksStripTower(b, c2x2, rot, 1.78f, Color(0.24f, 0.26f, 0.30f), white_c, Color(0.44f, 0.46f, 0.50f), glass_blue, 3);
			return true;
		case Godot3DLandmarkKind::OverhoeksDeLoek: // 66m pale limestone & champagne bronze tower
			BuildOverhoeksStripTower(b, c2x2, rot, 1.64f, sandstone, gold_champ, pale_stone, glass_dark, 1);
			return true;
		case Godot3DLandmarkKind::OverhoeksBoldTower: { // Iconic 75m black photovoltaic glass solar tower + champagne-gold slabs!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.40f, 0.42f, 0.46f), 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.22f, 0.0f, 1.62f, 0.32f, 1.62f, Color(0.10f, 0.12f, 0.16f), 6.0f, 0.34f);
			// Sleek deep-black photovoltaic shaft
			RBox(b, c2x2, rot, 0.0f, 0.38f + 0.80f, 0.0f, 1.18f, 1.60f, 1.12f, Color(0.08f, 0.09f, 0.13f), 6.0f, 0.38f);
			// Dramatic champagne-gold horizontal cantilevered balcony bands wrapping all 4 sides
			for (int k = 0; k < 8; k++) {
				float by = 0.44f + k * 0.19f;
				float ex = (k & 1) ? 0.14f : 0.07f;
				RBox(b, c2x2, rot, 0.0f, by, 0.0f, 1.18f + ex, 0.036f, 1.12f + ex, gold_champ, 5.0f, 0.86f);
			}
			// Angled gleaming rooftop solar panel array crown
			RBox(b, c2x2, rot, 0.0f, 2.02f, 0.0f, 1.04f, 0.08f, 0.98f, Color(0.14f, 0.26f, 0.46f), 6.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 2.07f, 0.0f, 0.82f, 0.04f, 0.78f, gold_champ, 5.0f, 0.88f);
			return true;
		}
		case Godot3DLandmarkKind::OverhoeksThisIsHolland: { // Futuristic white 5D Flight Experience dome between EYE & A'DAM!
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.58f, 0.62f), 7.0f, 0.0f);
			// Circular glazed base drum with glowing azure-blue entrance ring
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 0.06f, 0.0f), 0.84f, 0.84f, 0.24f, 16, glass_blue, 6.0f, 0.34f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 0.30f, 0.0f), 0.88f, 0.88f, 0.05f, 16, Color(0.14f, 0.68f, 1.0f), 6.0f, 0.92f);
			// Gleaming sculptural white dome housing the 5D flight theater
			b.add_sphere_tank(RPos(c2x2, rot, 0.0f, 0.34f, 0.0f), 0.80f, 0.72f, 0.80f, 16, white_c, 5.0f, 0.22f);
			// Sleek cantilevered entrance canopy facing Het IJ (+Z)
			RBox(b, c2x2, rot, 0.0f, 0.28f, 0.78f, 0.86f, 0.05f, 0.36f, white_c, 5.0f, 0.20f);
			RBox(b, c2x2, rot, 0.0f, 0.16f, 0.82f, 0.52f, 0.18f, 0.06f, Color(0.14f, 0.68f, 1.0f), 6.0f, 0.90f);
			return true;
		}
		case Godot3DLandmarkKind::OverhoeksGrootLab: { // 2x2 Historic 1938 Groot Laboratorium (A Lab) Shell brick courtyard!
			const Color terra(0.62f, 0.24f, 0.16f);
			RBox(b, c2x2, rot, 0.0f, 0.03f, 0.0f, 1.94f, 0.06f, 1.94f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			// U-shaped 1938 Delft/Amsterdam School red-brick & limestone courtyard laboratory
			RBox(b, c2x2, rot, 0.0f, 0.38f, -0.58f, 1.80f, 0.64f, 0.56f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, -0.62f, 0.38f, 0.14f, 0.56f, 0.64f, 1.38f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot,  0.62f, 0.38f, 0.14f, 0.56f, 0.64f, 1.38f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 0.70f, -0.58f, 1.84f, 0.04f, 0.60f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, 0.0f, 0.72f, -0.58f, 1.82f, 0.58f, 0.24f, true, terra, 2.0f, 0.38f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot, -0.62f, 0.70f, 0.14f, 0.60f, 1.40f, 0.22f, false, terra, 2.0f, 0.38f, &pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x2, rot,  0.62f, 0.70f, 0.14f, 0.60f, 1.40f, 0.22f, false, terra, 2.0f, 0.38f, &pale_stone, 7.0f, 0.0f);
			for (int f = 0; f < 4; f++) {
				AddExtWindowGrid(b, c2x2, f, 0.90f, 1.42f, 0.24f, 0.54f, 5, 2, glass_blue, 0.14f, 0.12f);
			}
			// Central stair/clock tower rising cleanly above the brick courtyard
			RBox(b, c2x2, rot, 0.0f, 0.58f, -0.56f, 0.42f, 1.04f, 0.42f, brick_red, 0.0f, 0.42f);
			RBox(b, c2x2, rot, 0.0f, 1.12f, -0.56f, 0.46f, 0.06f, 0.46f, pale_stone, 7.0f, 0.0f);
			RBox(b, c2x2, rot, 0.0f, 0.94f, -0.34f, 0.16f, 0.16f, 0.02f, Color(0.96f, 0.88f, 0.54f), 6.0f, 0.90f);
			b.add_prism_cone(RPos(c2x2, rot, 0.0f, 1.15f, -0.56f), 0.24f, 0.02f, 0.30f, 4, Color(0.28f, 0.58f, 0.48f), 5.0f, 0.55f, kPi * 0.25f);
			return true;
		}
		case Godot3DLandmarkKind::OverhoeksClinkNoord: { // 2x1 Historic 1920s Shell laboratory hostel (ClinkNOORD)
			const int eff_rot = rot & 2; // Non-square footprint safety
			RBox(b, c2x1, eff_rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 0.92f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
			RBox(b, c2x1, eff_rot, 0.0f, 0.38f, 0.0f, 1.78f, 0.64f, 0.78f, Color(0.46f, 0.19f, 0.14f), 0.0f, 0.42f);
			RBox(b, c2x1, eff_rot, 0.0f, 0.70f, 0.0f, 1.84f, 0.045f, 0.84f, pale_stone, 7.0f, 0.0f);
			RRoof(b, c2x1, eff_rot, 0.0f, 0.72f, 0.0f, 1.82f, 0.82f, 0.24f, true, dark_slate, 2.0f, 0.45f, &pale_stone, 7.0f, 0.0f);
			AddExtWindowGrid(b, c2x1, eff_rot, 0.398f, 1.48f, 0.26f, 0.54f, 6, 2, glass_blue, 0.13f, 0.12f);
			AddExtWindowGrid(b, c2x1, eff_rot ^ 2, 0.398f, 1.48f, 0.26f, 0.54f, 6, 2, glass_blue, 0.13f, 0.12f);
			return true;
		}
		case Godot3DLandmarkKind::OverhoeksPavilionGarden:
			BuildOverhoeksCourtyardBlock(b, c2x2, rot, 0.98f, brick_red, timber, pale_stone, false);
			return true;
		case Godot3DLandmarkKind::OverhoeksTheGrid:
			BuildOverhoeksCourtyardBlock(b, c2x2, rot, 1.06f, Color(0.80f, 0.72f, 0.56f), white_c, dark_slate, false);
			return true;
		case Godot3DLandmarkKind::OverhoeksBinnenDok:
			BuildOverhoeksCourtyardBlock(b, c2x2, rot, 1.12f, Color(0.68f, 0.48f, 0.26f), dark_slate, timber, false);
			return true;
		case Godot3DLandmarkKind::OverhoeksDeKade:
			BuildOverhoeksCourtyardBlock(b, c2x2, rot, 0.94f, Color(0.50f, 0.20f, 0.15f), white_c, pale_stone, true);
			return true;
		case Godot3DLandmarkKind::OverhoeksNoordkaap:
			BuildOverhoeksCourtyardBlock(b, c2x2, rot, 1.04f, Color(0.76f, 0.76f, 0.74f), timber, bronze, false);
			return true;
		case Godot3DLandmarkKind::OverhoeksBadhuiskade:
			BuildOverhoeksCourtyardBlock(b, c2x2, rot, 1.00f, Color(0.62f, 0.34f, 0.20f), pale_stone, dark_slate, true);
			return true;
		default:
			break;
	}
	return false;
}

// Bespoke contemporary Dutch waterfront infill architecture for Overhoeks (Godot3DArchStyle::OverhoeksWaterfront = 9)
inline bool AddOverhoeksWaterfrontHouse(MeshData &b, const Godot3DTileData &td, const Vector3 &origin, int tx, int ty, int rot, bool is_diag)
{
	HouseDetail3D::DiagRotGuard oh_guard{ b, b.verts.size(), origin, is_diag, 0.90f };
	const uint32_t h = HashTileCoord(tx, ty, td.house_style + 313U);
	const int var = static_cast<int>(h & 3u);
	const float bh = 0.56f + static_cast<float>((h >> 3) % 4) * 0.10f; // 0.56..0.86 (subordinate to 1.64..2.66 hero towers!)

	const Color brick_red(0.56f, 0.24f, 0.16f);
	const Color ochre_brick(0.72f, 0.56f, 0.34f);
	const Color travertine(0.86f, 0.83f, 0.76f);
	const Color charcoal(0.24f, 0.26f, 0.30f);
	const Color white_c(0.93f, 0.93f, 0.90f);
	const Color timber(0.62f, 0.42f, 0.24f);
	const Color glass_c(0.22f, 0.40f, 0.56f);
	const Color leaf_c(0.20f, 0.46f, 0.20f);

	RBox(b, origin, rot, 0.0f, 0.025f, 0.0f, 0.94f, 0.05f, 0.94f, Color(0.54f, 0.55f, 0.56f), 7.0f, 0.0f);
	if (var == 0) {
		// Warm Dutch red-brick apartment mid-rise w/ white glass balconies & green sedum roof
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.5f, 0.0f, 0.82f, bh, 0.74f, brick_red, 0.0f, 0.42f);
		for (int k = 1; k <= 2; k++) {
			RBox(b, origin, rot, 0.0f, 0.05f + bh * (0.33f * k), 0.0f, 0.88f, 0.030f, 0.80f, white_c, 5.0f, 0.78f);
		}
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.5f, 0.378f, 0.62f, bh * 0.74f, 0.016f, glass_c, 6.0f, 0.26f);
		RBox(b, origin, rot, 0.0f, 0.05f + bh + 0.022f, 0.0f, 0.74f, 0.04f, 0.66f, leaf_c, 3.0f, 0.0f);
	} else if (var == 1) {
		// Cream travertine & warm timber cantilevered Overhoeks waterfront block
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.44f, 0.0f, 0.80f, bh * 0.88f, 0.72f, travertine, 7.0f, 0.0f);
		RBox(b, origin, rot, 0.04f, 0.05f + bh * 0.86f, 0.04f, 0.86f, bh * 0.28f, 0.76f, timber, 4.0f, 0.72f);
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.44f, 0.368f, 0.60f, bh * 0.62f, 0.016f, glass_c, 6.0f, 0.26f);
	} else if (var == 2) {
		// Golden-ochre brick stepped townhouses + rooftop greenery
		RBox(b, origin, rot, -0.18f, 0.05f + bh * 0.5f, 0.0f, 0.42f, bh, 0.70f, ochre_brick, 0.0f, 0.42f);
		RBox(b, origin, rot,  0.22f, 0.05f + bh * 0.38f, 0.0f, 0.38f, bh * 0.76f, 0.66f, white_c, 7.0f, 0.0f);
		RBox(b, origin, rot, -0.18f, 0.05f + bh * 0.5f, 0.358f, 0.26f, bh * 0.72f, 0.016f, glass_c, 6.0f, 0.26f);
		b.add_foliage_cluster(RPos(origin, rot, 0.22f, 0.08f + bh * 0.76f, 0.0f), 0.12f, 0.08f, 0.12f, 5, leaf_c, 3.0f);
	} else {
		// Charcoal-brick & crisp white concrete-ribbon waterfront lofts
		RBox(b, origin, rot, 0.0f, 0.05f + bh * 0.5f, 0.0f, 0.80f, bh, 0.72f, charcoal, 0.0f, 0.42f);
		for (int k = 1; k <= 3; k++) {
			RBox(b, origin, rot, 0.0f, 0.05f + bh * (0.26f * k), 0.370f, 0.76f, 0.032f, 0.04f, white_c, 5.0f, 0.80f);
		}
		RBox(b, origin, rot, 0.0f, 0.05f + bh + 0.02f, 0.0f, 0.82f, 0.035f, 0.74f, timber, 4.0f, 0.72f);
	}
	return true;
}
