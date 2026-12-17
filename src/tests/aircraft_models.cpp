/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file aircraft_models.cpp Tests for 3D aircraft model classification and scaling. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"

#include "../godot_3d_bridge.h"

#include "../safeguards.h"

TEST_CASE("Godot3DClassifyAircraft - Covers all 14 archetypes by speed, capacity, and cargo role")
{
	/* Helicopters */
	CHECK(Godot3DClassifyAircraft(true, false, 320, 40, 15, false) == Godot3DAircraftKind::LightHelicopter);
	CHECK(Godot3DClassifyAircraft(true, false, 512, 55, 20, false) == Godot3DAircraftKind::HeavyHelicopter);
	CHECK(Godot3DClassifyAircraft(true, false, 320, 40, 15, true)  == Godot3DAircraftKind::HeavyHelicopter);

	/* Prop planes (speed < 600) */
	CHECK(Godot3DClassifyAircraft(false, false, 473, 25,  4, false) == Godot3DAircraftKind::LightProp);
	CHECK(Godot3DClassifyAircraft(false, false, 473, 65,  8, false) == Godot3DAircraftKind::HeavyPropliner);
	CHECK(Godot3DClassifyAircraft(false, false, 473, 30,  6, true)  == Godot3DAircraftKind::LightCargoFreighter);

	/* Subsonic passenger jets scaled by capacity */
	CHECK(Godot3DClassifyAircraft(false, false, 947,  80, 10, false) == Godot3DAircraftKind::RegionalJet);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 160, 20, false) == Godot3DAircraftKind::NarrowbodyJet);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 220, 40, false) == Godot3DAircraftKind::WidebodyTrijet);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 260, 30, false) == Godot3DAircraftKind::WidebodyTwin);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 300, 50, false) == Godot3DAircraftKind::JumboJet);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 400, 80, false) == Godot3DAircraftKind::SuperJumbo);

	/* High-cargo combis & freight refits */
	CHECK(Godot3DClassifyAircraft(false, false, 947,  65, 18, false) == Godot3DAircraftKind::LightCargoFreighter);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 150, 65, false) == Godot3DAircraftKind::HeavyCargoFreighter);
	CHECK(Godot3DClassifyAircraft(false, false, 947,  90, 10, true)  == Godot3DAircraftKind::LightCargoFreighter);
	CHECK(Godot3DClassifyAircraft(false, true,  947, 220, 40, true)  == Godot3DAircraftKind::HeavyCargoFreighter);

	/* Supersonic jets (speed >= 1500) */
	CHECK(Godot3DClassifyAircraft(false, true, 2316, 100, 20, false) == Godot3DAircraftKind::SupersonicSST);
	CHECK(Godot3DClassifyAircraft(false, true, 2316,  85, 45, false) == Godot3DAircraftKind::SupersonicHeavy);
	CHECK(Godot3DClassifyAircraft(false, true, 2316, 130, 45, false) == Godot3DAircraftKind::SupersonicHeavy);
}

TEST_CASE("Godot3DComputeAircraftScalePct - Bounded and monotonic with capacity")
{
	uint8_t s_small = Godot3DComputeAircraftScalePct(Godot3DAircraftKind::NarrowbodyJet, 105, 10);
	uint8_t s_mid   = Godot3DComputeAircraftScalePct(Godot3DAircraftKind::NarrowbodyJet, 150, 20);
	uint8_t s_large = Godot3DComputeAircraftScalePct(Godot3DAircraftKind::NarrowbodyJet, 185, 30);
	CHECK(s_small >= 92);
	CHECK(s_large <= 108);
	CHECK(s_small < s_mid);
	CHECK(s_mid <= s_large);

	CHECK(Godot3DComputeAircraftScalePct(Godot3DAircraftKind::SuperJumbo, 900, 200) <= 108);
	CHECK(Godot3DComputeAircraftScalePct(Godot3DAircraftKind::LightProp, 5, 0) >= 92);

	for (size_t i = 0; i < static_cast<size_t>(Godot3DAircraftKind::Count); i++) {
		std::string nm = Godot3DAircraftKindName(static_cast<Godot3DAircraftKind>(i));
		CHECK_FALSE(nm.empty());
	}
}
