/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file preset_map.cpp Real-world preset map loader, world generator, and architectural overlay. */

#include "stdafx.h"
#include "preset_map.h"

#include "bridge_map.h"
#include "clear_map.h"
#include "core/random_func.hpp"
#include "fileio_func.h"
#include "genworld.h"
#include "industry.h"
#include "landscape.h"
#include "map_func.h"
#include "road_map.h"
#include "settings_type.h"
#include "signs_base.h"
#include "tile_map.h"
#include "timer/timer_game_calendar.h"
#include "town.h"
#include "town_map.h"
#include "tree_map.h"
#include "viewport_func.h"
#include "void_map.h"
#include "water_map.h"

#ifdef WITH_GODOT
#include "godot_3d_bridge.h"
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
#include <zlib.h>

#include "safeguards.h"

namespace {

static constexpr uint8_t OMAP_VERSION = 1;
static constexpr size_t OMAP_HEADER_SIZE = 52;

static constexpr uint8_t OT_SEA     = 1;
static constexpr uint8_t OT_RIVER   = 2;
static constexpr uint8_t OT_CANAL   = 3;
static constexpr uint8_t OT_TREES   = 4;
static constexpr uint8_t OT_FIELDS  = 5;
static constexpr uint8_t OT_PLAZA   = 7;

static constexpr uint8_t RB_FLAG_HIGHWAY = 0x10;
static constexpr uint8_t RB_FLAG_URBAN   = 0x20;
static constexpr uint8_t RB_FLAG_TREES   = 0x40;

static constexpr uint8_t BH_LOW_RES    = 1;
static constexpr uint8_t BH_MID_RES    = 2;
static constexpr uint8_t BH_HIGH_OFF   = 3;
static constexpr uint8_t BH_COMMERCIAL = 4;
static constexpr uint8_t BH_WAREHOUSE  = 5;
static constexpr uint8_t BH_OLD_GABLE  = 6;

struct OmapTownRec {
	uint16_t tx = 0, ty = 0;
	uint32_t pop = 0;
	uint8_t is_city = 0;
	std::string name;
};

struct OmapBridgeRec {
	uint16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	uint8_t axis = 0;
	uint8_t style = 0; // 0=normal stone, 1=Magere Brug, 2=tall steel
};

struct OmapLandmarkRec {
	uint16_t tx = 0, ty = 0;
	uint8_t w = 1, h = 1;
	uint8_t landmark_id = 0;
	uint8_t facing = 0;
	uint8_t arch_style = 0;
};

struct OmapIndustryRec {
	uint16_t tx = 0, ty = 0;
	uint8_t industry_type = 0;
};

struct OmapData {
	uint16_t width = 0, height = 0;
	uint16_t default_year = 1990;
	uint16_t camera_tx = 256, camera_ty = 256;
	uint16_t preview_w = 0, preview_h = 0;
	std::vector<uint8_t> preview_rgb;
	std::vector<uint8_t> tile_height;
	std::vector<uint8_t> terrain;
	std::vector<uint8_t> road_bits;
	std::vector<uint8_t> arch_style;
	std::vector<uint8_t> arch_facing;
	std::vector<uint8_t> building_hint;
	uint8_t district_grid[PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H]{};
	std::vector<OmapTownRec> towns;
	std::vector<OmapBridgeRec> bridges;
	std::vector<OmapLandmarkRec> landmarks;
	std::vector<OmapIndustryRec> industries;
};

PresetMapOverlay _preset_overlay;
std::string _pending_preset_id;

uint16_t RdU16(const uint8_t *p)
{
	return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}

uint32_t RdU32(const uint8_t *p)
{
	return static_cast<uint32_t>(p[0]) |
	       (static_cast<uint32_t>(p[1]) << 8) |
	       (static_cast<uint32_t>(p[2]) << 16) |
	       (static_cast<uint32_t>(p[3]) << 24);
}

std::string ResolvePresetMapPath(const std::string &preset_id)
{
	std::string filename = preset_id + ".omap";
	std::vector<std::string> candidates = {
		"godot/data/maps/" + filename,
		"../godot/data/maps/" + filename,
		"data/maps/" + filename,
		"bin/maps/" + filename,
		"../bin/maps/" + filename,
		"maps/" + filename,
	};
	for (const std::string &path : candidates) {
		std::ifstream f(path, std::ios::binary);
		if (f.good()) return path;
	}
	/* Also check alongside OpenTTD's baseset search paths (for Godot staged data_dir/baseset/../maps/) */
	std::string found = FioFindFullPath(Subdirectory::Baseset, "../maps/" + filename);
	if (!found.empty()) return found;
	found = FioFindFullPath(Subdirectory::None, "maps/" + filename);
	if (!found.empty()) return found;
	found = FioFindFullPath(Subdirectory::None, "data/maps/" + filename);
	if (!found.empty()) return found;
	return {};
}

bool LoadOmapFile(const std::string &preset_id, OmapData &out, bool preview_only = false)
{
	out = OmapData{};
	std::string path = ResolvePresetMapPath(preset_id);
	if (path.empty()) return false;

	std::ifstream f(path, std::ios::binary | std::ios::ate);
	if (!f.good()) return false;
	std::streamsize fsize = f.tellg();
	if (fsize < static_cast<std::streamsize>(OMAP_HEADER_SIZE)) return false;
	f.seekg(0, std::ios::beg);
	std::vector<uint8_t> raw(static_cast<size_t>(fsize));
	if (!f.read(reinterpret_cast<char *>(raw.data()), fsize)) return false;

	const uint8_t *h = raw.data();
	if (h[0] != 'O' || h[1] != 'M' || h[2] != 'A' || h[3] != 'P') return false;
	uint16_t ver = RdU16(h + 4);
	if (ver != OMAP_VERSION) return false;
	out.width = RdU16(h + 8);
	out.height = RdU16(h + 10);
	out.default_year = RdU16(h + 12);
	out.camera_tx = RdU16(h + 14);
	out.camera_ty = RdU16(h + 16);
	uint16_t num_towns = RdU16(h + 18);
	uint16_t num_bridges = RdU16(h + 20);
	uint16_t num_landmarks = RdU16(h + 22);
	uint16_t num_industries = RdU16(h + 24);
	out.preview_w = RdU16(h + 26);
	out.preview_h = RdU16(h + 28);
	uint32_t raw_len = RdU32(h + 30);
	uint32_t comp_len = RdU32(h + 34);

	if (out.width < 64 || out.height < 64 || out.width > 2048 || out.height > 2048) return false;
	size_t preview_bytes = static_cast<size_t>(out.preview_w) * static_cast<size_t>(out.preview_h) * 3;
	if (OMAP_HEADER_SIZE + preview_bytes > raw.size()) return false;

	out.preview_rgb.resize(preview_bytes);
	std::copy_n(raw.data() + OMAP_HEADER_SIZE, preview_bytes, out.preview_rgb.data());
	if (preview_only) return true;

	size_t comp_off = OMAP_HEADER_SIZE + preview_bytes;
	if (comp_off + comp_len > raw.size()) return false;

	std::vector<uint8_t> payload(raw_len);
	uLongf dst_len = raw_len;
	int zret = uncompress(payload.data(), &dst_len, raw.data() + comp_off, comp_len);
	if (zret != Z_OK || dst_len != raw_len) return false;

	size_t n = static_cast<size_t>(out.width) * static_cast<size_t>(out.height);
	size_t dg_bytes = PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H;
	if (n * 6 + dg_bytes > payload.size()) return false;

	size_t pos = 0;
	auto pull = [&](uint8_t *dst, size_t cnt) {
		std::copy_n(payload.data() + pos, cnt, dst);
		pos += cnt;
	};
	out.tile_height.resize(n);   pull(out.tile_height.data(), n);
	out.terrain.resize(n);       pull(out.terrain.data(), n);
	out.road_bits.resize(n);     pull(out.road_bits.data(), n);
	out.arch_style.resize(n);    pull(out.arch_style.data(), n);
	out.arch_facing.resize(n);   pull(out.arch_facing.data(), n);
	out.building_hint.resize(n); pull(out.building_hint.data(), n);
	pull(out.district_grid, dg_bytes);

	out.towns.reserve(num_towns);
	for (uint16_t i = 0; i < num_towns; i++) {
		if (pos + 10 > payload.size()) return false;
		OmapTownRec rec;
		rec.tx = RdU16(payload.data() + pos);
		rec.ty = RdU16(payload.data() + pos + 2);
		rec.pop = RdU32(payload.data() + pos + 4);
		rec.is_city = payload[pos + 8];
		uint8_t nlen = payload[pos + 9];
		pos += 10;
		if (pos + nlen > payload.size()) return false;
		rec.name.assign(reinterpret_cast<const char *>(payload.data() + pos), nlen);
		pos += nlen;
		out.towns.push_back(std::move(rec));
	}

	out.bridges.reserve(num_bridges);
	for (uint16_t i = 0; i < num_bridges; i++) {
		if (pos + 10 > payload.size()) return false;
		OmapBridgeRec rec;
		rec.x0 = RdU16(payload.data() + pos);
		rec.y0 = RdU16(payload.data() + pos + 2);
		rec.x1 = RdU16(payload.data() + pos + 4);
		rec.y1 = RdU16(payload.data() + pos + 6);
		rec.axis = payload[pos + 8];
		rec.style = payload[pos + 9];
		pos += 10;
		out.bridges.push_back(rec);
	}

	out.landmarks.reserve(num_landmarks);
	for (uint16_t i = 0; i < num_landmarks; i++) {
		if (pos + 9 > payload.size()) return false;
		OmapLandmarkRec rec;
		rec.tx = RdU16(payload.data() + pos);
		rec.ty = RdU16(payload.data() + pos + 2);
		rec.w = payload[pos + 4];
		rec.h = payload[pos + 5];
		rec.landmark_id = payload[pos + 6];
		rec.facing = payload[pos + 7];
		rec.arch_style = payload[pos + 8];
		pos += 9;
		out.landmarks.push_back(rec);
	}

	out.industries.reserve(num_industries);
	for (uint16_t i = 0; i < num_industries; i++) {
		if (pos + 5 > payload.size()) return false;
		OmapIndustryRec rec;
		rec.tx = RdU16(payload.data() + pos);
		rec.ty = RdU16(payload.data() + pos + 2);
		rec.industry_type = payload[pos + 4];
		pos += 5;
		out.industries.push_back(rec);
	}
	return true;
}

uint8_t PresetNumericIdFromString(const std::string &id)
{
	if (id == "amsterdam_1024" || id == "amsterdam_512") return 1;
	return 0;
}

HouseID ChooseLandmarkBaseHouse(uint8_t w, uint8_t h, uint8_t lm_id)
{
	if (w == 2 && h == 2) {
		/* Temperate 2x2 HouseIDs: 0x14 (Stadium 1), 0x20 (Stadium 2), 0x28 (Shopping Mall) */
		if (lm_id == 10) return 0x20; // Johan Cruijff ArenA
		return 0x28;
	}
	if (w == 1 && h == 2) {
		/* Temperate 1x2 HouseID: 0x07 (Hotel) */
		return 0x07;
	}
	if (lm_id == 3) return 0x09;  // National Monument -> Statue
	if (lm_id == 7 || lm_id == 13 || lm_id == 56 || lm_id == 57) return 0x00; // A'DAM / Rembrandt / Mondriaan / Breitner Tower -> Tall office block
	if (lm_id == 20) return 0x19; // Zaanse Windmill -> Cottage
	return 0x1F; // Theatre / cultural landmark fallback (1x1)
}

HouseID ChooseUrbanHouseID(uint8_t hint, uint8_t arch_style, uint32_t rnd)
{
	switch (hint) {
		case BH_OLD_GABLE: {
			static constexpr HouseID kPool[] = { 0x06, 0x18, 0x19, 0x0E, 0x1D };
			return kPool[rnd % std::size(kPool)];
		}
		case BH_HIGH_OFF: {
			static constexpr HouseID kPool[] = { 0x00, 0x04, 0x11, 0x13, 0x1C, 0x24 };
			return kPool[rnd % std::size(kPool)];
		}
		case BH_COMMERCIAL: {
			static constexpr HouseID kPool[] = { 0x01, 0x0D, 0x0E, 0x1E, 0x1D };
			return kPool[rnd % std::size(kPool)];
		}
		case BH_MID_RES: {
			static constexpr HouseID kPool[] = { 0x02, 0x1B, 0x2C, 0x2D, 0x06 };
			return kPool[rnd % std::size(kPool)];
		}
		case BH_WAREHOUSE:
			return 0x12;
		case BH_LOW_RES:
		default: {
			if (arch_style == 6) return 0x19; // Zaan timber cottage
			static constexpr HouseID kPool[] = { 0x1A, 0x19, 0x06, 0x18 };
			return kPool[rnd % std::size(kPool)];
		}
	}
}

uint8_t ChooseHouseAgeYears(uint8_t arch_style, uint32_t rnd)
{
	switch (arch_style) {
		case 1: return static_cast<uint8_t>(65 + (rnd % 60)); // Historic Grachtengordel (Era 0)
		case 2: return static_cast<uint8_t>(45 + (rnd % 25)); // Amsterdam School 1920s-30s
		case 3: return static_cast<uint8_t>(55 + (rnd % 35)); // 19th-century Dutch Townhouse
		case 4: return static_cast<uint8_t>(rnd % 8);         // Modern Zuidas (Era 3)
		case 6: return static_cast<uint8_t>(70 + (rnd % 45)); // Historic Zaanstreek
		case 7: return static_cast<uint8_t>(90 + (rnd % 40)); // 17th-century Damrak Dancing Houses
		case 8: return static_cast<uint8_t>(60 + (rnd % 35)); // 19th-century Damrak Grand Boulevard
		case 9: return static_cast<uint8_t>(rnd % 8);         // Contemporary Overhoeks Waterfront
		default: return static_cast<uint8_t>(12 + (rnd % 30));
	}
}

uint32_t SimpleHash(uint32_t x, uint32_t y)
{
	uint32_t h = x * 374761393u + y * 668265263u;
	h = (h ^ (h >> 13)) * 1274126177u;
	return h ^ (h >> 16);
}

bool HasAdjacentLandCornerOk(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
	return x >= 2 && y >= 2 && x + 2 < w && y + 2 < h;
}

} // namespace

