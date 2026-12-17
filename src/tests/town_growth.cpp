/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file town_growth.cpp Tests for balanced passenger & economic town growth calculations. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"

#include "../town.h"

#include "../safeguards.h"

TEST_CASE("TownGrowthActivity::HasActiveTransport")
{
	TownGrowthActivity empty{};
	CHECK_FALSE(empty.HasActiveTransport());

	TownGrowthActivity pass_only{};
	pass_only.passenger_volume = 10;
	CHECK(pass_only.HasActiveTransport());

	TownGrowthActivity ind_vol_only{};
	ind_vol_only.industrial_volume = 25;
	CHECK(ind_vol_only.HasActiveTransport());

	TownGrowthActivity station_only{};
	station_only.active_town_stations = 1;
	CHECK(station_only.HasActiveTransport());

	TownGrowthActivity ind_link_only{};
	ind_link_only.active_industry_links = 1;
	CHECK(ind_link_only.HasActiveTransport());
}

TEST_CASE("CalculateTownGrowthTicks - Passenger scaling and upper cap")
{
	constexpr uint32_t houses = 60;
	constexpr uint8_t normal = 2;

	TownGrowthActivity a0{};
	TownGrowthActivity a50{ .passenger_volume = 50, .active_town_stations = 1, .active_transport_modes = 1 };
	TownGrowthActivity a250{ .passenger_volume = 250, .active_town_stations = 2, .active_transport_modes = 1 };
	TownGrowthActivity a1000{ .passenger_volume = 1000, .active_town_stations = 3, .active_transport_modes = 2 };
	TownGrowthActivity a5000{ .passenger_volume = 5000, .active_town_stations = 3, .active_transport_modes = 3 };
	TownGrowthActivity extreme{ .passenger_volume = 1000000, .active_town_stations = 10, .active_transport_modes = 4 };

	uint16_t t0 = CalculateTownGrowthTicks(a0, houses, false, false, normal);
	uint16_t t50 = CalculateTownGrowthTicks(a50, houses, false, false, normal);
	uint16_t t250 = CalculateTownGrowthTicks(a250, houses, false, false, normal);
	uint16_t t1000 = CalculateTownGrowthTicks(a1000, houses, false, false, normal);
	uint16_t t5000 = CalculateTownGrowthTicks(a5000, houses, false, false, normal);
	uint16_t t_extreme = CalculateTownGrowthTicks(extreme, 2000, false, false, normal);

	CHECK(t0 > t50);
	CHECK(t50 > t250);
	CHECK(t250 > t1000);
	CHECK(t1000 > t5000);
	CHECK(t_extreme >= 18);
	CHECK(t_extreme <= MAX_TOWN_GROWTH_TICKS);
}

TEST_CASE("CalculateTownGrowthTicks - Industrial scaling without passengers and upper cap")
{
	constexpr uint32_t houses = 60;
	constexpr uint8_t normal = 2;

	TownGrowthActivity a0{};
	TownGrowthActivity a60{ .industrial_volume = 60, .active_industry_links = 1, .active_transport_modes = 1 };
	TownGrowthActivity a200{ .industrial_volume = 200, .active_industry_links = 1, .active_transport_modes = 1 };
	TownGrowthActivity a600{ .industrial_volume = 600, .active_industry_links = 2, .active_transport_modes = 2 };
	TownGrowthActivity a2500{ .industrial_volume = 2500, .active_industry_links = 3, .active_transport_modes = 3 };
	TownGrowthActivity extreme{ .industrial_volume = 1000000, .active_industry_links = 10, .active_transport_modes = 4 };

	uint16_t t0 = CalculateTownGrowthTicks(a0, houses, false, false, normal);
	uint16_t t60 = CalculateTownGrowthTicks(a60, houses, false, false, normal);
	uint16_t t200 = CalculateTownGrowthTicks(a200, houses, false, false, normal);
	uint16_t t600 = CalculateTownGrowthTicks(a600, houses, false, false, normal);
	uint16_t t2500 = CalculateTownGrowthTicks(a2500, houses, false, false, normal);
	uint16_t t_extreme = CalculateTownGrowthTicks(extreme, 2000, false, false, normal);

	CHECK(t0 > t60);
	CHECK(t60 > t200);
	CHECK(t200 > t600);
	CHECK(t600 > t2500);
	CHECK(t_extreme >= 18);
	CHECK(t_extreme <= MAX_TOWN_GROWTH_TICKS);
}

