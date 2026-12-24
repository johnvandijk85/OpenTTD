// Included inside namespace Amsterdam3D in godot/src/openttd_amsterdam_3d.inl (right before TryAddLandmark)
// Provides bespoke 3D Dutch architectural geometry for 100 additional famous Amsterdam buildings (landmark_id 106..205).

enum class ExtArchType : uint8_t {
	ChurchSpire = 0,
	DomedChurchRotunda,
	MonumentalSanctuary,
	CanalMansionMuseum,
	MonumentalPalaceHotel,
	HistoricTheatreCinema,
	HistoricGateway,
	ClassicWindmill,
	GlassGreenhouse,
	BrickWarehouseOrHall,
	ModernTransitStation,
	ContemporaryCampusComplex,
	SculpturalWaterfrontIcon,
	ModernSkyscraperTower,
};

struct ExtLandmarkSpec {
	uint8_t fw;
	uint8_t fh;
	ExtArchType arch;
	uint8_t variant;
	float height;
	float wr, wg, wb; // Wall / primary RGB
	float ar, ag, ab; // Accent / trim / frame RGB
	float rr, rg, rb; // Roof / crown / secondary RGB
};

inline void AddExtWindowGrid(MeshData &b, const Vector3 &c, int rot, float z_face, float w_span, float y0, float y1, int nx, int ny, const Color &col, float w_box = 0.11f, float h_box = 0.14f, float mat = 6.0f, float det = 0.24f)
{
	if (nx <= 0 || ny <= 0) return;
	for (int iy = 0; iy < ny; iy++) {
		float ty = (ny == 1) ? 0.5f : static_cast<float>(iy) / static_cast<float>(ny - 1);
		float wy = y0 + (y1 - y0) * ty;
		for (int ix = 0; ix < nx; ix++) {
			float tx = (nx == 1) ? 0.5f : static_cast<float>(ix) / static_cast<float>(nx - 1);
			float wx = -w_span * 0.5f + w_span * tx;
			RBox(b, c, rot, wx, wy, z_face, w_box, h_box, 0.018f, col, mat, det);
		}
	}
}

inline void AddExtLatticeSail(MeshData &b, const Vector3 &hub, int rot, float ang, float len)
{
	const Color wood_dark(0.30f, 0.20f, 0.14f);
	const Color sail_white(0.94f, 0.92f, 0.86f);
	Vector3 dir_l(std::cos(ang), std::sin(ang), 0.0f);
	Vector3 tip = hub + RotVecY(dir_l.x * len, dir_l.y * len, 0.0f, rot);
	AddClosedBeam(b, hub, tip, 0.024f, 0.020f, wood_dark, 4.0f, 0.72f);
	Vector3 perp_l(-dir_l.y * 0.075f, dir_l.x * 0.075f, 0.01f);
	Vector3 s0 = hub + RotVecY(dir_l.x * 0.12f, dir_l.y * 0.12f, 0.01f, rot);
	Vector3 s1 = hub + RotVecY(dir_l.x * (len - 0.02f), dir_l.y * (len - 0.02f), 0.01f, rot);
	Vector3 off = RotVecY(perp_l.x, perp_l.y, perp_l.z, rot);
	b.add_quad_facing(s0, s1, s1 + off, s0 + off, RotVecY(0, 0, 1, rot), sail_white, Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), 4.0f, 0.65f);
	b.add_quad_facing(s0 + off, s1 + off, s1, s0, RotVecY(0, 0, -1, rot), ShadeCol(sail_white, 0.86f), Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1), 4.0f, 0.65f);
}

inline void BuildExtChurchSpire(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const Color glass_c(0.20f, 0.30f, 0.44f);
	const Color gold_c(0.92f, 0.74f, 0.24f);
	const bool long_x = (fw >= fh);
	const float nave_h = std::max(0.42f, s.height * 0.40f);
	const float nave_w = long_x ? bw * 0.88f : bw * 0.76f;
	const float nave_d = long_x ? bd * 0.62f : bd * 0.78f;

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
	RBox(b, c, rot, 0.0f, 0.06f + nave_h * 0.5f, 0.0f, nave_w, nave_h, nave_d, wall, 0.0f, 0.42f);
	if (fw >= 2.0f && fh >= 2.0f) {
		// Cruciform transept for monumental churches
		RBox(b, c, rot, 0.0f, 0.06f + nave_h * 0.48f, 0.0f, bw * 0.48f, nave_h * 0.96f, bd * 0.86f, ShadeCol(wall, 0.94f), 0.0f, 0.42f);
		RRoof(b, c, rot, 0.0f, 0.06f + nave_h * 0.96f, 0.0f, bw * 0.52f, bd * 0.90f, 0.26f, false, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
	}
	RRoof(b, c, rot, 0.0f, 0.06f + nave_h, 0.0f, nave_w + 0.06f, nave_d + 0.06f, 0.28f, long_x, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);

	// Lancet windows along flanks
	int nw = std::max(2, static_cast<int>(nave_w * 2.2f));
	AddExtWindowGrid(b, c, rot, nave_d * 0.5f + 0.008f, nave_w * 0.72f, 0.06f + nave_h * 0.34f, 0.06f + nave_h * 0.70f, nw, 1, glass_c, 0.09f, nave_h * 0.44f);
	AddExtWindowGrid(b, c, rot, -nave_d * 0.5f - 0.008f, nave_w * 0.72f, 0.06f + nave_h * 0.34f, 0.06f + nave_h * 0.70f, nw, 1, glass_c, 0.09f, nave_h * 0.44f);

	// Buttresses
	for (int i = -1; i <= 1; i++) {
		float bx = static_cast<float>(i) * (nave_w * 0.34f);
		RBox(b, c, rot, bx, 0.06f + nave_h * 0.42f, nave_d * 0.5f + 0.03f, 0.08f, nave_h * 0.84f, 0.08f, accent, 7.0f, 0.0f);
		RBox(b, c, rot, bx, 0.06f + nave_h * 0.42f, -nave_d * 0.5f - 0.03f, 0.08f, nave_h * 0.84f, 0.08f, accent, 7.0f, 0.0f);
	}

	if (s.variant == 0) {
		// Single soaring crossing tower & octagonal spire (Vondelkerk, Obrechtkerk, Dominicuskerk)
		const float tw = std::min(bw, bd) * 0.32f;
		const float th = s.height * 0.72f;
		RBox(b, c, rot, 0.0f, 0.06f + th * 0.5f, 0.0f, tw, th, tw, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + th * 0.82f, 0.0f, tw + 0.05f, 0.06f, tw + 0.05f, accent, 7.0f, 0.0f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + th, 0.0f), tw * 0.56f, 0.018f, s.height * 0.52f, 8, roof, 2.0f, 0.45f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + th + s.height * 0.52f, 0.0f), 0.020f, 0.008f, 0.12f, 6, gold_c, 5.0f, 0.85f);
	} else if (s.variant == 1) {
		// Twin front Neo-Gothic spires (De Krijtberg, Posthoornkerk)
		const float off = long_x ? bw * 0.24f : bw * 0.22f;
		const float tz = long_x ? bd * 0.18f : bd * 0.32f;
		const float tw = 0.26f;
		const float th = s.height * 0.62f;
		for (float sgn : {-1.0f, 1.0f}) {
			RBox(b, c, rot, sgn * off, 0.06f + th * 0.5f, tz, tw, th, tw, wall, 0.0f, 0.42f);
			RBox(b, c, rot, sgn * off, 0.06f + th, tz, tw + 0.04f, 0.05f, tw + 0.04f, accent, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c, rot, sgn * off, 0.06f + th + 0.02f, tz), tw * 0.52f, 0.015f, s.height * 0.44f, 4, roof, 2.0f, 0.45f, kPi * 0.25f);
			b.add_prism_cone(RPos(c, rot, sgn * off, 0.06f + th + 0.02f + s.height * 0.44f, tz), 0.016f, 0.006f, 0.09f, 4, gold_c, 5.0f, 0.85f);
		}
	} else if (s.variant == 2) {
		// Slender ridge flèche turret (Waalse Kerk, Agnietenkapel)
		RBox(b, c, rot, 0.0f, 0.06f + nave_h + 0.02f, nave_d * 0.46f, 0.26f, 0.18f, 0.08f, accent, 7.0f, 0.0f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + nave_h + 0.20f, 0.0f), 0.095f, 0.075f, 0.22f, 8, roof, 2.0f, 0.45f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + nave_h + 0.42f, 0.0f), 0.082f, 0.012f, 0.36f, 8, roof, 2.0f, 0.45f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + nave_h + 0.78f, 0.0f), 0.016f, 0.006f, 0.08f, 6, gold_c, 5.0f, 0.85f);
	} else {
		// Broad Amsterdam School brick gable tower (Chassékerk)
		const float th = s.height * 0.76f;
		RBox(b, c, rot, -bw * 0.22f, 0.06f + th * 0.5f, 0.0f, 0.44f, th, 0.40f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, -bw * 0.22f, 0.06f + th + 0.10f, 0.0f, 0.34f, 0.20f, 0.32f, ShadeCol(wall, 0.90f), 0.0f, 0.42f);
		RBox(b, c, rot, -bw * 0.22f, 0.06f + th + 0.22f, 0.0f, 0.40f, 0.045f, 0.38f, accent, 7.0f, 0.0f);
		RBox(b, c, rot, -bw * 0.22f, 0.06f + th * 0.74f, 0.206f, 0.16f, 0.16f, 0.02f, gold_c, 5.0f, 0.85f);
		b.add_prism_cone(RPos(c, rot, -bw * 0.22f, 0.06f + th + 0.24f, 0.0f), 0.18f, 0.018f, 0.24f, 4, roof, 2.0f, 0.45f, kPi * 0.25f);
	}
}

