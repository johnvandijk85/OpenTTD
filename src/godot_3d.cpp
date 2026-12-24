/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_3d.cpp World state extraction and 3D picking bridge for Godot 3D renderer. */

#include "stdafx.h"
#include "godot_3d_bridge.h"
#include "godot_bridge.h"
#include "blitter/factory.hpp"
#include "bridge_map.h"
#include "cargotype.h"
#include "clear_map.h"
#include "company_base.h"
#include "company_func.h"
#include "company_gui.h"
#include "command_func.h"
#include "core/backup_type.hpp"
#include "core/utf8.hpp"
#include "direction_func.h"
#include "dropdown_func.h"
#include "error.h"
#include "fios.h"
#include "genworld.h"
#include "gfx_func.h"
#include "goal_base.h"
#include "gui.h"
#include "help_gui.h"
#include "highscore.h"
#include "industry.h"
#include "industry_map.h"
#include "landscape.h"
#include "map_func.h"
#include "metro.h"
#include "network/network.h"
#include "network/network_content.h"
#include "network/network_gui.h"
#include "news_func.h"
#include "news_gui.h"
#include "object_base.h"
#include "object_map.h"
#include "openttd.h"
#include "palette_func.h"
#include "preset_map.h"
#include "rail_gui.h"
#include "rail_map.h"
#include "rev.h"
#include "road.h"
#include "road_cmd.h"
#include "road_func.h"
#include "road_gui.h"
#include "road_map.h"
#include "saveload/saveload_func.h"
#include "settings_type.h"
#include "signs_base.h"
#include "station_base.h"
#include "station_map.h"
#include "statusbar_gui.h"
#include "story_base.h"
#include "strings_func.h"
#include "texteff.hpp"
#include "tile_map.h"
#include "tilearea_spiral.h"
#include "tilehighlight_func.h"
#include "transparency.h"
#include "timer/timer_game_calendar.h"
#include "timer/timer_game_tick.h"
#include "town.h"
#include "town_cmd.h"
#include "town_map.h"
#include "tree_map.h"
#include "tunnel_map.h"
#include "tunnelbridge_map.h"
#include "vehicle_base.h"
#include "waypoint_base.h"
#include "train.h"
#include "roadveh.h"
#include "ship.h"
#include "aircraft.h"
#include "engine_base.h"
#include "engine_func.h"
#include "effectvehicle_base.h"
#include "vehicle_cmd.h"
#include "vehicle_gui.h"
#include "video/godot_v.h"
#include "viewport_func.h"
#include "viewport_type.h"
#include "water_map.h"
#include "window_func.h"
#include "window_gui.h"
#include "zoom_func.h"

#include "table/control_codes.h"
#include "table/strings.h"
#include "widgets/toolbar_widget.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <unordered_map>

#include "safeguards.h"

namespace {

std::atomic<bool> _godot_3d_enabled{true};
std::atomic<bool> _godot_modern_menu_enabled{true};
std::atomic<float> _godot_ui_scale{1.0f};
std::atomic<uint32_t> _godot_3d_map_generation{1};
std::atomic<bool> _godot_3d_camera_jump_pending{false};
std::atomic<bool> _godot_3d_jump_has_exact_pos{false};
std::atomic<int32_t> _godot_3d_jump_world_x{0};
std::atomic<int32_t> _godot_3d_jump_world_y{0};
std::atomic<int32_t> _godot_3d_jump_world_z{-1};
std::atomic<int32_t> _godot_3d_zoom_steps{0};
std::atomic<float> _godot_3d_cam_yaw_deg{45.0f};

struct Godot3DPickState {
	std::mutex mutex;
	bool valid = false;
	int32_t tx = 0;
	int32_t ty = 0;
	int32_t world_x = 0;
	int32_t world_y = 0;
	int32_t vehicle_id = -1;
	bool label_valid = false;
	Godot3DLabelData::Kind label_kind = Godot3DLabelData::Kind::Town;
	int32_t label_id = -1;
} _pick_state;

struct Godot3DSubViewportTable {
	std::mutex mutex;
	std::array<const void *, GODOT_3D_MAX_SUBVIEWPORTS> slots{};
} _subvp_table;

inline uint64_t Fnv1aMix(uint64_t hash, uint64_t value)
{
	hash ^= value;
	hash *= 1099511628211ULL;
	return hash;
}

uint32_t GetOwnerColorRGB(Owner owner)
{
	if (owner < MAX_COMPANIES && Company::IsValidID(owner)) {
		const Company *c = Company::Get(owner);
		PixelColour pc = GetColourGradient(c->colour, Shade::Normal);
		Colour col = _cur_palette.palette[pc.p];
		return (static_cast<uint32_t>(col.r) << 16) | (static_cast<uint32_t>(col.g) << 8) | static_cast<uint32_t>(col.b);
	}
	if (owner == OWNER_TOWN) return 0xC4B89Eu;
	return 0x8C949Eu;
}

uint8_t MapRailTypeIndex(RailType rt)
{
	switch (rt) {
		case RAILTYPE_ELECTRIC: return 1;
		case RAILTYPE_MONO: return 2;
		case RAILTYPE_MAGLEV: return 3;
		default: return 0;
	}
}

uint8_t ExtractClearGroundKind(Tile t)
{
	ClearGround cg = GetClearGround(t);
	if (IsSnowTile(t)) return 4;
	switch (cg) {
		case ClearGround::Rough: return 1;
		case ClearGround::Rocks: return 2;
		case ClearGround::Fields: return 3;
		case ClearGround::Desert: return 5;
		case ClearGround::Grass:
		default: return 0;
	}
}

uint8_t CanonicalizeIndustryGfx(IndustryGfx gfx)
{
	switch (gfx) {
		case GFX_COAL_MINE_TOWER_ANIMATED: return static_cast<uint8_t>(GFX_COAL_MINE_TOWER_NOT_ANIMATED);
		case 17: return 16; // Forest chopping -> static forest
		case GFX_OILWELL_ANIMATED_1:
		case GFX_OILWELL_ANIMATED_2:
		case GFX_OILWELL_ANIMATED_3: return static_cast<uint8_t>(GFX_OILWELL_NOT_ANIMATED);
		case GFX_COPPER_MINE_TOWER_ANIMATED: return static_cast<uint8_t>(GFX_COPPER_MINE_TOWER_NOT_ANIMATED);
		case GFX_GOLD_MINE_TOWER_ANIMATED: return static_cast<uint8_t>(GFX_GOLD_MINE_TOWER_NOT_ANIMATED);
		case 130: return 129; // Cotton candy chopping
		case 136: return 135; // Battery reaping
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_2:
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_3:
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_4:
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_5:
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_6:
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_7:
		case GFX_PLASTIC_FOUNTAIN_ANIMATED_8: return static_cast<uint8_t>(GFX_PLASTIC_FOUNTAIN_ANIMATED_1);
		default:
			return static_cast<uint8_t>(std::min<IndustryGfx>(gfx, 255));
	}
}

Godot3DHouseKind ClassifyHouseKind(HouseID north_hid)
{
	const HouseSpec *hs = HouseSpec::Get(north_hid);
	if (hs->building_flags.Test(BuildingFlag::IsStadium)) return Godot3DHouseKind::Stadium;
	if (hs->building_flags.Test(BuildingFlag::IsChurch)) return Godot3DHouseKind::Church;

	HouseID hid = north_hid;
	if (hid >= NEW_HOUSE_OFFSET && hs->grf_prop.subst_id != INVALID_HOUSE_ID) {
		hid = hs->grf_prop.subst_id;
	}

	switch (hid) {
		case 0x14: case 0x20: return Godot3DHouseKind::Stadium;
		case 0x03: case 0x3C: case 0x3D: case 0x53: case 0x5B: return Godot3DHouseKind::Church;
		case 0x28: return Godot3DHouseKind::ShoppingMall;
		case 0x07: case 0x42: case 0x44: return Godot3DHouseKind::Hotel;
		case 0x27: return Godot3DHouseKind::Cinema;
		case 0x1F: return Godot3DHouseKind::Theatre;
		case 0x12: return Godot3DHouseKind::Warehouse;
		case 0x09: case 0x6B: return Godot3DHouseKind::Statue;
		case 0x0A: return Godot3DHouseKind::Fountain;
		case 0x0B: case 0x0C: return Godot3DHouseKind::Park;
		case 0x00: case 0x04: case 0x05: case 0x1C:
		case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37:
		case 0x48: case 0x49: case 0x5A: case 0x62: case 0x65: case 0x6A:
			return Godot3DHouseKind::OfficeTall;
		case 0x4A: case 0x4C: case 0x57:
			return Godot3DHouseKind::OfficeWide;
		case 0x01: case 0x0D: case 0x11: case 0x13: case 0x24:
			return Godot3DHouseKind::OfficeMedium;
		case 0x0E: case 0x0F: case 0x10: case 0x1D: case 0x1E:
		case 0x3A: case 0x3B: case 0x40: case 0x41: case 0x46: case 0x47:
		case 0x68: case 0x69:
			return Godot3DHouseKind::ShopsAndOffices;
		case 0x02: case 0x1B: case 0x2C: case 0x2D: case 0x52: case 0x55: case 0x56: case 0x59:
			return Godot3DHouseKind::Flats;
		case 0x06: return Godot3DHouseKind::TownHouse;
		case 0x18: case 0x19: return Godot3DHouseKind::OldHouse;
		case 0x66: case 0x67: case 0x6C: case 0x6D: return Godot3DHouseKind::ToylandSpecial;
		case 0x1A: case 0x25: case 0x26: case 0x2E: case 0x2F: case 0x30: case 0x31:
		case 0x38: case 0x39: case 0x3E: case 0x3F: case 0x4E: case 0x4F: case 0x50:
		case 0x51: case 0x54: case 0x5C: case 0x5D: case 0x5E: case 0x5F: case 0x60:
		case 0x61: case 0x63:
			return Godot3DHouseKind::SuburbanHouse;
		default:
			break;
	}

	if (hs->building_flags.Test(BuildingFlag::Size2x2)) return Godot3DHouseKind::ShoppingMall;
	if (hs->building_flags.Test(BuildingFlag::Size1x2)) return Godot3DHouseKind::Hotel;
	if (hs->building_flags.Test(BuildingFlag::Size2x1)) return Godot3DHouseKind::OfficeWide;
	if (hs->population >= 150) return Godot3DHouseKind::OfficeTall;
	if (hs->population >= 80) return Godot3DHouseKind::OfficeMedium;
	if (hs->population >= 35) return Godot3DHouseKind::Flats;
	return Godot3DHouseKind::SuburbanHouse;
}

uint8_t ComputeHouseEra(Tile north_tile, const HouseSpec *hs)
{
	int age = GetHouseAge(north_tile).base();
	int min_y = (hs != nullptr) ? hs->min_year.base() : 0;
	int max_y = (hs != nullptr) ? hs->max_year.base() : 5000;
	int built_year = ComputeHouseBuiltYear(age, TimerGameCalendar::year.base(), min_y, max_y);
	if (built_year < HISTORIC_HOUSE_CUTOFF_YEAR) return 0;
	if (built_year < 1975) return 1;
	if (built_year < 2000) return 2;
	return 3;
}

Tile ResolveHouseNorthTile(Tile tile, HouseID &north_hid)
{
	north_hid = GetHouseType(tile);
	TileIndexDiff off = GetHouseNorthPart(north_hid);
	if (off == 0) return tile;
	TileIndex nt = static_cast<TileIndex>(tile) + off;
	if (!IsValidTile(nt) || !IsTileType(nt, TileType::House)) {
		north_hid = GetHouseType(tile);
		return tile;
	}
	return Tile(nt);
}

void PopulateTileData(uint32_t tx, uint32_t ty, Godot3DTileData &out)
{
	out = Godot3DTileData{};

	uint32_t sx = Map::SizeX();
	uint32_t sy = Map::SizeY();
	if (sx == 0 || sy == 0 || tx >= sx || ty >= sy) {
		out.tile_class = Godot3DTileClass::Void;
		return;
	}

	TileIndex tile = TileXY(tx, ty);
	out.corner_n = static_cast<uint8_t>(std::min<uint>(TileHeight(tile), 255));
	out.corner_w = (tx + 1 < sx) ? static_cast<uint8_t>(std::min<uint>(TileHeight(TileXY(tx + 1, ty)), 255)) : out.corner_n;
	out.corner_e = (ty + 1 < sy) ? static_cast<uint8_t>(std::min<uint>(TileHeight(TileXY(tx, ty + 1)), 255)) : out.corner_n;
	out.corner_s = (tx + 1 < sx && ty + 1 < sy) ? static_cast<uint8_t>(std::min<uint>(TileHeight(TileXY(tx + 1, ty + 1)), 255)) : out.corner_n;

	out.f_n = out.corner_n;
	out.f_w = out.corner_w;
	out.f_e = out.corner_e;
	out.f_s = out.corner_s;
	out.foundation_type = 0;

	if (IsTileType(tile, TileType::Void)) {
		out.tile_class = Godot3DTileClass::Void;
		return;
	}

	auto [f_slope, f_base_z] = GetFoundationSlope(tile);
	if (!IsTileType(tile, TileType::Clear) && !IsTileType(tile, TileType::Trees) && !IsTileType(tile, TileType::Water)) {
		Slope base_slope = RemoveHalftileSlope(f_slope);
		int fn_z = f_base_z + GetSlopeZInCorner(base_slope, Corner::N);
		int fw_z = f_base_z + GetSlopeZInCorner(base_slope, Corner::W);
		int fe_z = f_base_z + GetSlopeZInCorner(base_slope, Corner::E);
		int fs_z = f_base_z + GetSlopeZInCorner(base_slope, Corner::S);
		if (IsHalftileSlope(f_slope)) {
			Corner opp = OppositeCorner(GetHalftileSlopeCorner(f_slope));
			int top_z = f_base_z + GetSlopeMaxZ(base_slope);
			if (opp != Corner::N) fn_z = std::max(fn_z, top_z);
			if (opp != Corner::W) fw_z = std::max(fw_z, top_z);
			if (opp != Corner::E) fe_z = std::max(fe_z, top_z);
			if (opp != Corner::S) fs_z = std::max(fs_z, top_z);
		}
		uint8_t fn = static_cast<uint8_t>(std::clamp(fn_z, 0, 255));
		uint8_t fw = static_cast<uint8_t>(std::clamp(fw_z, 0, 255));
		uint8_t fe = static_cast<uint8_t>(std::clamp(fe_z, 0, 255));
		uint8_t fs = static_cast<uint8_t>(std::clamp(fs_z, 0, 255));
		if (fn != out.corner_n || fw != out.corner_w || fe != out.corner_e || fs != out.corner_s) {
			out.foundation_type = (f_slope == SLOPE_FLAT) ? 1 : 2;
			out.f_n = fn;
			out.f_w = fw;
			out.f_e = fe;
			out.f_s = fs;
		}
	}

	TileType tt_tile = GetTileType(tile);
	if (tt_tile == TileType::Railway || tt_tile == TileType::Road || tt_tile == TileType::Station ||
	    tt_tile == TileType::TunnelBridge || tt_tile == TileType::Water || tt_tile == TileType::Object) {
		out.owner_rgb = GetOwnerColorRGB(GetTileOwner(tile));
	} else if (tt_tile == TileType::House) {
		out.owner_rgb = GetOwnerColorRGB(OWNER_TOWN);
	} else {
		out.owner_rgb = 0x8C949Eu;
	}

	if (IsBridgeAbove(tile)) {
		out.bridge_above = true;
		out.bridge_above_axis = static_cast<uint8_t>(GetBridgeAxis(tile));
		TileIndex end = GetNorthernBridgeEnd(tile);
		if (end < Map::Size() && IsBridgeTile(end)) {
			out.bridge_above_height = static_cast<uint8_t>(std::min<int>(GetBridgeHeight(end), 255));
			out.bridge_above_type = static_cast<uint8_t>(GetBridgeType(end));
			TransportType btt = GetTunnelBridgeTransportType(end);
			out.bridge_above_transport = (btt == TransportType::Rail) ? 0 : (btt == TransportType::Road ? 1 : 2);
			if (btt == TransportType::Rail) {
				out.bridge_above_rail_type = MapRailTypeIndex(GetRailType(end));
			} else if (btt == TransportType::Road) {
				out.bridge_above_has_road = HasRoadTypeRoad(end);
				out.bridge_above_has_tram = HasRoadTypeTram(end);
			}
		}
	}

	switch (GetTileType(tile)) {
		case TileType::Clear:
			out.tile_class = Godot3DTileClass::Clear;
			out.ground_kind = ExtractClearGroundKind(tile);
			if (IsClearGround(tile, ClearGround::Fields)) {
				out.ground_density = static_cast<uint8_t>(GetFieldType(tile) & 0x0F);
			} else {
				out.ground_density = static_cast<uint8_t>(GetClearDensity(tile) & 0x03);
			}
			break;

		case TileType::Water: {
			WaterTileType wtt = GetWaterTileType(tile);
			out.water_class = HasTileWaterClass(tile) ? static_cast<uint8_t>(GetWaterClass(tile)) : 0;
			if (wtt == WaterTileType::Coast || wtt == WaterTileType::CoastRocks) {
				out.tile_class = Godot3DTileClass::Coast;
				out.water_kind = 1;
				out.ground_kind = (wtt == WaterTileType::CoastRocks) ? 2 : 0;
			} else if (wtt == WaterTileType::Lock) {
				out.tile_class = Godot3DTileClass::Water;
				out.water_kind = 2;
				out.dir = static_cast<uint8_t>(GetLockDirection(tile));
				out.lock_part = static_cast<uint8_t>(GetLockPart(tile));
			} else if (wtt == WaterTileType::Depot) {
				out.tile_class = Godot3DTileClass::Depot;
				out.water_kind = 3;
				out.dir = static_cast<uint8_t>(GetShipDepotDirection(tile));
			} else {
				out.tile_class = Godot3DTileClass::Water;
				out.water_kind = 0;
			}
			break;
		}

		case TileType::Railway: {
			out.rail_type = MapRailTypeIndex(GetRailType(tile));
			if (IsRailDepot(tile)) {
				out.tile_class = Godot3DTileClass::Depot;
				out.dir = static_cast<uint8_t>(GetRailDepotDirection(tile));
				out.variant = 0;
			} else {
				out.tile_class = Godot3DTileClass::Rail;
				out.rail_bits = GetTrackBits(tile).base();
				if (HasSignals(tile)) {
					uint pres = GetPresentSignals(tile);
					uint states = GetSignalStates(tile);
					for (Track tr : GetTrackBits(tile)) {
						uint8_t mask = SignalOnTrack(tr);
						if ((pres & mask) != 0) {
							out.signal_mask |= static_cast<uint8_t>(1U << to_underlying(tr));
							if (((pres & mask) & (~states)) != 0) {
								out.signal_red_mask |= static_cast<uint8_t>(1U << to_underlying(tr));
							}
						}
					}
				}
			}
			break;
		}

		case TileType::Road:
			if (IsRoadDepot(tile)) {
				out.tile_class = Godot3DTileClass::Depot;
				out.dir = static_cast<uint8_t>(GetRoadDepotDirection(tile));
				out.variant = 1;
				out.has_road = HasRoadTypeRoad(tile);
				out.has_tram = HasRoadTypeTram(tile);
			} else if (IsLevelCrossing(tile)) {
				out.tile_class = Godot3DTileClass::RoadRailCrossing;
				Axis road_axis = GetCrossingRoadAxis(tile);
				out.dir = static_cast<uint8_t>(road_axis);
				out.road_bits = GetCrossingRoadBits(tile).base();
				out.rail_bits = static_cast<uint8_t>(1U << to_underlying(GetCrossingRailTrack(tile)));
				out.rail_type = MapRailTypeIndex(GetRailType(tile));
				out.has_road = HasRoadTypeRoad(tile);
				out.has_tram = HasRoadTypeTram(tile);
				if (out.has_tram) out.tram_bits = out.road_bits;
				out.variant = IsCrossingBarred(tile) ? 1 : 0;
			} else {
				out.tile_class = Godot3DTileClass::Road;
				out.has_road = HasRoadTypeRoad(tile);
				out.has_tram = HasRoadTypeTram(tile);
				out.road_bits = out.has_road ? GetRoadBits(tile, RoadTramType::Road).base() : 0;
				out.tram_bits = out.has_tram ? GetRoadBits(tile, RoadTramType::Tram).base() : 0;
				out.roadside = static_cast<uint8_t>(GetRoadside(tile));
			}
			break;

		case TileType::Station: {
			out.tile_class = Godot3DTileClass::Station;
			StationType st_type = GetStationType(tile);
			out.extra_id = static_cast<uint16_t>(GetStationIndex(tile).base());
			out.variant = GetStationGfx(tile);
			switch (st_type) {
				case StationType::Rail:
					out.station_kind = Godot3DStationKind::Rail;
					out.dir = static_cast<uint8_t>(GetRailStationAxis(tile));
					out.rail_type = MapRailTypeIndex(GetRailType(tile));
					out.rail_bits = static_cast<uint8_t>(1U << to_underlying(AxisToTrack(GetRailStationAxis(tile))));
					break;
				case StationType::RailWaypoint:
					out.station_kind = Godot3DStationKind::RailWaypoint;
					out.dir = static_cast<uint8_t>(GetRailStationAxis(tile));
					out.rail_type = MapRailTypeIndex(GetRailType(tile));
					out.rail_bits = static_cast<uint8_t>(1U << to_underlying(AxisToTrack(GetRailStationAxis(tile))));
					break;
				case StationType::Airport:
					out.station_kind = Godot3DStationKind::Airport;
					out.variant = static_cast<uint8_t>(std::min<uint>(GetAirportGfx(tile), 255));
					out.dir = IsHangarTile(tile) ? 1 : 0;
					break;
				case StationType::Truck:
				case StationType::Bus:
				case StationType::RoadWaypoint:
					out.station_kind = (st_type == StationType::Truck) ? Godot3DStationKind::Truck :
					                   (st_type == StationType::Bus ? Godot3DStationKind::Bus : Godot3DStationKind::RoadWaypoint);
					out.has_road = HasRoadTypeRoad(tile);
					out.has_tram = HasRoadTypeTram(tile);
					if (IsDriveThroughStopTile(tile)) {
						Axis ax = GetDriveThroughStopAxis(tile);
						RoadBits rb = AxisToRoadBits(ax);
						out.variant = 1;
						out.dir = static_cast<uint8_t>(ax);
						out.road_bits = out.has_road ? rb.base() : 0;
						out.tram_bits = out.has_tram ? rb.base() : 0;
					} else {
						DiagDirection dd = GetBayRoadStopDir(tile);
						RoadBits rb = DiagDirToRoadBits(dd);
						out.variant = 0;
						out.dir = static_cast<uint8_t>(dd);
						out.road_bits = out.has_road ? rb.base() : 0;
						out.tram_bits = out.has_tram ? rb.base() : 0;
					}
					break;
				case StationType::Dock:
					out.station_kind = Godot3DStationKind::Dock;
					out.water_class = static_cast<uint8_t>(GetWaterClass(tile));
					out.dir = GetStationGfx(tile) & 0x07;
					break;
				case StationType::Buoy:
					out.station_kind = Godot3DStationKind::Buoy;
					out.water_class = static_cast<uint8_t>(GetWaterClass(tile));
					break;
				case StationType::Oilrig:
				case StationType::End:
					break;
			}
			break;
		}

		case TileType::TunnelBridge: {
			TransportType tt = GetTunnelBridgeTransportType(tile);
			out.dir = static_cast<uint8_t>(GetTunnelBridgeDirection(tile));
			out.variant = (tt == TransportType::Rail) ? 0 : (tt == TransportType::Road ? 1 : 2);
			if (tt == TransportType::Rail) {
				out.rail_type = MapRailTypeIndex(GetRailType(tile));
			} else if (tt == TransportType::Road) {
				out.has_road = HasRoadTypeRoad(tile);
				out.has_tram = HasRoadTypeTram(tile);
			}
			if (IsBridge(tile)) {
				out.tile_class = Godot3DTileClass::BridgeRamp;
				out.is_bridge_ramp = true;
				out.bridge_above_type = static_cast<uint8_t>(GetBridgeType(tile));
				out.bridge_above_height = static_cast<uint8_t>(std::min<int>(GetBridgeHeight(tile), 255));
			} else {
				out.tile_class = Godot3DTileClass::Tunnel;
				out.is_tunnel = true;
			}
			if (HasTunnelBridgeSnowOrDesert(tile)) {
				out.ground_kind = (_settings_game.game_creation.landscape == LandscapeType::Tropic) ? 5 : 4;
			}
			break;
		}

		case TileType::House: {
			out.tile_class = Godot3DTileClass::House;
			HouseID north_hid = 0;
			Tile north_tile = ResolveHouseNorthTile(tile, north_hid);
			int dx = static_cast<int>(TileX(tile)) - static_cast<int>(TileX(north_tile));
			int dy = static_cast<int>(TileY(tile)) - static_cast<int>(TileY(north_tile));
			out.dir = static_cast<uint8_t>((dx & 1) | ((dy & 1) << 1));
			out.extra_id = static_cast<uint16_t>(north_hid);
			out.variant = static_cast<uint8_t>(ClassifyHouseKind(north_hid));
			out.house_era = ComputeHouseEra(north_tile, HouseSpec::Get(north_hid));
			out.house_style = GetHouseRandomBits(north_tile);
			out.construction_stage = static_cast<uint8_t>(GetHouseBuildingStage(tile));
			if (_settings_game.game_creation.landscape == LandscapeType::Arctic && GetTileZ(tile) >= GetSnowLine()) {
				out.ground_kind = 4;
			} else if (_settings_game.game_creation.landscape == LandscapeType::Tropic && GetTropicZone(tile) == TropicZone::Desert) {
				out.ground_kind = 5;
			}
			break;
		}

		case TileType::Industry:
			out.tile_class = Godot3DTileClass::Industry;
			out.extra_id = static_cast<uint16_t>(GetIndustryType(tile));
			out.construction_stage = GetIndustryConstructionStage(tile);
			out.variant = CanonicalizeIndustryGfx(GetIndustryGfx(tile));
			out.water_class = static_cast<uint8_t>(GetWaterClass(tile));
			if (_settings_game.game_creation.landscape == LandscapeType::Arctic && GetTileZ(tile) >= GetSnowLine()) {
				out.ground_kind = 4;
			} else if (_settings_game.game_creation.landscape == LandscapeType::Tropic && GetTropicZone(tile) == TropicZone::Desert) {
				out.ground_kind = 5;
			} else {
				out.ground_kind = 0;
			}
			break;

		case TileType::Trees: {
			out.tile_class = Godot3DTileClass::Trees;
			out.tree_count = static_cast<uint8_t>(GetTreeCount(tile));
			out.tree_type = static_cast<uint8_t>(GetTreeType(tile));
			TreeGround tg = GetTreeGround(tile);
			uint td = GetTreeDensity(tile);
			if (tg == TreeGround::SnowOrDesert && td > 0) {
				out.ground_kind = (_settings_game.game_creation.landscape == LandscapeType::Tropic) ? 5 : 4;
			} else if (tg == TreeGround::Rough) {
				out.ground_kind = 1;
			}
			break;
		}

		case TileType::Object: {
			out.tile_class = Godot3DTileClass::Object;
			ObjectType ot = GetObjectType(tile);
			out.extra_id = static_cast<uint16_t>(ot);
			out.water_class = static_cast<uint8_t>(GetWaterClass(tile));
			if (ot == OBJECT_HQ) {
				const Object *obj = Object::GetByTile(tile);
				uint32_t qx = (obj != nullptr) ? ((TileX(tile) - TileX(obj->location.tile)) & 1u) : 0u;
				uint32_t qy = (obj != nullptr) ? ((TileY(tile) - TileY(obj->location.tile)) & 1u) : 0u;
				uint8_t hq_level = std::min<uint8_t>(GetAnimationFrame(tile), 4);
				out.variant = static_cast<uint8_t>((hq_level << 2) | (qy << 1) | qx);
			} else {
				out.variant = GetObjectRandomBits(tile);
			}
			break;
		}

		case TileType::Void:
		case TileType::End:
		case TileType::MaxSize:
			out.tile_class = Godot3DTileClass::Void;
			break;
	}

	const PresetMapOverlay &pov = GetPresetMapOverlay();
	if (pov.IsActive()) {
		PresetTileMeta pm = pov.GetTileMeta(tile);
		out.arch_style = pm.arch_style;
		out.landmark_id = pm.landmark_id;
		out.arch_facing = pm.arch_facing;
	}

	const MetroSystem &ms = GetMetroSystem();
	if (ms.IsInitialized()) {
		bool interchange = ms.HasInterchangeShaft(tile);
		for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
			const MetroCell &mc = ms.GetCellConst(tile, lv);
			out.metro[lv].kind = static_cast<uint8_t>(mc.kind);
			out.metro[lv].track_bits = mc.track_bits;
			out.metro[lv].dir = mc.dir;
			out.metro[lv].line_color = mc.line_color;
			out.metro[lv].station_id = mc.station_id.base();
			out.metro[lv].has_interchange_shaft = interchange;
		}
	}
}

