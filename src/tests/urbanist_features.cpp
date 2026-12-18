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
