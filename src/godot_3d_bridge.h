/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file godot_3d_bridge.h Pure C++ bridge between OpenTTD world state and Godot 3D renderer. */

#ifndef GODOT_3D_BRIDGE_H
#define GODOT_3D_BRIDGE_H

#include <algorithm>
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

enum class Godot3DHouseKind : uint8_t {
	SuburbanHouse = 0,
	OldHouse,
	TownHouse,
	Flats,
	ShopsAndOffices,
	OfficeMedium,
	OfficeTall,
	OfficeWide,
	Hotel,
	Cinema,
	Theatre,
	Church,
	Stadium,
	ShoppingMall,
	Warehouse,
	Park,
	Fountain,
	Statue,
	ToylandSpecial,
};

inline uint8_t Godot3DHouseVariantCount(Godot3DHouseKind kind)
{
	switch (kind) {
		case Godot3DHouseKind::SuburbanHouse:   return 12;
		case Godot3DHouseKind::OldHouse:        return 10;
		case Godot3DHouseKind::TownHouse:       return 10;
		case Godot3DHouseKind::ShopsAndOffices: return 8;
		case Godot3DHouseKind::Flats:           return 8;
		case Godot3DHouseKind::OfficeTall:      return 8;
		case Godot3DHouseKind::OfficeMedium:    return 6;
		case Godot3DHouseKind::OfficeWide:
		case Godot3DHouseKind::Hotel:
		case Godot3DHouseKind::Cinema:
		case Godot3DHouseKind::Theatre:
		case Godot3DHouseKind::Church:
		case Godot3DHouseKind::Warehouse:
		case Godot3DHouseKind::Park:
		case Godot3DHouseKind::ToylandSpecial:  return 4;
		case Godot3DHouseKind::ShoppingMall:
		case Godot3DHouseKind::Fountain:
		case Godot3DHouseKind::Statue:          return 3;
		case Godot3DHouseKind::Stadium:         return 2;
		default:                                return 4;
	}
}

inline uint8_t Godot3DSelectHouseDesign(Godot3DHouseKind kind, uint16_t north_hid, uint8_t era, uint8_t style, int north_tx, int north_ty)
{
	uint32_t h = (static_cast<uint32_t>(style) * 2654435761u) ^
	             (static_cast<uint32_t>(north_tx) * 374761393u) ^
	             (static_cast<uint32_t>(north_ty) * 668265263u) ^
	             (static_cast<uint32_t>(north_hid) * 2246822519u);
	h ^= (h >> 13);
	h *= 1274126177u;
	h ^= (h >> 16);

	if (kind == Godot3DHouseKind::Stadium) {
		uint32_t selector = static_cast<uint32_t>(style) ^ static_cast<uint32_t>(north_tx * 7 + north_ty * 13);
		if (era == 0) return static_cast<uint8_t>(selector & 1U);
		if (era == 1) {
			if (north_hid == 0x20) return (selector & 1U) ? 2 : 1;
			return static_cast<uint8_t>(selector & 1U);
		}
		if (era == 2) {
			if (north_hid == 0x20) return (selector & 1U) ? 3 : 2;
			return ((selector & 1U) == 0) ? 0 : 2;
		}
		if (north_hid == 0x20) return ((selector & 3U) == 0) ? 2 : 3;
		return (selector & 1U) ? 3 : 2;
	}
	if (kind == Godot3DHouseKind::OfficeTall && (north_hid == 0x04 || north_hid == 0x05)) {
		return 5;
	}
	if (kind == Godot3DHouseKind::ToylandSpecial) {
		if (north_hid == 0x66) return 0;
		if (north_hid == 0x67) return 1;
		if (north_hid == 0x6C) return 2;
		if (north_hid == 0x6D) return 3;
	}
	uint8_t count = Godot3DHouseVariantCount(kind);
	return static_cast<uint8_t>(h % count);
}

inline const char *Godot3DHouseKindName(Godot3DHouseKind kind)
{
	switch (kind) {
		case Godot3DHouseKind::SuburbanHouse:   return "suburban_house";
		case Godot3DHouseKind::OldHouse:        return "old_house";
		case Godot3DHouseKind::TownHouse:       return "town_house";
		case Godot3DHouseKind::Flats:           return "flats";
		case Godot3DHouseKind::ShopsAndOffices: return "shops_and_offices";
		case Godot3DHouseKind::OfficeMedium:    return "office_medium";
		case Godot3DHouseKind::OfficeTall:      return "office_tall";
		case Godot3DHouseKind::OfficeWide:      return "office_wide";
		case Godot3DHouseKind::Hotel:           return "hotel";
		case Godot3DHouseKind::Cinema:          return "cinema";
		case Godot3DHouseKind::Theatre:         return "theatre";
		case Godot3DHouseKind::Church:          return "church";
		case Godot3DHouseKind::Stadium:         return "stadium";
		case Godot3DHouseKind::ShoppingMall:    return "shopping_mall";
		case Godot3DHouseKind::Warehouse:       return "warehouse";
		case Godot3DHouseKind::Park:            return "park";
		case Godot3DHouseKind::Fountain:        return "fountain";
		case Godot3DHouseKind::Statue:          return "statue";
		case Godot3DHouseKind::ToylandSpecial:  return "toyland_special";
		default:                                return "suburban_house";
	}
}

struct Godot3DWorldMeta {
	uint32_t size_x = 0;
	uint32_t size_y = 0;
	uint32_t map_generation = 0;
	Godot3DClimate climate = Godot3DClimate::Temperate;
	uint8_t snow_line_height = 255;
	uint32_t tick_counter = 0;
	int32_t calendar_year = 1950;
	int32_t calendar_month = 0;   ///< 0=Jan .. 11=Dec
	int32_t calendar_day = 1;     ///< 1..31
	float season_phase = 0.0f;    ///< [0.0, 1.0): 0.0=Jan 1, ~0.25=Apr 1, ~0.50=Jul 1, ~0.75=Oct 1
	bool has_valid_map = false;
	bool camera_jump_pending = false;
	float jump_target_gx = 0.0f;
	float jump_target_gy = 0.0f;
	float jump_target_gz = 0.0f;
	int32_t follow_vehicle_id = -1;
	int32_t zoom_steps_pending = 0;
	bool in_title_menu = false;
};

