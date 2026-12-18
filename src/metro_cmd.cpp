/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file metro_cmd.cpp Construction, demolition, line routing, and train management for underground metro. */

#include "stdafx.h"
#include "metro.h"
#include "command_func.h"
#include "company_base.h"
#include "company_func.h"
#include "core/backup_type.hpp"
#include "direction_func.h"
#include "road.h"
#include "station_base.h"
#include "station_func.h"
#include "tile_map.h"
#include "timer/timer_game_calendar.h"

#include <algorithm>
#include <cmath>

#include "safeguards.h"

namespace {

bool CanCompanyAfford(CompanyID owner, Money cost)
{
	const Company *c = Company::GetIfValid(owner);
	if (c == nullptr) return false;
	return c->money >= cost;
}

void DeductMetroCost(CompanyID owner, Money cost, ExpensesType exp_type)
{
	if (cost <= 0) return;
	AutoRestoreBackup cur_comp(_current_company, owner);
	SubtractMoneyFromCompany(owner, CommandCost(exp_type, cost));
}

bool IsUsableSurfaceTileForMetro(TileIndex tile)
{
	return IsValidTile(tile) && !IsTileType(tile, TileType::Void) && DistanceFromEdge(tile) > 0;
}

std::vector<TileIndex> BuildDragTileSequence(TileIndex start, TileIndex end)
{
	std::vector<TileIndex> seq;
	if (!IsValidTile(start) || !IsValidTile(end)) return seq;

	int x0 = static_cast<int>(TileX(start));
	int y0 = static_cast<int>(TileY(start));
	int x1 = static_cast<int>(TileX(end));
	int y1 = static_cast<int>(TileY(end));

	int cx = x0;
	int cy = y0;
	seq.push_back(TileXY(cx, cy));

	int step_x = (x1 > x0) ? 1 : -1;
	while (cx != x1) {
		cx += step_x;
		seq.push_back(TileXY(cx, cy));
	}
	int step_y = (y1 > y0) ? 1 : -1;
	while (cy != y1) {
		cy += step_y;
		seq.push_back(TileXY(cx, cy));
	}
	return seq;
}

DiagDirection DeltaDir(TileIndex a, TileIndex b)
{
	int dx = static_cast<int>(TileX(b)) - static_cast<int>(TileX(a));
	int dy = static_cast<int>(TileY(b)) - static_cast<int>(TileY(a));
	if (dx == -1 && dy == 0) return DiagDirection::NE;
	if (dx == 1 && dy == 0) return DiagDirection::SW;
	if (dx == 0 && dy == -1) return DiagDirection::NW;
	if (dx == 0 && dy == 1) return DiagDirection::SE;
	return DiagDirection::End;
}

void TryAutoLinkAdjacentCell(MetroSystem &sys, TileIndex tile, uint8_t level, DiagDirection dd, CompanyID owner)
{
	MetroCell &c = sys.GetCell(tile, level);
	if (c.IsEmpty()) return;
	TileIndex nb = StepMetroTile(tile, dd);
	if (!IsValidTile(nb)) return;
	MetroCell &nc = sys.GetCell(nb, level);
	if (nc.IsEmpty()) return;
	if (nc.owner != OWNER_NONE && nc.owner != owner) return;

	uint8_t fwd_bit = DiagDirToRoadBits(dd).base();
	uint8_t back_bit = DiagDirToRoadBits(ReverseDiagDir(dd)).base();

	bool nb_accepts = (nc.kind == MetroCellKind::Tunnel || nc.kind == MetroCellKind::Station ||
			(nc.kind == MetroCellKind::Depot && nc.dir == to_underlying(ReverseDiagDir(dd))) ||
			(nc.kind == MetroCellKind::RampToDeep && dd == static_cast<DiagDirection>(nc.dir)) ||
			(nc.kind == MetroCellKind::RampToShallow && dd == ReverseDiagDir(static_cast<DiagDirection>(nc.dir))));
	if (nb_accepts) {
		c.track_bits |= fwd_bit;
		nc.track_bits |= back_bit;
	}
}

} // namespace