uint64_t HashTile(uint32_t tx, uint32_t ty)
{
	if (tx >= Map::SizeX() || ty >= Map::SizeY()) return 0x9E3779B97F4A7C15ULL;
	Tile tile = TileXY(tx, ty);
	uint64_t h = 14695981039346656037ULL;
	TileType tt = GetTileType(tile);
	h = Fnv1aMix(h, static_cast<uint64_t>(tt));
	h = Fnv1aMix(h, tile.height());
	const PresetMapOverlay &pov = GetPresetMapOverlay();
	if (pov.IsActive()) {
		PresetTileMeta pm = pov.GetRawTileMeta(tile);
		h = Fnv1aMix(h, (static_cast<uint64_t>(pm.arch_style) << 16) | (static_cast<uint64_t>(pm.landmark_id) << 8) | static_cast<uint64_t>(pm.arch_facing));
	}
	if (tx + 1 < Map::SizeX()) h = Fnv1aMix(h, TileHeight(TileXY(tx + 1, ty)));
	if (ty + 1 < Map::SizeY()) h = Fnv1aMix(h, TileHeight(TileXY(tx, ty + 1)));
	if (tx + 1 < Map::SizeX() && ty + 1 < Map::SizeY()) h = Fnv1aMix(h, TileHeight(TileXY(tx + 1, ty + 1)));

	if (tt != TileType::Void && IsBridgeAbove(tile)) {
		h = Fnv1aMix(h, 1ULL + static_cast<uint64_t>(GetBridgeAxis(tile)));
		TileIndex end = GetNorthernBridgeEnd(tile);
		if (end < Map::Size() && IsBridgeTile(end)) {
			h = Fnv1aMix(h, static_cast<uint64_t>(GetBridgeHeight(end)));
			h = Fnv1aMix(h, static_cast<uint64_t>(GetBridgeType(end)));
			TransportType btt = GetTunnelBridgeTransportType(end);
			h = Fnv1aMix(h, static_cast<uint64_t>(btt));
			if (btt == TransportType::Rail) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetRailType(end)));
			} else if (btt == TransportType::Road) {
				h = Fnv1aMix(h, (HasRoadTypeRoad(end) ? 1ULL : 0ULL) | (HasRoadTypeTram(end) ? 2ULL : 0ULL));
			}
		}
	}

	switch (tt) {
		case TileType::Clear:
			h = Fnv1aMix(h, static_cast<uint64_t>(GetClearGround(tile)));
			h = Fnv1aMix(h, IsSnowTile(tile) ? 1ULL : 0ULL);
			h = Fnv1aMix(h, IsClearGround(tile, ClearGround::Fields) ? GetFieldType(tile) : GetClearDensity(tile));
			break;
		case TileType::Water: {
			WaterTileType wtt = GetWaterTileType(tile);
			h = Fnv1aMix(h, static_cast<uint64_t>(wtt));
			h = Fnv1aMix(h, HasTileWaterClass(tile) ? static_cast<uint64_t>(GetWaterClass(tile)) : 3ULL);
			if (wtt == WaterTileType::Lock) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetLockDirection(tile)) | (static_cast<uint64_t>(GetLockPart(tile)) << 4));
			} else if (wtt == WaterTileType::Depot) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetShipDepotDirection(tile)));
			}
			break;
		}
		case TileType::Railway:
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTileOwner(tile).base()));
			h = Fnv1aMix(h, static_cast<uint64_t>(GetRailType(tile)));
			if (IsRailDepot(tile)) {
				h = Fnv1aMix(h, 0x100ULL | static_cast<uint64_t>(GetRailDepotDirection(tile)));
			} else {
				h = Fnv1aMix(h, GetTrackBits(tile).base());
				if (HasSignals(tile)) {
					h = Fnv1aMix(h, (static_cast<uint64_t>(GetPresentSignals(tile)) << 8) | static_cast<uint64_t>(GetSignalStates(tile)));
				}
			}
			break;
		case TileType::Road:
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTileOwner(tile).base()));
			if (IsRoadDepot(tile)) {
				h = Fnv1aMix(h, 0x200ULL | static_cast<uint64_t>(GetRoadDepotDirection(tile)));
			} else if (IsLevelCrossing(tile)) {
				h = Fnv1aMix(h, 0x300ULL | static_cast<uint64_t>(GetCrossingRoadAxis(tile)));
				h = Fnv1aMix(h, static_cast<uint64_t>(GetRailType(tile)));
				h = Fnv1aMix(h, IsCrossingBarred(tile) ? 1ULL : 0ULL);
			} else {
				uint64_t rb = HasRoadTypeRoad(tile) ? GetRoadBits(tile, RoadTramType::Road).base() : 0ULL;
				uint64_t tb = HasRoadTypeTram(tile) ? GetRoadBits(tile, RoadTramType::Tram).base() : 0ULL;
				uint64_t rs = static_cast<uint64_t>(GetRoadside(tile)) << 16;
				h = Fnv1aMix(h, (HasRoadTypeRoad(tile) ? 0x1000ULL : 0ULL) | (HasRoadTypeTram(tile) ? 0x2000ULL : 0ULL) | rb | (tb << 4) | rs);
			}
			break;
		case TileType::Station: {
			StationType st_type = GetStationType(tile);
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTileOwner(tile).base()));
			h = Fnv1aMix(h, static_cast<uint64_t>(st_type));
			h = Fnv1aMix(h, static_cast<uint64_t>(GetStationIndex(tile).base()));
			if (st_type == StationType::Rail || st_type == StationType::RailWaypoint) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetRailStationAxis(tile)));
				h = Fnv1aMix(h, static_cast<uint64_t>(GetRailType(tile)));
			} else if (st_type == StationType::Airport) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetAirportGfx(tile)));
			} else {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetStationGfx(tile) & 0x07));
			}
			break;
		}
		case TileType::TunnelBridge: {
			TransportType tt = GetTunnelBridgeTransportType(tile);
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTileOwner(tile).base()));
			h = Fnv1aMix(h, IsBridge(tile) ? 1ULL : 0ULL);
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTunnelBridgeDirection(tile)));
			h = Fnv1aMix(h, static_cast<uint64_t>(tt));
			if (tt == TransportType::Rail) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetRailType(tile)));
			} else if (tt == TransportType::Road) {
				h = Fnv1aMix(h, (HasRoadTypeRoad(tile) ? 1ULL : 0ULL) | (HasRoadTypeTram(tile) ? 2ULL : 0ULL));
			}
			if (IsBridge(tile)) {
				h = Fnv1aMix(h, static_cast<uint64_t>(GetBridgeType(tile)));
				h = Fnv1aMix(h, static_cast<uint64_t>(GetBridgeHeight(tile)));
			}
			break;
		}
		case TileType::House: {
			HouseID north_hid = 0;
			Tile north_tile = ResolveHouseNorthTile(tile, north_hid);
			h = Fnv1aMix(h, GetHouseType(tile));
			h = Fnv1aMix(h, GetHouseBuildingStage(tile));
			h = Fnv1aMix(h, GetHouseRandomBits(north_tile));
			h = Fnv1aMix(h, ComputeHouseEra(north_tile, HouseSpec::Get(north_hid)));
			break;
		}
		case TileType::Industry:
			h = Fnv1aMix(h, GetIndustryType(tile));
			h = Fnv1aMix(h, GetIndustryIndex(tile).base());
			h = Fnv1aMix(h, CanonicalizeIndustryGfx(GetIndustryGfx(tile)));
			h = Fnv1aMix(h, GetIndustryConstructionStage(tile));
			h = Fnv1aMix(h, static_cast<uint64_t>(GetWaterClass(tile)));
			break;
		case TileType::Trees:
			h = Fnv1aMix(h, GetTreeCount(tile));
			h = Fnv1aMix(h, GetTreeType(tile));
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTreeGround(tile)));
			h = Fnv1aMix(h, GetTreeDensity(tile));
			break;
		case TileType::Object: {
			ObjectType ot = GetObjectType(tile);
			h = Fnv1aMix(h, static_cast<uint64_t>(GetTileOwner(tile).base()));
			h = Fnv1aMix(h, static_cast<uint64_t>(ot));
			h = Fnv1aMix(h, static_cast<uint64_t>(GetWaterClass(tile)));
			if (ot == OBJECT_HQ) {
				const Object *obj = Object::GetByTile(tile);
				h = Fnv1aMix(h, static_cast<uint64_t>(GetAnimationFrame(tile)));
				if (obj != nullptr) h = Fnv1aMix(h, static_cast<uint64_t>(obj->location.tile.base()));
			}
			break;
		}
		default:
			break;
	}

	const MetroSystem &ms = GetMetroSystem();
	if (ms.IsInitialized()) {
		for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
			const MetroCell &mc = ms.GetCellConst(tile, lv);
			uint64_t mv = static_cast<uint64_t>(mc.kind) |
					(static_cast<uint64_t>(mc.track_bits) << 8) |
					(static_cast<uint64_t>(mc.dir) << 16) |
					(static_cast<uint64_t>(mc.line_color) << 24) |
					(static_cast<uint64_t>(mc.station_id.base()) << 32);
			h = Fnv1aMix(h, mv);
		}
	}
	return h;
}

} // namespace

