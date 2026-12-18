extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var demo: Dictionary = {}

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_TRAM_SHOTS")
	if shot_dir != "":
		DirAccess.make_dir_recursive_absolute(shot_dir)

func _save_shot(fname: String, use_root: bool) -> void:
	if shot_dir == "" or DisplayServer.get_name() == "headless":
		return
	var img: Image = root.get_texture().get_image() if use_root else subvp.get_texture().get_image()
	if img != null:
		img.save_png(shot_dir.path_join(fname))
		print("SAVED_SHOT:", shot_dir.path_join(fname))

func _fail(msg: String) -> bool:
	push_error("VERIFY_FAIL: " + msg)
	if openttd != null:
		openttd.stop_game()
	quit(1)
	return true

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		if packed == null:
			return _fail("Could not load res://scenes/main.tscn")
		main_node = packed.instantiate()
		openttd = main_node.get_node("OpenTTDGame")
		var save_path := OS.get_environment("OPENTTD_3D_SAVEGAME")
		if save_path == "":
			var title_dat := ProjectSettings.globalize_path("res://data/baseset/opntitle.dat")
			save_path = "/tmp/openttd_verify_save.sav"
			if FileAccess.file_exists(title_dat) and not FileAccess.file_exists(save_path):
				DirAccess.copy_absolute(title_dat, save_path)
		if FileAccess.file_exists(save_path):
			openttd.extra_args = PackedStringArray(["-g", save_path, "-m", "null"])
		else:
			openttd.extra_args = PackedStringArray(["-m", "null"])
		root.add_child(main_node)
		world_3d = main_node.get_node("WorldViewportContainer/WorldViewport/OpenTTDWorld3D")
		subvp = main_node.get_node("WorldViewportContainer/WorldViewport")
		return false

	if world_3d == null or openttd == null:
		return false

	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			var tb := openttd.get_toolbar_state()
			print("TOOLBAR_STATE_SAVEGAME:", tb)
			if not tb.get("has_trams", false):
				return _fail("Expected has_trams=true out of the box without any NewGRFs")

			demo = world_3d.setup_urbanist_demo()
			if not demo.get("ok", false):
				return _fail("setup_urbanist_demo failed")

			# Click Build Tramway toolbar button (WID_TN_TRAMS = 23) and select Electrified Tramway (ROADTYPE_TRAM = 1)
			openttd.trigger_toolbar_button(23)
			wait_frames = 4
			stage = 1
		elif frames > 400:
			return _fail("Timed out waiting for world_ready")
		return false

	if wait_frames > 0:
		wait_frames -= 1
		return false

	if stage == 1:
		var dd := openttd.get_toolbar_state()
		var items: Array = dd.get("dropdown_items", [])
		print("TRAM_DROPDOWN_ITEMS:", items)
		if not dd.get("dropdown_open", false) or items.is_empty():
			return _fail("Expected Build Tramway dropdown to open with items")
		if bool(items[0].get("disabled", true)):
			return _fail("Expected Tramway construction dropdown item to be enabled (not disabled)")
		openttd.select_toolbar_dropdown(1) # ROADTYPE_TRAM
		var built_trams := world_3d.open_urbanist_window(4, int(demo["tram_tx"]), int(demo["tram_ty"]))
		print("BUILTIN_TRAMS_BUILT:", built_trams)
		if built_trams < 1:
			return _fail("Expected at least 1 built-in tram to be built and started from depot")
		world_3d.jump_to_tile(int(demo["tram_tx"]), int(demo["tram_ty"]))
		world_3d.set_camera_angles(45.0, 42.0, 7.5)
		world_3d.sync_from_openttd(0.5)
		wait_frames = 14
		stage = 2
		return false

	if stage == 2:
		_save_shot("01_toolbar_and_tram_build.png", true)
		var buy_ok := world_3d.open_urbanist_window(5, int(demo["tram_tx"]), int(demo["tram_ty"]))
		print("BUY_TRAM_WINDOW_OPENED:", buy_ok)
		if buy_ok != 1:
			return _fail("Expected Buy New Tram Vehicle window to open")
		wait_frames = 16
		stage = 3
		return false

	if stage == 3:
		_save_shot("02_buy_tram_window.png", true)
		world_3d.open_urbanist_window(0, int(demo["tram_tx"]), int(demo["tram_ty"])) # close buy window via LandInfo then we only need clean 3D subvp shot
		world_3d.set_camera_angles(135.0, 36.0, 6.2)
		world_3d.sync_from_openttd(0.2)
		wait_frames = 22
		stage = 4
		return false

	if stage == 4:
		var samples := world_3d.get_vehicle_samples()
		var tram_count := 0
		var first_tram: Dictionary = {}
		for v in samples:
			if int(v.get("kind", -1)) == 1 and int(v.get("subtype", -1)) == 2:
				tram_count += 1
				if first_tram.is_empty():
					first_tram = v
		print("RUNNING_TRAM_SAMPLES:", tram_count)
		if tram_count < 1:
			return _fail("Expected running trams (subtype==2) in get_vehicle_samples")
		world_3d.jump_to_tile(int(round(float(first_tram["gx"]))), int(round(float(first_tram["gz"]))))
		world_3d.set_camera_angles(45.0, 34.0, 3.6)
		world_3d.sync_from_openttd(0.2)
		wait_frames = 8
		stage = 5
		return false

	if stage == 5:
		_save_shot("03_trams_on_green_tracks.png", false)
		# Find an open clear flat tile nearby to inspect all 5 3D tram models side by side
		var show_tx := int(demo["tram_tx"])
		var show_ty := int(demo["tram_ty"])
		for dy in range(-18, 19):
			var found := false
			for dx in range(-18, 19):
				var tx := int(demo["tram_tx"]) + dx
				var ty := int(demo["tram_ty"]) + dy
				var ti0 := world_3d.get_tile_info(tx, ty)
				var ti1 := world_3d.get_tile_info(tx + 1, ty)
				var ti2 := world_3d.get_tile_info(tx + 2, ty)
				if ti0.get("tile_class", "") == "clear" and ti1.get("tile_class", "") == "clear" and ti2.get("tile_class", "") == "clear":
					show_tx = tx
					show_ty = ty
					found = true
					break
			if found:
				break
		world_3d.spawn_tram_showcase_at(show_tx, show_ty)
		world_3d.jump_to_tile(show_tx + 1, show_ty)
		world_3d.set_camera_angles(18.0, 28.0, 3.8)
		world_3d.sync_from_openttd(0.5)
		wait_frames = 10
		stage = 6
		return false

	if stage == 6:
		_save_shot("04_tram_models_showcase.png", false)
		# Verify starting a brand-new 1950 Temperate game also exposes Build Tramway out of the box!
		openttd.start_new_game(0, 42)
		wait_frames = 28
		stage = 7
		return false

	if stage == 7:
		var tb_new := openttd.get_toolbar_state()
		print("TOOLBAR_STATE_NEWGAME:", tb_new)
		if not tb_new.get("has_trams", false):
			return _fail("Expected has_trams=true in newly started Temperate game")
		print("VERIFY_TRAMS_BUILTIN_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