inline void BuildExtDomedChurch(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const Color glass_c(0.22f, 0.32f, 0.44f);
	const Color gold_c(0.92f, 0.74f, 0.24f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);

	if (s.variant == 0) {
		// Circular/octagonal rotunda + grand dome + lantern (Ronde Lutherse Kerk, Orgelpark)
		const float rad = std::min(bw, bd) * 0.42f;
		const float dh = s.height * 0.44f;
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f, 0.0f), rad, rad, dh, 14, wall, 0.0f, 0.42f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + dh, 0.0f), rad + 0.04f, rad + 0.04f, 0.055f, 14, accent, 7.0f, 0.0f);
		b.add_sphere_tank(RPos(c, rot, 0.0f, 0.06f + dh + 0.04f, 0.0f), rad * 0.96f, s.height * 0.48f, rad * 0.96f, 14, roof, 5.0f, 0.52f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + dh + s.height * 0.48f, 0.0f), rad * 0.22f, rad * 0.18f, 0.22f, 8, accent, 7.0f, 0.0f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + dh + s.height * 0.48f + 0.22f, 0.0f), rad * 0.20f, 0.02f, 0.20f, 8, roof, 5.0f, 0.55f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + dh + s.height * 0.48f + 0.42f, 0.0f), 0.022f, 0.008f, 0.10f, 6, gold_c, 5.0f, 0.85f);
		// Entrance portico
		RBox(b, c, rot, 0.0f, 0.06f + dh * 0.45f, rad * 0.94f, rad * 0.86f, dh * 0.88f, 0.20f, accent, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + dh * 0.34f, rad * 1.05f, rad * 0.44f, dh * 0.58f, 0.02f, glass_c, 6.0f, 0.20f);
	} else if (s.variant == 1) {
		// Neoclassical white portico + twin bell towers (Mozes en Aäronkerk)
		const float nh = 0.56f;
		RBox(b, c, rot, 0.0f, 0.06f + nh * 0.5f, -0.08f, bw * 0.88f, nh, bd * 0.72f, wall, 7.0f, 0.0f);
		RRoof(b, c, rot, 0.0f, 0.06f + nh, -0.08f, bw * 0.92f, bd * 0.76f, 0.24f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		// Classical pediment + columns facing +Z
		for (int i = 0; i < 4; i++) {
			float cx = -0.36f + i * 0.24f;
			RBox(b, c, rot, cx, 0.06f + nh * 0.48f, bd * 0.32f, 0.065f, nh * 0.92f, 0.065f, accent, 7.0f, 0.0f);
		}
		RRoof(b, c, rot, 0.0f, 0.06f + nh, bd * 0.28f, bw * 0.56f, 0.26f, 0.20f, false, accent, 7.0f, 0.0f);
		for (float sx : {-bw * 0.32f, bw * 0.32f}) {
			RBox(b, c, rot, sx, 0.06f + 0.56f, bd * 0.22f, 0.32f, 1.12f, 0.32f, accent, 7.0f, 0.0f);
			b.add_prism_cone(RPos(c, rot, sx, 1.18f, bd * 0.22f), 0.19f, 0.13f, 0.22f, 8, roof, 5.0f, 0.55f);
			b.add_prism_cone(RPos(c, rot, sx, 1.40f, bd * 0.22f), 0.14f, 0.015f, 0.28f, 8, roof, 5.0f, 0.55f);
		}
	} else {
		// Neoclassical brick facade + central bell cupola (De Duif)
		RBox(b, c, rot, 0.0f, 0.06f + 0.28f, 0.0f, bw * 0.90f, 0.56f, bd * 0.80f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + 0.56f, 0.0f, bw * 0.94f, 0.055f, bd * 0.84f, accent, 7.0f, 0.0f);
		RRoof(b, c, rot, 0.0f, 0.62f, 0.0f, bw * 0.92f, bd * 0.82f, 0.20f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, bd * 0.41f, bw * 0.68f, 0.34f, 0.34f, 4, 1, glass_c, 0.12f, 0.28f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.78f, bd * 0.24f), 0.14f, 0.12f, 0.24f, 8, accent, 7.0f, 0.0f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 1.02f, bd * 0.24f), 0.14f, 0.018f, 0.20f, 8, roof, 5.0f, 0.55f);
	}
}

inline void BuildExtSanctuary(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const Color glass_c(0.20f, 0.28f, 0.40f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.58f, 0.56f, 0.50f), 7.0f, 0.0f);

	if (s.variant == 0) {
		// Portugese Synagoge: grand austere brick hall + low courtyard cloister
		const float mh = 0.62f;
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, -0.18f, bw * 0.84f, mh, bd * 0.64f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh, -0.18f, bw * 0.88f, 0.05f, bd * 0.68f, accent, 7.0f, 0.0f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh + 0.02f, -0.18f, bw * 0.86f, bd * 0.66f, 0.22f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, -0.18f + bd * 0.328f, bw * 0.68f, 0.36f, 0.36f, 5, 1, glass_c, 0.11f, 0.34f);
		// Low surrounding brick cloister wings enclosing sandy forecourt
		RBox(b, c, rot, -bw * 0.36f, 0.18f, bd * 0.28f, 0.24f, 0.24f, bd * 0.34f, ShadeCol(wall, 0.90f), 0.0f, 0.42f);
		RBox(b, c, rot, bw * 0.36f, 0.18f, bd * 0.28f, 0.24f, 0.24f, bd * 0.34f, ShadeCol(wall, 0.90f), 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.16f, bd * 0.44f, bw * 0.86f, 0.20f, 0.14f, accent, 7.0f, 0.0f);
	} else if (s.variant == 1) {
		// Joods Museum: interconnected historic synagogues + gleaming glazed atrium bridge
		RBox(b, c, rot, -bw * 0.24f, 0.36f, -0.06f, bw * 0.42f, 0.60f, bd * 0.72f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, bw * 0.24f, 0.32f, 0.04f, bw * 0.42f, 0.52f, bd * 0.68f, ShadeCol(wall, 0.90f), 0.0f, 0.42f);
		RRoof(b, c, rot, -bw * 0.24f, 0.66f, -0.06f, bw * 0.46f, bd * 0.76f, 0.22f, false, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		RRoof(b, c, rot, bw * 0.24f, 0.58f, 0.04f, bw * 0.46f, bd * 0.72f, 0.20f, false, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		// Modern glass link atrium
		RBox(b, c, rot, 0.0f, 0.36f, 0.0f, bw * 0.24f, 0.58f, bd * 0.52f, Color(0.42f, 0.64f, 0.80f), 6.0f, 0.28f);
	} else if (s.variant == 2) {
		// Oost-Indisch Huis: VOC red-brick courtyard HQ w/ stepped gables
		RBox(b, c, rot, 0.0f, 0.28f, -bd * 0.28f, bw * 0.92f, 0.44f, 0.30f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, -bw * 0.32f, 0.28f, 0.06f, 0.30f, 0.44f, bd * 0.68f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, bw * 0.32f, 0.28f, 0.06f, 0.30f, 0.44f, bd * 0.68f, wall, 0.0f, 0.42f);
		RRoof(b, c, rot, 0.0f, 0.50f, -bd * 0.28f, bw * 0.96f, 0.34f, 0.20f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddDutchGable(b, c, rot, -bw * 0.32f, 0.50f, 0.40f, 0.30f, 0.24f, 0, wall, accent, roof, true);
		AddDutchGable(b, c, rot, bw * 0.32f, 0.50f, 0.40f, 0.30f, 0.24f, 0, wall, accent, roof, true);
	} else {
		// Compact historic sanctuary (Uilenburgersjoel, Verzetsmuseum)
		const float mh = s.height;
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.88f, mh, bd * 0.82f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw * 0.92f, 0.05f, bd * 0.86f, accent, 7.0f, 0.0f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh + 0.02f, 0.0f, bw * 0.90f, bd * 0.84f, 0.20f, (fw >= fh), roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, bd * 0.418f, bw * 0.62f, 0.06f + mh * 0.48f, 0.06f + mh * 0.48f, std::max(2, static_cast<int>(fw) * 2), 1, glass_c, 0.11f, mh * 0.46f);
	}
}

inline void BuildExtCanalMansion(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.14f;
	const float bd = fh - 0.16f;
	const float mh = s.height;
	const Color glass_c(0.16f, 0.22f, 0.30f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.56f, 0.54f, 0.50f), 7.0f, 0.0f);
	RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw, mh, bd, wall, 0.0f, 0.42f);
	RBox(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw + 0.04f, 0.048f, bd + 0.04f, accent, 7.0f, 0.0f);

	int nx = std::max(3, static_cast<int>(fw * 3.0f));
	int ny = (mh >= 0.64f) ? 3 : 2;
	AddExtWindowGrid(b, c, rot, bd * 0.5f + 0.008f, bw * 0.78f, 0.20f, mh - 0.04f, nx, ny, glass_c, 0.10f, 0.12f);
	AddExtWindowGrid(b, c, rot, -bd * 0.5f - 0.008f, bw * 0.78f, 0.20f, mh - 0.04f, nx, ny, glass_c, 0.10f, 0.12f);

	// Front sandstone stoop (stoep)
	RBox(b, c, rot, 0.0f, 0.085f, bd * 0.5f + 0.038f, 0.24f, 0.06f, 0.08f, accent, 7.0f, 0.0f);

	if (s.variant == 0) {
		// Rembrandthuis style: red shutters + classical sandstone pediment
		RRoof(b, c, rot, 0.0f, 0.06f + mh + 0.02f, 0.0f, bw + 0.02f, bd + 0.02f, 0.22f, false, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + mh + 0.04f, bd * 0.49f, bw * 0.76f, 0.08f, 0.06f, accent, 7.0f, 0.0f);
		const Color red_shut(0.70f, 0.14f, 0.12f);
		RBox(b, c, rot, -0.32f, 0.26f, bd * 0.515f, 0.045f, 0.14f, 0.02f, red_shut, 4.0f, 0.65f);
		RBox(b, c, rot, 0.32f, 0.26f, bd * 0.515f, 0.045f, 0.14f, 0.02f, red_shut, 4.0f, 0.65f);
	} else if (s.variant == 1) {
		// Grand neoclassical double mansion (Trippenhuis, Felix Meritis, Allard Pierson, Maagdenhuis)
		RRoof(b, c, rot, 0.0f, 0.06f + mh + 0.02f, 0.0f, bw + 0.04f, bd + 0.04f, 0.22f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		for (int i = -1; i <= 1; i++) {
			RBox(b, c, rot, static_cast<float>(i) * bw * 0.20f, 0.06f + mh * 0.52f, bd * 0.506f, 0.055f, mh * 0.90f, 0.036f, accent, 7.0f, 0.0f);
		}
		RRoof(b, c, rot, 0.0f, 0.06f + mh + 0.02f, bd * 0.42f, bw * 0.56f, 0.20f, 0.16f, false, accent, 7.0f, 0.0f);
		// Iconic twin chimneys
		for (float sx : {-bw * 0.38f, bw * 0.38f}) {
			RBox(b, c, rot, sx, 0.06f + mh + 0.22f, 0.0f, 0.12f, 0.28f, 0.12f, accent, 7.0f, 0.0f);
		}
	} else if (s.variant == 2) {
		// Ornate Dutch Renaissance stepped/scroll gable (Bartolotti, Huis met de Hoofden, Cromhouthuis)
		RRoof(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw, bd, 0.24f, false, roof, 2.0f, 0.45f, &wall, 0.0f, 0.42f);
		AddDutchGable(b, c, rot, 0.0f, 0.06f + mh, bd * 0.50f, bw * 0.92f, 0.28f, 0, wall, accent, roof, true);
	} else {
		// Classic neck/bell/cornice canal mansion (Van Loon, Willet-Holthuysen, Marseille, Foam, etc.)
		int gtype = 1 + (static_cast<int>(s.fw + s.fh) + static_cast<int>(s.wr * 10.0f)) % 3;
		RRoof(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw, bd, 0.22f, false, roof, 2.0f, 0.45f, &wall, 0.0f, 0.42f);
		AddDutchGable(b, c, rot, 0.0f, 0.06f + mh, bd * 0.50f, bw * 0.88f, 0.24f, gtype, wall, accent, roof, true);
	}
}

