/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_3d_bridge.h Pure C++ bridge between OpenTTD world state and Godot 3D renderer. */

#ifndef GODOT_3D_BRIDGE_H
#define GODOT_3D_BRIDGE_H

#include <cstdint>
#include <string>
#include <vector>

enum class Godot3DClimate : uint8_t {
	Temperate = 0,
	Arctic = 1,
	Tropic = 2,
	Toyland = 3,
};

enum class Godot3DTileClass : uint8_t {
	Clear = 0,
	Water,
	Coast,
	Rail,
	Road,
	RoadRailCrossing,
	Station,
	Depot,
	BridgeRamp,
	Tunnel,
	House,
	Industry,
	Trees,
	Object,
	Void,
};

enum class Godot3DStationKind : uint8_t {
	None = 0,
	Rail,
	Airport,
	Truck,
	Bus,
	Dock,
	Buoy,
	RailWaypoint,
	RoadWaypoint,
};

struct Godot3DWorldMeta {
	uint32_t size_x = 0;
	uint32_t size_y = 0;
	uint32_t map_generation = 0;
	Godot3DClimate climate = Godot3DClimate::Temperate;
	uint8_t snow_line_height = 255;
	uint32_t tick_counter = 0;
	bool has_valid_map = false;
	bool camera_jump_pending = false;
	float jump_target_gx = 0.0f;
	float jump_target_gy = 0.0f;
	float jump_target_gz = 0.0f;
	int32_t follow_vehicle_id = -1;
	int32_t zoom_steps_pending = 0;
};

struct Godot3DTileData {
	uint8_t corner_n = 0;
	uint8_t corner_w = 0;
	uint8_t corner_e = 0;
	uint8_t corner_s = 0;

	uint8_t foundation_type = 0; ///< 0 = none, 1 = leveled, 2 = inclined
	uint8_t f_n = 0;
	uint8_t f_w = 0;
	uint8_t f_e = 0;
	uint8_t f_s = 0;

	Godot3DTileClass tile_class = Godot3DTileClass::Clear;
	uint8_t ground_kind = 0;   ///< 0=grass, 1=rough, 2=rocks, 3=fields, 4=snow, 5=desert
	uint8_t ground_density = 0;
	uint8_t water_class = 3;   ///< 0=sea, 1=canal, 2=river, 3=invalid
	uint8_t water_kind = 0;    ///< 0=clear, 1=coast, 2=lock, 3=depot

	uint8_t rail_bits = 0;     ///< 6-bit TrackBits
	uint8_t rail_type = 0;     ///< 0=normal, 1=electrified, 2=monorail, 3=maglev
	uint8_t signal_mask = 0;   ///< 6-bit track signal presence
	uint8_t signal_red_mask = 0;
	uint8_t road_bits = 0;     ///< 4-bit RoadBits (NW=1, SW=2, SE=4, NE=8)
	uint8_t tram_bits = 0;
	bool has_road = false;
	bool has_tram = false;

	Godot3DStationKind station_kind = Godot3DStationKind::None;
	uint8_t dir = 0;           ///< DiagDirection (0..3) or Axis (0..1)
	uint8_t variant = 0;       ///< Bridge type / gfx / depot variant
	bool is_bridge_ramp = false;
	bool is_tunnel = false;
	bool bridge_above = false;
	uint8_t bridge_above_axis = 0;
	uint8_t bridge_above_height = 0;
	uint8_t bridge_above_type = 0;
	uint8_t bridge_above_transport = 0; ///< 0=rail, 1=road, 2=water/aqueduct
	uint8_t bridge_above_rail_type = 0; ///< 0=normal, 1=electrified, 2=monorail, 3=maglev
	bool bridge_above_has_road = false;
	bool bridge_above_has_tram = false;

	uint8_t tree_count = 0;
	uint8_t tree_type = 0;
	uint8_t construction_stage = 3;
	uint8_t lock_part = 0;
	uint16_t extra_id = 0;
	uint32_t owner_rgb = 0x909090u;
};

enum class Godot3DVehicleKind : uint8_t {
	Train = 0,
	Road = 1,
	Ship = 2,
	Aircraft = 3,
	Rotor = 4,
	Effect = 5,
};