struct Godot3DMetroCellData {
	uint8_t kind = 0;       ///< 0=none, 1=tunnel, 2=station, 3=depot, 4=ramp_to_deep, 5=ramp_to_shallow
	uint8_t track_bits = 0; ///< 4-bit cardinal mask (1=NW, 2=SW, 4=SE, 8=NE)
	uint8_t dir = 0;
	uint8_t line_color = 0; ///< 0=default concrete, 1..10 = metro line color_index + 1
	uint16_t station_id = 0xFFFFu;
	bool has_interchange_shaft = false;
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
	uint8_t roadside = 0;      ///< RoadTiles Roadside enum (0=barren,1=grass,2=paved,3=streetlights,5=trees,7=roadworks)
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
	uint8_t house_era = 0;   ///< 0=pre-1955, 1=1955-1974, 2=1975-1999, 3=2000+
	uint8_t house_style = 0; ///< Synchronized random bits across multi-tile buildings
	uint8_t arch_style = 0;  ///< Godot3DArchStyle (0=default, 1..9=Dutch/Damrak/Overhoeks styles)
	uint8_t landmark_id = 0; ///< Godot3DLandmarkKind (0=none, 1..21=Amsterdam landmarks, 33..48, 67..69, 77, 100..105=squares/parks, 49..66, 70..76, 78..99=extended landmarks, 106..205=extended Amsterdam 100 buildings, 206..209=Damrak hero buildings, 210..225=Overhoeks buildings)
	uint8_t arch_facing = 0; ///< bits 0..1 = facade dir, bit 2 (0x04) = +45° diagonal house facing, bit 4 (0x10) = plaza tile (bits 0..3 = role), bit 5 (0x20) = brick road, bit 6 = landmark subtile, bit 7 = facing valid
	uint16_t extra_id = 0;
	uint32_t owner_rgb = 0x909090u;
	Godot3DMetroCellData metro[2]{};
};

enum class Godot3DVehicleKind : uint8_t {
	Train = 0,
	Road = 1,
	Ship = 2,
	Aircraft = 3,
	Rotor = 4,
	Effect = 5,
};

enum class Godot3DWagonKind : uint8_t {
	Passenger = 0,
	Mail = 1,
	Coal = 2,
	IronOre = 3,
	CopperOre = 4,
	Oil = 5,
	Water = 6,
	Rubber = 7,
	Livestock = 8,
	Goods = 9,
	Grain = 10,
	Wood = 11,
	Steel = 12,
	Paper = 13,
	Armoured = 14,
	Food = 15,
	Fruit = 16,
	Sugar = 17,
	Toffee = 18,
	CottonCandy = 19,
	Cola = 20,
	Plastic = 21,
	Toys = 22,
	Batteries = 23,
	Sweets = 24,
	Bubbles = 25,
	FizzyDrinks = 26,
	Count = 27,
};

inline bool Godot3DWagonHasOpenCargo(Godot3DWagonKind kind)
{
	switch (kind) {
		case Godot3DWagonKind::Coal:
		case Godot3DWagonKind::IronOre:
		case Godot3DWagonKind::CopperOre:
		case Godot3DWagonKind::Grain:
		case Godot3DWagonKind::Wood:
		case Godot3DWagonKind::Steel:
		case Godot3DWagonKind::Paper:
		case Godot3DWagonKind::Fruit:
		case Godot3DWagonKind::Sugar:
		case Godot3DWagonKind::Toffee:
		case Godot3DWagonKind::CottonCandy:
		case Godot3DWagonKind::Batteries:
		case Godot3DWagonKind::Bubbles:
		case Godot3DWagonKind::FizzyDrinks:
			return true;
		default:
			return false;
	}
}

inline const char *Godot3DWagonKindName(Godot3DWagonKind kind)
{
	switch (kind) {
		case Godot3DWagonKind::Passenger:    return "passenger";
		case Godot3DWagonKind::Mail:         return "mail";
		case Godot3DWagonKind::Coal:         return "coal";
		case Godot3DWagonKind::IronOre:      return "iron_ore";
		case Godot3DWagonKind::CopperOre:    return "copper_ore";
		case Godot3DWagonKind::Oil:          return "oil";
		case Godot3DWagonKind::Water:        return "water";
		case Godot3DWagonKind::Rubber:       return "rubber";
		case Godot3DWagonKind::Livestock:    return "livestock";
		case Godot3DWagonKind::Goods:        return "goods";
		case Godot3DWagonKind::Grain:        return "grain";
		case Godot3DWagonKind::Wood:         return "wood";
		case Godot3DWagonKind::Steel:        return "steel";
		case Godot3DWagonKind::Paper:        return "paper";
		case Godot3DWagonKind::Armoured:     return "armoured";
		case Godot3DWagonKind::Food:         return "food";
		case Godot3DWagonKind::Fruit:        return "fruit";
		case Godot3DWagonKind::Sugar:        return "sugar";
		case Godot3DWagonKind::Toffee:       return "toffee";
		case Godot3DWagonKind::CottonCandy:  return "cotton_candy";
		case Godot3DWagonKind::Cola:         return "cola";
		case Godot3DWagonKind::Plastic:      return "plastic";
		case Godot3DWagonKind::Toys:         return "toys";
		case Godot3DWagonKind::Batteries:    return "batteries";
		case Godot3DWagonKind::Sweets:       return "sweets";
		case Godot3DWagonKind::Bubbles:      return "bubbles";
		case Godot3DWagonKind::FizzyDrinks:  return "fizzy_drinks";
		default:                             return "goods";
	}
}

