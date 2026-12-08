extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var shots := []
var shot_idx := 0

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_TRACK_SHOTS")
	if shot_dir != "":
		DirAccess.make_dir_recursive_absolute(shot_dir)

func _build_shots() -> void:
	shots.clear()
	var samples := world_3d.get_transport_samples()
	print("TRANSPORT_SAMPLES_FOUND:", samples.size())
	var idx_by_kind := {}
	for s in samples:
		var k: String = String(s["kind"])
		var n: int = idx_by_kind.get(k, 0) + 1
		idx_by_kind[k] = n
		var tx: int = int(s["tx"])
		var ty: int = int(s["ty"])
		var base_name := "%s_%d" % [k, n]
		if k == "rail_bridge" or k == "road_bridge":
			shots.append({"name": base_name + "_3q", "tx": tx, "ty": ty, "yaw": 42.0, "pitch": 34.0, "dist": 8.5})
			shots.append({"name": base_name + "_side", "tx": tx, "ty": ty, "yaw": 125.0, "pitch": 26.0, "dist": 7.5})
		elif k == "rail_corner" or k == "rail_diag_run" or k == "rail_junction" or k == "road_corner" or k == "road_tjunction" or k == "road_cross":
			shots.append({"name": base_name, "tx": tx, "ty": ty, "yaw": 45.0, "pitch": 48.0, "dist": 6.2})
		else:
			shots.append({"name": base_name, "tx": tx, "ty": ty, "yaw": 45.0, "pitch": 38.0, "dist": 6.8})

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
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
			_build_shots()
			stage = 1
			wait_frames = 0
		elif frames > 400:
			push_error("Timed out waiting for world")
			openttd.stop_game()
			quit(1)
			return true
		return false

	if stage == 1:
		if shot_idx < shots.size():
			if wait_frames == 0:
				var s: Dictionary = shots[shot_idx]
				world_3d.jump_to_tile(int(s["tx"]), int(s["ty"]))
				world_3d.set_camera_angles(float(s["yaw"]), float(s["pitch"]), float(s["dist"]))
				world_3d.sync_from_openttd(1.0)
				wait_frames = 14
				return false
			wait_frames -= 1
			if wait_frames == 0:
				var s: Dictionary = shots[shot_idx]
				var fname: String = String(s["name"]) + ".png"
				print("TRACK_SHOT:", s["name"], " tile=(", s["tx"], ",", s["ty"], ")")
				if shot_dir != "" and DisplayServer.get_name() != "headless":
					var img := subvp.get_texture().get_image()
					if img != null:
						img.save_png(shot_dir.path_join(fname))
				shot_idx += 1
			return false

		print("VERIFY_TRACKS_ROADS_PASSED captured=", shots.size())
		openttd.stop_game()
		quit(0)
		return true

	return false
