/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file preset_map.cpp Unit tests for real-world preset map catalog, preview loader, and architectural overlay. */

#include "../stdafx.h"
#include "../3rdparty/catch2/catch.hpp"

#include "../preset_map.h"

#include <algorithm>
#include <vector>

TEST_CASE("PresetMap catalog exposes available 512x512 Amsterdam map")
{
	std::vector<PresetMapDescriptor> cat = GetPresetMapCatalog();
	REQUIRE(!cat.empty());

	auto it = std::find_if(cat.begin(), cat.end(), [](const PresetMapDescriptor &d) {
		return d.id == "amsterdam_512";
	});
	REQUIRE(it != cat.end());
	CHECK(it->size_x == 512);
	CHECK(it->size_y == 512);
	CHECK(it->default_year == 1990);
	CHECK(it->available);
}

TEST_CASE("PresetMap preview loader returns 128x128 RGBA minimap")
{
	int32_t w = 0, h = 0;
	std::vector<uint8_t> rgba;
	REQUIRE(LoadPresetMapPreviewRGBA("amsterdam_512", w, h, rgba));
	CHECK(w == 128);
	CHECK(h == 128);
	REQUIRE(rgba.size() == 128u * 128u * 4u);

	/* Verify non-uniform image containing both blue water and land colors */
	bool has_water = false;
	bool has_land = false;
	for (size_t i = 0; i < rgba.size(); i += 4) {
		if (rgba[i + 2] > rgba[i] + 30 && rgba[i + 2] > rgba[i + 1] + 15) has_water = true;
		if (rgba[i + 1] > rgba[i + 2] + 15) has_land = true;
		CHECK(rgba[i + 3] == 255);
	}
	CHECK(has_water);
	CHECK(has_land);
}

TEST_CASE("PresetMapOverlay tile metadata and district fallback round-trip")
{
	PresetMapOverlay &ov = GetPresetMapOverlay();
	ov.Reset();
	CHECK(!ov.IsActive());

	ov.SetActivePreset(1, 512, 512);
	CHECK(ov.IsActive());
	CHECK(ov.GetPresetNumericId() == 1);

	uint8_t dg[PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H]{};
	dg[32 * 64 + 32] = 1; // CanalHouseGable near center
	dg[40 * 64 + 30] = 4; // ZuidasModern
	ov.SetDistrictGrid(dg);

	CHECK(ov.ResolveDistrictStyle(256, 256) == 1);
	CHECK(ov.ResolveDistrictStyle(240, 320) == 4);

	TileIndex center{256u * 512u + 256u};
	PresetTileMeta fallback = ov.GetTileMeta(center);
	CHECK(fallback.arch_style == 1);
	CHECK(fallback.landmark_id == 0);

	PresetTileMeta custom{2, 5, 0x82};
	ov.SetTileMeta(center, custom);
	PresetTileMeta got = ov.GetTileMeta(center);
	CHECK(got.arch_style == 2);
	CHECK(got.landmark_id == 5);
	CHECK(got.arch_facing == 0x82);

	ov.Reset();
	CHECK(!ov.IsActive());
}