enum class Godot3DAircraftKind : uint8_t {
	LightProp = 0,           ///< Small vintage prop plane (slow, <=49 pax)
	HeavyPropliner = 1,      ///< 4-engine propliner (slow, >=50 pax)
	RegionalJet = 2,         ///< Compact rear-engine T-tail regional jet (subsonic, <105 pax)
	NarrowbodyJet = 3,       ///< Classic twin-engine medium airliner (105..189 pax)
	WidebodyTrijet = 4,      ///< Widebody 3-engine DC-10/MD-11 class (190..244 pax)
	WidebodyTwin = 5,        ///< Long-haul widebody twinjet 777/A330 class (245..284 pax)
	JumboJet = 6,            ///< Humped upper-deck 4-engine 747 class (285..349 pax)
	SuperJumbo = 7,          ///< Full double-decker 4-engine A380 class (>=350 pax)
	LightCargoFreighter = 8, ///< High-wing boxy cargo plane (small freight refit or small high-mail combi)
	HeavyCargoFreighter = 9, ///< 4-engine heavy widebody freighter (large freight refit or heavy combi)
	SupersonicSST = 10,      ///< Concorde-style needle-nose delta-wing supersonic (>=1500 km/h)
	SupersonicHeavy = 11,    ///< Canard + twin-canted-fin heavy/high-cargo supersonic (>=1500 km/h, >=115 pax or >=40 mail)
	LightHelicopter = 12,    ///< Classic skid-mounted light helicopter
	HeavyHelicopter = 13,    ///< Fast twin-turbine sponson/stub-wing heavy helicopter
	Count = 14,
};

inline const char *Godot3DAircraftKindName(Godot3DAircraftKind kind)
{
	switch (kind) {
		case Godot3DAircraftKind::LightProp:           return "light_prop";
		case Godot3DAircraftKind::HeavyPropliner:      return "heavy_propliner";
		case Godot3DAircraftKind::RegionalJet:         return "regional_jet";
		case Godot3DAircraftKind::NarrowbodyJet:       return "narrowbody_jet";
		case Godot3DAircraftKind::WidebodyTrijet:      return "widebody_trijet";
		case Godot3DAircraftKind::WidebodyTwin:        return "widebody_twin";
		case Godot3DAircraftKind::JumboJet:            return "jumbo_jet";
		case Godot3DAircraftKind::SuperJumbo:          return "super_jumbo";
		case Godot3DAircraftKind::LightCargoFreighter: return "light_cargo_freighter";
		case Godot3DAircraftKind::HeavyCargoFreighter: return "heavy_cargo_freighter";
		case Godot3DAircraftKind::SupersonicSST:       return "supersonic_sst";
		case Godot3DAircraftKind::SupersonicHeavy:     return "supersonic_heavy";
		case Godot3DAircraftKind::LightHelicopter:     return "light_helicopter";
		case Godot3DAircraftKind::HeavyHelicopter:     return "heavy_helicopter";
		default:                                       return "narrowbody_jet";
	}
}

inline Godot3DAircraftKind Godot3DClassifyAircraft(bool is_helicopter, bool is_fast_runway, uint16_t max_speed_kmh, uint16_t pax_cap, uint16_t mail_cap, bool is_freight_refit)
{
	if (is_helicopter) {
		return (max_speed_kmh >= 420 || pax_cap >= 50 || is_freight_refit)
			? Godot3DAircraftKind::HeavyHelicopter
			: Godot3DAircraftKind::LightHelicopter;
	}
	if (max_speed_kmh >= 1500) {
		return (pax_cap >= 115 || mail_cap >= 40)
			? Godot3DAircraftKind::SupersonicHeavy
			: Godot3DAircraftKind::SupersonicSST;
	}
	if (max_speed_kmh < 600) {
		if (is_freight_refit) return Godot3DAircraftKind::LightCargoFreighter;
		return (pax_cap >= 50) ? Godot3DAircraftKind::HeavyPropliner : Godot3DAircraftKind::LightProp;
	}
	bool high_cargo_ratio = (mail_cap >= 18) &&
		(static_cast<uint32_t>(mail_cap) * 100u >= std::max<uint32_t>(pax_cap, 1u) * 27u);
	if (is_freight_refit || high_cargo_ratio) {
		return (pax_cap >= 140 || (is_fast_runway && pax_cap >= 110))
			? Godot3DAircraftKind::HeavyCargoFreighter
			: Godot3DAircraftKind::LightCargoFreighter;
	}
	if (pax_cap >= 350) return Godot3DAircraftKind::SuperJumbo;
	if (pax_cap >= 285) return Godot3DAircraftKind::JumboJet;
	if (pax_cap >= 245) return Godot3DAircraftKind::WidebodyTwin;
	if (pax_cap >= 190) return Godot3DAircraftKind::WidebodyTrijet;
	if (pax_cap >= 105) return Godot3DAircraftKind::NarrowbodyJet;
	return Godot3DAircraftKind::RegionalJet;
}

