/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file metro.cpp Multi-level underground metro manager, 3D BFS pathfinder, and tick simulation. */

#include "stdafx.h"
#include "metro.h"
#include "cargotype.h"
#include "command_func.h"
#include "company_base.h"
#include "company_func.h"
#include "direction_func.h"
#include "economy_func.h"
#include "landscape.h"
#include "openttd.h"
#include "road.h"
#include "station_base.h"
#include "station_func.h"
#include "texteff.hpp"
#include "tile_map.h"
#include "timer/timer_game_calendar.h"
#include "timer/timer_game_economy.h"
#include "town.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <unordered_map>

#include "safeguards.h"

namespace {

static const MetroCell EMPTY_METRO_CELL{};

uint64_t PackMetroNodeKey(MetroNode n)
{
	return (static_cast<uint64_t>(n.level) << 32) | static_cast<uint64_t>(n.tile.base());
}

MetroNode UnpackMetroNodeKey(uint64_t k)
{
	return MetroNode{TileIndex{static_cast<uint32_t>(k & 0xFFFFFFFFULL)}, static_cast<uint8_t>((k >> 32) & 0xFFU)};
}

float SampleTileCenterGodotHeight(TileIndex tile)
{
	if (!IsValidTile(tile)) return 0.0f;
	uint32_t tx = TileX(tile);
	uint32_t ty = TileY(tile);
	uint32_t sx = Map::SizeX();
	uint32_t sy = Map::SizeY();
	auto h_at = [&](uint32_t x, uint32_t y) -> float {
		x = std::min(x, sx - 1);
		y = std::min(y, sy - 1);
		return static_cast<float>(TileHeight(TileXY(x, y))) * 0.5f;
	};
	return 0.25f * (h_at(tx, ty) + h_at(tx + 1, ty) + h_at(tx + 1, ty + 1) + h_at(tx, ty + 1));
}

float NodeWorldDepth(TileIndex tile, uint8_t level)
{
	return SampleTileCenterGodotHeight(tile) - (level == 0 ? METRO_LEVEL_DEPTH_L1 : METRO_LEVEL_DEPTH_L2);
}

CargoType GetPassengerCargoType()
{
	for (CargoType ct : EnumRange(NUM_CARGO)) {
		const CargoSpec *cs = CargoSpec::Get(ct);
		if (cs != nullptr && cs->IsValid() && cs->classes.Test(CargoClass::Passengers)) {
			return ct;
		}
	}
	return CargoType{0};
}

} // namespace

MetroSystem &GetMetroSystem()
{
	static MetroSystem instance;
	return instance;
}

void MetroSystem::Allocate(uint size_x, uint size_y)
{
	this->Clear();
	size_t total = static_cast<size_t>(size_x) * static_cast<size_t>(size_y) * METRO_NUM_LEVELS;
	this->cells.assign(total, MetroCell{});
}

void MetroSystem::Clear()
{
	this->cells.clear();
	this->lines.clear();
	this->trains.clear();
	this->next_line_id = 1;
	this->next_train_id = 1;
	this->tick_counter = 0;
	this->last_econ_month = -1;
	this->last_econ_year = -1;
}

MetroCell &MetroSystem::GetCell(TileIndex tile, uint8_t level)
{
	assert(tile < Map::Size() && level < METRO_NUM_LEVELS);
	return this->cells[static_cast<size_t>(tile.base()) * METRO_NUM_LEVELS + level];
}

const MetroCell &MetroSystem::GetCellConst(TileIndex tile, uint8_t level) const
{
	if (!this->IsInitialized() || tile >= Map::Size() || level >= METRO_NUM_LEVELS) {
		return EMPTY_METRO_CELL;
	}
	return this->cells[static_cast<size_t>(tile.base()) * METRO_NUM_LEVELS + level];
}

bool MetroSystem::HasMetroAtTile(TileIndex tile) const
{
	for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
		if (!this->GetCellConst(tile, lv).IsEmpty()) return true;
	}
	return false;
}

bool MetroSystem::HasInterchangeShaft(TileIndex tile) const
{
	const MetroCell &c0 = this->GetCellConst(tile, 0);
	const MetroCell &c1 = this->GetCellConst(tile, 1);
	return c0.kind == MetroCellKind::Station && c1.kind == MetroCellKind::Station &&
	       c0.station_id != StationID::Invalid() && c0.station_id == c1.station_id;
}