/* ============================================================================
 * PresetMapOverlay Implementation
 * ============================================================================ */

void PresetMapOverlay::Reset(uint32_t sx, uint32_t sy)
{
	this->preset_numeric_id = 0;
	this->size_x = sx;
	this->size_y = sy;
	std::fill_n(this->district_style, DISTRICT_GRID_W * DISTRICT_GRID_H, uint8_t{0});
	this->tiles.clear();
}

void PresetMapOverlay::SetActivePreset(uint8_t numeric_id, uint32_t sx, uint32_t sy)
{
	this->preset_numeric_id = numeric_id;
	this->size_x = sx;
	this->size_y = sy;
	this->tiles.assign(static_cast<size_t>(sx) * static_cast<size_t>(sy), PresetTileMeta{});
}

void PresetMapOverlay::SetDistrictGrid(const uint8_t *grid4096)
{
	if (grid4096 == nullptr) return;
	std::copy_n(grid4096, DISTRICT_GRID_W * DISTRICT_GRID_H, this->district_style);
}

void PresetMapOverlay::SetTileMeta(TileIndex tile, const PresetTileMeta &meta)
{
	if (!this->IsActive()) return;
	size_t idx = static_cast<size_t>(tile.base());
	if (idx < this->tiles.size()) {
		this->tiles[idx] = meta;
	}
}