void Godot3DSetEnabled(bool enabled)
{
	bool prev = _godot_3d_enabled.exchange(enabled);
	if (prev != enabled) {
		GodotVideoWithStateLock([]() {
			GodotVideoMarkWholeScreenDirty();
		});
	}
}

bool Godot3DIsEnabled()
{
	return _godot_3d_enabled.load();
}

void Godot3DSetModernMenuEnabled(bool enabled)
{
	bool prev = _godot_modern_menu_enabled.exchange(enabled);
	if (prev != enabled) {
		GodotVideoWithStateLock([]() {
			GodotVideoMarkWholeScreenDirty();
		});
	}
}

bool Godot3DIsModernMenuEnabled()
{
	return _godot_modern_menu_enabled.load();
}

void Godot3DSetUIScale(float scale)
{
	_godot_ui_scale.store(std::clamp(scale, 1.0f, 4.0f));
}

float Godot3DGetUIScale()
{
	return _godot_ui_scale.load();
}

void Godot3DGetMenuState(Godot3DMenuState &out)
{
	out = Godot3DMenuState{};
	out.modern_menu_enabled = _godot_modern_menu_enabled.load();
	GodotVideoWithStateLock([&]() {
		out.in_title_menu = (_game_mode == GameMode::Menu);
		out.network_available = _network_available;
		out.version = _openttd_revision;
		for (const Window *w : Window::Iterate()) {
			if (w == nullptr) continue;
			if (w->window_class == WindowClass::MainWindow ||
			    w->window_class == WindowClass::SelectGame ||
			    w->window_class == WindowClass::ToolTips) {
				continue;
			}
			out.has_modal_window = true;
			break;
		}
	});
}

bool Godot3DTriggerMainMenuAction(Godot3DMenuAction action)
{
	bool handled = false;
	GodotVideoWithStateLock([&]() {
		switch (action) {
			case Godot3DMenuAction::NewGame:
				_is_network_server = false;
				ShowGenerateLandscape();
				handled = true;
				break;
			case Godot3DMenuAction::QuickNewGame:
				_is_network_server = false;
				StartNewGameWithoutGUI(GENERATE_NEW_SEED);
				handled = true;
				break;
			case Godot3DMenuAction::LoadGame:
				_is_network_server = false;
				ShowSaveLoadDialog(AbstractFileType::Savegame, SaveLoadOperation::Load);
				handled = true;
				break;
			case Godot3DMenuAction::PlayScenario:
				_is_network_server = false;
				ShowSaveLoadDialog(AbstractFileType::Scenario, SaveLoadOperation::Load);
				handled = true;
				break;
			case Godot3DMenuAction::PlayHeightmap:
				_is_network_server = false;
				ShowSaveLoadDialog(AbstractFileType::Heightmap, SaveLoadOperation::Load);
				handled = true;
				break;
			case Godot3DMenuAction::Multiplayer:
				if (!_network_available) {
					ShowErrorMessage(GetEncodedString(STR_NETWORK_ERROR_NOTAVAILABLE), {}, WarningLevel::Error);
				} else {
					ShowNetworkGameWindow();
				}
				handled = true;
				break;
			case Godot3DMenuAction::GameOptions:
				ShowGameOptions();
				handled = true;
				break;
			case Godot3DMenuAction::OnlineContent:
				if (!_network_available) {
					ShowErrorMessage(GetEncodedString(STR_NETWORK_ERROR_NOTAVAILABLE), {}, WarningLevel::Error);
				} else {
					ShowNetworkContentListWindow();
				}
				handled = true;
				break;
			case Godot3DMenuAction::ScenarioEditor:
				_is_network_server = false;
				StartScenarioEditor();
				handled = true;
				break;
			case Godot3DMenuAction::Highscore:
				ShowHighscoreTable();
				handled = true;
				break;
			case Godot3DMenuAction::Help:
				ShowHelpWindow();
				handled = true;
				break;
			case Godot3DMenuAction::Exit:
				HandleExitGameRequest();
				handled = true;
				break;
			case Godot3DMenuAction::CloseModals:
				CloseNonVitalWindows();
				handled = true;
				break;
		}
		if (handled) {
			GodotVideoMarkWholeScreenDirty();
		}
	});
	return handled;
}

static std::string StripOpenTTDControlCodes(const std::string &src)
{
	std::string out;
	out.reserve(src.size());
	for (char32_t c : Utf8View(src)) {
		if (c == SCC_LESS_THAN) {
			out.push_back('<');
		} else if (c == SCC_GREATER_THAN) {
			out.push_back('>');
		} else if (c >= 0xE000 && c <= 0xF8FF) {
			continue;
		} else if (c == '\r' || c == '\n' || c == '\t') {
			out.push_back(' ');
		} else if (c < 0x80) {
			out.push_back(static_cast<char>(c));
		} else if (c < 0x800) {
			out.push_back(static_cast<char>(0xC0 | (c >> 6)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		} else if (c < 0x10000) {
			out.push_back(static_cast<char>(0xE0 | (c >> 12)));
			out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		} else if (c <= 0x10FFFF) {
			out.push_back(static_cast<char>(0xF0 | (c >> 18)));
			out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		}
	}
	return out;
}

void Godot3DGetToolbarState(Godot3DToolbarState &out)
{
	out = Godot3DToolbarState{};
	GodotVideoWithStateLock([&]() {
		if (_game_mode != GameMode::Normal && _game_mode != GameMode::Editor) {
			return;
		}
		out.active = true;
		out.is_editor = (_game_mode == GameMode::Editor);
		out.is_paused = _pause_mode.Any();
		out.is_fast_forward = (_game_speed != 100);
		out.pause_disabled = (_networking && !_network_server);
		out.ff_disabled = _networking;
		out.build_disabled = (_local_company == COMPANY_SPECTATOR);
		out.companies_empty = (Company::GetNumItems() == 0);
		out.goals_empty = (Goal::GetNumItems() == 0);
		out.story_empty = (StoryPage::GetNumItems() == 0);
		out.has_trams = (GetRoadTypes(false) & GetMaskForRoadTramType(RoadTramType::Tram)).Any();

		if (out.is_editor) {
			out.date_text = StripOpenTTDControlCodes(GetString(STR_JUST_DATE_LONG, TimerGameCalendar::ConvertYMDToDate(_settings_game.game_creation.starting_year, 0, 1)));
		} else {
			out.date_text = StripOpenTTDControlCodes(GetString(STR_JUST_DATE_LONG, TimerGameCalendar::date));
			if (_local_company == COMPANY_SPECTATOR) {
				out.money_text = StripOpenTTDControlCodes(GetString(STR_STATUSBAR_SPECTATOR));
			} else if (_settings_game.difficulty.infinite_money) {
				out.money_text = StripOpenTTDControlCodes(GetString(STR_STATUSBAR_INFINITE_MONEY));
			} else if (const Company *c = Company::GetIfValid(_local_company); c != nullptr) {
				out.money_text = StripOpenTTDControlCodes(GetString(STR_JUST_CURRENCY_LONG, c->money));
			}

			if (_do_autosave) {
				out.status_text = StripOpenTTDControlCodes(GetString(STR_STATUSBAR_AUTOSAVE));
			} else if (_pause_mode.Any()) {
				StringID msg = _pause_mode.Test(PauseMode::LinkGraph) ? STR_STATUSBAR_PAUSED_LINK_GRAPH : STR_STATUSBAR_PAUSED;
				out.status_text = StripOpenTTDControlCodes(GetString(msg));
			} else if (IsNewsTickerShown() && GetStatusbarNews() != nullptr && !GetStatusbarNews()->headline.empty()) {
				out.status_text = StripOpenTTDControlCodes(GetStatusbarNews()->GetStatusText());
				out.has_unread_news = true;
			} else if (Company::IsValidID(_local_company)) {
				out.status_text = StripOpenTTDControlCodes(GetString(STR_STATUSBAR_COMPANY_NAME, _local_company));
			}
		}

		WidgetID dd_btn = INVALID_WIDGET;
		int dd_sel = 0;
		if (GetToolbarDropdownSnapshot(dd_btn, dd_sel, out.dropdown_items)) {
			out.dropdown_open = true;
			out.dropdown_widget = dd_btn;
			out.dropdown_selected = dd_sel;
			for (Godot3DDropdownItem &di : out.dropdown_items) {
				di.text = StripOpenTTDControlCodes(di.text);
			}
		}
	});
}

bool Godot3DTriggerToolbarButton(int32_t widget_id)
{
	bool handled = false;
	GodotVideoWithStateLock([&]() {
		if (_game_mode == GameMode::Menu) return;
		Window *tb = FindWindowById(WindowClass::MainToolbar, 0);
		if (tb == nullptr) return;

		WidgetID cur_dd_btn = INVALID_WIDGET;
		int cur_dd_sel = 0;
		std::vector<Godot3DDropdownItem> dummy;
		if (GetToolbarDropdownSnapshot(cur_dd_btn, cur_dd_sel, dummy) && cur_dd_btn == widget_id) {
			CloseToolbarDropdown();
			GodotVideoMarkWholeScreenDirty();
			handled = true;
			return;
		}
		CloseToolbarDropdown();

		if (_game_mode == GameMode::Normal) {
			tb->SetWidgetsDisabledState(_local_company == COMPANY_SPECTATOR, WID_TN_RAILS, WID_TN_ROADS, WID_TN_TRAMS, WID_TN_WATER, WID_TN_AIR, WID_TN_LANDSCAPE);
			tb->SetWidgetsDisabledState(Company::GetNumItems() == 0, WID_TN_STATIONS, WID_TN_FINANCES, WID_TN_TRAINS, WID_TN_ROADVEHS, WID_TN_SHIPS, WID_TN_AIRCRAFT);
			tb->SetWidgetDisabledState(WID_TN_GOAL, Goal::GetNumItems() == 0);
			tb->SetWidgetDisabledState(WID_TN_STORY, StoryPage::GetNumItems() == 0);
		}
		tb->OnClick({}, widget_id, 1);
		GodotVideoMarkWholeScreenDirty();
		handled = true;
	});
	return handled;
}

bool Godot3DSelectToolbarDropdown(int32_t result)
{
	bool handled = false;
	GodotVideoWithStateLock([&]() {
		handled = SelectToolbarDropdownResult(result);
		if (handled) GodotVideoMarkWholeScreenDirty();
	});
	return handled;
}

void Godot3DCloseToolbarDropdown()
{
	GodotVideoWithStateLock([&]() {
		CloseToolbarDropdown();
		GodotVideoMarkWholeScreenDirty();
	});
}

bool Godot3DTriggerStatusAction(int32_t action)
{
	bool handled = false;
	GodotVideoWithStateLock([&]() {
		if (_game_mode != GameMode::Normal) return;
		if (action == 0) {
			ShowLastNewsMessage();
			handled = true;
		} else if (action == 1) {
			if (_local_company != COMPANY_SPECTATOR) {
				ShowCompanyFinances(_local_company);
				handled = true;
			}
		}
		if (handled) GodotVideoMarkWholeScreenDirty();
	});
	return handled;
}

extern void GetSaveLoadSnapshot(Godot3DSaveLoadState &out);
extern bool GodotSaveLoadClickItemInternal(int32_t index, bool activate);
extern bool GodotSaveLoadGoHomeInternal();
extern bool GodotSaveLoadSetSortInternal(int32_t mode);
extern bool GodotSaveLoadSetFilterInternal(const std::string &filter);
extern bool GodotSaveLoadLoadSelectedInternal();
extern int32_t GodotSaveLoadSaveInternal(const std::string &filename, bool force_overwrite);
extern bool GodotSaveLoadDeleteSelectedInternal();
extern bool GodotSaveLoadDownloadContentInternal();
extern void GodotSaveLoadCloseInternal();

extern void GetFinancesSnapshot(Godot3DFinancesState &out);
extern bool GodotFinancesBorrowInternal(bool max_amount);
extern bool GodotFinancesRepayInternal(bool max_amount);
extern bool GodotFinancesShowInfrastructureInternal();
extern void GodotFinancesCloseInternal();

extern void GetWorldMapSnapshot(Godot3DWorldMapState &out);
extern bool RenderWorldMapRGBAInternal(int32_t mode, int32_t width, int32_t height, std::vector<uint8_t> &rgba);
extern void GodotWorldMapSetModeInternal(int32_t mode);
extern void GodotWorldMapToggleTownsInternal();
extern void GodotWorldMapCloseInternal();

void Godot3DGetSaveLoadState(Godot3DSaveLoadState &out)
{
	out = Godot3DSaveLoadState{};
	GodotVideoWithStateLock([&]() {
		GetSaveLoadSnapshot(out);
		if (!out.open) return;
		out.caption = StripOpenTTDControlCodes(out.caption);
		out.free_space_text = StripOpenTTDControlCodes(out.free_space_text);
		out.error_text = StripOpenTTDControlCodes(out.error_text);
		out.map_size_text = StripOpenTTDControlCodes(out.map_size_text);
		out.climate_text = StripOpenTTDControlCodes(out.climate_text);
		out.start_date_text = StripOpenTTDControlCodes(out.start_date_text);
		out.current_date_text = StripOpenTTDControlCodes(out.current_date_text);
		out.grf_status_text = StripOpenTTDControlCodes(out.grf_status_text);
		for (std::string &c : out.companies) c = StripOpenTTDControlCodes(c);
		for (Godot3DSaveLoadItem &it : out.items) it.title = StripOpenTTDControlCodes(it.title);
	});
}

bool Godot3DSaveLoadClickItem(int32_t index, bool activate)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadClickItemInternal(index, activate);
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

bool Godot3DSaveLoadGoHome()
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadGoHomeInternal();
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

bool Godot3DSaveLoadSetSort(int32_t mode)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadSetSortInternal(mode);
	});
	return ok;
}

bool Godot3DSaveLoadSetFilter(const std::string &filter)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadSetFilterInternal(filter);
	});
	return ok;
}

bool Godot3DSaveLoadLoadSelected()
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadLoadSelectedInternal();
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

int32_t Godot3DSaveLoadSave(const std::string &filename, bool force_overwrite)
{
	int32_t res = 0;
	GodotVideoWithStateLock([&]() {
		res = GodotSaveLoadSaveInternal(filename, force_overwrite);
		if (res == 1) GodotVideoMarkWholeScreenDirty();
	});
	return res;
}

bool Godot3DSaveLoadDeleteSelected()
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadDeleteSelectedInternal();
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

bool Godot3DSaveLoadDownloadContent()
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotSaveLoadDownloadContentInternal();
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

void Godot3DSaveLoadClose()
{
	GodotVideoWithStateLock([&]() {
		GodotSaveLoadCloseInternal();
		GodotVideoMarkWholeScreenDirty();
	});
}

void Godot3DGetFinancesState(Godot3DFinancesState &out)
{
	out = Godot3DFinancesState{};
	GodotVideoWithStateLock([&]() {
		GetFinancesSnapshot(out);
		if (!out.open) return;
		out.company_name = StripOpenTTDControlCodes(out.company_name);
		out.period_caption = StripOpenTTDControlCodes(out.period_caption);
		for (std::string &yh : out.year_headers) yh = StripOpenTTDControlCodes(yh);
		for (Godot3DFinancesRow &r : out.rows) {
			r.label = StripOpenTTDControlCodes(r.label);
			for (int i = 0; i < 3; ++i) r.formatted[i] = StripOpenTTDControlCodes(r.formatted[i]);
		}
		out.own_funds_text = StripOpenTTDControlCodes(out.own_funds_text);
		out.current_loan_text = StripOpenTTDControlCodes(out.current_loan_text);
		out.bank_balance_text = StripOpenTTDControlCodes(out.bank_balance_text);
		out.max_loan_text = StripOpenTTDControlCodes(out.max_loan_text);
		out.interest_rate_text = StripOpenTTDControlCodes(out.interest_rate_text);
		out.borrow_btn_text = StripOpenTTDControlCodes(out.borrow_btn_text);
		out.repay_btn_text = StripOpenTTDControlCodes(out.repay_btn_text);
	});
}

bool Godot3DFinancesBorrow(bool max_amount)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotFinancesBorrowInternal(max_amount);
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

bool Godot3DFinancesRepay(bool max_amount)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotFinancesRepayInternal(max_amount);
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

bool Godot3DFinancesShowInfrastructure()
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = GodotFinancesShowInfrastructureInternal();
		if (ok) GodotVideoMarkWholeScreenDirty();
	});
	return ok;
}

void Godot3DFinancesClose()
{
	GodotVideoWithStateLock([&]() {
		GodotFinancesCloseInternal();
		GodotVideoMarkWholeScreenDirty();
	});
}

void Godot3DGetWorldMapState(Godot3DWorldMapState &out)
{
	out = Godot3DWorldMapState{};
	GodotVideoWithStateLock([&]() {
		GetWorldMapSnapshot(out);
		if (!out.open) return;
		for (Godot3DWorldMapLegendItem &li : out.legend) {
			li.label = StripOpenTTDControlCodes(li.label);
		}
		for (Godot3DWorldMapTown &t : out.towns) {
			t.name = StripOpenTTDControlCodes(t.name);
		}
	});
}

bool Godot3DRenderWorldMapRGBA(int32_t mode, int32_t width, int32_t height, std::vector<uint8_t> &rgba)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = RenderWorldMapRGBAInternal(mode, width, height, rgba);
	});
	return ok;
}

void Godot3DWorldMapSetMode(int32_t mode)
{
	GodotVideoWithStateLock([&]() {
		GodotWorldMapSetModeInternal(mode);
	});
}

void Godot3DWorldMapToggleTowns()
{
	GodotVideoWithStateLock([&]() {
		GodotWorldMapToggleTownsInternal();
	});
}