bool MetroBuildTunnelDrag(CompanyID owner, TileIndex start, TileIndex end, uint8_t level, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	if (!sys.IsInitialized() || level >= METRO_NUM_LEVELS) {
		err = "Invalid underground level";
		return false;
	}
	if (!Company::IsValidID(owner)) {
		err = "No valid company selected";
		return false;
	}

	auto seq = BuildDragTileSequence(start, end);
	if (seq.empty()) {
		err = "Invalid tunnel coordinates";
		return false;
	}
	if (seq.size() == 1) {
		err = "Drag across 2 or more tiles to bore a tunnel";
		return false;
	}

	/* Validate entire drag path before modifying state */
	int new_segments = 0;
	for (size_t i = 0; i < seq.size(); i++) {
		TileIndex t = seq[i];
		if (!IsUsableSurfaceTileForMetro(t)) {
			err = "Cannot bore tunnel outside valid map area";
			return false;
		}
		const MetroCell &c = sys.GetCellConst(t, level);
		if (!c.IsEmpty() && c.owner != owner) {
			err = "Underground space owned by another company";
			return false;
		}
		if (c.kind == MetroCellKind::Depot) {
			err = "Cannot tunnel straight through an underground depot";
			return false;
		}
		if (c.kind == MetroCellKind::RampToDeep || c.kind == MetroCellKind::RampToShallow) {
			DiagDirection rdir = static_cast<DiagDirection>(c.dir);
			DiagDirection step_dir = (i == 0 && seq.size() > 1) ? DeltaDir(t, seq[1]) :
				((i + 1 == seq.size() && i > 0) ? DeltaDir(seq[i - 1], t) : DiagDirection::End);
			bool aligned_start = (i == 0) && (
				(c.kind == MetroCellKind::RampToShallow && step_dir == rdir) ||
				(c.kind == MetroCellKind::RampToDeep && step_dir == ReverseDiagDir(rdir)));
			bool aligned_end = (i + 1 == seq.size()) && (
				(c.kind == MetroCellKind::RampToDeep && step_dir == rdir) ||
				(c.kind == MetroCellKind::RampToShallow && step_dir == ReverseDiagDir(rdir)));
			if (!aligned_start && !aligned_end) {
				err = "Connect to ramp portal tile cleanly along ramp direction";
				return false;
			}
			continue;
		}
		if (c.IsEmpty()) new_segments++;
	}

	Money tile_cost = (level == 0) ? 1400 : 2100;
	Money total_cost = std::max<Money>(1, new_segments) * tile_cost;
	if (!CanCompanyAfford(owner, total_cost)) {
		err = "Insufficient funds to bore underground tunnel";
		return false;
	}

	DeductMetroCost(owner, total_cost, ExpensesType::Construction);

	for (size_t i = 0; i < seq.size(); i++) {
		TileIndex t = seq[i];
		MetroCell &c = sys.GetCell(t, level);
		if (c.IsEmpty()) {
			c.kind = MetroCellKind::Tunnel;
			c.owner = owner;
		}
		if (i > 0) {
			DiagDirection back = DeltaDir(t, seq[i - 1]);
			if (back != DiagDirection::End) c.track_bits |= DiagDirToRoadBits(back).base();
		}
		if (i + 1 < seq.size()) {
			DiagDirection fwd = DeltaDir(t, seq[i + 1]);
			if (fwd != DiagDirection::End) c.track_bits |= DiagDirToRoadBits(fwd).base();
		}
	}

	/* Auto-link endpoints onto adjacent same-level metro cells */
	for (TileIndex end_tile : {seq.front(), seq.back()}) {
		for (DiagDirection dd : EnumRange(DiagDirection::End)) {
			TryAutoLinkAdjacentCell(sys, end_tile, level, dd, owner);
		}
	}

	sys.RebuildAllLinePaths();
	return true;
}