inline void BuildExtPalaceHotel(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const float mh = s.height;
	const Color glass_c(0.18f, 0.28f, 0.40f);
	const Color gold_c(0.92f, 0.74f, 0.24f);
	const Color copper_c(0.28f, 0.62f, 0.50f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);

	if (s.variant == 0) {
		// Grand Beaux-Arts mansard palace (Krasnapolsky, De L'Europe, Victoria Hotel)
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw, mh, bd, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.30f, 0.0f, bw + 0.03f, 0.045f, bd + 0.03f, accent, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw + 0.04f, 0.05f, bd + 0.04f, accent, 7.0f, 0.0f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh + 0.02f, 0.0f, bw + 0.02f, bd + 0.02f, 0.26f, (fw >= fh), roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, bd * 0.5f + 0.008f, bw * 0.84f, 0.22f, mh - 0.06f, static_cast<int>(fw * 3.0f), 3, glass_c, 0.11f, 0.13f);
		AddExtWindowGrid(b, c, rot, -bd * 0.5f - 0.008f, bw * 0.84f, 0.22f, mh - 0.06f, static_cast<int>(fw * 3.0f), 3, glass_c, 0.11f, 0.13f);
		// Signature copper corner turret dome
		b.add_prism_cone(RPos(c, rot, bw * 0.38f, 0.06f + mh, bd * 0.36f), 0.19f, 0.17f, 0.24f, 10, accent, 7.0f, 0.0f);
		b.add_sphere_tank(RPos(c, rot, bw * 0.38f, 0.30f + mh, bd * 0.36f), 0.18f, 0.19f, 0.18f, 10, copper_c, 5.0f, 0.55f);
		b.add_prism_cone(RPos(c, rot, bw * 0.38f, 0.49f + mh, bd * 0.36f), 0.022f, 0.008f, 0.10f, 6, gold_c, 5.0f, 0.85f);
	} else if (s.variant == 1) {
		// U-courtyard civic palace + clock gable or glass atrium roof (Sofitel The Grand, Conservatorium, Hotel Arena)
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, -bd * 0.24f, bw, mh, bd * 0.46f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, -bw * 0.34f, 0.06f + mh * 0.5f, bd * 0.16f, bw * 0.30f, mh, bd * 0.52f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, bw * 0.34f, 0.06f + mh * 0.5f, bd * 0.16f, bw * 0.30f, mh, bd * 0.52f, wall, 0.0f, 0.42f);
		// Glazed courtyard roof
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.62f, bd * 0.12f, bw * 0.42f, mh * 0.40f, bd * 0.44f, Color(0.44f, 0.66f, 0.82f), 6.0f, 0.30f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh, -bd * 0.24f, bw + 0.04f, bd * 0.50f, 0.24f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, -bd * 0.476f, bw * 0.82f, 0.20f, mh - 0.06f, 5, 2, glass_c, 0.12f, 0.14f);
		// Central clock cupola
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + mh + 0.16f, -bd * 0.24f), 0.12f, 0.10f, 0.26f, 8, accent, 7.0f, 0.0f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + mh + 0.42f, -bd * 0.24f), 0.12f, 0.015f, 0.20f, 8, copper_c, 5.0f, 0.55f);
	} else if (s.variant == 2) {
		// Jugendstil / Amsterdam School ship-prow + corner clock turret (American Hotel, Scheepvaarthuis, Lloyd Hotel)
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.94f, mh, bd * 0.88f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.94f, 0.0f, bw * 0.98f, 0.06f, bd * 0.92f, accent, 7.0f, 0.0f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw * 0.96f, bd * 0.90f, 0.28f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, bd * 0.448f, bw * 0.78f, 0.22f, mh - 0.08f, static_cast<int>(fw * 3.0f), 3, glass_c, 0.11f, 0.14f);
		// Expressive corner turret with clock & copper lantern
		const float th = mh + 0.48f;
		RBox(b, c, rot, -bw * 0.36f, 0.06f + th * 0.5f, bd * 0.32f, 0.34f, th, 0.34f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, -bw * 0.36f, 0.06f + th * 0.78f, bd * 0.32f + 0.175f, 0.14f, 0.14f, 0.02f, gold_c, 5.0f, 0.85f);
		b.add_prism_cone(RPos(c, rot, -bw * 0.36f, 0.06f + th, bd * 0.32f), 0.22f, 0.02f, 0.34f, 8, copper_c, 5.0f, 0.55f);
	} else if (s.variant == 3) {
		// Row of unified Golden Age gabled canal houses (Waldorf Astoria, Pulitzer, Barbizon Palace)
		const int count = 4;
		const float seg_w = bw / static_cast<float>(count);
		for (int i = 0; i < count; i++) {
			float sx = -bw * 0.5f + seg_w * (i + 0.5f);
			float sh = mh * (0.86f + 0.14f * ((i * 3) % 3) * 0.5f);
			Color wc = (i & 1) ? wall : ShadeCol(wall, 0.86f);
			RBox(b, c, rot, sx, 0.06f + sh * 0.5f, 0.0f, seg_w - 0.015f, sh, bd * 0.88f, wc, 0.0f, 0.42f);
			RRoof(b, c, rot, sx, 0.06f + sh, 0.0f, seg_w - 0.01f, bd * 0.90f, 0.18f, false, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
			AddDutchGable(b, c, rot, sx, 0.06f + sh, bd * 0.44f, seg_w - 0.03f, 0.18f, i % 4, wc, accent, roof, true);
			AddExtWindowGrid(b, c, rot, bd * 0.448f, seg_w * 0.56f, 0.20f, sh - 0.06f, 2, 3, glass_c, 0.075f, 0.11f);
		}
	} else {
		// Monumental horizontal-banded De Bazel banking palace
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.94f, mh, bd * 0.88f, wall, 0.0f, 0.42f);
		for (int i = 0; i < 6; i++) {
			float gy = 0.18f + i * ((mh - 0.18f) / 5.0f);
			RBox(b, c, rot, 0.0f, gy, 0.0f, bw * 0.97f, 0.038f, bd * 0.91f, accent, 7.0f, 0.0f);
		}
		// Central projecting stair tower rising slightly above parapet
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.56f, 0.0f, bw * 0.28f, mh * 1.12f, bd * 0.94f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 1.12f, 0.0f, bw * 0.30f, 0.055f, bd * 0.96f, accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, bd * 0.448f, bw * 0.82f, 0.22f, mh - 0.08f, 6, 4, glass_c, 0.11f, 0.10f);
	}
}

inline void BuildExtTheatreCinema(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const float mh = s.height;
	const Color glass_c(0.24f, 0.42f, 0.62f);
	const Color glow_gold(1.0f, 0.86f, 0.44f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.54f, 0.52f, 0.50f), 7.0f, 0.0f);

	if (s.variant == 0) {
		// ITA Stadsschouwburg: curved grand facade + stage flytower
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.48f, 0.06f, bw * 0.92f, mh * 0.96f, bd * 0.80f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.72f, -bd * 0.18f, bw * 0.56f, mh * 1.44f, bd * 0.44f, ShadeCol(wall, 0.88f), 0.0f, 0.42f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh * 1.44f, -bd * 0.18f, bw * 0.60f, bd * 0.48f, 0.18f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.42f, bd * 0.44f, bw * 0.58f, mh * 0.52f, 0.18f, accent, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.24f, bd * 0.535f, bw * 0.52f, 0.055f, 0.08f, glow_gold, 6.0f, 0.92f);
	} else if (s.variant == 1) {
		// Paradiso: former neo-Romanesque brick church hall w/ rose window
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.88f, mh, bd * 0.80f, wall, 0.0f, 0.42f);
		RRoof(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw * 0.92f, bd * 0.84f, 0.28f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		// Glowing arched windows & iconic upper rose window facing +Z
		AddExtWindowGrid(b, c, rot, bd * 0.408f, bw * 0.66f, 0.36f, 0.36f, 5, 1, Color(0.94f, 0.72f, 0.36f), 0.10f, 0.32f, 6.0f, 0.78f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.06f + mh * 0.88f, bd * 0.415f), 0.12f, 0.12f, 0.03f, 10, glow_gold, 6.0f, 0.90f);
	} else {
		// Classic Art Deco / Contemporary cinema & music venue with glowing marquee
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.92f, mh, bd * 0.86f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw * 0.95f, 0.055f, bd * 0.89f, accent, 5.0f, 0.62f);
		// Expansive illuminated front lobby glazing
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.42f, bd * 0.438f, bw * 0.72f, mh * 0.62f, 0.025f, glass_c, 6.0f, 0.30f);
		// Signature golden marquee canopy
		RBox(b, c, rot, 0.0f, 0.24f, bd * 0.485f, bw * 0.76f, 0.065f, 0.14f, glow_gold, 6.0f, 0.92f);
		RBox(b, c, rot, 0.0f, 0.06f + mh + 0.09f, bd * 0.32f, bw * 0.40f, 0.12f, 0.08f, roof, 5.0f, 0.60f);
	}
}

inline void BuildExtGateway(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.14f;
	const Color arch_dark(0.14f, 0.16f, 0.20f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.58f, 0.56f, 0.52f), 7.0f, 0.0f);
	if (s.variant == 0) {
		// Haarlemmerpoort: neoclassical pale-sandstone triumphal gate w/ 8 columns
		RBox(b, c, rot, -bw * 0.30f, 0.34f, 0.0f, bw * 0.34f, 0.56f, bd * 0.80f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, bw * 0.30f, 0.34f, 0.0f, bw * 0.34f, 0.56f, bd * 0.80f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.52f, 0.0f, bw * 0.94f, 0.20f, bd * 0.84f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.64f, 0.0f, bw * 0.98f, 0.06f, bd * 0.88f, accent, 7.0f, 0.0f);
		for (int i = 0; i < 6; i++) {
			float cx = -bw * 0.40f + i * (bw * 0.16f);
			RBox(b, c, rot, cx, 0.28f, bd * 0.42f, 0.06f, 0.44f, 0.06f, accent, 7.0f, 0.0f);
		}
		RBox(b, c, rot, 0.0f, 0.24f, 0.0f, 0.38f, 0.36f, bd * 0.72f, arch_dark, 6.0f, 0.12f);
	} else if (s.variant == 1) {
		// Muiderpoort: Louis XVI sandstone gate w/ central dome cupola
		RBox(b, c, rot, 0.0f, 0.34f, 0.0f, bw * 0.88f, 0.56f, bd * 0.76f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.24f, bd * 0.38f, 0.34f, 0.36f, 0.06f, arch_dark, 6.0f, 0.12f);
		RRoof(b, c, rot, 0.0f, 0.62f, 0.0f, bw * 0.92f, bd * 0.80f, 0.18f, true, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.74f, 0.0f), 0.16f, 0.14f, 0.22f, 8, accent, 7.0f, 0.0f);
		b.add_sphere_tank(RPos(c, rot, 0.0f, 0.96f, 0.0f), 0.15f, 0.14f, 0.15f, 8, roof, 5.0f, 0.55f);
	} else {
		// Kalverpassage: contemporary glazed shopping arcade
		RBox(b, c, rot, 0.0f, 0.38f, 0.0f, bw * 0.92f, 0.64f, bd * 0.86f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.34f, bd * 0.436f, bw * 0.78f, 0.50f, 0.03f, Color(0.42f, 0.66f, 0.84f), 6.0f, 0.32f);
		RRoof(b, c, rot, 0.0f, 0.70f, 0.0f, bw * 0.84f, bd * 0.72f, 0.18f, true, Color(0.56f, 0.76f, 0.90f), 6.0f, 0.30f);
	}
}