void Godot3DWorldMapClose()
{
	GodotVideoWithStateLock([&]() {
		GodotWorldMapCloseInternal();
		GodotVideoMarkWholeScreenDirty();
	});
}

void Godot3DNotifyCameraJump()
{
	_godot_3d_jump_has_exact_pos.store(false);
	_godot_3d_camera_jump_pending.store(true);
}

void Godot3DNotifyCameraJumpTo(int32_t world_x, int32_t world_y, int32_t world_z)
{
	_godot_3d_jump_world_x.store(world_x);
	_godot_3d_jump_world_y.store(world_y);
	_godot_3d_jump_world_z.store(world_z);
	_godot_3d_jump_has_exact_pos.store(true);
	_godot_3d_camera_jump_pending.store(true);
}

void Godot3DNotifyMapChanged()
{
	_godot_3d_map_generation.fetch_add(1);
	_godot_3d_jump_has_exact_pos.store(false);
	_godot_3d_camera_jump_pending.store(true);
}

void Godot3DNotifyZoom(int32_t delta_steps)
{
	_godot_3d_zoom_steps.fetch_add(delta_steps);
}

void Godot3DSetCameraYaw(float yaw_deg)
{
	_godot_3d_cam_yaw_deg.store(yaw_deg, std::memory_order_relaxed);
}

uint8_t Godot3DMapScreenDiagDir(uint8_t screen_dir_2d)
{
	static constexpr float kScreenVecs[4][2] = {
		{ 1.0f,  1.0f}, // 0 = NE (top-right in 2D picker)
		{ 1.0f, -1.0f}, // 1 = SE (bottom-right in 2D picker)
		{-1.0f, -1.0f}, // 2 = SW (bottom-left in 2D picker)
		{-1.0f,  1.0f}, // 3 = NW (top-left in 2D picker)
	};
	static constexpr float kWorldDiagXZ[4][2] = {
		{-1.0f,  0.0f}, // DiagDirection::NE = 0 (-X)
		{ 0.0f,  1.0f}, // DiagDirection::SE = 1 (+Z)
		{ 1.0f,  0.0f}, // DiagDirection::SW = 2 (+X)
		{ 0.0f, -1.0f}, // DiagDirection::NW = 3 (-Z)
	};
	const float sx = kScreenVecs[screen_dir_2d & 3][0];
	const float sy = kScreenVecs[screen_dir_2d & 3][1];
	const float yaw_rad = _godot_3d_cam_yaw_deg.load(std::memory_order_relaxed) * (3.14159265f / 180.0f);
	const float up_x = -std::sin(yaw_rad);
	const float up_z = -std::cos(yaw_rad);
	const float right_x = std::cos(yaw_rad);
	const float right_z = -std::sin(yaw_rad);
	const float wx = sx * right_x + sy * up_x;
	const float wz = sx * right_z + sy * up_z;

	uint8_t best_dir = 0;
	float best_dot = -1e9f;
	for (uint8_t d = 0; d < 4; d++) {
		float dp = wx * kWorldDiagXZ[d][0] + wz * kWorldDiagXZ[d][1];
		if (dp > best_dot) {
			best_dot = dp;
			best_dir = d;
		}
	}
	return best_dir;
}

uint8_t Godot3DMapScreenAxis(uint8_t screen_axis_2d)
{
	/* 2D Axis::X (0) runs NE-SW (diag 0, '/'), 2D Axis::Y (1) runs NW-SE (diag 1, '\'). */
	uint8_t mapped_dir = Godot3DMapScreenDiagDir((screen_axis_2d & 1) == 0 ? 0 : 1);
	return mapped_dir & 1; // DiagDirToAxis: NE(0)/SW(2) -> Axis::X(0), SE(1)/NW(3) -> Axis::Y(1)
}

bool Godot3DGetWorldMeta(Godot3DWorldMeta &out, bool consume_jump)
{
	out = Godot3DWorldMeta{};
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0 || Map::SizeX() == 0 || Map::SizeY() == 0) {
			out.has_valid_map = false;
			return;
		}
		out.has_valid_map = true;
		out.size_x = Map::SizeX();
		out.size_y = Map::SizeY();
		out.map_generation = _godot_3d_map_generation.load();
		out.in_title_menu = (_game_mode == GameMode::Menu);
		out.climate = static_cast<Godot3DClimate>(std::clamp<int>(static_cast<int>(_settings_game.game_creation.landscape), 0, 3));
		out.snow_line_height = (out.climate == Godot3DClimate::Arctic) ? GetSnowLine() : 255;
		out.tick_counter = static_cast<uint32_t>(TimerGameTick::counter);
		const TimerGameCalendar::YearMonthDay ymd = TimerGameCalendar::ConvertDateToYMD(TimerGameCalendar::date);
		out.calendar_year = ymd.year.base();
		out.calendar_month = static_cast<int32_t>(ymd.month);
		out.calendar_day = static_cast<int32_t>(ymd.day);
		const int32_t year_start = TimerGameCalendar::DateAtStartOfYear(ymd.year).base();
		const int32_t days_in_year = TimerGameCalendar::IsLeapYear(ymd.year) ? CalendarTime::DAYS_IN_LEAP_YEAR : CalendarTime::DAYS_IN_YEAR;
		const float day_of_year = static_cast<float>(TimerGameCalendar::date.base() - year_start) +
			static_cast<float>(TimerGameCalendar::date_fract) / static_cast<float>(Ticks::DAY_TICKS);
		out.season_phase = std::clamp(day_of_year / static_cast<float>(days_in_year), 0.0f, 0.9999f);

		if (consume_jump) {
			out.camera_jump_pending = _godot_3d_camera_jump_pending.exchange(false);
			out.zoom_steps_pending = _godot_3d_zoom_steps.exchange(0);
		} else {
			out.camera_jump_pending = _godot_3d_camera_jump_pending.load();
			out.zoom_steps_pending = _godot_3d_zoom_steps.load();
		}

		const Window *mw = GetMainWindow();
		const ViewportData *vp = (mw != nullptr) ? mw->viewport.get() : nullptr;
		out.follow_vehicle_id = (vp != nullptr && vp->follow_vehicle != VehicleID::Invalid()) ? static_cast<int32_t>(vp->follow_vehicle.base()) : -1;

		bool used_override = false;
		if (out.camera_jump_pending && _godot_3d_jump_has_exact_pos.load()) {
			if (consume_jump) _godot_3d_jump_has_exact_pos.store(false);
			int wx = _godot_3d_jump_world_x.load();
			int wy = _godot_3d_jump_world_y.load();
			out.jump_target_gx = std::clamp(static_cast<float>(wx) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(out.size_x) - 0.5f);
			out.jump_target_gz = std::clamp(static_cast<float>(wy) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(out.size_y) - 0.5f);
			int z = GetSlopePixelZOutsideMap(wx, wy);
			out.jump_target_gy = (static_cast<float>(z) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
			used_override = true;
		} else if (vp != nullptr && vp->follow_vehicle != VehicleID::Invalid()) {
			const Vehicle *fv = Vehicle::GetIfValid(vp->follow_vehicle);
			if (fv != nullptr) {
				const Vehicle *mf = fv->GetMovingFront();
				out.jump_target_gx = std::clamp(static_cast<float>(mf->x_pos) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(out.size_x) - 0.5f);
				out.jump_target_gz = std::clamp(static_cast<float>(mf->y_pos) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(out.size_y) - 0.5f);
				int z = GetSlopePixelZOutsideMap(mf->x_pos, mf->y_pos);
				out.jump_target_gy = (static_cast<float>(z) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
				used_override = true;
			}
		}

		if (!used_override) {
			if (vp != nullptr) {
				Point center = InverseRemapCoords2(vp->dest_scrollpos_x + vp->virtual_width / 2, vp->dest_scrollpos_y + vp->virtual_height / 2, true);
				out.jump_target_gx = std::clamp(static_cast<float>(center.x) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(out.size_x) - 0.5f);
				out.jump_target_gz = std::clamp(static_cast<float>(center.y) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(out.size_y) - 0.5f);
				int z = GetSlopePixelZOutsideMap(center.x, center.y);
				out.jump_target_gy = (static_cast<float>(z) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
			} else {
				out.jump_target_gx = static_cast<float>(out.size_x) * 0.5f;
				out.jump_target_gz = static_cast<float>(out.size_y) * 0.5f;
				out.jump_target_gy = 1.0f;
			}
		}
	});
	return out.has_valid_map;
}

uint64_t Godot3DGetChunkHash(int cx, int cy, int chunk_size)
{
	uint64_t hash = 14695981039346656037ULL;
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0 || chunk_size <= 0) return;
		uint32_t sx = Map::SizeX();
		uint32_t sy = Map::SizeY();
		int x0 = cx * chunk_size;
		int y0 = cy * chunk_size;
		int x1 = std::min<int>(x0 + chunk_size, static_cast<int>(sx));
		int y1 = std::min<int>(y0 + chunk_size, static_cast<int>(sy));
		for (int y = y0; y < y1; y++) {
			for (int x = x0; x < x1; x++) {
				hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x), static_cast<uint32_t>(y)));
			}
		}
		// Hash 1-tile perimeter halo so chunk-border rail/road tangent updates rebuild neighboring chunks
		if (x0 > 0) {
			for (int y = y0; y < y1; y++) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x0 - 1), static_cast<uint32_t>(y)));
		}
		if (x1 < static_cast<int>(sx)) {
			for (int y = y0; y < y1; y++) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x1), static_cast<uint32_t>(y)));
		}
		if (y0 > 0) {
			for (int x = x0; x < x1; x++) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x), static_cast<uint32_t>(y0 - 1)));
		}
		if (y1 < static_cast<int>(sy)) {
			for (int x = x0; x < x1; x++) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x), static_cast<uint32_t>(y1)));
		}
		if (x0 > 0 && y0 > 0) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x0 - 1), static_cast<uint32_t>(y0 - 1)));
		if (x1 < static_cast<int>(sx) && y0 > 0) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x1), static_cast<uint32_t>(y0 - 1)));
		if (x0 > 0 && y1 < static_cast<int>(sy)) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x0 - 1), static_cast<uint32_t>(y1)));
		if (x1 < static_cast<int>(sx) && y1 < static_cast<int>(sy)) hash = Fnv1aMix(hash, HashTile(static_cast<uint32_t>(x1), static_cast<uint32_t>(y1)));
		hash = Fnv1aMix(hash, static_cast<uint64_t>(_settings_game.game_creation.landscape));
	});
	return hash;
}

void Godot3DFillChunk(int cx, int cy, int chunk_size, std::vector<Godot3DTileData> &out)
{
	out.clear();
	if (chunk_size <= 0) return;
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		out.resize(static_cast<size_t>(chunk_size) * static_cast<size_t>(chunk_size));
		int x0 = cx * chunk_size;
		int y0 = cy * chunk_size;
		for (int ly = 0; ly < chunk_size; ly++) {
			for (int lx = 0; lx < chunk_size; lx++) {
				int tx = x0 + lx;
				int ty = y0 + ly;
				PopulateTileData(static_cast<uint32_t>(std::max(0, tx)), static_cast<uint32_t>(std::max(0, ty)),
				                 out[static_cast<size_t>(ly) * static_cast<size_t>(chunk_size) + static_cast<size_t>(lx)]);
			}
		}
	});
}

void Godot3DFillChunkPadded(int cx, int cy, int chunk_size, int pad, std::vector<Godot3DTileData> &out)
{
	out.clear();
	if (chunk_size <= 0 || pad < 0) return;
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		int stride = chunk_size + 2 * pad;
		out.resize(static_cast<size_t>(stride) * static_cast<size_t>(stride));
		int x0 = cx * chunk_size - pad;
		int y0 = cy * chunk_size - pad;
		int sx = static_cast<int>(Map::SizeX());
		int sy = static_cast<int>(Map::SizeY());
		for (int py = 0; py < stride; py++) {
			int ty = y0 + py;
			for (int px = 0; px < stride; px++) {
				int tx = x0 + px;
				Godot3DTileData &cell = out[static_cast<size_t>(py) * static_cast<size_t>(stride) + static_cast<size_t>(px)];
				if (tx < 0 || ty < 0 || tx >= sx || ty >= sy) {
					cell = Godot3DTileData{};
					cell.tile_class = Godot3DTileClass::Void;
				} else {
					PopulateTileData(static_cast<uint32_t>(tx), static_cast<uint32_t>(ty), cell);
				}
			}
		}
	});
}

static Godot3DWagonKind ClassifyCargoVehicleKind(CargoType cargo_type)
{
	if (!IsValidCargoType(cargo_type)) return Godot3DWagonKind::Goods;
	const CargoSpec *cs = CargoSpec::Get(cargo_type);
	if (cs == nullptr) return Godot3DWagonKind::Goods;

	struct CargoMapEntry {
		CargoLabel label;
		Godot3DWagonKind kind;
	};
	static constexpr CargoMapEntry kCargoMap[] = {
		{CT_PASSENGERS,   Godot3DWagonKind::Passenger},
		{CT_MAIL,         Godot3DWagonKind::Mail},
		{CT_COAL,         Godot3DWagonKind::Coal},
		{CT_IRON_ORE,     Godot3DWagonKind::IronOre},
		{CT_COPPER_ORE,   Godot3DWagonKind::CopperOre},
		{CT_OIL,          Godot3DWagonKind::Oil},
		{CT_WATER,        Godot3DWagonKind::Water},
		{CT_RUBBER,       Godot3DWagonKind::Rubber},
		{CT_LIVESTOCK,    Godot3DWagonKind::Livestock},
		{CT_GOODS,        Godot3DWagonKind::Goods},
		{CT_GRAIN,        Godot3DWagonKind::Grain},
		{CT_WHEAT,        Godot3DWagonKind::Grain},
		{CT_MAIZE,        Godot3DWagonKind::Grain},
		{CT_WOOD,         Godot3DWagonKind::Wood},
		{CT_STEEL,        Godot3DWagonKind::Steel},
		{CT_PAPER,        Godot3DWagonKind::Paper},
		{CT_VALUABLES,    Godot3DWagonKind::Armoured},
		{CT_GOLD,         Godot3DWagonKind::Armoured},
		{CT_DIAMONDS,     Godot3DWagonKind::Armoured},
		{CT_FOOD,         Godot3DWagonKind::Food},
		{CT_FRUIT,        Godot3DWagonKind::Fruit},
		{CT_SUGAR,        Godot3DWagonKind::Sugar},
		{CT_TOFFEE,       Godot3DWagonKind::Toffee},
		{CT_COTTON_CANDY, Godot3DWagonKind::CottonCandy},
		{CT_COLA,         Godot3DWagonKind::Cola},
		{CT_PLASTIC,      Godot3DWagonKind::Plastic},
		{CT_TOYS,         Godot3DWagonKind::Toys},
		{CT_BATTERIES,    Godot3DWagonKind::Batteries},
		{CT_CANDY,        Godot3DWagonKind::Sweets},
		{CT_BUBBLES,      Godot3DWagonKind::Bubbles},
		{CT_FIZZY_DRINKS, Godot3DWagonKind::FizzyDrinks},
	};
	for (const auto &entry : kCargoMap) {
		if (cs->label == entry.label) return entry.kind;
	}

	if (cs->classes.Test(CargoClass::Passengers)) return Godot3DWagonKind::Passenger;
	if (cs->classes.Test(CargoClass::Mail)) return Godot3DWagonKind::Mail;
	if (cs->classes.Test(CargoClass::Armoured)) return Godot3DWagonKind::Armoured;
	if (cs->classes.Test(CargoClass::Liquid)) return cs->classes.Test(CargoClass::Potable) ? Godot3DWagonKind::Water : Godot3DWagonKind::Oil;
	if (cs->classes.Test(CargoClass::Refrigerated)) return cs->classes.Test(CargoClass::Bulk) ? Godot3DWagonKind::Fruit : Godot3DWagonKind::Food;
	if (cs->classes.Test(CargoClass::Bulk)) return cs->classes.Test(CargoClass::Potable) ? Godot3DWagonKind::Grain : Godot3DWagonKind::Coal;
	if (cs->classes.Test(CargoClass::Express)) return Godot3DWagonKind::Goods;
	return Godot3DWagonKind::Goods;
}