bool MetroBuildStation(CompanyID owner, TileIndex start, uint8_t level, Axis axis, uint8_t length, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	if (!sys.IsInitialized() || level >= METRO_NUM_LEVELS) {
		err = "Invalid underground level";
		return false;
	}
	if (!Company::IsValidID(owner)) {
		err = "No valid company selected";
		return false;
	}
	uint8_t len = std::clamp<uint8_t>(length, 1, 3);
	TileIndexDiff step = TileOffsByAxis(axis);

	std::vector<TileIndex> tiles;
	StationID stacked_join = StationID::Invalid();
	uint8_t other_level = (level == 0) ? 1 : 0;

	for (uint8_t i = 0; i < len; i++) {
		TileIndex t = start + step * i;
		if (!IsUsableSurfaceTileForMetro(t)) {
			err = "Station extends beyond valid map bounds";
			return false;
		}
		const MetroCell &c = sys.GetCellConst(t, level);
		if (!c.IsEmpty() && !(c.kind == MetroCellKind::Tunnel && c.owner == owner)) {
			err = "Underground space already occupied on this level";
			return false;
		}
		const MetroCell &oc = sys.GetCellConst(t, other_level);
		if (oc.kind == MetroCellKind::Station && oc.owner == owner && oc.station_id != StationID::Invalid()) {
			stacked_join = oc.station_id;
		}
		tiles.push_back(t);
	}

	Money cost = ((level == 0) ? 9000 : 13500) + static_cast<Money>(len) * 3200;
	if (!CanCompanyAfford(owner, cost)) {
		err = "Insufficient funds to excavate underground metro station";
		return false;
	}

	TileArea area(start, axis == Axis::X ? len : 1, axis == Axis::Y ? len : 1);
	Station *st = CreateOrJoinMetroStation(owner, area, stacked_join);
	if (st == nullptr) {
		err = "Could not create or join station (check station limit or spread)";
		return false;
	}

	DeductMetroCost(owner, cost, ExpensesType::Construction);

	uint8_t axis_bits = (axis == Axis::X) ? ROAD_X.base() : ROAD_Y.base();
	for (TileIndex t : tiles) {
		MetroCell &c = sys.GetCell(t, level);
		c.kind = MetroCellKind::Station;
		c.dir = static_cast<uint8_t>(to_underlying(axis));
		c.owner = owner;
		c.station_id = st->index;
		c.track_bits |= axis_bits;
	}

	DiagDirection end_a = AxisToDiagDir(axis);
	DiagDirection end_b = ReverseDiagDir(end_a);
	TryAutoLinkAdjacentCell(sys, tiles.back(), level, end_a, owner);
	TryAutoLinkAdjacentCell(sys, tiles.front(), level, end_b, owner);

	/* Recompute catchment after MetroCell records are populated so GetStationTiles finds all metro tiles */
	st->RecomputeCatchment();
	UpdateStationAcceptance(st, false);

	sys.RebuildAllLinePaths();
	return true;
}

bool MetroBuildRamp(CompanyID owner, TileIndex shallow_tile, DiagDirection dir, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	if (!sys.IsInitialized() || dir >= DiagDirection::End) {
		err = "Invalid ramp direction";
		return false;
	}
	if (!Company::IsValidID(owner)) {
		err = "No valid company selected";
		return false;
	}

	TileIndex deep_tile = StepMetroTile(shallow_tile, dir);
	if (!IsUsableSurfaceTileForMetro(shallow_tile) || !IsUsableSurfaceTileForMetro(deep_tile)) {
		err = "Ramp requires 2 valid tiles within map bounds";
		return false;
	}

	const MetroCell &sc = sys.GetCellConst(shallow_tile, 0);
	const MetroCell &dc = sys.GetCellConst(deep_tile, 1);
	if ((!sc.IsEmpty() && !(sc.kind == MetroCellKind::Tunnel && sc.owner == owner)) ||
			(!dc.IsEmpty() && !(dc.kind == MetroCellKind::Tunnel && dc.owner == owner))) {
		err = "Ramp footprint obstructed on Level -1 or Level -2";
		return false;
	}

	Money cost = 6500;
	if (!CanCompanyAfford(owner, cost)) {
		err = "Insufficient funds to excavate L-1 <-> L-2 tunnel ramp";
		return false;
	}
	DeductMetroCost(owner, cost, ExpensesType::Construction);

	uint8_t ramp_bits = (DiagDirToRoadBits(dir) | DiagDirToRoadBits(ReverseDiagDir(dir))).base();
	MetroCell &s_cell = sys.GetCell(shallow_tile, 0);
	s_cell.kind = MetroCellKind::RampToDeep;
	s_cell.dir = static_cast<uint8_t>(to_underlying(dir));
	s_cell.owner = owner;
	s_cell.track_bits = ramp_bits;

	MetroCell &d_cell = sys.GetCell(deep_tile, 1);
	d_cell.kind = MetroCellKind::RampToShallow;
	d_cell.dir = static_cast<uint8_t>(to_underlying(dir));
	d_cell.owner = owner;
	d_cell.track_bits = ramp_bits;

	/* Auto-link top entrance on L-1 (ReverseDiagDir(dir)) and bottom exit on L-2 (dir) */
	TryAutoLinkAdjacentCell(sys, shallow_tile, 0, ReverseDiagDir(dir), owner);
	TryAutoLinkAdjacentCell(sys, deep_tile, 1, dir, owner);

	sys.RebuildAllLinePaths();
	return true;
}