struct Godot3DVehicleData {
	int32_t id = -1;
	Godot3DVehicleKind kind = Godot3DVehicleKind::Train;
	uint8_t subtype = 0; ///< Train: 1=front; Road: 1=bus,2=tram; Air: 1=heli; Effect: 0=smoke/other
	uint8_t variant = 0; ///< Train: 0=pax,1=coal/bulk,2=freight,3=loco; Railtype/cargo distinction
	float gx = 0.0f;
	float gy = 0.0f;
	float gz = 0.0f;
	uint8_t dir = 0; ///< OpenTTD Direction 0..7
	float speed_norm = 0.0f;
	uint32_t colour_rgb = 0xD04030u;
	uint32_t secondary_rgb = 0x586068u;
	bool is_crashed = false;
	bool is_stopped = false;
};

static constexpr int GODOT_3D_MAX_SUBVIEWPORTS = 6;

struct Godot3DSubViewportData {
	uint8_t slot = 0; ///< 1..GODOT_3D_MAX_SUBVIEWPORTS
	int32_t left = 0;
	int32_t top = 0;
	int32_t width = 0;
	int32_t height = 0;
	float target_gx = 0.0f;
	float target_gy = 0.0f;
	float target_gz = 0.0f;
	int32_t follow_vehicle_id = -1;
	float zoom_distance = 18.0f;
	bool shaded_grey = false;
	bool is_vehicle_view = false;
};

struct Godot3DSelectionData {
	bool active = false;
	int32_t pos_tx = 0;
	int32_t pos_ty = 0;
	int32_t size_tx = 1;
	int32_t size_ty = 1;
	int32_t outer_tx = 0;
	int32_t outer_ty = 0;
	bool is_diagonal = false;
	bool is_red = false;
	int32_t red_tx = -1;
	int32_t red_ty = -1;
	uint8_t style = 0; ///< 0=none, 1=rect, 2=point, 3=line, 4=rail
};

struct Godot3DLabelData {
	enum class Kind : uint8_t {
		Town = 0,
		Station = 1,
		Industry = 2,
		Sign = 3,
	};

	Kind kind = Kind::Town;
	float gx = 0.0f;
	float gy = 0.0f;
	float gz = 0.0f;
	uint32_t colour_rgb = 0xFFFFFFu;
	std::string text;
};

struct Godot3DIndustryInfo {
	uint16_t type = 0;
	int32_t tx = 0;
	int32_t ty = 0;
	int32_t width = 1;
	int32_t height = 1;
	std::string name;
};

struct Godot3DTransportSample {
	std::string kind;
	int32_t tx = 0;
	int32_t ty = 0;
};

void Godot3DSetEnabled(bool enabled);
bool Godot3DIsEnabled();

bool Godot3DGetWorldMeta(Godot3DWorldMeta &out, bool consume_jump = true);
uint64_t Godot3DGetChunkHash(int cx, int cy, int chunk_size);
void Godot3DFillChunk(int cx, int cy, int chunk_size, std::vector<Godot3DTileData> &out);
void Godot3DFillChunkPadded(int cx, int cy, int chunk_size, int pad, std::vector<Godot3DTileData> &out);
void Godot3DCollectVehicles(std::vector<Godot3DVehicleData> &out);
void Godot3DGetSelection(Godot3DSelectionData &out);
void Godot3DCollectLabels(std::vector<Godot3DLabelData> &out, int max_labels = 128);
void Godot3DCollectIndustries(std::vector<Godot3DIndustryInfo> &out);
void Godot3DCollectTransportSamples(std::vector<Godot3DTransportSample> &out);
bool Godot3DStartNewGame(int climate, uint32_t seed);

void Godot3DSetPick(bool valid, int32_t tx, int32_t ty, int32_t world_x, int32_t world_y, int32_t vehicle_id);
bool Godot3DGetPick(int32_t &tx, int32_t &ty, int32_t &world_x, int32_t &world_y, int32_t &vehicle_id);
bool Godot3DIsPointOverUI(int screen_x, int screen_y);
void Godot3DSyncViewportFocus(float gx, float gz, float distance = 32.0f);

void Godot3DClearMainWindowRect(int left, int top, int right, int bottom);
uint8_t Godot3DRegisterSubViewport(const void *win_ptr);
void Godot3DClearSubViewportRect(uint8_t slot, int left, int top, int right, int bottom);
void Godot3DCollectSubViewports(std::vector<Godot3DSubViewportData> &out);
bool Godot3DOpenFirstVehicleWindow();
void Godot3DNotifyCameraJump();
void Godot3DNotifyMapChanged();
void Godot3DNotifyZoom(int32_t delta_steps);

#endif /* GODOT_3D_BRIDGE_H */