inline uint8_t Godot3DComputeAircraftScalePct(Godot3DAircraftKind kind, uint16_t pax_cap, uint16_t mail_cap)
{
	uint32_t total_load = static_cast<uint32_t>(pax_cap) + static_cast<uint32_t>(mail_cap) * 2u;
	uint32_t nominal = 180u;
	switch (kind) {
		case Godot3DAircraftKind::LightProp:           nominal = 40u; break;
		case Godot3DAircraftKind::HeavyPropliner:      nominal = 80u; break;
		case Godot3DAircraftKind::RegionalJet:         nominal = 105u; break;
		case Godot3DAircraftKind::NarrowbodyJet:       nominal = 190u; break;
		case Godot3DAircraftKind::WidebodyTrijet:      nominal = 280u; break;
		case Godot3DAircraftKind::WidebodyTwin:        nominal = 330u; break;
		case Godot3DAircraftKind::JumboJet:            nominal = 400u; break;
		case Godot3DAircraftKind::SuperJumbo:          nominal = 560u; break;
		case Godot3DAircraftKind::LightCargoFreighter: nominal = 110u; break;
		case Godot3DAircraftKind::HeavyCargoFreighter: nominal = 290u; break;
		case Godot3DAircraftKind::SupersonicSST:       nominal = 150u; break;
		case Godot3DAircraftKind::SupersonicHeavy:     nominal = 210u; break;
		case Godot3DAircraftKind::LightHelicopter:     nominal = 70u; break;
		case Godot3DAircraftKind::HeavyHelicopter:     nominal = 95u; break;
		default:                                       nominal = 180u; break;
	}
	int32_t diff = static_cast<int32_t>(total_load) - static_cast<int32_t>(nominal);
	int32_t pct = 100 + (diff * 8) / static_cast<int32_t>(std::max<uint32_t>(nominal, 1u));
	return static_cast<uint8_t>(std::clamp<int32_t>(pct, 92, 108));
}

enum class Godot3DTramKind : uint8_t {
	HeritageStreetcar = 0,
	StreamlinerPCC = 1,
	ArticulatedMetro = 2,
	ModernLowFloor = 3,
	CargoTram = 4,
	Count = 5,
};

inline const char *Godot3DTramKindName(Godot3DTramKind kind)
{
	switch (kind) {
		case Godot3DTramKind::HeritageStreetcar: return "heritage_streetcar";
		case Godot3DTramKind::StreamlinerPCC:    return "streamliner_pcc";
		case Godot3DTramKind::ArticulatedMetro:  return "articulated_metro";
		case Godot3DTramKind::ModernLowFloor:    return "modern_lowfloor";
		case Godot3DTramKind::CargoTram:         return "cargo_tram";
		default:                                 return "heritage_streetcar";
	}
}

inline Godot3DTramKind Godot3DClassifyTram(bool is_cargo, uint16_t max_speed_kmh, uint16_t capacity, uint16_t local_id)
{
	if (local_id >= 200 && local_id < 205) {
		return static_cast<Godot3DTramKind>(local_id - 200);
	}
	if (is_cargo) return Godot3DTramKind::CargoTram;
	if (capacity >= 100 || max_speed_kmh >= 82) return Godot3DTramKind::ModernLowFloor;
	if (capacity >= 75 || max_speed_kmh >= 70) return Godot3DTramKind::ArticulatedMetro;
	if (capacity >= 55 || max_speed_kmh >= 58) return Godot3DTramKind::StreamlinerPCC;
	return Godot3DTramKind::HeritageStreetcar;
}

struct Godot3DVehicleData {
	int32_t id = -1;
	Godot3DVehicleKind kind = Godot3DVehicleKind::Train;
	uint8_t subtype = 0; ///< Train: 1=front; Road: 1=bus,2=tram; Air: 1=heli; Effect: 0=smoke/other
	uint8_t variant = 0; ///< Train: 0=pax,1=coal/bulk,2=freight,3=loco; Railtype/cargo distinction
	Godot3DWagonKind wagon_kind = Godot3DWagonKind::Goods;
	uint8_t cargo_fill = 0; ///< 0=empty, 1=partial, 2=full
	Godot3DAircraftKind aircraft_kind = Godot3DAircraftKind::NarrowbodyJet;
	uint8_t aircraft_scale_pct = 100;
	Godot3DTramKind tram_kind = Godot3DTramKind::HeritageStreetcar;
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
	int32_t offs_tx = 0;
	int32_t offs_ty = 0;
	int32_t outer_tx = 0;
	int32_t outer_ty = 0;
	bool is_diagonal = false;
	bool is_red = false;
	int32_t red_tx = -1;
	int32_t red_ty = -1;
	uint8_t style = 0; ///< 0=none, 1=rect, 2=point, 3=line, 4=rail
	int8_t depot_dir = -1; ///< -1=none, 0..3=DiagDirection for depot/bay-stop exit arrow preview
	int8_t preview_axis = -1; ///< -1=none, 0=Axis::X, 1=Axis::Y for station/ship-depot orientation preview
};

struct Godot3DCoverageTile {
	int32_t tx = 0;
	int32_t ty = 0;
	uint8_t kind = 0; ///< 1=white (station footprint), 2=blue (coverage area), 3=red (uncovered town house)
};

struct Godot3DLabelData {
	enum class Kind : uint8_t {
		Town = 0,
		Station = 1,
		Industry = 2,
		Sign = 3,
	};

	Kind kind = Kind::Town;
	int32_t entity_id = -1;
	float gx = 0.0f;
	float gy = 0.0f;
	float gz = 0.0f;
	uint32_t colour_rgb = 0xFFFFFFu;
	std::string text;
};

struct Godot3DTextEffectData {
	enum class Kind : uint8_t {
		Loading = 0, ///< Static loading/unloading percentage
		Rising = 1,  ///< Rising income / cost / transfer / status popup
	};