void Godot3DCollectVehicles(std::vector<Godot3DVehicleData> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		for (const Vehicle *v : Vehicle::Iterate()) {
			if (v->vehstatus.Test(VehState::Hidden)) continue;
			if (v->type == VehicleType::Disaster) continue;

			Godot3DVehicleData vd;
			vd.id = static_cast<int32_t>(v->index.base());
			vd.gx = static_cast<float>(v->x_pos) / static_cast<float>(TILE_SIZE);
			vd.gz = static_cast<float>(v->y_pos) / static_cast<float>(TILE_SIZE);
			vd.gy = (static_cast<float>(v->z_pos) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
			vd.dir = static_cast<uint8_t>(v->direction);
			vd.is_crashed = v->vehstatus.Test(VehState::Crashed);
			vd.is_stopped = v->vehstatus.Test(VehState::Stopped);
			vd.colour_rgb = GetOwnerColorRGB(v->owner);

			if (v->type == VehicleType::Train) {
				const Train *t = Train::From(v);
				vd.kind = Godot3DVehicleKind::Train;
				bool is_loco = t->IsFrontEngine() || t->IsEngine() || t->IsRearDualheaded();
				vd.subtype = is_loco ? 1 : 0;
				vd.speed_norm = std::clamp(static_cast<float>(v->cur_speed) / 160.0f, 0.0f, 1.5f);
				if (is_loco) {
					vd.variant = 3; // Locomotive
					vd.secondary_rgb = t->railtypes.Test(RAILTYPE_ELECTRIC) ? 0xD8A828u :
					                   (t->railtypes.Test(RAILTYPE_MONO) || t->railtypes.Test(RAILTYPE_MAGLEV)) ? 0xE8EEF4u : 0x383C42u;
				} else {
					vd.wagon_kind = ClassifyCargoVehicleKind(v->cargo_type);
					uint stored = v->cargo.StoredCount();
					vd.cargo_fill = (v->cargo_cap == 0 || stored == 0) ? 0 : ((stored * 2 >= v->cargo_cap) ? 2 : 1);
					if (vd.wagon_kind == Godot3DWagonKind::Passenger || vd.wagon_kind == Godot3DWagonKind::Mail) {
						vd.variant = 0;
						vd.secondary_rgb = 0xE6DFD0u;
					} else if (Godot3DWagonHasOpenCargo(vd.wagon_kind)) {
						vd.variant = 1;
						vd.secondary_rgb = 0x584634u;
					} else {
						vd.variant = 2;
						vd.secondary_rgb = 0x6E5640u;
					}
				}
				out.push_back(vd);
			} else if (v->type == VehicleType::Road) {
				const RoadVehicle *rv = RoadVehicle::From(v);
				vd.kind = Godot3DVehicleKind::Road;
				if (rv->roadtype != INVALID_ROADTYPE && RoadTypeIsTram(rv->roadtype)) {
					vd.subtype = 2;
					vd.variant = 0;
					vd.secondary_rgb = 0xE2DCCEu;
					const Engine *eng = Engine::GetIfValid(rv->engine_type);
					uint16_t max_spd = (eng != nullptr) ? static_cast<uint16_t>(eng->GetDisplayMaxSpeed()) : 60;
					uint16_t cap = (eng != nullptr) ? static_cast<uint16_t>(eng->GetDisplayDefaultCapacity()) : 50;
					uint16_t local_id = (eng != nullptr) ? eng->grf_prop.local_id : 0;
					vd.tram_kind = Godot3DClassifyTram(!rv->IsBus(), max_spd, cap, local_id);
				} else if (rv->IsBus()) {
					vd.subtype = 1;
					vd.variant = 0;
					vd.secondary_rgb = 0xEAE4D6u;
				} else {
					vd.subtype = 0;
					const Vehicle *cargo_src = (v->cargo_cap == 0 && v->Next() != nullptr) ? v->Next() : v;
					vd.wagon_kind = ClassifyCargoVehicleKind(cargo_src->cargo_type);
					uint stored = cargo_src->cargo.StoredCount();
					vd.cargo_fill = (cargo_src->cargo_cap == 0 || stored == 0) ? 0 : ((stored * 2 >= cargo_src->cargo_cap) ? 2 : 1);
					vd.variant = (cargo_src->cargo_cap > 0) ? 1 : 0;
					vd.secondary_rgb = 0x9C8464u;
				}
				vd.speed_norm = std::clamp(static_cast<float>(v->cur_speed) / 100.0f, 0.0f, 1.5f);
				out.push_back(vd);
			} else if (v->type == VehicleType::Ship) {
				vd.kind = Godot3DVehicleKind::Ship;
				bool is_pax = IsValidCargoType(v->cargo_type) && !CargoSpec::Get(v->cargo_type)->is_freight;
				vd.variant = is_pax ? 0 : 1;
				vd.secondary_rgb = is_pax ? 0xF2F2F0u : 0x9A422Cu;
				vd.speed_norm = std::clamp(static_cast<float>(v->cur_speed) / 60.0f, 0.0f, 1.5f);
				out.push_back(vd);
			} else if (v->type == VehicleType::Aircraft) {
				const Aircraft *a = Aircraft::From(v);
				if (a->IsNormalAircraft()) {
					const AircraftVehicleInfo *avi = AircraftVehInfo(a->engine_type);
					bool is_heli = (a->subtype == AIR_HELICOPTER);
					bool is_fast_runway = (avi->subtype & AIR_FAST) != 0;
					uint16_t max_speed = (a->vcache.cached_max_speed > 0) ? a->vcache.cached_max_speed : avi->max_speed;
					uint16_t base_pax = std::max<uint16_t>(avi->passenger_capacity, a->cargo_cap);
					const Aircraft *mail_part = a->Next();
					uint16_t base_mail = std::max<uint16_t>(avi->mail_capacity, (mail_part != nullptr) ? mail_part->cargo_cap : 0);
					bool is_freight_refit = false;
					if (IsValidCargoType(a->cargo_type)) {
						const CargoSpec *cs = CargoSpec::Get(a->cargo_type);
						is_freight_refit = cs->IsValid() && !cs->classes.Test(CargoClass::Passengers);
					}
					vd.kind = Godot3DVehicleKind::Aircraft;
					vd.subtype = is_heli ? 1 : 0;
					vd.aircraft_kind = Godot3DClassifyAircraft(is_heli, is_fast_runway, max_speed, base_pax, base_mail, is_freight_refit);
					vd.aircraft_scale_pct = Godot3DComputeAircraftScalePct(vd.aircraft_kind, base_pax, base_mail);
					vd.speed_norm = std::clamp(static_cast<float>(v->cur_speed) / 400.0f, 0.0f, 1.5f);
					out.push_back(vd);
				} else if (a->subtype == AIR_ROTOR) {
					vd.kind = Godot3DVehicleKind::Rotor;
					vd.id = -1;
					out.push_back(vd);
				}
			} else if (v->type == VehicleType::Effect) {
				vd.kind = Godot3DVehicleKind::Effect;
				vd.subtype = v->subtype;
				vd.id = -1;
				vd.colour_rgb = 0xD8DCE0u;
				out.push_back(vd);
			}
		}
	});
}

void Godot3DGetSelection(Godot3DSelectionData &out)
{
	out = Godot3DSelectionData{};
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		if (_thd.drawstyle == HT_NONE && !_thd.make_square_red) return;

		out.active = true;
		out.pos_tx = _thd.pos.x / TILE_SIZE;
		out.pos_ty = _thd.pos.y / TILE_SIZE;
		out.size_tx = std::max<int32_t>(1, static_cast<int32_t>(_thd.size.x / TILE_SIZE));
		out.size_ty = std::max<int32_t>(1, static_cast<int32_t>(_thd.size.y / TILE_SIZE));
		out.offs_tx = _thd.offs.x / TILE_SIZE;
		out.offs_ty = _thd.offs.y / TILE_SIZE;
		out.outer_tx = _thd.outersize.x / TILE_SIZE;
		out.outer_ty = _thd.outersize.y / TILE_SIZE;
		out.is_diagonal = _thd.diagonal;
		out.is_red = _thd.make_square_red;
		if (_thd.make_square_red) {
			out.red_tx = TileX(_thd.redsq);
			out.red_ty = TileY(_thd.redsq);
		}
		HighLightStyle base = _thd.drawstyle & HT_DRAG_MASK;
		if (base == HT_RECT) out.style = 1;
		else if (base == HT_POINT) out.style = 2;
		else if (base == HT_LINE) out.style = 3;
		else if (base == HT_RAIL) out.style = 4;
		else out.style = 1;

		if (out.pos_tx >= 0 && out.pos_ty >= 0 &&
		    static_cast<uint32_t>(out.pos_tx) < Map::SizeX() && static_cast<uint32_t>(out.pos_ty) < Map::SizeY()) {
			TileIndex hover_tile = TileXY(static_cast<uint32_t>(out.pos_tx), static_cast<uint32_t>(out.pos_ty));
			if (FindWindowById(WindowClass::BuildDepot, TransportType::Rail) != nullptr) {
				out.depot_dir = static_cast<int8_t>(ResolveRailDepotBuildDirection(hover_tile));
			} else if (FindWindowById(WindowClass::BuildDepot, TransportType::Road) != nullptr) {
				out.depot_dir = static_cast<int8_t>(ResolveRoadDepotBuildDirection(hover_tile));
			} else if (out.style == 1 && !out.is_red) {
				if (FindWindowById(WindowClass::BuildStation, TransportType::Rail) != nullptr) {
					out.preview_axis = static_cast<int8_t>(ResolveRailStationAxis());
				} else if (FindWindowById(WindowClass::BuildBusStation, TransportType::Road) != nullptr ||
				           FindWindowById(WindowClass::BuildTruckStation, TransportType::Road) != nullptr) {
					bool drive_through = false;
					DiagDirection ddir = ResolveRoadStopBuildOrientation(drive_through);
					if (drive_through) {
						out.preview_axis = static_cast<int8_t>(DiagDirToAxis(ddir));
					} else {
						out.depot_dir = static_cast<int8_t>(ddir);
					}
				} else if (FindWindowById(WindowClass::BuildDepot, TransportType::Water) != nullptr) {
					out.preview_axis = static_cast<int8_t>(ResolveShipDepotAxis());
				}
			}
		}
	});
}

extern const Station *_viewport_highlight_station;
extern const Station *_viewport_highlight_station_rect;
extern const Waypoint *_viewport_highlight_waypoint;
extern const Waypoint *_viewport_highlight_waypoint_rect;
extern const Town *_viewport_highlight_town;

void Godot3DCollectCoverageTiles(std::vector<Godot3DCoverageTile> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;

		bool has_placement_cov = ((_thd.drawstyle & HT_DRAG_MASK) != HT_NONE && !_thd.diagonal &&
		                          _thd.outersize.x > 0 && _thd.outersize.y > 0);
		bool has_viewport_hl = (_viewport_highlight_station != nullptr ||
		                        _viewport_highlight_station_rect != nullptr ||
		                        _viewport_highlight_waypoint != nullptr ||
		                        _viewport_highlight_waypoint_rect != nullptr ||
		                        _viewport_highlight_town != nullptr);
		if (!has_placement_cov && !has_viewport_hl) return;

		std::unordered_map<uint64_t, uint8_t> tile_map;
		auto prio = [](uint8_t k) -> int {
			if (k == 1) return 3; // White (station)
			if (k == 3) return 2; // Red (uncovered house)
			return 1;             // Blue (coverage)
		};
		auto add_tile = [&](int32_t tx, int32_t ty, uint8_t kind) {
			if (tx < 0 || ty < 0 ||
			    static_cast<uint32_t>(tx) >= Map::MaxX() || static_cast<uint32_t>(ty) >= Map::MaxY()) {
				return;
			}
			TileIndex tile = TileXY(static_cast<uint32_t>(tx), static_cast<uint32_t>(ty));
			if (IsTileType(tile, TileType::Void)) return;
			uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(tx)) << 32) |
			               static_cast<uint64_t>(static_cast<uint32_t>(ty));
			auto it = tile_map.find(key);
			if (it == tile_map.end() || prio(kind) > prio(it->second)) {
				tile_map[key] = kind;
			}
		};

		if (has_placement_cov) {
			int32_t x0 = (_thd.pos.x + _thd.offs.x) / TILE_SIZE;
			int32_t y0 = (_thd.pos.y + _thd.offs.y) / TILE_SIZE;
			int32_t w = (_thd.size.x + _thd.outersize.x) / TILE_SIZE;
			int32_t h = (_thd.size.y + _thd.outersize.y) / TILE_SIZE;
			int32_t in_x0 = _thd.pos.x / TILE_SIZE;
			int32_t in_y0 = _thd.pos.y / TILE_SIZE;
			int32_t in_x1 = in_x0 + std::max<int32_t>(1, _thd.size.x / TILE_SIZE);
			int32_t in_y1 = in_y0 + std::max<int32_t>(1, _thd.size.y / TILE_SIZE);
			if (w > 0 && h > 0 && static_cast<int64_t>(w) * h <= 4096) {
				for (int32_t ty = y0; ty < y0 + h; ty++) {
					for (int32_t tx = x0; tx < x0 + w; tx++) {
						if (tx >= in_x0 && tx < in_x1 && ty >= in_y0 && ty < in_y1) continue;
						add_tile(tx, ty, 2);
					}
				}
			}
		}

		if (_viewport_highlight_station != nullptr && !_viewport_highlight_station->catchment_tiles.IsEmpty()) {
			for (TileIndex t : _viewport_highlight_station->catchment_tiles) {
				uint8_t k = (IsTileType(t, TileType::Station) && GetStationIndex(t) == _viewport_highlight_station->index) ? 1 : 2;
				add_tile(static_cast<int32_t>(TileX(t)), static_cast<int32_t>(TileY(t)), k);
			}
		}

		if (_viewport_highlight_station_rect != nullptr && _viewport_highlight_station_rect->IsInUse()) {
			for (TileIndex t : _viewport_highlight_station_rect->spread) {
				uint8_t k = (IsTileType(t, TileType::Station) && GetStationIndex(t) == _viewport_highlight_station_rect->index) ? 1 : 2;
				add_tile(static_cast<int32_t>(TileX(t)), static_cast<int32_t>(TileY(t)), k);
			}
		}

		if (_viewport_highlight_waypoint != nullptr && _viewport_highlight_waypoint->IsInUse()) {
			for (TileIndex t : _viewport_highlight_waypoint->spread) {
				if (IsTileType(t, TileType::Station) && GetStationIndex(t) == _viewport_highlight_waypoint->index) {
					add_tile(static_cast<int32_t>(TileX(t)), static_cast<int32_t>(TileY(t)), 2);
				}
			}
		}

		if (_viewport_highlight_waypoint_rect != nullptr && _viewport_highlight_waypoint_rect->IsInUse()) {
			for (TileIndex t : _viewport_highlight_waypoint_rect->spread) {
				uint8_t k = (IsTileType(t, TileType::Station) && GetStationIndex(t) == _viewport_highlight_waypoint_rect->index) ? 1 : 2;
				add_tile(static_cast<int32_t>(TileX(t)), static_cast<int32_t>(TileY(t)), k);
			}
		}

		if (_viewport_highlight_town != nullptr) {
			int32_t cx = static_cast<int32_t>(TileX(_viewport_highlight_town->xy));
			int32_t cy = static_cast<int32_t>(TileY(_viewport_highlight_town->xy));
			int32_t x0 = std::max<int32_t>(0, cx - 24);
			int32_t y0 = std::max<int32_t>(0, cy - 24);
			int32_t x1 = std::min<int32_t>(static_cast<int32_t>(Map::MaxX()) - 1, cx + 24);
			int32_t y1 = std::min<int32_t>(static_cast<int32_t>(Map::MaxY()) - 1, cy + 24);
			for (int32_t ty = y0; ty <= y1; ty++) {
				for (int32_t tx = x0; tx <= x1; tx++) {
					TileIndex t = TileXY(static_cast<uint32_t>(tx), static_cast<uint32_t>(ty));
					if (IsTileType(t, TileType::House)) {
						if (GetTownIndex(t) == _viewport_highlight_town->index) {
							uint8_t k = 3;
							for (const Station *st : _viewport_highlight_town->stations_near) {
								if (st->owner != _current_company) continue;
								if (st->TileIsInCatchment(t)) {
									k = 2;
									break;
								}
							}
							add_tile(tx, ty, k);
						}
					} else if (IsTileType(t, TileType::Station)) {
						StationID sid = GetStationIndex(t);
						for (const Station *st : _viewport_highlight_town->stations_near) {
							if (st->owner != _current_company) continue;
							if (sid == st->index) {
								add_tile(tx, ty, 1);
								break;
							}
						}
					}
				}
			}
		}

		out.reserve(tile_map.size());
		for (const auto &kv : tile_map) {
			Godot3DCoverageTile ct;
			ct.tx = static_cast<int32_t>(static_cast<uint32_t>(kv.first >> 32));
			ct.ty = static_cast<int32_t>(static_cast<uint32_t>(kv.first & 0xFFFFFFFFu));
			ct.kind = kv.second;
			out.push_back(ct);
		}
		std::sort(out.begin(), out.end(), [](const Godot3DCoverageTile &a, const Godot3DCoverageTile &b) {
			if (a.ty != b.ty) return a.ty < b.ty;
			return a.tx < b.tx;
		});
	});
}

void Godot3DCollectLabels(std::vector<Godot3DLabelData> &out, int max_labels)
{
	out.clear();
	if (max_labels <= 0) return;
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0 || _game_mode == GameMode::Menu) return;
		bool show_towns = _display_opt.Test(DisplayOption::ShowTownNames);
		bool show_stations = _display_opt.Test(DisplayOption::ShowStationNames) && !IsInvisibilitySet(TransparencyOption::Signs);
		bool show_waypoints = _display_opt.Test(DisplayOption::ShowWaypointNames) && !IsInvisibilitySet(TransparencyOption::Signs);
		bool show_signs = _display_opt.Test(DisplayOption::ShowSigns) && !IsInvisibilitySet(TransparencyOption::Signs);
		bool show_competitors = _display_opt.Test(DisplayOption::ShowCompetitorSigns);

		if (show_towns) {
			for (const Town *t : Town::Iterate()) {
				if (static_cast<int>(out.size()) >= max_labels) break;
				if (!IsValidTile(t->xy)) continue;
				Godot3DLabelData l;
				l.kind = Godot3DLabelData::Kind::Town;
				l.entity_id = static_cast<int32_t>(t->index.base());
				l.gx = static_cast<float>(TileX(t->xy)) + 0.5f;
				l.gz = static_cast<float>(TileY(t->xy)) + 0.5f;
				l.gy = static_cast<float>(TileHeight(t->xy)) * 0.5f + 2.0f;
				l.colour_rgb = 0xFFFFFFu;
				l.text = t->GetCachedName();
				out.push_back(std::move(l));
			}
		}
		if (show_stations || show_waypoints) {
			for (const BaseStation *st : BaseStation::Iterate()) {
				if (static_cast<int>(out.size()) >= max_labels) break;
				if (!IsValidTile(st->xy)) continue;
				bool is_station = Station::IsExpected(st);
				if (is_station ? !show_stations : !show_waypoints) continue;
				if (!show_competitors && _local_company != st->owner && st->owner != OWNER_NONE) continue;
				Godot3DLabelData l;
				l.kind = Godot3DLabelData::Kind::Station;
				l.entity_id = static_cast<int32_t>(st->index.base());
				l.gx = static_cast<float>(TileX(st->xy)) + 0.5f;
				l.gz = static_cast<float>(TileY(st->xy)) + 0.5f;
				l.gy = static_cast<float>(TileHeight(st->xy)) * 0.5f + 1.5f;
				l.colour_rgb = GetOwnerColorRGB(st->owner);
				l.text = st->GetCachedName();
				out.push_back(std::move(l));
			}
		}
		if (show_signs) {
			for (const Sign *si : Sign::Iterate()) {
				if (static_cast<int>(out.size()) >= max_labels) break;
				if (!show_competitors && _local_company != si->owner && si->owner != OWNER_DEITY) continue;
				Godot3DLabelData l;
				l.kind = Godot3DLabelData::Kind::Sign;
				l.entity_id = static_cast<int32_t>(si->index.base());
				l.gx = static_cast<float>(si->x) / static_cast<float>(TILE_SIZE);
				l.gz = static_cast<float>(si->y) / static_cast<float>(TILE_SIZE);
				l.gy = (static_cast<float>(si->z) / static_cast<float>(TILE_HEIGHT)) * 0.5f + 1.2f;
				l.colour_rgb = GetOwnerColorRGB(si->owner);
				l.text = si->name;
				out.push_back(std::move(l));
			}
		}
	});
}