inline void BuildExtWindmill(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 0.88f, 0.06f, 0.88f, Color(0.46f, 0.54f, 0.38f), 7.0f, 0.0f);
	b.add_prism_cone(c + Vector3(0, 0.06f, 0), 0.30f, 0.26f, 0.24f, 8, wall, 0.0f, 0.42f);
	if (s.variant == 1) {
		// De Otter paltrok sawmill shed
		RBox(b, c, rot, -0.18f, 0.22f, -0.14f, 0.46f, 0.28f, 0.34f, accent, 4.0f, 0.72f);
	}
	b.add_prism_cone(c + Vector3(0, 0.30f, 0), 0.38f, 0.38f, 0.032f, 8, accent, 4.0f, 0.72f);
	b.add_prism_cone(c + Vector3(0, 0.33f, 0), 0.24f, 0.15f, 0.52f, 8, roof, 2.0f, 0.60f);
	b.add_prism_cone(c + Vector3(0, 0.85f, 0), 0.18f, 0.08f, 0.16f, 8, ShadeCol(roof, 0.86f), 2.0f, 0.65f);
	Vector3 hub = RPos(c, rot, 0.0f, 0.88f, 0.21f);
	RBox(b, c, rot, 0.0f, 0.88f, 0.16f, 0.06f, 0.06f, 0.14f, Color(0.18f, 0.20f, 0.24f), 5.0f, 0.85f);
	for (int si = 0; si < 4; si++) {
		AddExtLatticeSail(b, hub, rot, 0.55f + si * (kPi * 0.5f), 0.52f);
	}
}

inline void BuildExtGreenhouse(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	(void)wall; (void)roof;
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const Color glass_c(0.54f, 0.80f, 0.88f);
	const Color palm_c(0.18f, 0.48f, 0.20f);
	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.42f, 0.50f, 0.36f), 7.0f, 0.0f);
	// Low brick dwarf wall + gleaming arched glass vault
	RBox(b, c, rot, 0.0f, 0.12f, 0.0f, fw - 0.22f, 0.12f, fh - 0.24f, Color(0.76f, 0.72f, 0.66f), 7.0f, 0.0f);
	RBox(b, c, rot, 0.0f, 0.36f, 0.0f, fw - 0.28f, 0.36f, fh - 0.30f, glass_c, 6.0f, 0.36f);
	RRoof(b, c, rot, 0.0f, 0.54f, 0.0f, fw - 0.26f, fh - 0.28f, 0.22f, true, glass_c, 6.0f, 0.38f, &accent, 5.0f, 0.80f);
	// Steel ribs + lush palms inside/outside
	for (int i = -2; i <= 2; i++) {
		RBox(b, c, rot, static_cast<float>(i) * 0.38f, 0.36f, 0.0f, 0.035f, 0.40f, fh - 0.26f, accent, 5.0f, 0.82f);
	}
	b.add_foliage_cluster(RPos(c, rot, -0.45f, 0.34f, 0.0f), 0.20f, 0.22f, 0.18f, 6, palm_c, 3.0f);
	b.add_foliage_cluster(RPos(c, rot, 0.45f, 0.36f, 0.0f), 0.22f, 0.24f, 0.20f, 6, ShadeCol(palm_c, 1.12f), 3.0f);
}

inline void BuildExtWarehouseHall(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.14f;
	const float mh = s.height;
	const Color glass_c(0.24f, 0.42f, 0.58f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.50f, 0.50f, 0.48f), 7.0f, 0.0f);
	if (s.variant == 0) {
		// Entrepotdok: long row of red-brick hoist warehouses w/ repeated gables
		const int cnt = std::max(4, static_cast<int>(fw * 2.0f));
		const float sw = bw / static_cast<float>(cnt);
		for (int i = 0; i < cnt; i++) {
			float sx = -bw * 0.5f + sw * (i + 0.5f);
			Color wc = (i & 1) ? wall : ShadeCol(wall, 0.88f);
			RBox(b, c, rot, sx, 0.06f + mh * 0.5f, 0.0f, sw - 0.015f, mh, bd, wc, 0.0f, 0.42f);
			RRoof(b, c, rot, sx, 0.06f + mh, 0.0f, sw - 0.01f, bd + 0.02f, 0.18f, false, roof, 2.0f, 0.45f, &accent, 7.0f, 0.0f);
			AddDutchGable(b, c, rot, sx, 0.06f + mh, bd * 0.50f, sw - 0.02f, 0.18f, 0, wc, accent, roof, true);
		}
	} else if (s.variant == 1) {
		// Pakhuis de Zwijger: concrete/brick cold storage warehouse + bridge cutout
		RBox(b, c, rot, -bw * 0.24f, 0.06f + mh * 0.5f, 0.0f, bw * 0.46f, mh, bd, wall, 5.0f, 0.16f);
		RBox(b, c, rot, bw * 0.24f, 0.06f + mh * 0.5f, 0.0f, bw * 0.46f, mh, bd, wall, 5.0f, 0.16f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.72f, 0.0f, bw * 0.96f, mh * 0.56f, bd, wall, 5.0f, 0.16f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.98f, 0.0f, bw * 0.98f, 0.05f, bd + 0.04f, accent, 5.0f, 0.80f);
		AddExtWindowGrid(b, c, rot, bd * 0.508f, bw * 0.78f, 0.06f + mh * 0.62f, 0.06f + mh * 0.82f, 5, 2, glass_c, 0.18f, 0.10f);
	} else if (s.variant == 2) {
		// NDSM Loods: colossal sawtooth-roof shipbuilding hall
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw, mh, bd, wall, 5.0f, 0.40f);
		for (int i = -2; i <= 2; i++) {
			RRoof(b, c, rot, static_cast<float>(i) * (bw * 0.19f), 0.06f + mh, 0.0f, bw * 0.18f, bd + 0.02f, 0.22f, false, roof, 5.0f, 0.72f, &glass_c, 6.0f, 0.30f);
		}
		RBox(b, c, rot, 0.0f, 0.24f, bd * 0.506f, bw * 0.32f, 0.34f, 0.04f, accent, 5.0f, 0.76f);
	} else {
		// Pllek NDSM: stacked colorful shipping containers + IJ glass wall
		static const Color kCont[4] = {
			Color(0.76f, 0.22f, 0.16f), Color(0.16f, 0.42f, 0.70f),
			Color(0.86f, 0.64f, 0.16f), Color(0.22f, 0.50f, 0.32f),
		};
		for (int r = 0; r < 2; r++) {
			for (int k = 0; k < 3; k++) {
				RBox(b, c, rot, -0.54f + k * 0.54f, 0.18f + r * 0.24f, -0.10f, 0.50f, 0.22f, 0.48f, kCont[(r * 3 + k) % 4], 5.0f, 0.68f);
			}
		}
		RBox(b, c, rot, 0.0f, 0.28f, 0.26f, bw * 0.90f, 0.42f, 0.16f, glass_c, 6.0f, 0.34f);
	}
}

inline void BuildExtTransitStation(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.10f;
	const float bd = fh - 0.12f;
	const float mh = s.height;
	const Color glass_c(0.40f, 0.66f, 0.84f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.52f, 0.54f, 0.58f), 5.0f, 0.12f);
	if (s.variant == 0) {
		// PTA Passenger Terminal Amsterdam: undulating wave-roof silver/glass cruise terminal
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.42f, 0.0f, bw * 0.94f, mh * 0.84f, bd * 0.80f, glass_c, 6.0f, 0.32f);
		for (int i = 0; i < 6; i++) {
			float tx = -bw * 0.42f + i * (bw * 0.168f);
			float wave = 0.08f * std::sin(static_cast<float>(i) * 1.15f);
			RBox(b, c, rot, tx, 0.06f + mh * 0.90f + wave, 0.0f, bw * 0.20f, 0.08f, bd * 0.92f, roof, 5.0f, 0.82f);
		}
	} else if (s.variant == 1) {
		// Amstel Station / Muiderpoort: 1939 Functionalist glazed hall + slender brick clock tower
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.44f, 0.0f, bw * 0.90f, mh * 0.88f, bd * 0.78f, glass_c, 6.0f, 0.30f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.90f, 0.0f, bw * 0.96f, 0.08f, bd * 0.88f, roof, 5.0f, 0.78f);
		// Brick clock tower
		RBox(b, c, rot, -bw * 0.38f, 0.06f + mh * 0.82f, 0.0f, 0.28f, mh * 1.64f, 0.28f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, -bw * 0.38f, 0.06f + mh * 1.44f, 0.145f, 0.12f, 0.12f, 0.02f, Color(0.96f, 0.86f, 0.48f), 6.0f, 0.92f);
	} else if (s.variant == 2) {
		// Station Bijlmer ArenA: sweeping twin curved silver-arch steel-and-glass canopies
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.38f, 0.0f, bw * 0.94f, mh * 0.76f, bd * 0.78f, glass_c, 6.0f, 0.32f);
		for (float sz : {-bd * 0.24f, bd * 0.24f}) {
			RRoof(b, c, rot, 0.0f, 0.06f + mh * 0.78f, sz, bw * 0.96f, bd * 0.44f, 0.22f, true, roof, 5.0f, 0.84f, &accent, 5.0f, 0.80f);
		}
	} else {
		// Elevated steel-truss & blue-glass viaduct station (Sloterdijk, Lelylaan, Science Park)
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.44f, 0.0f, bw * 0.92f, mh * 0.84f, bd * 0.72f, glass_c, 6.0f, 0.30f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.88f, 0.0f, bw * 0.98f, 0.09f, bd * 0.88f, roof, 5.0f, 0.82f);
		for (int i = -1; i <= 1; i++) {
			RBox(b, c, rot, static_cast<float>(i) * (bw * 0.32f), 0.06f + mh * 0.46f, 0.0f, 0.08f, mh * 0.92f, bd * 0.86f, accent, 5.0f, 0.80f);
		}
	}
}

