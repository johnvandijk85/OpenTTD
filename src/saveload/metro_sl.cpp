/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file metro_sl.cpp Sparse Riff chunk handler ("MTR0") for saving and loading the multi-level underground metro system. */

#include "../stdafx.h"
#include "../metro.h"
#include "../map_func.h"
#include "saveload.h"

#include <bit>
#include <vector>

#include "../safeguards.h"

namespace {

static constexpr uint16_t METRO_SL_VERSION = 3;

void PushU8(std::vector<uint8_t> &b, uint8_t v) { b.push_back(v); }
void PushU16(std::vector<uint8_t> &b, uint16_t v)
{
	b.push_back(static_cast<uint8_t>(v & 0xFF));
	b.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}
void PushU32(std::vector<uint8_t> &b, uint32_t v)
{
	for (int i = 0; i < 4; i++) b.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
}
void PushI64(std::vector<uint8_t> &b, int64_t v)
{
	uint64_t u = static_cast<uint64_t>(v);
	for (int i = 0; i < 8; i++) b.push_back(static_cast<uint8_t>((u >> (i * 8)) & 0xFF));
}
void PushF32(std::vector<uint8_t> &b, float v)
{
	PushU32(b, std::bit_cast<uint32_t>(v));
}
void PushStr(std::vector<uint8_t> &b, const std::string &s)
{
	uint16_t len = static_cast<uint16_t>(std::min<size_t>(s.size(), 1024));
	PushU16(b, len);
	for (uint16_t i = 0; i < len; i++) b.push_back(static_cast<uint8_t>(s[i]));
}

uint8_t ReadU8() { return SlReadByte(); }
uint16_t ReadU16()
{
	uint16_t lo = SlReadByte();
	uint16_t hi = SlReadByte();
	return static_cast<uint16_t>(lo | (hi << 8));
}
uint32_t ReadU32()
{
	uint32_t v = 0;
	for (int i = 0; i < 4; i++) v |= static_cast<uint32_t>(SlReadByte()) << (i * 8);
	return v;
}
int64_t ReadI64()
{
	uint64_t u = 0;
	for (int i = 0; i < 8; i++) u |= static_cast<uint64_t>(SlReadByte()) << (i * 8);
	return static_cast<int64_t>(u);
}
float ReadF32()
{
	return std::bit_cast<float>(ReadU32());
}
std::string ReadStr()
{
	uint16_t len = ReadU16();
	std::string s;
	s.reserve(len);
	for (uint16_t i = 0; i < len; i++) s.push_back(static_cast<char>(SlReadByte()));
	return s;
}

} // namespace

struct MTR0ChunkHandler : ChunkHandler {
	MTR0ChunkHandler() : ChunkHandler("MTR0", ChunkType::Riff) {}

	void Save() const override
	{
		const MetroSystem &sys = GetMetroSystem();
		std::vector<uint8_t> buf;
		buf.reserve(4096);

		PushU16(buf, METRO_SL_VERSION);
		PushU16(buf, static_cast<uint16_t>(sys.GetNextLineID()));
		PushU16(buf, static_cast<uint16_t>(sys.GetNextTrainID()));

		/* Sparse non-empty cells */
		struct SparseRec { uint32_t tile; uint8_t level; MetroCell cell; };
		std::vector<SparseRec> sparse;
		if (sys.IsInitialized()) {
			uint32_t sz = Map::Size();
			for (uint32_t t = 0; t < sz; t++) {
				for (uint8_t lv = 0; lv < METRO_NUM_LEVELS; lv++) {
					const MetroCell &mc = sys.GetCellConst(TileIndex{t}, lv);
					if (!mc.IsEmpty()) sparse.push_back({t, lv, mc});
				}
			}
		}
		PushU32(buf, static_cast<uint32_t>(sparse.size()));
		for (const auto &r : sparse) {
			PushU32(buf, r.tile);
			PushU8(buf, r.level);
			PushU8(buf, static_cast<uint8_t>(r.cell.kind));
			PushU8(buf, r.cell.track_bits);
			PushU8(buf, r.cell.dir);
			PushU8(buf, r.cell.owner.base());
			PushU16(buf, r.cell.station_id.base());
			PushU8(buf, r.cell.line_color);
		}

		/* Metro lines */
		const auto &lines = sys.GetLines();
		PushU32(buf, static_cast<uint32_t>(lines.size()));
		for (const MetroLine &l : lines) {
			PushU16(buf, l.id);
			PushU8(buf, l.owner.base());
			PushStr(buf, l.name);
			PushU8(buf, l.color_index);
			PushU8(buf, l.is_loop ? 1 : 0);
			PushU32(buf, l.riders_this_month);
			PushI64(buf, l.profit_this_month.base());
			PushU16(buf, static_cast<uint16_t>(l.stops.size()));
			for (StationID sid : l.stops) PushU16(buf, sid.base());
		}

		/* Metro trains */
		const auto &trains = sys.GetTrains();
		PushU32(buf, static_cast<uint32_t>(trains.size()));
		for (const MetroTrain &tr : trains) {
			PushU16(buf, tr.id);
			PushU8(buf, tr.owner.base());
			PushU16(buf, tr.line_id);
			PushU8(buf, static_cast<uint8_t>(tr.model));
			PushU32(buf, tr.path_index);
			PushF32(buf, tr.frac);
			PushU8(buf, tr.reverse_dir ? 1 : 0);
			PushU16(buf, tr.dwell_ticks);
			PushU8(buf, tr.at_station ? 1 : 0);
			PushU16(buf, tr.current_station.base());
			PushU16(buf, tr.last_stop_station.base());
			PushU16(buf, tr.passengers);
			PushU16(buf, tr.cargo_origin_station.base());
			PushU32(buf, tr.cargo_origin_tile.base());
			PushU16(buf, tr.transit_ticks);
			PushI64(buf, tr.profit_this_year.base());
			PushI64(buf, tr.profit_last_year.base());
			PushU8(buf, tr.stopped ? 1 : 0);
			PushStr(buf, tr.custom_name);
		}

		SlSetLength(buf.size());
		SlCopy<VarFileType::U8>(buf);
	}

