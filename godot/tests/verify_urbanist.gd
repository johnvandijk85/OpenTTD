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
	shot_dir = OS.get_environment("OPENTTD_URBANIST_SHOTS")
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
			demo = world_3d.setup_urbanist_demo()
			print("URBANIST_DEMO:", demo)
			if not demo.get("ok", false) or int(demo.get("tram_tiles_count", 0)) <= 0:
				return _fail("setup_urbanist_demo failed")
			world_3d.jump_to_tile(int(demo["tram_tx"]), int(demo["tram_ty"]))
			world_3d.set_camera_angles(45.0, 40.0, 6.2)
			world_3d.sync_from_openttd(0.5)
			wait_frames = 14
			stage = 1
		elif frames > 400:
			return _fail("Timed out waiting for world_ready")
		return false

	if wait_frames > 0:
		wait_frames -= 1
		return false

	if stage == 1:
		var tinfo := world_3d.get_tile_info(int(demo["tram_tx"]), int(demo["tram_ty"]))
		print("TRAM_TILE_INFO:", tinfo)
		if not tinfo.get("has_tram", false):
			return _fail("Expected tram tile to report has_tram=true")
		_save_shot("01_green_tram_boulevard.png", false)
		world_3d.set_camera_angles(135.0, 34.0, 4.0)
		world_3d.sync_from_openttd(0.2)
		wait_frames = 10
		stage = 2
		return false

	if stage == 2:
		_save_shot("02_green_tram_closeup.png", false)
		world_3d.jump_to_tile(int(demo["house_tx"]), int(demo["house_ty"]))
		world_3d.set_camera_angles(45.0, 38.0, 8.0)
		var init_prot := world_3d.open_urbanist_window(0, int(demo["house_tx"]), int(demo["house_ty"]))
		print("HOUSE_INIT_PROTECTED:", init_prot)
		wait_frames = 12
		stage = 3
		return false

	if stage == 3:
		_save_shot("03_landinfo_unprotected.png", true)
		var now_prot := world_3d.open_urbanist_window(1, int(demo["house_tx"]), int(demo["house_ty"]))
		print("HOUSE_TOGGLED_PROTECTED:", now_prot)
		if now_prot != 1:
			return _fail("Expected house protection toggle to enable protection")
		wait_frames = 12
		stage = 4
		return false

	if stage == 4:
		_save_shot("04_landinfo_protected.png", true)
		var ta_ok := world_3d.open_urbanist_window(2, int(demo["town_id"]), 0)
		print("TOWN_AUTHORITY_OPENED:", ta_ok)
		if ta_ok != 1:
			return _fail("Expected TownAuthorityWindow to open")
		wait_frames = 12
		stage = 5
		return false

	if stage == 5:
		_save_shot("05_town_authority.png", true)
		var core_prot := world_3d.open_urbanist_window(3, int(demo["town_id"]), 0)
		print("HISTORIC_CORE_PROTECTED_COUNT:", core_prot)
		if core_prot < 1:
			return _fail("Expected at least 1 protected building in town historic core")
		print("VERIFY_URBANIST_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
