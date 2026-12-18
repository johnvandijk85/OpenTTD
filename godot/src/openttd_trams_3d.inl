inline void BuildTramMeshes(std::array<Ref<ArrayMesh>, static_cast<size_t>(Godot3DTramKind::Count)> &trams)
{
	const Color iron(0.14f, 0.14f, 0.17f, 0.0f);
	const Color rubber(0.10f, 0.10f, 0.12f, 0.0f);
	const Color steel(0.70f, 0.72f, 0.77f, 0.0f);
	const Color chrome(0.84f, 0.86f, 0.90f, 0.0f);
	const Color brass(0.84f, 0.68f, 0.28f, 0.0f);
	const Color glass(0.11f, 0.21f, 0.34f, 0.0f);
	const Color cream(0.94f, 0.90f, 0.78f, 0.0f);
	const Color silver_white(0.92f, 0.93f, 0.95f, 0.0f);
	const Color warm_light(1.0f, 0.92f, 0.62f, 0.0f);
	const Color tail_light(0.98f, 0.18f, 0.14f, 0.0f);

	// 0. HeritageStreetcar: vintage teak-and-cream clerestory streetcar with diamond pantograph
	{
		MeshData m;
		const Color teak(0.46f, 0.28f, 0.16f, 0.0f);
		m.add_box(Vector3(0, 0.045f, 0), Vector3(0.17f, 0.042f, 0.44f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.14f), 0.17f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.14f), 0.17f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_box(Vector3(0, 0.115f, 0), Vector3(0.185f, 0.100f, 0.43f), LiveryColor(0.96f), 0.0f);
		m.add_box(Vector3(0, 0.195f, 0), Vector3(0.183f, 0.070f, 0.41f), cream, 0.0f);
		for (int w = 0; w < 4; w++) {
			float wz = -0.135f + static_cast<float>(w) * 0.090f;
			m.add_box(Vector3(0, 0.195f, wz), Vector3(0.189f, 0.048f, 0.064f), glass, 2.0f);
		}
		m.add_box(Vector3(0, 0.195f, -0.206f), Vector3(0.15f, 0.048f, 0.02f), glass, 2.0f);
		m.add_box(Vector3(0, 0.195f,  0.206f), Vector3(0.15f, 0.048f, 0.02f), glass, 2.0f);
		// Clerestory roof & raised roof monitor
		m.add_box(Vector3(0, 0.240f, 0), Vector3(0.190f, 0.020f, 0.43f), teak, 4.0f);
		m.add_box(Vector3(0, 0.264f, 0), Vector3(0.105f, 0.028f, 0.30f), teak, 4.0f);
		// Diamond pantograph
		m.add_beam(Vector3(0, 0.278f, -0.05f), Vector3(0, 0.340f, -0.11f), 0.028f, 0.010f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.278f,  0.05f), Vector3(0, 0.340f,  0.11f), 0.028f, 0.010f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.340f, -0.11f), Vector3(0, 0.398f,  0.00f), 0.028f, 0.010f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.340f,  0.11f), Vector3(0, 0.398f,  0.00f), 0.028f, 0.010f, steel, 1.0f);
		m.add_box(Vector3(0, 0.402f, 0), Vector3(0.12f, 0.012f, 0.018f), steel, 1.0f);
		// Brass stanchions & single warm headlamp
		m.add_box(Vector3(0, 0.110f, -0.220f), Vector3(0.044f, 0.044f, 0.016f), brass, 1.0f);
		m.add_box(Vector3(0, 0.110f, -0.226f), Vector3(0.032f, 0.032f, 0.012f), warm_light, 5.0f);
		m.add_box(Vector3(0, 0.110f,  0.220f), Vector3(0.030f, 0.024f, 0.014f), tail_light, 5.0f);
		trams[static_cast<size_t>(Godot3DTramKind::HeritageStreetcar)] = m.build_mesh();
	}

	// 1. StreamlinerPCC: rounded mid-century aerodynamic streetcar with roof resistor pods
	{
		MeshData m;
		m.add_box(Vector3(0, 0.044f, 0), Vector3(0.182f, 0.042f, 0.48f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.16f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.16f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_box(Vector3(0, 0.116f, 0), Vector3(0.194f, 0.102f, 0.48f), LiveryColor(0.95f), 0.0f);
		m.add_box(Vector3(0, 0.192f, 0), Vector3(0.190f, 0.068f, 0.46f), cream, 0.0f);
		for (int w = 0; w < 5; w++) {
			float wz = -0.16f + static_cast<float>(w) * 0.080f;
			m.add_box(Vector3(0, 0.194f, wz), Vector3(0.195f, 0.044f, 0.060f), glass, 2.0f);
		}
		// Wraparound curved front visor & chrome bumper
		m.add_box(Vector3(0, 0.194f, -0.228f), Vector3(0.172f, 0.050f, 0.030f), glass, 2.0f);
		m.add_box(Vector3(0, 0.062f, -0.246f), Vector3(0.190f, 0.020f, 0.020f), chrome, 1.0f);
		m.add_box(Vector3(0, 0.062f,  0.246f), Vector3(0.190f, 0.020f, 0.020f), chrome, 1.0f);
		// Streamlined roof & resistor pods
		m.add_box(Vector3(0, 0.236f, 0), Vector3(0.172f, 0.024f, 0.43f), cream, 0.0f);
		m.add_box(Vector3(0, 0.256f, 0.06f), Vector3(0.095f, 0.020f, 0.16f), MatColor(0.62f, 0.64f, 0.68f), 1.0f);
		// Single-arm pantograph forward
		m.add_beam(Vector3(0, 0.255f, -0.06f), Vector3(0, 0.335f, -0.13f), 0.032f, 0.011f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.335f, -0.13f), Vector3(0, 0.398f, -0.05f), 0.032f, 0.011f, steel, 1.0f);
		m.add_box(Vector3(0, 0.402f, -0.05f), Vector3(0.125f, 0.012f, 0.018f), steel, 1.0f);
		// Dual headlamps + taillights
		m.add_box(Vector3(-0.055f, 0.105f, -0.244f), Vector3(0.026f, 0.024f, 0.014f), warm_light, 5.0f);
		m.add_box(Vector3( 0.055f, 0.105f, -0.244f), Vector3(0.026f, 0.024f, 0.014f), warm_light, 5.0f);
		m.add_box(Vector3(-0.055f, 0.105f,  0.244f), Vector3(0.024f, 0.020f, 0.012f), tail_light, 5.0f);
		m.add_box(Vector3( 0.055f, 0.105f,  0.244f), Vector3(0.024f, 0.020f, 0.012f), tail_light, 5.0f);
		trams[static_cast<size_t>(Godot3DTramKind::StreamlinerPCC)] = m.build_mesh();
	}

	// 2. ArticulatedMetro: 2-section European articulated tram with center bellows joint
	{
		MeshData m;
		m.add_box(Vector3(0, 0.044f, 0), Vector3(0.180f, 0.040f, 0.58f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.21f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.00f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.21f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		// Front & rear carbody sections
		for (float cz : {-0.155f, 0.155f}) {
			m.add_box(Vector3(0, 0.118f, cz), Vector3(0.194f, 0.106f, 0.265f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0, 0.196f, cz), Vector3(0.192f, 0.068f, 0.262f), silver_white, 0.0f);
			for (int w = -1; w <= 1; w++) {
				m.add_box(Vector3(0, 0.196f, cz + static_cast<float>(w) * 0.080f), Vector3(0.198f, 0.050f, 0.064f), glass, 2.0f);
			}
			m.add_box(Vector3(0, 0.238f, cz), Vector3(0.178f, 0.018f, 0.255f), MatColor(0.80f, 0.82f, 0.86f), 1.0f);
		}
		// Corrugated dark accordion bellows articulation joint in center
		m.add_box(Vector3(0, 0.148f, 0.0f), Vector3(0.178f, 0.170f, 0.062f), rubber, 4.0f);
		m.add_box(Vector3(0, 0.148f, 0.0f), Vector3(0.184f, 0.174f, 0.016f), iron, 3.0f);
		// Cab windshields + illuminated destination box
		m.add_box(Vector3(0, 0.186f, -0.285f), Vector3(0.175f, 0.072f, 0.022f), glass, 2.0f);
		m.add_box(Vector3(0, 0.230f, -0.284f), Vector3(0.130f, 0.020f, 0.024f), warm_light, 5.0f);
		// Modern Z-arm pantograph over front car
		m.add_beam(Vector3(0, 0.248f, -0.10f), Vector3(0, 0.332f, -0.19f), 0.032f, 0.011f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.332f, -0.19f), Vector3(0, 0.398f, -0.10f), 0.032f, 0.011f, steel, 1.0f);
		m.add_box(Vector3(0, 0.402f, -0.10f), Vector3(0.130f, 0.012f, 0.018f), steel, 1.0f);
		// Lights
		m.add_box(Vector3(-0.062f, 0.095f, -0.292f), Vector3(0.028f, 0.022f, 0.014f), warm_light, 5.0f);
		m.add_box(Vector3( 0.062f, 0.095f, -0.292f), Vector3(0.028f, 0.022f, 0.014f), warm_light, 5.0f);
		m.add_box(Vector3(-0.062f, 0.095f,  0.292f), Vector3(0.026f, 0.020f, 0.014f), tail_light, 5.0f);
		m.add_box(Vector3( 0.062f, 0.095f,  0.292f), Vector3(0.026f, 0.020f, 0.014f), tail_light, 5.0f);
		trams[static_cast<size_t>(Godot3DTramKind::ArticulatedMetro)] = m.build_mesh();
	}

	// 3. ModernLowFloor: sleek Eurotram LRV with flush smoked window belt & HVAC roof pods
	{
		MeshData m;
		m.add_box(Vector3(0, 0.038f, 0), Vector3(0.192f, 0.030f, 0.60f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.032f, -0.22f), 0.18f, 0.032f, 0.020f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.032f,  0.00f), 0.18f, 0.032f, 0.020f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.032f,  0.22f), 0.18f, 0.032f, 0.020f, iron, steel, 1.0f, 1.0f);
		// Low-floor sleek skirt + full continuous flush window ribbon + upper livery stripe
		m.add_box(Vector3(0, 0.092f, 0), Vector3(0.198f, 0.072f, 0.60f), silver_white, 0.0f);
		m.add_box(Vector3(0, 0.122f, 0), Vector3(0.200f, 0.026f, 0.602f), LiveryColor(0.95f), 0.0f);
		m.add_box(Vector3(0, 0.180f, 0), Vector3(0.196f, 0.092f, 0.585f), glass, 2.0f);
		// Window pillars + double doors accent
		for (int p = -2; p <= 2; p++) {
			m.add_box(Vector3(0, 0.180f, static_cast<float>(p) * 0.115f), Vector3(0.198f, 0.094f, 0.014f), iron, 3.0f);
		}
		// Sculpted roof shroud + HVAC fairings + livery cantrail
		m.add_box(Vector3(0, 0.236f, 0), Vector3(0.186f, 0.022f, 0.58f), LiveryColor(0.90f), 0.0f);
		m.add_box(Vector3(0, 0.254f, -0.14f), Vector3(0.132f, 0.020f, 0.16f), silver_white, 1.0f);
		m.add_box(Vector3(0, 0.254f,  0.14f), Vector3(0.132f, 0.020f, 0.16f), silver_white, 1.0f);
		// Angled nose glass + LED light bars
		m.add_box(Vector3(0, 0.155f, -0.300f), Vector3(0.175f, 0.105f, 0.024f), glass, 2.0f);
		m.add_box(Vector3(0, 0.155f,  0.300f), Vector3(0.175f, 0.105f, 0.024f), glass, 2.0f);
		m.add_box(Vector3(0, 0.088f, -0.308f), Vector3(0.155f, 0.016f, 0.012f), warm_light, 5.0f);
		m.add_box(Vector3(0, 0.088f,  0.308f), Vector3(0.155f, 0.016f, 0.012f), tail_light, 5.0f);
		// Center sleek Z-arm pantograph
		m.add_beam(Vector3(0, 0.250f,  0.04f), Vector3(0, 0.335f, -0.04f), 0.030f, 0.010f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.335f, -0.04f), Vector3(0, 0.400f,  0.04f), 0.030f, 0.010f, steel, 1.0f);
		m.add_box(Vector3(0, 0.404f, 0.04f), Vector3(0.130f, 0.012f, 0.018f), steel, 1.0f);
		trams[static_cast<size_t>(Godot3DTramKind::ModernLowFloor)] = m.build_mesh();
	}

	// 4. CargoTram: twin-cab urban freight tram with corrugated center cargo container bay
	{
		MeshData m;
		const Color container_col(0.32f, 0.44f, 0.56f, 0.0f);
		const Color hazard_yellow(0.94f, 0.78f, 0.14f, 0.0f);
		m.add_box(Vector3(0, 0.044f, 0), Vector3(0.184f, 0.042f, 0.56f), iron, 3.0f);
		m.add_wheel_axle(Vector3(0, 0.034f, -0.20f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		m.add_wheel_axle(Vector3(0, 0.034f,  0.20f), 0.18f, 0.034f, 0.022f, iron, steel, 1.0f, 1.0f);
		// Front & rear driver cabs
		for (float cz : {-0.215f, 0.215f}) {
			m.add_box(Vector3(0, 0.120f, cz), Vector3(0.192f, 0.108f, 0.125f), LiveryColor(0.95f), 0.0f);
			m.add_box(Vector3(0, 0.196f, cz), Vector3(0.186f, 0.056f, 0.118f), glass, 2.0f);
			m.add_box(Vector3(0, 0.232f, cz), Vector3(0.175f, 0.020f, 0.116f), silver_white, 1.0f);
		}
		// Central corrugated cargo bay
		m.add_box(Vector3(0, 0.146f, 0), Vector3(0.190f, 0.162f, 0.300f), container_col, 4.0f);
		m.add_box(Vector3(0, 0.232f, 0), Vector3(0.192f, 0.018f, 0.302f), MatColor(0.56f, 0.58f, 0.62f), 1.0f);
		// Hazard stripes on bumpers + lights
		m.add_box(Vector3(0, 0.068f, -0.282f), Vector3(0.190f, 0.022f, 0.016f), hazard_yellow, 0.0f);
		m.add_box(Vector3(0, 0.068f,  0.282f), Vector3(0.190f, 0.022f, 0.016f), hazard_yellow, 0.0f);
		m.add_box(Vector3(-0.06f, 0.102f, -0.282f), Vector3(0.028f, 0.022f, 0.014f), warm_light, 5.0f);
		m.add_box(Vector3( 0.06f, 0.102f, -0.282f), Vector3(0.028f, 0.022f, 0.014f), warm_light, 5.0f);
		m.add_box(Vector3(-0.06f, 0.102f,  0.282f), Vector3(0.026f, 0.020f, 0.014f), tail_light, 5.0f);
		m.add_box(Vector3( 0.06f, 0.102f,  0.282f), Vector3(0.026f, 0.020f, 0.014f), tail_light, 5.0f);
		// Front-cab pantograph
		m.add_beam(Vector3(0, 0.244f, -0.18f), Vector3(0, 0.330f, -0.24f), 0.030f, 0.010f, steel, 1.0f);
		m.add_beam(Vector3(0, 0.330f, -0.24f), Vector3(0, 0.398f, -0.18f), 0.030f, 0.010f, steel, 1.0f);
		m.add_box(Vector3(0, 0.402f, -0.18f), Vector3(0.125f, 0.012f, 0.018f), steel, 1.0f);
		trams[static_cast<size_t>(Godot3DTramKind::CargoTram)] = m.build_mesh();
	}
}