static std::string FormatTextEffectText(const std::string &src, uint32_t &out_colour_rgb)
{
	out_colour_rgb = 0xFFFFFFu;
	bool color_set = false;
	std::string out;
	out.reserve(src.size() + 8);
	bool prev_arrow = false;

	for (char32_t c : Utf8View(src)) {
		if (c == SCC_GREEN) {
			if (!color_set || out_colour_rgb == 0xFFFFFFu) out_colour_rgb = 0x4EE88Eu;
			color_set = true;
			prev_arrow = false;
			continue;
		}
		if (c == SCC_RED) {
			if (!color_set || out_colour_rgb == 0xFFFFFFu) out_colour_rgb = 0xFF5C66u;
			color_set = true;
			prev_arrow = false;
			continue;
		}
		if (c == SCC_YELLOW) {
			if (!color_set || out_colour_rgb == 0xFFFFFFu) out_colour_rgb = 0xFFD84Du;
			color_set = true;
			prev_arrow = false;
			continue;
		}
		if (c == SCC_ORANGE) {
			if (!color_set || out_colour_rgb == 0xFFFFFFu) out_colour_rgb = 0xFFA84Au;
			color_set = true;
			prev_arrow = false;
			continue;
		}
		if (c == SCC_LTBLUE) {
			if (!color_set || out_colour_rgb == 0xFFFFFFu) out_colour_rgb = 0x68D0FFu;
			color_set = true;
			prev_arrow = false;
			continue;
		}
		if (c == SCC_WHITE) {
			if (!color_set) out_colour_rgb = 0xFFFFFFu;
			color_set = true;
			prev_arrow = false;
			continue;
		}
		if (c == SCC_UP_ARROW) {
			if (!prev_arrow) out.push_back(' ');
			out.append("\xE2\x96\xB2"); // U+25B2 ▲
			prev_arrow = true;
			continue;
		}
		if (c == SCC_DOWN_ARROW) {
			if (!prev_arrow) out.push_back(' ');
			out.append("\xE2\x96\xBC"); // U+25BC ▼
			prev_arrow = true;
			continue;
		}
		prev_arrow = false;

		if (c == SCC_LESS_THAN) {
			out.push_back('<');
		} else if (c == SCC_GREATER_THAN) {
			out.push_back('>');
		} else if (c >= 0xE000 && c <= 0xF8FF) {
			continue;
		} else if (c == '\r' || c == '\n' || c == '\t') {
			out.push_back(' ');
		} else if (c < 0x80) {
			out.push_back(static_cast<char>(c));
		} else if (c < 0x800) {
			out.push_back(static_cast<char>(0xC0 | (c >> 6)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		} else if (c < 0x10000) {
			out.push_back(static_cast<char>(0xE0 | (c >> 12)));
			out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		} else if (c <= 0x10FFFF) {
			out.push_back(static_cast<char>(0xF0 | (c >> 18)));
			out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
		}
	}
	return out;
}

void Godot3DCollectTextEffects(std::vector<Godot3DTextEffectData> &out, int max_effects)
{
	out.clear();
	if (max_effects <= 0) return;
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0 || _game_mode == GameMode::Menu) return;
		ForEachActiveTextEffect([&](int wx, int wy, int wz, TextEffectMode mode, uint8_t duration, uint8_t initial_duration, const std::string &decoded) {
			if (static_cast<int>(out.size()) >= max_effects) return;
			Godot3DTextEffectData d;
			d.kind = (mode == TextEffectMode::Rising) ? Godot3DTextEffectData::Kind::Rising : Godot3DTextEffectData::Kind::Loading;
			d.gx = static_cast<float>(wx) / static_cast<float>(TILE_SIZE);
			d.gz = static_cast<float>(wy) / static_cast<float>(TILE_SIZE);
			float base_gy = (static_cast<float>(wz) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
			if (mode == TextEffectMode::Rising) {
				d.progress = (initial_duration > 0) ? std::clamp(1.0f - static_cast<float>(duration) / static_cast<float>(initial_duration), 0.0f, 1.0f) : 0.0f;
				d.gy = base_gy + 0.9f + 1.8f * d.progress;
			} else {
				d.progress = 0.0f;
				d.gy = base_gy + 0.25f;
			}
			d.text = FormatTextEffectText(decoded, d.colour_rgb);
			if (!d.text.empty()) {
				out.push_back(std::move(d));
			}
		});
	});
}

void Godot3DSetPick(bool valid, int32_t tx, int32_t ty, int32_t world_x, int32_t world_y, int32_t vehicle_id)
{
	std::lock_guard<std::mutex> lock(_pick_state.mutex);
	_pick_state.valid = valid;
	_pick_state.tx = tx;
	_pick_state.ty = ty;
	_pick_state.world_x = world_x;
	_pick_state.world_y = world_y;
	_pick_state.vehicle_id = vehicle_id;
}

bool Godot3DGetPick(int32_t &tx, int32_t &ty, int32_t &world_x, int32_t &world_y, int32_t &vehicle_id)
{
	std::lock_guard<std::mutex> lock(_pick_state.mutex);
	if (!_pick_state.valid) return false;
	tx = _pick_state.tx;
	ty = _pick_state.ty;
	world_x = _pick_state.world_x;
	world_y = _pick_state.world_y;
	vehicle_id = _pick_state.vehicle_id;
	return true;
}

void Godot3DSetPickLabel(bool valid, Godot3DLabelData::Kind kind, int32_t entity_id)
{
	std::lock_guard<std::mutex> lock(_pick_state.mutex);
	_pick_state.label_valid = valid;
	_pick_state.label_kind = kind;
	_pick_state.label_id = entity_id;
}

bool Godot3DGetPickLabel(Godot3DLabelData::Kind &kind, int32_t &entity_id)
{
	std::lock_guard<std::mutex> lock(_pick_state.mutex);
	if (!_pick_state.label_valid || _pick_state.label_id < 0) return false;
	kind = _pick_state.label_kind;
	entity_id = _pick_state.label_id;
	return true;
}

bool Godot3DIsTownViewOpen(int32_t town_id)
{
	bool open = false;
	GodotVideoWithStateLock([&]() {
		if (town_id >= 0) {
			open = (FindWindowById(WindowClass::TownView, town_id) != nullptr);
		} else {
			for (const Window *w : Window::Iterate()) {
				if (w->window_class == WindowClass::TownView) {
					open = true;
					break;
				}
			}
		}
	});
	return open;
}

bool Godot3DIsPointOverUI(int screen_x, int screen_y)
{
	bool over_ui = false;
	GodotVideoWithStateLock([&]() {
		const Window *w = FindWindowFromPt(screen_x, screen_y);
		if (w != nullptr && w->window_class != WindowClass::MainWindow) {
			over_ui = true;
		}
	});
	return over_ui;
}

void Godot3DSyncViewportFocus(float gx, float gz, float distance)
{
	GodotVideoWithStateLock([&]() {
		if (_game_mode == GameMode::Menu) return;
		if (_godot_3d_camera_jump_pending.load()) return;
		Window *mw = GetMainWindow();
		if (mw == nullptr || mw->viewport == nullptr || Map::Size() == 0) return;
		if (mw->viewport->follow_vehicle == VehicleID::Invalid()) {
			int wx = std::clamp(static_cast<int>(std::lround(gx * static_cast<float>(TILE_SIZE))), 0, static_cast<int>(Map::SizeX() * TILE_SIZE - 1));
			int wy = std::clamp(static_cast<int>(std::lround(gz * static_cast<float>(TILE_SIZE))), 0, static_cast<int>(Map::SizeY() * TILE_SIZE - 1));
			int wz = GetSlopePixelZOutsideMap(wx, wy);
			Point pt = RemapCoords(wx, wy, wz);
			mw->viewport->scrollpos_x = pt.x - mw->viewport->virtual_width / 2;
			mw->viewport->scrollpos_y = pt.y - mw->viewport->virtual_height / 2;
			mw->viewport->dest_scrollpos_x = mw->viewport->scrollpos_x;
			mw->viewport->dest_scrollpos_y = mw->viewport->scrollpos_y;
		}

		ZoomLevel desired_zoom = ZoomLevel::Normal;
		if (distance <= 10.0f) desired_zoom = ZoomLevel::In4x;
		else if (distance <= 18.0f) desired_zoom = ZoomLevel::In2x;
		else if (distance <= 36.0f) desired_zoom = ZoomLevel::Normal;
		else if (distance <= 64.0f) desired_zoom = ZoomLevel::Out2x;
		else if (distance <= 100.0f) desired_zoom = ZoomLevel::Out4x;
		else desired_zoom = ZoomLevel::Out8x;

		desired_zoom = Clamp(desired_zoom, _settings_client.gui.zoom_min, _settings_client.gui.zoom_max);
		if (mw->viewport->zoom != desired_zoom) {
			mw->viewport->zoom = desired_zoom;
			mw->viewport->virtual_width = ScaleByZoom(mw->viewport->width, desired_zoom);
			mw->viewport->virtual_height = ScaleByZoom(mw->viewport->height, desired_zoom);
			mw->viewport->virtual_left = mw->viewport->scrollpos_x;
			mw->viewport->virtual_top = mw->viewport->scrollpos_y;
			mw->InvalidateData();
		}
	});
}

void Godot3DClearMainWindowRect(int left, int top, int right, int bottom)
{
	if (_screen.dst_ptr == nullptr) return;
	int l = std::max(0, left);
	int t = std::max(0, top);
	int r = std::min(_screen.width, right);
	int b = std::min(_screen.height, bottom);
	if (l >= r || t >= b) return;

	int count = r - l;
	if (BlitterFactory::GetCurrentBlitter()->GetScreenDepth() == 32) {
		uint32_t *base = reinterpret_cast<uint32_t *>(_screen.dst_ptr);
		for (int y = t; y < b; y++) {
			std::fill_n(base + static_cast<size_t>(y) * _screen.pitch + l, count, 0U);
		}
		if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
			uint8_t *anim = vd->GetAnimBuffer();
			int apitch = vd->GetAnimPitch();
			if (anim != nullptr && apitch > 0) {
				for (int y = t; y < b; y++) {
					std::fill_n(anim + static_cast<size_t>(y) * apitch + l, count, static_cast<uint8_t>(0));
				}
			}
		}
	} else {
		uint8_t *base = static_cast<uint8_t *>(_screen.dst_ptr);
		for (int y = t; y < b; y++) {
			std::fill_n(base + static_cast<size_t>(y) * _screen.pitch + l, count, static_cast<uint8_t>(0));
		}
	}
}

uint8_t Godot3DRegisterSubViewport(const void *win_ptr)
{
	if (win_ptr == nullptr) return 0;
	std::lock_guard<std::mutex> lock(_subvp_table.mutex);
	for (size_t i = 0; i < _subvp_table.slots.size(); i++) {
		if (_subvp_table.slots[i] == win_ptr) {
			return static_cast<uint8_t>(i + 1);
		}
	}
	for (size_t i = 0; i < _subvp_table.slots.size(); i++) {
		if (_subvp_table.slots[i] == nullptr) {
			_subvp_table.slots[i] = win_ptr;
			return static_cast<uint8_t>(i + 1);
		}
	}
	return 0;
}

void Godot3DClearSubViewportRect(uint8_t slot, int left, int top, int right, int bottom)
{
	if (_screen.dst_ptr == nullptr || slot == 0 || slot > GODOT_3D_MAX_SUBVIEWPORTS) return;
	int l = std::max(0, left);
	int t = std::max(0, top);
	int r = std::min(_screen.width, right);
	int b = std::min(_screen.height, bottom);
	if (l >= r || t >= b) return;

	int count = r - l;
	if (BlitterFactory::GetCurrentBlitter()->GetScreenDepth() == 32) {
		uint32_t tag_pixel = Colour(0, 0, 0, slot).data;
		uint32_t *base = reinterpret_cast<uint32_t *>(_screen.dst_ptr);
		for (int y = t; y < b; y++) {
			std::fill_n(base + static_cast<size_t>(y) * _screen.pitch + l, count, tag_pixel);
		}
		if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
			uint8_t *anim = vd->GetAnimBuffer();
			int apitch = vd->GetAnimPitch();
			if (anim != nullptr && apitch > 0) {
				for (int y = t; y < b; y++) {
					std::fill_n(anim + static_cast<size_t>(y) * apitch + l, count, static_cast<uint8_t>(0));
				}
			}
		}
	}
}

void Godot3DCollectSubViewports(std::vector<Godot3DSubViewportData> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;

		/* Reclaim stale window pointers. */
		{
			std::lock_guard<std::mutex> lock(_subvp_table.mutex);
			for (size_t i = 0; i < _subvp_table.slots.size(); i++) {
				const void *ptr = _subvp_table.slots[i];
				if (ptr == nullptr) continue;
				bool alive = false;
				for (const Window *w : Window::IterateFromBack()) {
					if (w == ptr && w->viewport != nullptr) {
						alive = true;
						break;
					}
				}
				if (!alive) _subvp_table.slots[i] = nullptr;
			}
		}

		for (const Window *w : Window::IterateFromBack()) {
			if (w == nullptr || w->window_class == WindowClass::MainWindow) continue;
			if (w->viewport == nullptr) continue;
			const ViewportData *vp = w->viewport.get();
			if (vp->width <= 0 || vp->height <= 0) continue;

			uint8_t slot = Godot3DRegisterSubViewport(w);
			if (slot == 0) continue;

			Godot3DSubViewportData sv{};
			sv.slot = slot;
			sv.left = vp->left;
			sv.top = vp->top;
			sv.width = vp->width;
			sv.height = vp->height;
			sv.is_vehicle_view = (w->window_class == WindowClass::VehicleView);
			sv.shaded_grey = (w->window_class == WindowClass::News);

			if (vp->follow_vehicle != VehicleID::Invalid()) {
				const Vehicle *v = Vehicle::GetIfValid(vp->follow_vehicle);
				if (v != nullptr) {
					sv.follow_vehicle_id = static_cast<int32_t>(v->index.base());
					sv.target_gx = static_cast<float>(v->x_pos) / static_cast<float>(TILE_SIZE);
					sv.target_gz = static_cast<float>(v->y_pos) / static_cast<float>(TILE_SIZE);
					sv.target_gy = (static_cast<float>(v->z_pos) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
				}
			}
			if (sv.follow_vehicle_id < 0) {
				Point center = InverseRemapCoords2(vp->scrollpos_x + vp->virtual_width / 2, vp->scrollpos_y + vp->virtual_height / 2, true);
				sv.target_gx = std::clamp(static_cast<float>(center.x) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(Map::SizeX()) - 0.5f);
				sv.target_gz = std::clamp(static_cast<float>(center.y) / static_cast<float>(TILE_SIZE), 0.5f, static_cast<float>(Map::SizeY()) - 0.5f);
				int z = GetSlopePixelZOutsideMap(center.x, center.y);
				sv.target_gy = (static_cast<float>(z) / static_cast<float>(TILE_HEIGHT)) * 0.5f;
			}

			int z_lvl = static_cast<int>(vp->zoom);
			float base_dist = sv.is_vehicle_view ? 7.5f : 15.0f;
			sv.zoom_distance = base_dist * std::pow(1.45f, static_cast<float>(std::clamp(z_lvl, 0, 5)));
			out.push_back(sv);
		}
	});
}

bool Godot3DOpenFirstVehicleWindow()
{
	bool opened = false;
	GodotVideoWithStateLock([&]() {
		for (const Vehicle *v : Vehicle::Iterate()) {
			if (!v->IsPrimaryVehicle()) continue;
			if (v->vehstatus.Test(VehState::Hidden)) continue;
			ShowVehicleViewWindow(v);
			opened = true;
			break;
		}
	});
	return opened;
}

void Godot3DCollectIndustries(std::vector<Godot3DIndustryInfo> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		for (const Industry *ind : Industry::Iterate()) {
			if (!IsValidTile(ind->location.tile)) continue;
			Godot3DIndustryInfo info;
			info.type = static_cast<uint16_t>(ind->type);
			info.tx = static_cast<int32_t>(TileX(ind->location.tile));
			info.ty = static_cast<int32_t>(TileY(ind->location.tile));
			info.width = static_cast<int32_t>(std::max<uint16_t>(ind->location.w, 1));
			info.height = static_cast<int32_t>(std::max<uint16_t>(ind->location.h, 1));
			info.name = ind->GetCachedName();
			out.push_back(std::move(info));
		}
	});
}