inline void BuildExtCampusComplex(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const float mh = s.height;
	const Color glass_c(0.28f, 0.48f, 0.66f);
	const Color leaf_c(0.20f, 0.48f, 0.20f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.54f, 0.56f, 0.58f), 7.0f, 0.0f);
	if (s.variant == 0) {
		// VU Amsterdam Main Building: broad podium + massive iconic 16-story Brutalist slab
		RBox(b, c, rot, 0.0f, 0.18f, 0.0f, bw, 0.24f, bd, wall, 5.0f, 0.14f);
		RBox(b, c, rot, 0.0f, 0.30f + mh * 0.5f, -0.10f, bw * 0.88f, mh, bd * 0.48f, wall, 5.0f, 0.14f);
		AddExtWindowGrid(b, c, rot, -0.10f + bd * 0.248f, bw * 0.80f, 0.42f, 0.22f + mh, 8, 5, glass_c, 0.20f, 0.09f);
		RBox(b, c, rot, 0.0f, 0.30f + mh, -0.10f, bw * 0.90f, 0.055f, bd * 0.50f, accent, 5.0f, 0.80f);
	} else if (s.variant == 1) {
		// Academic hospital complex (VUmc, OLVG Oost) w/ multi-wings + rooftop helipad
		RBox(b, c, rot, -bw * 0.22f, 0.06f + mh * 0.5f, 0.0f, bw * 0.48f, mh, bd * 0.84f, wall, 5.0f, 0.16f);
		RBox(b, c, rot, bw * 0.24f, 0.06f + mh * 0.38f, 0.06f, bw * 0.44f, mh * 0.76f, bd * 0.76f, ShadeCol(wall, 0.92f), 5.0f, 0.16f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.32f, 0.0f, bw * 0.28f, mh * 0.52f, bd * 0.42f, glass_c, 6.0f, 0.30f);
		AddExtWindowGrid(b, c, rot, bd * 0.428f, bw * 0.40f, 0.22f, mh - 0.06f, 4, 4, accent, 0.16f, 0.09f);
		b.add_prism_cone(RPos(c, rot, -bw * 0.22f, 0.06f + mh + 0.01f, 0.0f), 0.26f, 0.26f, 0.024f, 12, Color(0.24f, 0.28f, 0.32f), 5.0f, 0.18f);
		b.add_prism_cone(RPos(c, rot, -bw * 0.22f, 0.06f + mh + 0.026f, 0.0f), 0.18f, 0.18f, 0.014f, 12, Color(0.92f, 0.78f, 0.20f), 5.0f, 0.75f);
	} else if (s.variant == 2) {
		// Canal-spanning glazed campus/courthouse (UvA Roeterseiland, Paleis van Justitie, Overhoeks Shell, Olympisch Kwartier)
		RBox(b, c, rot, -bw * 0.32f, 0.06f + mh * 0.5f, 0.0f, bw * 0.30f, mh, bd * 0.84f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, bw * 0.32f, 0.06f + mh * 0.5f, 0.0f, bw * 0.30f, mh, bd * 0.84f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.62f, 0.0f, bw * 0.90f, mh * 0.48f, bd * 0.62f, glass_c, 6.0f, 0.30f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.88f, 0.0f, bw * 0.94f, 0.05f, bd * 0.68f, accent, 5.0f, 0.80f);
	} else if (s.variant == 3) {
		// Low-slung curving glass pavilions + bridge (ING Cedar, Tripolis Park w/ Landscraper)
		RBox(b, c, rot, -bw * 0.26f, 0.06f + mh * 0.42f, 0.08f, bw * 0.42f, mh * 0.84f, bd * 0.72f, wall, 5.0f, 0.16f);
		RBox(b, c, rot, bw * 0.26f, 0.06f + mh * 0.42f, -0.08f, bw * 0.42f, mh * 0.84f, bd * 0.72f, accent, 5.0f, 0.16f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.74f, 0.0f, bw * 0.92f, mh * 0.38f, bd * 0.46f, glass_c, 6.0f, 0.32f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.96f, 0.0f, bw * 0.94f, 0.045f, bd * 0.50f, roof, 5.0f, 0.78f);
	} else if (s.variant == 4) {
		// Green-terraced vertical-garden urban towers (Bajeskwartier)
		RBox(b, c, rot, 0.0f, 0.18f, 0.0f, bw * 0.92f, 0.24f, bd * 0.90f, wall, 0.0f, 0.42f);
		for (int i = 0; i < 2; i++) {
			float tx = (i == 0) ? -bw * 0.24f : bw * 0.24f;
			float th = (i == 0) ? mh : mh * 0.82f;
			RBox(b, c, rot, tx, 0.30f + th * 0.5f, 0.0f, bw * 0.36f, th, bd * 0.62f, accent, 5.0f, 0.22f);
			b.add_foliage_cluster(RPos(c, rot, tx, 0.34f + th, 0.0f), 0.18f, 0.10f, 0.18f, 5, leaf_c, 3.0f);
		}
	} else {
		// AFAS Live: sleek silver-black acoustic music box hall
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.94f, mh, bd * 0.88f, wall, 5.0f, 0.32f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, bd * 0.448f, bw * 0.84f, mh * 0.18f, 0.03f, accent, 6.0f, 0.90f);
		RBox(b, c, rot, 0.0f, 0.06f + mh, 0.0f, bw * 0.90f, 0.06f, bd * 0.84f, roof, 5.0f, 0.80f);
	}
}

inline void BuildExtSculpturalWaterfront(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const Color glass_c(0.28f, 0.52f, 0.70f);
	const Color leaf_c(0.20f, 0.50f, 0.22f);
	if (s.variant == 0) {
		// Hotel Jakarta: stepped warm-timber facade + dramatic cantilevered glazed tropical atrium prow!
		RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 1.92f, Color(0.48f, 0.50f, 0.54f), 5.0f, 0.12f);
		RBox(b, c, rot, -0.34f, 0.54f, -0.06f, 1.12f, 0.96f, 1.24f, wall, 4.0f, 0.72f);
		RBox(b, c, rot, 0.46f, 0.52f, -0.06f, 0.68f, 0.92f, 0.96f, glass_c, 6.0f, 0.34f);
		RBox(b, c, rot, 0.46f, 0.98f, -0.06f, 0.74f, 0.055f, 1.02f, accent, 5.0f, 0.82f);
		b.add_foliage_cluster(RPos(c, rot, 0.40f, 0.34f, 0.02f), 0.20f, 0.24f, 0.18f, 6, leaf_c, 3.0f);
		AddExtWindowGrid(b, c, rot, 0.568f, 0.90f, 0.24f, 0.88f, 4, 4, glass_c, 0.14f, 0.10f);
	} else if (s.variant == 1) {
		// The Whale Borneo: sculpted zinc-grey courtyard block w/ lifted corners!
		RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 1.92f, Color(0.48f, 0.50f, 0.52f), 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.34f, -0.58f, 1.78f, 0.56f, 0.44f, wall, 5.0f, 0.70f);
		RBox(b, c, rot, 0.0f, 0.34f, 0.58f, 1.78f, 0.56f, 0.44f, wall, 5.0f, 0.70f);
		RBox(b, c, rot, -0.66f, 0.50f, 0.0f, 0.46f, 0.88f, 1.56f, wall, 5.0f, 0.70f);
		RBox(b, c, rot, 0.66f, 0.50f, 0.0f, 0.46f, 0.88f, 1.56f, wall, 5.0f, 0.70f);
		// Lifted sculptural folded roof corners
		RBox(b, c, rot, -0.66f, 0.96f, 0.48f, 0.48f, 0.10f, 0.62f, roof, 5.0f, 0.80f);
		RBox(b, c, rot, 0.66f, 0.96f, -0.48f, 0.48f, 0.10f, 0.62f, roof, 5.0f, 0.80f);
		b.add_foliage_cluster(RPos(c, rot, 0.0f, 0.16f, 0.0f), 0.24f, 0.12f, 0.24f, 5, leaf_c, 3.0f);
	} else if (s.variant == 2) {
		// Sluishuis IJburg: BIG Architects cantilevered aluminum diagonal arch + stepped green rooftop!
		RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 1.92f, 0.06f, 1.92f, Color(0.24f, 0.44f, 0.58f), 6.0f, 0.20f);
		RBox(b, c, rot, -0.58f, 0.54f, 0.0f, 0.56f, 0.96f, 1.68f, wall, 5.0f, 0.82f);
		RBox(b, c, rot, 0.58f, 0.54f, 0.0f, 0.56f, 0.96f, 1.68f, wall, 5.0f, 0.82f);
		// Upper cantilevered gateway bridge spanning the water cutout
		RBox(b, c, rot, 0.0f, 0.78f, 0.0f, 1.78f, 0.52f, 1.56f, wall, 5.0f, 0.82f);
		AddExtWindowGrid(b, c, rot, 0.788f, 1.44f, 0.66f, 0.90f, 5, 2, glass_c, 0.18f, 0.11f);
		// Stepped green rooftop terraces
		for (int t = 0; t < 3; t++) {
			RBox(b, c, rot, 0.0f, 1.06f + t * 0.08f, -0.36f + t * 0.28f, 1.56f, 0.06f, 0.34f, leaf_c, 3.0f, 0.0f);
		}
	} else {
		// Faralda Crane Hotel: iconic red NDSM shipyard crane w/ 3 cantilevered luxury glass suites & top boom!
		RBox(b, c, rot, 0.0f, 0.03f, 0.0f, 0.90f, 0.06f, 0.90f, Color(0.46f, 0.48f, 0.50f), 5.0f, 0.14f);
		for (float lx : {-0.20f, 0.20f}) {
			for (float lz : {-0.20f, 0.20f}) {
				AddClosedBeam(b, RPos(c, rot, lx, 0.06f, lz), RPos(c, rot, lx * 0.45f, 1.24f, lz * 0.45f), 0.048f, 0.048f, wall, 5.0f, 0.80f);
			}
		}
		// 3 stacked cantilevered suite boxes
		RBox(b, c, rot, 0.0f, 1.32f, 0.04f, 0.38f, 0.18f, 0.28f, accent, 5.0f, 0.78f);
		RBox(b, c, rot, 0.06f, 1.56f, -0.02f, 0.36f, 0.18f, 0.26f, glass_c, 6.0f, 0.34f);
		RBox(b, c, rot, -0.04f, 1.80f, 0.0f, 0.34f, 0.16f, 0.24f, wall, 5.0f, 0.80f);
		// Iconic angled red crane boom
		AddClosedBeam(b, RPos(c, rot, 0.0f, 1.72f, 0.0f), RPos(c, rot, 0.48f, 2.26f, 0.0f), 0.040f, 0.040f, wall, 5.0f, 0.82f);
		AddClosedBeam(b, RPos(c, rot, 0.0f, 1.72f, 0.0f), RPos(c, rot, -0.34f, 1.78f, 0.0f), 0.042f, 0.042f, roof, 5.0f, 0.80f);
	}
}

