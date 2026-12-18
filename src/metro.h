/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file metro.h Multi-level underground metro manager, pathfinder, commands, and tick simulation. */

#ifndef METRO_H
#define METRO_H

#include "metro_type.h"
#include "direction_type.h"
#include "map_func.h"

#include <string>
#include <vector>

class MetroSystem {
public:
	void Allocate(uint size_x, uint size_y);
	void Clear();

	bool IsInitialized() const { return !this->cells.empty() && this->cells.size() == static_cast<size_t>(Map::Size()) * METRO_NUM_LEVELS; }

	MetroCell &GetCell(TileIndex tile, uint8_t level);
	const MetroCell &GetCellConst(TileIndex tile, uint8_t level) const;

	bool HasMetroAtTile(TileIndex tile) const;
	bool HasInterchangeShaft(TileIndex tile) const;
	std::vector<TileIndex> GetStationTiles(StationID st_id) const;
	std::vector<StationID> GetStationsAtTile(TileIndex tile) const;
	StationID GetStationAtTileOnLevel(TileIndex tile, uint8_t level) const;

	const std::vector<MetroLine> &GetLines() const { return this->lines; }
	std::vector<MetroLine> &GetLinesMut() { return this->lines; }
	const std::vector<MetroTrain> &GetTrains() const { return this->trains; }
	std::vector<MetroTrain> &GetTrainsMut() { return this->trains; }

	MetroLine *FindLine(uint16_t line_id);
	const MetroLine *FindLine(uint16_t line_id) const;
	MetroTrain *FindTrain(uint16_t train_id);
	const MetroTrain *FindTrain(uint16_t train_id) const;

	uint16_t AllocateLineID();
	uint16_t AllocateTrainID();
	void RebuildAllLinePaths();
	void RefreshTrainPoses();

	void RunTick();
	void OnMonthlyTick();
	void OnYearlyTick();

	/** Raw grid access for SaveLoad serialization. */
	const std::vector<MetroCell> &GetAllCells() const { return this->cells; }
	uint32_t GetNextLineID() const { return this->next_line_id; }
	uint32_t GetNextTrainID() const { return this->next_train_id; }
	void SetNextIDs(uint16_t nl, uint16_t nt) { this->next_line_id = nl; this->next_train_id = nt; }

private:
	std::vector<MetroCell> cells{};
	std::vector<MetroLine> lines{};
	std::vector<MetroTrain> trains{};
	uint16_t next_line_id = 1;
	uint16_t next_train_id = 1;
	uint16_t tick_counter = 0;
	int32_t last_econ_month = -1;
	int32_t last_econ_year = -1;

	void UpdateTrainWorldPose(MetroTrain &tr, const MetroLine &line);
};

MetroSystem &GetMetroSystem();

/**
 * Compute shortest navigable 3D underground path between two nodes across tunnels,
 * stations, and L-1 <-> L-2 vertical ramps.
 */
std::vector<MetroNode> FindMetroSegmentPath(const MetroSystem &sys, MetroNode start, MetroNode goal);

/** Rebuild full line cached_path across all stops (supporting shuttle or closed loop). */
bool RebuildMetroLinePath(MetroSystem &sys, MetroLine &line);

/* Construction & Line Management Operations */
bool MetroBuildTunnelDrag(CompanyID owner, TileIndex start, TileIndex end, uint8_t level, std::string &err);
bool MetroBuildStation(CompanyID owner, TileIndex start, uint8_t level, Axis axis, uint8_t length, std::string &err);
bool MetroBuildRamp(CompanyID owner, TileIndex shallow_tile, DiagDirection dir, std::string &err);
bool MetroBuildDepot(CompanyID owner, TileIndex tile, uint8_t level, DiagDirection exit_dir, std::string &err);
bool MetroDemolish(CompanyID owner, TileIndex tile, uint8_t level, std::string &err);

uint16_t MetroCreateLine(CompanyID owner, const std::string &name, uint8_t color_index, std::string &err);
bool MetroDeleteLine(CompanyID owner, uint16_t line_id, std::string &err);
bool MetroAddLineStop(CompanyID owner, uint16_t line_id, StationID st_id, std::string &err);
bool MetroRemoveLineStop(CompanyID owner, uint16_t line_id, size_t stop_idx, std::string &err);
bool MetroToggleLineLoop(CompanyID owner, uint16_t line_id, std::string &err);
bool MetroSetLineColor(CompanyID owner, uint16_t line_id, uint8_t color_index, std::string &err);

uint16_t MetroBuyTrain(CompanyID owner, uint16_t line_id, MetroTrainModel model, std::string &err);
bool MetroSellTrain(CompanyID owner, uint16_t train_id, std::string &err);
bool MetroToggleTrainStopped(CompanyID owner, uint16_t train_id, std::string &err);
bool MetroReverseTrain(CompanyID owner, uint16_t train_id, std::string &err);
bool MetroRenameTrain(CompanyID owner, uint16_t train_id, const std::string &name, std::string &err);

inline TileIndex StepMetroTile(TileIndex t, DiagDirection dd)
{
	if (t >= Map::Size()) return INVALID_TILE;
	int x = static_cast<int>(TileX(t));
	int y = static_cast<int>(TileY(t));
	if (dd == DiagDirection::NE) x--;
	else if (dd == DiagDirection::SW) x++;
	else if (dd == DiagDirection::NW) y--;
	else if (dd == DiagDirection::SE) y++;
	else return INVALID_TILE;
	if (x < 0 || y < 0 || x >= static_cast<int>(Map::SizeX()) || y >= static_cast<int>(Map::SizeY())) return INVALID_TILE;
	return TileXY(x, y);
}

#endif /* METRO_H */
