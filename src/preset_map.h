/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file preset_map.h Real-world preset map loader, world generator, and architectural overlay. */

#ifndef PRESET_MAP_H
#define PRESET_MAP_H

#include "tile_type.h"

#include <cstdint>
#include <string>
#include <vector>

struct PresetTileMeta {
	uint8_t arch_style = 0;   ///< Godot3DArchStyle
	uint8_t landmark_id = 0;  ///< 1..21 = Godot3DLandmarkKind, 33..48 = 32 + Godot3DSquareKind
	uint8_t arch_facing = 0;  ///< bits 0..1 = facing (0..3), bit 2 (0x04) = diagonal 45° building facing on TileType::House (yaw = (rot & 3) * 90° + 45°), bit 4 (0x10) = dedicated plaza/square tile (bits 0..3 = role: 0=open, 1=perim, 2=center, 4=lawn, 8=pond), bit 5 (0x20) = Dutch red brick (klinker) road, bit 6 = landmark subtile, bit 7 = facing valid
};

struct PresetMapDescriptor {
	std::string id;
	std::string name;
	std::string subtitle;
	std::string description;
	uint16_t size_x = 0;
	uint16_t size_y = 0;
	uint16_t default_year = 1990;
	uint8_t numeric_id = 0;
	bool available = false;
};

class PresetMapOverlay {
public:
	static constexpr uint32_t DISTRICT_GRID_W = 64;
	static constexpr uint32_t DISTRICT_GRID_H = 64;

	void Reset(uint32_t sx = 0, uint32_t sy = 0);
	void SetActivePreset(uint8_t numeric_id, uint32_t sx, uint32_t sy);
	bool IsActive() const { return this->preset_numeric_id != 0 && this->size_x > 0 && this->size_y > 0; }
	uint8_t GetPresetNumericId() const { return this->preset_numeric_id; }
	uint32_t GetSizeX() const { return this->size_x; }
	uint32_t GetSizeY() const { return this->size_y; }

	void SetDistrictGrid(const uint8_t *grid4096);
	const uint8_t *GetDistrictGrid() const { return this->district_style; }

	void SetTileMeta(TileIndex tile, const PresetTileMeta &meta);
	PresetTileMeta GetTileMeta(TileIndex tile) const;
	PresetTileMeta GetRawTileMeta(TileIndex tile) const;

	uint8_t ResolveDistrictStyle(uint32_t tx, uint32_t ty) const;

private:
	uint8_t preset_numeric_id = 0;
	uint32_t size_x = 0;
	uint32_t size_y = 0;
	uint8_t district_style[DISTRICT_GRID_W * DISTRICT_GRID_H]{};
	std::vector<PresetTileMeta> tiles;
};

PresetMapOverlay &GetPresetMapOverlay();

std::vector<PresetMapDescriptor> GetPresetMapCatalog();
bool LoadPresetMapPreviewRGBA(const std::string &preset_id, int32_t &out_w, int32_t &out_h, std::vector<uint8_t> &rgba);

/** Queue a preset map to be generated on the next SwitchMode::NewGame / MakeNewGame(). */
bool RequestPresetMapNewGame(const std::string &preset_id, int32_t start_year, int32_t industry_density);
bool HasPendingPresetMapNewGame();
void ClearPendingPresetMapNewGame();
std::string GetPendingPresetMapId();

/** Build the currently pending preset map world (invoked inside _GenerateWorld for GWM_PRESET). */
bool GeneratePresetWorld();

/** Helper exposed for unit tests and direct world generation. */
bool GeneratePresetWorldById(const std::string &preset_id);

#endif /* PRESET_MAP_H */