inline void BuildExtModernTower(MeshData &b, const Vector3 &c, int rot, const ExtLandmarkSpec &s, const Color &wall, const Color &accent, const Color &roof)
{
	const float fw = static_cast<float>(s.fw);
	const float fh = static_cast<float>(s.fh);
	const float bw = fw - 0.12f;
	const float bd = fh - 0.12f;
	const float mh = s.height;
	const Color glass_c(0.22f, 0.40f, 0.58f);

	RBox(b, c, rot, 0.0f, 0.03f, 0.0f, fw - 0.08f, 0.06f, fh - 0.08f, Color(0.50f, 0.52f, 0.56f), 5.0f, 0.12f);
	if (s.variant == 0) {
		// Hilton Amsterdam: iconic 1962 V-shaped white-concrete & ribbon-glass slab
		RBox(b, c, rot, 0.0f, 0.18f, 0.0f, bw * 0.90f, 0.24f, bd * 0.78f, wall, 5.0f, 0.16f);
		RBox(b, c, rot, 0.0f, 0.30f + mh * 0.5f, 0.0f, bw * 0.90f, mh, bd * 0.42f, wall, 5.0f, 0.16f);
		AddExtWindowGrid(b, c, rot, bd * 0.218f, bw * 0.80f, 0.42f, 0.22f + mh, 6, 5, glass_c, 0.18f, 0.075f);
		RBox(b, c, rot, 0.0f, 0.30f + mh, 0.0f, bw * 0.92f, 0.06f, bd * 0.44f, accent, 5.0f, 0.80f);
	} else if (s.variant == 1) {
		// Sleek waterfront block w/ illuminated SkyLounge crown (DoubleTree Centraal, Hyperion)
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.5f, 0.0f, bw * 0.92f, mh, bd * 0.80f, wall, 5.0f, 0.24f);
		AddExtWindowGrid(b, c, rot, bd * 0.408f, bw * 0.82f, 0.22f, mh - 0.08f, static_cast<int>(fw * 3.0f), 4, glass_c, 0.14f, 0.09f);
		RBox(b, c, rot, 0.0f, 0.06f + mh + 0.07f, 0.0f, bw * 0.84f, 0.12f, bd * 0.68f, accent, 6.0f, 0.88f);
	} else if (s.variant == 2) {
		// Stepped Art Deco Wolkenkrabber / undulating Amsterdam School De Dageraad
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.42f, 0.0f, bw * 0.94f, mh * 0.84f, bd * 0.82f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.84f, 0.0f, bw * 0.46f, mh * 0.44f, bd * 0.68f, wall, 0.0f, 0.42f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 1.08f, 0.0f, bw * 0.50f, 0.055f, bd * 0.72f, accent, 7.0f, 0.0f);
		AddExtWindowGrid(b, c, rot, bd * 0.418f, bw * 0.82f, 0.22f, mh * 0.72f, 5, 4, glass_c, 0.12f, 0.10f);
	} else if (s.variant == 3) {
		// Hourglass Zuidas: sculpted pinched-waist golden-sandstone & bronze-glass tower!
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.22f, 0.0f, bw * 0.88f, mh * 0.44f, bd * 0.82f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.54f, 0.0f, bw * 0.68f, mh * 0.26f, bd * 0.66f, accent, 6.0f, 0.30f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 0.86f, 0.0f, bw * 0.90f, mh * 0.40f, bd * 0.84f, wall, 7.0f, 0.0f);
		RBox(b, c, rot, 0.0f, 0.06f + mh * 1.08f, 0.0f, bw * 0.92f, 0.05f, bd * 0.86f, roof, 5.0f, 0.82f);
	} else if (s.variant == 4) {
		// 2Amsterdam Towers: twin dark-bronze vertical-fin towers
		RBox(b, c, rot, 0.0f, 0.16f, 0.0f, bw * 0.92f, 0.20f, bd * 0.88f, wall, 5.0f, 0.24f);
		for (float sx : {-bw * 0.24f, bw * 0.24f}) {
			float th = (sx < 0.0f) ? mh : mh * 0.84f;
			RBox(b, c, rot, sx, 0.26f + th * 0.5f, 0.0f, bw * 0.36f, th, bd * 0.62f, wall, 6.0f, 0.26f);
			for (int k = -1; k <= 1; k++) {
				RBox(b, c, rot, sx + k * 0.16f, 0.26f + th * 0.5f, bd * 0.32f, 0.025f, th, 0.03f, accent, 5.0f, 0.82f);
			}
		}
	} else if (s.variant == 5) {
		// Millennium Tower Sloterdijk: 97m silver-blue stepped curtain-wall tower w/ curved sky-fin crown!
		RBox(b, c, rot, 0.0f, 0.16f, 0.0f, bw * 0.90f, 0.20f, bd * 0.86f, accent, 5.0f, 0.22f);
		RBox(b, c, rot, 0.0f, 0.26f + mh * 0.5f, 0.0f, bw * 0.68f, mh, bd * 0.68f, wall, 6.0f, 0.32f);
		RBox(b, c, rot, bw * 0.26f, 0.26f + mh * 0.62f, 0.0f, 0.22f, mh * 1.12f, bd * 0.52f, accent, 5.0f, 0.84f);
		RBox(b, c, rot, 0.0f, 0.26f + mh + 0.14f, 0.0f, bw * 0.54f, 0.24f, 0.12f, roof, 5.0f, 0.88f);
	} else {
		// Crystal Tower Sloterdijk: faceted crystalline blue-white glass highrise!
		RBox(b, c, rot, 0.0f, 0.14f, 0.0f, bw * 0.88f, 0.18f, bd * 0.86f, accent, 5.0f, 0.24f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.23f, 0.0f), 0.72f, 0.64f, mh * 0.88f, 6, wall, 6.0f, 0.34f);
		b.add_prism_cone(RPos(c, rot, 0.0f, 0.23f + mh * 0.88f, 0.0f), 0.64f, 0.24f, 0.34f, 6, roof, 6.0f, 0.42f);
	}
}

