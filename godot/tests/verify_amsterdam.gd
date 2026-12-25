extends SceneTree

var frames := 0
var sf := 0
var stage := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var new_game_panel: Control = null
var main_menu: Control = null
var shot_dir := ""

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_AMSTERDAM_SHOTS")

func _save_shot(fname: String, full_ui: bool = false) -> void:
	if DisplayServer.get_name() == "headless" or shot_dir == "":
		return
	DirAccess.make_dir_recursive_absolute(shot_dir)
	var img: Image = get_root().get_texture().get_image() if full_ui else subvp.get_texture().get_image()
	if img != null and not img.is_empty():
		var p := shot_dir.path_join(fname)
		img.save_png(p)
		print("AMS_SHOT:", p)

func _assert_ok(cond: bool, msg: String) -> void:
	if not cond:
		push_error("VERIFY_AMSTERDAM_FAILED: " + msg)
		if openttd != null:
			openttd.stop_game()
		quit(1)

func _process(_delta: float) -> bool:
	frames += 1
	sf += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		main_node = packed.instantiate()
		openttd = main_node.get_node("OpenTTDGame")
		openttd.extra_args = PackedStringArray(["-m", "null"])
		root.add_child(main_node)
		world_3d = main_node.get_node("WorldViewportContainer/WorldViewport/OpenTTDWorld3D")
		subvp = main_node.get_node("WorldViewportContainer/WorldViewport")
		new_game_panel = main_node.get_node("NewGamePanel")
		main_menu = main_node.get_node("MainMenu")
		return false

	if world_3d == null or openttd == null:
		return false

	if stage == 0 and openttd.is_running() and sf >= 25:
		var maps: Array = openttd.get_preset_maps()
		print("AMS_PRESETS:", maps.size())
		_assert_ok(maps.size() >= 1, "preset catalog should not be empty")
		var m0: Dictionary = maps[0]
		_assert_ok(String(m0.get("id", "")) == "amsterdam_1024", "first preset should be amsterdam_1024")
		_assert_ok(bool(m0.get("available", false)), "amsterdam_1024.omap should be available")
		var prev: Image = openttd.get_preset_map_preview("amsterdam_1024")
		_assert_ok(prev != null and prev.get_width() == 128 and prev.get_height() == 128, "preview should be 128x128")
		# Open modern New Game panel and suppress main menu card
		main_menu.set_suppressed(true)
		new_game_panel.open_panel()
		stage = 1
		sf = 0
	elif stage == 1 and sf >= 12:
		_save_shot("01_new_game_panel.png", true)
		var ok: bool = openttd.start_preset_map("amsterdam_1024", 1990, 3)
		_assert_ok(ok, "start_preset_map(amsterdam_1024) failed")
		stage = 2
		sf = 0
	elif stage == 2 and sf >= 45:
		var stats: Dictionary = world_3d.get_stats()
		print("AMS_STATS:", stats)
		_assert_ok(bool(stats.get("world_ready", false)), "world_ready should be true")
		_assert_ok(int(stats.get("map_size_x", 0)) == 1024 and int(stats.get("map_size_y", 0)) == 1024, "map must be 1024x1024")
		world_3d.set_season_override(0.54) # Summer
		# Dam Square / Grachtengordel aerial overview
		world_3d.jump_to_tile(512, 512)
		world_3d.set_camera_angles(45.0, 42.0, 38.0)
		stage = 3
		sf = 0
	elif stage == 3 and sf >= 26:
		_save_shot("02_canal_ring_aerial.png")
		# Westerkerk / Prinsengracht red-brick canal quays & gabled houses close-up
		world_3d.jump_to_tile(464, 500)
		world_3d.set_camera_angles(35.0, 30.0, 14.0)
		stage = 4
		sf = 0
	elif stage == 4 and sf >= 24:
		_save_shot("03_canal_street_closeup.png")
		# Monumental 6x2 Amsterdam Centraal Station + Stationsplein
		world_3d.jump_to_tile(553, 463)
		world_3d.set_camera_angles(25.0, 30.0, 20.0)
		stage = 5
		sf = 0
	elif stage == 5 and sf >= 24:
		_save_shot("04_dam_centraal_closeup.png")
		# Unified Museumplein park framed by 6x2 Rijksmuseum, Moco, 2x3 Van Gogh, 3x2 Stedelijk & 3x2 Concertgebouw
		world_3d.jump_to_tile(466, 628)
		world_3d.set_camera_angles(30.0, 28.0, 27.0)
		stage = 6
		sf = 0
	elif stage == 6 and sf >= 24:
		_save_shot("05_museumplein_vondelpark.png")
		# IJ Waterfront (NEMO + Scheepvaartmuseum + VOC ship)
		world_3d.jump_to_tile(616, 513)
		world_3d.set_camera_angles(150.0, 30.0, 19.0)
		stage = 7
		sf = 0
	elif stage == 7 and sf >= 24:
		_save_shot("06_ij_waterfront.png")
		# Magere Brug on Amstel + Theatre Carre
		world_3d.jump_to_tile(562, 591)
		world_3d.set_camera_angles(45.0, 30.0, 15.0)
		stage = 8
		sf = 0
	elif stage == 8 and sf >= 24:
		_save_shot("07_magere_brug_amstel.png")
		# Zaanse Schans Windmills (exact coords 351..357, 158..164)
		world_3d.jump_to_tile(354, 161)
		world_3d.set_camera_angles(45.0, 28.0, 14.0)
		stage = 9
		sf = 0
	elif stage == 9 and sf >= 24:
		_save_shot("08_zaanse_schans_windmills.png")
		# Johan Cruijff ArenA + plaza overview check
		world_3d.jump_to_tile(654, 787)
		world_3d.set_camera_angles(45.0, 36.0, 16.0)
		stage = 10
		sf = 0
	elif stage == 10 and sf >= 24:
		_save_shot("09_johan_cruijff_arena.png")
		# Winter canal ring check
		world_3d.set_season_override(0.05)
		world_3d.jump_to_tile(512, 512)
		world_3d.set_camera_angles(45.0, 36.0, 28.0)
		stage = 11
		sf = 0
	elif stage == 11 and sf >= 26:
		_save_shot("10_winter_canal_ring.png")
		# Summer dedicated square close-ups
		world_3d.set_season_override(0.54)
		world_3d.jump_to_tile(509, 512)
		world_3d.set_camera_angles(35.0, 28.0, 19.0)
		stage = 12
		sf = 0
	elif stage == 12 and sf >= 24:
		_save_shot("11_dam_square_closeup.png")
		# Nieuwmarkt cobblestones + De Waag + market stalls
		world_3d.jump_to_tile(553, 517)
		world_3d.set_camera_angles(45.0, 28.0, 12.0)
		stage = 13
		sf = 0
	elif stage == 13 and sf >= 24:
		_save_shot("12_squares_nieuwmarkt_rembrandt.png")
		# Rembrandtplein warm brick plaza + café parasols + lawn + statue
		world_3d.jump_to_tile(532, 571)
		world_3d.set_camera_angles(45.0, 28.0, 12.0)
		stage = 14
		sf = 0
	elif stage == 14 and sf >= 24:
		_save_shot("13_rembrandtplein_closeup.png")
		# Zuidas 14-landmark highrise skyline + Gustav Mahlerplein
		world_3d.jump_to_tile(442, 729)
		world_3d.set_camera_angles(35.0, 25.0, 28.0)
		stage = 15
		sf = 0
	elif stage == 15 and sf >= 24:
		_save_shot("14_zuidas_skyline.png")
		# Amstel / Omval skyscraper trio (Rembrandt, Mondriaan, Breitner Towers)
		world_3d.jump_to_tile(611, 695)
		world_3d.set_camera_angles(35.0, 28.0, 18.0)
		stage = 16
		sf = 0
	elif stage == 16 and sf >= 24:
		_save_shot("15_amstel_omval_towers.png")
		# Connected Rokin -> Dam Square -> Beursplein stone boulevard spine
		world_3d.jump_to_tile(516, 522)
		world_3d.set_camera_angles(25.0, 34.0, 28.0)
		stage = 17
		sf = 0
	elif stage == 17 and sf >= 24:
		_save_shot("16_rokin_dam_beursplein.png")
		# Damrak boulevard + Damrak canal + monumental 3x4 Beurs van Berlage + Beursplein
		world_3d.jump_to_tile(533, 491)
		world_3d.set_camera_angles(35.0, 30.0, 22.0)
		stage = 18
		sf = 0
	elif stage == 18 and sf >= 24:
		_save_shot("17_damrak_beurs_van_berlage.png")
		# Monumental 3x3 Oude Kerk + cobblestone Oudekerksplein + De Wallen canal
		world_3d.jump_to_tile(541, 500)
		world_3d.set_camera_angles(35.0, 30.0, 18.0)
		stage = 19
		sf = 0
	elif stage == 19 and sf >= 24:
		_save_shot("18_oude_kerk_oudekerksplein.png")
		# 45° diagonal Dutch canal houses along curved Singel/Herengracht streets & canals
		world_3d.jump_to_tile(452, 572)
		world_3d.set_camera_angles(35.0, 32.0, 13.0)
		stage = 20
		sf = 0
	elif stage == 20 and sf >= 24:
		_save_shot("19_diagonal_canal_houses.png")
		# Hero close-up of ABN AMRO HQ, Gustav Mahlerplein, The Valley, The Rock, Symphony, Vinoly & Ito
		world_3d.jump_to_tile(441, 730)
		world_3d.set_camera_angles(18.0, 22.0, 18.0)
		stage = 21
		sf = 0
	elif stage == 21 and sf >= 24:
		_save_shot("20_zuidas_abn_valley_rock.png")
		# Monumental 2x2 De Munt (Munttoren) + bluestone Muntplein & flower-market kiosk
		world_3d.jump_to_tile(518, 565)
		world_3d.set_camera_angles(35.0, 28.0, 15.0)
		stage = 22
		sf = 0
	elif stage == 22 and sf >= 24:
		_save_shot("21_muntplein_munttoren.png")
		# 22..29: Full 100-item Amsterdam catalog Metal 4.0 GPU audit shots
		world_3d.jump_to_tile(510, 511)
		world_3d.set_camera_angles(35.0, 28.0, 22.0)
		stage = 23
		sf = 0
	elif stage == 23 and sf >= 24:
		_save_shot("22_dam_bijenkorf_magna_plaza.png")
		world_3d.jump_to_tile(555, 585)
		world_3d.set_camera_angles(35.0, 28.0, 28.0)
		stage = 24
		sf = 0
	elif stage == 24 and sf >= 24:
		_save_shot("23_tuschinski_hermitage_amstel.png")
		world_3d.jump_to_tile(472, 476)
		world_3d.set_camera_angles(35.0, 28.0, 26.0)
		stage = 25
		sf = 0
	elif stage == 25 and sf >= 24:
		_save_shot("24_jordaan_anne_frank_noorderkerk.png")
		world_3d.jump_to_tile(406, 622)
		world_3d.set_camera_angles(35.0, 30.0, 26.0)
		stage = 26
		sf = 0
	elif stage == 26 and sf >= 24:
		_save_shot("25_vondelpark_de_hallen.png")
		world_3d.jump_to_tile(640, 585)
		world_3d.set_camera_angles(35.0, 28.0, 28.0)
		stage = 27
		sf = 0
	elif stage == 27 and sf >= 24:
		_save_shot("26_oost_tropenmuseum_artis_gooyer.png")
		world_3d.jump_to_tile(420, 406)
		world_3d.set_camera_angles(35.0, 28.0, 24.0)
		stage = 28
		sf = 0
	elif stage == 28 and sf >= 24:
		_save_shot("27_west_westerpark_gashouder_schip.png")
		world_3d.jump_to_tile(495, 368)
		world_3d.set_camera_angles(35.0, 26.0, 26.0)
		stage = 29
		sf = 0
	elif stage == 29 and sf >= 24:
		_save_shot("28_ij_pontsteiger_silodam_ndsm.png")
		world_3d.jump_to_tile(516, 668)
		world_3d.set_camera_angles(35.0, 26.0, 28.0)
		stage = 30
		sf = 0
	elif stage == 30 and sf >= 24:
		_save_shot("29_pijp_cuyp_okura_rai_dnb.png")
		# 30..35: Audit shots covering the 100 additional famous Amsterdam buildings (v16, id=106..205)
		world_3d.jump_to_tile(458, 588)
		world_3d.set_camera_angles(35.0, 28.0, 22.0)
		stage = 31
		sf = 0
	elif stage == 31 and sf >= 24:
		_save_shot("30_leidseplein_ita_paradiso_american.png")
		world_3d.jump_to_tile(569, 557)
		world_3d.set_camera_angles(35.0, 28.0, 22.0)
		stage = 32
		sf = 0
	elif stage == 32 and sf >= 24:
		_save_shot("31_waterlooplein_synagoge_joods_rembrandt.png")
		world_3d.jump_to_tile(565, 482)
		world_3d.set_camera_angles(35.0, 28.0, 26.0)
		stage = 33
		sf = 0
	elif stage == 33 and sf >= 24:
		_save_shot("32_centraal_lutherse_scheepvaarthuis_pta.png")
		world_3d.jump_to_tile(678, 492)
		world_3d.set_camera_angles(35.0, 26.0, 28.0)
		stage = 34
		sf = 0
	elif stage == 34 and sf >= 24:
		_save_shot("33_eastern_docklands_jakarta_whale_lloyd.png")
		world_3d.jump_to_tile(310, 417)
		world_3d.set_camera_angles(35.0, 26.0, 18.0)
		stage = 35
		sf = 0
	elif stage == 35 and sf >= 24:
		_save_shot("34_sloterdijk_millennium_crystal_station.png")
		world_3d.jump_to_tile(418, 730)
		world_3d.set_camera_angles(35.0, 26.0, 26.0)
		stage = 36
		sf = 0
	elif stage == 36 and sf >= 24:
		_save_shot("35_south_vu_vumc_hourglass_bijlmer.png")
		# 36..37: Authentic Damrak street & waterfront close-ups (v17)
		# East waterfront "De Dansende Huisjes" leaning across the Damrak canal & boat piers
		world_3d.jump_to_tile(541, 485)
		world_3d.set_camera_angles(215.0, 22.0, 13.0)
		stage = 37
		sf = 0
	elif stage == 37 and sf >= 24:
		_save_shot("36_damrak_dancing_houses_waterfront.png")
		# West Damrak Boulevard: De Utrecht, Damrak 70 C&A/Beurspassage, Damrak 74-80 Arcade, striped awnings
		world_3d.jump_to_tile(528, 493)
		world_3d.set_camera_angles(35.0, 24.0, 16.0)
		stage = 38
		sf = 0
	elif stage == 38 and sf >= 24:
		_save_shot("37_damrak_west_boulevard_beurs.png")
		# 38..39: Full Overhoeks Waterfront & Campus Skyline (v18, id=210..225 + OverhoeksWaterfront style)
		world_3d.jump_to_tile(555, 412)
		world_3d.set_camera_angles(300.0, 22.0, 26.0)
		stage = 39
		sf = 0
	elif stage == 39 and sf >= 24:
		_save_shot("38_overhoeks_skyline_from_ij.png")
		world_3d.jump_to_tile(554, 405)
		world_3d.set_camera_angles(35.0, 26.0, 24.0)
		stage = 40
		sf = 0
	elif stage == 40 and sf >= 24:
		_save_shot("39_overhoeks_campus_strip_closeup.png")
		# Verify world pick works cleanly on Amsterdam
		var pick: Dictionary = world_3d.raycast_screen(Vector2(subvp.size) * 0.5)
		print("AMS_PICK:", pick)
		_assert_ok(bool(pick.get("hit", false)), "raycast_screen should hit terrain in Amsterdam")
		print("VERIFY_AMSTERDAM_PASSED")
		openttd.stop_game()
		quit(0)
		return true
	return false
