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
var out_packed := 0
var out_tx := 0
var out_ty := 0

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_TRAM_EXP_SHOTS")
	if shot_dir != "":
		DirAccess.make_dir_recursive_absolute(shot_dir)

func _save_shot(fname: String) -> void:
	if shot_dir == "" or DisplayServer.get_name() == "headless":
		return
	var img: Image = subvp.get_texture().get_image()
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
			if not demo.get("ok", false):
				return _fail("setup_urbanist_demo failed")

			# 1. Verify existing town road + tram stays a road (bitmask == 3: Road=1 | Tram=2)
			var town_tile_mask := world_3d.open_urbanist_window(8, int(demo["tram_tx"]), int(demo["tram_ty"]))
			print("TOWN_ROAD_TRAM_MASK:", town_tile_mask)
			if town_tile_mask != 3:
				return _fail("Expected town road with tram to have Road+Tram (mask=3), got %d" % town_tile_mask)

			# 2. Build outside-town grass-inlaid tram-only corridor extending from town road edge
			out_packed = world_3d.open_urbanist_window(6, int(demo["town_id"]), 0)
			if out_packed <= 0:
				return _fail("Failed to build outside-town tram-only corridor")
			out_tx = out_packed & 0xFFFF
			out_ty = (out_packed >> 16) & 0xFFFF
			var before_mask := world_3d.open_urbanist_window(8, out_tx, out_ty)
			print("OUTSIDE_TRAM_BEFORE_EXPANSION:", out_tx, out_ty, "mask=", before_mask)
			if before_mask != 2:
				return _fail("Expected outside-town tram tile to be tram-only (mask=2), got %d" % before_mask)

			world_3d.sync_from_openttd(0.05)
			world_3d.jump_to_tile(out_tx, out_ty)
			world_3d.set_camera_angles(45.0, 48.0, 8.0)
			world_3d.sync_from_openttd(2.0)
			wait_frames = 30
			stage = 1
		elif frames > 400:
			return _fail("Timed out waiting for world_ready")
		return false

	if wait_frames > 0:
		wait_frames -= 1
		return false

	if stage == 1:
		print("CAM_BEFORE:", world_3d.get_camera_angles())
		_save_shot("01_before_expansion.png")
		# Also capture close-up of downtown road + tram tracks staying asphalt roads
		world_3d.jump_to_tile(int(demo["tram_tx"]), int(demo["tram_ty"]))
		world_3d.set_camera_angles(45.0, 42.0, 6.0)
		world_3d.sync_from_openttd(2.0)
		wait_frames = 30
		stage = 2
		return false

	if stage == 2:
		_save_shot("02_existing_roads_stay_roads.png")
		# 3. Expand town and verify outside-town grass-inlaid tram track becomes normal road + tram
		var expanded_count := world_3d.open_urbanist_window(7, int(demo["town_id"]), out_packed)
		var after_mask := world_3d.open_urbanist_window(8, out_tx, out_ty)
		print("OUTSIDE_TRAM_AFTER_EXPANSION:", out_tx, out_ty, "mask=", after_mask, "nearby_road_tram=", expanded_count)
		if after_mask != 3:
			return _fail("Expected town expansion to convert grass-inlaid tram tile (%d,%d) to Road+Tram (mask=3), got %d" % [out_tx, out_ty, after_mask])

		world_3d.sync_from_openttd(0.05)
		world_3d.jump_to_tile(out_tx, out_ty)
		world_3d.set_camera_angles(45.0, 48.0, 8.0)
		world_3d.sync_from_openttd(2.0)
		wait_frames = 30
		stage = 3
		return false

	if stage == 3:
		print("CAM_AFTER:", world_3d.get_camera_angles())
		_save_shot("03_after_expansion.png")
		print("VERIFY_TRAM_ROAD_EXPANSION_PASS")
		openttd.stop_game()
		quit(0)
		return true

	return false
