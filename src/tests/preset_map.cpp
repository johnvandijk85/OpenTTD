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

TEST_CASE("PresetMap catalog exposes available 1024x1024 Amsterdam map")
{
	std::vector<PresetMapDescriptor> cat = GetPresetMapCatalog();
	REQUIRE(!cat.empty());

	auto it = std::find_if(cat.begin(), cat.end(), [](const PresetMapDescriptor &d) {
		return d.id == "amsterdam_1024";
	});
	REQUIRE(it != cat.end());
	CHECK(it->size_x == 1024);
	CHECK(it->size_y == 1024);
	CHECK(it->default_year == 1990);
	CHECK(it->available);
}

TEST_CASE("PresetMap preview loader returns 128x128 RGBA minimap")
{
	int32_t w = 0, h = 0;
	std::vector<uint8_t> rgba;
	REQUIRE(LoadPresetMapPreviewRGBA("amsterdam_1024", w, h, rgba));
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

	ov.SetActivePreset(1, 1024, 1024);
	CHECK(ov.IsActive());
	CHECK(ov.GetPresetNumericId() == 1);

	uint8_t dg[PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H]{};
	dg[32 * 64 + 32] = 1; // CanalHouseGable near center
	dg[40 * 64 + 30] = 4; // ZuidasModern
	ov.SetDistrictGrid(dg);

	CHECK(ov.ResolveDistrictStyle(512, 512) == 1);
	CHECK(ov.ResolveDistrictStyle(480, 640) == 4);

	TileIndex center{512u * 1024u + 512u};
	PresetTileMeta fallback = ov.GetTileMeta(center);
	CHECK(fallback.arch_style == 1);
	CHECK(fallback.landmark_id == 0);

	PresetTileMeta custom{2, 5, 0x82};
	ov.SetTileMeta(center, custom);
	PresetTileMeta got = ov.GetTileMeta(center);
	CHECK(got.arch_style == 2);
	CHECK(got.landmark_id == 5);
	CHECK(got.arch_facing == 0x82);

	/* Plaza/square tiles preserve landmark_id = 32 + square_id and arch_facing = 0x10 | role without district fallback. */
	TileIndex plaza{513u * 1024u + 512u};
	PresetTileMeta pmeta{0, 33, 0x12};
	ov.SetTileMeta(plaza, pmeta);
	PresetTileMeta pgot = ov.GetTileMeta(plaza);
	CHECK(pgot.arch_style == 0);
	CHECK(pgot.landmark_id == 33);
	CHECK(pgot.arch_facing == 0x12);

	/* Rokin boulevard/square uses landmark_id = 67 and round-trips without district fallback. */
	TileIndex rokin{530u * 1024u + 513u};
	PresetTileMeta rmeta{0, 67, 0x12};
	ov.SetTileMeta(rokin, rmeta);
	PresetTileMeta rgot = ov.GetTileMeta(rokin);
	CHECK(rgot.arch_style == 0);
	CHECK(rgot.landmark_id == 67);
	CHECK(rgot.arch_facing == 0x12);

	/* Damrak boulevard uses landmark_id = 68 and round-trips without district fallback. */
	TileIndex damrak{486u * 1024u + 536u};
	PresetTileMeta dmeta{0, 68, 0x12};
	ov.SetTileMeta(damrak, dmeta);
	PresetTileMeta dgot = ov.GetTileMeta(damrak);
	CHECK(dgot.arch_style == 0);
	CHECK(dgot.landmark_id == 68);
	CHECK(dgot.arch_facing == 0x12);

	/* Oudekerksplein cobble ring uses landmark_id = 69 and round-trips without district fallback. */
	TileIndex okp{500u * 1024u + 539u};
	PresetTileMeta okmeta{0, 69, 0x12};
	ov.SetTileMeta(okp, okmeta);
	PresetTileMeta okgot = ov.GetTileMeta(okp);
	CHECK(okgot.arch_style == 0);
	CHECK(okgot.landmark_id == 69);
	CHECK(okgot.arch_facing == 0x12);

	/* Diagonal 45° house facing preserves AF_DIAG_FACING (0x04) verbatim. */
	TileIndex diag_h{510u * 1024u + 480u};
	PresetTileMeta dhmeta{1, 0, 0x86}; /* 0x80 | 0x04 | 0x02 */
	ov.SetTileMeta(diag_h, dhmeta);
	PresetTileMeta dhgot = ov.GetTileMeta(diag_h);
	CHECK(dhgot.arch_style == 1);
	CHECK(dhgot.landmark_id == 0);
	CHECK(dhgot.arch_facing == 0x86);

	/* Extended Zuidas landmarks (70..75) round-trip verbatim. */
	TileIndex nam{734u * 1024u + 445u};
	ov.SetTileMeta(nam, PresetTileMeta{4, 70, 0x80});
	PresetTileMeta nam_got = ov.GetTileMeta(nam);
	CHECK(nam_got.arch_style == 4);
	CHECK(nam_got.landmark_id == 70);
	CHECK(nam_got.arch_facing == 0x80);

	TileIndex sz{724u * 1024u + 439u};
	ov.SetTileMeta(sz, PresetTileMeta{4, 75, 0x80});
	PresetTileMeta sz_got = ov.GetTileMeta(sz);
	CHECK(sz_got.arch_style == 4);
	CHECK(sz_got.landmark_id == 75);
	CHECK(sz_got.arch_facing == 0x80);

	/* Moco Museum (76) and Muntplein square (77) round-trip verbatim. */
	TileIndex moco{623u * 1024u + 462u};
	ov.SetTileMeta(moco, PresetTileMeta{3, 76, 0x80});
	PresetTileMeta moco_got = ov.GetTileMeta(moco);
	CHECK(moco_got.arch_style == 3);
	CHECK(moco_got.landmark_id == 76);
	CHECK(moco_got.arch_facing == 0x80);

	TileIndex munt{567u * 1024u + 520u};
	ov.SetTileMeta(munt, PresetTileMeta{0, 77, 0x12});
	PresetTileMeta munt_got = ov.GetTileMeta(munt);
	CHECK(munt_got.arch_style == 0);
	CHECK(munt_got.landmark_id == 77);
	CHECK(munt_got.arch_facing == 0x12);

	/* New Amsterdam landmarks (78..99) and parks/areas (100..105) round-trip verbatim. */
	TileIndex afh{494u * 1024u + 466u};
	ov.SetTileMeta(afh, PresetTileMeta{1, 78, 0x81});
	PresetTileMeta afh_got = ov.GetTileMeta(afh);
	CHECK(afh_got.landmark_id == 78);
	CHECK(afh_got.arch_facing == 0x81);

	TileIndex artis{568u * 1024u + 627u};
	ov.SetTileMeta(artis, PresetTileMeta{3, 99, 0x80});
	CHECK(ov.GetTileMeta(artis).landmark_id == 99);

	TileIndex vpark{624u * 1024u + 404u};
	ov.SetTileMeta(vpark, PresetTileMeta{0, 100, 0x12});
	CHECK(ov.GetTileMeta(vpark).landmark_id == 100);

	TileIndex wpark{410u * 1024u + 424u};
	ov.SetTileMeta(wpark, PresetTileMeta{0, 105, 0x12});
	CHECK(ov.GetTileMeta(wpark).landmark_id == 105);

	/* Extended 100 Amsterdam buildings (106..205) round-trip verbatim. */
	TileIndex psyn{558u * 1024u + 585u};
	ov.SetTileMeta(psyn, PresetTileMeta{3, 106, 0x80});
	CHECK(ov.GetTileMeta(psyn).landmark_id == 106);

	TileIndex amrath{496u * 1024u + 585u};
	ov.SetTileMeta(amrath, PresetTileMeta{2, 144, 0x80});
	CHECK(ov.GetTileMeta(amrath).landmark_id == 144);

	TileIndex sluis{576u * 1024u + 920u};
	ov.SetTileMeta(sluis, PresetTileMeta{4, 183, 0x80});
	CHECK(ov.GetTileMeta(sluis).landmark_id == 183);

	TileIndex cedar{820u * 1024u + 760u};
	ov.SetTileMeta(cedar, PresetTileMeta{4, 205, 0x80});
	CHECK(ov.GetTileMeta(cedar).landmark_id == 205);

	/* Damrak street architecture styles (7=Dancing Houses, 8=Boulevard) and hero landmarks (206..209). */
	TileIndex dance{484u * 1024u + 546u};
	ov.SetTileMeta(dance, PresetTileMeta{7, 0, 0x85});
	PresetTileMeta dance_got = ov.GetTileMeta(dance);
	CHECK(dance_got.arch_style == 7);
	CHECK(dance_got.arch_facing == 0x85);

	TileIndex blvd{490u * 1024u + 528u};
	ov.SetTileMeta(blvd, PresetTileMeta{8, 0, 0x87});
	PresetTileMeta blvd_got = ov.GetTileMeta(blvd);
	CHECK(blvd_got.arch_style == 8);
	CHECK(blvd_got.arch_facing == 0x87);

	TileIndex utrecht{485u * 1024u + 531u};
	ov.SetTileMeta(utrecht, PresetTileMeta{8, 206, 0x83});
	CHECK(ov.GetTileMeta(utrecht).landmark_id == 206);

	TileIndex ca_pass{493u * 1024u + 523u};
	ov.SetTileMeta(ca_pass, PresetTileMeta{8, 207, 0x80});
	CHECK(ov.GetTileMeta(ca_pass).landmark_id == 207);

	TileIndex arcade{499u * 1024u + 521u};
	ov.SetTileMeta(arcade, PresetTileMeta{8, 208, 0x83});
	CHECK(ov.GetTileMeta(arcade).landmark_id == 208);

	TileIndex hotel_blk{481u * 1024u + 535u};
	ov.SetTileMeta(hotel_blk, PresetTileMeta{8, 209, 0x83});
	CHECK(ov.GetTileMeta(hotel_blk).landmark_id == 209);

	/* Overhoeks waterfront style (9) and landmarks (210..225). */
	TileIndex oh_fill{405u * 1024u + 556u};
	ov.SetTileMeta(oh_fill, PresetTileMeta{9, 0, 0x80});
	CHECK(ov.GetTileMeta(oh_fill).arch_style == 9);

	TileIndex ytow{413u * 1024u + 572u};
	ov.SetTileMeta(ytow, PresetTileMeta{9, 210, 0x80});
	CHECK(ov.GetTileMeta(ytow).landmark_id == 210);

	TileIndex bold{396u * 1024u + 551u};
	ov.SetTileMeta(bold, PresetTileMeta{9, 216, 0x80});
	CHECK(ov.GetTileMeta(bold).landmark_id == 216);

	TileIndex tih{420u * 1024u + 557u};
	ov.SetTileMeta(tih, PresetTileMeta{9, 217, 0x80});
	CHECK(ov.GetTileMeta(tih).landmark_id == 217);

	TileIndex alab{412u * 1024u + 564u};
	ov.SetTileMeta(alab, PresetTileMeta{9, 218, 0x80});
	CHECK(ov.GetTileMeta(alab).landmark_id == 218);

	TileIndex badh{404u * 1024u + 569u};
	ov.SetTileMeta(badh, PresetTileMeta{9, 225, 0x80});
	CHECK(ov.GetTileMeta(badh).landmark_id == 225);

	ov.Reset();
	CHECK(!ov.IsActive());
}