static const ExtLandmarkSpec kExt100Specs[100] = {
	// 106..120: Group A — Historic Churches, Synagogues & Religious Landmarks (15)
	{2, 2, ExtArchType::MonumentalSanctuary, 0, 0.62f, 0.64f, 0.30f, 0.20f, 0.86f, 0.82f, 0.72f, 0.20f, 0.22f, 0.26f}, // 106 Portugese Synagoge
	{2, 2, ExtArchType::DomedChurchRotunda,  0, 0.94f, 0.54f, 0.24f, 0.18f, 0.88f, 0.84f, 0.76f, 0.28f, 0.62f, 0.50f}, // 107 Ronde Lutherse Kerk
	{2, 2, ExtArchType::DomedChurchRotunda,  1, 0.88f, 0.84f, 0.79f, 0.68f, 0.94f, 0.92f, 0.88f, 0.22f, 0.24f, 0.28f}, // 108 Mozes en Aaronkerk
	{2, 2, ExtArchType::ChurchSpire,         0, 1.05f, 0.58f, 0.24f, 0.17f, 0.86f, 0.80f, 0.68f, 0.20f, 0.22f, 0.26f}, // 109 Vondelkerk
	{1, 2, ExtArchType::ChurchSpire,         1, 0.92f, 0.46f, 0.18f, 0.14f, 0.84f, 0.78f, 0.68f, 0.18f, 0.20f, 0.24f}, // 110 De Krijtberg
	{2, 1, ExtArchType::ChurchSpire,         1, 0.88f, 0.54f, 0.22f, 0.16f, 0.86f, 0.82f, 0.72f, 0.22f, 0.24f, 0.28f}, // 111 Posthoornkerk
	{2, 1, ExtArchType::DomedChurchRotunda,  2, 0.68f, 0.76f, 0.66f, 0.48f, 0.92f, 0.88f, 0.80f, 0.22f, 0.24f, 0.28f}, // 112 De Duif
	{1, 2, ExtArchType::ChurchSpire,         2, 0.62f, 0.52f, 0.22f, 0.16f, 0.86f, 0.80f, 0.68f, 0.20f, 0.22f, 0.26f}, // 113 Waalse Kerk
	{2, 1, ExtArchType::ChurchSpire,         0, 0.98f, 0.48f, 0.19f, 0.14f, 0.84f, 0.79f, 0.68f, 0.20f, 0.22f, 0.26f}, // 114 Dominicuskerk
	{2, 2, ExtArchType::ChurchSpire,         0, 0.96f, 0.56f, 0.26f, 0.18f, 0.86f, 0.80f, 0.68f, 0.28f, 0.60f, 0.48f}, // 115 Obrechtkerk
	{2, 1, ExtArchType::ChurchSpire,         3, 0.78f, 0.54f, 0.21f, 0.15f, 0.88f, 0.84f, 0.74f, 0.20f, 0.22f, 0.26f}, // 116 Chassekerk
	{2, 1, ExtArchType::DomedChurchRotunda,  0, 0.76f, 0.58f, 0.28f, 0.18f, 0.86f, 0.82f, 0.74f, 0.20f, 0.24f, 0.28f}, // 117 Orgelpark
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.66f, 0.52f, 0.20f, 0.15f, 0.92f, 0.89f, 0.82f, 0.20f, 0.22f, 0.26f}, // 118 Ons' Lieve Heer op Solder
	{2, 2, ExtArchType::MonumentalSanctuary, 1, 0.62f, 0.58f, 0.26f, 0.18f, 0.86f, 0.82f, 0.72f, 0.22f, 0.24f, 0.28f}, // 119 Joods Museum
	{1, 1, ExtArchType::MonumentalSanctuary, 3, 0.48f, 0.78f, 0.70f, 0.52f, 0.90f, 0.86f, 0.78f, 0.20f, 0.22f, 0.26f}, // 120 Uilenburgersjoel

	// 121..135: Group B — Canal Mansions, Museums & Civic Palaces (15)
	{1, 1, ExtArchType::CanalMansionMuseum,  0, 0.56f, 0.56f, 0.22f, 0.16f, 0.88f, 0.84f, 0.74f, 0.20f, 0.22f, 0.26f}, // 121 Rembrandthuis
	{2, 2, ExtArchType::MonumentalPalaceHotel,4,0.88f, 0.34f, 0.18f, 0.15f, 0.82f, 0.78f, 0.70f, 0.22f, 0.24f, 0.26f}, // 122 De Bazel / Stadsarchief
	{2, 1, ExtArchType::CanalMansionMuseum,  1, 0.68f, 0.88f, 0.85f, 0.78f, 0.94f, 0.92f, 0.86f, 0.20f, 0.22f, 0.26f}, // 123 Trippenhuis
	{1, 1, ExtArchType::CanalMansionMuseum,  2, 0.64f, 0.60f, 0.22f, 0.16f, 0.92f, 0.88f, 0.78f, 0.22f, 0.24f, 0.28f}, // 124 Huis Bartolotti
	{1, 1, ExtArchType::CanalMansionMuseum,  2, 0.62f, 0.56f, 0.20f, 0.15f, 0.90f, 0.86f, 0.76f, 0.20f, 0.22f, 0.26f}, // 125 Huis met de Hoofden
	{2, 1, ExtArchType::CanalMansionMuseum,  1, 0.64f, 0.86f, 0.83f, 0.75f, 0.95f, 0.93f, 0.88f, 0.20f, 0.22f, 0.26f}, // 126 Felix Meritis
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.60f, 0.86f, 0.83f, 0.76f, 0.94f, 0.92f, 0.88f, 0.20f, 0.22f, 0.26f}, // 127 Museum Van Loon
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.60f, 0.34f, 0.18f, 0.15f, 0.88f, 0.84f, 0.76f, 0.20f, 0.22f, 0.26f}, // 128 Museum Willet-Holthuysen
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.64f, 0.38f, 0.34f, 0.30f, 0.92f, 0.90f, 0.84f, 0.22f, 0.24f, 0.28f}, // 129 Huis Marseille
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.58f, 0.36f, 0.18f, 0.16f, 0.94f, 0.93f, 0.88f, 0.20f, 0.22f, 0.26f}, // 130 Foam Fotografiemuseum
	{2, 1, ExtArchType::CanalMansionMuseum,  1, 0.62f, 0.88f, 0.85f, 0.78f, 0.95f, 0.92f, 0.86f, 0.22f, 0.24f, 0.28f}, // 131 Allard Pierson Museum
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.62f, 0.84f, 0.80f, 0.70f, 0.94f, 0.92f, 0.86f, 0.20f, 0.22f, 0.26f}, // 132 Kattenkabinet
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.60f, 0.32f, 0.18f, 0.16f, 0.94f, 0.92f, 0.86f, 0.20f, 0.22f, 0.26f}, // 133 Grachtenmuseum
	{1, 1, ExtArchType::CanalMansionMuseum,  2, 0.62f, 0.54f, 0.22f, 0.16f, 0.88f, 0.84f, 0.74f, 0.20f, 0.22f, 0.26f}, // 134 Cromhouthuis
	{2, 1, ExtArchType::MonumentalSanctuary, 2, 0.54f, 0.56f, 0.22f, 0.16f, 0.88f, 0.84f, 0.74f, 0.20f, 0.22f, 0.26f}, // 135 Oost-Indisch Huis

	// 136..150: Group C — Grand Historic & Contemporary Hotels (15)
	{2, 2, ExtArchType::MonumentalPalaceHotel,0,0.78f, 0.90f, 0.86f, 0.76f, 0.96f, 0.94f, 0.88f, 0.20f, 0.22f, 0.26f}, // 136 Hotel Krasnapolsky
	{2, 2, ExtArchType::MonumentalPalaceHotel,0,0.74f, 0.58f, 0.22f, 0.16f, 0.88f, 0.83f, 0.72f, 0.20f, 0.22f, 0.26f}, // 137 Hotel De L'Europe
	{2, 2, ExtArchType::MonumentalPalaceHotel,1,0.68f, 0.44f, 0.19f, 0.15f, 0.86f, 0.82f, 0.72f, 0.20f, 0.22f, 0.26f}, // 138 Sofitel The Grand
	{2, 1, ExtArchType::MonumentalPalaceHotel,2,0.68f, 0.60f, 0.26f, 0.17f, 0.88f, 0.82f, 0.68f, 0.24f, 0.30f, 0.28f}, // 139 American Hotel
	{2, 1, ExtArchType::MonumentalPalaceHotel,0,0.72f, 0.92f, 0.89f, 0.82f, 0.96f, 0.94f, 0.88f, 0.22f, 0.24f, 0.28f}, // 140 Victoria Hotel
	{2, 1, ExtArchType::MonumentalPalaceHotel,3,0.66f, 0.82f, 0.78f, 0.68f, 0.94f, 0.92f, 0.86f, 0.20f, 0.22f, 0.26f}, // 141 Waldorf Astoria
	{2, 1, ExtArchType::MonumentalPalaceHotel,3,0.64f, 0.56f, 0.23f, 0.16f, 0.90f, 0.86f, 0.78f, 0.22f, 0.24f, 0.28f}, // 142 Hotel Pulitzer
	{2, 2, ExtArchType::MonumentalPalaceHotel,1,0.72f, 0.56f, 0.22f, 0.16f, 0.86f, 0.82f, 0.72f, 0.20f, 0.22f, 0.26f}, // 143 Conservatorium Hotel
	{2, 2, ExtArchType::MonumentalPalaceHotel,2,0.78f, 0.52f, 0.20f, 0.14f, 0.84f, 0.76f, 0.60f, 0.24f, 0.42f, 0.34f}, // 144 Grand Hotel Amrath (Scheepvaarthuis)
	{2, 2, ExtArchType::ModernSkyscraperTower,0,0.88f, 0.90f, 0.90f, 0.88f, 0.26f, 0.34f, 0.42f, 0.82f, 0.84f, 0.86f}, // 145 Hilton Amsterdam
	{2, 1, ExtArchType::MonumentalPalaceHotel,3,0.62f, 0.48f, 0.20f, 0.15f, 0.92f, 0.88f, 0.80f, 0.20f, 0.22f, 0.26f}, // 146 NH Barbizon Palace
	{2, 2, ExtArchType::MonumentalPalaceHotel,2,0.74f, 0.46f, 0.20f, 0.15f, 0.86f, 0.82f, 0.72f, 0.56f, 0.22f, 0.16f}, // 147 Lloyd Hotel
	{2, 2, ExtArchType::SculpturalWaterfrontIcon,0,0.96f,0.66f, 0.46f, 0.28f, 0.26f, 0.30f, 0.34f, 0.42f, 0.64f, 0.78f}, // 148 Hotel Jakarta
	{2, 2, ExtArchType::ModernSkyscraperTower,1,0.88f, 0.28f, 0.30f, 0.34f, 0.96f, 0.86f, 0.54f, 0.20f, 0.24f, 0.28f}, // 149 DoubleTree Centraal
	{2, 1, ExtArchType::MonumentalPalaceHotel,1,0.62f, 0.58f, 0.24f, 0.17f, 0.86f, 0.82f, 0.72f, 0.20f, 0.22f, 0.26f}, // 150 Hotel Arena

	// 151..165: Group D — Theatres, Cinemas, Music Venues & Cultural Houses (15)
	{2, 2, ExtArchType::HistoricTheatreCinema,0,0.68f, 0.58f, 0.24f, 0.17f, 0.88f, 0.82f, 0.70f, 0.20f, 0.22f, 0.26f}, // 151 ITA / Stadsschouwburg
	{2, 1, ExtArchType::HistoricTheatreCinema,1,0.66f, 0.56f, 0.26f, 0.18f, 0.86f, 0.80f, 0.68f, 0.22f, 0.24f, 0.28f}, // 152 Paradiso
	{2, 1, ExtArchType::HistoricTheatreCinema,2,0.52f, 0.50f, 0.22f, 0.17f, 0.86f, 0.84f, 0.78f, 0.22f, 0.26f, 0.32f}, // 153 Melkweg
	{2, 1, ExtArchType::HistoricTheatreCinema,2,0.62f, 0.44f, 0.20f, 0.16f, 0.88f, 0.84f, 0.76f, 0.18f, 0.24f, 0.32f}, // 154 DeLaMar Theater
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.56f, 0.54f, 0.22f, 0.16f, 0.88f, 0.84f, 0.76f, 0.20f, 0.22f, 0.26f}, // 155 De Balie
	{1, 1, ExtArchType::CanalMansionMuseum,  3, 0.58f, 0.86f, 0.80f, 0.66f, 0.94f, 0.92f, 0.86f, 0.20f, 0.22f, 0.26f}, // 156 De Kleine Komedie
	{1, 1, ExtArchType::CanalMansionMuseum,  2, 0.62f, 0.56f, 0.22f, 0.16f, 0.90f, 0.86f, 0.78f, 0.20f, 0.22f, 0.26f}, // 157 Rode Hoed
	{1, 1, ExtArchType::HistoricTheatreCinema,2,0.44f, 0.52f, 0.22f, 0.16f, 0.82f, 0.78f, 0.70f, 0.22f, 0.24f, 0.28f}, // 158 De Krakeling
	{1, 1, ExtArchType::HistoricTheatreCinema,2,0.46f, 0.72f, 0.72f, 0.68f, 0.26f, 0.30f, 0.36f, 0.80f, 0.22f, 0.18f}, // 159 Kriterion Cinema
	{1, 1, ExtArchType::HistoricTheatreCinema,2,0.52f, 0.48f, 0.20f, 0.16f, 0.88f, 0.74f, 0.32f, 0.22f, 0.24f, 0.28f}, // 160 The Movies Cinema
	{2, 2, ExtArchType::ContemporaryCampusComplex,5,0.68f,0.18f,0.20f, 0.24f, 0.20f, 0.72f, 0.96f, 0.72f, 0.76f, 0.80f}, // 161 AFAS Live
	{2, 2, ExtArchType::HistoricTheatreCinema,2,0.56f, 0.90f, 0.90f, 0.88f, 0.24f, 0.56f, 0.78f, 0.82f, 0.84f, 0.88f}, // 162 Meervaart Theater
	{2, 1, ExtArchType::BrickWarehouseOrHall,1, 0.68f, 0.66f, 0.66f, 0.64f, 0.26f, 0.28f, 0.32f, 0.46f, 0.48f, 0.50f}, // 163 Pakhuis de Zwijger
	{2, 1, ExtArchType::HistoricTheatreCinema,2,0.48f, 0.82f, 0.80f, 0.74f, 0.28f, 0.44f, 0.58f, 0.22f, 0.24f, 0.28f}, // 164 Tolhuistuin
	{2, 1, ExtArchType::HistoricTheatreCinema,2,0.56f, 0.30f, 0.24f, 0.22f, 0.74f, 0.46f, 0.24f, 0.22f, 0.24f, 0.28f}, // 165 Q-Factory Oost

	// 166..180: Group E — Historic Gateways, Mills, Warehouses, Science & Universities (15)
	{2, 1, ExtArchType::HistoricGateway,     0, 0.64f, 0.88f, 0.84f, 0.74f, 0.94f, 0.92f, 0.86f, 0.24f, 0.26f, 0.30f}, // 166 Haarlemmerpoort
	{2, 1, ExtArchType::HistoricGateway,     1, 0.64f, 0.84f, 0.80f, 0.70f, 0.92f, 0.88f, 0.80f, 0.28f, 0.56f, 0.46f}, // 167 Muiderpoort
	{1, 1, ExtArchType::ClassicWindmill,     0, 0.90f, 0.52f, 0.22f, 0.16f, 0.48f, 0.34f, 0.20f, 0.38f, 0.30f, 0.20f}, // 168 Molen van Sloten
	{1, 1, ExtArchType::ClassicWindmill,     1, 0.86f, 0.44f, 0.20f, 0.15f, 0.28f, 0.24f, 0.20f, 0.20f, 0.22f, 0.20f}, // 169 De Otter Windmill
	{2, 1, ExtArchType::GlassGreenhouse,     0, 0.68f, 0.76f, 0.74f, 0.70f, 0.26f, 0.34f, 0.32f, 0.56f, 0.82f, 0.88f}, // 170 Hortus Botanicus Greenhouse
	{2, 1, ExtArchType::CanalMansionMuseum,  1, 0.62f, 0.52f, 0.22f, 0.16f, 0.90f, 0.86f, 0.78f, 0.20f, 0.22f, 0.26f}, // 171 Maagdenhuis UvA
	{2, 1, ExtArchType::CanalMansionMuseum,  3, 0.56f, 0.56f, 0.22f, 0.16f, 0.88f, 0.84f, 0.74f, 0.20f, 0.22f, 0.26f}, // 172 Oudemanhuispoort
	{1, 1, ExtArchType::ChurchSpire,         2, 0.54f, 0.52f, 0.20f, 0.15f, 0.86f, 0.80f, 0.68f, 0.20f, 0.22f, 0.26f}, // 173 Agnietenkapel
	{3, 2, ExtArchType::ContemporaryCampusComplex,2,0.72f,0.78f,0.78f, 0.76f, 0.30f, 0.34f, 0.38f, 0.42f, 0.62f, 0.78f}, // 174 UvA Roeterseiland
	{3, 2, ExtArchType::ContemporaryCampusComplex,0,1.08f,0.88f,0.88f, 0.86f, 0.26f, 0.30f, 0.36f, 0.78f, 0.80f, 0.82f}, // 175 VU Amsterdam Main Building
	{3, 2, ExtArchType::ContemporaryCampusComplex,1,0.84f,0.86f,0.88f, 0.90f, 0.24f, 0.54f, 0.68f, 0.76f, 0.80f, 0.84f}, // 176 Amsterdam UMC VUmc
	{3, 2, ExtArchType::ContemporaryCampusComplex,1,0.74f,0.60f,0.26f, 0.18f, 0.32f, 0.56f, 0.72f, 0.84f, 0.82f, 0.78f}, // 177 OLVG Oost Hospital
	{2, 1, ExtArchType::MonumentalSanctuary, 3, 0.52f, 0.58f, 0.24f, 0.17f, 0.88f, 0.84f, 0.74f, 0.20f, 0.22f, 0.26f}, // 178 Verzetsmuseum
	{3, 1, ExtArchType::BrickWarehouseOrHall,0, 0.58f, 0.54f, 0.21f, 0.15f, 0.90f, 0.86f, 0.78f, 0.20f, 0.22f, 0.26f}, // 179 Entrepotdok Warehouses
	{2, 1, ExtArchType::HistoricGateway,     2, 0.64f, 0.86f, 0.84f, 0.78f, 0.36f, 0.42f, 0.48f, 0.56f, 0.76f, 0.90f}, // 180 Kalverpassage

	// 181..195: Group F — Modern Waterfront, IJ & Station Landmarks (15)
	{3, 1, ExtArchType::ModernTransitStation,0, 0.56f, 0.78f, 0.82f, 0.86f, 0.32f, 0.38f, 0.44f, 0.82f, 0.86f, 0.90f}, // 181 Passenger Terminal Amsterdam PTA
	{2, 2, ExtArchType::SculpturalWaterfrontIcon,1,0.92f,0.40f, 0.44f, 0.48f, 0.28f, 0.32f, 0.36f, 0.58f, 0.62f, 0.66f}, // 182 The Whale Borneo
	{2, 2, ExtArchType::SculpturalWaterfrontIcon,2,1.06f,0.78f, 0.82f, 0.86f, 0.22f, 0.48f, 0.22f, 0.84f, 0.86f, 0.90f}, // 183 Sluishuis IJburg
	{2, 2, ExtArchType::ContemporaryCampusComplex,2,0.82f,0.86f,0.84f, 0.78f, 0.32f, 0.36f, 0.40f, 0.76f, 0.78f, 0.80f}, // 184 Paleis van Justitie
	{2, 2, ExtArchType::ContemporaryCampusComplex,2,0.78f,0.88f,0.90f, 0.92f, 0.26f, 0.36f, 0.46f, 0.82f, 0.86f, 0.90f}, // 185 Overhoeks Campus Shell
	{1, 1, ExtArchType::SculpturalWaterfrontIcon,3,1.80f,0.78f, 0.18f, 0.14f, 0.88f, 0.88f, 0.86f, 0.26f, 0.28f, 0.32f}, // 186 Faralda Crane Hotel
	{2, 1, ExtArchType::BrickWarehouseOrHall,3, 0.54f, 0.52f, 0.54f, 0.56f, 0.82f, 0.60f, 0.18f, 0.30f, 0.34f, 0.38f}, // 187 Pllek NDSM
	{3, 1, ExtArchType::ModernTransitStation,1, 0.62f, 0.58f, 0.26f, 0.18f, 0.86f, 0.82f, 0.74f, 0.76f, 0.78f, 0.82f}, // 188 Amstel Station
	{3, 1, ExtArchType::ModernTransitStation,3, 0.58f, 0.86f, 0.88f, 0.92f, 0.28f, 0.36f, 0.48f, 0.90f, 0.92f, 0.94f}, // 189 Station Sloterdijk
	{2, 1, ExtArchType::ModernTransitStation,1, 0.52f, 0.56f, 0.24f, 0.17f, 0.88f, 0.84f, 0.76f, 0.74f, 0.76f, 0.80f}, // 190 Station Muiderpoort
	{3, 1, ExtArchType::ModernTransitStation,2, 0.60f, 0.78f, 0.82f, 0.86f, 0.26f, 0.32f, 0.38f, 0.86f, 0.88f, 0.92f}, // 191 Station Bijlmer ArenA
	{2, 1, ExtArchType::ModernTransitStation,3, 0.50f, 0.78f, 0.84f, 0.90f, 0.22f, 0.40f, 0.66f, 0.88f, 0.90f, 0.94f}, // 192 Station Lelylaan
	{2, 1, ExtArchType::ModernTransitStation,3, 0.44f, 0.84f, 0.88f, 0.92f, 0.32f, 0.40f, 0.46f, 0.88f, 0.90f, 0.94f}, // 193 Station Science Park
	{3, 2, ExtArchType::BrickWarehouseOrHall,2, 0.62f, 0.44f, 0.46f, 0.50f, 0.78f, 0.22f, 0.18f, 0.32f, 0.36f, 0.40f}, // 194 NDSM Loods
	{2, 1, ExtArchType::ModernSkyscraperTower,1,0.62f, 0.30f, 0.32f, 0.36f, 0.84f, 0.86f, 0.88f, 0.24f, 0.28f, 0.32f}, // 195 Hyperion Lyceum / EYE Studio

	// 196..205: Group G — Highrises, Civic & Amsterdam School Icons (10)
	{2, 1, ExtArchType::ModernSkyscraperTower,2,1.08f, 0.84f, 0.79f, 0.66f, 0.48f, 0.44f, 0.38f, 0.22f, 0.24f, 0.28f}, // 196 Wolkenkrabber (12-Verdiepingenhuis)
	{2, 2, ExtArchType::ModernSkyscraperTower,2,0.72f, 0.58f, 0.22f, 0.16f, 0.86f, 0.82f, 0.72f, 0.46f, 0.18f, 0.14f}, // 197 De Dageraad
	{2, 2, ExtArchType::ContemporaryCampusComplex,2,0.62f,0.62f,0.28f, 0.18f, 0.84f, 0.78f, 0.66f, 0.30f, 0.32f, 0.34f}, // 198 Olympisch Kwartier
	{2, 2, ExtArchType::ModernSkyscraperTower,3,1.22f, 0.82f, 0.76f, 0.62f, 0.42f, 0.34f, 0.24f, 0.62f, 0.56f, 0.46f}, // 199 Hourglass Zuidas
	{2, 2, ExtArchType::ContemporaryCampusComplex,3,0.92f,0.62f,0.44f, 0.26f, 0.24f, 0.48f, 0.62f, 0.78f, 0.84f, 0.88f}, // 200 Tripolis Park
	{2, 2, ExtArchType::ModernSkyscraperTower,4,1.24f, 0.26f, 0.24f, 0.22f, 0.76f, 0.68f, 0.52f, 0.36f, 0.34f, 0.32f}, // 201 2Amsterdam Towers
	{2, 2, ExtArchType::ContemporaryCampusComplex,4,0.88f,0.58f,0.28f, 0.18f, 0.78f, 0.80f, 0.82f, 0.22f, 0.50f, 0.24f}, // 202 Bajeskwartier
	{2, 2, ExtArchType::ModernSkyscraperTower,5,1.42f, 0.52f, 0.66f, 0.80f, 0.82f, 0.86f, 0.90f, 0.90f, 0.94f, 0.98f}, // 203 Millennium Tower Sloterdijk
	{2, 2, ExtArchType::ModernSkyscraperTower,6,1.38f, 0.58f, 0.78f, 0.92f, 0.74f, 0.82f, 0.90f, 0.86f, 0.94f, 1.00f}, // 204 Crystal Tower Sloterdijk
	{3, 2, ExtArchType::ContemporaryCampusComplex,3,0.64f,0.92f,0.92f, 0.90f, 0.82f, 0.84f, 0.88f, 0.96f, 0.54f, 0.14f}, // 205 ING Cedar Bijlmer
};