void Godot3DCollectTransportSamples(std::vector<Godot3DTransportSample> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		uint32_t sx = Map::SizeX();
		uint32_t sy = Map::SizeY();

		auto count_kind = [&](const char *k) -> int {
			int c = 0;
			for (const auto &s : out) {
				if (s.kind == k) c++;
			}
			return c;
		};
		auto add_sample = [&](const char *k, int32_t tx, int32_t ty, int limit = 2) {
			if (count_kind(k) >= limit) return;
			for (const auto &s : out) {
				if (s.kind == k && std::abs(s.tx - tx) + std::abs(s.ty - ty) < 6) return;
			}
			out.push_back(Godot3DTransportSample{k, tx, ty});
		};

		for (const Station *st : Station::Iterate()) {
			if (!st->facilities.Test(StationFacility::Airport)) continue;
			if (!IsValidTile(st->airport.tile) || st->airport.w == 0 || st->airport.h == 0) continue;
			int32_t cx = static_cast<int32_t>(TileX(st->airport.tile) + st->airport.w / 2);
			int32_t cy = static_cast<int32_t>(TileY(st->airport.tile) + st->airport.h / 2);
			if (st->airport.w == 1 && st->airport.h == 1) {
				add_sample("heliport", cx, cy, 2);
			} else {
				add_sample("airport", cx, cy, 4);
			}
		}

		for (uint32_t ty = 1; ty + 1 < sy; ty++) {
			for (uint32_t tx = 1; tx + 1 < sx; tx++) {
				Tile tile = TileXY(tx, ty);
				TileType tt = GetTileType(tile);
				if (tt == TileType::Railway) {
					if (IsRailDepot(tile)) {
						add_sample("rail_depot", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
					} else {
						TrackBits tb = GetTrackBits(tile);
						uint8_t bits = tb.base();
						int bit_cnt = 0;
						for (int i = 0; i < 6; i++) {
							if ((bits & (1U << i)) != 0) bit_cnt++;
						}
						if (bit_cnt >= 2) {
							add_sample("rail_junction", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 3);
						}
						if ((bits & 0x3C) != 0) { // Upper/Lower/Left/Right
							bool has_ortho_nbr = false;
							static constexpr int8_t dx[4] = {-1, 0, 1, 0};
							static constexpr int8_t dy[4] = {0, 1, 0, -1};
							for (int d = 0; d < 4; d++) {
								Tile nt = TileXY(static_cast<uint32_t>(static_cast<int32_t>(tx) + dx[d]),
								                 static_cast<uint32_t>(static_cast<int32_t>(ty) + dy[d]));
								if (IsTileType(nt, TileType::Railway) && !IsRailDepot(nt)) {
									if ((GetTrackBits(nt).base() & 0x03) != 0) has_ortho_nbr = true;
								}
							}
							if (has_ortho_nbr) {
								add_sample("rail_corner", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 3);
							} else {
								add_sample("rail_diag_run", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 3);
							}
						}
					}
				} else if (tt == TileType::Road) {
					if (IsRoadDepot(tile)) {
						add_sample("road_depot", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
					} else if (IsLevelCrossing(tile)) {
						add_sample("level_crossing", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
					} else if (IsNormalRoad(tile)) {
						uint8_t rb = (HasRoadTypeRoad(tile) ? GetRoadBits(tile, RoadTramType::Road).base() : 0) |
						             (HasRoadTypeTram(tile) ? GetRoadBits(tile, RoadTramType::Tram).base() : 0);
						int cnt = 0;
						for (int i = 0; i < 4; i++) {
							if ((rb & (1U << i)) != 0) cnt++;
						}
						if (cnt == 4) {
							add_sample("road_cross", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
						} else if (cnt == 3) {
							add_sample("road_tjunction", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
						} else if (cnt == 2 && rb != ROAD_X.base() && rb != ROAD_Y.base()) {
							add_sample("road_corner", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 3);
						}
					}
				} else if (tt == TileType::Station) {
					StationType st = GetStationType(tile);
					if (st == StationType::Truck || st == StationType::Bus || st == StationType::RoadWaypoint) {
						add_sample("road_stop", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
					}
				} else if (tt == TileType::TunnelBridge) {
					TransportType btt = GetTunnelBridgeTransportType(tile);
					if (IsBridge(tile)) {
						if (btt == TransportType::Rail) add_sample("rail_bridge", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 3);
						else if (btt == TransportType::Road) add_sample("road_bridge", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 3);
					} else {
						if (btt == TransportType::Rail) add_sample("rail_tunnel", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
						else if (btt == TransportType::Road) add_sample("road_tunnel", static_cast<int32_t>(tx), static_cast<int32_t>(ty), 2);
					}
				}
			}
		}
	});
}

void Godot3DCollectHouseSamples(std::vector<Godot3DHouseSample> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (Map::Size() == 0) return;
		uint32_t sx = Map::SizeX();
		uint32_t sy = Map::SizeY();

		std::array<int, 24> kind_counts{};
		std::array<uint32_t, 24> seen_masks{};

		for (uint32_t ty = 1; ty + 1 < sy; ty++) {
			for (uint32_t tx = 1; tx + 1 < sx; tx++) {
				Tile tile = TileXY(tx, ty);
				if (!IsTileType(tile, TileType::House)) continue;

				HouseID north_hid = 0;
				Tile north_tile = ResolveHouseNorthTile(tile, north_hid);
				if (static_cast<TileIndex>(north_tile) != static_cast<TileIndex>(tile)) continue;

				Godot3DHouseKind hk = ClassifyHouseKind(north_hid);
				uint8_t era = ComputeHouseEra(tile, HouseSpec::Get(north_hid));
				uint8_t style = GetHouseRandomBits(tile);
				uint8_t design = Godot3DSelectHouseDesign(hk, static_cast<uint16_t>(north_hid), era, style, static_cast<int>(tx), static_cast<int>(ty));

				size_t kidx = static_cast<size_t>(hk);
				int cap = (hk == Godot3DHouseKind::SuburbanHouse || hk == Godot3DHouseKind::OldHouse ||
				           hk == Godot3DHouseKind::TownHouse || hk == Godot3DHouseKind::ShopsAndOffices ||
				           hk == Godot3DHouseKind::Flats || hk == Godot3DHouseKind::OfficeTall ||
				           hk == Godot3DHouseKind::OfficeMedium) ? 14 : 6;
				uint32_t bit = 1u << (design & 31U);
				bool is_new_design = (seen_masks[kidx] & bit) == 0;
				if (!is_new_design && kind_counts[kidx] >= cap) continue;
				if (kind_counts[kidx] >= 24) continue;
				seen_masks[kidx] |= bit;
				kind_counts[kidx]++;

				Godot3DHouseSample hs;
				hs.kind = Godot3DHouseKindName(hk);
				hs.tx = static_cast<int32_t>(tx);
				hs.ty = static_cast<int32_t>(ty);
				hs.era = era;
				hs.style = style;
				hs.house_id = static_cast<uint16_t>(north_hid);
				hs.design = design;
				out.push_back(std::move(hs));
			}
		}
	});
}

bool Godot3DStartNewGame(int climate, uint32_t seed)
{
	GodotVideoWithStateLock([&]() {
		ClearPendingPresetMapNewGame();
		int c = std::clamp(climate, 0, 3);
		_settings_newgame.game_creation.landscape = static_cast<LandscapeType>(c);
		_settings_newgame.game_creation.map_x = 8; // 256
		_settings_newgame.game_creation.map_y = 8; // 256
		_settings_newgame.difficulty.industry_density = IndustryDensity::Normal;
		StartNewGameWithoutGUI(seed);
	});
	return true;
}

void Godot3DGetPresetMaps(std::vector<Godot3DPresetMapInfo> &out)
{
	out.clear();
	for (const PresetMapDescriptor &d : GetPresetMapCatalog()) {
		Godot3DPresetMapInfo info;
		info.id = d.id;
		info.name = d.name;
		info.subtitle = d.subtitle;
		info.description = d.description;
		info.size_x = static_cast<int32_t>(d.size_x);
		info.size_y = static_cast<int32_t>(d.size_y);
		info.default_year = static_cast<int32_t>(d.default_year);
		info.available = d.available;
		out.push_back(std::move(info));
	}
}

bool Godot3DGetPresetMapPreviewRGBA(const std::string &preset_id, int32_t &out_w, int32_t &out_h, std::vector<uint8_t> &rgba)
{
	return LoadPresetMapPreviewRGBA(preset_id, out_w, out_h, rgba);
}

bool Godot3DStartPresetMap(const std::string &preset_id, int32_t start_year, int32_t industry_density)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (!RequestPresetMapNewGame(preset_id, start_year, industry_density)) return;
		_is_network_server = false;
		StartNewGameWithoutGUI(1990);
		ok = true;
	});
	return ok;
}

bool Godot3DStartCustomNewGame(int32_t climate, int32_t size_x_pow, int32_t size_y_pow, int32_t start_year, int32_t industry_density, uint32_t seed)
{
	GodotVideoWithStateLock([&]() {
		ClearPendingPresetMapNewGame();
		_settings_newgame.game_creation.landscape = static_cast<LandscapeType>(std::clamp(climate, 0, 3));
		_settings_newgame.game_creation.map_x = static_cast<uint8_t>(std::clamp(size_x_pow, 6, 11));
		_settings_newgame.game_creation.map_y = static_cast<uint8_t>(std::clamp(size_y_pow, 6, 11));
		_settings_newgame.game_creation.starting_year = TimerGameCalendar::Year{std::clamp(start_year, 1950, 2050)};
		_settings_newgame.difficulty.industry_density = static_cast<IndustryDensity>(std::clamp(industry_density, 0, 5));
		_is_network_server = false;
		StartNewGameWithoutGUI(seed == 0 ? GENERATE_NEW_SEED : seed);
	});
	return true;
}

bool Godot3DSetupUrbanistDemo(Godot3DUrbanistDemoInfo &out)
{
	out = Godot3DUrbanistDemoInfo{};
	GodotVideoWithStateLock([&]() {
		Town *best_town = nullptr;
		int best_score = -1;
		for (Town *t : Town::Iterate()) {
			int paved_roads = 0;
			int houses = 0;
			for (TileIndex tile : SpiralTileSequence(t->xy, 13)) {
				if (!IsValidTile(tile)) continue;
				if (IsTileType(tile, TileType::Road) && IsNormalRoad(tile) && !IsRoadDepot(tile) && !IsLevelCrossing(tile) && GetRoadside(tile) >= Roadside::Paved) {
					paved_roads++;
				} else if (IsTileType(tile, TileType::House) && GetTownIndex(tile) == t->index) {
					houses++;
				}
			}
			int score = (houses > 0 && paved_roads > 0) ? (paved_roads * 4 + houses) : 0;
			if (score > best_score) {
				best_score = score;
				best_town = t;
			}
		}
		if (best_town == nullptr || best_score <= 0) return;

		out.town_id = static_cast<int32_t>(best_town->index.base());
		uint32_t best_tram_dist = UINT32_MAX;
		for (TileIndex tile : SpiralTileSequence(best_town->xy, 15)) {
			if (!IsValidTile(tile)) continue;
			if (IsTileType(tile, TileType::Road) && IsNormalRoad(tile) && !IsRoadDepot(tile) && !IsLevelCrossing(tile)) {
				RoadBits rb = GetRoadBits(tile, RoadTramType::Road);
				if (rb.Any() && GetRoadside(tile) >= Roadside::Paved) {
					SetRoadType(tile, RoadTramType::Tram, ROADTYPE_TRAM);
					SetRoadBits(tile, rb, RoadTramType::Tram);
					SetRoadOwner(tile, RoadTramType::Tram, OWNER_NONE);
					MarkTileDirtyByTile(tile);
					out.tram_tiles_count++;

					uint32_t d = DistanceSquare(tile, best_town->xy);
					bool has_curve_or_junc = rb.Count() != 2 || !((rb == ROAD_X) || (rb == ROAD_Y));
					uint32_t score_d = has_curve_or_junc ? d : (d + 100);
					if (out.tram_tx < 0 || score_d < best_tram_dist) {
						best_tram_dist = score_d;
						out.tram_tx = static_cast<int32_t>(TileX(tile));
						out.tram_ty = static_cast<int32_t>(TileY(tile));
					}
				}
			} else if (out.house_tx < 0 && IsTileType(tile, TileType::House) && GetTownIndex(tile) == best_town->index) {
				HouseID hid = GetHouseType(tile);
				Tile north = ResolveHouseNorthTile(tile, hid);
				if (!IsHousePlayerProtected(north)) {
					out.house_tx = static_cast<int32_t>(TileX(north));
					out.house_ty = static_cast<int32_t>(TileY(north));
				}
			}
		}
		if (out.tram_tiles_count > 0) {
			Godot3DNotifyMapChanged();
		}
	});
	return out.tram_tiles_count > 0 && out.house_tx >= 0;
}

int32_t Godot3DOpenUrbanistWindow(int32_t mode, int32_t arg1, int32_t arg2)
{
	int32_t result = 0;
	GodotVideoWithStateLock([&]() {
		Company *first_comp = nullptr;
		for (Company *c : Company::Iterate()) {
			first_comp = c;
			break;
		}
		CompanyID act_cid = (first_comp != nullptr) ? first_comp->index : CompanyID(0);
		if (_local_company == COMPANY_SPECTATOR && first_comp != nullptr) {
			SetLocalCompany(act_cid);
		}
		Backup<CompanyID> cur_company(_current_company, _local_company != COMPANY_SPECTATOR ? _local_company : act_cid);

		if (mode == 0) {
			TileIndex tile = TileXY(arg1, arg2);
			CloseNonVitalWindows();
			ShowLandInfo(tile);
			result = IsTileType(tile, TileType::House) && IsHousePlayerProtected(tile) ? 1 : 0;
		} else if (mode == 1) {
			TileIndex tile = TileXY(arg1, arg2);
			Command<Commands::ToggleHouseProtection>::Do(DoCommandFlag::Execute, tile);
			CloseNonVitalWindows();
			ShowLandInfo(tile);
			result = IsTileType(tile, TileType::House) && IsHousePlayerProtected(tile) ? 1 : 0;
		} else if (mode == 2) {
			Town *t = Town::GetIfValid(TownID(arg1));
			if (t != nullptr) {
				CloseNonVitalWindows();
				ShowTownAuthorityWindow(t->index.base());
				result = 1;
			}
		} else if (mode == 3) {
			Town *t = Town::GetIfValid(TownID(arg1));
			if (t != nullptr) {
				if (Company *c = Company::GetIfValid(_current_company); c != nullptr && c->money < 1000000) {
					c->money = 1000000;
				}
				Command<Commands::TownAction>::Do(DoCommandFlag::Execute, t->index, TownAction::ProtectHistoricCore);
				int32_t protected_count = 0;
				for (TileIndex tile : Map::Iterate()) {
					if (IsTileType(tile, TileType::House) && GetTownIndex(tile) == t->index && IsHousePlayerProtected(tile)) {
						protected_count++;
					}
				}
				result = protected_count;
			}
		} else if (mode == 4 || mode == 5) {
			/* mode == 4: Build a real tram depot adjacent to tram tracks around (arg1, arg2), buy & start built-in trams.
			 * mode == 5: Find existing tram depot around (arg1, arg2) and open ShowBuildVehicleWindow(depot, Road). */
			if (Company *c = Company::GetIfValid(_current_company); c != nullptr) {
				if (c->money < 5000000) c->money = 5000000;
				c->avail_roadtypes = GetCompanyRoadTypes(c->index);
			}
			TileIndex center_tile = TileXY(arg1, arg2);
			TileIndex depot_tile = INVALID_TILE;
			if (mode == 5) {
				for (TileIndex t : SpiralTileSequence(center_tile, 12)) {
					if (IsValidTile(t) && IsTileType(t, TileType::Road) && IsRoadDepot(t) && HasRoadTypeTram(t)) {
						depot_tile = t;
						break;
					}
				}
				if (depot_tile != INVALID_TILE) {
					CloseNonVitalWindows();
					ShowBuildVehicleWindow(depot_tile, VehicleType::Road);
					result = 1;
				}
			} else {
				TileIndex connect_road = INVALID_TILE;
				DiagDirection connect_dir = DiagDirection::End;
				for (TileIndex t : SpiralTileSequence(center_tile, 19)) {
					if (!IsValidTile(t) || !IsTileType(t, TileType::Road) || !IsNormalRoad(t) || !HasRoadTypeTram(t)) continue;
					for (DiagDirection dd : EnumRange(DiagDirection::End)) {
						TileIndex adj = TileAddByDiagDir(t, dd);
						if (!IsValidTile(adj) || IsTileType(adj, TileType::Void)) continue;
						if (!IsTileType(adj, TileType::Clear) && !IsTileType(adj, TileType::Trees)) continue;
						if (IsBridgeAbove(adj)) continue;
						CommandCost probe = Command<Commands::BuildRoadDepot>::Do(DoCommandFlags{}, adj, ROADTYPE_TRAM, ReverseDiagDir(dd));
						if (probe.Succeeded()) {
							depot_tile = adj;
							connect_road = t;
							connect_dir = dd;
							break;
						}
					}
					if (depot_tile != INVALID_TILE) break;
				}
				if (depot_tile == INVALID_TILE) {
					Debug(Facility::Misc, Severity::Error, "URBANIST mode4: no valid tram depot site near ({},{})", arg1, arg2);
				} else {
					RoadBits rb = GetRoadBits(connect_road, RoadTramType::Tram) | DiagDirToRoadBits(connect_dir);
					SetRoadBits(connect_road, rb, RoadTramType::Tram);
					MarkTileDirtyByTile(connect_road);
					CommandCost build_depot = Command<Commands::BuildRoadDepot>::Do(DoCommandFlag::Execute, depot_tile, ROADTYPE_TRAM, ReverseDiagDir(connect_dir));
					if (build_depot.Failed()) {
						Debug(Facility::Misc, Severity::Error, "URBANIST mode4: BuildRoadDepot failed at ({},{})", TileX(depot_tile), TileY(depot_tile));
					} else {
						int built = 0;
						for (Engine *e : Engine::IterateType(VehicleType::Road)) {
							if (!e->IsEnabled()) continue;
							if (e->VehInfo<RoadVehicleInfo>().roadtype != ROADTYPE_TRAM) continue;
							if (!IsEngineBuildable(e->index, VehicleType::Road, _current_company)) continue;
							auto res = Command<Commands::BuildVehicle>::Do(DoCommandFlag::Execute, depot_tile, e->index, true, INVALID_CARGO, ClientID::Invalid);
							if (std::get<0>(res).Succeeded()) {
								VehicleID vid = std::get<1>(res);
								Command<Commands::StartStopVehicle>::Do(DoCommandFlag::Execute, vid, false);
								built++;
								if (built >= 3) break;
							} else {
								Debug(Facility::Misc, Severity::Error, "URBANIST mode4: BuildVehicle failed for engine {}", e->index.base());
							}
						}
						Godot3DNotifyMapChanged();
						result = built;
					}
				}
			}
		} else if (mode == 6) {
			/* mode == 6: Build a grass-inlaid tram-only corridor extending outside town arg1,
			 * connected via ROADTYPE_TRAM onto an edge town road tile. Returns packed (tx | (ty << 16)) of first outside tile. */
			Town *t = Town::GetIfValid(TownID(arg1));
			if (t != nullptr) {
				if (Company *c = Company::GetIfValid(_current_company); c != nullptr) {
					if (c->money < 5000000) c->money = 5000000;
					c->avail_roadtypes = GetCompanyRoadTypes(c->index);
				}
				for (TileIndex rtile : SpiralTileSequence(t->xy, 17)) {
					if (!IsValidTile(rtile) || !IsTileType(rtile, TileType::Road) || !IsNormalRoad(rtile) || !HasRoadTypeRoad(rtile)) continue;
					for (DiagDirection dd : EnumRange(DiagDirection::End)) {
						TileIndex t1 = TileAddByDiagDir(rtile, dd);
						TileIndex t2 = IsValidTile(t1) ? TileAddByDiagDir(t1, dd) : INVALID_TILE;
						TileIndex t3 = IsValidTile(t2) ? TileAddByDiagDir(t2, dd) : INVALID_TILE;
						if (!IsValidTile(t1) || !IsValidTile(t2) || !IsValidTile(t3)) continue;
						auto is_open_land = [](TileIndex ti) {
							return (IsTileType(ti, TileType::Clear) || IsTileType(ti, TileType::Trees)) && !HasTileWaterGround(ti) && !IsBridgeAbove(ti);
						};
						if (!is_open_land(t1) || !is_open_land(t2) || !is_open_land(t3)) continue;

						RoadBits fwd_rb = DiagDirToRoadBits(dd);
						RoadBits back_rb = DiagDirToRoadBits(ReverseDiagDir(dd));
						RoadBits straight_rb = fwd_rb | back_rb;
						DiagDirection turn_dd = ChangeDiagDir(dd, DiagDirDiff::Right90);
						TileIndex t4 = TileAddByDiagDir(t3, turn_dd);
						bool can_turn = IsValidTile(t4) && is_open_land(t4) &&
								Command<Commands::BuildRoad>::Do(DoCommandFlags{}, t3, back_rb | DiagDirToRoadBits(turn_dd), ROADTYPE_TRAM, {}, {}).Succeeded() &&
								Command<Commands::BuildRoad>::Do(DoCommandFlags{}, t4, DiagDirToRoadBits(ReverseDiagDir(turn_dd)), ROADTYPE_TRAM, {}, {}).Succeeded();

						if (Command<Commands::BuildRoad>::Do(DoCommandFlags{}, rtile, fwd_rb, ROADTYPE_TRAM, {}, {}).Failed()) continue;
						if (Command<Commands::BuildRoad>::Do(DoCommandFlags{}, t1, straight_rb, ROADTYPE_TRAM, {}, {}).Failed()) continue;
						if (Command<Commands::BuildRoad>::Do(DoCommandFlags{}, t2, straight_rb, ROADTYPE_TRAM, {}, {}).Failed()) continue;
						if (!can_turn && Command<Commands::BuildRoad>::Do(DoCommandFlags{}, t3, back_rb, ROADTYPE_TRAM, {}, {}).Failed()) continue;

						Command<Commands::BuildRoad>::Do(DoCommandFlag::Execute, rtile, fwd_rb, ROADTYPE_TRAM, {}, {});
						Command<Commands::BuildRoad>::Do(DoCommandFlag::Execute, t1, straight_rb, ROADTYPE_TRAM, {}, {});
						Command<Commands::BuildRoad>::Do(DoCommandFlag::Execute, t2, straight_rb, ROADTYPE_TRAM, {}, {});
						if (can_turn) {
							Command<Commands::BuildRoad>::Do(DoCommandFlag::Execute, t3, back_rb | DiagDirToRoadBits(turn_dd), ROADTYPE_TRAM, {}, {});
							Command<Commands::BuildRoad>::Do(DoCommandFlag::Execute, t4, DiagDirToRoadBits(ReverseDiagDir(turn_dd)), ROADTYPE_TRAM, {}, {});
						} else {
							Command<Commands::BuildRoad>::Do(DoCommandFlag::Execute, t3, back_rb, ROADTYPE_TRAM, {}, {});
						}
						Godot3DNotifyMapChanged();
						result = static_cast<int32_t>(TileX(t1) | (TileY(t1) << 16));
						break;
					}
					if (result != 0) break;
				}
			}
		} else if (mode == 7) {
			/* mode == 7: Expand town arg1 using real CmdExpandTown and count converted road+tram tiles around packed arg2. */
			Town *t = Town::GetIfValid(TownID(arg1));
			if (t != nullptr) {
				Backup<CompanyID> deity(_current_company, OWNER_DEITY);
				Command<Commands::ExpandTown>::Do(DoCommandFlag::Execute, t->index, 50, TownExpandModes{TownExpandMode::Buildings, TownExpandMode::Roads});
				deity.Restore();
				Godot3DNotifyMapChanged();
				TileIndex anchor = TileXY(arg2 & 0xFFFF, (arg2 >> 16) & 0xFFFF);
				for (TileIndex ti : SpiralTileSequence(anchor, 5)) {
					if (IsValidTile(ti) && IsTileType(ti, TileType::Road) && IsNormalRoad(ti) && HasRoadTypeRoad(ti) && HasRoadTypeTram(ti)) {
						result++;
					}
				}
			}
		} else if (mode == 8) {
			/* mode == 8: Query tile (arg1, arg2) road/tram bitmask: bit 0 = HasRoadTypeRoad, bit 1 = HasRoadTypeTram. */
			TileIndex tile = TileXY(arg1, arg2);
			if (IsValidTile(tile) && IsTileType(tile, TileType::Road)) {
				if (HasRoadTypeRoad(tile)) result |= 1;
				if (HasRoadTypeTram(tile)) result |= 2;
			}
		}
		cur_company.Restore();
	});
	return result;
}

