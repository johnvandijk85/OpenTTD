#!/usr/bin/env python3
"""
Offline OpenStreetMap baker for OpenTTD 3D's Greater Amsterdam (1024x1024) preset map.

Usage:
  python3 tools/build_amsterdam_map.py --fetch          # Fetch OSM data via Overpass API into cache
  python3 tools/build_amsterdam_map.py --build          # Build bin/maps/amsterdam_1024.omap from cache
  python3 tools/build_amsterdam_map.py --verify         # Validate .omap and export debug PNG preview
  python3 tools/build_amsterdam_map.py --fetch --build --verify
"""

import argparse
import collections
import json
import math
import os
import struct
import sys
import time
import urllib.parse
import urllib.request
import zlib

# ==============================================================================
# Map & Projection Constants
# ==============================================================================
MAP_W = 1024
MAP_H = 1024
N_TILES = MAP_W * MAP_H
PREVIEW_W = 128
PREVIEW_H = 128
DEFAULT_START_YEAR = 1990

# Smooth C1 radial focus projection centered on Dam Square (52.3731 N, 4.8926 E)
# North = -Y, East = +X (matches OpenTTD WorldMap & upright 3D camera).
LAT0 = 52.3731
LON0 = 4.8926
COS_LAT0 = math.cos(math.radians(LAT0))
KM_PER_DEG_LAT = 110.574
KM_PER_DEG_LON = 111.320 * COS_LAT0

# r_tiles(r_km) = S_INNER * R_C * asinh(r_km / R_C)
# High inner-city zoom (~12.5 m/t) matches 1-tile road & canal-house scale to real Amsterdam blocks while keeping all 15 towns inside 1024x1024.
S_INNER = 80.0
R_C = 1.85

# Greater Amsterdam bounding box (lat_min, lon_min, lat_max, lon_max)
BBOX = (52.230, 4.510, 52.535, 5.265)
INNER_BBOX = (52.330, 4.825, 52.408, 4.958)

DEFAULT_CACHE_DIR = os.environ.get(
    "AMSTERDAM_OSM_CACHE",
    "/Users/john/.gemini/antigravity/brain/ad029b7c-ccd0-481d-ac02-5b2f2f90ee93/scratch/amsterdam_osm_cache",
)
OUT_OMAP = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "bin", "maps", "amsterdam_1024.omap")
DEBUG_PNG = os.path.join(os.path.dirname(DEFAULT_CACHE_DIR), "amsterdam_preview_1024.png")

OVERPASS_MIRRORS = [
    "https://overpass-api.de/api/interpreter",
    "https://overpass.kumi.systems/api/interpreter",
    "https://maps.mail.ru/osm/tools/overpass/api/interpreter",
]

# OpenTTD RoadBits (verified from src/road_type.h & src/map.cpp):
# NW=1 (0, -1), SW=2 (+1, 0), SE=4 (0, +1), NE=8 (-1, 0)
RB_NW = 1 << 0  # dy = -1
RB_SW = 1 << 1  # dx = +1
RB_SE = 1 << 2  # dy = +1
RB_NE = 1 << 3  # dx = -1
RB_FLAG_HIGHWAY = 0x10   # OWNER_NONE road
RB_FLAG_URBAN   = 0x20   # Roadside::StreetLights / Paved
RB_FLAG_TREES   = 0x40   # Roadside::Trees
AF_BRICK_ROAD   = 0x20   # arch_facing bit 5: classic Dutch red brick (klinker) street surface
AF_PLAZA_TILE   = 0x10   # arch_facing bit 4: dedicated real-world plaza / square tile
AF_DIAG_FACING  = 0x04   # arch_facing bit 2 (on house tiles): +45° diagonal building orientation
PLAZA_ROLE_OPEN   = 0x00
PLAZA_ROLE_PERIM  = 0x01
PLAZA_ROLE_CENTER = 0x02
PLAZA_ROLE_LAWN   = 0x04
PLAZA_ROLE_POND   = 0x08

# Terrain enum stored in .omap
T_GRASS   = 0
T_SEA     = 1
T_RIVER   = 2
T_CANAL   = 3
T_TREES   = 4
T_FIELDS  = 5
T_RESERVE = 6  # Flat clear reserve (Schiphol / rail approach)
T_PLAZA   = 7  # Dedicated square / plaza tile (arch_style = square_id 1..16, arch_facing = AF_PLAZA_TILE | role)

# Godot3DSquareKind enum (matches src/godot_3d_bridge.h; stored as landmark_id = 32 + sq_id)
SQ_DAM                 = 1
SQ_MUSEUMPLEIN         = 2
SQ_REMBRANDTPLEIN      = 3
SQ_LEIDSEPLEIN         = 4
SQ_NIEUWMARKT          = 5
SQ_WATERLOOPLEIN       = 6
SQ_STATIONSPLEIN       = 7
SQ_BEURSPLEIN          = 8
SQ_SPUI                = 9
SQ_NOORDERMARKT        = 10
SQ_FREDERIKSPLEIN      = 11
SQ_MARIE_HEINEKENPLEIN = 12
SQ_MERCATORPLEIN       = 13
SQ_ARENA_BOULEVARD     = 14
SQ_GUSTAV_MAHLERPLEIN  = 15
SQ_GROTE_MARKT_HAARLEM = 16
SQ_ROKIN               = 17
SQ_DAMRAK              = 18
SQ_OUDEKERKSPLEIN      = 19
SQ_MUNTPLEIN           = 20
SQ_VONDELPARK          = 21
SQ_ALBERT_CUYPMARKT    = 22
SQ_BEGIJNHOF           = 23
SQ_NDSM_WERF           = 24
SQ_OOSTERPARK          = 25
SQ_WESTERPARK          = 26

SQUARE_NAMES = {
    SQ_DAM: "Dam Square",
    SQ_MUSEUMPLEIN: "Museumplein",
    SQ_REMBRANDTPLEIN: "Rembrandtplein",
    SQ_LEIDSEPLEIN: "Leidseplein",
    SQ_NIEUWMARKT: "Nieuwmarkt",
    SQ_WATERLOOPLEIN: "Waterlooplein",
    SQ_STATIONSPLEIN: "Stationsplein",
    SQ_BEURSPLEIN: "Beursplein",
    SQ_SPUI: "Spui",
    SQ_NOORDERMARKT: "Noordermarkt",
    SQ_FREDERIKSPLEIN: "Frederiksplein",
    SQ_MARIE_HEINEKENPLEIN: "Marie Heinekenplein",
    SQ_MERCATORPLEIN: "Mercatorplein",
    SQ_ARENA_BOULEVARD: "ArenA Boulevard",
    SQ_GUSTAV_MAHLERPLEIN: "Gustav Mahlerplein",
    SQ_GROTE_MARKT_HAARLEM: "Grote Markt Haarlem",
    SQ_ROKIN: "Rokin",
    SQ_DAMRAK: "Damrak",
    SQ_OUDEKERKSPLEIN: "Oudekerksplein",
    SQ_MUNTPLEIN: "Muntplein",
    SQ_VONDELPARK: "Vondelpark",
    SQ_ALBERT_CUYPMARKT: "Albert Cuypmarkt",
    SQ_BEGIJNHOF: "Begijnhof",
    SQ_NDSM_WERF: "NDSM Werf",
    SQ_OOSTERPARK: "Oosterpark",
    SQ_WESTERPARK: "Westerpark",
}

# Real OSM Damrak connector (Beursplein <-> Dam Square), Damrak boulevard (Stationsplein <-> Beursplein), and Rokin corridor
_DAMRAK_EAST_WATER_EDGE = {
    479: 544, 480: 543, 481: 543, 482: 543, 483: 543,
    484: 542, 485: 541, 486: 539, 487: 538, 488: 537, 489: 537, 490: 537, 491: 532,
}
DAMRAK_RECTS = [
    (545, 468, 551, 478), # Stationsplein-to-Damrak bridgehead across Open Havenfront
] + [
    (round(543.0 - (y - 479) * (14.0 / 13.0)) - 2, y, _DAMRAK_EAST_WATER_EDGE[y], y)
    for y in range(479, 492)
] + [
    (526, 492, 530, 496), # Beurs van Berlage west forecourt connecting directly into Beursplein (y=497)
]
BEURSPLEIN_RECTS = [(526, 497, 530, 502)] + [
    (round(525.0 - (y - 502) * (6.0 / 8.0)) - 2, y, round(525.0 - (y - 502) * (6.0 / 8.0)) + 3, y)
    for y in range(503, 510)
]
ROKIN_RECTS = [
    (round(515.0 - (y - 516) * (5.0 / 30.0)) - 2, y, round(515.0 - (y - 516) * (5.0 / 30.0)) + 2, y)
    for y in range(516, 547)
] + [
    (round(510.0 + (y - 547) * (7.0 / 14.0)) - 2, y, round(510.0 + (y - 547) * (7.0 / 14.0)) + 1, y)
    for y in range(547, 562)
]

# Exact 1024x1024 real-world square footprints:
# (sq_id, rects[(x0,y0,x1,y1)], center_xy, lawn_rects, pond_rects, perim_only_border)
SQUARES = [
    (SQ_DAM,                 [(506, 510, 521, 515), (503, 510, 505, 510), (503, 515, 505, 515)], (512, 512), [],                                                [],                                                True),
    (SQ_MUSEUMPLEIN,         [(458, 628, 469, 638), (464, 620, 478, 628)],    (472, 621), [(459, 629, 468, 637), (465, 624, 472, 628)], [(470, 622, 475, 623)], True),
    (SQ_REMBRANDTPLEIN,      [(528, 569, 536, 573)],                          (532, 571), [(530, 570, 534, 572)],                            [],                                                True),
    (SQ_LEIDSEPLEIN,         [(456, 584, 464, 589)],                          (460, 586), [],                                                [],                                                True),
    (SQ_NIEUWMARKT,          [(551, 515, 555, 519)],                          (553, 517), [],                                                [],                                                True),
    (SQ_WATERLOOPLEIN,       [(557, 556, 563, 561)],                          (560, 558), [],                                                [],                                                True),
    (SQ_STATIONSPLEIN,       [(548, 463, 559, 467)],                          (553, 465), [],                                                [],                                                True),
    (SQ_BEURSPLEIN,          BEURSPLEIN_RECTS,                                (528, 499), [],                                                [],                                                True),
    (SQ_SPUI,                [(493, 551, 498, 554)],                          (495, 552), [],                                                [],                                                True),
    (SQ_NOORDERMARKT,        [(474, 459, 478, 461)],                          (476, 460), [],                                                [],                                                True),
    (SQ_FREDERIKSPLEIN,      [(545, 615, 551, 618)],                          (548, 616), [(547, 616, 549, 617)],                            [],                                                True),
    (SQ_MARIE_HEINEKENPLEIN, [(504, 641, 508, 643)],                          (506, 642), [],                                                [],                                                True),
    (SQ_MERCATORPLEIN,       [(331, 535, 335, 538)],                          (333, 536), [],                                                [],                                                True),
    (SQ_ARENA_BOULEVARD,     [(650, 783, 659, 790)],                          (657, 786), [],                                                [],                                                True),
    (SQ_GUSTAV_MAHLERPLEIN,  [(438, 728, 444, 731)],                          (441, 729), [],                                                [],                                                True),
    (SQ_GROTE_MARKT_HAARLEM, [(76,  486,  79, 489)],                          (77,  488), [],                                                [],                                                True),
    (SQ_ROKIN,               ROKIN_RECTS,                                     (513, 530), [],                                                [],                                                True),
    (SQ_DAMRAK,              DAMRAK_RECTS,                                    (536, 486), [],                                                [],                                                True),
    (SQ_OUDEKERKSPLEIN,      [(539, 498, 543, 498), (539, 502, 543, 502), (539, 499, 539, 501), (543, 499, 543, 501)], (539, 500), [], [], True),
    (SQ_MUNTPLEIN,           [(516, 565, 516, 568), (517, 567, 522, 568), (519, 565, 522, 566)], (520, 567), [], [], True),
    (SQ_VONDELPARK,          [(392, 620, 414, 628), (415, 616, 430, 623)], (404, 624), [(393, 621, 413, 627), (416, 617, 429, 622)], [(397, 623, 402, 625), (418, 619, 424, 620)], True),
    (SQ_ALBERT_CUYPMARKT,    [(510, 644, 535, 646)], (522, 645), [], [], True),
    (SQ_BEGIJNHOF,           [(494, 542, 499, 546)], (496, 544), [(495, 543, 498, 545)], [], True),
    (SQ_NDSM_WERF,           [(512, 318, 524, 326)], (518, 322), [], [], True),
    (SQ_OOSTERPARK,          [(630, 600, 646, 612)], (638, 606), [(631, 601, 645, 611)], [(634, 604, 639, 607)], True),
    (SQ_WESTERPARK,          [(410, 405, 438, 415)], (424, 410), [(411, 406, 437, 414)], [(419, 409, 426, 411)], True),
]

# Godot3DArchStyle enum (matches src/godot_3d_bridge.h)
ARCH_DEFAULT        = 0
ARCH_CANAL_HOUSE    = 1
ARCH_AMSTERDAM_SCH  = 2
ARCH_DUTCH_TOWN     = 3
ARCH_ZUIDAS_MODERN  = 4
ARCH_DUTCH_SUBURB   = 5
ARCH_ZAAN_TIMBER    = 6
ARCH_DAMRAK_DANCING = 7
ARCH_DAMRAK_BOULEVARD = 8
ARCH_OVERHOEKS = 9

# Building hints
BH_NONE       = 0
BH_LOW_RES    = 1
BH_MID_RES    = 2
BH_HIGH_OFF   = 3
BH_COMMERCIAL = 4
BH_WAREHOUSE  = 5
BH_OLD_GABLE  = 6

# Godot3DLandmarkKind enum (matches src/godot_3d_bridge.h)
LM_NONE              = 0
LM_CENTRAAL_STATION  = 1
LM_ROYAL_PALACE      = 2
LM_NATIONAL_MONUMENT = 3
LM_RIJKSMUSEUM       = 4
LM_WESTERKERK        = 5
LM_OUDE_KERK         = 6
LM_ADAM_TOWER        = 7
LM_EYE_MUSEUM        = 8
LM_NEMO_MUSEUM       = 9
LM_ARENA             = 10
LM_CONCERTGEBOUW     = 11
LM_VAN_GOGH          = 12
LM_REMBRANDT_TOWER   = 13
LM_BEURS_BERLAGE     = 14
LM_SCHEEPVAART       = 15
LM_CARRE             = 16
LM_HEINEKEN          = 17
LM_ZUIDAS_VALLEY     = 18
LM_GROTE_KERK_HLM    = 19
LM_ZAANSE_WINDMILL   = 20
LM_MAGERE_BRUG       = 21
# 33..48 reserved for 32 + Godot3DSquareKind
LM_ITO_TOWER         = 49
LM_SYMPHONY_TOWERS   = 50
LM_VINOLY_TOWER      = 51
LM_ABN_AMRO_HQ       = 52
LM_THE_ROCK          = 53
LM_WTC_AMSTERDAM     = 54
LM_UNSTUDIO_TOWER    = 55
LM_MONDRIAAN_TOWER   = 56
LM_BREITNER_TOWER    = 57
LM_STOPERA           = 58
LM_MUNTTOREN         = 59
LM_ZUIDERKERK        = 60
LM_ST_NICHOLAS       = 61
LM_STEDELIJK_MUSEUM  = 62
LM_NIEUWE_KERK       = 63
LM_OLYMPIC_STADIUM   = 64
LM_ZIGGO_DOME        = 65
LM_MUZIEKGEBOUW      = 66
# 67..69 reserved for squares (Rokin, Damrak, Oudekerksplein)
LM_NEW_AMSTERDAM     = 70
LM_GERSHWIN_TOWERS   = 71
LM_AKZONOBEL_HQ      = 72
LM_THE_EDGE          = 73
LM_BEETHOVEN_400     = 74
LM_STATION_ZUID      = 75
LM_MOCO_MUSEUM       = 76
# 77 reserved for Muntplein square
LM_ANNE_FRANK        = 78
LM_DE_BIJENKORF      = 79
LM_MAGNA_PLAZA       = 80
LM_PATHE_TUSCHINSKI  = 81
LM_HERMITAGE         = 82
LM_AMSTEL_HOTEL      = 83
LM_MONTELBAANSTOREN  = 84
LM_SCHREIERSTOREN    = 85
LM_NOORDERKERK       = 86
LM_MOLEN_DE_GOOYER   = 87
LM_TROPENMUSEUM      = 88
LM_HET_SCHIP         = 89
LM_OBA_LIBRARY       = 90
LM_DE_HALLEN         = 91
LM_GASHOUDER         = 92
LM_RAI_AMSTERDAM     = 93
LM_PONTSTEIGER       = 94
LM_BIMHUIS           = 95
LM_DNB               = 96
LM_HOTEL_OKURA       = 97
LM_SILODAM           = 98
LM_ARTIS_AQUARIUM    = 99
# 100..105 reserved for squares/parks (Vondelpark..Westerpark)
# 106..205: Extended 100 well-known Amsterdam buildings (v16)
LM_PORTUGESE_SYNAGOGE = 106
LM_RONDE_LUTHERSE     = 107
LM_MOZES_AARON        = 108
LM_VONDELKERK         = 109
LM_DE_KRIJTBERG       = 110
LM_POSTHOORNKERK      = 111
LM_DE_DUIF            = 112
LM_WAALSE_KERK        = 113
LM_DOMINICUSKERK      = 114
LM_OBRECHTKERK        = 115
LM_CHASSEKERK         = 116
LM_ORGELPARK          = 117
LM_ONS_LIEVE_HEER     = 118
LM_JOODS_MUSEUM       = 119
LM_UILENBURGERSJOEL   = 120
LM_REMBRANDTHUIS      = 121
LM_DE_BAZEL           = 122
LM_TRIPPENHUIS        = 123
LM_HUIS_BARTOLOTTI    = 124
LM_HUIS_HOOFDEN       = 125
LM_FELIX_MERITIS      = 126
LM_MUSEUM_VAN_LOON    = 127
LM_WILLET_HOLTHUYSEN  = 128
LM_HUIS_MARSEILLE     = 129
LM_FOAM_MUSEUM        = 130
LM_ALLARD_PIERSON     = 131
LM_KATTENKABINET      = 132
LM_GRACHTENMUSEUM     = 133
LM_CROMHOUTHUIS       = 134
LM_OOST_INDISCH_HUIS  = 135
LM_KRASNAPOLSKY       = 136
LM_HOTEL_DE_LEUROPE   = 137
LM_SOFITEL_THE_GRAND  = 138
LM_AMERICAN_HOTEL     = 139
LM_VICTORIA_HOTEL     = 140
LM_WALDORF_ASTORIA    = 141
LM_HOTEL_PULITZER     = 142
LM_CONSERVATORIUM     = 143
LM_SCHEEPVAARTHUIS    = 144
LM_HILTON_AMSTERDAM   = 145
LM_BARBIZON_PALACE    = 146
LM_LLOYD_HOTEL        = 147
LM_HOTEL_JAKARTA      = 148
LM_DOUBLETREE_CENTRAAL = 149
LM_HOTEL_ARENA        = 150
LM_STADSSCHOUWBURG    = 151
LM_PARADISO           = 152
LM_MELKWEG            = 153
LM_DELAMAR_THEATER    = 154
LM_DE_BALIE           = 155
LM_KLEINE_KOMEDIE     = 156
LM_RODE_HOED          = 157
LM_DE_KRAKELING       = 158
LM_KRITERION          = 159
LM_THE_MOVIES         = 160
LM_AFAS_LIVE          = 161
LM_MEERVAART          = 162
LM_PAKHUIS_ZWIJGER    = 163
LM_TOLHUISTUIN        = 164
LM_Q_FACTORY          = 165
LM_HAARLEMMERPOORT    = 166
LM_MUIDERPOORT        = 167
LM_MOLEN_VAN_SLOTEN   = 168
LM_DE_OTTER           = 169
LM_HORTUS_BOTANICUS   = 170
LM_MAAGDENHUIS        = 171
LM_OUDEMANHUISPOORT   = 172
LM_AGNIETENKAPEL      = 173
LM_UVA_ROETERSEILAND  = 174
LM_VU_MAIN            = 175
LM_VUMC_HOSPITAL      = 176
LM_OLVG_OOST          = 177
LM_VERZETSMUSEUM      = 178
LM_ENTREPOTDOK        = 179
LM_KALVERPASSAGE      = 180
LM_PTA_TERMINAL       = 181
LM_THE_WHALE          = 182
LM_SLUISHUIS          = 183
LM_PALEIS_JUSTITIE    = 184
LM_OVERHOEKS_SHELL    = 185
LM_FARALDA_CRANE      = 186
LM_PLLEK_NDSM         = 187
LM_AMSTEL_STATION     = 188
LM_STATION_SLOTERDIJK = 189
LM_STATION_MUIDERPOORT = 190
LM_STATION_BIJLMER    = 191
LM_STATION_LELYLAAN   = 192
LM_STATION_SCIENCE_PARK = 193
LM_NDSM_LOODS         = 194
LM_HYPERION_LYCEUM    = 195
LM_WOLKENKRABBER      = 196
LM_DE_DAGERAAD        = 197
LM_OLYMPISCH_KWARTIER = 198
LM_HOURGLASS_ZUIDAS   = 199
LM_TRIPOLIS_PARK      = 200
LM_2AMSTERDAM         = 201
LM_BAJESKWARTIER      = 202
LM_MILLENNIUM_TOWER   = 203
LM_CRYSTAL_TOWER      = 204
LM_ING_CEDAR          = 205
# 206..209: Damrak West Boulevard Hero Buildings (v17)
LM_DE_UTRECHT          = 206
LM_DAMRAK_CA_PASSAGE   = 207
LM_DAMRAK_GRAND_ARCADE = 208
LM_DAMRAK_HOTEL_BLOCK  = 209
# 210..225: Overhoeks Waterfront & Campus Buildings (v18)
LM_OVERHOEKS_Y_TOWERS    = 210
LM_OVERHOEKS_DE_WILLEM   = 211
LM_OVERHOEKS_DE_JAKOBA   = 212
LM_OVERHOEKS_DE_EUROPA   = 213
LM_OVERHOEKS_DE_GRIET    = 214
LM_OVERHOEKS_DE_LOEK     = 215
LM_OVERHOEKS_BOLD        = 216
LM_THIS_IS_HOLLAND       = 217
LM_GROOT_LAB_ALAB        = 218
LM_CLINK_NOORD           = 219
LM_OVERHOEKS_PAVILION    = 220
LM_OVERHOEKS_THE_GRID    = 221
LM_OVERHOEKS_BINNEN_DOK  = 222
LM_OVERHOEKS_DE_KADE     = 223
LM_OVERHOEKS_NOORDKAAP   = 224
LM_OVERHOEKS_BADHUISKADE = 225

# Temperate IndustryTypes (verified from src/table/build_industry.h)
IT_POWER_STATION = 1
IT_SAWMILL       = 2
IT_FOREST        = 3
IT_OIL_REFINERY  = 4
IT_OIL_RIG       = 5
IT_FACTORY       = 6
IT_STEEL_MILL    = 8
IT_FARM          = 9