PresetTileMeta PresetMapOverlay::GetRawTileMeta(TileIndex tile) const
{
	if (!this->IsActive()) return {};
	size_t idx = static_cast<size_t>(tile.base());
	if (idx >= this->tiles.size()) return {};
	return this->tiles[idx];
}

uint8_t PresetMapOverlay::ResolveDistrictStyle(uint32_t tx, uint32_t ty) const
{
	if (!this->IsActive()) return 0;
	uint32_t gx = std::min<uint32_t>(DISTRICT_GRID_W - 1, (tx * DISTRICT_GRID_W) / this->size_x);
	uint32_t gy = std::min<uint32_t>(DISTRICT_GRID_H - 1, (ty * DISTRICT_GRID_H) / this->size_y);
	return this->district_style[gy * DISTRICT_GRID_W + gx];
}

PresetTileMeta PresetMapOverlay::GetTileMeta(TileIndex tile) const
{
	if (!this->IsActive()) return {};
	size_t idx = static_cast<size_t>(tile.base());
	if (idx >= this->tiles.size()) return {};
	PresetTileMeta m = this->tiles[idx];
	if (m.arch_style == 0 && m.landmark_id == 0) {
		uint32_t tx = static_cast<uint32_t>(idx % this->size_x);
		uint32_t ty = static_cast<uint32_t>(idx / this->size_x);
		m.arch_style = this->ResolveDistrictStyle(tx, ty);
	}
	return m;
}