	Kind kind = Kind::Loading;
	float gx = 0.0f;
	float gy = 0.0f;
	float gz = 0.0f;
	float progress = 0.0f; ///< 0.0..1.0 for Rising effects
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

struct Godot3DHouseSample {
	std::string kind;
	int32_t tx = 0;
	int32_t ty = 0;
	uint8_t era = 0;
	uint8_t style = 0;
	uint16_t house_id = 0;
	uint8_t design = 0;
};

enum class Godot3DMenuAction : uint8_t {
	NewGame = 0,
	QuickNewGame,
	LoadGame,
	PlayScenario,
	PlayHeightmap,
	Multiplayer,
	GameOptions,
	OnlineContent,
	ScenarioEditor,
	Highscore,
	Help,
	Exit,
	CloseModals,
};

struct Godot3DMenuState {
	bool in_title_menu = false;
	bool has_modal_window = false;
	bool modern_menu_enabled = true;
	bool network_available = false;
	std::string version;
};

struct Godot3DDropdownItem {
	std::string text;
	int32_t result = 0;
	bool is_divider = false;
	int8_t check_state = -1; ///< -1=none, 0=unchecked, 1=checked
	uint8_t indent = 0;
	bool disabled = false;
	bool shaded = false;
};

struct Godot3DToolbarState {
	bool active = false;
	bool is_editor = false;
	bool is_paused = false;
	bool is_fast_forward = false;
	bool pause_disabled = false;
	bool ff_disabled = false;
	bool build_disabled = false;
	bool companies_empty = false;
	bool goals_empty = true;
	bool story_empty = true;
	bool has_trams = false;
	std::string date_text;
	std::string money_text;
	std::string status_text;
	bool has_unread_news = false;
	bool dropdown_open = false;
	int32_t dropdown_widget = -1;
	int32_t dropdown_selected = 0;
	std::vector<Godot3DDropdownItem> dropdown_items;
};

struct Godot3DSaveLoadItem {
	std::string title;
	std::string name;
	uint8_t kind = 0; ///< 0=parent, 1=dir, 2=drive, 3=file
	uint64_t mtime = 0;
	bool is_selected = false;
};

struct Godot3DSaveLoadState {
	bool open = false;
	bool is_save = false;
	int32_t file_type = 0; ///< 0=savegame, 1=scenario, 2=heightmap, 3=towndata
	std::string caption;
	std::string current_path;
	std::string free_space_text;
	std::string filename;
	std::string filter_text;
	int32_t sort_mode = 0; ///< 0=name, 1=date
	bool sort_ascending = true;
	int32_t selected_index = -1;
	bool can_load = false;
	bool can_delete = false;
	bool can_download_content = false;
	bool has_details = false;
	bool checkable = false;
	bool has_error = false;
	std::string error_text;
	std::string map_size_text;
	std::string climate_text;
	std::string start_date_text;
	std::string current_date_text;
	std::string grf_status_text;
	std::vector<std::string> companies;
	std::vector<Godot3DSaveLoadItem> items;
};

struct Godot3DFinancesRow {
	std::string label;
	int64_t values[3] = {0, 0, 0}; ///< Accounting sign: >0 income/profit, <0 expense/loss
	std::string formatted[3];
	uint8_t row_kind = 0; ///< 0=item, 1=section_header, 2=section_subtotal, 3=grand_total
};

struct Godot3DFinancesState {
	bool open = false;
	int32_t company_id = -1;
	bool is_local_company = false;
	std::string company_name;
	uint32_t company_colour_rgb = 0x38BDF8u;
	std::string period_caption;
	std::vector<std::string> year_headers;
	std::vector<Godot3DFinancesRow> rows;
	int64_t own_funds = 0;
	std::string own_funds_text;
	int64_t current_loan = 0;
	std::string current_loan_text;
	int64_t bank_balance = 0;
	std::string bank_balance_text;
	int64_t max_loan = 0;
	std::string max_loan_text;
	std::string interest_rate_text;
	std::string borrow_btn_text;
	std::string repay_btn_text;
	bool can_borrow = false;
	bool can_repay = false;
};

struct Godot3DWorldMapLegendItem {
	std::string label;
	uint32_t colour_rgb = 0xFFFFFFu;
};

struct Godot3DWorldMapTown {
	std::string name;
	float u = 0.0f;
	float v = 0.0f;
	uint32_t population = 0;
};

struct Godot3DWorldMapState {
	bool open = false;
	int32_t map_size_x = 0;
	int32_t map_size_y = 0;
	int32_t mode = 0; ///< 0=Contours, 1=Vehicles, 2=Industries, 3=Routes, 4=Vegetation, 5=Owners
	bool show_towns = true;
	std::vector<Godot3DWorldMapLegendItem> legend;
	std::vector<Godot3DWorldMapTown> towns;
};

void Godot3DSetEnabled(bool enabled);
bool Godot3DIsEnabled();

void Godot3DSetModernMenuEnabled(bool enabled);
bool Godot3DIsModernMenuEnabled();
void Godot3DSetUIScale(float scale);
float Godot3DGetUIScale();
void Godot3DGetMenuState(Godot3DMenuState &out);
bool Godot3DTriggerMainMenuAction(Godot3DMenuAction action);
void Godot3DGetToolbarState(Godot3DToolbarState &out);
bool Godot3DTriggerToolbarButton(int32_t widget_id);
bool Godot3DSelectToolbarDropdown(int32_t result);
void Godot3DCloseToolbarDropdown();
bool Godot3DTriggerStatusAction(int32_t action);

void Godot3DGetSaveLoadState(Godot3DSaveLoadState &out);
bool Godot3DSaveLoadClickItem(int32_t index, bool activate);
bool Godot3DSaveLoadGoHome();
bool Godot3DSaveLoadSetSort(int32_t mode);
bool Godot3DSaveLoadSetFilter(const std::string &filter);
bool Godot3DSaveLoadLoadSelected();
int32_t Godot3DSaveLoadSave(const std::string &filename, bool force_overwrite);
bool Godot3DSaveLoadDeleteSelected();
bool Godot3DSaveLoadDownloadContent();
void Godot3DSaveLoadClose();

void Godot3DGetFinancesState(Godot3DFinancesState &out);
bool Godot3DFinancesBorrow(bool max_amount);
bool Godot3DFinancesRepay(bool max_amount);
bool Godot3DFinancesShowInfrastructure();
void Godot3DFinancesClose();

void Godot3DGetWorldMapState(Godot3DWorldMapState &out);
bool Godot3DRenderWorldMapRGBA(int32_t mode, int32_t width, int32_t height, std::vector<uint8_t> &rgba);
void Godot3DWorldMapSetMode(int32_t mode);
void Godot3DWorldMapToggleTowns();
void Godot3DWorldMapClose();

bool Godot3DGetWorldMeta(Godot3DWorldMeta &out, bool consume_jump = true);
uint64_t Godot3DGetChunkHash(int cx, int cy, int chunk_size);
void Godot3DFillChunk(int cx, int cy, int chunk_size, std::vector<Godot3DTileData> &out);
void Godot3DFillChunkPadded(int cx, int cy, int chunk_size, int pad, std::vector<Godot3DTileData> &out);
void Godot3DCollectVehicles(std::vector<Godot3DVehicleData> &out);
void Godot3DGetSelection(Godot3DSelectionData &out);
void Godot3DCollectCoverageTiles(std::vector<Godot3DCoverageTile> &out);
void Godot3DCollectLabels(std::vector<Godot3DLabelData> &out, int max_labels = 128);
void Godot3DCollectTextEffects(std::vector<Godot3DTextEffectData> &out, int max_effects = 64);
void Godot3DCollectIndustries(std::vector<Godot3DIndustryInfo> &out);
void Godot3DCollectTransportSamples(std::vector<Godot3DTransportSample> &out);
void Godot3DCollectHouseSamples(std::vector<Godot3DHouseSample> &out);
enum class Godot3DArchStyle : uint8_t {
	Default = 0,
	CanalHouseGable = 1,
	AmsterdamSchool = 2,
	DutchTownhouse = 3,
	ZuidasModern = 4,
	DutchSuburbRow = 5,
	ZaanTimber = 6,
	DamrakDancingHouses = 7,
	DamrakBoulevard = 8,
	OverhoeksWaterfront = 9,
};

enum class Godot3DLandmarkKind : uint8_t {
	None = 0,
	CentraalStation = 1,
	RoyalPalaceDam = 2,
	NationalMonument = 3,
	Rijksmuseum = 4,
	Westerkerk = 5,
	OudeKerk = 6,
	AdamTower = 7,
	EyeFilmMuseum = 8,
	NemoMuseum = 9,
	JohanCruijffArena = 10,
	Concertgebouw = 11,
	VanGoghMuseum = 12,
	RembrandtTower = 13,
	BeursVanBerlage = 14,
	Scheepvaartmuseum = 15,
	TheatreCarre = 16,
	HeinekenBrewery = 17,
	ZuidasValleyTower = 18,
	GroteKerkHaarlem = 19,
	ZaanseWindmill = 20,
	MagereBrugMarker = 21,
	// 33..48 reserved for 32 + Godot3DSquareKind
	ItoTower = 49,
	SymphonyTowers = 50,
	VinolyTower = 51,
	AbnAmroHQ = 52,
	TheRockTower = 53,
	WtcAmsterdam = 54,
	UnStudioTower = 55,
	MondriaanTower = 56,
	BreitnerTower = 57,
	Stopera = 58,
	Munttoren = 59,
	Zuiderkerk = 60,
	StNicholasBasilica = 61,
	StedelijkMuseum = 62,
	NieuweKerkDam = 63,
	OlympicStadium = 64,
	ZiggoDome = 65,
	Muziekgebouw = 66,
	// 67..69 reserved for squares (Rokin, Damrak, Oudekerksplein)
	NewAmsterdamTower = 70,
	GershwinTowers = 71,
	AkzoNobelHQ = 72,
	TheEdgeZuidas = 73,
	Beethoven400Tower = 74,
	StationZuidHall = 75,
	MocoMuseum = 76,
	// 77 reserved for Muntplein square
	AnneFrankHouse = 78,
	DeBijenkorf = 79,
	MagnaPlaza = 80,
	PatheTuschinski = 81,
	HermitageAmsterdam = 82,
	AmstelHotel = 83,
	Montelbaanstoren = 84,
	Schreierstoren = 85,
	Noorderkerk = 86,
	MolenDeGooyer = 87,
	Tropenmuseum = 88,
	HetSchip = 89,
	ObaLibrary = 90,
	DeHallen = 91,
	GashouderWestergas = 92,
	RaiAmsterdam = 93,
	Pontsteiger = 94,
	Bimhuis = 95,
	DeNederlandscheBank = 96,
	HotelOkura = 97,
	SiloDam = 98,
	ArtisAquarium = 99,
	// 100..105 reserved for squares/parks (Vondelpark..Westerpark)
	// 106..205: Extended 100 well-known Amsterdam buildings (v16)
	PortugeseSynagoge = 106,
	RondeLutherseKerk = 107,
	MozesEnAaronkerk = 108,
	Vondelkerk = 109,
	DeKrijtberg = 110,
	Posthoornkerk = 111,
	DeDuif = 112,
	WaalseKerk = 113,
	Dominicuskerk = 114,
	Obrechtkerk = 115,
	Chassekerk = 116,
	Orgelpark = 117,
	OnsLieveHeerOpSolder = 118,
	JoodsMuseum = 119,
	Uilenburgersjoel = 120,
	Rembrandthuis = 121,
	DeBazelStadsarchief = 122,
	Trippenhuis = 123,
	HuisBartolotti = 124,
	HuisMetDeHoofden = 125,
	FelixMeritis = 126,
	MuseumVanLoon = 127,
	MuseumWilletHolthuysen = 128,
	HuisMarseille = 129,
	FoamFotografiemuseum = 130,
	AllardPiersonMuseum = 131,
	Kattenkabinet = 132,
	Grachtenmuseum = 133,
	Cromhouthuis = 134,
	OostIndischHuis = 135,
	HotelKrasnapolsky = 136,
	HotelDeLEurope = 137,
	SofitelTheGrand = 138,
	AmericanHotel = 139,
	VictoriaHotel = 140,
	WaldorfAstoria = 141,
	HotelPulitzer = 142,
	ConservatoriumHotel = 143,
	GrandHotelAmrath = 144,
	HiltonAmsterdam = 145,
	NhBarbizonPalace = 146,
	LloydHotel = 147,
	HotelJakarta = 148,
	DoubleTreeCentraal = 149,
	HotelArena = 150,
	ItaStadsschouwburg = 151,
	ParadisoAmsterdam = 152,
	MelkwegAmsterdam = 153,
	DeLaMarTheater = 154,
	DeBalie = 155,
	DeKleineKomedie = 156,
	RodeHoed = 157,
	DeKrakeling = 158,
	KriterionCinema = 159,
	TheMoviesCinema = 160,
	AfasLive = 161,
	MeervaartTheater = 162,
	PakhuisDeZwijger = 163,
	Tolhuistuin = 164,
	QFactoryOost = 165,
	Haarlemmerpoort = 166,
	Muiderpoort = 167,
	MolenVanSloten = 168,
	DeOtterWindmill = 169,
	HortusBotanicus = 170,
	MaagdenhuisUva = 171,
	Oudemanhuispoort = 172,
	Agnietenkapel = 173,
	UvaRoeterseiland = 174,
	VuAmsterdamMain = 175,
	AmsterdamUmcVumc = 176,
	OlvgOostHospital = 177,
	Verzetsmuseum = 178,
	EntrepotdokWarehouses = 179,
	Kalverpassage = 180,
	PassengerTerminalPta = 181,
	TheWhaleBorneo = 182,
	SluishuisIjburg = 183,
	PaleisVanJustitie = 184,
	OverhoeksCampusShell = 185,
	FaraldaCraneHotel = 186,
	PllekNdsm = 187,
	AmstelStation = 188,
	StationSloterdijk = 189,
	StationMuiderpoort = 190,
	StationBijlmerArena = 191,
	StationLelylaan = 192,
	StationSciencePark = 193,
	NdsmLoods = 194,
	HyperionLyceum = 195,
	WolkenkrabberZuid = 196,
	DeDageraad = 197,
	OlympischKwartier = 198,
	HourglassZuidas = 199,
	TripolisPark = 200,
	TwoAmsterdamTowers = 201,
	Bajeskwartier = 202,
	MillenniumTower = 203,
	CrystalTower = 204,
	IngCedarBijlmer = 205,
	// 206..209: Damrak West Boulevard Hero Buildings (v17)
	GebouwDeUtrecht = 206,
	DamrakBeurspassageCA = 207,
	DamrakGrandArcade = 208,
	DamrakNorthHotelBlock = 209,
	// 210..225: Overhoeks Waterfront & Campus Buildings (v18)
	OverhoeksYTowers = 210,
	OverhoeksDeWillem = 211,
	OverhoeksDeJakoba = 212,
	OverhoeksDeEuropa = 213,
	OverhoeksDeGriet = 214,
	OverhoeksDeLoek = 215,
	OverhoeksBoldTower = 216,
	OverhoeksThisIsHolland = 217,
	OverhoeksGrootLab = 218,
	OverhoeksClinkNoord = 219,
	OverhoeksPavilionGarden = 220,
	OverhoeksTheGrid = 221,
	OverhoeksBinnenDok = 222,
	OverhoeksDeKade = 223,
	OverhoeksNoordkaap = 224,
	OverhoeksBadhuiskade = 225,
};

enum class Godot3DSquareKind : uint8_t {
	None = 0,
	DamSquare = 1,
	Museumplein = 2,
	Rembrandtplein = 3,
	Leidseplein = 4,
	Nieuwmarkt = 5,
	Waterlooplein = 6,
	Stationsplein = 7,
	Beursplein = 8,
	Spui = 9,
	Noordermarkt = 10,
	Frederiksplein = 11,
	MarieHeinekenplein = 12,
	Mercatorplein = 13,
	ArenaBoulevard = 14,
	GustavMahlerplein = 15,
	GroteMarktHaarlem = 16,
	Rokin = 17, ///< Stored as landmark_id = 67
	Damrak = 18, ///< Stored as landmark_id = 68
	Oudekerksplein = 19, ///< Stored as landmark_id = 69
	Muntplein = 20, ///< Stored as landmark_id = 77
	Vondelpark = 21, ///< Stored as landmark_id = 100
	AlbertCuypmarkt = 22, ///< Stored as landmark_id = 101
	Begijnhof = 23, ///< Stored as landmark_id = 102
	NdsmWerf = 24, ///< Stored as landmark_id = 103
	Oosterpark = 25, ///< Stored as landmark_id = 104
	Westerpark = 26, ///< Stored as landmark_id = 105
};

struct Godot3DPresetMapInfo {
	std::string id;
	std::string name;
	std::string subtitle;
	std::string description;
	int32_t size_x = 0;
	int32_t size_y = 0;
	int32_t default_year = 1990;
	bool available = false;
};

void Godot3DGetPresetMaps(std::vector<Godot3DPresetMapInfo> &out);
bool Godot3DGetPresetMapPreviewRGBA(const std::string &preset_id, int32_t &out_w, int32_t &out_h, std::vector<uint8_t> &rgba);
bool Godot3DStartPresetMap(const std::string &preset_id, int32_t start_year = 1990, int32_t industry_density = 3);
bool Godot3DStartCustomNewGame(int32_t climate, int32_t size_x_pow, int32_t size_y_pow, int32_t start_year, int32_t industry_density, uint32_t seed = 0);

bool Godot3DStartNewGame(int climate, uint32_t seed);

void Godot3DSetPick(bool valid, int32_t tx, int32_t ty, int32_t world_x, int32_t world_y, int32_t vehicle_id);
bool Godot3DGetPick(int32_t &tx, int32_t &ty, int32_t &world_x, int32_t &world_y, int32_t &vehicle_id);
void Godot3DSetPickLabel(bool valid, Godot3DLabelData::Kind kind, int32_t entity_id);
bool Godot3DGetPickLabel(Godot3DLabelData::Kind &kind, int32_t &entity_id);
bool Godot3DIsTownViewOpen(int32_t town_id = -1);
bool Godot3DIsPointOverUI(int screen_x, int screen_y);
void Godot3DSyncViewportFocus(float gx, float gz, float distance = 32.0f);

void Godot3DClearMainWindowRect(int left, int top, int right, int bottom);
uint8_t Godot3DRegisterSubViewport(const void *win_ptr);
void Godot3DClearSubViewportRect(uint8_t slot, int left, int top, int right, int bottom);
void Godot3DCollectSubViewports(std::vector<Godot3DSubViewportData> &out);
bool Godot3DOpenFirstVehicleWindow();
void Godot3DNotifyCameraJump();
void Godot3DNotifyCameraJumpTo(int32_t world_x, int32_t world_y, int32_t world_z = -1);
void Godot3DNotifyMapChanged();
void Godot3DNotifyZoom(int32_t delta_steps);
void Godot3DSetCameraYaw(float yaw_deg);
uint8_t Godot3DMapScreenDiagDir(uint8_t screen_dir_2d);
uint8_t Godot3DMapScreenAxis(uint8_t screen_axis_2d);

struct Godot3DUrbanistDemoInfo {
	int32_t tram_tx = -1;
	int32_t tram_ty = -1;
	int32_t house_tx = -1;
	int32_t house_ty = -1;
	int32_t town_id = -1;
	int32_t tram_tiles_count = 0;
};

bool Godot3DSetupUrbanistDemo(Godot3DUrbanistDemoInfo &out);
int32_t Godot3DOpenUrbanistWindow(int32_t mode, int32_t arg1, int32_t arg2);

/* Underground Metro Bridge API */
struct Godot3DMetroTrainData {
	int32_t id = 0;
	int32_t line_id = 0;
	uint8_t model = 0;      ///< 0=ClassicTube, 1=Stainless, 2=RapidArticulated, 3=AutomatedGlass
	uint8_t line_color = 0; ///< 0..9
	uint8_t num_cars = 3;
	uint8_t level = 0;
	float gx = 0.0f;
	float gy = 0.0f;
	float gz = 0.0f;
	float yaw_rad = 0.0f;
	float pitch_rad = 0.0f;
	uint16_t passengers = 0;
	uint16_t capacity = 240;
	bool at_station = false;
	bool stopped = false;
	bool reverse_dir = false;
	uint16_t speed_kmh = 0;
	uint16_t max_speed_kmh = 65;
	int64_t profit_this_year = 0;
	int64_t profit_last_year = 0;
	int64_t run_cost_per_year = 0;
	std::string line_name;
	std::string model_name;
	std::string current_station_name;
	std::string next_station_name;
	std::string status_text;
	std::vector<std::string> stop_names;
	int32_t next_stop_index = -1;
	int32_t next_station_tx = -1;
	int32_t next_station_ty = -1;
	bool line_is_loop = false;
	std::string custom_name;
};

struct Godot3DMetroLineSummary {
	int32_t id = 0;
	std::string name;
	uint8_t color_index = 0;
	bool is_loop = false;
	bool path_valid = false;
	int32_t train_count = 0;
	uint32_t riders_this_month = 0;
	int64_t profit_this_month = 0;
	std::vector<int32_t> stop_ids;
	std::vector<std::string> stop_names;
};

struct Godot3DMetroCatalogEntry {
	uint8_t model = 0;
	std::string name;
	int32_t intro_year = 1925;
	bool available = false;
	uint16_t capacity = 240;
	uint16_t speed_kmh = 65;
	uint8_t num_cars = 3;
	int64_t buy_cost = 85000;
	int64_t run_cost = 4200;
};

void Godot3DGetMetroTrains(std::vector<Godot3DMetroTrainData> &out);
bool Godot3DGetMetroTrainInfo(int32_t train_id, Godot3DMetroTrainData &out);
void Godot3DGetMetroLines(std::vector<Godot3DMetroLineSummary> &out);
void Godot3DGetMetroCatalog(std::vector<Godot3DMetroCatalogEntry> &out);
int32_t Godot3DGetMetroStationAtTile(int32_t tx, int32_t ty, int32_t level);
bool Godot3DHasMetroDepotAtTile(int32_t tx, int32_t ty, int32_t level);
void Godot3DGetMetroTileCatchment(int32_t tx, int32_t ty, int32_t axis, int32_t length, std::vector<Godot3DCoverageTile> &out);

bool Godot3DMetroBuildTunnel(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t level, std::string &err);
bool Godot3DMetroBuildStation(int32_t tx, int32_t ty, int32_t level, int32_t axis, int32_t length, std::string &err);
bool Godot3DMetroBuildRamp(int32_t tx, int32_t ty, int32_t dir, std::string &err);
bool Godot3DMetroBuildDepot(int32_t tx, int32_t ty, int32_t level, int32_t dir, std::string &err);
bool Godot3DMetroDemolish(int32_t tx, int32_t ty, int32_t level, std::string &err);

int32_t Godot3DMetroCreateLine(const std::string &name, int32_t color_index, std::string &err);
bool Godot3DMetroDeleteLine(int32_t line_id, std::string &err);
bool Godot3DMetroAddLineStop(int32_t line_id, int32_t station_id, std::string &err);
bool Godot3DMetroRemoveLineStop(int32_t line_id, int32_t stop_idx, std::string &err);
bool Godot3DMetroToggleLineLoop(int32_t line_id, std::string &err);
bool Godot3DMetroSetLineColor(int32_t line_id, int32_t color_index, std::string &err);
int32_t Godot3DMetroBuyTrain(int32_t line_id, int32_t model, std::string &err);
bool Godot3DMetroSellTrain(int32_t train_id, std::string &err);
bool Godot3DMetroToggleTrainStopped(int32_t train_id, std::string &err);
bool Godot3DMetroReverseTrain(int32_t train_id, std::string &err);
bool Godot3DMetroRenameTrain(int32_t train_id, const std::string &name, std::string &err);

#endif /* GODOT_3D_BRIDGE_H */