# ==============================================================================
# Curated Greater Amsterdam Metadata
# ==============================================================================
TOWNS = [
    ("Amsterdam",     52.3731, 4.8926, 870000, 1),
    ("Haarlem",       52.3812, 4.6373, 162000, 1),
    ("Almere",        52.3700, 5.2140, 215000, 1),
    ("Zaandam",       52.4420, 4.8292,  78000, 0),
    ("Amstelveen",    52.3075, 4.8639,  92000, 0),
    ("Hoofddorp",     52.3025, 4.6889,  76000, 0),
    ("Purmerend",     52.5050, 4.9597,  82000, 0),
    ("Diemen",        52.3400, 4.9620,  31000, 0),
    ("Weesp",         52.3075, 5.0422,  21000, 0),
    ("IJmuiden",      52.4586, 4.6194,  31000, 0),
    ("Zandvoort",     52.3712, 4.5340,  17000, 0),
    ("Aalsmeer",      52.2636, 4.7600,  32000, 0),
    ("Uithoorn",      52.2385, 4.8260,  30000, 0),
    ("Beverwijk",     52.4850, 4.6570,  42000, 0),
    ("Edam-Volendam", 52.5050, 5.0700,  36000, 0),
]

# (name, lat, lon, w, h, landmark_id, facing_0_3, arch_style)
LANDMARKS = [
    ("Amsterdam Centraal",  52.3791, 4.8998, 6, 2, LM_CENTRAAL_STATION,  0, ARCH_DUTCH_TOWN),
    ("Royal Palace",        52.37316, 4.89086, 3, 4, LM_ROYAL_PALACE,      3, ARCH_DUTCH_TOWN),
    ("National Monument",   52.3728, 4.8942, 1, 1, LM_NATIONAL_MONUMENT, 3, ARCH_DUTCH_TOWN),
    ("Rijksmuseum",         52.35983, 4.88398, 6, 2, LM_RIJKSMUSEUM,       0, ARCH_DUTCH_TOWN),
    ("Westerkerk",          52.3745, 4.8836, 1, 2, LM_WESTERKERK,        1, ARCH_CANAL_HOUSE),
    ("Oude Kerk",           52.37453, 4.89770, 3, 3, LM_OUDE_KERK,         1, ARCH_CANAL_HOUSE),
    ("A'DAM Tower",         52.3842, 4.9024, 1, 1, LM_ADAM_TOWER,        2, ARCH_ZUIDAS_MODERN),
    ("EYE Film Museum",     52.3843, 4.9003, 2, 1, LM_EYE_MUSEUM,        2, ARCH_ZUIDAS_MODERN),
    ("NEMO Museum",         52.3742, 4.9123, 2, 1, LM_NEMO_MUSEUM,       0, ARCH_ZUIDAS_MODERN),
    ("Johan Cruijff ArenA", 52.3144, 4.9419, 2, 2, LM_ARENA,             2, ARCH_ZUIDAS_MODERN),
    ("Concertgebouw",       52.35652, 4.88150, 3, 2, LM_CONCERTGEBOUW,     2, ARCH_DUTCH_TOWN),
    ("Van Gogh Museum",     52.35870, 4.88197, 2, 3, LM_VAN_GOGH,          3, ARCH_ZUIDAS_MODERN),
    ("Rembrandt Tower",     52.3446, 4.9168, 1, 1, LM_REMBRANDT_TOWER,   3, ARCH_ZUIDAS_MODERN),
    ("Beurs van Berlage",   52.37537, 4.89611, 3, 4, LM_BEURS_BERLAGE,   0, ARCH_DUTCH_TOWN),
    ("Scheepvaartmuseum",   52.3716, 4.9149, 2, 2, LM_SCHEEPVAART,       0, ARCH_DUTCH_TOWN),
    ("Theatre Carre",       52.3623, 4.9044, 2, 1, LM_CARRE,             3, ARCH_DUTCH_TOWN),
    ("Heineken Experience", 52.3579, 4.8918, 2, 1, LM_HEINEKEN,          0, ARCH_AMSTERDAM_SCH),
    ("Grote Kerk Haarlem",  52.3812, 4.6373, 2, 2, LM_GROTE_KERK_HLM,    2, ARCH_CANAL_HOUSE),
    ("Zaanse Schans 1",     52.4730, 4.8166, 1, 1, LM_ZAANSE_WINDMILL,   3, ARCH_ZAAN_TIMBER),
    ("Zaanse Schans 2",     52.4744, 4.8174, 1, 1, LM_ZAANSE_WINDMILL,   3, ARCH_ZAAN_TIMBER),
    ("Zaanse Schans 3",     52.4757, 4.8180, 1, 1, LM_ZAANSE_WINDMILL,   3, ARCH_ZAAN_TIMBER),
    ("Zaanse Schans 4",     52.4770, 4.8185, 1, 1, LM_ZAANSE_WINDMILL,   3, ARCH_ZAAN_TIMBER),
    # Zuidas Highrise Skyline (14 iconic landmarks framing Gustav Mahlerplein)
    ("ABN AMRO HQ",            52.33766, 4.87524, 3, 3, LM_ABN_AMRO_HQ,     1, ARCH_ZUIDAS_MODERN),
    ("Zuidas Valley Tower",    52.33752, 4.87188, 3, 3, LM_ZUIDAS_VALLEY,   0, ARCH_ZUIDAS_MODERN),
    ("The Rock",               52.33629, 4.87047, 2, 2, LM_THE_ROCK,        0, ARCH_ZUIDAS_MODERN),
    ("Ito Tower",              52.33752, 4.87631, 2, 2, LM_ITO_TOWER,       0, ARCH_ZUIDAS_MODERN),
    ("Symphony Towers",        52.33632, 4.87275, 2, 2, LM_SYMPHONY_TOWERS, 0, ARCH_ZUIDAS_MODERN),
    ("Vinoly Tower",           52.33706, 4.87457, 1, 2, LM_VINOLY_TOWER,    1, ARCH_ZUIDAS_MODERN),
    ("WTC Amsterdam",          52.33992, 4.87296, 3, 2, LM_WTC_AMSTERDAM,   0, ARCH_ZUIDAS_MODERN),
    ("UNStudio Tower",         52.33909, 4.87029, 2, 2, LM_UNSTUDIO_TOWER,  0, ARCH_ZUIDAS_MODERN),
    ("New Amsterdam",          52.33625, 4.87442, 2, 1, LM_NEW_AMSTERDAM,   0, ARCH_ZUIDAS_MODERN),
    ("The Edge",               52.33632, 4.86875, 2, 2, LM_THE_EDGE,        0, ARCH_ZUIDAS_MODERN),
    ("AkzoNobel HQ",           52.33906, 4.87631, 2, 2, LM_AKZONOBEL_HQ,    0, ARCH_ZUIDAS_MODERN),
    ("Gershwin Towers",        52.33483, 4.87385, 2, 2, LM_GERSHWIN_TOWERS, 0, ARCH_ZUIDAS_MODERN),
    ("400 Beethoven",          52.33771, 4.87824, 2, 2, LM_BEETHOVEN_400,   0, ARCH_ZUIDAS_MODERN),
    ("Station Amsterdam Zuid", 52.33871, 4.87325, 4, 1, LM_STATION_ZUID,    0, ARCH_ZUIDAS_MODERN),
    # Amstel / Omval Highrise Trio
    ("Mondriaan Tower",     52.3455, 4.9180, 1, 1, LM_MONDRIAAN_TOWER,   0, ARCH_ZUIDAS_MODERN),
    ("Breitner Tower",      52.3446, 4.9178, 1, 1, LM_BREITNER_TOWER,    0, ARCH_ZUIDAS_MODERN),
    # Iconic Centrum, Museumplein, IJ & Arena Landmarks
    ("Stopera",             52.3676, 4.8998, 2, 2, LM_STOPERA,           0, ARCH_DUTCH_TOWN),
    ("Munttoren",           52.36692, 4.89345, 2, 2, LM_MUNTTOREN,         2, ARCH_CANAL_HOUSE),
    ("Zuiderkerk",          52.3703, 4.8998, 1, 2, LM_ZUIDERKERK,        0, ARCH_CANAL_HOUSE),
    ("St. Nicholas Basilica", 52.3766, 4.9005, 2, 1, LM_ST_NICHOLAS,     2, ARCH_DUTCH_TOWN),
    ("Stedelijk Museum",    52.35802, 4.88060, 3, 2, LM_STEDELIJK_MUSEUM,  3, ARCH_ZUIDAS_MODERN),
    ("Moco Museum",         52.35902, 4.88222, 2, 1, LM_MOCO_MUSEUM,       0, ARCH_DUTCH_TOWN),
    ("Nieuwe Kerk",         52.37350, 4.89141, 3, 2, LM_NIEUWE_KERK,       0, ARCH_DUTCH_TOWN),
    ("Olympic Stadium",     52.3434, 4.8542, 2, 2, LM_OLYMPIC_STADIUM,   0, ARCH_AMSTERDAM_SCH),
    ("Ziggo Dome",          52.3134, 4.9369, 2, 2, LM_ZIGGO_DOME,        0, ARCH_ZUIDAS_MODERN),
    ("Muziekgebouw",        52.3783, 4.9130, 2, 1, LM_MUZIEKGEBOUW,      2, ARCH_ZUIDAS_MODERN),
    # 22 Iconic Amsterdam Buildings completing the 100-item catalog (78..99)
    ("Anne Frank House",    52.3752, 4.8840, 1, 1, LM_ANNE_FRANK,        1, ARCH_CANAL_HOUSE),
    ("De Bijenkorf",        52.3731, 4.8938, 2, 2, LM_DE_BIJENKORF,      1, ARCH_DUTCH_TOWN),
    ("Magna Plaza",         52.3733, 4.8900, 2, 2, LM_MAGNA_PLAZA,       3, ARCH_DUTCH_TOWN),
    ("Pathe Tuschinski",    52.3662, 4.8946, 2, 1, LM_PATHE_TUSCHINSKI,  2, ARCH_AMSTERDAM_SCH),
    ("Hermitage H'ART",     52.3652, 4.9024, 3, 2, LM_HERMITAGE,         1, ARCH_DUTCH_TOWN),
    ("Amstel Hotel",        52.3600, 4.9056, 2, 2, LM_AMSTEL_HOTEL,      1, ARCH_DUTCH_TOWN),
    ("Montelbaanstoren",    52.3722, 4.9061, 1, 1, LM_MONTELBAANSTOREN,  1, ARCH_CANAL_HOUSE),
    ("Schreierstoren",      52.3765, 4.9023, 1, 1, LM_SCHREIERSTOREN,    2, ARCH_CANAL_HOUSE),
    ("Noorderkerk",         52.3796, 4.8865, 2, 2, LM_NOORDERKERK,       0, ARCH_CANAL_HOUSE),
    ("Molen de Gooyer",     52.3667, 4.9261, 1, 1, LM_MOLEN_DE_GOOYER,   0, ARCH_ZAAN_TIMBER),
    ("Tropenmuseum",        52.3627, 4.9224, 3, 2, LM_TROPENMUSEUM,      0, ARCH_DUTCH_TOWN),
    ("Het Schip",           52.3886, 4.8758, 2, 2, LM_HET_SCHIP,         0, ARCH_AMSTERDAM_SCH),
    ("OBA Library",         52.3758, 4.9080, 2, 2, LM_OBA_LIBRARY,       0, ARCH_ZUIDAS_MODERN),
    ("De Hallen",           52.3670, 4.8680, 3, 2, LM_DE_HALLEN,         0, ARCH_AMSTERDAM_SCH),
    ("Gashouder Westergas", 52.3863, 4.8698, 2, 2, LM_GASHOUDER,         0, ARCH_AMSTERDAM_SCH),
    ("RAI Amsterdam",       52.3422, 4.8886, 4, 2, LM_RAI_AMSTERDAM,     2, ARCH_ZUIDAS_MODERN),
    ("Pontsteiger",         52.3932, 4.8869, 3, 2, LM_PONTSTEIGER,       0, ARCH_ZUIDAS_MODERN),
    ("Bimhuis",             52.3782, 4.9135, 2, 1, LM_BIMHUIS,           2, ARCH_ZUIDAS_MODERN),
    ("De Nederlandsche Bank", 52.3590, 4.9001, 2, 2, LM_DNB,             2, ARCH_ZUIDAS_MODERN),
    ("Hotel Okura",         52.3489, 4.8937, 2, 2, LM_HOTEL_OKURA,       0, ARCH_ZUIDAS_MODERN),
    ("SiloDam",             52.39009, 4.89051, 3, 1, LM_SILODAM,          0, ARCH_ZUIDAS_MODERN),
    ("Artis Aquarium",      52.3660, 4.9165, 3, 2, LM_ARTIS_AQUARIUM,    0, ARCH_DUTCH_TOWN),
    # 100 Additional Well-Known Amsterdam Buildings (106..205, v16)
    # Group A — Historic Churches, Synagogues & Religious Landmarks (106..120)
    ("Portugese Synagoge",      52.3676, 4.9041, 2, 2, LM_PORTUGESE_SYNAGOGE,  0, ARCH_DUTCH_TOWN),
    ("Ronde Lutherse Kerk",     52.3782, 4.8933, 2, 2, LM_RONDE_LUTHERSE,      2, ARCH_CANAL_HOUSE),
    ("Mozes en Aaronkerk",      52.3683, 4.9022, 2, 2, LM_MOZES_AARON,         2, ARCH_DUTCH_TOWN),
    ("Vondelkerk",              52.3607, 4.8724, 2, 2, LM_VONDELKERK,          0, ARCH_DUTCH_TOWN),
    ("De Krijtberg",            52.3680, 4.8886, 1, 2, LM_DE_KRIJTBERG,        0, ARCH_CANAL_HOUSE),
    ("Posthoornkerk",           52.3821, 4.8878, 2, 1, LM_POSTHOORNKERK,       0, ARCH_CANAL_HOUSE),
    ("De Duif",                 52.3637, 4.8979, 2, 1, LM_DE_DUIF,             0, ARCH_CANAL_HOUSE),
    ("Waalse Kerk",             52.3712, 4.8968, 1, 2, LM_WAALSE_KERK,         0, ARCH_CANAL_HOUSE),
    ("Dominicuskerk",           52.3772, 4.8906, 2, 1, LM_DOMINICUSKERK,       0, ARCH_CANAL_HOUSE),
    ("Obrechtkerk",             52.3547, 4.8758, 2, 2, LM_OBRECHTKERK,         0, ARCH_DUTCH_TOWN),
    ("Chassekerk",              52.3685, 4.8594, 2, 1, LM_CHASSEKERK,          0, ARCH_AMSTERDAM_SCH),
    ("Orgelpark",               52.3600, 4.8680, 2, 1, LM_ORGELPARK,           0, ARCH_DUTCH_TOWN),
    ("Ons Lieve Heer op Solder",52.3750, 4.8994, 1, 1, LM_ONS_LIEVE_HEER,      0, ARCH_CANAL_HOUSE),
    ("Joods Museum",            52.3672, 4.9039, 2, 2, LM_JOODS_MUSEUM,        0, ARCH_DUTCH_TOWN),
    ("Uilenburgersjoel",        52.3705, 4.9047, 1, 1, LM_UILENBURGERSJOEL,    0, ARCH_CANAL_HOUSE),
    # Group B — Canal Mansions, Museums & Civic Palaces (121..135)
    ("Rembrandthuis",           52.3694, 4.9013, 1, 1, LM_REMBRANDTHUIS,       0, ARCH_CANAL_HOUSE),
    ("De Bazel Stadsarchief",   52.3647, 4.8924, 2, 2, LM_DE_BAZEL,            0, ARCH_AMSTERDAM_SCH),
    ("Trippenhuis",             52.3714, 4.9001, 2, 1, LM_TRIPPENHUIS,         0, ARCH_CANAL_HOUSE),
    ("Huis Bartolotti",         52.3728, 4.8882, 1, 1, LM_HUIS_BARTOLOTTI,     0, ARCH_CANAL_HOUSE),
    ("Huis met de Hoofden",     52.3761, 4.8870, 1, 1, LM_HUIS_HOOFDEN,        0, ARCH_CANAL_HOUSE),
    ("Felix Meritis",           52.3692, 4.8842, 2, 1, LM_FELIX_MERITIS,       0, ARCH_CANAL_HOUSE),
    ("Museum Van Loon",         52.3635, 4.8933, 1, 1, LM_MUSEUM_VAN_LOON,     0, ARCH_CANAL_HOUSE),
    ("Museum Willet-Holthuysen",52.3658, 4.8989, 1, 1, LM_WILLET_HOLTHUYSEN,   0, ARCH_CANAL_HOUSE),
    ("Huis Marseille",          52.3688, 4.8842, 1, 1, LM_HUIS_MARSEILLE,      0, ARCH_CANAL_HOUSE),
    ("Foam Fotografiemuseum",   52.3639, 4.8935, 1, 1, LM_FOAM_MUSEUM,         0, ARCH_CANAL_HOUSE),
    ("Allard Pierson Museum",   52.3686, 4.8930, 2, 1, LM_ALLARD_PIERSON,      0, ARCH_DUTCH_TOWN),
    ("Kattenkabinet",           52.3657, 4.8919, 1, 1, LM_KATTENKABINET,       0, ARCH_CANAL_HOUSE),
    ("Grachtenmuseum",          52.3670, 4.8878, 1, 1, LM_GRACHTENMUSEUM,      0, ARCH_CANAL_HOUSE),
    ("Cromhouthuis",            52.3675, 4.8869, 1, 1, LM_CROMHOUTHUIS,        0, ARCH_CANAL_HOUSE),
    ("Oost-Indisch Huis",       52.3707, 4.8977, 2, 1, LM_OOST_INDISCH_HUIS,   0, ARCH_CANAL_HOUSE),
    # Group C — Grand Historic & Contemporary Hotels (136..150)
    ("Hotel Krasnapolsky",      52.3727, 4.8944, 2, 2, LM_KRASNAPOLSKY,        2, ARCH_DUTCH_TOWN),
    ("Hotel De L'Europe",       52.3680, 4.8947, 2, 2, LM_HOTEL_DE_LEUROPE,    0, ARCH_DUTCH_TOWN),
    ("Sofitel The Grand",       52.3712, 4.8955, 2, 2, LM_SOFITEL_THE_GRAND,   0, ARCH_DUTCH_TOWN),
    ("American Hotel",          52.3639, 4.8814, 2, 1, LM_AMERICAN_HOTEL,      0, ARCH_DUTCH_TOWN),
    ("Victoria Hotel",          52.3772, 4.8977, 2, 1, LM_VICTORIA_HOTEL,      0, ARCH_DUTCH_TOWN),
    ("Waldorf Astoria",         52.3647, 4.8964, 2, 1, LM_WALDORF_ASTORIA,     0, ARCH_CANAL_HOUSE),
    ("Hotel Pulitzer",          52.3726, 4.8834, 2, 1, LM_HOTEL_PULITZER,      0, ARCH_CANAL_HOUSE),
    ("Conservatorium Hotel",    52.3578, 4.8788, 2, 2, LM_CONSERVATORIUM,      0, ARCH_DUTCH_TOWN),
    ("Grand Hotel Amrath",      52.3744, 4.9041, 2, 2, LM_SCHEEPVAARTHUIS,     0, ARCH_AMSTERDAM_SCH),
    ("Hilton Amsterdam",        52.3510, 4.8712, 2, 2, LM_HILTON_AMSTERDAM,    0, ARCH_ZUIDAS_MODERN),
    ("NH Barbizon Palace",      52.3766, 4.9001, 2, 1, LM_BARBIZON_PALACE,     0, ARCH_CANAL_HOUSE),
    ("Lloyd Hotel",             52.3738, 4.9372, 2, 2, LM_LLOYD_HOTEL,         0, ARCH_AMSTERDAM_SCH),
    ("Hotel Jakarta",           52.3788, 4.9225, 2, 2, LM_HOTEL_JAKARTA,       0, ARCH_ZUIDAS_MODERN),
    ("DoubleTree Centraal",     52.3765, 4.9056, 2, 2, LM_DOUBLETREE_CENTRAAL, 0, ARCH_ZUIDAS_MODERN),
    ("Hotel Arena",             52.3619, 4.9242, 2, 1, LM_HOTEL_ARENA,         0, ARCH_DUTCH_TOWN),
    # Group D — Theatres, Cinemas, Music Venues & Cultural Houses (151..165)
    ("ITA Stadsschouwburg",     52.3643, 4.8819, 2, 2, LM_STADSSCHOUWBURG,     0, ARCH_DUTCH_TOWN),
    ("Paradiso",                52.3622, 4.8839, 2, 1, LM_PARADISO,            0, ARCH_DUTCH_TOWN),
    ("Melkweg",                 52.3649, 4.8812, 2, 1, LM_MELKWEG,             0, ARCH_DUTCH_TOWN),
    ("DeLaMar Theater",         52.3649, 4.8803, 2, 1, LM_DELAMAR_THEATER,     0, ARCH_DUTCH_TOWN),
    ("De Balie",                52.3631, 4.8831, 1, 1, LM_DE_BALIE,            0, ARCH_DUTCH_TOWN),
    ("De Kleine Komedie",       52.3666, 4.8977, 1, 1, LM_KLEINE_KOMEDIE,      0, ARCH_CANAL_HOUSE),
    ("Rode Hoed",               52.3746, 4.8869, 1, 1, LM_RODE_HOED,           0, ARCH_CANAL_HOUSE),
    ("De Krakeling",            52.3858, 4.8707, 1, 1, LM_DE_KRAKELING,        0, ARCH_AMSTERDAM_SCH),
    ("Kriterion Cinema",        52.3638, 4.9102, 1, 1, LM_KRITERION,           0, ARCH_AMSTERDAM_SCH),
    ("The Movies Cinema",       52.3812, 4.8878, 1, 1, LM_THE_MOVIES,          0, ARCH_CANAL_HOUSE),
    ("AFAS Live",               52.3118, 4.9438, 2, 2, LM_AFAS_LIVE,           0, ARCH_ZUIDAS_MODERN),
    ("Meervaart Theater",       52.3596, 4.8054, 2, 2, LM_MEERVAART,           0, ARCH_ZUIDAS_MODERN),
    ("Pakhuis de Zwijger",      52.3767, 4.9221, 2, 1, LM_PAKHUIS_ZWIJGER,     0, ARCH_AMSTERDAM_SCH),
    ("Tolhuistuin",             52.3842, 4.9035, 2, 1, LM_TOLHUISTUIN,         0, ARCH_DUTCH_TOWN),
    ("Q-Factory Oost",          52.3574, 4.9301, 2, 1, LM_Q_FACTORY,           0, ARCH_ZUIDAS_MODERN),
    # Group E — Historic Gateways, Mills, Warehouses, Science & Universities (166..180)
    ("Haarlemmerpoort",         52.3846, 4.8838, 2, 1, LM_HAARLEMMERPOORT,     0, ARCH_DUTCH_TOWN),
    ("Muiderpoort",             52.3652, 4.9204, 2, 1, LM_MUIDERPOORT,         0, ARCH_DUTCH_TOWN),
    ("Molen van Sloten",        52.3418, 4.7924, 1, 1, LM_MOLEN_VAN_SLOTEN,    0, ARCH_ZAAN_TIMBER),
    ("De Otter Windmill",       52.3752, 4.8705, 1, 1, LM_DE_OTTER,            0, ARCH_ZAAN_TIMBER),
    ("Hortus Botanicus",        52.3669, 4.9082, 2, 1, LM_HORTUS_BOTANICUS,    0, ARCH_DUTCH_TOWN),
    ("Maagdenhuis UvA",         52.3688, 4.8891, 2, 1, LM_MAAGDENHUIS,         0, ARCH_CANAL_HOUSE),
    ("Oudemanhuispoort",        52.3700, 4.8965, 2, 1, LM_OUDEMANHUISPOORT,    0, ARCH_CANAL_HOUSE),
    ("Agnietenkapel",           52.3707, 4.8961, 1, 1, LM_AGNIETENKAPEL,       0, ARCH_CANAL_HOUSE),
    ("UvA Roeterseiland",       52.3632, 4.9114, 3, 2, LM_UVA_ROETERSEILAND,   0, ARCH_ZUIDAS_MODERN),
    ("VU Amsterdam Main",       52.3339, 4.8657, 3, 2, LM_VU_MAIN,             0, ARCH_ZUIDAS_MODERN),
    ("Amsterdam UMC VUmc",      52.3347, 4.8602, 3, 2, LM_VUMC_HOSPITAL,       0, ARCH_ZUIDAS_MODERN),
    ("OLVG Oost Hospital",      52.3591, 4.9234, 3, 2, LM_OLVG_OOST,           0, ARCH_DUTCH_TOWN),
    ("Verzetsmuseum",           52.3676, 4.9128, 2, 1, LM_VERZETSMUSEUM,       0, ARCH_DUTCH_TOWN),
    ("Entrepotdok Warehouses",  52.3683, 4.9182, 3, 1, LM_ENTREPOTDOK,         0, ARCH_CANAL_HOUSE),
    ("Kalverpassage",           52.3678, 4.8907, 2, 1, LM_KALVERPASSAGE,       0, ARCH_DUTCH_TOWN),
    # Group F — Modern Waterfront, IJ & Station Landmarks (181..195)
    ("Passenger Terminal PTA",  52.3778, 4.9144, 3, 1, LM_PTA_TERMINAL,        0, ARCH_ZUIDAS_MODERN),
    ("The Whale Borneo",        52.3746, 4.9396, 2, 2, LM_THE_WHALE,           0, ARCH_ZUIDAS_MODERN),
    ("Sluishuis IJburg",        52.3652, 4.9794, 2, 2, LM_SLUISHUIS,           0, ARCH_ZUIDAS_MODERN),
    ("Paleis van Justitie",     52.3823, 4.8938, 2, 2, LM_PALEIS_JUSTITIE,     0, ARCH_ZUIDAS_MODERN),
    ("Overhoeks Campus Shell",  52.3849, 4.9016, 2, 2, LM_OVERHOEKS_SHELL,     0, ARCH_ZUIDAS_MODERN),
    ("Faralda Crane Hotel",     52.4002, 4.8947, 1, 1, LM_FARALDA_CRANE,       0, ARCH_ZUIDAS_MODERN),
    ("Pllek NDSM",              52.3992, 4.8915, 2, 1, LM_PLLEK_NDSM,          0, ARCH_ZUIDAS_MODERN),
    ("Amstel Station",          52.3466, 4.9178, 3, 1, LM_AMSTEL_STATION,      0, ARCH_AMSTERDAM_SCH),
    ("Station Sloterdijk",      52.3889, 4.8378, 3, 1, LM_STATION_SLOTERDIJK,  0, ARCH_ZUIDAS_MODERN),
    ("Station Muiderpoort",     52.3606, 4.9315, 2, 1, LM_STATION_MUIDERPOORT, 0, ARCH_AMSTERDAM_SCH),
    ("Station Bijlmer ArenA",   52.3123, 4.9469, 3, 1, LM_STATION_BIJLMER,     0, ARCH_ZUIDAS_MODERN),
    ("Station Lelylaan",        52.3578, 4.8339, 2, 1, LM_STATION_LELYLAAN,    0, ARCH_ZUIDAS_MODERN),
    ("Station Science Park",    52.3552, 4.9465, 2, 1, LM_STATION_SCIENCE_PARK,0, ARCH_ZUIDAS_MODERN),
    ("NDSM Loods",              52.4005, 4.8932, 3, 2, LM_NDSM_LOODS,          0, ARCH_ZUIDAS_MODERN),
    ("Hyperion Lyceum",         52.3860, 4.9012, 2, 1, LM_HYPERION_LYCEUM,     0, ARCH_ZUIDAS_MODERN),
    # Group G — Highrises, Civic & Amsterdam School Icons (196..205)
    ("Wolkenkrabber",           52.3468, 4.9036, 2, 1, LM_WOLKENKRABBER,       0, ARCH_AMSTERDAM_SCH),
    ("De Dageraad",             52.3502, 4.9025, 2, 2, LM_DE_DAGERAAD,         0, ARCH_AMSTERDAM_SCH),
    ("Olympisch Kwartier",      52.3452, 4.8535, 2, 2, LM_OLYMPISCH_KWARTIER,  0, ARCH_ZUIDAS_MODERN),
    ("Hourglass Zuidas",        52.3372, 4.8698, 2, 2, LM_HOURGLASS_ZUIDAS,    0, ARCH_ZUIDAS_MODERN),
    ("Tripolis Park",           52.3396, 4.8592, 2, 2, LM_TRIPOLIS_PARK,       0, ARCH_ZUIDAS_MODERN),
    ("2Amsterdam Towers",       52.3388, 4.8806, 2, 2, LM_2AMSTERDAM,          0, ARCH_ZUIDAS_MODERN),
    ("Bajeskwartier",           52.3418, 4.9225, 2, 2, LM_BAJESKWARTIER,       0, ARCH_ZUIDAS_MODERN),
    ("Millennium Tower",        52.3886, 4.8414, 2, 2, LM_MILLENNIUM_TOWER,    0, ARCH_ZUIDAS_MODERN),
    ("Crystal Tower",           52.3878, 4.8398, 2, 2, LM_CRYSTAL_TOWER,       0, ARCH_ZUIDAS_MODERN),
    ("ING Cedar Bijlmer",       52.3156, 4.9488, 3, 2, LM_ING_CEDAR,           0, ARCH_ZUIDAS_MODERN),
    # 4 Damrak West Boulevard Hero Buildings (206..209, v17)
    ("Gebouw De Utrecht",       52.37618, 4.89612, 2, 2, LM_DE_UTRECHT,          3, ARCH_DAMRAK_BOULEVARD),
    ("Damrak 70 Beurspassage",  52.37526, 4.89463, 2, 3, LM_DAMRAK_CA_PASSAGE,   0, ARCH_DAMRAK_BOULEVARD),
    ("Damrak 74-80 Arcade",     52.37457, 4.89426, 2, 2, LM_DAMRAK_GRAND_ARCADE, 3, ARCH_DAMRAK_BOULEVARD),
    ("Damrak 18-26 Hotel",      52.37664, 4.89688, 2, 2, LM_DAMRAK_HOTEL_BLOCK,  3, ARCH_DAMRAK_BOULEVARD),
    # 16 Real-World Overhoeks Waterfront & Campus Buildings (210..225, v18)
    ("Y-Towers Overhoeks",      52.38546, 4.90458, 2, 2, LM_OVERHOEKS_Y_TOWERS,    0, ARCH_OVERHOEKS),
    ("De Willem Overhoeks",     52.38471, 4.89996, 2, 2, LM_OVERHOEKS_DE_WILLEM,   0, ARCH_OVERHOEKS),
    ("De Jakoba Overhoeks",     52.38568, 4.89962, 2, 2, LM_OVERHOEKS_DE_JAKOBA,   0, ARCH_OVERHOEKS),
    ("De Europa Overhoeks",     52.38638, 4.89927, 2, 2, LM_OVERHOEKS_DE_EUROPA,   0, ARCH_OVERHOEKS),
    ("De Griet Overhoeks",      52.38711, 4.89911, 2, 2, LM_OVERHOEKS_DE_GRIET,    0, ARCH_OVERHOEKS),
    ("De Loek Overhoeks",       52.38800, 4.89876, 2, 2, LM_OVERHOEKS_DE_LOEK,     0, ARCH_OVERHOEKS),
    ("Bold Amsterdam",          52.38776, 4.90062, 2, 2, LM_OVERHOEKS_BOLD,        0, ARCH_OVERHOEKS),
    ("This is Holland",         52.38435, 4.90155, 2, 2, LM_THIS_IS_HOLLAND,       0, ARCH_OVERHOEKS),
    ("Groot Laboratorium A Lab",52.38553, 4.90312, 2, 2, LM_GROOT_LAB_ALAB,        0, ARCH_OVERHOEKS),
    ("ClinkNOORD Shell Lab",    52.38484, 4.90346, 2, 1, LM_CLINK_NOORD,           0, ARCH_OVERHOEKS),
    ("The Pavilion & Garden",   52.38643, 4.90050, 2, 2, LM_OVERHOEKS_PAVILION,    0, ARCH_OVERHOEKS),
    ("The Grid Overhoeks",      52.38699, 4.89993, 2, 2, LM_OVERHOEKS_THE_GRID,    0, ARCH_OVERHOEKS),
    ("Binnen Dok Overhoeks",    52.38664, 4.90219, 2, 2, LM_OVERHOEKS_BINNEN_DOK,  0, ARCH_OVERHOEKS),
    ("De Kade Het Dok West",    52.38772, 4.89957, 2, 2, LM_OVERHOEKS_DE_KADE,     0, ARCH_OVERHOEKS),
    ("Noordkaap Overhoeks",     52.38850, 4.90005, 2, 2, LM_OVERHOEKS_NOORDKAAP,   0, ARCH_OVERHOEKS),
    ("Badhuiskade Campus East", 52.38674, 4.90431, 2, 2, LM_OVERHOEKS_BADHUISKADE, 0, ARCH_OVERHOEKS),
]