inline bool TryAddExtendedAmsterdam100(MeshData &b, const Godot3DTileData &td, const Vector3 &tile_center, int rot)
{
	if (td.landmark_id < 106 || td.landmark_id > 205) return false;
	const ExtLandmarkSpec &s = kExt100Specs[td.landmark_id - 106];
	// CRITICAL: never rotate non-square footprints by 90 degrees outside their allocated tiles.
	const int eff_rot = (s.fw != s.fh) ? (rot & 2) : rot;
	const Vector3 center = tile_center + Vector3((static_cast<float>(s.fw) - 1.0f) * 0.5f, 0.0f, (static_cast<float>(s.fh) - 1.0f) * 0.5f);
	const Color wall(s.wr, s.wg, s.wb);
	const Color accent(s.ar, s.ag, s.ab);
	const Color roof(s.rr, s.rg, s.rb);

	switch (s.arch) {
		case ExtArchType::ChurchSpire:               BuildExtChurchSpire(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::DomedChurchRotunda:        BuildExtDomedChurch(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::MonumentalSanctuary:       BuildExtSanctuary(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::CanalMansionMuseum:        BuildExtCanalMansion(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::MonumentalPalaceHotel:     BuildExtPalaceHotel(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::HistoricTheatreCinema:     BuildExtTheatreCinema(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::HistoricGateway:           BuildExtGateway(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::ClassicWindmill:           BuildExtWindmill(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::GlassGreenhouse:           BuildExtGreenhouse(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::BrickWarehouseOrHall:      BuildExtWarehouseHall(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::ModernTransitStation:      BuildExtTransitStation(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::ContemporaryCampusComplex: BuildExtCampusComplex(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::SculpturalWaterfrontIcon:  BuildExtSculpturalWaterfront(b, center, eff_rot, s, wall, accent, roof); return true;
		case ExtArchType::ModernSkyscraperTower:     BuildExtModernTower(b, center, eff_rot, s, wall, accent, roof); return true;
		default: break;
	}
	return false;
}