static CompanyID ResolveActiveMetroCompany()
{
	if (Company::IsValidID(_local_company)) return _local_company;
	for (const Company *c : Company::Iterate()) {
		if (!c->is_ai) return c->index;
	}
	for (const Company *c : Company::Iterate()) {
		return c->index;
	}
	return CompanyID::Invalid();
}

static void FillMetroTrainData(const MetroSystem &ms, const MetroTrain &tr, Godot3DMetroTrainData &d)
{
	const MetroTrainSpec &sp = GetMetroTrainSpec(tr.model);
	const MetroLine *l = ms.FindLine(tr.line_id);
	d.id = static_cast<int32_t>(tr.id);
	d.line_id = static_cast<int32_t>(tr.line_id);
	d.model = static_cast<uint8_t>(tr.model);
	d.line_color = (l != nullptr) ? l->color_index : 0;
	d.num_cars = sp.num_cars;
	d.level = tr.level;
	d.gx = tr.world_x;
	d.gy = tr.world_y;
	d.gz = tr.world_z;
	d.yaw_rad = tr.yaw_rad;
	d.pitch_rad = tr.pitch_rad;
	d.passengers = tr.passengers;
	d.capacity = tr.capacity;
	d.at_station = tr.at_station;
	d.stopped = tr.stopped;
	d.reverse_dir = tr.reverse_dir;
	d.speed_kmh = tr.stopped ? 0 : tr.current_speed_kmh;
	d.max_speed_kmh = sp.speed_kmh;
	d.profit_this_year = tr.profit_this_year.base();
	d.profit_last_year = tr.profit_last_year.base();
	d.run_cost_per_year = sp.run_cost_per_year.base();
	d.line_name = (l != nullptr) ? l->name : "Unassigned";
	d.line_is_loop = (l != nullptr) ? l->is_loop : false;
	d.model_name = sp.name;
	d.custom_name = tr.custom_name;

	if (const Station *cur_st = Station::GetIfValid(tr.current_station); cur_st != nullptr) {
		d.current_station_name = cur_st->GetCachedName();
	}

	d.stop_names.clear();
	d.next_stop_index = -1;
	StationID next_sid = StationID::Invalid();

	if (l != nullptr) {
		d.stop_names.reserve(l->stops.size());
		for (StationID sid : l->stops) {
			if (const Station *st = Station::GetIfValid(sid); st != nullptr) {
				d.stop_names.push_back(st->GetCachedName());
			} else {
				d.stop_names.push_back("Station");
			}
		}

		if (tr.at_station && tr.current_station != StationID::Invalid()) {
			next_sid = tr.current_station;
		} else if (l->path_valid && l->cached_path.size() >= 2 && !l->stops.empty()) {
			uint32_t n = static_cast<uint32_t>(l->cached_path.size());
			uint32_t idx = std::min(tr.path_index, n - 1);
			bool rev = tr.reverse_dir;
			for (uint32_t step = 0; step < n * 2; step++) {
				const MetroNode &nd = l->cached_path[idx];
				const MetroCell &mc = ms.GetCellConst(nd.tile, nd.level);
				if (mc.kind == MetroCellKind::Station && mc.station_id != StationID::Invalid() &&
						mc.station_id != tr.last_stop_station &&
						std::find(l->stops.begin(), l->stops.end(), mc.station_id) != l->stops.end()) {
					next_sid = mc.station_id;
					break;
				}
				if (!rev) {
					if (idx + 1 < n) idx++;
					else if (l->is_loop) idx = 0;
					else { rev = true; if (idx > 0) idx--; }
				} else {
					if (idx > 0) idx--;
					else { rev = false; if (n > 1) idx = 1; }
				}
			}
		}

		if (next_sid != StationID::Invalid()) {
			if (const Station *nst = Station::GetIfValid(next_sid); nst != nullptr) {
				d.next_station_name = nst->GetCachedName();
				if (IsValidTile(nst->xy)) {
					d.next_station_tx = static_cast<int32_t>(TileX(nst->xy));
					d.next_station_ty = static_cast<int32_t>(TileY(nst->xy));
				}
			}
			for (size_t i = 0; i < l->stops.size(); i++) {
				if (l->stops[i] == next_sid) {
					d.next_stop_index = static_cast<int32_t>(i);
					break;
				}
			}
		}
	}

	if (tr.stopped) {
		d.status_text = "Stopped";
	} else if (tr.at_station && !d.current_station_name.empty()) {
		d.status_text = "Loading at " + d.current_station_name;
	} else if (!d.next_station_name.empty()) {
		d.status_text = fmt::format("{} km/h · Heading to {}", d.speed_kmh, d.next_station_name);
	} else {
		d.status_text = (d.speed_kmh > 0) ? fmt::format("{} km/h · In Service", d.speed_kmh) : "In Service";
	}
}

void Godot3DGetMetroTrains(std::vector<Godot3DMetroTrainData> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		const MetroSystem &ms = GetMetroSystem();
		for (const MetroTrain &tr : ms.GetTrains()) {
			Godot3DMetroTrainData d;
			FillMetroTrainData(ms, tr, d);
			out.push_back(std::move(d));
		}
	});
}

bool Godot3DGetMetroTrainInfo(int32_t train_id, Godot3DMetroTrainData &out)
{
	bool found = false;
	GodotVideoWithStateLock([&]() {
		const MetroSystem &ms = GetMetroSystem();
		const MetroTrain *tr = ms.FindTrain(static_cast<uint16_t>(std::max(0, train_id)));
		if (tr == nullptr) return;
		FillMetroTrainData(ms, *tr, out);
		found = true;
	});
	return found;
}

void Godot3DGetMetroLines(std::vector<Godot3DMetroLineSummary> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		const MetroSystem &ms = GetMetroSystem();
		for (const MetroLine &l : ms.GetLines()) {
			Godot3DMetroLineSummary s;
			s.id = static_cast<int32_t>(l.id);
			s.name = l.name;
			s.color_index = l.color_index;
			s.is_loop = l.is_loop;
			s.path_valid = l.path_valid;
			s.riders_this_month = l.riders_this_month;
			s.profit_this_month = l.profit_this_month.base();
			for (const MetroTrain &tr : ms.GetTrains()) {
				if (tr.line_id == l.id) s.train_count++;
			}
			for (StationID sid : l.stops) {
				s.stop_ids.push_back(static_cast<int32_t>(sid.base()));
				const Station *st = Station::GetIfValid(sid);
				if (st != nullptr) {
					s.stop_names.push_back(st->GetCachedName());
				} else {
					s.stop_names.push_back("Station");
				}
			}
			out.push_back(std::move(s));
		}
	});
}

void Godot3DGetMetroCatalog(std::vector<Godot3DMetroCatalogEntry> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		int cur_year = TimerGameCalendar::year.base();
		for (uint8_t m = 0; m < static_cast<uint8_t>(MetroTrainModel::End); m++) {
			const MetroTrainSpec &sp = GetMetroTrainSpec(static_cast<MetroTrainModel>(m));
			Godot3DMetroCatalogEntry e;
			e.model = m;
			e.name = sp.name;
			e.intro_year = sp.intro_year;
			e.available = (cur_year >= sp.intro_year);
			e.capacity = sp.capacity;
			e.speed_kmh = sp.speed_kmh;
			e.num_cars = sp.num_cars;
			e.buy_cost = sp.buy_cost.base();
			e.run_cost = sp.run_cost_per_year.base();
			out.push_back(std::move(e));
		}
	});
}

int32_t Godot3DGetMetroStationAtTile(int32_t tx, int32_t ty, int32_t level)
{
	int32_t res = -1;
	GodotVideoWithStateLock([&]() {
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) return;
		TileIndex tile = TileXY(tx, ty);
		const MetroSystem &ms = GetMetroSystem();
		if (level >= 0 && level < METRO_NUM_LEVELS) {
			StationID sid = ms.GetStationAtTileOnLevel(tile, static_cast<uint8_t>(level));
			if (sid != StationID::Invalid()) {
				res = static_cast<int32_t>(sid.base());
				return;
			}
		}
		auto sts = ms.GetStationsAtTile(tile);
		if (!sts.empty()) res = static_cast<int32_t>(sts.front().base());
	});
	return res;
}

bool Godot3DHasMetroDepotAtTile(int32_t tx, int32_t ty, int32_t level)
{
	bool found = false;
	GodotVideoWithStateLock([&]() {
		const MetroSystem &ms = GetMetroSystem();
		if (!ms.IsInitialized() || level < 0 || level >= METRO_NUM_LEVELS) return;
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) return;
		TileIndex tile = TileXY(tx, ty);
		found = (ms.GetCellConst(tile, static_cast<uint8_t>(level)).kind == MetroCellKind::Depot);
	});
	return found;
}

void Godot3DGetMetroTileCatchment(int32_t tx, int32_t ty, int32_t axis, int32_t length, std::vector<Godot3DCoverageTile> &out)
{
	out.clear();
	GodotVideoWithStateLock([&]() {
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) return;
		int len = std::clamp(length, 1, 3);
		int rad = static_cast<int>(_settings_game.station.modified_catchment ? CA_METRO : CA_UNMODIFIED);
		int w = (axis == 0) ? len : 1;
		int h = (axis == 1) ? len : 1;
		int min_x = std::max(0, tx - rad);
		int max_x = std::min(static_cast<int>(Map::SizeX()) - 1, tx + w - 1 + rad);
		int min_y = std::max(0, ty - rad);
		int max_y = std::min(static_cast<int>(Map::SizeY()) - 1, ty + h - 1 + rad);
		for (int y = min_y; y <= max_y; y++) {
			for (int x = min_x; x <= max_x; x++) {
				bool in_st = (x >= tx && x < tx + w && y >= ty && y < ty + h);
				Godot3DCoverageTile ct;
				ct.tx = x;
				ct.ty = y;
				ct.kind = in_st ? 1 : 2;
				out.push_back(ct);
			}
		}
	});
}

bool Godot3DMetroBuildTunnel(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t level, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (x0 < 0 || y0 < 0 || x1 < 0 || y1 < 0 ||
				x0 >= static_cast<int32_t>(Map::SizeX()) || y0 >= static_cast<int32_t>(Map::SizeY()) ||
				x1 >= static_cast<int32_t>(Map::SizeX()) || y1 >= static_cast<int32_t>(Map::SizeY())) {
			err = "Coordinates out of map bounds";
			return;
		}
		ok = MetroBuildTunnelDrag(ResolveActiveMetroCompany(), TileXY(x0, y0), TileXY(x1, y1), static_cast<uint8_t>(std::clamp(level, 0, 1)), err);
	});
	return ok;
}

bool Godot3DMetroBuildStation(int32_t tx, int32_t ty, int32_t level, int32_t axis, int32_t length, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) {
			err = "Coordinates out of map bounds";
			return;
		}
		ok = MetroBuildStation(ResolveActiveMetroCompany(), TileXY(tx, ty), static_cast<uint8_t>(std::clamp(level, 0, 1)),
				axis == 1 ? Axis::Y : Axis::X, static_cast<uint8_t>(std::clamp(length, 1, 3)), err);
	});
	return ok;
}

bool Godot3DMetroBuildRamp(int32_t tx, int32_t ty, int32_t dir, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) {
			err = "Coordinates out of map bounds";
			return;
		}
		ok = MetroBuildRamp(ResolveActiveMetroCompany(), TileXY(tx, ty), static_cast<DiagDirection>(std::clamp(dir, 0, 3)), err);
	});
	return ok;
}

bool Godot3DMetroBuildDepot(int32_t tx, int32_t ty, int32_t level, int32_t dir, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) {
			err = "Coordinates out of map bounds";
			return;
		}
		ok = MetroBuildDepot(ResolveActiveMetroCompany(), TileXY(tx, ty), static_cast<uint8_t>(std::clamp(level, 0, 1)),
				static_cast<DiagDirection>(std::clamp(dir, 0, 3)), err);
	});
	return ok;
}

bool Godot3DMetroDemolish(int32_t tx, int32_t ty, int32_t level, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (tx < 0 || ty < 0 || tx >= static_cast<int32_t>(Map::SizeX()) || ty >= static_cast<int32_t>(Map::SizeY())) {
			err = "Coordinates out of map bounds";
			return;
		}
		ok = MetroDemolish(ResolveActiveMetroCompany(), TileXY(tx, ty), static_cast<uint8_t>(std::clamp(level, 0, 1)), err);
	});
	return ok;
}

int32_t Godot3DMetroCreateLine(const std::string &name, int32_t color_index, std::string &err)
{
	int32_t res = 0;
	GodotVideoWithStateLock([&]() {
		res = static_cast<int32_t>(MetroCreateLine(ResolveActiveMetroCompany(), name, static_cast<uint8_t>(std::max(0, color_index)), err));
	});
	return res;
}

bool Godot3DMetroDeleteLine(int32_t line_id, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroDeleteLine(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, line_id)), err);
	});
	return ok;
}

bool Godot3DMetroAddLineStop(int32_t line_id, int32_t station_id, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (station_id < 0) {
			err = "Invalid station";
			return;
		}
		ok = MetroAddLineStop(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, line_id)), StationID{static_cast<uint16_t>(station_id)}, err);
	});
	return ok;
}

bool Godot3DMetroRemoveLineStop(int32_t line_id, int32_t stop_idx, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		if (stop_idx < 0) {
			err = "Invalid stop index";
			return;
		}
		ok = MetroRemoveLineStop(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, line_id)), static_cast<size_t>(stop_idx), err);
	});
	return ok;
}

bool Godot3DMetroToggleLineLoop(int32_t line_id, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroToggleLineLoop(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, line_id)), err);
	});
	return ok;
}

bool Godot3DMetroSetLineColor(int32_t line_id, int32_t color_index, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroSetLineColor(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, line_id)), static_cast<uint8_t>(std::max(0, color_index)), err);
	});
	return ok;
}

int32_t Godot3DMetroBuyTrain(int32_t line_id, int32_t model, std::string &err)
{
	int32_t res = 0;
	GodotVideoWithStateLock([&]() {
		uint8_t m = static_cast<uint8_t>(std::clamp(model, 0, static_cast<int>(MetroTrainModel::End) - 1));
		res = static_cast<int32_t>(MetroBuyTrain(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, line_id)), static_cast<MetroTrainModel>(m), err));
	});
	return res;
}

bool Godot3DMetroSellTrain(int32_t train_id, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroSellTrain(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, train_id)), err);
	});
	return ok;
}

bool Godot3DMetroToggleTrainStopped(int32_t train_id, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroToggleTrainStopped(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, train_id)), err);
	});
	return ok;
}

bool Godot3DMetroReverseTrain(int32_t train_id, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroReverseTrain(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, train_id)), err);
	});
	return ok;
}

bool Godot3DMetroRenameTrain(int32_t train_id, const std::string &name, std::string &err)
{
	bool ok = false;
	GodotVideoWithStateLock([&]() {
		ok = MetroRenameTrain(ResolveActiveMetroCompany(), static_cast<uint16_t>(std::max(0, train_id)), name, err);
	});
	return ok;
}