std::vector<TileIndex> MetroSystem::GetStationTiles(StationID st_id) const
{
	std::vector<TileIndex> out;
	if (!this->IsInitialized() || st_id == StationID::Invalid()) return out;
	uint32_t sz = Map::Size();
	for (uint32_t t = 0; t < sz; t++) {
		TileIndex tile{t};
		bool match = false;
		for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
			const MetroCell &c = this->GetCellConst(tile, lv);
			if (c.kind == MetroCellKind::Station && c.station_id == st_id) {
				match = true;
				break;
			}
		}
		if (match) out.push_back(tile);
	}
	return out;
}

std::vector<StationID> MetroSystem::GetStationsAtTile(TileIndex tile) const
{
	std::vector<StationID> out;
	for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
		const MetroCell &c = this->GetCellConst(tile, lv);
		if (c.kind == MetroCellKind::Station && c.station_id != StationID::Invalid()) {
			if (std::find(out.begin(), out.end(), c.station_id) == out.end()) {
				out.push_back(c.station_id);
			}
		}
	}
	return out;
}

StationID MetroSystem::GetStationAtTileOnLevel(TileIndex tile, uint8_t level) const
{
	const MetroCell &c = this->GetCellConst(tile, level);
	if (c.kind == MetroCellKind::Station) return c.station_id;
	return StationID::Invalid();
}

MetroLine *MetroSystem::FindLine(uint16_t line_id)
{
	for (MetroLine &l : this->lines) {
		if (l.id == line_id) return &l;
	}
	return nullptr;
}

const MetroLine *MetroSystem::FindLine(uint16_t line_id) const
{
	for (const MetroLine &l : this->lines) {
		if (l.id == line_id) return &l;
	}
	return nullptr;
}

MetroTrain *MetroSystem::FindTrain(uint16_t train_id)
{
	for (MetroTrain &t : this->trains) {
		if (t.id == train_id) return &t;
	}
	return nullptr;
}

const MetroTrain *MetroSystem::FindTrain(uint16_t train_id) const
{
	for (const MetroTrain &t : this->trains) {
		if (t.id == train_id) return &t;
	}
	return nullptr;
}

uint16_t MetroSystem::AllocateLineID()
{
	while (this->FindLine(this->next_line_id) != nullptr || this->next_line_id == 0) {
		this->next_line_id++;
	}
	return this->next_line_id++;
}

uint16_t MetroSystem::AllocateTrainID()
{
	while (this->FindTrain(this->next_train_id) != nullptr || this->next_train_id == 0) {
		this->next_train_id++;
	}
	return this->next_train_id++;
}

