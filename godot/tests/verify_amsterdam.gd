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
		_assert_ok(String(m0.get("id", "")) == "amsterdam_512", "first preset should be amsterdam_512")
		_assert_ok(bool(m0.get("available", false)), "amsterdam_512.omap should be available")
		var prev: Image = openttd.get_preset_map_preview("amsterdam_512")
		_assert_ok(prev != null and prev.get_width() == 128 and prev.get_height() == 128, "preview should be 128x128")
		# Open modern New Game panel and suppress main menu card
		main_menu.set_suppressed(true)
		new_game_panel.open_panel()
		stage = 1
		sf = 0
	elif stage == 1 and sf >= 12:
		_save_shot("01_new_game_panel.png", true)
		var ok: bool = openttd.start_preset_map("amsterdam_512", 1990, 3)
		_assert_ok(ok, "start_preset_map(amsterdam_512) failed")
		stage = 2
		sf = 0
	elif stage == 2 and sf >= 45:
		var stats: Dictionary = world_3d.get_stats()
		print("AMS_STATS:", stats)
		_assert_ok(bool(stats.get("world_ready", false)), "world_ready should be true")
		_assert_ok(int(stats.get("map_size_x", 0)) == 512 and int(stats.get("map_size_y", 0)) == 512, "map must be 512x512")
		world_3d.set_season_override(0.54) # Summer
		# Dam Square / Grachtengordel aerial overview
		world_3d.jump_to_tile(256, 256)
		world_3d.set_camera_angles(45.0, 42.0, 34.0)
		stage = 3
		sf = 0
	elif stage == 3 and sf >= 26:
		_save_shot("02_canal_ring_aerial.png")
		# Westerkerk / Prinsengracht red-brick canal quays & gabled houses close-up
		world_3d.jump_to_tile(233, 251)
		world_3d.set_camera_angles(35.0, 30.0, 13.0)
		stage = 4
		sf = 0
	elif stage == 4 and sf >= 24:
		_save_shot("03_canal_street_closeup.png")
		# Centraal Station + Beurs + EYE + A'DAM Tower across Het IJ
		world_3d.jump_to_tile(278, 220)
		world_3d.set_camera_angles(145.0, 38.0, 24.0)
		stage = 5
		sf = 0
	elif stage == 5 and sf >= 24:
		_save_shot("04_dam_centraal_closeup.png")
		# Museumplein (Rijksmuseum, Van Gogh, Concertgebouw) + Vondelpark
		world_3d.jump_to_tile(233, 313)
		world_3d.set_camera_angles(45.0, 30.0, 17.0)
		stage = 6
		sf = 0
	elif stage == 6 and sf >= 24:
		_save_shot("05_museumplein_vondelpark.png")
		# IJ Waterfront (NEMO + Scheepvaartmuseum + VOC ship)
		world_3d.jump_to_tile(309, 257)
		world_3d.set_camera_angles(150.0, 30.0, 17.0)
		stage = 7
		sf = 0
	elif stage == 7 and sf >= 24:
		_save_shot("06_ij_waterfront.png")
		# Magere Brug on Amstel + Theatre Carre
		world_3d.jump_to_tile(284, 298)
		world_3d.set_camera_angles(45.0, 30.0, 14.0)
		stage = 8
		sf = 0
	elif stage == 8 and sf >= 24:
		_save_shot("07_magere_brug_amstel.png")
		# Zaanse Schans Windmills (exact coords 178..180, 83..85)
		world_3d.jump_to_tile(179, 84)
		world_3d.set_camera_angles(45.0, 28.0, 12.0)
		stage = 9
		sf = 0
	elif stage == 9 and sf >= 24:
		_save_shot("08_zaanse_schans_windmills.png")
		# Johan Cruijff ArenA + plaza overview check
		world_3d.jump_to_tile(327, 392)
		world_3d.set_camera_angles(45.0, 36.0, 15.0)
		stage = 10
		sf = 0
	elif stage == 10 and sf >= 24:
		_save_shot("09_johan_cruijff_arena.png")
		# Winter canal ring check
		world_3d.set_season_override(0.05)
		world_3d.jump_to_tile(256, 256)
		world_3d.set_camera_angles(45.0, 36.0, 24.0)
		stage = 11
		sf = 0
	elif stage == 11 and sf >= 26:
		_save_shot("10_winter_canal_ring.png")
		# Verify world pick works cleanly on Amsterdam
		var pick: Dictionary = world_3d.raycast_screen(Vector2(subvp.size) * 0.5)
		print("AMS_PICK:", pick)
		_assert_ok(bool(pick.get("hit", false)), "raycast_screen should hit terrain in Amsterdam")
		print("VERIFY_AMSTERDAM_PASSED")
		openttd.stop_game()
		quit(0)
		return true
	return false