PresetMapOverlay &GetPresetMapOverlay()
{
	return _preset_overlay;
}

/* ============================================================================
 * Catalog & Preview API
 * ============================================================================ */

std::vector<PresetMapDescriptor> GetPresetMapCatalog()
{
	PresetMapDescriptor ams;
	ams.id = "amsterdam_1024";
	ams.name = "Amsterdam & Surroundings";
	ams.subtitle = "1024x1024 · Real OSM Streets & Canals";
	ams.description = "Explore Greater Amsterdam from Dam Square and the Grachtengordel to Haarlem, Zaandam, Purmerend, Almere, Amstelveen, and Schiphol — featuring 38 custom 3D landmarks, 18 real squares, Dutch canal houses, and space ready for rail, tram, metro, and airport lines.";
	ams.size_x = 1024;
	ams.size_y = 1024;
	ams.default_year = 1990;
	ams.numeric_id = 1;
	ams.available = !ResolvePresetMapPath(ams.id).empty();
	return { ams };
}

bool LoadPresetMapPreviewRGBA(const std::string &preset_id, int32_t &out_w, int32_t &out_h, std::vector<uint8_t> &rgba)
{
	OmapData data;
	if (!LoadOmapFile(preset_id, data, true)) return false;
	if (data.preview_w == 0 || data.preview_h == 0) return false;
	out_w = static_cast<int32_t>(data.preview_w);
	out_h = static_cast<int32_t>(data.preview_h);
	size_t n = static_cast<size_t>(data.preview_w) * static_cast<size_t>(data.preview_h);
	rgba.resize(n * 4);
	for (size_t i = 0; i < n; i++) {
		rgba[i * 4 + 0] = data.preview_rgb[i * 3 + 0];
		rgba[i * 4 + 1] = data.preview_rgb[i * 3 + 1];
		rgba[i * 4 + 2] = data.preview_rgb[i * 3 + 2];
		rgba[i * 4 + 3] = 255;
	}
	return true;
}

bool RequestPresetMapNewGame(const std::string &preset_id, int32_t start_year, int32_t industry_density)
{
	OmapData hdr;
	if (!LoadOmapFile(preset_id, hdr, true)) return false;
	auto dim_to_log2 = [](uint16_t dim) -> uint8_t {
		uint8_t l = 6;
		while ((1u << l) < dim && l < 12) l++;
		return l;
	};
	_pending_preset_id = preset_id;
	_settings_newgame.game_creation.landscape = LandscapeType::Temperate;
	_settings_newgame.game_creation.map_x = dim_to_log2(hdr.width);
	_settings_newgame.game_creation.map_y = dim_to_log2(hdr.height);
	_settings_newgame.game_creation.starting_year = TimerGameCalendar::Year{std::clamp(start_year, 1950, 2050)};
	_settings_newgame.construction.freeform_edges = true;
	_settings_newgame.difficulty.industry_density = static_cast<IndustryDensity>(std::clamp(industry_density, 0, 5));
	_settings_newgame.economy.town_layout = TownLayout::Original;
	return true;
}

