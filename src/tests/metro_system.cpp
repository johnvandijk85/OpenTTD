/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file metro_system.cpp Tests for multi-level underground metro pathfinding, train catalog, and stations. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"

#include "../map_func.h"
#include "../metro.h"
#include "../road_type.h"
#include "../station_type.h"
#include "../town.h"

#include "../safeguards.h"

TEST_CASE("MetroTrainSpec - Era progression, capacity, and speed invariants")
{
	int prev_year = 0;
	uint16_t prev_cap = 0;
	uint16_t prev_spd = 0;
	for (uint8_t m = 0; m < static_cast<uint8_t>(MetroTrainModel::End); m++) {
		const MetroTrainSpec &spec = GetMetroTrainSpec(static_cast<MetroTrainModel>(m));
		CHECK(spec.intro_year > prev_year);
		CHECK(spec.capacity > prev_cap);
		CHECK(spec.speed_kmh > prev_spd);
		CHECK(spec.num_cars >= 3);
		CHECK(spec.buy_cost > 0);
		prev_year = spec.intro_year;
		prev_cap = spec.capacity;
		prev_spd = spec.speed_kmh;
	}
	CHECK(GetMetroTrainSpec(MetroTrainModel::ClassicTube).intro_year == 1925);
	CHECK(GetMetroTrainSpec(MetroTrainModel::AutomatedGlass).intro_year == 2012);
}

TEST_CASE("MetroSystem - Multi-level isolation, 3D pathfinding across ramps, and loops")
{
	Map::Allocate(64, 64);
	MetroSystem &sys = GetMetroSystem();
	REQUIRE(sys.IsInitialized());

	/* Level -1 straight X tunnel crossing (20,20)..(24,20) */
	for (uint x = 20; x <= 24; x++) {
		MetroCell &c = sys.GetCell(TileXY(x, 20), 0);
		c.kind = (x == 20 || x == 24) ? MetroCellKind::Station : MetroCellKind::Tunnel;
		c.station_id = (x == 20) ? StationID{1} : ((x == 24) ? StationID{2} : StationID::Invalid());
		c.track_bits = ROAD_X.base();
		c.owner = CompanyID{0};
	}

	/* Independent Level -2 Y tunnel crossing UNDER (22,20) along (22,18)..(22,22) */
	for (uint y = 18; y <= 22; y++) {
		MetroCell &c = sys.GetCell(TileXY(22, y), 1);
		c.kind = (y == 18 || y == 22) ? MetroCellKind::Station : MetroCellKind::Tunnel;
		c.station_id = (y == 18) ? StationID{3} : ((y == 22) ? StationID{4} : StationID::Invalid());
		c.track_bits = ROAD_Y.base();
		c.owner = CompanyID{0};
	}

	/* Verify L-1 and L-2 do not interfere or leak across levels without a ramp */
	auto cross_isolated = FindMetroSegmentPath(sys, MetroNode{TileXY(20, 20), 0}, MetroNode{TileXY(22, 22), 1});
	CHECK(cross_isolated.empty());

	auto l1_path = FindMetroSegmentPath(sys, MetroNode{TileXY(20, 20), 0}, MetroNode{TileXY(24, 20), 0});
	REQUIRE(l1_path.size() == 5);
	CHECK(l1_path.front() == (MetroNode{TileXY(20, 20), 0}));
	CHECK(l1_path.back() == (MetroNode{TileXY(24, 20), 0}));

	/* Now connect Station 1 (L-1 at 20,20) to Deep line via a Ramp from (20,22) -> (21,22) in SW (+X) */
	MetroCell &turn_sw = sys.GetCell(TileXY(20, 20), 0);
	turn_sw.track_bits |= static_cast<uint8_t>(RoadBits{RoadBit::SE}.base());
	MetroCell &elbow = sys.GetCell(TileXY(20, 21), 0);
	elbow.kind = MetroCellKind::Tunnel;
	elbow.track_bits = ROAD_Y.base();
	elbow.owner = CompanyID{0};
	MetroCell &ramp_top = sys.GetCell(TileXY(20, 22), 0);
	ramp_top.kind = MetroCellKind::RampToDeep;
	ramp_top.dir = to_underlying(DiagDirection::SW);
	ramp_top.track_bits = ROAD_Y.base() | static_cast<uint8_t>(RoadBits{RoadBit::SW}.base());
	/* Add NW bit on elbow/ramp transition */
	ramp_top.track_bits = static_cast<uint8_t>(RoadBits{RoadBit::NW, RoadBit::SW}.base());

	MetroCell &ramp_bot = sys.GetCell(TileXY(21, 22), 1);
	ramp_bot.kind = MetroCellKind::RampToShallow;
	ramp_bot.dir = to_underlying(DiagDirection::SW);
	ramp_bot.track_bits = ROAD_X.base();
	ramp_bot.owner = CompanyID{0};

	MetroCell &l2_st4 = sys.GetCell(TileXY(22, 22), 1);
	l2_st4.track_bits |= static_cast<uint8_t>(RoadBits{RoadBit::NE}.base());

	/* Now L-1 (20,20) can reach L-2 (22,18) through the ramp! */
	auto vertical_path = FindMetroSegmentPath(sys, MetroNode{TileXY(20, 20), 0}, MetroNode{TileXY(22, 18), 1});
	CHECK_FALSE(vertical_path.empty());
	bool visited_l1 = false;
	bool visited_l2 = false;
	for (const MetroNode &n : vertical_path) {
		if (n.level == 0) visited_l1 = true;
		if (n.level == 1) visited_l2 = true;
	}
	CHECK(visited_l1);
	CHECK(visited_l2);

	/* RebuildMetroLinePath connects stops across both levels */
	MetroLine line;
	line.id = 1;
	line.color_index = 1;
	line.stops = {StationID{1}, StationID{4}, StationID{3}};
	CHECK(RebuildMetroLinePath(sys, line));
	CHECK(line.path_valid);
	CHECK(line.cached_path.size() >= 8);

	/* StationFacility::Metro is distinct and TOD Tier 3 grants TownCentre near metro hubs */
	CHECK(to_underlying(StationFacility::Metro) == 5);
	CHECK(ComputeTransitOrientedZone(HouseZone::TownEdge, 3, 2) == HouseZone::TownCentre);
}