bool MetroBuildDepot(CompanyID owner, TileIndex tile, uint8_t level, DiagDirection exit_dir, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	if (!sys.IsInitialized() || level >= METRO_NUM_LEVELS || exit_dir >= DiagDirection::End) {
		err = "Invalid underground depot parameters";
		return false;
	}
	if (!Company::IsValidID(owner)) {
		err = "No valid company selected";
		return false;
	}
	if (!IsUsableSurfaceTileForMetro(tile)) {
		err = "Depot outside valid map bounds";
		return false;
	}
	const MetroCell &c = sys.GetCellConst(tile, level);
	if (!c.IsEmpty()) {
		err = "Underground space already occupied on this level";
		return false;
	}

	Money cost = (level == 0) ? 7500 : 11000;
	if (!CanCompanyAfford(owner, cost)) {
		err = "Insufficient funds to build underground metro depot";
		return false;
	}
	DeductMetroCost(owner, cost, ExpensesType::Construction);

	MetroCell &dst = sys.GetCell(tile, level);
	dst.kind = MetroCellKind::Depot;
	dst.dir = static_cast<uint8_t>(to_underlying(exit_dir));
	dst.owner = owner;
	dst.track_bits = DiagDirToRoadBits(exit_dir).base();

	TryAutoLinkAdjacentCell(sys, tile, level, exit_dir, owner);

	sys.RebuildAllLinePaths();
	return true;
}

bool MetroDemolish(CompanyID owner, TileIndex tile, uint8_t level, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	if (!sys.IsInitialized() || !IsValidTile(tile) || level >= METRO_NUM_LEVELS) {
		err = "Invalid tile or level";
		return false;
	}
	const MetroCell &c = sys.GetCellConst(tile, level);
	if (c.IsEmpty()) {
		err = "Nothing underground to demolish here";
		return false;
	}
	if (c.owner != OWNER_NONE && c.owner != owner) {
		err = "Owned by another company";
		return false;
	}

	auto clear_one = [&](TileIndex t, uint8_t lv) {
		MetroCell &mc = sys.GetCell(t, lv);
		StationID old_st = mc.station_id;
		mc = MetroCell{};
		for (DiagDirection dd : EnumRange(DiagDirection::End)) {
			TileIndex nb = StepMetroTile(t, dd);
			if (!IsValidTile(nb)) continue;
			MetroCell &nc = sys.GetCell(nb, lv);
			if (nc.kind == MetroCellKind::Tunnel) {
				nc.track_bits &= ~DiagDirToRoadBits(ReverseDiagDir(dd)).base();
			}
		}
		if (old_st != StationID::Invalid()) {
			Station *st = Station::GetIfValid(old_st);
			if (st != nullptr) {
				bool has_more = !sys.GetStationTiles(old_st).empty();
				UpdateMetroStationAfterRemoval(st, has_more);
			}
			for (MetroLine &l : sys.GetLinesMut()) {
				std::erase(l.stops, old_st);
			}
		}
	};

	if (c.kind == MetroCellKind::RampToDeep && level == 0) {
		DiagDirection dd = static_cast<DiagDirection>(c.dir);
		TileIndex nb = StepMetroTile(tile, dd);
		clear_one(tile, 0);
		if (IsValidTile(nb) && sys.GetCellConst(nb, 1).kind == MetroCellKind::RampToShallow) {
			clear_one(nb, 1);
		}
	} else if (c.kind == MetroCellKind::RampToShallow && level == 1) {
		DiagDirection dd = ReverseDiagDir(static_cast<DiagDirection>(c.dir));
		TileIndex nb = StepMetroTile(tile, dd);
		clear_one(tile, 1);
		if (IsValidTile(nb) && sys.GetCellConst(nb, 0).kind == MetroCellKind::RampToDeep) {
			clear_one(nb, 0);
		}
	} else {
		clear_one(tile, level);
	}

	DeductMetroCost(owner, 450, ExpensesType::Construction);
	sys.RebuildAllLinePaths();
	return true;
}