std::vector<MetroNode> FindMetroSegmentPath(const MetroSystem &sys, MetroNode start, MetroNode goal)
{
	if (!sys.IsInitialized() || !IsValidTile(start.tile) || !IsValidTile(goal.tile)) return {};
	if (start.level >= METRO_NUM_LEVELS || goal.level >= METRO_NUM_LEVELS) return {};
	if (start == goal) return {start};

	std::queue<MetroNode> q;
	std::unordered_map<uint64_t, uint64_t> parent;
	uint64_t start_key = PackMetroNodeKey(start);
	uint64_t goal_key = PackMetroNodeKey(goal);
	parent[start_key] = start_key;
	q.push(start);

	bool found = false;
	while (!q.empty()) {
		MetroNode cur = q.front();
		q.pop();
		uint64_t cur_key = PackMetroNodeKey(cur);
		if (cur_key == goal_key) {
			found = true;
			break;
		}

		const MetroCell &cc = sys.GetCellConst(cur.tile, cur.level);
		if (cc.IsEmpty()) continue;

		auto try_push = [&](MetroNode next) {
			uint64_t nk = PackMetroNodeKey(next);
			if (parent.find(nk) == parent.end()) {
				parent[nk] = cur_key;
				q.push(next);
			}
		};

		/* 1. Same-level horizontal neighbor moves along reciprocal track bits */
		for (DiagDirection dd : EnumRange(DiagDirection::End)) {
			uint8_t out_bit = DiagDirToRoadBits(dd).base();
			if ((cc.track_bits & out_bit) == 0) continue;

			/* Ramps only travel along their aligned axis across the portal seam */
			if (cc.kind == MetroCellKind::RampToDeep && dd == static_cast<DiagDirection>(cc.dir)) continue;
			if (cc.kind == MetroCellKind::RampToShallow && dd == ReverseDiagDir(static_cast<DiagDirection>(cc.dir))) continue;

			TileIndex nb = StepMetroTile(cur.tile, dd);
			if (!IsValidTile(nb)) continue;
			const MetroCell &nc = sys.GetCellConst(nb, cur.level);
			if (nc.IsEmpty()) continue;
			if (cc.owner != OWNER_NONE && nc.owner != OWNER_NONE && cc.owner != nc.owner) continue;
			uint8_t in_bit = DiagDirToRoadBits(ReverseDiagDir(dd)).base();
			if ((nc.track_bits & in_bit) != 0) {
				try_push(MetroNode{nb, cur.level});
			}
		}

		/* 2. Vertical transition across L-1 <-> L-2 Ramp pairs */
		if (cur.level == 0 && cc.kind == MetroCellKind::RampToDeep) {
			DiagDirection dd = static_cast<DiagDirection>(cc.dir);
			TileIndex nb = StepMetroTile(cur.tile, dd);
			if (IsValidTile(nb)) {
				const MetroCell &nc = sys.GetCellConst(nb, 1);
				if (nc.kind == MetroCellKind::RampToShallow && nc.dir == cc.dir &&
						(cc.owner == OWNER_NONE || nc.owner == OWNER_NONE || cc.owner == nc.owner)) {
					try_push(MetroNode{nb, 1});
				}
			}
		} else if (cur.level == 1 && cc.kind == MetroCellKind::RampToShallow) {
			DiagDirection dd = ReverseDiagDir(static_cast<DiagDirection>(cc.dir));
			TileIndex nb = StepMetroTile(cur.tile, dd);
			if (IsValidTile(nb)) {
				const MetroCell &nc = sys.GetCellConst(nb, 0);
				if (nc.kind == MetroCellKind::RampToDeep && nc.dir == cc.dir &&
						(cc.owner == OWNER_NONE || nc.owner == OWNER_NONE || cc.owner == nc.owner)) {
					try_push(MetroNode{nb, 0});
				}
			}
		}
	}

	if (!found) return {};

	std::vector<MetroNode> path;
	for (uint64_t k = goal_key;; k = parent[k]) {
		path.push_back(UnpackMetroNodeKey(k));
		if (k == start_key) break;
	}
	std::reverse(path.begin(), path.end());
	return path;
}

static std::vector<MetroNode> GetStationAnchorNodes(const MetroSystem &sys, StationID st_id)
{
	std::vector<MetroNode> out;
	if (!sys.IsInitialized() || st_id == StationID::Invalid()) return out;
	uint32_t sz = Map::Size();
	for (uint32_t t = 0; t < sz; t++) {
		TileIndex tile{t};
		for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
			const MetroCell &c = sys.GetCellConst(tile, lv);
			if (c.kind == MetroCellKind::Station && c.station_id == st_id) {
				out.push_back(MetroNode{tile, lv});
			}
		}
	}
	return out;
}

bool RebuildMetroLinePath(MetroSystem &sys, MetroLine &line)
{
	line.cached_path.clear();
	line.path_valid = false;
	if (line.stops.size() < 2) return false;

	/* Find shortest end-to-end route across all stops using station anchor nodes */
	std::vector<std::vector<MetroNode>> stop_anchors;
	stop_anchors.reserve(line.stops.size());
	for (StationID sid : line.stops) {
		auto anchors = GetStationAnchorNodes(sys, sid);
		if (anchors.empty()) return false;
		stop_anchors.push_back(std::move(anchors));
	}

	auto connect_stops = [&](size_t idx_a, size_t idx_b, std::vector<MetroNode> &out_seg) -> bool {
		std::vector<MetroNode> best;
		/* If we already have a position at end of cached_path, prefer continuing from there */
		if (!line.cached_path.empty()) {
			MetroNode cur_node = line.cached_path.back();
			for (const MetroNode &g : stop_anchors[idx_b]) {
				auto seg = FindMetroSegmentPath(sys, cur_node, g);
				if (!seg.empty() && (best.empty() || seg.size() < best.size())) {
					best = std::move(seg);
				}
			}
		} else {
			for (const MetroNode &s : stop_anchors[idx_a]) {
				for (const MetroNode &g : stop_anchors[idx_b]) {
					auto seg = FindMetroSegmentPath(sys, s, g);
					if (!seg.empty() && (best.empty() || seg.size() < best.size())) {
						best = std::move(seg);
					}
				}
			}
		}
		if (best.empty()) return false;
		out_seg = std::move(best);
		return true;
	};

	for (size_t i = 0; i + 1 < line.stops.size(); i++) {
		std::vector<MetroNode> seg;
		if (!connect_stops(i, i + 1, seg)) {
			line.cached_path.clear();
			return false;
		}
		if (line.cached_path.empty()) {
			line.cached_path.insert(line.cached_path.end(), seg.begin(), seg.end());
		} else if (seg.size() > 1) {
			line.cached_path.insert(line.cached_path.end(), seg.begin() + 1, seg.end());
		}
	}

	if (line.is_loop) {
		std::vector<MetroNode> close_seg;
		if (!connect_stops(line.stops.size() - 1, 0, close_seg)) {
			line.cached_path.clear();
			return false;
		}
		if (close_seg.size() > 1) {
			line.cached_path.insert(line.cached_path.end(), close_seg.begin() + 1, close_seg.end());
		}
	}

	line.path_valid = (line.cached_path.size() >= 2);
	if (line.path_valid) {
		uint8_t c_code = static_cast<uint8_t>((line.color_index % METRO_LINE_COLOR_COUNT) + 1);
		for (const MetroNode &n : line.cached_path) {
			MetroCell &mc = sys.GetCell(n.tile, n.level);
			if (!mc.IsEmpty() && mc.line_color == 0) {
				mc.line_color = c_code;
			}
		}
	}
	return line.path_valid;
}

