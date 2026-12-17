/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file breakdown_passing.cpp Tests for road vehicle breakdown passing policy. */

#include "../stdafx.h"

#include "../3rdparty/catch2/catch.hpp"

#include "../roadveh.h"

#include "../safeguards.h"

TEST_CASE("ShouldRoadVehPassBlocker - Healthy vs broken-down blockers")
{
	/* Healthy blocker: never pass when update_blocked_ctr is false; pass only after > 1480 blocked attempts. */
	CHECK_FALSE(ShouldRoadVehPassBlocker(false, false, 0));
	CHECK_FALSE(ShouldRoadVehPassBlocker(false, false, 2000));
	CHECK_FALSE(ShouldRoadVehPassBlocker(false, true, 1));
	CHECK_FALSE(ShouldRoadVehPassBlocker(false, true, 3));
	CHECK_FALSE(ShouldRoadVehPassBlocker(false, true, 1480));
	CHECK(ShouldRoadVehPassBlocker(false, true, 1481));

	/* Broken-down blocker: pass immediately on depot exit check (update_blocked_ctr == false). */
	CHECK(ShouldRoadVehPassBlocker(true, false, 0));

	/* Broken-down blocker during normal driving: first 2 attempts wait so lane-change overtaking
	 * gets priority; attempt 3 (blocked_ctr > RV_BROKEN_DOWN_PASS_ATTEMPTS) passes cleanly. */
	CHECK_FALSE(ShouldRoadVehPassBlocker(true, true, 1));
	CHECK_FALSE(ShouldRoadVehPassBlocker(true, true, RV_BROKEN_DOWN_PASS_ATTEMPTS));
	CHECK(ShouldRoadVehPassBlocker(true, true, RV_BROKEN_DOWN_PASS_ATTEMPTS + 1));
}
