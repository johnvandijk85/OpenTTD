/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file metro_type.h Types and constants for the multi-level underground metro system. */

#ifndef METRO_TYPE_H
#define METRO_TYPE_H

#include "company_type.h"
#include "economy_type.h"
#include "station_type.h"
#include "tile_type.h"

#include <cstdint>
#include <string>
#include <vector>

/** Number of subterranean metro depth levels: 0 = Level -1 (Shallow), 1 = Level -2 (Deep). */
static constexpr uint8_t METRO_NUM_LEVELS = 2;

/** Catchment radius of an underground metro station in tiles. */
static constexpr uint CA_METRO = 5;

/** Number of built-in transit map line colors. */
static constexpr uint8_t METRO_LINE_COLOR_COUNT = 10;

/** Subterranean depth offset in Godot world units below surface tile height. */
static constexpr float METRO_LEVEL_DEPTH_L1 = 1.35f;
static constexpr float METRO_LEVEL_DEPTH_L2 = 2.65f;

/** Kinds of subterranean metro infrastructure occupying a cell on a depth level. */
enum class MetroCellKind : uint8_t {
	None = 0,
	Tunnel = 1,
	Station = 2,
	Depot = 3,
	RampToDeep = 4,    ///< On Level 0 (L-1): slopes down toward dir to Level 1
	RampToShallow = 5, ///< On Level 1 (L-2): arrives from ReverseDiagDir(dir) on Level 0
};

/** 4 distinct era-based underground metro rolling stock models. */
enum class MetroTrainModel : uint8_t {
	ClassicTube = 0,      ///< 1925: Rounded heritage deep-level tube train
	StainlessMetro = 1,   ///< 1960: Fluted stainless steel rapid transit set
	RapidArticulated = 2, ///< 1990: High-capacity articulated urban EMU
	AutomatedGlass = 3,   ///< 2012: Automated driverless panoramic glass-front train
	End = 4,
};

struct MetroTrainSpec {
	MetroTrainModel model;
	const char *name;
	int intro_year;
	uint16_t capacity;
	uint16_t speed_kmh;
	uint8_t num_cars;
	Money buy_cost;
	Money run_cost_per_year;
};

inline const MetroTrainSpec &GetMetroTrainSpec(MetroTrainModel model)
{
	static constexpr MetroTrainSpec SPECS[] = {
		{MetroTrainModel::ClassicTube,      "1925 Classic Tube EMU",       1925, 240,  65, 3,  85000, 4200},
		{MetroTrainModel::StainlessMetro,   "1960 Stainless Steel Metro",  1960, 360,  85, 4, 135000, 6000},
		{MetroTrainModel::RapidArticulated, "1990 Rapid Transit EMU",      1990, 480, 100, 4, 195000, 7800},
		{MetroTrainModel::AutomatedGlass,   "2012 Automated Driverless",   2012, 600, 115, 5, 260000, 9200},
	};
	uint8_t idx = static_cast<uint8_t>(model);
	if (idx >= static_cast<uint8_t>(MetroTrainModel::End)) idx = 0;
	return SPECS[idx];
}

/** Per-tile, per-depth-level underground metro state. */
struct MetroCell {
	uint8_t track_bits = 0; ///< 1=NW, 2=SW, 4=SE, 8=NE (mirrors RoadBits)
	MetroCellKind kind = MetroCellKind::None;
	uint8_t dir = 0;        ///< Station axis (0=X,1=Y), depot exit DiagDir, or ramp downhill DiagDir
	Owner owner = OWNER_NONE;
	StationID station_id = StationID::Invalid();
	uint8_t line_color = 0; ///< 0 = uncolored concrete, 1..METRO_LINE_COLOR_COUNT = color_index + 1

	bool IsEmpty() const { return this->kind == MetroCellKind::None && this->track_bits == 0; }
};

/** 3D underground graph node (tile + subterranean depth level). */
struct MetroNode {
	TileIndex tile = INVALID_TILE;
	uint8_t level = 0;

	bool operator==(const MetroNode &other) const = default;
};

/** Named color-coded rapid transit metro line. */
struct MetroLine {
	uint16_t id = 0;
	Owner owner = OWNER_NONE;
	std::string name{};
	uint8_t color_index = 0;
	bool is_loop = false;
	bool path_valid = false;
	std::vector<StationID> stops{};
	std::vector<MetroNode> cached_path{};
	uint32_t riders_this_month = 0;
	Money profit_this_month = 0;
};

/** Animated underground metro trainset assigned to a MetroLine. */
struct MetroTrain {
	uint16_t id = 0;
	Owner owner = OWNER_NONE;
	uint16_t line_id = 0;
	MetroTrainModel model = MetroTrainModel::ClassicTube;
	uint32_t path_index = 0;
	float frac = 0.0f;
	bool reverse_dir = false;
	TileIndex tile = INVALID_TILE;
	uint8_t level = 0;
	float world_x = 0.0f;
	float world_y = 0.0f;
	float world_z = 0.0f;
	float yaw_rad = 0.0f;
	float pitch_rad = 0.0f;
	bool at_station = false;
	uint16_t dwell_ticks = 0;
	StationID current_station = StationID::Invalid();
	StationID last_stop_station = StationID::Invalid();
	uint16_t passengers = 0;
	uint16_t capacity = 240;
	StationID cargo_origin_station = StationID::Invalid();
	TileIndex cargo_origin_tile = INVALID_TILE;
	uint16_t transit_ticks = 0;
	Money profit_this_year = 0;
	Money profit_last_year = 0;
	bool stopped = false;
	uint16_t current_speed_kmh = 0;
	std::string custom_name{};
};

#endif /* METRO_TYPE_H */