void MetroSystem::RebuildAllLinePaths()
{
	if (!this->IsInitialized()) return;
	/* Reset color hints cleanly, then restamp valid lines in order */
	for (MetroCell &mc : this->cells) {
		mc.line_color = 0;
	}
	for (MetroLine &l : this->lines) {
		RebuildMetroLinePath(*this, l);
	}
	for (MetroTrain &tr : this->trains) {
		const MetroLine *l = this->FindLine(tr.line_id);
		if (l != nullptr && l->path_valid && !l->cached_path.empty()) {
			if (tr.path_index >= l->cached_path.size()) {
				tr.path_index = static_cast<uint32_t>(l->cached_path.size() - 1);
				tr.frac = 0.0f;
			}
			this->UpdateTrainWorldPose(tr, *l);
		}
	}
}

void MetroSystem::RefreshTrainPoses()
{
	for (MetroTrain &tr : this->trains) {
		const MetroLine *l = this->FindLine(tr.line_id);
		if (l != nullptr && l->path_valid) {
			this->UpdateTrainWorldPose(tr, *l);
		}
	}
}

void MetroSystem::UpdateTrainWorldPose(MetroTrain &tr, const MetroLine &line)
{
	if (line.cached_path.empty()) return;
	uint32_t n_nodes = static_cast<uint32_t>(line.cached_path.size());
	uint32_t idx0 = std::min(tr.path_index, n_nodes - 1);
	uint32_t idx1 = idx0;
	if (!tr.reverse_dir) {
		if (idx0 + 1 < n_nodes) idx1 = idx0 + 1;
		else if (line.is_loop) idx1 = 0;
	} else {
		if (idx0 > 0) idx1 = idx0 - 1;
	}

	MetroNode n0 = line.cached_path[idx0];
	MetroNode n1 = line.cached_path[idx1];
	float x0 = static_cast<float>(TileX(n0.tile)) + 0.5f;
	float z0 = static_cast<float>(TileY(n0.tile)) + 0.5f;
	float y0 = NodeWorldDepth(n0.tile, n0.level);
	float x1 = static_cast<float>(TileX(n1.tile)) + 0.5f;
	float z1 = static_cast<float>(TileY(n1.tile)) + 0.5f;
	float y1 = NodeWorldDepth(n1.tile, n1.level);

	float t = std::clamp(tr.frac, 0.0f, 1.0f);
	tr.tile = (t < 0.5f) ? n0.tile : n1.tile;
	tr.level = (t < 0.5f) ? n0.level : n1.level;
	tr.world_x = x0 + (x1 - x0) * t;
	tr.world_y = y0 + (y1 - y0) * t;
	tr.world_z = z0 + (z1 - z0) * t;

	float dx = x1 - x0;
	float dz = z1 - z0;
	float dy = y1 - y0;
	float horiz = std::hypot(dx, dz);
	if (horiz > 1e-4f) {
		tr.yaw_rad = std::atan2(dx, dz);
		tr.pitch_rad = std::atan2(dy, horiz);
	}
}