uint16_t MetroCreateLine(CompanyID owner, const std::string &name, uint8_t color_index, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	if (!Company::IsValidID(owner)) {
		err = "No valid company selected";
		return 0;
	}
	MetroLine line;
	line.id = sys.AllocateLineID();
	line.owner = owner;
	line.color_index = static_cast<uint8_t>(color_index % METRO_LINE_COLOR_COUNT);
	line.name = name.empty() ? fmt::format("Line M{}", line.id) : name;
	sys.GetLinesMut().push_back(std::move(line));
	return sys.GetLines().back().id;
}

bool MetroDeleteLine(CompanyID owner, uint16_t line_id, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroLine *l = sys.FindLine(line_id);
	if (l == nullptr) {
		err = "Line not found";
		return false;
	}
	if (l->owner != owner) {
		err = "Line owned by another company";
		return false;
	}
	/* Refund trains assigned to this line cleanly */
	auto &trains = sys.GetTrainsMut();
	trains.erase(std::remove_if(trains.begin(), trains.end(), [&](const MetroTrain &tr) {
		return tr.line_id == line_id;
	}), trains.end());

	auto &lines = sys.GetLinesMut();
	lines.erase(std::remove_if(lines.begin(), lines.end(), [&](const MetroLine &ml) {
		return ml.id == line_id;
	}), lines.end());

	sys.RebuildAllLinePaths();
	return true;
}

bool MetroAddLineStop(CompanyID owner, uint16_t line_id, StationID st_id, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroLine *l = sys.FindLine(line_id);
	if (l == nullptr || l->owner != owner) {
		err = "Metro line not found";
		return false;
	}
	if (st_id == StationID::Invalid() || sys.GetStationTiles(st_id).empty()) {
		err = "Not an underground metro station";
		return false;
	}
	if (!l->stops.empty() && l->stops.back() == st_id) {
		err = "Station is already the last stop on this line";
		return false;
	}
	l->stops.push_back(st_id);
	sys.RebuildAllLinePaths();
	return true;
}

bool MetroRemoveLineStop(CompanyID owner, uint16_t line_id, size_t stop_idx, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroLine *l = sys.FindLine(line_id);
	if (l == nullptr || l->owner != owner) {
		err = "Metro line not found";
		return false;
	}
	if (stop_idx >= l->stops.size()) {
		err = "Invalid stop index";
		return false;
	}
	l->stops.erase(l->stops.begin() + static_cast<ptrdiff_t>(stop_idx));
	sys.RebuildAllLinePaths();
	return true;
}

bool MetroToggleLineLoop(CompanyID owner, uint16_t line_id, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroLine *l = sys.FindLine(line_id);
	if (l == nullptr || l->owner != owner) {
		err = "Metro line not found";
		return false;
	}
	l->is_loop = !l->is_loop;
	sys.RebuildAllLinePaths();
	return true;
}

bool MetroSetLineColor(CompanyID owner, uint16_t line_id, uint8_t color_index, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroLine *l = sys.FindLine(line_id);
	if (l == nullptr || l->owner != owner) {
		err = "Metro line not found";
		return false;
	}
	l->color_index = static_cast<uint8_t>(color_index % METRO_LINE_COLOR_COUNT);
	sys.RebuildAllLinePaths();
	return true;
}