MAGERE_BRUG_LATLON = (52.3636, 4.9024)

# Regional industries (name, lat, lon, industry_type)
INDUSTRIES = [
    ("Westpoort Refinery",     52.4000, 4.7850, IT_OIL_REFINERY),
    ("Westpoort Factory",      52.3920, 4.8050, IT_FACTORY),
    ("Hemweg Power Station",   52.4045, 4.8440, IT_POWER_STATION),
    ("IJmuiden Steel Mill",    52.4710, 4.5950, IT_STEEL_MILL),
    ("North Sea Oil Rig",      52.4150, 4.5250, IT_OIL_RIG),
    ("Haarlemmermeer Farm N",  52.3200, 4.7100, IT_FARM),
    ("Haarlemmermeer Farm S",  52.2750, 4.6700, IT_FARM),
    ("Aalsmeer Farm",          52.2650, 4.7900, IT_FARM),
    ("Amstelland Farm",        52.2900, 4.9200, IT_FARM),
    ("Waterland Farm",         52.4450, 4.9950, IT_FARM),
    ("Zaanstreek Sawmill",     52.4580, 4.8080, IT_SAWMILL),
    ("Zaanstreek Factory",     52.4480, 4.8150, IT_FACTORY),
    ("Amsterdamse Bos Forest", 52.3100, 4.8250, IT_FOREST),
    ("Kennemer Forest",        52.4150, 4.5850, IT_FOREST),
    ("Diemen Power Station",   52.3370, 4.9970, IT_POWER_STATION),
]

# Schiphol Airport clear polder reserve (lat_min, lon_min, lat_max, lon_max)
SCHIPHOL_RESERVE_BBOX = (52.296, 4.745, 52.326, 4.790)


def project_latlon(lat, lon):
    dx_km = (lon - LON0) * KM_PER_DEG_LON
    dy_km = -(lat - LAT0) * KM_PER_DEG_LAT
    r_km = math.hypot(dx_km, dy_km)
    if r_km < 1e-6:
        return MAP_W * 0.5, MAP_H * 0.5
    r_t = S_INNER * R_C * math.asinh(r_km / R_C)
    scale = r_t / r_km
    return MAP_W * 0.5 + dx_km * scale, MAP_H * 0.5 + dy_km * scale


def project_tile(lat, lon):
    x, y = project_latlon(lat, lon)
    return int(round(x)), int(round(y))


def clamp_tile(x, y):
    return max(2, min(MAP_W - 3, x)), max(2, min(MAP_H - 3, y))


# ==============================================================================
# Overpass API Fetcher with Local Caching
# ==============================================================================
def fetch_overpass(query, out_path):
    if os.path.exists(out_path) and os.path.getsize(out_path) > 100:
        print(f"  [cache] {os.path.basename(out_path)} ({os.path.getsize(out_path)//1024} KB)")
        return True
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    data = urllib.parse.urlencode({"data": query}).encode("utf-8")
    for attempt in range(len(OVERPASS_MIRRORS)):
        url = OVERPASS_MIRRORS[attempt]
        print(f"  [fetch] {os.path.basename(out_path)} from {url} ...")
        req = urllib.request.Request(
            url,
            data=data,
            headers={"User-Agent": "OpenTTD-Godot3D-MapBaker/1.0"},
        )
        try:
            with urllib.request.urlopen(req, timeout=180) as resp:
                body = resp.read()
                parsed = json.loads(body.decode("utf-8"))
                n_el = len(parsed.get("elements", []))
                with open(out_path, "wb") as f:
                    f.write(body)
                print(f"  [saved] {os.path.basename(out_path)}: {n_el} elements ({len(body)//1024} KB)")
                time.sleep(1.5)
                return True
        except Exception as exc:
            print(f"  [warn]  {url} failed: {exc}")
            time.sleep(2.5)
    return False


def do_fetch(cache_dir):
    b = f"{BBOX[0]},{BBOX[1]},{BBOX[2]},{BBOX[3]}"
    ib = f"{INNER_BBOX[0]},{INNER_BBOX[1]},{INNER_BBOX[2]},{INNER_BBOX[3]}"
    queries = {
        "roads_major.json": f"""
[out:json][timeout:120];
(
  way["highway"~"^(motorway|trunk|primary|secondary|tertiary)$"]({b});
);
out geom;
""",
        "roads_inner.json": f"""
[out:json][timeout:120];
(
  way["highway"~"^(residential|unclassified|living_street)$"]({ib});
);
out geom;
""",
        "roads_towns.json": """
[out:json][timeout:120];
(
  way["highway"~"^(residential|unclassified)$"](52.362,4.615,52.400,4.662);
  way["highway"~"^(residential|unclassified)$"](52.425,4.800,52.460,4.855);
  way["highway"~"^(residential|unclassified)$"](52.290,4.840,52.325,4.890);
  way["highway"~"^(residential|unclassified)$"](52.350,5.190,52.390,5.245);
  way["highway"~"^(residential|unclassified)$"](52.490,4.935,52.522,4.985);
  way["highway"~"^(residential|unclassified)$"](52.288,4.665,52.320,4.715);
);
out geom;
""",
        "waterways.json": f"""
[out:json][timeout:120];
(
  way["waterway"~"^(river|canal|dock)$"]({b});
);
out geom;
""",
        "water_areas.json": f"""
[out:json][timeout:120];
(
  way["natural"="coastline"]({b});
  way["natural"="water"]({b});
  relation["natural"="water"]({b});
);
out geom;
""",
        "landuse.json": f"""
[out:json][timeout:120];
(
  way["leisure"~"^(park|nature_reserve)$"]({b});
  way["landuse"~"^(forest|farmland|meadow|residential|commercial|industrial|retail)$"]({b});
  way["aeroway"="runway"]({b});
);
out geom;
""",
    }
    ok_all = True
    for fname, q in queries.items():
        if not fetch_overpass(q, os.path.join(cache_dir, fname)):
            ok_all = False
    if not ok_all:
        print("ERROR: One or more Overpass queries failed.", file=sys.stderr)
        sys.exit(2)


# ==============================================================================
# Pure-Python Rasterization Helpers
# ==============================================================================
def idx(x, y):
    return y * MAP_W + x


def in_bounds(x, y):
    return 0 <= x < MAP_W and 0 <= y < MAP_H


def rdp_simplify(pts, eps=0.65):
    """Iterative Ramer-Douglas-Peucker simplification to eliminate sub-tile rounding jitter."""
    if len(pts) <= 2:
        return pts
    keep = [False] * len(pts)
    keep[0] = True
    keep[-1] = True
    stack = [(0, len(pts) - 1)]
    eps2 = eps * eps
    while stack:
        a, b = stack.pop()
        if b - a <= 1:
            continue
        ax, ay = pts[a]
        bx, by = pts[b]
        dx, dy = bx - ax, by - ay
        dlen2 = dx * dx + dy * dy
        max_d2 = -1.0
        max_i = -1
        for i in range(a + 1, b):
            px, py = pts[i]
            if dlen2 < 1e-12:
                d2 = (px - ax) * (px - ax) + (py - ay) * (py - ay)
            else:
                t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / dlen2))
                qx, qy = ax + t * dx, ay + t * dy
                d2 = (px - qx) * (px - qx) + (py - qy) * (py - qy)
            if d2 > max_d2:
                max_d2 = d2
                max_i = i
        if max_d2 > eps2 and max_i >= 0:
            keep[max_i] = True
            stack.append((a, max_i))
            stack.append((max_i, b))
    return [pts[i] for i in range(len(pts)) if keep[i]]


def rasterize_line_pts(x0, y0, x1, y1):
    """4-connected Bresenham-like orthogonal step path (yields (x, y) pairs)."""
    x0, y0, x1, y1 = int(round(x0)), int(round(y0)), int(round(x1)), int(round(y1))
    yield x0, y0
    dx = x1 - x0
    dy = y1 - y0
    sx = 1 if dx > 0 else -1
    sy = 1 if dy > 0 else -1
    adx = abs(dx)
    ady = abs(dy)
    x, y = x0, y0
    err = 0
    if adx == 0 and ady == 0:
        return
    if adx >= ady:
        for _ in range(adx):
            x += sx
            yield x, y
            err += ady
            if err * 2 >= adx:
                y += sy
                yield x, y
                err -= adx
    else:
        for _ in range(ady):
            y += sy
            yield x, y
            err += adx
            if err * 2 >= ady:
                x += sx
                yield x, y
                err -= ady


def fill_polygon(grid, val, pts_xy, only_if=None, min_area=1.0):
    """Scanline polygon fill in tile coords."""
    if len(pts_xy) < 3:
        return
    ys = [p[1] for p in pts_xy]
    xs = [p[0] for p in pts_xy]
    if (max(xs) - min(xs)) * (max(ys) - min(ys)) < min_area:
        return
    y_min = max(1, int(math.floor(min(ys))))
    y_max = min(MAP_H - 2, int(math.ceil(max(ys))))
    n = len(pts_xy)
    for y in range(y_min, y_max + 1):
        yc = y + 0.5
        inters = []
        j = n - 1
        for i in range(n):
            xi, yi = pts_xy[i]
            xj, yj = pts_xy[j]
            if (yi > yc) != (yj > yc):
                t = (yc - yi) / (yj - yi)
                inters.append(xi + t * (xj - xi))
            j = i
        inters.sort()
        for k in range(0, len(inters) - 1, 2):
            xa = max(1, int(math.ceil(inters[k] - 0.5)))
            xb = min(MAP_W - 2, int(math.floor(inters[k + 1] - 0.5)))
            if xb < xa:
                continue
            row = y * MAP_W
            for x in range(xa, xb + 1):
                cur = grid[row + x]
                if only_if is None or cur in only_if:
                    grid[row + x] = val


def draw_thick_polyline(grid, val, pts_xy, radius=0, only_if=None):
    for i in range(len(pts_xy) - 1):
        x0, y0 = pts_xy[i]
        x1, y1 = pts_xy[i + 1]
        for x, y in rasterize_line_pts(x0, y0, x1, y1):
            for oy in range(-radius, radius + 1):
                for ox in range(-radius, radius + 1):
                    if radius > 0 and ox * ox + oy * oy > radius * radius + 0.5:
                        continue
                    px, py = x + ox, y + oy
                    if 1 <= px < MAP_W - 1 and 1 <= py < MAP_H - 1:
                        ii = idx(px, py)
                        if only_if is None or grid[ii] in only_if:
                            grid[ii] = val


def extract_way_pts(elem):
    geom = elem.get("geometry")
    if not geom or len(geom) < 2:
        return None
    return [project_latlon(p["lat"], p["lon"]) for p in geom]


def fill_multipolygon(grid, val, rings, only_if=None, min_area=1.0):
    """Even-odd scanline fill across outer + inner rings in tile coords."""
    if not rings:
        return
    all_xs = [p[0] for r in rings for p in r]
    all_ys = [p[1] for r in rings for p in r]
    if (max(all_xs) - min(all_xs)) * (max(all_ys) - min(all_ys)) < min_area:
        return
    y_min = max(1, int(math.floor(min(all_ys))))
    y_max = min(MAP_H - 2, int(math.ceil(max(all_ys))))
    for y in range(y_min, y_max + 1):
        yc = y + 0.5
        inters = []
        for pts_xy in rings:
            n = len(pts_xy)
            if n < 3:
                continue
            j = n - 1
            for i in range(n):
                xi, yi = pts_xy[i]
                xj, yj = pts_xy[j]
                if (yi > yc) != (yj > yc):
                    t = (yc - yi) / (yj - yi)
                    inters.append(xi + t * (xj - xi))
                j = i
        inters.sort()
        row = y * MAP_W
        for k in range(0, len(inters) - 1, 2):
            xa = max(1, int(math.ceil(inters[k] - 0.5)))
            xb = min(MAP_W - 2, int(math.floor(inters[k + 1] - 0.5)))
            if xb < xa:
                continue
            for x in range(xa, xb + 1):
                cur = grid[row + x]
                if only_if is None or cur in only_if:
                    grid[row + x] = val


def _stitch_closed_rings(segs):
    """Stitch way segments sharing endpoints into closed rings; reject unclosed clipped rings."""
    rings = []
    used = [False] * len(segs)
    def key(pt):
        return (round(pt[0], 5), round(pt[1], 5))
    def close_pts(a, b):
        return abs(a[0] - b[0]) < 0.002 and abs(a[1] - b[1]) < 0.002
    for i in range(len(segs)):
        if used[i]:
            continue
        used[i] = True
        ring = list(segs[i])
        changed = True
        while changed and not close_pts(ring[0], ring[-1]):
            changed = False
            rk_end = key(ring[-1])
            rk_start = key(ring[0])
            for j in range(len(segs)):
                if used[j]:
                    continue
                s = segs[j]
                if key(s[0]) == rk_end:
                    ring.extend(s[1:])
                    used[j] = True
                    changed = True
                elif key(s[-1]) == rk_end:
                    ring.extend(reversed(s[:-1]))
                    used[j] = True
                    changed = True
                elif key(s[-1]) == rk_start:
                    ring = s[:-1] + ring
                    used[j] = True
                    changed = True
                elif key(s[0]) == rk_start:
                    ring = list(reversed(s[1:])) + ring
                    used[j] = True
                    changed = True
        if len(ring) >= 4 and close_pts(ring[0], ring[-1]):
            rings.append([project_latlon(p[0], p[1]) for p in ring])
    return rings


def extract_relation_rings(elem):
    """Extract closed outer and inner rings separately so inner islands stay dry."""
    members = elem.get("members", [])
    outer_segs = []
    inner_segs = []
    for m in members:
        if m.get("type") != "way":
            continue
        g = m.get("geometry")
        if not g or len(g) < 2:
            continue
        role = m.get("role", "outer")
        seg = [(p["lat"], p["lon"]) for p in g]
        if role == "inner":
            inner_segs.append(seg)
        elif role in ("outer", ""):
            outer_segs.append(seg)
    return _stitch_closed_rings(outer_segs) + _stitch_closed_rings(inner_segs)


def load_json(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f).get("elements", [])


