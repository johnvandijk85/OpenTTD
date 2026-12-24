/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file preset_map_sl.cpp Sparse RIFF chunk handler ("PRM0") for persisting preset map architectural styles and landmarks. */

#include "../stdafx.h"
#include "../preset_map.h"
#include "../map_func.h"
#include "saveload.h"

#include <algorithm>
#include <vector>

#include "../safeguards.h"

namespace {

static constexpr uint16_t PRM0_SL_VERSION = 1;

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

} // namespace

struct PRM0ChunkHandler : ChunkHandler {
	PRM0ChunkHandler() : ChunkHandler("PRM0", ChunkType::Riff) {}

	void Save() const override
	{
		const PresetMapOverlay &ov = GetPresetMapOverlay();
		std::vector<uint8_t> buf;
		if (!ov.IsActive()) {
			SlSetLength(0);
			return;
		}
		buf.reserve(65536);
		PushU16(buf, PRM0_SL_VERSION);
		PushU8(buf, ov.GetPresetNumericId());
		const uint8_t *dg = ov.GetDistrictGrid();
		buf.insert(buf.end(), dg, dg + PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H);

		struct Rec { uint32_t tile; PresetTileMeta meta; };
		std::vector<Rec> sparse;
		uint32_t sz = Map::Size();
		for (uint32_t t = 0; t < sz; t++) {
			PresetTileMeta m = ov.GetRawTileMeta(TileIndex{t});
			if (m.arch_style != 0 || m.landmark_id != 0 || m.arch_facing != 0) {
				sparse.push_back({t, m});
			}
		}
		PushU32(buf, static_cast<uint32_t>(sparse.size()));
		for (const auto &r : sparse) {
			PushU32(buf, r.tile);
			PushU8(buf, r.meta.arch_style);
			PushU8(buf, r.meta.landmark_id);
			PushU8(buf, r.meta.arch_facing);
		}

		SlSetLength(buf.size());
		SlCopy<VarFileType::U8>(buf);
	}

	void Load() const override
	{
		size_t chunk_len = SlGetFieldLength();
		PresetMapOverlay &ov = GetPresetMapOverlay();
		ov.Reset();
		if (chunk_len == 0) return;

		constexpr size_t kMinLen = 2 + 1 + PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H + 4;
		if (chunk_len < kMinLen) {
			for (size_t i = 0; i < chunk_len; i++) SlReadByte();
			return;
		}

		uint16_t ver = ReadU16();
		if (ver != PRM0_SL_VERSION) {
			for (size_t i = 2; i < chunk_len; i++) SlReadByte();
			return;
		}

		uint8_t pid = ReadU8();
		uint8_t dg[PresetMapOverlay::DISTRICT_GRID_W * PresetMapOverlay::DISTRICT_GRID_H]{};
		for (size_t i = 0; i < sizeof(dg); i++) dg[i] = ReadU8();
		uint32_t count = ReadU32();
		size_t remaining = chunk_len - kMinLen;
		uint32_t max_count = static_cast<uint32_t>(remaining / 7);
		uint32_t read_count = std::min(count, max_count);

		ov.SetActivePreset(pid, Map::SizeX(), Map::SizeY());
		ov.SetDistrictGrid(dg);
		for (uint32_t i = 0; i < read_count; i++) {
			TileIndex tile{ReadU32()};
			PresetTileMeta m;
			m.arch_style = ReadU8();
			m.landmark_id = ReadU8();
			m.arch_facing = ReadU8();
			if (tile < Map::Size()) ov.SetTileMeta(tile, m);
		}
		size_t consumed = static_cast<size_t>(read_count) * 7;
		for (size_t i = consumed; i < remaining; i++) SlReadByte();
	}
};

static const PRM0ChunkHandler PRM0;
static const ChunkHandlerRef preset_map_chunk_handlers[] = { PRM0 };
extern const ChunkHandlerTable _preset_map_chunk_handlers(preset_map_chunk_handlers);
