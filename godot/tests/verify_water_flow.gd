extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var seed_idx := 0
const TEST_SEEDS := [42424, 12345, 77777]
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var shots := []
var shot_idx := 0

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_WATER_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_water_verify"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _build_shots() -> int:
	shots.clear()
	var samples := world_3d.get_water_samples()
	var sloped := []
	var flat_river := []
	var sea := []
	for s in samples:
		var k := String(s["kind"])
		if k == "sloped_river":
			sloped.append(s)
		elif k == "flat_river":
			flat_river.append(s)
		elif k == "sea":
			sea.append(s)

	print("WATER_SAMPLES_FOUND: sloped_river=", sloped.size(), " flat_river=", flat_river.size(), " sea=", sea.size())
	if sloped.is_empty():
		return 0

	var best: Dictionary = sloped[0]
	var btx := int(best["tx"])
	var bty := int(best["ty"])
	print("BEST_SLOPED_RIVER: tx=", btx, " ty=", bty, " h_min=", best["h_min"], " h_max=", best["h_max"], " nbr_sloped=", best["neighbor_sloped_count"])
	shots.append({"name": "01_sloped_river_closeup", "tx": btx, "ty": bty, "yaw": 45.0, "pitch": 36.0, "dist": 14.0})
	shots.append({"name": "02_sloped_river_side", "tx": btx, "ty": bty, "yaw": 135.0, "pitch": 26.0, "dist": 16.0})
	shots.append({"name": "03_sloped_river_overview", "tx": btx, "ty": bty, "yaw": 45.0, "pitch": 42.0, "dist": 32.0})

	if not flat_river.is_empty():
		var fr: Dictionary = flat_river[0]
		shots.append({"name": "04_calm_water_compare", "tx": int(fr["tx"]), "ty": int(fr["ty"]), "yaw": 45.0, "pitch": 38.0, "dist": 18.0})
		shots.append({"name": "05_flat_river_banks_closeup", "tx": int(fr["tx"]), "ty": int(fr["ty"]), "yaw": 45.0, "pitch": 22.0, "dist": 10.0})
	elif not sea.is_empty():
		var sr: Dictionary = sea[0]
		shots.append({"name": "04_calm_water_compare", "tx": int(sr["tx"]), "ty": int(sr["ty"]), "yaw": 45.0, "pitch": 38.0, "dist": 18.0})

	return sloped.size()

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		main_node = packed.instantiate()
		openttd = main_node.get_node("OpenTTDGame")
		var save_path := "/tmp/openttd_verify_save.sav"
		var title_dat := ProjectSettings.globalize_path("res://data/baseset/opntitle.dat")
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
		if st.get("world_ready", false) and frames >= 20:
			openttd.start_new_game(0, TEST_SEEDS[seed_idx])
			wait_frames = 18
			stage = 1
		elif frames > 400:
			push_error("Timed out waiting for world boot")
			openttd.stop_game()
			quit(1)
			return true
		return false

	if stage == 1:
		wait_frames -= 1
		if wait_frames > 0:
			return false
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 6
			return false
		var sloped_count := _build_shots()
		if sloped_count == 0:
			seed_idx += 1
			if seed_idx < TEST_SEEDS.size():
				openttd.start_new_game(0, TEST_SEEDS[seed_idx])
				wait_frames = 18
				return false
			push_error("No sloped river tiles found across test seeds")
			openttd.stop_game()
			quit(2)
			return true
		stage = 2
		wait_frames = 0
		return false

	if stage == 2:
		if shot_idx < shots.size():
			if wait_frames == 0:
				var s: Dictionary = shots[shot_idx]
				world_3d.jump_to_tile(int(s["tx"]), int(s["ty"]))
				world_3d.set_camera_angles(float(s["yaw"]), float(s["pitch"]), float(s["dist"]))
				world_3d.sync_from_openttd(0.25)
				wait_frames = 16
				return false
			wait_frames -= 1
			if wait_frames == 0:
				var s: Dictionary = shots[shot_idx]
				var fname: String = String(s["name"]) + ".png"
				print("WATER_SHOT:", s["name"], " tile=(", s["tx"], ",", s["ty"], ")")
				if DisplayServer.get_name() != "headless":
					var img := subvp.get_texture().get_image()
					if img != null:
						img.save_png(shot_dir.path_join(fname))
				shot_idx += 1
			return false

		print("VERIFY_WATER_FLOW_PASSED captured=", shots.size())
		openttd.stop_game()
		quit(0)
		return true

	return false