TEST_CASE("CalculateTownGrowthTicks - Combined activity, multimodal bonus, and size response")
{
	constexpr uint32_t houses = 80;
	constexpr uint8_t normal = 2;

	TownGrowthActivity pass_only{ .passenger_volume = 500, .active_town_stations = 2, .active_transport_modes = 1 };
	TownGrowthActivity ind_only{ .industrial_volume = 500, .active_industry_links = 2, .active_transport_modes = 1 };
	TownGrowthActivity both{
		.passenger_volume = 500,
		.industrial_volume = 500,
		.active_town_stations = 2,
		.active_industry_links = 2,
		.active_transport_modes = 2,
	};

	uint16_t t_pass = CalculateTownGrowthTicks(pass_only, houses, false, false, normal);
	uint16_t t_ind = CalculateTownGrowthTicks(ind_only, houses, false, false, normal);
	uint16_t t_both = CalculateTownGrowthTicks(both, houses, false, false, normal);

	CHECK(t_both < t_pass);
	CHECK(t_both < t_ind);
	CHECK(t_both >= 18);

	/* Connecting via 3 modes beats 1 mode at identical volume */
	TownGrowthActivity mode1{ .industrial_volume = 150, .active_industry_links = 1, .active_transport_modes = 1 };
	TownGrowthActivity mode3{ .industrial_volume = 150, .active_industry_links = 1, .active_transport_modes = 3 };
	CHECK(CalculateTownGrowthTicks(mode3, houses, false, false, normal) < CalculateTownGrowthTicks(mode1, houses, false, false, normal));

	/* A fixed small route (100 units/mo) slows down instead of exploding exponentially as a town grows */
	TownGrowthActivity small_route{ .industrial_volume = 100, .active_industry_links = 1, .active_transport_modes = 1 };
	uint16_t t_small_town = CalculateTownGrowthTicks(small_route, 20, false, false, normal);
	uint16_t t_big_town = CalculateTownGrowthTicks(small_route, 300, false, false, normal);
	CHECK(t_big_town > t_small_town);
}

TEST_CASE("CalculateTownGrowthTicks - Settings, cities, and funding")
{
	TownGrowthActivity moderate{
		.passenger_volume = 300,
		.industrial_volume = 300,
		.active_town_stations = 1,
		.active_industry_links = 1,
		.active_transport_modes = 2,
	};

	uint16_t t_slow = CalculateTownGrowthTicks(moderate, 60, false, false, 1);
	uint16_t t_normal = CalculateTownGrowthTicks(moderate, 60, false, false, 2);
	uint16_t t_fast = CalculateTownGrowthTicks(moderate, 60, false, false, 3);
	uint16_t t_vfast = CalculateTownGrowthTicks(moderate, 60, false, false, 4);

	CHECK(t_slow > t_normal);
	CHECK(t_normal > t_fast);
	CHECK(t_fast > t_vfast);
	CHECK(t_slow >= 28);
	CHECK(t_normal >= 18);
	CHECK(t_fast >= 12);
	CHECK(t_vfast >= 9);

	uint16_t t_city = CalculateTownGrowthTicks(moderate, 60, true, false, 2);
	uint16_t t_funded = CalculateTownGrowthTicks(moderate, 60, false, true, 2);
	CHECK(t_city < t_normal);
	CHECK(t_funded < t_normal);
}