bool HasPendingPresetMapNewGame()
{
	return !_pending_preset_id.empty();
}

void ClearPendingPresetMapNewGame()
{
	_pending_preset_id.clear();
}

std::string GetPendingPresetMapId()
{
	return _pending_preset_id;
}

/* ============================================================================
 * World Generator
 * ============================================================================ */

bool GeneratePresetWorld()
{
	std::string pid = _pending_preset_id;
	_pending_preset_id.clear();
	if (pid.empty()) return false;
	return GeneratePresetWorldById(pid);
}

bool GeneratePresetWorldById(const std::string &preset_id)
{
	OmapData omap;
	if (!LoadOmapFile(preset_id, omap, false)) return false;
	if (Map::SizeX() != omap.width || Map::SizeY() != omap.height) return false;

	const uint32_t W = omap.width;
	const uint32_t H = omap.height;

	PresetMapOverlay &ov = GetPresetMapOverlay();
	ov.SetActivePreset(PresetNumericIdFromString(preset_id), W, H);
	ov.SetDistrictGrid(omap.district_grid);

	/* 1. Terrain, heights & water */
	for (uint32_t y = 0; y < H; y++) {
		for (uint32_t x = 0; x < W; x++) {
			TileIndex tile = TileXY(x, y);
			if (x == 0 || y == 0 || x == W - 1 || y == H - 1) {
				SetTileHeight(tile, 0);
				MakeVoid(tile);
				continue;
			}
			size_t i = static_cast<size_t>(y) * W + x;
			uint8_t h = std::min<uint8_t>(omap.tile_height[i], 10);
			uint8_t t = omap.terrain[i];
			if (t == OT_SEA) {
				SetTileHeight(tile, 0);
				MakeSea(tile);
			} else if (t == OT_RIVER) {
				SetTileHeight(tile, std::max<uint8_t>(1, h));
				MakeRiver(tile, static_cast<uint8_t>(SimpleHash(x, y) & 0xFF));
			} else if (t == OT_CANAL) {
				SetTileHeight(tile, std::max<uint8_t>(1, h));
				MakeCanal(tile, OWNER_NONE, static_cast<uint8_t>(SimpleHash(x, y) & 0xFF));
			} else if (t == OT_TREES) {
				SetTileHeight(tile, std::max<uint8_t>(1, h));
				uint32_t r = SimpleHash(x, y);
				TreeType tt = static_cast<TreeType>(r % 8);
				uint cnt = 2 + (r & 1);
				MakeTree(tile, tt, cnt, TreeGrowthStage::Grown, TreeGround::Grass, 0);
			} else if (t == OT_FIELDS) {
				SetTileHeight(tile, std::max<uint8_t>(1, h));
				MakeClear(tile, ClearGround::Fields, static_cast<uint>(SimpleHash(x, y) % 5));
			} else if (t == OT_PLAZA) {
				SetTileHeight(tile, 1);
				MakeClear(tile, ClearGround::Grass, 3);
				uint8_t sq_id = omap.arch_style[i];
				uint8_t lm_code = (sq_id >= 1 && sq_id <= 16) ? static_cast<uint8_t>(32u + sq_id)
				                : ((sq_id >= 17 && sq_id <= 19) ? static_cast<uint8_t>(50u + sq_id)
				                : ((sq_id == 20) ? uint8_t{77}
				                : ((sq_id >= 21 && sq_id <= 26) ? static_cast<uint8_t>(79u + sq_id) : uint8_t{33})));
				PresetTileMeta pm{ 0, lm_code, static_cast<uint8_t>(omap.arch_facing[i] | 0x10U) };
				ov.SetTileMeta(tile, pm);
			} else {
				SetTileHeight(tile, std::max<uint8_t>(1, h));
				MakeClear(tile, ClearGround::Grass, 3);
			}
		}
	}

	/* Ensure smooth gentle dune corners without stepping adjacent roads/water illegally */
	for (uint32_t y = 1; y < H - 1; y++) {
		for (uint32_t x = 1; x < W - 1; x++) {
			size_t i = static_cast<size_t>(y) * W + x;
			if (omap.terrain[i] == OT_SEA) continue;
			if (omap.terrain[i] == OT_RIVER || omap.terrain[i] == OT_CANAL || (omap.road_bits[i] & 0x0F) != 0) {
				SetTileHeight(TileXY(x, y), 1);
			}
		}
	}

	/* 2. Create all 15 named Dutch towns (without random road/building sprawl) */
	std::vector<Town *> created_towns;
	created_towns.reserve(omap.towns.size());
	for (const auto &tr : omap.towns) {
		if (!HasAdjacentLandCornerOk(tr.tx, tr.ty, W, H)) continue;
		TileIndex tile = TileXY(tr.tx, tr.ty);
		Town *town = CreatePresetTown(tile, tr.name, tr.is_city != 0, TownLayout::Original);
		if (town != nullptr) {
			created_towns.push_back(town);
		}
	}

	auto find_nearest_town = [&](uint32_t x, uint32_t y) -> Town * {
		Town *best = nullptr;
		uint64_t best_d = UINT64_MAX;
		for (Town *t : created_towns) {
			int64_t dx = static_cast<int64_t>(x) - static_cast<int64_t>(TileX(t->xy));
			int64_t dy = static_cast<int64_t>(y) - static_cast<int64_t>(TileY(t->xy));
			uint64_t d = static_cast<uint64_t>(dx * dx + dy * dy);
			if (d < best_d) { best_d = d; best = t; }
		}
		return best;
	};

	/* 3. Place real OSM road network */
	for (uint32_t y = 2; y < H - 2; y++) {
		for (uint32_t x = 2; x < W - 2; x++) {
			size_t i = static_cast<size_t>(y) * W + x;
			uint8_t rb_raw = omap.road_bits[i];
			uint8_t bits = rb_raw & 0x0F;
			if (bits == 0) continue;
			TileIndex tile = TileXY(x, y);
			if (IsTileType(tile, TileType::Water)) continue;
			bool is_hw = (rb_raw & RB_FLAG_HIGHWAY) != 0;
			bool is_urb = (rb_raw & RB_FLAG_URBAN) != 0;
			bool is_tr = (rb_raw & RB_FLAG_TREES) != 0;
			Town *t = find_nearest_town(x, y);
			Owner own = (is_hw || t == nullptr) ? OWNER_NONE : OWNER_TOWN;
			TownID tid = (t != nullptr) ? t->index : TownID::Invalid();
			MakeRoadNormal(tile, RoadBits{bits}, ROADTYPE_ROAD, INVALID_ROADTYPE, tid, own, INVALID_OWNER);
			if (is_urb) {
				SetRoadside(tile, Roadside::StreetLights);
			} else if (is_tr) {
				SetRoadside(tile, Roadside::Trees);
			} else {
				SetRoadside(tile, Roadside::Grass);
			}
			if ((omap.arch_facing[i] & 0x20U) != 0) {
				PresetTileMeta pm{ omap.arch_style[i], 0, omap.arch_facing[i] };
				ov.SetTileMeta(tile, pm);
			}
		}
	}

	/* 4. Place valid canal & river road bridges (including Magere Brug!) */
	for (const auto &br : omap.bridges) {
		if (!HasAdjacentLandCornerOk(br.x0, br.y0, W, H) || !HasAdjacentLandCornerOk(br.x1, br.y1, W, H)) continue;
		TileIndex t0 = TileXY(br.x0, br.y0);
		TileIndex t1 = TileXY(br.x1, br.y1);
		if (IsTileType(t0, TileType::Water) || IsTileType(t1, TileType::Water)) continue;
		if (IsTileType(t0, TileType::TunnelBridge) || IsTileType(t1, TileType::TunnelBridge)) continue;

		/* Validate all middle tiles are pure flat water with no existing bridge above */
		int dx = (br.x1 > br.x0) ? 1 : ((br.x1 < br.x0) ? -1 : 0);
		int dy = (br.y1 > br.y0) ? 1 : ((br.y1 < br.y0) ? -1 : 0);
		if (std::abs(dx) + std::abs(dy) != 1) continue;
		bool mid_ok = true;
		for (int cx = static_cast<int>(br.x0) + dx, cy = static_cast<int>(br.y0) + dy;
		     cx != static_cast<int>(br.x1) || cy != static_cast<int>(br.y1);
		     cx += dx, cy += dy) {
			TileIndex tm = TileXY(cx, cy);
			if (!IsTileType(tm, TileType::Water) || IsBridgeAbove(tm)) {
				mid_ok = false;
				break;
			}
		}
		if (!mid_ok) continue;

		SetTileHeight(t0, 1);
		SetTileHeight(t1, 1);
		DiagDirection d0 = (dx == 1) ? DiagDirection::SW : ((dx == -1) ? DiagDirection::NE : ((dy == 1) ? DiagDirection::SE : DiagDirection::NW));
		Axis ax = DiagDirToAxis(d0);
		BridgeType btype = (br.style == 2) ? 4 : ((br.style == 1) ? 0 : 1);
		MakeRoadBridgeRamp(t0, OWNER_NONE, OWNER_NONE, INVALID_OWNER, btype, d0, ROADTYPE_ROAD, INVALID_ROADTYPE);
		MakeRoadBridgeRamp(t1, OWNER_NONE, OWNER_NONE, INVALID_OWNER, btype, ReverseDiagDir(d0), ROADTYPE_ROAD, INVALID_ROADTYPE);

		bool is_brick_br = (br.style != 1) && (
			(omap.arch_facing[static_cast<size_t>(br.y0) * W + br.x0] & 0x20U) != 0 ||
			(omap.arch_facing[static_cast<size_t>(br.y1) * W + br.x1] & 0x20U) != 0);
		for (int cx = static_cast<int>(br.x0) + dx, cy = static_cast<int>(br.y0) + dy;
		     cx != static_cast<int>(br.x1) || cy != static_cast<int>(br.y1);
		     cx += dx, cy += dy) {
			TileIndex tm = TileXY(cx, cy);
			SetBridgeMiddle(tm, ax);
			if (br.style == 1) {
				PresetTileMeta pm;
				pm.landmark_id = 21; // Godot3DLandmarkKind::MagereBrugMarker
				ov.SetTileMeta(tm, pm);
			} else if (is_brick_br) {
				PresetTileMeta pm{ 0, 0, 0x20U };
				ov.SetTileMeta(tm, pm);
			}
		}
		if (br.style == 1) {
			PresetTileMeta pm;
			pm.landmark_id = 21;
			ov.SetTileMeta(t0, pm);
			ov.SetTileMeta(t1, pm);
		} else if (is_brick_br) {
			PresetTileMeta pm{ 0, 0, 0x20U };
			ov.SetTileMeta(t0, pm);
			ov.SetTileMeta(t1, pm);
		}
	}

	/* 5. Place 20 iconic player-protected landmarks */
	for (const auto &lm : omap.landmarks) {
		if (lm.tx < 2 || lm.ty < 2 || lm.tx + lm.w >= W - 1 || lm.ty + lm.h >= H - 1) continue;
		Town *t = find_nearest_town(lm.tx, lm.ty);
		if (t == nullptr) continue;

		/* Verify clear dry footprint */
		bool ok = true;
		for (uint8_t oy = 0; oy < lm.h; oy++) {
			for (uint8_t ox = 0; ox < lm.w; ox++) {
				TileIndex qt = TileXY(lm.tx + ox, lm.ty + oy);
				if (IsTileType(qt, TileType::Water) || IsTileType(qt, TileType::TunnelBridge) || IsTileType(qt, TileType::House)) {
					ok = false;
					break;
				}
			}
			if (!ok) break;
		}
		if (!ok) continue;

		TileIndex north = TileXY(lm.tx, lm.ty);
		for (uint8_t oy = 0; oy < lm.h; oy++) {
			for (uint8_t ox = 0; ox < lm.w; ox++) {
				SetTileHeight(TileXY(lm.tx + ox, lm.ty + oy), 1);
			}
		}

		bool is_modern_lm = (lm.landmark_id == 7 || lm.landmark_id == 8 || lm.landmark_id == 9 ||
		                     lm.landmark_id == 10 || lm.landmark_id == 18 ||
		                     (lm.landmark_id >= 49 && lm.landmark_id <= 57) ||
		                     lm.landmark_id == 62 || lm.landmark_id == 65 || lm.landmark_id == 66 ||
		                     (lm.landmark_id >= 70 && lm.landmark_id <= 75) ||
		                     lm.landmark_id == 90 || (lm.landmark_id >= 93 && lm.landmark_id <= 98) ||
		                     lm.landmark_id == 145 || lm.landmark_id == 148 || lm.landmark_id == 149 ||
		                     lm.landmark_id == 161 || lm.landmark_id == 162 || lm.landmark_id == 164 || lm.landmark_id == 165 ||
		                     (lm.landmark_id >= 174 && lm.landmark_id <= 177) ||
		                     (lm.landmark_id >= 180 && lm.landmark_id <= 189) ||
		                     (lm.landmark_id >= 191 && lm.landmark_id <= 195) ||
		                     (lm.landmark_id >= 198 && lm.landmark_id <= 205) ||
		                     (lm.landmark_id >= 210 && lm.landmark_id <= 217) ||
		                     (lm.landmark_id >= 220 && lm.landmark_id <= 225));
		uint8_t age_y = is_modern_lm ? 5 : 85;
		bool placed = false;
		if ((lm.w == 2 && lm.h == 2) || (lm.w == 1 && lm.h == 2) || (lm.w == 1 && lm.h == 1)) {
			HouseID hid = ChooseLandmarkBaseHouse(lm.w, lm.h, lm.landmark_id);
			placed = PlacePresetHouse(t, north, hid, static_cast<uint8_t>(SimpleHash(lm.tx, lm.ty) & 0xFF), age_y, true);
			if (placed) {
				for (uint8_t oy = 0; oy < lm.h; oy++) {
					for (uint8_t ox = 0; ox < lm.w; ox++) {
						uint8_t sub_flag = (ox == 0 && oy == 0) ? 0x80 : 0xC0;
						PresetTileMeta pm{ lm.arch_style, lm.landmark_id, static_cast<uint8_t>((lm.facing & 3) | sub_flag) };
						ov.SetTileMeta(TileXY(lm.tx + ox, lm.ty + oy), pm);
					}
				}
			}
		} else {
			/* Generalized multi-tile footprint (e.g. 2x1 landmarks & monumental 6x2 Amsterdam Centraal Station):
			 * place protected 1x1 houses across the footprint and mark secondary subtiles with bit 6 (0xC0). */
			HouseID sub_hid = is_modern_lm ? 0x00 : 0x1F;
			placed = true;
			for (uint8_t oy = 0; oy < lm.h; oy++) {
				for (uint8_t ox = 0; ox < lm.w; ox++) {
					TileIndex st = TileXY(lm.tx + ox, lm.ty + oy);
					if (!PlacePresetHouse(t, st, sub_hid, static_cast<uint8_t>(SimpleHash(lm.tx + ox, lm.ty + oy) & 0xFF), age_y, true)) {
						placed = false;
					} else {
						uint8_t sub_flag = (ox == 0 && oy == 0) ? 0x80 : 0xC0;
						PresetTileMeta pm{ lm.arch_style, lm.landmark_id, static_cast<uint8_t>((lm.facing & 3) | sub_flag) };
						ov.SetTileMeta(st, pm);
					}
				}
			}
		}
	}

	/* 6. Populate Dutch urban houses along streets & canals */
	for (uint32_t y = 2; y < H - 2; y++) {
		for (uint32_t x = 2; x < W - 2; x++) {
			size_t i = static_cast<size_t>(y) * W + x;
			uint8_t hint = omap.building_hint[i];
			if (hint == 0 || omap.terrain[i] == OT_PLAZA) continue;
			TileIndex tile = TileXY(x, y);
			if (!IsTileType(tile, TileType::Clear)) continue;
			Town *t = find_nearest_town(x, y);
			if (t == nullptr) continue;

			uint32_t r = SimpleHash(x, y);
			uint8_t style = omap.arch_style[i];
			HouseID hid = ChooseUrbanHouseID(hint, style, r);
			uint8_t age_y = ChooseHouseAgeYears(style, r >> 8);
			if (PlacePresetHouse(t, tile, hid, static_cast<uint8_t>(r & 0xFF), age_y, false)) {
				PresetTileMeta pm{ style, 0, omap.arch_facing[i] };
				ov.SetTileMeta(tile, pm);
			}
		}
	}

	/* 7. Place regional Dutch industries (scaled modestly by industry_density) */
	if (_settings_game.difficulty.industry_density != IndustryDensity::FundedOnly) {
		for (const auto &ir : omap.industries) {
			if (!HasAdjacentLandCornerOk(ir.tx, ir.ty, W, H)) continue;
			PlacePresetIndustry(TileXY(ir.tx, ir.ty), static_cast<IndustryType>(ir.industry_type));
		}
	}

	/* 7b. Place clean OWNER_NONE neighborhood signs across Greater Amsterdam */
	if (W == 1024 && H == 1024) {
		struct NeighborhoodSign {
			const char *name;
			uint32_t tx;
			uint32_t ty;
		};
		static constexpr NeighborhoodSign kNeighborhoods[] = {
			{ "De Wallen",             538, 508 },
			{ "Grachtengordel",        474, 552 },
			{ "Jordaan",               448, 491 },
			{ "De Negen Straatjes",    467, 541 },
			{ "De Pijp",               519, 654 },
			{ "Oud-Zuid",              432, 646 },
			{ "Oud-West",              388, 563 },
			{ "Plantage",              615, 565 },
			{ "Zuidas",                442, 731 },
			{ "Amsterdam-Noord",       563, 412 },
			{ "Rivierenbuurt",         549, 699 },
			{ "Indische Buurt",        694, 577 },
			{ "Oostelijk Havengebied", 708, 503 },
			{ "Houthavens",            477, 364 },
			{ "Spaarndammerbuurt",     428, 395 },
		};
		for (const auto &nb : kNeighborhoods) {
			if (!Sign::CanAllocateItem()) break;
			int sx = static_cast<int>(nb.tx * TILE_SIZE + 8);
			int sy = static_cast<int>(nb.ty * TILE_SIZE + 8);
			Sign *si = Sign::Create(OWNER_NONE, sx, sy, GetSlopePixelZ(sx, sy), nb.name);
			si->UpdateVirtCoord();
		}
	}

	/* 8. Update town caches, count land tiles & focus camera on Dam Square / Canal Ring */
	for (Town *t : created_towns) {
		UpdateTownRadius(t);
		UpdateTownMaxPass(t);
		t->UpdateVirtCoord();
	}
	Map::CountLandTiles();

	TileIndex cam_tile = TileXY(std::min<uint32_t>(W - 2, omap.camera_tx), std::min<uint32_t>(H - 2, omap.camera_ty));
	ScrollMainWindowToTile(cam_tile, true);
#ifdef WITH_GODOT
	Godot3DNotifyCameraJumpTo(static_cast<int32_t>(TileX(cam_tile) * TILE_SIZE + 8), static_cast<int32_t>(TileY(cam_tile) * TILE_SIZE + 8), -1);
	Godot3DNotifyMapChanged();
#endif
	return true;
}