def write_png_rgb(path, w, h, rgb_bytes):
    def chunk(ctype, data):
        c = ctype + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xFFFFFFFF)
    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)
        raw.extend(rgb_bytes[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def district_style_at(lat, lon):
    dx = (lon - LON0) * KM_PER_DEG_LON
    dy = (lat - LAT0) * KM_PER_DEG_LAT  # +north
    r = math.hypot(dx, dy)
    # Zaanse Schans / Zaanstreek timber
    if 52.455 <= lat <= 52.495 and 4.790 <= lon <= 4.845:
        return ARCH_ZAAN_TIMBER
    if 52.480 <= lat <= 52.525 and 5.025 <= lon <= 5.120:
        return ARCH_ZAAN_TIMBER  # Edam-Volendam
    # Historic Amsterdam Centrum / Grachtengordel / Jordaan
    if 52.357 <= lat <= 52.382 and 4.875 <= lon <= 4.913:
        return ARCH_CANAL_HOUSE
    # Historic Haarlem center
    if 52.374 <= lat <= 52.389 and 4.626 <= lon <= 4.649:
        return ARCH_CANAL_HOUSE
    # Historic Zaandam core
    if 52.435 <= lat <= 52.448 and 4.820 <= lon <= 4.838:
        return ARCH_CANAL_HOUSE
    # Zuidas, Sloterdijk, Overhoeks, ArenA/Bijlmer, Oostelijk Havengebied, Houthavens, Almere Centrum
    if 52.330 <= lat <= 52.345 and 4.860 <= lon <= 4.892:
        return ARCH_ZUIDAS_MODERN  # Zuidas
    if 52.383 <= lat <= 52.393 and 4.832 <= lon <= 4.855:
        return ARCH_ZUIDAS_MODERN  # Sloterdijk
    if 52.382 <= lat <= 52.390 and 4.895 <= lon <= 4.914:
        return ARCH_ZUIDAS_MODERN  # Overhoeks
    if 52.371 <= lat <= 52.381 and 4.922 <= lon <= 4.955:
        return ARCH_ZUIDAS_MODERN  # Oostelijk Havengebied
    if 52.390 <= lat <= 52.398 and 4.878 <= lon <= 4.896:
        return ARCH_ZUIDAS_MODERN  # Houthavens
    if 52.307 <= lat <= 52.323 and 4.930 <= lon <= 4.960:
        return ARCH_ZUIDAS_MODERN  # ArenA / Bijlmer
    if 52.338 <= lat <= 52.352 and 4.908 <= lon <= 4.928:
        return ARCH_ZUIDAS_MODERN  # Amstel Business Park
    if 52.365 <= lat <= 52.376 and 5.205 <= lon <= 5.228:
        return ARCH_ZUIDAS_MODERN  # Almere Centrum
    # Amsterdam School: De Pijp, Oud-West, Spaarndammerbuurt, Rivierenbuurt, Indische Buurt
    if 52.385 <= lat <= 52.392 and 4.868 <= lon <= 4.882:
        return ARCH_AMSTERDAM_SCH  # Spaarndammerbuurt
    if 52.346 <= lat <= 52.358 and 4.882 <= lon <= 4.910:
        return ARCH_AMSTERDAM_SCH  # De Pijp
    if 52.358 <= lat <= 52.372 and 4.854 <= lon <= 4.877:
        return ARCH_AMSTERDAM_SCH  # Oud-West
    if 52.340 <= lat <= 52.350 and 4.890 <= lon <= 4.912:
        return ARCH_AMSTERDAM_SCH  # Rivierenbuurt
    if 52.358 <= lat <= 52.370 and 4.926 <= lon <= 4.950:
        return ARCH_AMSTERDAM_SCH  # Indische Buurt
    # 19th-century Dutch Townhouses: Oud-Zuid, Plantage, Watergraafsmeer, Haarlem ring
    if 52.346 <= lat <= 52.360 and 4.864 <= lon <= 4.885:
        return ARCH_DUTCH_TOWN
    if 52.364 <= lat <= 52.373 and 4.906 <= lon <= 4.922:
        return ARCH_DUTCH_TOWN
    if 52.346 <= lat <= 52.359 and 4.922 <= lon <= 4.952:
        return ARCH_DUTCH_TOWN
    if 52.365 <= lat <= 52.398 and 4.612 <= lon <= 4.662:
        return ARCH_DUTCH_TOWN
    if r < 2.2:
        return ARCH_CANAL_HOUSE
    if r < 4.0:
        return ARCH_AMSTERDAM_SCH
    return ARCH_DUTCH_SUBURB


def tile_to_latlon(x, y):
    dx_km = x - MAP_W * 0.5
    dy_km = y - MAP_H * 0.5
    r_t = math.hypot(dx_km, dy_km)
    if r_t < 1e-6:
        return LAT0, LON0
    r_km = R_C * math.sinh(r_t / (S_INNER * R_C))
    s = r_km / r_t
    lon = LON0 + (dx_km * s) / KM_PER_DEG_LON
    lat = LAT0 - (dy_km * s) / KM_PER_DEG_LAT
    return lat, lon


def is_water(t):
    return t in (T_SEA, T_RIVER, T_CANAL)


def is_inner_canal_zone(lat, lon):
    """Historic Amsterdam inner city south of Het IJ and west of Oosterdok."""
    if not (52.350 <= lat <= 52.3775 and 4.868 <= lon <= 4.920):
        return False
    # Keep Oosterdok basin as wide harbor
    if lat >= 52.3715 and lon >= 4.9045:
        return False
    return True


def is_city_center_ll(lat, lon):
    """Geographic Amsterdam city center (Dam, Grachtengordel, Jordaan, Centraal, Plantage, Museumplein, De Pijp)."""
    return 52.350 <= lat <= 52.382 and 4.868 <= lon <= 4.922


def do_build(cache_dir, out_path):
    print("Loading cached OSM data...")
    roads_major = load_json(os.path.join(cache_dir, "roads_major.json"))
    roads_inner = load_json(os.path.join(cache_dir, "roads_inner.json"))
    roads_towns = load_json(os.path.join(cache_dir, "roads_towns.json"))
    waterways = load_json(os.path.join(cache_dir, "waterways.json"))
    water_areas = load_json(os.path.join(cache_dir, "water_areas.json"))
    landuse = load_json(os.path.join(cache_dir, "landuse.json"))

    height = bytearray([1] * N_TILES)
    terrain = bytearray([T_GRASS] * N_TILES)
    land_class = bytearray([0] * N_TILES)  # 0=none, 1=farmland, 2=park/forest, 3=residential, 4=commercial, 5=industrial, 6=retail
    road_bits = bytearray([0] * N_TILES)
    road_tier = bytearray([0] * N_TILES)   # 0=none, 1=local, 2=tertiary, 3=secondary, 4=primary, 5=trunk/motorway
    arch_style = bytearray([0] * N_TILES)
    arch_facing = bytearray([0] * N_TILES)
    building_hint = bytearray([0] * N_TILES)

    # 1. Landuse & parks
    print("Rasterizing landuse & parks...")
    lu_priority = {
        "farmland": 1, "meadow": 1,
        "forest": 2, "park": 2, "nature_reserve": 2,
        "residential": 3, "commercial": 4, "industrial": 5, "retail": 6,
    }
    for el in landuse:
        tags = el.get("tags", {})
        if tags.get("aeroway") == "runway":
            continue
        pts = extract_way_pts(el)
        if not pts or len(pts) < 3:
            continue
        lv = tags.get("landuse") or tags.get("leisure")
        code = lu_priority.get(lv, 0)
        if code == 0:
            continue
        if code == 1:
            fill_polygon(terrain, T_FIELDS, pts, only_if={T_GRASS}, min_area=4.0)
            fill_polygon(land_class, 1, pts, min_area=4.0)
        elif code == 2:
            fill_polygon(terrain, T_TREES, pts, min_area=2.0)
            fill_polygon(land_class, 2, pts, min_area=2.0)
        else:
            fill_polygon(land_class, code, pts, only_if={0, 1}, min_area=2.0)

    # 2. Water bodies (lakes, Markermeer, IJmeer, North Sea)
    print("Rasterizing water areas & coastline...")
    wide_harbor_names = {
        "ij", "het ij", "binnen-ij", "buiten-ij", "afgesloten ij",
        "oosterdok", "westerdok", "open havenfront", "ijhaven", "dijksgracht",
        "noordzeekanaal", "sloterplas", "nieuwe meer", "gaasperplas",
    }
    coast_mask = bytearray([0] * N_TILES)
    for el in water_areas:
        tags = el.get("tags", {})
        nat = tags.get("natural")
        if nat == "coastline":
            pts = extract_way_pts(el)
            if pts:
                draw_thick_polyline(coast_mask, 1, pts, radius=0)
            continue
        if nat == "water":
            water_type = tags.get("water", "")
            wname = tags.get("name", "").strip().lower()
            is_wide_harbor = wname in wide_harbor_names
            tval = T_CANAL if water_type == "canal" else T_RIVER
            if el.get("type") == "way":
                g = el.get("geometry")
                if g and len(g) >= 4:
                    # Only fill closed water polygons (never draw chords across unclosed clipped ways!)
                    if abs(g[0]["lat"] - g[-1]["lat"]) < 0.0015 and abs(g[0]["lon"] - g[-1]["lon"]) < 0.0015:
                        c_lat = 0.5 * (min(p["lat"] for p in g) + max(p["lat"] for p in g))
                        c_lon = 0.5 * (min(p["lon"] for p in g) + max(p["lon"] for p in g))
                        if is_inner_canal_zone(c_lat, c_lon) and not is_wide_harbor:
                            continue
                        pts = [project_latlon(p["lat"], p["lon"]) for p in g]
                        # Narrow urban canals are drawn crisply from waterways.json (avoids flooding Dam/Rokin!)
                        if water_type != "canal" or len(g) >= 18 or is_wide_harbor:
                            fill_polygon(terrain, tval, pts, min_area=3.0)
            elif el.get("type") == "relation":
                rings = extract_relation_rings(el)
                if not rings:
                    continue
                if not is_wide_harbor:
                    all_g = [p for m in el.get("members", []) if m.get("geometry") for p in m["geometry"]]
                    if all_g:
                        c_lat = 0.5 * (min(p["lat"] for p in all_g) + max(p["lat"] for p in all_g))
                        c_lon = 0.5 * (min(p["lon"] for p in all_g) + max(p["lon"] for p in all_g))
                        if is_inner_canal_zone(c_lat, c_lon):
                            continue
                fill_multipolygon(terrain, tval, rings, min_area=4.0)

    # Flood-fill North Sea from western border stopped by coastline polyline (fill west corners cleanly!)
    q = collections.deque()
    visited = bytearray([0] * N_TILES)
    for y in range(1, MAP_H - 1):
        ii = idx(1, y)
        if not coast_mask[ii]:
            visited[ii] = 1
            q.append((1, y))
    while q:
        cx, cy = q.popleft()
        terrain[idx(cx, cy)] = T_SEA
        height[idx(cx, cy)] = 0
        lat_c, lon_c = tile_to_latlon(cx, cy)
        if lon_c > 4.62:
            continue
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = cx + dx, cy + dy
            if 1 <= nx < MAP_W - 1 and 1 <= ny < MAP_H - 1:
                ni = idx(nx, ny)
                if not visited[ni] and not coast_mask[ni]:
                    visited[ni] = 1
                    q.append((nx, ny))

    # Promote IJmeer / Markermeer eastern water region to Sea (height 0)
    ij_seed_x, ij_seed_y = project_tile(52.395, 5.090)
    if in_bounds(ij_seed_x, ij_seed_y):
        q = collections.deque()
        vis2 = bytearray([0] * N_TILES)
        for sx, sy in [project_tile(52.395, 5.090), project_tile(52.430, 5.140), project_tile(52.340, 5.090), project_tile(52.480, 5.130)]:
            if in_bounds(sx, sy):
                vis2[idx(sx, sy)] = 1
                q.append((sx, sy))
        while q:
            cx, cy = q.popleft()
            lat_c, lon_c = tile_to_latlon(cx, cy)
            if lon_c < 4.98:
                continue
            ii = idx(cx, cy)
            if terrain[ii] in (T_RIVER, T_CANAL, T_SEA):
                terrain[ii] = T_SEA
                height[ii] = 0
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = cx + dx, cy + dy
                if 1 <= nx < MAP_W - 1 and 1 <= ny < MAP_H - 1:
                    ni = idx(nx, ny)
                    if not vis2[ni] and terrain[ni] in (T_RIVER, T_CANAL, T_SEA):
                        vis2[ni] = 1
                        q.append((nx, ny))

    # Clean up far-east Markermeer & far-west North Sea corners beyond OSM bbox curvature
    for y in range(1, MAP_H - 1):
        for x in range(1, MAP_W - 1):
            ii = idx(x, y)
            lat_c, lon_c = tile_to_latlon(x, y)
            if lon_c < BBOX[1] and lat_c < 52.53:
                terrain[ii] = T_SEA
                height[ii] = 0
            elif lon_c > 5.08 and lat_c > 52.36 and terrain[ii] == T_GRASS and land_class[ii] == 0:
                if lat_c > 52.42 or lon_c > 5.255:
                    terrain[ii] = T_SEA
                    height[ii] = 0

    # 3. Waterways (rivers, canals, docks) — use true curved OSM paths without straight-line overlays!
    print("Rasterizing rivers & canals...")
    major_rivers = {"het ij", "noordzeekanaal", "amstel", "zaan", "spaarne", "vecht", "ringvaart", "buiten-ij", "binnen-ij", "afgesloten ij"}
    core_canals = {
        "singel", "herengracht", "keizersgracht", "prinsengracht", "singelgracht",
        "brouwersgracht", "kloveniersburgwal", "amstelkanaal", "kostverlorenvaart",
        "oudeschans", "boerenwetering", "lijnbaansgracht", "bloemgracht",
        "egelantiersgracht", "lauriergracht", "passeerdersgracht", "leidsegracht",
        "spiegelgracht", "reguliersgracht", "groenburgwal", "zwanenburgwal",
        "nieuwe herengracht", "nieuwe keizersgracht", "nieuwe prinsengracht",
        "schinkel", "oudezijds voorburgwal", "oudezijds achterburgwal", "korte prinsengracht", "damrak",
    }
    for el in waterways:
        tags = el.get("tags", {})
        ww = tags.get("waterway", "")
        name = tags.get("name", "").lower()
        pts = extract_way_pts(el)
        if not pts:
            continue
        mid_pt = el["geometry"][len(el["geometry"]) // 2]
        mid_lat, mid_lon = mid_pt["lat"], mid_pt["lon"]
        if ww == "river" or any(mr == name or mr in name for mr in major_rivers):
            is_wide_ij = any(k in name for k in ("het ij", "noordzeekanaal", "buiten-ij", "binnen-ij"))
            rad = 1 if (is_wide_ij and not is_inner_canal_zone(mid_lat, mid_lon)) else 0
            draw_thick_polyline(terrain, T_RIVER, pts, radius=rad, only_if={T_GRASS, T_TREES, T_FIELDS, T_CANAL})
            # Give inner Amstel around Magere Brug a crisp 2-tile river ribbon (never > 2 tiles wide)
            if "amstel" in name and 52.359 <= mid_lat <= 52.368 and 4.896 <= mid_lon <= 4.910:
                pts_e = [(p[0] + 1.0, p[1]) for p in pts]
                draw_thick_polyline(terrain, T_RIVER, pts_e, radius=0, only_if={T_GRASS, T_TREES, T_FIELDS, T_CANAL})
        elif ww in ("canal", "dock"):
            if any(cc in name for cc in core_canals):
                draw_thick_polyline(terrain, T_CANAL, pts, radius=0, only_if={T_GRASS, T_TREES, T_FIELDS})
            else:
                if not (52.362 <= mid_lat <= 52.378 and 4.880 <= mid_lon <= 4.906):
                    draw_thick_polyline(terrain, T_CANAL, pts, radius=0, only_if={T_GRASS, T_TREES, T_FIELDS})

    # Hard <= 2 tiles width enforcement inside historic inner-city canal zone (before roads & bridges)
    inner_zone = bytearray(N_TILES)
    for y in range(2, MAP_H - 2):
        for x in range(2, MAP_W - 2):
            lat_c, lon_c = tile_to_latlon(x, y)
            if is_inner_canal_zone(lat_c, lon_c):
                inner_zone[idx(x, y)] = 1

    def water_min_span(x, y):
        hr = 1
        xx = x - 1
        while xx >= 1 and is_water(terrain[idx(xx, y)]):
            hr += 1; xx -= 1
        xx = x + 1
        while xx < MAP_W - 1 and is_water(terrain[idx(xx, y)]):
            hr += 1; xx += 1
        vr = 1
        yy = y - 1
        while yy >= 1 and is_water(terrain[idx(x, yy)]):
            vr += 1; yy -= 1
        yy = y + 1
        while yy < MAP_H - 1 and is_water(terrain[idx(x, yy)]):
            vr += 1; yy += 1
        return min(hr, vr)

    def is_simple_water_point(x, y):
        # Count 8-connected components of water in the 8 neighbors around (x, y)
        nbrs = []
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if dx == 0 and dy == 0:
                    continue
                if is_water(terrain[idx(x + dx, y + dy)]):
                    nbrs.append((dx, dy))
        if len(nbrs) <= 1:
            return True
        nset = set(nbrs)
        seen = set()
        comps = 0
        for start in nbrs:
            if start in seen:
                continue
            comps += 1
            if comps > 1:
                return False
            st = [start]
            seen.add(start)
            while st:
                cx, cy = st.pop()
                for ox in (-1, 0, 1):
                    for oy in (-1, 0, 1):
                        if ox == 0 and oy == 0:
                            continue
                        np = (cx + ox, cy + oy)
                        if np in nset and np not in seen:
                            seen.add(np)
                            st.append(np)
        return True

    def can_remove_without_isolating_4nbr(x, y):
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if is_water(terrain[idx(nx, ny)]):
                w4 = sum(1 for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1))
                         if (nx + ax, ny + ay) != (x, y) and is_water(terrain[idx(nx + ax, ny + ay)]))
                if w4 == 0:
                    return False
        return True

    print("Enforcing <= 2 tile max canal width in inner city...")
    inner_water_set = {
        (x, y)
        for y in range(2, MAP_H - 2)
        for x in range(2, MAP_W - 2)
        if inner_zone[idx(x, y)] and is_water(terrain[idx(x, y)])
    }
    for _pass in range(40):
        over_wide = set()
        spans = {}
        for x, y in inner_water_set:
            if not is_water(terrain[idx(x, y)]):
                continue
            ms = water_min_span(x, y)
            if ms > 2:
                over_wide.add((x, y))
                spans[(x, y)] = ms
        if not over_wide:
            break
        # Collect boundary water tiles in inner zone that are over-wide or adjacent to over-wide tiles
        cands = []
        for x, y in inner_water_set:
            if not is_water(terrain[idx(x, y)]):
                continue
            w4 = sum(1 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if is_water(terrain[idx(x + dx, y + dy)]))
            if w4 >= 4:
                continue
            adj_over = ((x, y) in over_wide) or any((x + dx, y + dy) in over_wide for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if not adj_over:
                continue
            cands.append((w4, -spans.get((x, y), 2), x, y))
        cands.sort()
        removed = 0
        for _, _, x, y in cands:
            if not is_water(terrain[idx(x, y)]):
                continue
            if water_min_span(x, y) <= 2 and not any(
                inner_zone[idx(x + dx, y + dy)] and is_water(terrain[idx(x + dx, y + dy)]) and water_min_span(x + dx, y + dy) > 2
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
            ):
                continue
            if is_simple_water_point(x, y):
                terrain[idx(x, y)] = T_GRASS
                inner_water_set.discard((x, y))
                removed += 1
        if removed == 0:
            # Fallback: peel highest-span boundary tile without isolating a 4-neighbor
            cands_fb = sorted(cands, key=lambda c: (c[1], c[0]))
            for _, _, x, y in cands_fb:
                if is_water(terrain[idx(x, y)]) and can_remove_without_isolating_4nbr(x, y):
                    terrain[idx(x, y)] = T_GRASS
                    inner_water_set.discard((x, y))
                    removed += 1
                    break
        if removed == 0:
            break
    rem_over = sum(
        1 for x, y in inner_water_set
        if is_water(terrain[idx(x, y)]) and water_min_span(x, y) > 2
    )
    print(f"  inner-city over-wide tiles remaining after thinning: {rem_over}")

    # Make sure coastal sand/dune height=2..3 around Zandvoort / Kennemerduinen (never touching roads later)
    for y in range(2, MAP_H - 2):
        for x in range(2, MAP_W - 2):
            ii = idx(x, y)
            if terrain[ii] == T_SEA:
                continue
            lat_c, lon_c = tile_to_latlon(x, y)
            if 52.320 <= lat_c <= 52.440 and 4.535 <= lon_c <= 4.602 and terrain[ii] in (T_GRASS, T_TREES):
                # Dunes strip
                d = (lon_c - 4.535) / 0.067
                if 0.15 < d < 0.72:
                    height[ii] = 2

    # Ensure Schiphol Airport reserve stays completely flat, clear grass!
    sr_x0, sr_y1 = project_tile(SCHIPHOL_RESERVE_BBOX[0], SCHIPHOL_RESERVE_BBOX[1])
    sr_x1, sr_y0 = project_tile(SCHIPHOL_RESERVE_BBOX[2], SCHIPHOL_RESERVE_BBOX[3])
    sr_x0, sr_x1 = max(2, min(sr_x0, sr_x1)), min(MAP_W - 3, max(sr_x0, sr_x1))
    sr_y0, sr_y1 = max(2, min(sr_y0, sr_y1)), min(MAP_H - 3, max(sr_y0, sr_y1))
    for y in range(sr_y0, sr_y1 + 1):
        for x in range(sr_x0, sr_x1 + 1):
            ii = idx(x, y)
            terrain[ii] = T_RESERVE
            height[ii] = 1
            land_class[ii] = 0

    def in_schiphol(x, y):
        return (sr_x0 + 1) <= x <= (sr_x1 - 1) and (sr_y0 + 1) <= y <= (sr_y1 - 1)

    # 4. Rasterize real OSM road network into clean 4-connected RoadBits + detect water crossings for bridges
    print("Rasterizing real OSM road network...")
    city_center_mask = bytearray(N_TILES)
    for y in range(2, MAP_H - 2):
        row = y * MAP_W
        for x in range(2, MAP_W - 2):
            lat_c, lon_c = tile_to_latlon(x, y)
            if is_city_center_ll(lat_c, lon_c):
                city_center_mask[row + x] = 1
    road_brick = bytearray(N_TILES)
    road_asphalt = bytearray(N_TILES)

    tier_map = {
        "motorway": 5, "trunk": 5,
        "primary": 4, "secondary": 3, "tertiary": 2,
        "residential": 1, "unclassified": 1, "living_street": 1,
    }

    def add_road_edge(x0, y0, x1, y1, tier, is_brick=False, is_major_asphalt=False):
        if not (2 <= x0 < MAP_W - 2 and 2 <= y0 < MAP_H - 2 and 2 <= x1 < MAP_W - 2 and 2 <= y1 < MAP_H - 2):
            return
        if is_water(terrain[idx(x0, y0)]) or is_water(terrain[idx(x1, y1)]):
            return
        if in_schiphol(x0, y0) or in_schiphol(x1, y1):
            return
        dx, dy = x1 - x0, y1 - y0
        if dx == 1 and dy == 0:
            b0, b1 = RB_SW, RB_NE
        elif dx == -1 and dy == 0:
            b0, b1 = RB_NE, RB_SW
        elif dx == 0 and dy == 1:
            b0, b1 = RB_SE, RB_NW
        elif dx == 0 and dy == -1:
            b0, b1 = RB_NW, RB_SE
        else:
            return
        i0, i1 = idx(x0, y0), idx(x1, y1)
        road_bits[i0] |= b0
        road_bits[i1] |= b1
        if tier > road_tier[i0]:
            road_tier[i0] = tier
        if tier > road_tier[i1]:
            road_tier[i1] = tier
        if is_brick:
            road_brick[i0] = 1
            road_brick[i1] = 1
        if is_major_asphalt:
            road_asphalt[i0] = 1
            road_asphalt[i1] = 1
        height[i0] = 1
        height[i1] = 1

    # Track candidate bridge spans crossed by road polylines: (bx0,by0,bx1,by1,axis) -> (is_osm_bridge, tier, is_brick)
    bridge_candidates = {}

    def process_road_elements(elems, allow_local=False):
        for el in elems:
            tags = el.get("tags", {})
            hw = tags.get("highway", "")
            tier = tier_map.get(hw, 0)
            if tier == 0:
                continue
            if tier == 1 and not allow_local:
                continue
            pts = extract_way_pts(el)
            if not pts or len(pts) < 2:
                continue
            # Tight simplification preserves authentic curved canal quays while avoiding sub-tile jitter
            pts = rdp_simplify(pts, 0.35)
            if len(pts) < 2:
                continue
            # Classify real OSM surface (classic Dutch red klinkers vs asphalt)
            surf = tags.get("surface", "").strip().lower()
            is_explicit_brick = surf in ("paving_stones", "sett", "cobblestone", "bricks", "unhewn_cobblestone", "concrete:tiles")
            is_explicit_asphalt = (surf == "asphalt")
            mid_ll = el["geometry"][len(el["geometry"]) // 2]
            in_historic_core = (
                (52.350 <= mid_ll["lat"] <= 52.384 and 4.862 <= mid_ll["lon"] <= 4.928) or
                (52.374 <= mid_ll["lat"] <= 52.389 and 4.626 <= mid_ll["lon"] <= 4.649)
            )
            way_is_brick = is_explicit_brick or (surf == "" and hw in ("residential", "living_street", "unclassified") and in_historic_core)
            way_is_major_asphalt = is_explicit_asphalt and tier >= 2
            is_osm_bridge = tags.get("bridge") in ("yes", "viaduct", "movable", "cantilever")

            # Build continuous orthogonal path
            path = []
            for i in range(len(pts) - 1):
                seg = list(rasterize_line_pts(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1]))
                if path and seg[0] == path[-1]:
                    path.extend(seg[1:])
                else:
                    path.extend(seg)
            if len(path) < 2:
                continue

            # Deduplicate parallel oneway dual-carriageway OSM lanes (preserves one-way canal streets!)
            if tier >= 2 and tags.get("oneway") in ("yes", "1", "-1") and len(path) >= 3:
                near_major = 0
                for px, py in path:
                    if not (2 <= px < MAP_W - 2 and 2 <= py < MAP_H - 2):
                        near_major += 1
                        continue
                    found_maj = False
                    for oy in range(-1, 2):
                        for ox in range(-1, 2):
                            if road_tier[idx(px + ox, py + oy)] >= 2:
                                found_maj = True
                                break
                        if found_maj:
                            break
                    if found_maj:
                        near_major += 1
                if near_major >= len(path) * 0.65:
                    continue

            # Preserve 100% of real inner-city OSM streets (skip only direct >=85% overlapping duplicates)
            if tier == 1:
                touches_cc = any(2 <= px < MAP_W - 2 and 2 <= py < MAP_H - 2 and city_center_mask[idx(px, py)] for px, py in path)
                if touches_cc:
                    overlap = sum(
                        1 for px, py in path
                        if not (2 <= px < MAP_W - 2 and 2 <= py < MAP_H - 2) or road_tier[idx(px, py)] >= 1
                    )
                    if overlap >= len(path) * 0.85:
                        continue
                else:
                    crowded = 0
                    for px, py in path:
                        if not (2 <= px < MAP_W - 2 and 2 <= py < MAP_H - 2):
                            crowded += 1
                            continue
                        found_adj = False
                        for oy in range(-1, 2):
                            for ox in range(-1, 2):
                                if ox == 0 and oy == 0:
                                    continue
                                if road_tier[idx(px + ox, py + oy)] >= 1:
                                    found_adj = True
                                    break
                            if found_adj:
                                break
                        if found_adj:
                            crowded += 1
                    if crowded > len(path) * 0.65:
                        continue

            # Walk path: add dry road segments, capture straight water crossings as real bridges!
            i = 0
            while i < len(path) - 1:
                x0, y0 = path[i]
                x1, y1 = path[i + 1]
                if not (2 <= x0 < MAP_W - 2 and 2 <= y0 < MAP_H - 2 and 2 <= x1 < MAP_W - 2 and 2 <= y1 < MAP_H - 2):
                    i += 1
                    continue
                if not is_water(terrain[idx(x0, y0)]) and not is_water(terrain[idx(x1, y1)]):
                    add_road_edge(x0, y0, x1, y1, tier, way_is_brick, way_is_major_asphalt)
                    i += 1
                    continue
                # Entered water from dry tile (x0, y0)
                allow_inner_bridge = (tier >= 1 and inner_zone[idx(x0, y0)])
                if not is_water(terrain[idx(x0, y0)]) and is_water(terrain[idx(x1, y1)]) and (tier >= 2 or allow_inner_bridge):
                    dx, dy = x1 - x0, y1 - y0
                    if abs(dx) + abs(dy) == 1:
                        axis = 0 if dx != 0 else 1
                        max_span = 3 if tier == 1 else (22 if tier >= 4 else 12)
                        wx, wy = x1, y1
                        span = 0
                        ok = False
                        while span < max_span:
                            wx += dx
                            wy += dy
                            span += 1
                            if not (2 <= wx < MAP_W - 2 and 2 <= wy < MAP_H - 2):
                                break
                            if not is_water(terrain[idx(wx, wy)]) and not in_schiphol(wx, wy):
                                ok = True
                                break
                            if terrain[idx(wx, wy)] == T_SEA:
                                break
                        if ok:
                            bx0, by0, bx1, by1 = x0, y0, wx, wy
                            if (bx1, by1) < (bx0, by0):
                                bx0, by0, bx1, by1 = bx1, by1, bx0, by0
                            key = (bx0, by0, bx1, by1, axis)
                            cand_val = (1 if is_osm_bridge else 0, tier, 1 if way_is_brick else 0)
                            prev_val = bridge_candidates.get(key)
                            if prev_val is None or cand_val[:2] > prev_val[:2]:
                                bridge_candidates[key] = cand_val
                i += 1

    process_road_elements(roads_major, allow_local=False)
    process_road_elements(roads_inner, allow_local=True)
    process_road_elements(roads_towns, allow_local=True)

    # Resolve non-overlapping valid road bridges (including Magere Brug!)
    bridges = []
    used_bridge_tiles = set()
    used_ramp_tiles = set()
    ramp_axis = {}
    mb_reserved_approaches = set()

    # Add Magere Brug explicitly across the Amstel at (52.3636, 4.9024)
    mb_x, mb_y = project_tile(*MAGERE_BRUG_LATLON)
    # Scan east-west from mb_x, mb_y to find nearest dry banks flanking Amstel water
    if in_bounds(mb_x, mb_y):
        # Move onto water if slightly off
        best_w = None
        for rad in range(0, 10):
            for dy in range(-rad, rad + 1):
                for dx in range(-rad, rad + 1):
                    px, py = mb_x + dx, mb_y + dy
                    if 4 <= px < MAP_W - 4 and 4 <= py < MAP_H - 4 and terrain[idx(px, py)] in (T_RIVER, T_CANAL):
                        best_w = (px, py)
                        break
                if best_w:
                    break
            if best_w:
                break
        if best_w:
            wx, wy = best_w
            lx = wx
            while lx > 3 and terrain[idx(lx, wy)] in (T_RIVER, T_CANAL):
                lx -= 1
            rx = wx
            while rx < MAP_W - 4 and terrain[idx(rx, wy)] in (T_RIVER, T_CANAL):
                rx += 1
            if 1 <= rx - lx - 1 <= 16 and not is_water(terrain[idx(lx, wy)]) and not is_water(terrain[idx(rx, wy)]):
                bridges.append((lx, wy, rx, wy, 0, 1))  # style 1 = Magere Brug!
                used_ramp_tiles.add((lx, wy))
                used_ramp_tiles.add((rx, wy))
                ramp_axis[(lx, wy)] = 0
                ramp_axis[(rx, wy)] = 0
                for x in range(lx + 1, rx):
                    used_bridge_tiles.add((x, wy))
                height[idx(lx, wy)] = 1
                height[idx(rx, wy)] = 1
                road_tier[idx(lx, wy)] = max(road_tier[idx(lx, wy)], 3)
                road_tier[idx(rx, wy)] = max(road_tier[idx(rx, wy)], 3)
                road_bits[idx(lx, wy)] |= RB_SW
                road_bits[idx(rx, wy)] |= RB_NE
                if not is_water(terrain[idx(lx - 1, wy)]) and not in_schiphol(lx - 1, wy):
                    add_road_edge(lx - 1, wy, lx, wy, 3)
                    mb_reserved_approaches.add((lx - 1, wy))
                if not is_water(terrain[idx(rx + 1, wy)]) and not in_schiphol(rx + 1, wy):
                    add_road_edge(rx, wy, rx + 1, wy, 3)
                    mb_reserved_approaches.add((rx + 1, wy))

    # Sort remaining bridges: arterials first, then real OSM inner-city bridges, then inner-city crossings
    def _bridge_sort_key(kv):
        (bx0, by0, bx1, by1, _), (is_osm_br, tier, _) = kv
        span_len = abs(bx1 - bx0) + abs(by1 - by0) - 1
        is_in = 1 if (inner_zone[idx(bx0, by0)] or inner_zone[idx(bx1, by1)]) else 0
        return (-(1 if tier >= 4 else 0), -(1 if (is_osm_br and is_in) else 0), -is_in, -is_osm_br, -tier, span_len)

    sorted_cands = sorted(bridge_candidates.items(), key=_bridge_sort_key)
    for (bx0, by0, bx1, by1, axis), (is_osm_br, tier, br_is_brick) in sorted_cands:
        span_len = abs(bx1 - bx0) + abs(by1 - by0) - 1
        if span_len < 1 or span_len > 22:
            continue
        if (bx0, by0) in used_ramp_tiles or (bx1, by1) in used_ramp_tiles:
            continue
        if (bx0, by0) in mb_reserved_approaches or (bx1, by1) in mb_reserved_approaches:
            continue
        if (bx0, by0) in used_bridge_tiles or (bx1, by1) in used_bridge_tiles:
            continue
        dx = 1 if bx1 > bx0 else (-1 if bx1 < bx0 else 0)
        dy = 1 if by1 > by0 else (-1 if by1 < by0 else 0)
        ax0, ay0 = bx0 - dx, by0 - dy
        ax1, ay1 = bx1 + dx, by1 + dy
        if not (2 <= ax0 < MAP_W - 2 and 2 <= ay0 < MAP_H - 2 and 2 <= ax1 < MAP_W - 2 and 2 <= ay1 < MAP_H - 2):
            continue
        if is_water(terrain[idx(ax0, ay0)]) or is_water(terrain[idx(ax1, ay1)]):
            continue
        if in_schiphol(ax0, ay0) or in_schiphol(ax1, ay1):
            continue
        if (ax0, ay0) in used_ramp_tiles or (ax0, ay0) in used_bridge_tiles:
            continue
        if (ax1, ay1) in used_ramp_tiles or (ax1, ay1) in used_bridge_tiles:
            continue
        # Ensure middle tiles are pure water and unused
        mid_ok = True
        mid_pts = []
        cx, cy = bx0 + dx, by0 + dy
        while (cx, cy) != (bx1, by1):
            if (cx, cy) in used_bridge_tiles or (cx, cy) in used_ramp_tiles:
                mid_ok = False
                break
            if terrain[idx(cx, cy)] not in (T_RIVER, T_CANAL):
                mid_ok = False
                break
            mid_pts.append((cx, cy))
            cx += dx
            cy += dy
        if not mid_ok:
            continue
        # Reject bridges too close to Magere Brug so it stands out cleanly
        if bridges and bridges[0][5] == 1:
            mbx, mby = (bridges[0][0] + bridges[0][2]) // 2, bridges[0][1]
            if abs((bx0 + bx1) // 2 - mbx) + abs((by0 + by1) // 2 - mby) < 4:
                continue
        is_in = inner_zone[idx(bx0, by0)] or inner_zone[idx(bx1, by1)]
        if is_in:
            min_gap = 6 if (is_osm_br or tier >= 2) else 10
        else:
            min_gap = 10 if tier >= 4 else 16
        near_dup = False
        for px0, py0, px1, py1, pa, _ in bridges:
            if pa == axis and abs((bx0 + bx1) // 2 - (px0 + px1) // 2) + abs((by0 + by1) // 2 - (py0 + py1) // 2) < min_gap:
                near_dup = True
                break
        if near_dup or (tier <= 2 and not is_in and len(bridges) >= 850) or len(bridges) >= 1200:
            continue
        if is_water(terrain[idx(bx0, by0)]) or is_water(terrain[idx(bx1, by1)]):
            continue
        bstyle = 2 if (span_len >= 4 and tier >= 4) else 0
        bridges.append((bx0, by0, bx1, by1, axis, bstyle))
        used_ramp_tiles.add((bx0, by0))
        used_ramp_tiles.add((bx1, by1))
        ramp_axis[(bx0, by0)] = axis
        ramp_axis[(bx1, by1)] = axis
        for mp in mid_pts:
            used_bridge_tiles.add(mp)
        height[idx(bx0, by0)] = 1
        height[idx(bx1, by1)] = 1
        road_tier[idx(bx0, by0)] = max(road_tier[idx(bx0, by0)], tier)
        road_tier[idx(bx1, by1)] = max(road_tier[idx(bx1, by1)], tier)
        if br_is_brick:
            road_brick[idx(bx0, by0)] = 1
            road_brick[idx(bx1, by1)] = 1
        if axis == 0:
            road_bits[idx(bx0, by0)] |= RB_SW
            road_bits[idx(bx1, by1)] |= RB_NE
        else:
            road_bits[idx(bx0, by0)] |= RB_SE
            road_bits[idx(bx1, by1)] |= RB_NW
        add_road_edge(ax0, ay0, bx0, by0, tier, bool(br_is_brick), False)
        add_road_edge(bx1, by1, ax1, ay1, tier, bool(br_is_brick), False)

    # Set road ownership/roadside metadata flags
    for y in range(2, MAP_H - 2):
        for x in range(2, MAP_W - 2):
            ii = idx(x, y)
            if road_bits[ii] == 0:
                continue
            if terrain[ii] != T_GRASS and terrain[ii] != T_TREES and terrain[ii] != T_FIELDS:
                terrain[ii] = T_GRASS
            if road_tier[ii] >= 4:
                road_bits[ii] |= RB_FLAG_HIGHWAY
            elif land_class[ii] in (3, 4, 6) or road_tier[ii] == 1:
                road_bits[ii] |= RB_FLAG_URBAN
            elif terrain[ii] == T_TREES:
                road_bits[ii] |= RB_FLAG_TREES

    # 5. Place 15 Named Towns (snapping to nearest dry non-bridge non-Schiphol tile)
    print("Placing towns, landmarks, and industries...")
    town_recs = []
    for name, lat, lon, pop, is_city in TOWNS:
        tx, ty = clamp_tile(*project_tile(lat, lon))
        # Search small spiral for dry land tile
        best = None
        for rad in range(0, 14):
            for dy in range(-rad, rad + 1):
                for dx in range(-rad, rad + 1):
                    px, py = tx + dx, ty + dy
                    if not (3 <= px < MAP_W - 3 and 3 <= py < MAP_H - 3):
                        continue
                    if not is_water(terrain[idx(px, py)]) and (px, py) not in used_ramp_tiles and not in_schiphol(px, py):
                        best = (px, py)
                        break
                if best:
                    break
            if best:
                break
        if best:
            town_recs.append((best[0], best[1], pop, is_city, name))
            # Flatten town center tile
            height[idx(best[0], best[1])] = 1

    # 6. Place 41 Iconic Landmarks (38 unique; pre-reserve real-world SQUARES so landmarks never steal square tiles)
    square_reserved_tiles = {
        (px, py)
        for _, rects, *_ in SQUARES
        for rx0, ry0, rx1, ry1 in rects
        for py in range(ry0, ry1 + 1)
        for px in range(rx0, rx1 + 1)
    }
    reserved_lm_tiles = set()
    landmark_recs = []
    for name, lat, lon, w, h, lm_id, facing, style in LANDMARKS:
        tx, ty = clamp_tile(*project_tile(lat, lon))
        best = None
        # Pass 0 prefers road-free dry non-square spots; Pass 1 allows road tiles as fallback
        for avoid_roads, max_rad in ((True, 10), (False, 12)):
            for rad in range(0, max_rad):
                for dy in range(-rad, rad + 1):
                    for dx in range(-rad, rad + 1):
                        px, py = tx + dx, ty + dy
                        if not (3 <= px < MAP_W - 3 - w and 3 <= py < MAP_H - 3 - h):
                            continue
                        ok = True
                        for oy in range(h):
                            for ox in range(w):
                                qx, qy = px + ox, py + oy
                                if (qx, qy) in reserved_lm_tiles or (qx, qy) in square_reserved_tiles or (qx, qy) in used_ramp_tiles or (qx, qy) in used_bridge_tiles:
                                    ok = False
                                    break
                                if avoid_roads and (road_bits[idx(qx, qy)] & 0x0F) != 0:
                                    ok = False
                                    break
                                if terrain[idx(qx, qy)] == T_SEA or is_water(terrain[idx(qx, qy)]) or in_schiphol(qx, qy):
                                    ok = False
                                    break
                            if not ok:
                                break
                        if ok:
                            best = (px, py)
                            break
                    if best:
                        break
                if best:
                    break
            if best:
                break
        if best is None:
            print(f"  [warn] Could not place landmark {name} near ({tx},{ty})")
            continue
        lx, ly = best
        for oy in range(h):
            for ox in range(w):
                qx, qy = lx + ox, ly + oy
                ii = idx(qx, qy)
                reserved_lm_tiles.add((qx, qy))
                terrain[ii] = T_RESERVE
                height[ii] = 1
                # Clear road bits on the landmark footprint & disconnect incoming neighbor bits cleanly
                if road_bits[ii] != 0:
                    road_bits[ii] = 0
                    road_tier[ii] = 0
                    if in_bounds(qx, qy - 1): road_bits[idx(qx, qy - 1)] &= ~RB_SE
                    if in_bounds(qx + 1, qy): road_bits[idx(qx + 1, qy)] &= ~RB_NE
                    if in_bounds(qx, qy + 1): road_bits[idx(qx, qy + 1)] &= ~RB_NW
                    if in_bounds(qx - 1, qy): road_bits[idx(qx - 1, qy)] &= ~RB_SW
                arch_style[ii] = style
                arch_facing[ii] = (facing & 3) | 0x80
        landmark_recs.append((lx, ly, w, h, lm_id, facing, style))

    # 7. Place Regional Industries
    industry_recs = []
    for name, lat, lon, itype in INDUSTRIES:
        tx, ty = clamp_tile(*project_tile(lat, lon))
        best = None
        for rad in range(0, 12):
            for dy in range(-rad, rad + 1):
                for dx in range(-rad, rad + 1):
                    px, py = tx + dx, ty + dy
                    if not (5 <= px < MAP_W - 5 and 5 <= py < MAP_H - 5):
                        continue
                    ii = idx(px, py)
                    if itype == IT_OIL_RIG:
                        if terrain[ii] == T_SEA:
                            best = (px, py)
                            break
                    else:
                        if not is_water(terrain[ii]) and (px, py) not in reserved_lm_tiles and road_tier[ii] == 0 and not in_schiphol(px, py):
                            best = (px, py)
                            break
                if best:
                    break
            if best:
                break
        if best:
            industry_recs.append((best[0], best[1], itype))

    # 7B. Active City-Center Road Connection & Stub Cleanup (BEFORE house placement!)
    print("Connecting city-center roads and pruning loose fragments...")

    def is_city_center(x, y):
        return bool(city_center_mask[idx(x, y)])

    _rdirs = ((RB_NW, 0, -1, RB_SE), (RB_SW, 1, 0, RB_NE), (RB_SE, 0, 1, RB_NW), (RB_NE, -1, 0, RB_SW))

    def enforce_axial_ramps():
        valid = []
        used_ramp_tiles.clear()
        used_bridge_tiles.clear()
        ramp_axis.clear()
        for bx0, by0, bx1, by1, axis, bstyle in bridges:
            if (bx0, by0) in reserved_lm_tiles or (bx1, by1) in reserved_lm_tiles:
                continue
            if is_water(terrain[idx(bx0, by0)]) or is_water(terrain[idx(bx1, by1)]):
                continue
            dx = 1 if bx1 > bx0 else (-1 if bx1 < bx0 else 0)
            dy = 1 if by1 > by0 else (-1 if by1 < by0 else 0)
            if abs(dx) + abs(dy) != 1:
                continue
            # Clear sideways road bits on ramps & reciprocal bits on sideways neighbors
            allow_mask = (RB_SW | RB_NE) if axis == 0 else (RB_NW | RB_SE)
            for rx, ry in ((bx0, by0), (bx1, by1)):
                ri = idx(rx, ry)
                flags = road_bits[ri] & 0xF0
                b = road_bits[ri] & 0x0F
                for bit, ox, oy, obit in _rdirs:
                    if (bit & allow_mask) == 0:
                        b &= ~bit
                        nx, ny = rx + ox, ry + oy
                        if 2 <= nx < MAP_W - 2 and 2 <= ny < MAP_H - 2:
                            ni = idx(nx, ny)
                            nf = road_bits[ni] & 0xF0
                            nb = (road_bits[ni] & 0x0F) & ~obit
                            road_bits[ni] = (nb | nf) if nb != 0 else 0
                road_bits[ri] = (b | flags) if b != 0 else 0
            if axis == 0:
                road_bits[idx(bx0, by0)] = (road_bits[idx(bx0, by0)] & 0xF0) | (road_bits[idx(bx0, by0)] & 0x0F) | RB_SW
                road_bits[idx(bx1, by1)] = (road_bits[idx(bx1, by1)] & 0xF0) | (road_bits[idx(bx1, by1)] & 0x0F) | RB_NE
            else:
                road_bits[idx(bx0, by0)] = (road_bits[idx(bx0, by0)] & 0xF0) | (road_bits[idx(bx0, by0)] & 0x0F) | RB_SE
                road_bits[idx(bx1, by1)] = (road_bits[idx(bx1, by1)] & 0xF0) | (road_bits[idx(bx1, by1)] & 0x0F) | RB_NW
            ax0, ay0 = bx0 - dx, by0 - dy
            ax1, ay1 = bx1 + dx, by1 + dy
            if 2 <= ax0 < MAP_W - 2 and 2 <= ay0 < MAP_H - 2 and not is_water(terrain[idx(ax0, ay0)]) and (ax0, ay0) not in reserved_lm_tiles and not in_schiphol(ax0, ay0):
                add_road_edge(ax0, ay0, bx0, by0, max(road_tier[idx(bx0, by0)], 1))
            if 2 <= ax1 < MAP_W - 2 and 2 <= ay1 < MAP_H - 2 and not is_water(terrain[idx(ax1, ay1)]) and (ax1, ay1) not in reserved_lm_tiles and not in_schiphol(ax1, ay1):
                add_road_edge(bx1, by1, ax1, ay1, max(road_tier[idx(bx1, by1)], 1))
            valid.append((bx0, by0, bx1, by1, axis, bstyle))
            used_ramp_tiles.add((bx0, by0))
            used_ramp_tiles.add((bx1, by1))
            ramp_axis[(bx0, by0)] = axis
            ramp_axis[(bx1, by1)] = axis
            cx, cy = bx0 + dx, by0 + dy
            while (cx, cy) != (bx1, by1):
                used_bridge_tiles.add((cx, cy))
                cx += dx; cy += dy
        return valid

    def compute_road_components():
        adj = collections.defaultdict(list)
        for y in range(2, MAP_H - 2):
            row = y * MAP_W
            for x in range(2, MAP_W - 2):
                if (x, y) in used_ramp_tiles:
                    continue
                b = road_bits[row + x] & 0x0F
                if b == 0:
                    continue
                for bit, dx, dy, obit in _rdirs:
                    if (b & bit) == 0:
                        continue
                    nx, ny = x + dx, y + dy
                    if not (2 <= nx < MAP_W - 2 and 2 <= ny < MAP_H - 2):
                        continue
                    if (nx, ny) in used_ramp_tiles:
                        rax = ramp_axis.get((nx, ny), -1)
                        step_ax = 0 if dx != 0 else 1
                        if rax == step_ax and (road_bits[idx(nx, ny)] & obit):
                            adj[(x, y)].append((nx, ny))
                    elif (road_bits[idx(nx, ny)] & obit):
                        adj[(x, y)].append((nx, ny))
        for bx0, by0, bx1, by1, axis, _ in bridges:
            adj[(bx0, by0)].append((bx1, by1))
            adj[(bx1, by1)].append((bx0, by0))
            dx = 1 if bx1 > bx0 else (-1 if bx1 < bx0 else 0)
            dy = 1 if by1 > by0 else (-1 if by1 < by0 else 0)
            ax0, ay0 = bx0 - dx, by0 - dy
            ax1, ay1 = bx1 + dx, by1 + dy
            b0_out = RB_NE if axis == 0 else RB_NW
            b1_out = RB_SW if axis == 0 else RB_SE
            if 2 <= ax0 < MAP_W - 2 and 2 <= ay0 < MAP_H - 2 and (road_bits[idx(bx0, by0)] & b0_out) and (road_bits[idx(ax0, ay0)] & b1_out):
                adj[(bx0, by0)].append((ax0, ay0))
                adj[(ax0, ay0)].append((bx0, by0))
            if 2 <= ax1 < MAP_W - 2 and 2 <= ay1 < MAP_H - 2 and (road_bits[idx(bx1, by1)] & b1_out) and (road_bits[idx(ax1, ay1)] & b0_out):
                adj[(bx1, by1)].append((ax1, ay1))
                adj[(ax1, ay1)].append((bx1, by1))

        vis = set()
        comps = []
        nodes = set(adj.keys())
        for y in range(2, MAP_H - 2):
            row = y * MAP_W
            for x in range(2, MAP_W - 2):
                if (road_bits[row + x] & 0x0F) != 0:
                    nodes.add((x, y))
        for start in nodes:
            if start in vis:
                continue
            q = collections.deque([start])
            vis.add(start)
            comp = []
            while q:
                u = q.popleft()
                comp.append(u)
                for v in adj.get(u, ()):
                    if v not in vis:
                        vis.add(v)
                        q.append(v)
            comps.append(comp)
        comps.sort(key=len, reverse=True)
        return comps

    bridges = enforce_axial_ramps()

    # Track Magere Brug center for exclusion zone
    mb_center = None
    if bridges and bridges[0][5] == 1:
        mb_center = ((bridges[0][0] + bridges[0][2]) // 2, bridges[0][1])

    def dry_bfs_to_target(starts, target_set, max_depth=3):
        """BFS over dry non-landmark non-ramp tiles returning shortest path to target_set, or None."""
        q = collections.deque()
        prev = {}
        for s in starts:
            if s in used_ramp_tiles:
                continue
            prev[s] = None
            q.append((s, 0))
        while q:
            (cx, cy), depth = q.popleft()
            if depth >= max_depth:
                continue
            for _, dx, dy, _ in _rdirs:
                nx, ny = cx + dx, cy + dy
                np = (nx, ny)
                if np in prev:
                    continue
                if not (3 <= nx < MAP_W - 3 and 3 <= ny < MAP_H - 3):
                    continue
                if is_water(terrain[idx(nx, ny)]) or np in reserved_lm_tiles or np in used_ramp_tiles or np in used_bridge_tiles or in_schiphol(nx, ny):
                    continue
                prev[np] = (cx, cy)
                if np in target_set:
                    path = [np]
                    cur = (cx, cy)
                    while cur is not None:
                        path.append(cur)
                        cur = prev[cur]
                    path.reverse()
                    return path
                q.append((np, depth + 1))
        return None

    def connect_dry_path(path):
        for k in range(len(path) - 1):
            x0, y0 = path[k]
            x1, y1 = path[k + 1]
            add_road_edge(x0, y0, x1, y1, 1)
            road_bits[idx(x0, y0)] |= RB_FLAG_URBAN
            road_bits[idx(x1, y1)] |= RB_FLAG_URBAN

    # Active city-center connection loop (up to 8 passes)
    for _cpass in range(8):
        comps = compute_road_components()
        if not comps:
            break
        # Main component = largest component touching city center (prefer containing near Dam Square)
        cc_comps = [c for c in comps if any(is_city_center(x, y) for x, y in c)]
        if len(cc_comps) <= 1:
            break
        main_comp = max(cc_comps, key=lambda c: (1 if any(500 <= x <= 524 and 500 <= y <= 524 for x, y in c) else 0, len(c)))
        main_set = set(main_comp)
        main_normal = {p for p in main_comp if p not in used_ramp_tiles}
        merged_any = False

        for comp in cc_comps:
            if comp is main_comp:
                continue
            comp_normal = [p for p in comp if p not in used_ramp_tiles]
            if not comp_normal:
                continue
            # Option 1: 1-2 tile minimal gap heal (allow up to 12 tiles for Magere Brug approaches only)
            is_mb_comp = any(b[5] == 1 and ((b[0], b[1]) in set(comp) or (b[2], b[3]) in set(comp)) for b in bridges)
            path = dry_bfs_to_target(comp_normal, main_normal, max_depth=(12 if is_mb_comp else 4))
            if path is not None:
                connect_dry_path(path)
                main_normal.update(comp_normal)
                main_normal.update(path)
                main_set.update(comp)
                main_set.update(path)
                merged_any = True
                continue
            # Option 2: 1-2 tile canal bridge linking comp -> main_comp
            found_br = False
            for ax0, ay0 in comp_normal:
                if found_br:
                    break
                for _, dx, dy, _ in _rdirs:
                    bx0, by0 = ax0 + dx, ay0 + dy
                    if not (3 <= bx0 < MAP_W - 3 and 3 <= by0 < MAP_H - 3):
                        continue
                    if is_water(terrain[idx(bx0, by0)]) or (bx0, by0) in reserved_lm_tiles or (bx0, by0) in used_ramp_tiles or (bx0, by0) in used_bridge_tiles or in_schiphol(bx0, by0):
                        continue
                    # Don't accidentally connect perpendicular to an existing road on (bx0, by0)
                    perp_mask = (RB_NW | RB_SE) if dx != 0 else (RB_SW | RB_NE)
                    if (road_bits[idx(bx0, by0)] & perp_mask) != 0:
                        continue
                    # Probe 1-2 tile water span
                    for span in (1, 2):
                        bx1, by1 = bx0 + dx * (span + 1), by0 + dy * (span + 1)
                        ax1, ay1 = bx1 + dx, by1 + dy
                        if not (3 <= bx1 < MAP_W - 3 and 3 <= by1 < MAP_H - 3 and 3 <= ax1 < MAP_W - 3 and 3 <= ay1 < MAP_H - 3):
                            continue
                        mids = [(bx0 + dx * s, by0 + dy * s) for s in range(1, span + 1)]
                        if not all(terrain[idx(mx, my)] in (T_CANAL, T_RIVER) and (mx, my) not in used_bridge_tiles and (mx, my) not in used_ramp_tiles for mx, my in mids):
                            continue
                        if is_water(terrain[idx(bx1, by1)]) or (bx1, by1) in reserved_lm_tiles or (bx1, by1) in used_ramp_tiles or (bx1, by1) in used_bridge_tiles or in_schiphol(bx1, by1):
                            continue
                        if (road_bits[idx(bx1, by1)] & perp_mask) != 0:
                            continue
                        if is_water(terrain[idx(ax1, ay1)]) or (ax1, ay1) in reserved_lm_tiles or (ax1, ay1) in used_ramp_tiles or (ax1, ay1) in used_bridge_tiles or in_schiphol(ax1, ay1):
                            continue
                        if mb_center is not None and abs((bx0 + bx1) // 2 - mb_center[0]) + abs((by0 + by1) // 2 - mb_center[1]) < 3:
                            continue
                        tail_path = None
                        if (ax1, ay1) in main_normal:
                            tail_path = [(ax1, ay1)]
                        else:
                            tail_path = dry_bfs_to_target([(ax1, ay1)], main_normal, max_depth=4)
                        if tail_path is None:
                            continue
                        # Commit bridge + axial approaches!
                        axis = 0 if dx != 0 else 1
                        nbx0, nby0, nbx1, nby1 = bx0, by0, bx1, by1
                        if (nbx1, nby1) < (nbx0, nby0):
                            nbx0, nby0, nbx1, nby1 = nbx1, nby1, nbx0, nby0
                        bridges.append((nbx0, nby0, nbx1, nby1, axis, 0))
                        used_ramp_tiles.add((nbx0, nby0))
                        used_ramp_tiles.add((nbx1, nby1))
                        ramp_axis[(nbx0, nby0)] = axis
                        ramp_axis[(nbx1, nby1)] = axis
                        for mp in mids:
                            used_bridge_tiles.add(mp)
                        height[idx(nbx0, nby0)] = 1
                        height[idx(nbx1, nby1)] = 1
                        add_road_edge(ax0, ay0, bx0, by0, 1)
                        add_road_edge(bx1, by1, ax1, ay1, 1)
                        road_bits[idx(ax0, ay0)] |= RB_FLAG_URBAN
                        road_bits[idx(bx0, by0)] |= RB_FLAG_URBAN | (RB_SW if (nbx0, nby0) == (bx0, by0) and axis == 0 else (RB_NE if axis == 0 else (RB_SE if (nbx0, nby0) == (bx0, by0) else RB_NW)))
                        road_bits[idx(bx1, by1)] |= RB_FLAG_URBAN | (RB_NE if (nbx1, nby1) == (bx1, by1) and axis == 0 else (RB_SW if axis == 0 else (RB_NW if (nbx1, nby1) == (bx1, by1) else RB_SE)))
                        road_bits[idx(ax1, ay1)] |= RB_FLAG_URBAN
                        if len(tail_path) >= 2:
                            connect_dry_path(tail_path)
                            main_normal.update(tail_path)
                        main_normal.update(comp_normal)
                        main_normal.add((ax1, ay1))
                        main_set.update(comp)
                        merged_any = True
                        found_br = True
                        break
                    if found_br:
                        break
        if not merged_any:
            break
        bridges = enforce_axial_ramps()

    # Strict disconnected component & short-stub cleanup
    bridges = enforce_axial_ramps()
    comps = compute_road_components()
    cc_comps = [c for c in comps if any(is_city_center(x, y) for x, y in c)]
    main_comp_set = set(max(cc_comps, key=len)) if cc_comps else set()
    tiles_to_erase = set()
    for comp in comps:
        cset = set(comp)
        if cset == main_comp_set:
            continue
        touches_cc = any(is_city_center(x, y) for x, y in comp)
        if touches_cc or len(comp) <= 5:
            # Never erase Magere Brug
            if any(b[5] == 1 and ((b[0], b[1]) in cset or (b[2], b[3]) in cset) for b in bridges):
                continue
            tiles_to_erase.update(cset)

    for (tx, ty) in tiles_to_erase:
        road_bits[idx(tx, ty)] = 0
        road_tier[idx(tx, ty)] = 0
    bridges = [b for b in bridges if b[5] == 1 or ((b[0], b[1]) not in tiles_to_erase and (b[2], b[3]) not in tiles_to_erase)]
    used_ramp_tiles = {(b[0], b[1]) for b in bridges} | {(b[2], b[3]) for b in bridges}
    used_bridge_tiles = set()
    ramp_axis = {}
    for bx0, by0, bx1, by1, axis, _ in bridges:
        ramp_axis[(bx0, by0)] = axis
        ramp_axis[(bx1, by1)] = axis
        dx = 1 if bx1 > bx0 else (-1 if bx1 < bx0 else 0)
        dy = 1 if by1 > by0 else (-1 if by1 < by0 else 0)
        cx, cy = bx0 + dx, by0 + dy
        while (cx, cy) != (bx1, by1):
            used_bridge_tiles.add((cx, cy))
            cx += dx; cy += dy

    # Prune 1-tile orphaned dead-end nubs attached to junctions (degree >= 3)
    for _p in range(2):
        to_prune = []
        for y in range(2, MAP_H - 2):
            for x in range(2, MAP_W - 2):
                if (x, y) in used_ramp_tiles:
                    continue
                b = road_bits[idx(x, y)] & 0x0F
                if b == 0 or (b & (b - 1)) != 0:
                    continue  # not degree 1
                for bit, dx, dy, obit in _rdirs:
                    if b & bit:
                        nx, ny = x + dx, y + dy
                        if 2 <= nx < MAP_W - 2 and 2 <= ny < MAP_H - 2 and (nx, ny) not in used_ramp_tiles:
                            nb = road_bits[idx(nx, ny)] & 0x0F
                            if bin(nb).count("1") >= 3:
                                to_prune.append((x, y, nx, ny, obit))
                        break
        if not to_prune:
            break
        for x, y, nx, ny, obit in to_prune:
            if (road_bits[idx(x, y)] & 0x0F) == 0:
                continue
            road_bits[idx(x, y)] = 0
            road_tier[idx(x, y)] = 0
            nf = road_bits[idx(nx, ny)] & 0xF0
            nb = (road_bits[idx(nx, ny)] & 0x0F) & ~obit
            road_bits[idx(nx, ny)] = (nb | nf) if nb != 0 else 0

    # 8. Assign Architectural Styles, Building Hints & Street/Canal Facade Orientations
    print("Assigning Dutch architectural styles & street/canal orientations...")
    # Separable O(N) +/-5 distance-to-road/canal mask so deep 1024x1024 block interiors fill densely
    near_road_h = bytearray(N_TILES)
    for y in range(2, MAP_H - 2):
        row = y * MAP_W
        dist = 99
        for x in range(2, MAP_W - 2):
            ii = row + x
            if road_bits[ii] != 0 or terrain[ii] == T_CANAL:
                dist = 0
            else:
                dist += 1
            if dist <= 5:
                near_road_h[ii] = 1
        dist = 99
        for x in range(MAP_W - 3, 1, -1):
            ii = row + x
            if road_bits[ii] != 0 or terrain[ii] == T_CANAL:
                dist = 0
            else:
                dist += 1
            if dist <= 5:
                near_road_h[ii] = 1
    near_road = bytearray(N_TILES)
    for x in range(2, MAP_W - 2):
        dist = 99
        for y in range(2, MAP_H - 2):
            ii = y * MAP_W + x
            if near_road_h[ii]:
                dist = 0
            else:
                dist += 1
            if dist <= 5:
                near_road[ii] = 1
        dist = 99
        for y in range(MAP_H - 3, 1, -1):
            ii = y * MAP_W + x
            if near_road_h[ii]:
                dist = 0
            else:
                dist += 1
            if dist <= 5:
                near_road[ii] = 1

    near_industry = bytearray(N_TILES)
    for ix, iy, _ in industry_recs:
        for dy in range(-4, 5):
            ny = iy + dy
            if 0 <= ny < MAP_H:
                row = ny * MAP_W
                for dx in range(-4, 5):
                    nx = ix + dx
                    if 0 <= nx < MAP_W:
                        near_industry[row + nx] = 1

    # Exclude small town-center road-only squares so buildings sit cleanly along canals & streets
    for y in range(2, MAP_H - 2):
        for x in range(2, MAP_W - 2):
            ii = idx(x, y)
            if is_water(terrain[ii]) or road_bits[ii] != 0 or (x, y) in reserved_lm_tiles or in_schiphol(x, y):
                continue
            if terrain[ii] == T_TREES or terrain[ii] == T_RESERVE:
                continue
            # Keep building density realistic: urban landuse or adjacent to urban street/canal
            lc = land_class[ii]
            lat_c, lon_c = tile_to_latlon(x, y)
            st = district_style_at(lat_c, lon_c)
            is_inner = (52.352 <= lat_c <= 52.384 and 4.868 <= lon_c <= 4.922)

            should_build = False
            if lc in (3, 4, 5, 6) and near_road[ii]:
                should_build = True
            elif is_inner and near_road[ii]:
                should_build = True
            elif st in (ARCH_ZUIDAS_MODERN, ARCH_CANAL_HOUSE) and near_road[ii]:
                should_build = True
            if not should_build:
                continue
            # Skip industry reserve footprints
            if near_industry[ii]:
                continue

            # Orient facade toward nearest Canal (preferred!) or Road, including 45° diagonal alignments
            facing = 0
            is_diag = False
            found_face = False
            # Map dx,dy -> facing matching HouseDetail3D::RotVecY (+Z=0, -X=1, -Z=2, +X=3)
            dirs = ((0, 1, 0), (-1, 0, 1), (0, -1, 2), (1, 0, 3))
            DIAG_ROAD_BITS = (3, 6, 9, 12)
            # 45° pairs: (d0, d1, fcode, opp0, opp1) -> RotVecY(fcode) rotated +45° faces between d0 and d1
            diag_pairs = (
                ((0, 1),  (-1, 0), 0, (0, -1), (1, 0)),  # S + W -> SW (-X,+Z)
                ((-1, 0), (0, -1), 1, (1, 0),  (0, 1)),  # W + N -> NW (-X,-Z)
                ((0, -1), (1, 0),  2, (0, 1),  (-1, 0)), # N + E -> NE (+X,-Z)
                ((1, 0),  (0, 1),  3, (-1, 0), (0, -1)), # E + S -> SE (+X,+Z)
            )
            # 1. Diagonal canal corner pair
            for (dx0, dy0), (dx1, dy1), fcode, (ox0, oy0), (ox1, oy1) in diag_pairs:
                if terrain[idx(x + dx0, y + dy0)] == T_CANAL and terrain[idx(x + dx1, y + dy1)] == T_CANAL:
                    if not (terrain[idx(x + ox0, y + oy0)] == T_CANAL and terrain[idx(x + ox1, y + oy1)] == T_CANAL):
                        facing = fcode
                        is_diag = True
                        found_face = True
                        break
            # 2. Diagonal road corner pair (at least one tile is a pure diagonal corner road)
            if not found_face:
                for (dx0, dy0), (dx1, dy1), fcode, (ox0, oy0), (ox1, oy1) in diag_pairs:
                    rb0 = road_bits[idx(x + dx0, y + dy0)] & 0x0F
                    rb1 = road_bits[idx(x + dx1, y + dy1)] & 0x0F
                    if rb0 != 0 and rb1 != 0 and (rb0 in DIAG_ROAD_BITS or rb1 in DIAG_ROAD_BITS):
                        if not ((road_bits[idx(x + ox0, y + oy0)] & 0x0F) != 0 and (road_bits[idx(x + ox1, y + oy1)] & 0x0F) != 0):
                            facing = fcode
                            is_diag = True
                            found_face = True
                            break
            # 3. Single-neighbor diagonal staircase run
            if not found_face:
                stair_checks = (
                    ((-1, 0), (0, 1),  12, (-1, 0), (0, 1),  3,  0),
                    ((-1, 0), (0, -1),  9, (-1, 0), (0, -1), 6,  1),
                    ((1, 0),  (0, -1),  3, (1, 0),  (0, -1), 12, 2),
                    ((1, 0),  (0, 1),   6, (1, 0),  (0, 1),  9,  3),
                )
                for (ax, ay), (bx, by), rb_want, (p0x, p0y), (p1x, p1y), rb_pair, fcode in stair_checks:
                    for rx, ry in ((x + ax, y + ay), (x + bx, y + by)):
                        if not in_bounds(rx, ry):
                            continue
                        if (road_bits[idx(rx, ry)] & 0x0F) == rb_want:
                            q0x, q0y = rx + p0x, ry + p0y
                            q1x, q1y = rx + p1x, ry + p1y
                            ok0 = in_bounds(q0x, q0y) and (road_bits[idx(q0x, q0y)] & 0x0F) == rb_pair
                            ok1 = in_bounds(q1x, q1y) and (road_bits[idx(q1x, q1y)] & 0x0F) == rb_pair
                            if ok0 or ok1:
                                facing = fcode
                                is_diag = True
                                found_face = True
                                break
                    if found_face:
                        break
            # 4. Cardinal canal / road / 2-tile lookahead fallback
            if not found_face:
                for dx, dy, fcode in dirs:
                    if terrain[idx(x + dx, y + dy)] == T_CANAL:
                        facing = fcode
                        found_face = True
                        break
            if not found_face:
                for dx, dy, fcode in dirs:
                    if road_bits[idx(x + dx, y + dy)] != 0:
                        facing = fcode
                        found_face = True
                        break
            if not found_face:
                for dx, dy, fcode in dirs:
                    if in_bounds(x + 2 * dx, y + 2 * dy) and (road_bits[idx(x + 2 * dx, y + 2 * dy)] != 0 or terrain[idx(x + 2 * dx, y + 2 * dy)] == T_CANAL):
                        facing = fcode
                        found_face = True
                        break

            # Keep authentic dense urban fabric inside historic Centrum/Grachtengordel & lively outer districts
            hval = ((x * 374761393) ^ (y * 668265263)) & 0xFF
            if st == ARCH_CANAL_HOUSE:
                if hval < 244:
                    building_hint[ii] = BH_OLD_GABLE
            elif st == ARCH_ZUIDAS_MODERN:
                if lc in (4, 6) or (hval < 215):
                    building_hint[ii] = BH_HIGH_OFF if hval < 125 else BH_COMMERCIAL
            elif st == ARCH_AMSTERDAM_SCH:
                if hval < 238:
                    building_hint[ii] = BH_MID_RES if lc != 6 else BH_COMMERCIAL
            elif st == ARCH_DUTCH_TOWN:
                if hval < 228:
                    building_hint[ii] = BH_MID_RES if hval < 95 else BH_OLD_GABLE
            elif st == ARCH_ZAAN_TIMBER:
                if hval < 175:
                    building_hint[ii] = BH_LOW_RES
            elif lc == 5:
                if hval < 130:
                    building_hint[ii] = BH_WAREHOUSE
            else:
                if hval < 170:
                    building_hint[ii] = BH_LOW_RES

            if building_hint[ii] != 0:
                arch_style[ii] = st
                arch_facing[ii] = (facing & 3) | (AF_DIAG_FACING if is_diag else 0) | (0x80 if found_face else 0)
                terrain[ii] = T_GRASS
                height[ii] = 1

    # Stamp 16 authentic Greater Amsterdam squares (pleinen) with dedicated plaza tiles & roles
    plaza_tiles = set()
    for sq_id, rects, (cx, cy), lawn_rects, pond_rects, _ in SQUARES:
        tile_set = set()
        for rx0, ry0, rx1, ry1 in rects:
            for py in range(ry0, ry1 + 1):
                for px in range(rx0, rx1 + 1):
                    if in_bounds(px, py):
                        tile_set.add((px, py))
        stamped = []
        center_stamped = False
        for px, py in sorted(tile_set):
            ii = idx(px, py)
            if is_water(terrain[ii]) or (road_bits[ii] & 0x0F) != 0:
                continue
            if (px, py) in reserved_lm_tiles or (px, py) in used_ramp_tiles or (px, py) in used_bridge_tiles:
                continue
            if in_schiphol(px, py) or near_industry[ii]:
                continue
            in_pond = any(x0 <= px <= x1 and y0 <= py <= y1 for x0, y0, x1, y1 in pond_rects)
            in_lawn = any(x0 <= px <= x1 and y0 <= py <= y1 for x0, y0, x1, y1 in lawn_rects)
            is_border = any((px + dx, py + dy) not in tile_set for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if (px, py) == (cx, cy):
                role = PLAZA_ROLE_CENTER
                center_stamped = True
            elif in_pond:
                role = PLAZA_ROLE_POND
            elif in_lawn:
                role = PLAZA_ROLE_LAWN
            elif is_border:
                role = PLAZA_ROLE_PERIM
            else:
                role = PLAZA_ROLE_OPEN
            terrain[ii] = T_PLAZA
            height[ii] = 1
            building_hint[ii] = 0
            arch_style[ii] = sq_id
            arch_facing[ii] = AF_PLAZA_TILE | role
            plaza_tiles.add((px, py))
            stamped.append((px, py))
        if not center_stamped and stamped:
            best_p = min(stamped, key=lambda p: (p[0] - cx) * (p[0] - cx) + (p[1] - cy) * (p[1] - cy))
            bii = idx(best_p[0], best_p[1])
            arch_facing[bii] = AF_PLAZA_TILE | PLAZA_ROLE_CENTER
        # Rokin also gets a second centerpiece at the head of the Rokin canal (Queen Wilhelmina statue)
        if sq_id == SQ_ROKIN and stamped:
            best_w = min(stamped, key=lambda p: (p[0] - 511) * (p[0] - 511) + (p[1] - 545) * (p[1] - 545))
            wii = idx(best_w[0], best_w[1])
            arch_facing[wii] = AF_PLAZA_TILE | PLAZA_ROLE_CENTER

    # Damrak Authentic Street Facades Pass (v17):
    # 1) East waterfront "De Dansende Huisjes aan het Damrak" (facing NW directly across Damrak canal water)
    for py in range(479, 491):
        wx_list = [x for x in range(535, 549) if is_water(terrain[idx(x, py)])]
        if not wx_list:
            continue
        wx_e = max(wx_list)
        for ox in (1, 2):
            px = wx_e + ox
            ii = idx(px, py)
            if (not is_water(terrain[ii]) and (road_bits[ii] & 0x0F) == 0 and terrain[ii] != T_PLAZA
                    and (px, py) not in reserved_lm_tiles and (px, py) not in used_ramp_tiles and (px, py) not in used_bridge_tiles):
                terrain[ii] = T_GRASS
                height[ii] = 1
                building_hint[ii] = BH_OLD_GABLE
                arch_style[ii] = ARCH_DAMRAK_DANCING
                arch_facing[ii] = 1 | AF_DIAG_FACING | 0x80

    # 2) West Damrak Boulevard (Damrak 6-98, facing East/SE onto Damrak & Beursplein)
    for py in range(477, 510):
        corridor_x = [
            x for x in range(516, 548)
            if terrain[idx(x, py)] == T_PLAZA and arch_style[idx(x, py)] in (SQ_DAMRAK, SQ_BEURSPLEIN)
        ]
        if corridor_x:
            x_west = min(corridor_x)
        else:
            x_west = (round(543.0 - (py - 479) * (14.0 / 13.0)) - 2) if py < 492 else 526
        while x_west > 514 and (road_bits[idx(x_west - 1, py)] & 0x0F) != 0:
            x_west -= 1
        for ox in (1, 2):
            px = x_west - ox
            ii = idx(px, py)
            if (not is_water(terrain[ii]) and (road_bits[ii] & 0x0F) == 0 and terrain[ii] != T_PLAZA
                    and (px, py) not in reserved_lm_tiles and (px, py) not in used_ramp_tiles and (px, py) not in used_bridge_tiles):
                terrain[ii] = T_GRASS
                height[ii] = 1
                building_hint[ii] = BH_COMMERCIAL
                arch_style[ii] = ARCH_DAMRAK_BOULEVARD
                is_d = (479 <= py <= 491) or (503 <= py <= 509)
                arch_facing[ii] = 3 | (AF_DIAG_FACING if is_d else 0) | 0x80

    # Overhoeks Waterfront Architecture Pass (v18):
    # Assign contemporary Dutch Overhoeks waterfront style to all infill houses across the peninsula
    # while preserving the open green Schegpark/Oeverpark wedge (where building_hint == 0).
    for py in range(390, 427):
        for px in range(540, 577):
            ii = idx(px, py)
            if (building_hint[ii] != 0 and terrain[ii] != T_PLAZA and not is_water(terrain[ii])
                    and (road_bits[ii] & 0x0F) == 0 and (px, py) not in reserved_lm_tiles):
                arch_style[ii] = ARCH_OVERHOEKS

    # Sanitize road_bits symmetry & reject dangling bits pointing into water/void/non-reciprocal neighbors
    for y in range(2, MAP_H - 2):
        for x in range(2, MAP_W - 2):
            ii = idx(x, y)
            if road_bits[ii] == 0:
                continue
            flags = road_bits[ii] & 0xF0
            b = road_bits[ii] & 0x0F
            for bit, dx, dy, obit in _rdirs:
                if (b & bit) == 0:
                    continue
                nx, ny = x + dx, y + dy
                if is_water(terrain[idx(nx, ny)]) and (x, y) not in used_ramp_tiles:
                    b &= ~bit
                elif (x, y) not in used_ramp_tiles and (road_bits[idx(nx, ny)] & obit) == 0:
                    b &= ~bit
            road_bits[ii] = (b | flags) if b != 0 else 0

    # Re-enforce bridge ramp approach bits cleanly (axial only!)
    for bx0, by0, bx1, by1, axis, bstyle in bridges:
        if axis == 0:
            road_bits[idx(bx0, by0)] = (road_bits[idx(bx0, by0)] & 0xF0) | (road_bits[idx(bx0, by0)] & RB_NE) | RB_SW
            road_bits[idx(bx1, by1)] = (road_bits[idx(bx1, by1)] & 0xF0) | (road_bits[idx(bx1, by1)] & RB_SW) | RB_NE
        else:
            road_bits[idx(bx0, by0)] = (road_bits[idx(bx0, by0)] & 0xF0) | (road_bits[idx(bx0, by0)] & RB_NW) | RB_SE
            road_bits[idx(bx1, by1)] = (road_bits[idx(bx1, by1)] & 0xF0) | (road_bits[idx(bx1, by1)] & RB_SE) | RB_NW

    # Final pass: remove any dead bridges lacking connected approach roads (except Magere Brug) & any residual <= 5-tile fragments
    bridges = [
        b for b in bridges
        if b[5] == 1 or (
            (b[0], b[1]) not in reserved_lm_tiles and (b[2], b[3]) not in reserved_lm_tiles and
            (road_bits[idx(b[0], b[1])] & (RB_NE if b[4] == 0 else RB_NW)) != 0 and
            (road_bits[idx(b[2], b[3])] & (RB_SW if b[4] == 0 else RB_SE)) != 0
        )
    ]
    used_ramp_tiles = {(b[0], b[1]) for b in bridges} | {(b[2], b[3]) for b in bridges}
    ramp_axis = {}
    for bx0, by0, bx1, by1, axis, _ in bridges:
        ramp_axis[(bx0, by0)] = axis
        ramp_axis[(bx1, by1)] = axis
    _final_comps = compute_road_components()
    for comp in _final_comps:
        if len(comp) <= 5:
            cset = set(comp)
            if any(b[5] == 1 and ((b[0], b[1]) in cset or (b[2], b[3]) in cset) for b in bridges):
                continue
            for tx, ty in comp:
                road_bits[idx(tx, ty)] = 0
                road_tier[idx(tx, ty)] = 0
            bridges = [b for b in bridges if (b[0], b[1]) not in cset and (b[2], b[3]) not in cset]

    # Remove tiny isolated 1-tile house/grass islands & stranded 1-tile road stubs inside wide canals/rivers
    protected_land = reserved_lm_tiles | used_ramp_tiles | plaza_tiles | {(tx, ty) for tx, ty, *_ in town_recs} | {(ix, iy) for ix, iy, _ in industry_recs}
    def near_inner_zone(x, y):
        for oy in (-1, 0, 1):
            row_o = (y + oy) * MAP_W
            for ox in (-1, 0, 1):
                if inner_zone[row_o + x + ox]:
                    return True
        return False

    for _pass in range(2):
        to_water = []
        for y in range(2, MAP_H - 2):
            for x in range(2, MAP_W - 2):
                ii = idx(x, y)
                if is_water(terrain[ii]) or (x, y) in protected_land or near_inner_zone(x, y):
                    continue
                wn = sum(1 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if is_water(terrain[idx(x + dx, y + dy)]))
                if wn >= 3:
                    # Keep land only if connected road continues onto dry land
                    if (road_bits[ii] & 0x0F) == 0 or wn == 4:
                        to_water.append(ii)
        for ii in to_water:
            terrain[ii] = T_RIVER
            building_hint[ii] = 0
            arch_style[ii] = 0
            road_bits[ii] = 0
        # Also remove single isolated road tiles with 0 connected non-water road neighbors
        for y in range(2, MAP_H - 2):
            for x in range(2, MAP_W - 2):
                ii = idx(x, y)
                if (road_bits[ii] & 0x0F) == 0 or (x, y) in used_ramp_tiles:
                    continue
                adj_r = sum(1 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if (road_bits[idx(x + dx, y + dy)] & 0x0F) != 0)
                if adj_r == 0:
                    road_bits[ii] = 0

    # Remove tiny disconnected land islands (<= 10 tiles) containing no towns, landmarks, industries, or bridge ramps
    visited = bytearray(N_TILES)
    for y in range(2, MAP_H - 2):
        for x in range(2, MAP_W - 2):
            si = idx(x, y)
            if visited[si] or is_water(terrain[si]):
                continue
            stack = [(x, y)]
            visited[si] = 1
            comp = []
            keep = False
            while stack:
                cx, cy = stack.pop()
                comp.append((cx, cy))
                if (cx, cy) in protected_land:
                    keep = True
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = cx + dx, cy + dy
                    if 1 <= nx < MAP_W - 1 and 1 <= ny < MAP_H - 1:
                        ni = idx(nx, ny)
                        if not visited[ni] and not is_water(terrain[ni]):
                            visited[ni] = 1
                            stack.append((nx, ny))
            if not keep and len(comp) <= 10:
                if any(near_inner_zone(cx, cy) for cx, cy in comp):
                    continue
                for cx, cy in comp:
                    ci = idx(cx, cy)
                    terrain[ci] = T_RIVER
                    building_hint[ci] = 0
                    arch_style[ci] = 0
                    road_bits[ci] = 0

    # Re-verify <= 2 tile max canal width inside inner_zone in case outer island cleanup bridged an adjacent harbor column
    for _pass in range(8):
        re_over = [
            (x, y) for x, y in inner_water_set
            if is_water(terrain[idx(x, y)]) and water_min_span(x, y) > 2
        ]
        if not re_over:
            break
        changed = False
        for x, y in sorted(re_over, key=lambda p: (sum(1 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)) if is_water(terrain[idx(p[0] + dx, p[1] + dy)])), p[0], p[1])):
            if is_water(terrain[idx(x, y)]) and water_min_span(x, y) > 2 and (is_simple_water_point(x, y) or can_remove_without_isolating_4nbr(x, y)):
                if (x, y) not in used_bridge_tiles:
                    terrain[idx(x, y)] = T_GRASS
                    inner_water_set.discard((x, y))
                    changed = True
                    break
        if not changed:
            break

    # Stamp classic Dutch red brick (klinker) paving bit onto non-asphalt inner-city roads & ramps
    # (keep modern Zuidas avenues crisp asphalt)
    for y in range(2, MAP_H - 2):
        row = y * MAP_W
        for x in range(2, MAP_W - 2):
            ii = row + x
            if (road_bits[ii] & 0x0F) != 0 and road_brick[ii] and not road_asphalt[ii]:
                lat_r, lon_r = tile_to_latlon(x, y)
                if not (52.331 <= lat_r <= 52.344 and 4.862 <= lon_r <= 4.885):
                    arch_facing[ii] |= AF_BRICK_ROAD

    # 9. Coarse 64x64 district style grid for future town growth
    district_grid = bytearray(64 * 64)
    step_dg = MAP_W // 64
    for gy in range(64):
        for gx in range(64):
            lat_c, lon_c = tile_to_latlon(gx * step_dg + step_dg // 2, gy * step_dg + step_dg // 2)
            district_grid[gy * 64 + gx] = district_style_at(lat_c, lon_c)

    # 10. Generate 128x128 RGB minimap preview for New Game UI
    preview = bytearray(PREVIEW_W * PREVIEW_H * 3)
    step_pv = MAP_W // PREVIEW_W
    for py in range(PREVIEW_H):
        for px in range(PREVIEW_W):
            tx0, ty0 = px * step_pv, py * step_pv
            r = g = b = 0
            for oy in range(step_pv):
                for ox in range(step_pv):
                    ii = idx(tx0 + ox, ty0 + oy)
                    t = terrain[ii]
                    if (road_bits[ii] & 0x0F) != 0:
                        cr, cg, cb = (196, 198, 204) if (road_bits[ii] & RB_FLAG_HIGHWAY) else (130, 134, 142)
                    elif t == T_SEA:
                        cr, cg, cb = (20, 62, 114)
                    elif t == T_RIVER:
                        cr, cg, cb = (38, 108, 158)
                    elif t == T_CANAL:
                        cr, cg, cb = (52, 128, 174)
                    elif t == T_TREES:
                        cr, cg, cb = (56, 122, 62)
                    elif t == T_PLAZA:
                        role = arch_facing[ii] & 0x0F
                        if role == PLAZA_ROLE_POND:
                            cr, cg, cb = (84, 186, 224)
                        elif role == PLAZA_ROLE_LAWN:
                            cr, cg, cb = (96, 178, 84)
                        else:
                            cr, cg, cb = (226, 218, 196)
                    elif t == T_FIELDS:
                        cr, cg, cb = (128, 162, 82)
                    elif building_hint[ii] != 0:
                        st = arch_style[ii]
                        if st == ARCH_CANAL_HOUSE:
                            cr, cg, cb = (176, 106, 78)
                        elif st == ARCH_ZUIDAS_MODERN:
                            cr, cg, cb = (126, 156, 186)
                        else:
                            cr, cg, cb = (162, 122, 92)
                    else:
                        cr, cg, cb = (92, 146, 82)
                    r += cr; g += cg; b += cb
            oi = (py * PREVIEW_W + px) * 3
            preview[oi] = r >> 6
            preview[oi + 1] = g >> 6
            preview[oi + 2] = b >> 6

    # 11. Serialize binary payload
    payload = bytearray()
    payload.extend(height)
    payload.extend(terrain)
    payload.extend(road_bits)
    payload.extend(arch_style)
    payload.extend(arch_facing)
    payload.extend(building_hint)
    payload.extend(district_grid)
    for tx, ty, pop, is_city, name in town_recs:
        nb = name.encode("utf-8")
        payload.extend(struct.pack("<HHI BB", tx, ty, pop, is_city, len(nb)))
        payload.extend(nb)
    for bx0, by0, bx1, by1, axis, bstyle in bridges:
        payload.extend(struct.pack("<HHHH BB", bx0, by0, bx1, by1, axis, bstyle))
    for lx, ly, w, h, lm_id, facing, style in landmark_recs:
        payload.extend(struct.pack("<HH BBBBB", lx, ly, w, h, lm_id, facing, style))
    for ix, iy, itype in industry_recs:
        payload.extend(struct.pack("<HH B", ix, iy, itype))

    raw_payload = bytes(payload)
    comp_payload = zlib.compress(raw_payload, level=9)

    cam_tx, cam_ty = project_tile(LAT0, LON0)
    header = struct.pack(
        "<4sHHHHHHHHHHHHHII14s",
        b"OMAP",
        1,  # version
        0,  # flags
        MAP_W,
        MAP_H,
        DEFAULT_START_YEAR,
        cam_tx,
        cam_ty,
        len(town_recs),
        len(bridges),
        len(landmark_recs),
        len(industry_recs),
        PREVIEW_W,
        PREVIEW_H,
        len(raw_payload),
        len(comp_payload),
        b"\x00" * 14,
    )
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(header)
        f.write(preview)
        f.write(comp_payload)

    n_roads = sum(1 for v in road_bits if (v & 0x0F) != 0)
    n_houses = sum(1 for v in building_hint if v != 0)
    n_canals = sum(1 for v in terrain if v == T_CANAL)
    n_rivers = sum(1 for v in terrain if v == T_RIVER)
    print(
        f"Wrote {out_path} ({(len(header)+len(preview)+len(comp_payload))//1024} KB): "
        f"towns={len(town_recs)} bridges={len(bridges)} landmarks={len(landmark_recs)} "
        f"industries={len(industry_recs)} roads={n_roads} houses={n_houses} "
        f"canals={n_canals} rivers={n_rivers}"
    )


def do_verify(omap_path, debug_png):
    with open(omap_path, "rb") as f:
        data = f.read()
    magic, ver, flags, w, h, year, ctx, cty, n_town, n_br, n_lm, n_ind, pw, ph, raw_len, comp_len, _ = struct.unpack(
        "<4sHHHHHHHHHHHHHII14s", data[:52]
    )
    assert magic == b"OMAP" and ver == 1, (magic, ver)
    assert w == 1024 and h == 1024, (w, h)
    prev_off = 52
    prev_end = prev_off + pw * ph * 3
    payload = zlib.decompress(data[prev_end:prev_end + comp_len])
    assert len(payload) == raw_len, (len(payload), raw_len)

    n = w * h
    pos = 0
    height = payload[pos:pos + n]; pos += n
    terrain = payload[pos:pos + n]; pos += n
    road_bits = payload[pos:pos + n]; pos += n
    arch_style = payload[pos:pos + n]; pos += n
    arch_facing = payload[pos:pos + n]; pos += n
    building_hint = payload[pos:pos + n]; pos += n
    pos += 64 * 64  # district_grid

    towns = []
    for _ in range(n_town):
        tx, ty, pop, is_city, nlen = struct.unpack("<HHI BB", payload[pos:pos + 10]); pos += 10
        nm = payload[pos:pos + nlen].decode("utf-8"); pos += nlen
        assert 2 <= tx < w - 2 and 2 <= ty < h - 2
        assert not is_water(terrain[ty * w + tx]), f"Town {nm} on water!"
        towns.append((tx, ty, pop, is_city, nm))

    bridges = []
    for _ in range(n_br):
        bx0, by0, bx1, by1, axis, bstyle = struct.unpack("<HHHH BB", payload[pos:pos + 10]); pos += 10
        assert not is_water(terrain[by0 * w + bx0]) and not is_water(terrain[by1 * w + bx1]), (bx0, by0, bx1, by1)
        bridges.append((bx0, by0, bx1, by1, axis, bstyle))

    landmarks = []
    for _ in range(n_lm):
        lx, ly, lw, lh, lm_id, facing, style = struct.unpack("<HH BBBBB", payload[pos:pos + 9]); pos += 9
        for oy in range(lh):
            for ox in range(lw):
                assert not is_water(terrain[(ly + oy) * w + (lx + ox)]), f"Landmark {lm_id} on water!"
        landmarks.append((lx, ly, lw, lh, lm_id, facing, style))

    # Render full 1024x1024 RGB PNG for visual inspection
    rgb = bytearray(w * h * 3)
    for y in range(h):
        for x in range(w):
            ii = y * w + x
            t = terrain[ii]
            if (road_bits[ii] & 0x0F) != 0:
                if (road_bits[ii] & RB_FLAG_HIGHWAY):
                    cr, cg, cb = (242, 224, 152)
                elif (arch_facing[ii] & AF_BRICK_ROAD):
                    cr, cg, cb = (216, 152, 132)
                else:
                    cr, cg, cb = (206, 208, 214)
            elif t == T_SEA:
                cr, cg, cb = (18, 56, 108)
            elif t == T_RIVER:
                cr, cg, cb = (38, 114, 168)
            elif t == T_CANAL:
                cr, cg, cb = (56, 152, 204)
            elif t == T_TREES:
                cr, cg, cb = (44, 118, 54)
            elif t == T_PLAZA:
                role = arch_facing[ii] & 0x0F
                if role == PLAZA_ROLE_POND:
                    cr, cg, cb = (84, 186, 224)
                elif role == PLAZA_ROLE_LAWN:
                    cr, cg, cb = (96, 178, 84)
                else:
                    cr, cg, cb = (226, 218, 196)
            elif t == T_FIELDS:
                cr, cg, cb = (128, 168, 84)
            elif building_hint[ii] != 0:
                st = arch_style[ii]
                if st == ARCH_CANAL_HOUSE:
                    cr, cg, cb = (188, 92, 62)
                elif st == ARCH_ZUIDAS_MODERN:
                    cr, cg, cb = (92, 162, 214)
                elif st == ARCH_AMSTERDAM_SCH:
                    cr, cg, cb = (196, 126, 72)
                elif st == ARCH_ZAAN_TIMBER:
                    cr, cg, cb = (64, 148, 96)
                else:
                    cr, cg, cb = (164, 134, 108)
            else:
                cr, cg, cb = (92, 150, 82)
            oi = ii * 3
            rgb[oi] = cr; rgb[oi + 1] = cg; rgb[oi + 2] = cb

    # Highlight bridges bright cyan & landmarks bright magenta-gold
    for bx0, by0, bx1, by1, axis, bstyle in bridges:
        col = (255, 255, 255) if bstyle == 1 else (255, 210, 60)
        dx = 1 if bx1 > bx0 else 0
        dy = 1 if by1 > by0 else 0
        cx, cy = bx0, by0
        while True:
            oi = (cy * w + cx) * 3
            rgb[oi], rgb[oi + 1], rgb[oi + 2] = col
            if (cx, cy) == (bx1, by1):
                break
            cx += dx; cy += dy
    for lx, ly, lw, lh, lm_id, facing, style in landmarks:
        for oy in range(lh):
            for ox in range(lw):
                oi = ((ly + oy) * w + (lx + ox)) * 3
                rgb[oi], rgb[oi + 1], rgb[oi + 2] = (255, 48, 168)

    # Verify inner-city canals never exceed 2 tiles wide
    max_inner_w = 0
    for y in range(2, h - 2):
        for x in range(2, w - 2):
            if not is_water(terrain[y * w + x]):
                continue
            lat_c, lon_c = tile_to_latlon(x, y)
            if not is_inner_canal_zone(lat_c, lon_c):
                continue
            hr = 1
            xx = x - 1
            while xx >= 0 and is_water(terrain[y * w + xx]):
                hr += 1; xx -= 1
            xx = x + 1
            while xx < w and is_water(terrain[y * w + xx]):
                hr += 1; xx += 1
            vr = 1
            yy = y - 1
            while yy >= 0 and is_water(terrain[yy * w + x]):
                vr += 1; yy -= 1
            yy = y + 1
            while yy < h and is_water(terrain[yy * w + x]):
                vr += 1; yy += 1
            mw = min(hr, vr)
            if mw > max_inner_w:
                max_inner_w = mw
    print(f"Inner-city max canal width: {max_inner_w}")
    assert max_inner_w <= 2, f"Inner-city canal wider than 2 tiles: {max_inner_w}"

    # Verify exact axial road + bridge connectivity across map and city center
    _vdirs = ((RB_NW, 0, -1, RB_SE), (RB_SW, 1, 0, RB_NE), (RB_SE, 0, 1, RB_NW), (RB_NE, -1, 0, RB_SW))
    _vramp_axis = {}
    for bx0, by0, bx1, by1, axis, _ in bridges:
        _vramp_axis[(bx0, by0)] = axis
        _vramp_axis[(bx1, by1)] = axis
    _vadj = collections.defaultdict(list)
    _vnodes = set()
    for y in range(h):
        for x in range(w):
            b = road_bits[y * w + x] & 0x0F
            if b == 0:
                continue
            _vnodes.add((x, y))
            if (x, y) in _vramp_axis:
                continue
            for bit, dx, dy, obit in _vdirs:
                if (b & bit) == 0:
                    continue
                nx, ny = x + dx, y + dy
                if not (0 <= nx < w and 0 <= ny < h):
                    continue
                if (nx, ny) in _vramp_axis:
                    step_ax = 0 if dx != 0 else 1
                    if _vramp_axis[(nx, ny)] == step_ax and (road_bits[ny * w + nx] & obit):
                        _vadj[(x, y)].append((nx, ny))
                elif road_bits[ny * w + nx] & obit:
                    _vadj[(x, y)].append((nx, ny))
    for bx0, by0, bx1, by1, axis, _ in bridges:
        _vnodes.add((bx0, by0)); _vnodes.add((bx1, by1))
        _vadj[(bx0, by0)].append((bx1, by1))
        _vadj[(bx1, by1)].append((bx0, by0))
        dx = 1 if bx1 > bx0 else (-1 if bx1 < bx0 else 0)
        dy = 1 if by1 > by0 else (-1 if by1 < by0 else 0)
        b0_out = RB_NE if axis == 0 else RB_NW
        b1_out = RB_SW if axis == 0 else RB_SE
        ax0, ay0 = bx0 - dx, by0 - dy
        ax1, ay1 = bx1 + dx, by1 + dy
        if 0 <= ax0 < w and 0 <= ay0 < h and (road_bits[by0 * w + bx0] & b0_out) and (road_bits[ay0 * w + ax0] & b1_out):
            _vadj[(bx0, by0)].append((ax0, ay0)); _vadj[(ax0, ay0)].append((bx0, by0))
        if 0 <= ax1 < w and 0 <= ay1 < h and (road_bits[by1 * w + bx1] & b1_out) and (road_bits[ay1 * w + ax1] & b0_out):
            _vadj[(bx1, by1)].append((ax1, ay1)); _vadj[(ax1, ay1)].append((bx1, by1))
    _vvis = set()
    _vcomps = []
    for st in _vnodes:
        if st in _vvis:
            continue
        q = collections.deque([st]); _vvis.add(st); c = []
        while q:
            u = q.popleft(); c.append(u)
            for v in _vadj.get(u, ()):
                if v not in _vvis:
                    _vvis.add(v); q.append(v)
        _vcomps.append(c)
    _vcomps.sort(key=len, reverse=True)
    _cc_comps = [c for c in _vcomps if any(is_city_center_ll(*tile_to_latlon(x, y)) for x, y in c)]
    _min_len = min(len(c) for c in _vcomps) if _vcomps else 0
    _n_brick = sum(1 for i in range(n) if (road_bits[i] & 0x0F) != 0 and (arch_facing[i] & AF_BRICK_ROAD) != 0)
    _n_asph = sum(1 for i in range(n) if (road_bits[i] & 0x0F) != 0 and (arch_facing[i] & AF_BRICK_ROAD) == 0)
    print(f"Road surfaces: brick={_n_brick}, asphalt={_n_asph}")
    print(f"Road components: total={len(_vcomps)}, city_center={len(_cc_comps)}, main_size={len(_vcomps[0])}, min_size={_min_len}")
    assert len(_cc_comps) == 1, f"City center roads not fully connected ({len(_cc_comps)} components)!"
    assert _min_len >= 6, f"Found loose road fragment of size {_min_len}!"
    assert _n_brick > 0, "Expected Dutch red brick (klinker) streets in inner city!"

    # Verify all 19 dedicated real-world squares (pleinen) are present with >= 8 tiles each
    sq_counts = collections.Counter()
    for i in range(n):
        if terrain[i] == T_PLAZA and (arch_facing[i] & AF_PLAZA_TILE) != 0:
            sq_counts[arch_style[i]] += 1
    print(f"Squares (T_PLAZA total={sum(sq_counts.values())}, count={len(sq_counts)}/{len(SQUARE_NAMES)}):")
    for sq_id in sorted(SQUARE_NAMES.keys()):
        cnt = sq_counts.get(sq_id, 0)
        print(f"  sq={sq_id:2d} {SQUARE_NAMES[sq_id]:22s}: {cnt:3d} tiles")
        assert cnt >= 8, f"Square {SQUARE_NAMES[sq_id]} (id={sq_id}) has only {cnt} tiles (< 8)!"

    n_diag_houses = sum(1 for i in range(n) if building_hint[i] != 0 and (arch_facing[i] & AF_DIAG_FACING) != 0)
    print(f"Diagonal 45° houses: {n_diag_houses}")
    assert n_diag_houses >= 15000, f"Expected >= 15000 diagonal 45° houses, got {n_diag_houses}!"

    # Verify Beursplein <-> Dam Square <-> Rokin form a continuous connected spine (Manhattan dist <= 2)
    def _sq_coords(target_id):
        return [(i % w, i // w) for i in range(n) if terrain[i] == T_PLAZA and (arch_facing[i] & AF_PLAZA_TILE) != 0 and arch_style[i] == target_id]

    def _lm_coords(lm_rec):
        lx, ly, lw, lh, _, _, _ = lm_rec
        return [(lx + ox, ly + oy) for oy in range(lh) for ox in range(lw)]

    def _min_manhattan(a, b):
        return min(abs(x0 - x1) + abs(y0 - y1) for x0, y0 in a for x1, y1 in b)

    dam_tiles = _sq_coords(SQ_DAM)
    okp_tiles = _sq_coords(SQ_OUDEKERKSPLEIN)
    d_sd = _min_manhattan(_sq_coords(SQ_STATIONSPLEIN), _sq_coords(SQ_DAMRAK))
    d_db = _min_manhattan(_sq_coords(SQ_DAMRAK), _sq_coords(SQ_BEURSPLEIN))
    d_bd = _min_manhattan(_sq_coords(SQ_BEURSPLEIN), dam_tiles)
    d_dr = _min_manhattan(dam_tiles, _sq_coords(SQ_ROKIN))
    print(f"Spine adjacency: Stationsplein<->Damrak={d_sd}, Damrak<->Beursplein={d_db}, Beursplein<->Dam={d_bd}, Dam<->Rokin={d_dr}")
    assert d_db <= 2, f"Damrak does not connect to Beursplein (dist={d_db})!"
    assert d_bd <= 2, f"Beursplein does not connect to Dam Square (dist={d_bd})!"
    assert d_dr <= 2, f"Dam Square does not connect to Rokin (dist={d_dr})!"
    bvb = [lm for lm in landmarks if lm[4] == LM_BEURS_BERLAGE]
    assert bvb and bvb[0][2] == 3 and bvb[0][3] == 4, f"Expected 3x4 Beurs van Berlage, got {bvb}"
    pal = [lm for lm in landmarks if lm[4] == LM_ROYAL_PALACE]
    assert pal and pal[0][2] == 3 and pal[0][3] == 4, f"Expected 3x4 Royal Palace, got {pal}"
    nk = [lm for lm in landmarks if lm[4] == LM_NIEUWE_KERK]
    assert nk and nk[0][2] == 3 and nk[0][3] == 2, f"Expected 3x2 Nieuwe Kerk, got {nk}"
    ok = [lm for lm in landmarks if lm[4] == LM_OUDE_KERK]
    assert ok and ok[0][2] == 3 and ok[0][3] == 3, f"Expected 3x3 Oude Kerk, got {ok}"
    d_pal_dam = _min_manhattan(_lm_coords(pal[0]), dam_tiles)
    d_nk_dam = _min_manhattan(_lm_coords(nk[0]), dam_tiles)
    d_ok_okp = _min_manhattan(_lm_coords(ok[0]), okp_tiles)
    print(f"Landmark-Square adjacency: RoyalPalace<->Dam={d_pal_dam}, NieuweKerk<->Dam={d_nk_dam}, OudeKerk<->Oudekerksplein={d_ok_okp}")
    assert d_pal_dam == 1, f"Royal Palace is not directly adjacent to Dam Square (dist={d_pal_dam})!"
    assert d_nk_dam == 1, f"Nieuwe Kerk is not directly adjacent to Dam Square (dist={d_nk_dam})!"
    assert d_ok_okp == 1, f"Oude Kerk is not directly adjacent to Oudekerksplein (dist={d_ok_okp})!"

    # Verify all 14 iconic Zuidas highrise landmarks & dimensions
    zuidas_ids = {
        LM_ABN_AMRO_HQ, LM_ZUIDAS_VALLEY, LM_THE_ROCK, LM_ITO_TOWER, LM_SYMPHONY_TOWERS,
        LM_VINOLY_TOWER, LM_WTC_AMSTERDAM, LM_UNSTUDIO_TOWER, LM_NEW_AMSTERDAM, LM_THE_EDGE,
        LM_AKZONOBEL_HQ, LM_GERSHWIN_TOWERS, LM_BEETHOVEN_400, LM_STATION_ZUID,
    }
    zuidas_lms = {lm[4]: lm for lm in landmarks if lm[4] in zuidas_ids}
    print(f"Zuidas skyline landmarks placed: {len(zuidas_lms)}/{len(zuidas_ids)}")
    assert len(zuidas_lms) == len(zuidas_ids), f"Missing Zuidas landmarks: {zuidas_ids - set(zuidas_lms.keys())}"
    assert zuidas_lms[LM_ABN_AMRO_HQ][2:4] == (3, 3), f"Expected 3x3 ABN AMRO HQ, got {zuidas_lms[LM_ABN_AMRO_HQ]}"
    assert zuidas_lms[LM_ZUIDAS_VALLEY][2:4] == (3, 3), f"Expected 3x3 The Valley, got {zuidas_lms[LM_ZUIDAS_VALLEY]}"
    assert zuidas_lms[LM_THE_ROCK][2:4] == (2, 2), f"Expected 2x2 The Rock, got {zuidas_lms[LM_THE_ROCK]}"
    assert zuidas_lms[LM_WTC_AMSTERDAM][2:4] == (3, 2), f"Expected 3x2 WTC Amsterdam, got {zuidas_lms[LM_WTC_AMSTERDAM]}"
    assert zuidas_lms[LM_STATION_ZUID][2:4] == (4, 1), f"Expected 4x1 Station Zuid, got {zuidas_lms[LM_STATION_ZUID]}"

    # Verify Museumplein unified park (5 museum/concert landmarks) and Muntplein (2x2 De Munt)
    mp_tiles = _sq_coords(SQ_MUSEUMPLEIN)
    munt_tiles = _sq_coords(SQ_MUNTPLEIN)
    assert len(mp_tiles) >= 180, f"Expected unified Museumplein >= 180 tiles, got {len(mp_tiles)}"
    assert len(munt_tiles) >= 16, f"Expected Muntplein >= 16 tiles, got {len(munt_tiles)}"
    lm_by_id = {lm[4]: lm for lm in landmarks}
    for mname, lid, exp_wh in (
        ("Rijksmuseum", LM_RIJKSMUSEUM, (6, 2)),
        ("Van Gogh Museum", LM_VAN_GOGH, (2, 3)),
        ("Stedelijk Museum", LM_STEDELIJK_MUSEUM, (3, 2)),
        ("Concertgebouw", LM_CONCERTGEBOUW, (3, 2)),
        ("Moco Museum", LM_MOCO_MUSEUM, (2, 1)),
    ):
        assert lid in lm_by_id and lm_by_id[lid][2:4] == exp_wh, f"{mname} mismatch: {lm_by_id.get(lid)}"
        dm = _min_manhattan(_lm_coords(lm_by_id[lid]), mp_tiles)
        print(f"  Museumplein adjacency {mname:18s}: dist={dm}")
        assert dm <= 2, f"{mname} is not adjacent to Museumplein (dist={dm})!"
    assert LM_MUNTTOREN in lm_by_id and lm_by_id[LM_MUNTTOREN][2:4] == (2, 2), f"Munttoren mismatch: {lm_by_id.get(LM_MUNTTOREN)}"
    d_munt = _min_manhattan(_lm_coords(lm_by_id[LM_MUNTTOREN]), munt_tiles)
    print(f"  Muntplein adjacency Munttoren       : dist={d_munt}")
    assert d_munt == 1, f"Munttoren is not directly adjacent to Muntplein (dist={d_munt})!"

    # Verify all 6 new parks/areas and all 22 new Amsterdam buildings (78..99) are within <= 12 tiles of GPS target
    assert sq_counts.get(SQ_VONDELPARK, 0) >= 200, f"Vondelpark too small: {sq_counts.get(SQ_VONDELPARK, 0)}"
    assert sq_counts.get(SQ_OOSTERPARK, 0) >= 120, f"Oosterpark too small: {sq_counts.get(SQ_OOSTERPARK, 0)}"
    assert sq_counts.get(SQ_WESTERPARK, 0) >= 120, f"Westerpark too small: {sq_counts.get(SQ_WESTERPARK, 0)}"
    assert sq_counts.get(SQ_NDSM_WERF, 0) >= 50, f"NDSM Werf too small: {sq_counts.get(SQ_NDSM_WERF, 0)}"
    assert sq_counts.get(SQ_ALBERT_CUYPMARKT, 0) >= 25, f"Albert Cuypmarkt too small: {sq_counts.get(SQ_ALBERT_CUYPMARKT, 0)}"
    assert sq_counts.get(SQ_BEGIJNHOF, 0) >= 16, f"Begijnhof too small: {sq_counts.get(SQ_BEGIJNHOF, 0)}"
    new_spec = {rec[5]: rec for rec in LANDMARKS if 78 <= rec[5] <= 99}
    assert len(new_spec) == 22, f"Expected 22 new landmark specs, got {len(new_spec)}"
    for lid, rec in sorted(new_spec.items()):
        assert lid in lm_by_id, f"Missing landmark {rec[0]} (id={lid})!"
        tx, ty = project_tile(rec[1], rec[2])
        lx, ly, lw, lh, _, _, _ = lm_by_id[lid]
        assert (lw, lh) == (rec[3], rec[4]), f"Size mismatch for {rec[0]}: {(lw, lh)} != {(rec[3], rec[4])}"
        mdist = abs(lx - tx) + abs(ly - ty)
        assert mdist <= 12, f"{rec[0]} displaced too far from GPS ({tx},{ty}) -> ({lx},{ly}), dist={mdist}!"
    print(f"All 22 new Amsterdam buildings (78..99) verified within <= 12 tiles of exact GPS target!")

    ext100_spec = {rec[5]: rec for rec in LANDMARKS if 106 <= rec[5] <= 205}
    assert len(ext100_spec) == 100, f"Expected 100 extended landmark specs, got {len(ext100_spec)}"
    max_ext_disp = 0
    for lid, rec in sorted(ext100_spec.items()):
        assert lid in lm_by_id, f"Missing landmark {rec[0]} (id={lid})!"
        tx, ty = project_tile(rec[1], rec[2])
        lx, ly, lw, lh, _, _, _ = lm_by_id[lid]
        assert (lw, lh) == (rec[3], rec[4]), f"Size mismatch for {rec[0]}: {(lw, lh)} != {(rec[3], rec[4])}"
        mdist = abs(lx - tx) + abs(ly - ty)
        if mdist > max_ext_disp:
            max_ext_disp = mdist
        assert mdist <= 12, f"{rec[0]} displaced too far from GPS ({tx},{ty}) -> ({lx},{ly}), dist={mdist}!"
    print(f"All 100 new Amsterdam buildings (106..205) verified within <= 12 tiles of exact GPS target (max={max_ext_disp})!")

    # Verify Damrak authentic street facades & 4 hero boulevard landmarks (206..209)
    damrak_spec = {rec[5]: rec for rec in LANDMARKS if 206 <= rec[5] <= 209}
    assert len(damrak_spec) == 4, f"Expected 4 Damrak hero landmarks, got {len(damrak_spec)}"
    for lid, rec in sorted(damrak_spec.items()):
        assert lid in lm_by_id, f"Missing Damrak landmark {rec[0]} (id={lid})!"
        tx, ty = project_tile(rec[1], rec[2])
        lx, ly, lw, lh, _, _, _ = lm_by_id[lid]
        assert (lw, lh) == (rec[3], rec[4]), f"Size mismatch for {rec[0]}: {(lw, lh)} != {(rec[3], rec[4])}"
        mdist = abs(lx - tx) + abs(ly - ty)
        assert mdist <= 4, f"{rec[0]} displaced too far from Damrak GPS ({tx},{ty}) -> ({lx},{ly}), dist={mdist}!"
    n_dance = sum(1 for i in range(w * h) if arch_style[i] == ARCH_DAMRAK_DANCING and building_hint[i] != 0)
    n_blvd = sum(1 for i in range(w * h) if arch_style[i] == ARCH_DAMRAK_BOULEVARD and building_hint[i] != 0)
    print(f"Damrak facades: DancingHouses={n_dance}, WestBoulevard={n_blvd}, hero_landmarks=4/4")
    assert n_dance >= 18, f"Expected >= 18 Damrak Dancing Houses tiles, got {n_dance}"
    assert n_blvd >= 35, f"Expected >= 35 Damrak West Boulevard tiles, got {n_blvd}"
    stray_damrak = 0
    for py in range(481, 491):
        dam_x = [x for x in range(525, 546) if terrain[py * w + x] == T_PLAZA and arch_style[py * w + x] == SQ_DAMRAK]
        wat_x = [x for x in range(535, 548) if is_water(terrain[py * w + x])]
        if dam_x and wat_x:
            for xx in range(max(dam_x) + 1, min(wat_x)):
                if building_hint[py * w + xx] != 0:
                    stray_damrak += 1
    assert stray_damrak == 0, f"Found {stray_damrak} stray blocking houses between SQ_DAMRAK and water!"

    # Verify all 16 Overhoeks landmarks (210..225) and waterfront residential infill style
    oh_spec = {rec[5]: rec for rec in LANDMARKS if 210 <= rec[5] <= 225}
    assert len(oh_spec) == 16, f"Expected 16 Overhoeks landmarks, got {len(oh_spec)}"
    max_oh_disp = 0
    for lid, rec in sorted(oh_spec.items()):
        assert lid in lm_by_id, f"Missing Overhoeks landmark {rec[0]} (id={lid})!"
        tx, ty = project_tile(rec[1], rec[2])
        lx, ly, lw, lh, _, _, _ = lm_by_id[lid]
        assert (lw, lh) == (rec[3], rec[4]), f"Size mismatch for {rec[0]}: {(lw, lh)} != {(rec[3], rec[4])}"
        mdist = abs(lx - tx) + abs(ly - ty)
        if mdist > max_oh_disp:
            max_oh_disp = mdist
        assert mdist <= 4, f"{rec[0]} displaced too far from Overhoeks GPS ({tx},{ty}) -> ({lx},{ly}), dist={mdist}!"
    n_oh = sum(1 for i in range(w * h) if arch_style[i] == ARCH_OVERHOEKS and building_hint[i] != 0)
    print(f"Overhoeks: landmarks=16/16 (max_disp={max_oh_disp}), waterfront_infill={n_oh}")
    assert n_oh >= 250, f"Expected >= 250 Overhoeks waterfront infill tiles, got {n_oh}"

    # Check House:Road balance across key inner-city districts
    districts = [
        ("Jordaan", 52.3690, 4.8740, 52.3790, 4.8870, True),
        ("Grachtengordel W", 52.3650, 4.8800, 52.3760, 4.8920, True),
        ("Centrum / Wallen", 52.3690, 4.8910, 52.3780, 4.9040, True),
        ("De Pijp", 52.3500, 4.8840, 52.3590, 4.9060, True),
        ("Oud-West", 52.3580, 4.8620, 52.3700, 4.8790, False),
    ]
    print("District House:Road balance:")
    for dname, lat0, lon0, lat1, lon1, req in districts:
        x_a, y_b = project_tile(lat0, lon0)
        x_b, y_a = project_tile(lat1, lon1)
        x_lo, x_hi = max(2, min(x_a, x_b)), min(w - 2, max(x_a, x_b))
        y_lo, y_hi = max(2, min(y_a, y_b)), min(h - 2, max(y_a, y_b))
        n_rd = n_hs = n_wt = n_tot = 0
        for yy in range(y_lo, y_hi):
            row = yy * w
            for xx in range(x_lo, x_hi):
                ii = row + xx
                n_tot += 1
                if (road_bits[ii] & 0x0F) != 0:
                    n_rd += 1
                elif building_hint[ii] != 0:
                    n_hs += 1
                elif is_water(terrain[ii]):
                    n_wt += 1
        hr = (n_hs / n_rd) if n_rd > 0 else 0.0
        print(f"  {dname:18s}: roads={n_rd:4d} ({100.0*n_rd/max(1,n_tot):4.1f}%), houses={n_hs:4d} ({100.0*n_hs/max(1,n_tot):4.1f}%), water={n_wt:4d}, H:R={hr:.2f}")
        if req:
            assert hr >= 1.2, f"District {dname} has low House:Road ratio ({hr:.2f} < 1.2)"
        if dname == "Centrum / Wallen":
            assert n_rd >= 900, f"Centrum / Wallen lost street grid (roads={n_rd} < 900)"

    write_png_rgb(debug_png, w, h, rgb)
    assert len(landmarks) == len(LANDMARKS), f"Expected {len(LANDMARKS)} placed landmarks, got {len(landmarks)}"
    print(f"VERIFIED OK: {omap_path} -> towns={n_town}, bridges={n_br}, landmarks={n_lm}, industries={n_ind}, debug_png={debug_png}")
    # Also write a 1:1 320x320 crop of inner Amsterdam canal ring centered on Dam Square (352..672)
    crop_path = debug_png.replace(".png", "_centrum.png")
    cw, ch = 320, 320
    x0, y0 = 352, 352
    crop = bytearray(cw * ch * 3)
    for y in range(ch):
        si = ((y0 + y) * w + x0) * 3
        di = (y * cw) * 3
        crop[di:di + cw * 3] = rgb[si:si + cw * 3]
    write_png_rgb(crop_path, cw, ch, crop)
    print(f"CENTRUM CROP: {crop_path}")
    for tx, ty, pop, is_city, nm in towns:
        print(f"  town {nm:15s} ({tx:3d}, {ty:3d}) pop={pop} city={is_city}")
    has_mb = any(b[5] == 1 for b in bridges)
    print(f"  Magere Brug present: {has_mb}")
    for b in bridges:
        if b[5] == 1:
            print(f"  Magere Brug coords: ({b[0]}, {b[1]}) -> ({b[2]}, {b[3]})")
    for lx, ly, lw, lh, lm_id, facing, style in landmarks:
        print(f"  landmark id={lm_id:2d} ({lx:3d}, {ly:3d}) {lw}x{lh}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fetch", action="store_true")
    ap.add_argument("--build", action="store_true")
    ap.add_argument("--verify", action="store_true")
    ap.add_argument("--cache-dir", default=DEFAULT_CACHE_DIR)
    ap.add_argument("--out", default=OUT_OMAP)
    ap.add_argument("--debug-png", default=DEBUG_PNG)
    args = ap.parse_args()
    if args.fetch:
        do_fetch(args.cache_dir)
    if args.build:
        do_build(args.cache_dir, args.out)
    if args.verify:
        do_verify(args.out, args.debug_png)


if __name__ == "__main__":
    main()