uint16_t MetroBuyTrain(CompanyID owner, uint16_t line_id, MetroTrainModel model, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroLine *l = sys.FindLine(line_id);
	if (l == nullptr || l->owner != owner) {
		err = "Select a valid Metro Line first";
		return 0;
	}
	if (!l->path_valid || l->cached_path.size() < 2) {
		err = "Line route is not connected yet (add 2+ connected stations)";
		return 0;
	}
	const MetroTrainSpec &spec = GetMetroTrainSpec(model);
	int cur_year = TimerGameCalendar::year.base();
	if (cur_year < spec.intro_year) {
		err = fmt::format("{} unlocks in {}", spec.name, spec.intro_year);
		return 0;
	}
	if (!CanCompanyAfford(owner, spec.buy_cost)) {
		err = "Insufficient funds to purchase metro trainset";
		return 0;
	}
	DeductMetroCost(owner, spec.buy_cost, ExpensesType::NewVehicles);

	uint existing_on_line = 0;
	for (const MetroTrain &ot : sys.GetTrains()) {
		if (ot.line_id == line_id) existing_on_line++;
	}

	MetroTrain tr;
	tr.id = sys.AllocateTrainID();
	tr.owner = owner;
	tr.line_id = line_id;
	tr.model = model;
	tr.capacity = spec.capacity;
	/* Stagger newly purchased trains along the route for immediate headway distribution */
	uint32_t offset = (existing_on_line * 4) % static_cast<uint32_t>(l->cached_path.size());
	tr.path_index = offset;
	tr.tile = l->cached_path[offset].tile;
	tr.level = l->cached_path[offset].level;

	sys.GetTrainsMut().push_back(std::move(tr));
	sys.RefreshTrainPoses();
	return sys.GetTrains().back().id;
}

bool MetroSellTrain(CompanyID owner, uint16_t train_id, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroTrain *tr = sys.FindTrain(train_id);
	if (tr == nullptr || tr->owner != owner) {
		err = "Metro train not found";
		return false;
	}
	const MetroTrainSpec &spec = GetMetroTrainSpec(tr->model);
	Money refund = spec.buy_cost / 2;
	{
		AutoRestoreBackup cur_comp(_current_company, owner);
		SubtractMoneyFromCompany(owner, CommandCost(ExpensesType::NewVehicles, -refund));
	}
	auto &trains = sys.GetTrainsMut();
	trains.erase(std::remove_if(trains.begin(), trains.end(), [&](const MetroTrain &m) {
		return m.id == train_id;
	}), trains.end());
	return true;
}

bool MetroToggleTrainStopped(CompanyID owner, uint16_t train_id, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroTrain *tr = sys.FindTrain(train_id);
	if (tr == nullptr || tr->owner != owner) {
		err = "Metro train not found";
		return false;
	}
	tr->stopped = !tr->stopped;
	if (tr->stopped) tr->current_speed_kmh = 0;
	return true;
}

bool MetroReverseTrain(CompanyID owner, uint16_t train_id, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroTrain *tr = sys.FindTrain(train_id);
	if (tr == nullptr || tr->owner != owner) {
		err = "Metro train not found";
		return false;
	}
	const MetroLine *l = sys.FindLine(tr->line_id);
	if (l != nullptr && !l->cached_path.empty()) {
		uint32_t n = static_cast<uint32_t>(l->cached_path.size());
		if (!tr->reverse_dir) {
			if (tr->frac > 0.01f && tr->path_index + 1 < n) {
				tr->path_index++;
				tr->frac = 1.0f - tr->frac;
			}
		} else {
			if (tr->frac > 0.01f && tr->path_index > 0) {
				tr->path_index--;
				tr->frac = 1.0f - tr->frac;
			}
		}
	}
	tr->reverse_dir = !tr->reverse_dir;
	tr->last_stop_station = StationID::Invalid();
	tr->at_station = false;
	tr->dwell_ticks = 0;
	sys.RefreshTrainPoses();
	return true;
}

bool MetroRenameTrain(CompanyID owner, uint16_t train_id, const std::string &name, std::string &err)
{
	MetroSystem &sys = GetMetroSystem();
	MetroTrain *tr = sys.FindTrain(train_id);
	if (tr == nullptr || tr->owner != owner) {
		err = "Metro train not found";
		return false;
	}
	tr->custom_name = name.substr(0, 64);
	return true;
}
