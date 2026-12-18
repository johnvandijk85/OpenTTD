/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file urbanist_features.cpp Tests for urbanist TOD zoning and historic preservation helpers. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"

#include "../town.h"
#include "../engine_func.h"
#include "../godot_3d_bridge.h"

#include "../safeguards.h"

TEST_CASE("ComputeTransitOrientedZone - Tier promotion and monotonicity")
{
	/* Tier 0 never alters base zone. */
	for (HouseZone z : HZ_ZONE_ALL) {
		CHECK(ComputeTransitOrientedZone(z, 0, 0) == z);
		CHECK(ComputeTransitOrientedZone(z, 0, 10) == z);
	}

	/* Tier 1 (Bus): local intensification within 2 tiles (dist_sq <= 4), capped at TownInnerSuburb. */
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 1, 4) == HouseZone::TownOutskirt);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownOutskirt, 1, 4) == HouseZone::TownOuterSuburb);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownOuterSuburb, 1, 4) == HouseZone::TownInnerSuburb);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownInnerSuburb, 1, 4) == HouseZone::TownInnerSuburb);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 1, 9) == HouseZone::TownEdge);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownCentre, 1, 0) == HouseZone::TownCentre);

	/* Tier 2 (Tram / Airport): InnerSuburb+ corridor up to 4 tiles (dist_sq <= 16). */
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 2, 1) == HouseZone::TownInnerSuburb);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownOuterSuburb, 2, 4) == HouseZone::TownCentre);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 2, 16) == HouseZone::TownOutskirt);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 2, 25) == HouseZone::TownEdge);

	/* Tier 3 (Rail / Multimodal Hub): full TownCentre within 2 tiles, strong corridor up to 5 tiles. */
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 3, 0) == HouseZone::TownCentre);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 3, 4) == HouseZone::TownCentre);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 3, 9) == HouseZone::TownInnerSuburb);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 3, 25) == HouseZone::TownOutskirt);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 3, 36) == HouseZone::TownEdge);

	/* Monotonic across distances and tiers for every base zone. */
	for (HouseZone z : HZ_ZONE_ALL) {
		HouseZone prev_near = z;
		for (uint8_t tier = 0; tier <= 3; tier++) {
			HouseZone near_z = ComputeTransitOrientedZone(z, tier, 1);
			HouseZone mid_z = ComputeTransitOrientedZone(z, tier, 9);
			HouseZone far_z = ComputeTransitOrientedZone(z, tier, 36);
			CHECK(to_underlying(near_z) >= to_underlying(prev_near));
			CHECK(to_underlying(near_z) >= to_underlying(mid_z));
			CHECK(to_underlying(mid_z) >= to_underlying(far_z));
			CHECK(to_underlying(far_z) >= to_underlying(z));
			prev_near = near_z;
		}
	}
}

TEST_CASE("Historic house built-year and cutoff checks")
{
	/* Age 255 sentinel is treated as historic 1950 stock unless clamped by min_year. */
	CHECK(ComputeHouseBuiltYear(255, 2020, 1930, 5000) == 1950);
	CHECK(IsHistoricHouseYear(255, 2020, 1930, 5000));

	/* Boundary around HISTORIC_HOUSE_CUTOFF_YEAR (1955). */
	CHECK(ComputeHouseBuiltYear(71, 2025, 0, 5000) == 1954);
	CHECK(IsHistoricHouseYear(71, 2025, 0, 5000));
	CHECK(ComputeHouseBuiltYear(70, 2025, 0, 5000) == 1955);
	CHECK_FALSE(IsHistoricHouseYear(70, 2025, 0, 5000));

	/* Clamping by HouseSpec min_year and max_year. */
	CHECK(ComputeHouseBuiltYear(255, 2020, 1962, 5000) == 1962);
	CHECK_FALSE(IsHistoricHouseYear(255, 2020, 1962, 5000));
	CHECK(ComputeHouseBuiltYear(5, 1960, 1900, 1950) == 1950);
	CHECK(IsHistoricHouseYear(5, 1960, 1900, 1950));
}

TEST_CASE("TownActions bitset supports ProtectHistoricCore")
{
	static_assert(to_underlying(TownAction::End) == 9);
	TownActions actions{};
	CHECK_FALSE(actions.Test(TownAction::ProtectHistoricCore));
	actions.Set(TownAction::ProtectHistoricCore);
	CHECK(actions.Test(TownAction::ProtectHistoricCore));
	CHECK_FALSE(actions.Test(TownAction::Bribe));
	CHECK(GetTownActionCost(TownAction::ProtectHistoricCore) > 0);
}

TEST_CASE("Built-in trams - LocalID bounds and 3D tram archetype classification")
{
	CHECK_FALSE(IsBuiltinTramLocalID(VehicleType::Road, 199));
	for (uint16_t lid = 200; lid < 205; lid++) {
		CHECK(IsBuiltinTramLocalID(VehicleType::Road, lid));
	}
	CHECK_FALSE(IsBuiltinTramLocalID(VehicleType::Road, 205));
	CHECK_FALSE(IsBuiltinTramLocalID(VehicleType::Train, 200));

	/* Built-in trams map directly to their 5 distinct 3D archetypes. */
	CHECK(Godot3DClassifyTram(false, 48, 48, 200) == Godot3DTramKind::HeritageStreetcar);
	CHECK(Godot3DClassifyTram(false, 64, 64, 201) == Godot3DTramKind::StreamlinerPCC);
	CHECK(Godot3DClassifyTram(false, 76, 88, 202) == Godot3DTramKind::ArticulatedMetro);
	CHECK(Godot3DClassifyTram(false, 88, 115, 203) == Godot3DTramKind::ModernLowFloor);
	CHECK(Godot3DClassifyTram(true, 64, 42, 204) == Godot3DTramKind::CargoTram);

	/* Third-party tram fallback classification by cargo, capacity, and speed. */
	CHECK(Godot3DClassifyTram(true, 80, 40, 10) == Godot3DTramKind::CargoTram);
	CHECK(Godot3DClassifyTram(false, 85, 110, 11) == Godot3DTramKind::ModernLowFloor);
	CHECK(Godot3DClassifyTram(false, 72, 80, 12) == Godot3DTramKind::ArticulatedMetro);
	CHECK(Godot3DClassifyTram(false, 60, 60, 13) == Godot3DTramKind::StreamlinerPCC);
	CHECK(Godot3DClassifyTram(false, 45, 35, 14) == Godot3DTramKind::HeritageStreetcar);
}

TEST_CASE("Town tram conversion - preserves tram alignment and merges town connection")
{
	/* Straight tram corridor meeting an expanding town street from SE turns into a full T-junction road. */
	CHECK(ComputeRoadBitsForTownTramConversion(RoadBits{RoadBit::SE}, ROAD_X) == (ROAD_X | RoadBit::SE));

	/* Curved 90-degree tram corner retains both curved arms when paved by a town. */
	RoadBits curved_tram{RoadBit::NE, RoadBit::NW};
	CHECK(ComputeRoadBitsForTownTramConversion(RoadBits{}, curved_tram) == curved_tram);

	/* Parallel road connection adds only matching corridor bits cleanly. */
	CHECK(ComputeRoadBitsForTownTramConversion(RoadBits{RoadBit::NW}, ROAD_Y) == ROAD_Y);
	CHECK(ComputeRoadBitsForTownTramConversion(RoadBits{RoadBit::NE}, ROAD_Y) == (ROAD_Y | RoadBit::NE));
}