	void Load() const override
	{
		size_t chunk_len = SlGetFieldLength();
		MetroSystem &sys = GetMetroSystem();
		sys.Allocate(Map::SizeX(), Map::SizeY());
		if (chunk_len < 14) {
			for (size_t i = 0; i < chunk_len; i++) SlReadByte();
			return;
		}

		uint16_t ver = ReadU16();
		if (ver < 1 || ver > METRO_SL_VERSION) {
			for (size_t i = 2; i < chunk_len; i++) SlReadByte();
			return;
		}

		uint16_t nl = ReadU16();
		uint16_t nt = ReadU16();
		sys.SetNextIDs(nl, nt);

		uint32_t cell_count = ReadU32();
		for (uint32_t i = 0; i < cell_count; i++) {
			TileIndex tile{ReadU32()};
			uint8_t lv = ReadU8();
			uint8_t kind = ReadU8();
			uint8_t bits = ReadU8();
			uint8_t dir = ReadU8();
			Owner owner{ReadU8()};
			StationID st_id{ReadU16()};
			uint8_t lcol = ReadU8();
			if (tile < Map::Size() && lv < METRO_NUM_LEVELS) {
				MetroCell &mc = sys.GetCell(tile, lv);
				mc.kind = static_cast<MetroCellKind>(kind);
				mc.track_bits = bits;
				mc.dir = dir;
				mc.owner = owner;
				mc.station_id = st_id;
				mc.line_color = lcol;
			}
		}

		uint32_t line_count = ReadU32();
		sys.GetLinesMut().reserve(line_count);
		for (uint32_t i = 0; i < line_count; i++) {
			MetroLine l;
			l.id = ReadU16();
			l.owner = Owner{ReadU8()};
			l.name = ReadStr();
			l.color_index = ReadU8();
			l.is_loop = (ReadU8() != 0);
			l.riders_this_month = ReadU32();
			l.profit_this_month = ReadI64();
			uint16_t nstops = ReadU16();
			l.stops.reserve(nstops);
			for (uint16_t s = 0; s < nstops; s++) {
				l.stops.push_back(StationID{ReadU16()});
			}
			sys.GetLinesMut().push_back(std::move(l));
		}

		uint32_t train_count = ReadU32();
		sys.GetTrainsMut().reserve(train_count);
		for (uint32_t i = 0; i < train_count; i++) {
			MetroTrain tr;
			tr.id = ReadU16();
			tr.owner = Owner{ReadU8()};
			tr.line_id = ReadU16();
			tr.model = static_cast<MetroTrainModel>(ReadU8());
			tr.capacity = GetMetroTrainSpec(tr.model).capacity;
			tr.path_index = ReadU32();
			tr.frac = ReadF32();
			tr.reverse_dir = (ReadU8() != 0);
			tr.dwell_ticks = ReadU16();
			tr.at_station = (ReadU8() != 0);
			tr.current_station = StationID{ReadU16()};
			tr.last_stop_station = StationID{ReadU16()};
			tr.passengers = ReadU16();
			tr.cargo_origin_station = StationID{ReadU16()};
			tr.cargo_origin_tile = TileIndex{ReadU32()};
			tr.transit_ticks = ReadU16();
			tr.profit_this_year = ReadI64();
			tr.profit_last_year = ReadI64();
			tr.stopped = (ver >= 2) ? (ReadU8() != 0) : false;
			if (ver >= 3) tr.custom_name = ReadStr();
			sys.GetTrainsMut().push_back(std::move(tr));
		}

		sys.RebuildAllLinePaths();
	}
};

static const MTR0ChunkHandler MTR0;
static const ChunkHandlerRef metro_chunk_handlers[] = { MTR0 };
extern const ChunkHandlerTable _metro_chunk_handlers(metro_chunk_handlers);