void MetroSystem::RunTick()
{
	if (_game_mode != GameMode::Normal || !this->IsInitialized()) return;
	this->tick_counter++;

	int32_t cur_month = static_cast<int32_t>(TimerGameEconomy::month);
	int32_t cur_year = static_cast<int32_t>(TimerGameEconomy::year.base());
	if (this->last_econ_month >= 0 && cur_month != this->last_econ_month) {
		this->OnMonthlyTick();
	}
	if (this->last_econ_year >= 0 && cur_year != this->last_econ_year) {
		this->OnYearlyTick();
	}
	this->last_econ_month = cur_month;
	this->last_econ_year = cur_year;

	CargoType ct_pass = GetPassengerCargoType();
	bool charge_running_cost = (this->tick_counter % 74) == 0;

	for (MetroTrain &tr : this->trains) {
		MetroLine *line = this->FindLine(tr.line_id);
		if (line == nullptr || !line->path_valid || line->cached_path.size() < 2) {
			tr.current_speed_kmh = 0;
			continue;
		}

		const MetroTrainSpec &spec = GetMetroTrainSpec(tr.model);
		tr.capacity = spec.capacity;
		if (tr.stopped) {
			tr.current_speed_kmh = 0;
			this->UpdateTrainWorldPose(tr, *line);
			continue;
		}
		tr.transit_ticks++;

		if (charge_running_cost && Company::IsValidID(tr.owner)) {
			Money daily_run = std::max<Money>(1, spec.run_cost_per_year / 365);
			AutoRestoreBackup cur_comp(_current_company, tr.owner);
			SubtractMoneyFromCompany(tr.owner, CommandCost(ExpensesType::TrainRun, daily_run));
			tr.profit_this_year -= daily_run;
			line->profit_this_month -= daily_run;
		}

		/* Station dwell handling (gradual loading + clean departure) */
		if (tr.at_station) {
			tr.current_speed_kmh = 0;
			Station *st = Station::GetIfValid(tr.current_station);
			if (st != nullptr && tr.passengers < tr.capacity && st->goods[ct_pass].HasData()) {
				auto &st_cargo = st->goods[ct_pass].GetOrCreateData().cargo;
				uint avail = st_cargo.AvailableCount();
				if (avail > 0) {
					uint room = tr.capacity - tr.passengers;
					uint take = st_cargo.Truncate(std::min<uint>(room, avail));
					if (take > 0) {
						if (tr.passengers == 0) {
							tr.cargo_origin_station = st->index;
							tr.cargo_origin_tile = st->xy;
							tr.transit_ticks = 0;
						}
						tr.passengers += static_cast<uint16_t>(take);
					}
				}
			}
			if (st != nullptr) st->time_since_load = 0;
			if (tr.dwell_ticks > 0) {
				tr.dwell_ticks--;
				this->UpdateTrainWorldPose(tr, *line);
				continue;
			}
			tr.at_station = false;
			tr.current_station = StationID::Invalid();
		}

		/* Gentle headway spacing against other trains on the same line moving the same way */
		float headway_scale = 1.0f;
		uint32_t n_nodes = static_cast<uint32_t>(line->cached_path.size());
		for (const MetroTrain &other : this->trains) {
			if (other.id == tr.id || other.line_id != tr.line_id || other.reverse_dir != tr.reverse_dir) continue;
			int diff = 0;
			if (!tr.reverse_dir) {
				diff = static_cast<int>(other.path_index) - static_cast<int>(tr.path_index);
				if (diff < 0 && line->is_loop) diff += static_cast<int>(n_nodes);
			} else {
				diff = static_cast<int>(tr.path_index) - static_cast<int>(other.path_index);
			}
			if (diff > 0 && diff <= 2) {
				headway_scale = 0.25f;
				break;
			}
		}

		float step = static_cast<float>(spec.speed_kmh) * 0.00055f * headway_scale;
		tr.current_speed_kmh = static_cast<uint16_t>(std::max<int>(1, static_cast<int>(std::lround(spec.speed_kmh * headway_scale))));
		tr.frac += step;
		while (tr.frac >= 1.0f) {
			tr.frac -= 1.0f;
			if (!tr.reverse_dir) {
				if (tr.path_index + 1 < n_nodes) {
					tr.path_index++;
				} else if (line->is_loop) {
					tr.path_index = 0;
				} else {
					tr.reverse_dir = true;
					if (tr.path_index > 0) tr.path_index--;
				}
			} else {
				if (tr.path_index > 0) {
					tr.path_index--;
				} else {
					tr.reverse_dir = false;
					if (n_nodes > 1) tr.path_index = 1;
				}
			}

			/* Check if newly entered node is a scheduled station stop */
			MetroNode cur_node = line->cached_path[std::min(tr.path_index, n_nodes - 1)];
			const MetroCell &mc = this->GetCellConst(cur_node.tile, cur_node.level);
			if (mc.kind == MetroCellKind::Station && mc.station_id != StationID::Invalid() &&
					mc.station_id != tr.last_stop_station &&
					std::find(line->stops.begin(), line->stops.end(), mc.station_id) != line->stops.end()) {
				Station *st = Station::GetIfValid(mc.station_id);
				if (st != nullptr) {
					tr.at_station = true;
					tr.dwell_ticks = 32;
					tr.frac = 0.0f;
					tr.current_station = st->index;
					tr.last_stop_station = st->index;

					/* Unload passengers and record real OpenTTD economy revenue & town activity */
					if (tr.passengers > 0 && st->index != tr.cargo_origin_station) {
						uint dist = (tr.cargo_origin_tile != INVALID_TILE)
								? DistanceManhattan(tr.cargo_origin_tile, st->xy)
								: DistanceManhattan(cur_node.tile, st->xy);
						dist = std::max<uint>(dist, 4);
						uint16_t periods = std::max<uint16_t>(1, tr.transit_ticks / 185);
						Money profit = GetTransportedGoodsIncome(tr.passengers, dist, periods, ct_pass);
						profit = std::max<Money>(profit, tr.passengers * 12);

						if (Company *comp = Company::GetIfValid(tr.owner); comp != nullptr) {
							AutoRestoreBackup cur_comp(_current_company, tr.owner);
							SubtractMoneyFromCompany(tr.owner, CommandCost(ExpensesType::TrainRevenue, -profit));
							comp->cur_economy.delivered_cargo[ct_pass] += tr.passengers;
						}
						st->goods[ct_pass].status.Set({GoodsEntry::State::EverAccepted, GoodsEntry::State::CurrentMonth, GoodsEntry::State::AcceptedBigtick});
						st->goods[ct_pass].GetOrCreateHistory().accepted += tr.passengers;
						st->time_since_unload = 0;

						if (st->town != nullptr) {
							st->town->received[TownAcceptanceEffect::Passengers].new_act += tr.passengers;
							st->town->GetOrCreateCargoAccepted(ct_pass).history[THIS_MONTH].accepted += tr.passengers;
						}

						tr.profit_this_year += profit;
						line->riders_this_month += tr.passengers;
						line->profit_this_month += profit;

						if (IsLocalCompany() || tr.owner == CompanyID(0)) {
							ShowCostOrIncomeAnimation(
								TileX(cur_node.tile) * TILE_SIZE + TILE_SIZE / 2,
								TileY(cur_node.tile) * TILE_SIZE + TILE_SIZE / 2,
								GetTilePixelZ(cur_node.tile) + 12,
								-profit);
						}
						tr.passengers = 0;
					}

					/* Mark active passenger service so towns generate commuters for this hub */
					st->time_since_load = 0;
					st->had_vehicle_of_type.Set(StationVehicleType::Train);
					st->last_vehicle_type = VehicleType::Train;
					st->goods[ct_pass].status.Set(GoodsEntry::State::Rating);
					st->goods[ct_pass].time_since_pickup = 0;
					st->goods[ct_pass].last_speed = 200;
					if (st->goods[ct_pass].rating < INITIAL_STATION_RATING) {
						st->goods[ct_pass].rating = INITIAL_STATION_RATING;
					}
					if (st->goods[ct_pass].HasData() && tr.passengers < tr.capacity) {
						auto &st_cargo = st->goods[ct_pass].GetOrCreateData().cargo;
						uint avail = st_cargo.AvailableCount();
						if (avail > 0) {
							uint room = tr.capacity - tr.passengers;
							uint take = st_cargo.Truncate(std::min<uint>(room, avail));
							if (take > 0) {
								tr.cargo_origin_station = st->index;
								tr.cargo_origin_tile = st->xy;
								tr.transit_ticks = 0;
								tr.passengers += static_cast<uint16_t>(take);
							}
						}
					}
					break;
				}
			}
		}

		this->UpdateTrainWorldPose(tr, *line);
	}
}

void MetroSystem::OnMonthlyTick()
{
	for (MetroLine &l : this->lines) {
		l.riders_this_month = 0;
		l.profit_this_month = 0;
	}
}

void MetroSystem::OnYearlyTick()
{
	for (MetroTrain &t : this->trains) {
		t.profit_last_year = t.profit_this_year;
		t.profit_this_year = 0;
	}
}
