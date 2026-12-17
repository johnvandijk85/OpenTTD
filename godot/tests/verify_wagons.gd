extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""

var showcase_tx := -1
var showcase_ty := -1
var capture_queue := []

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_WAGON_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_wagon_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _fail(msg: String) -> void:
	push_error("VERIFY_WAGONS_FAIL: " + msg)
	if openttd != null:
		openttd.stop_game()
	quit(1)

func _save_shot(fname: String) -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img := subvp.get_texture().get_image()
	if img != null:
		var p := shot_dir.path_join(fname)
		img.save_png(p)
		print("WAGON_SHOT:", p)

func _find_flat_clear_patch() -> Vector2i:
	var st := world_3d.get_stats()
	var sx := int(st.get("map_size_x", 256))
	var sy := int(st.get("map_size_y", 256))
	for by in range(16, sy - 16, 2):
		for bx in range(16, sx - 16, 2):
			var ok := true
			var h0 := -1
			for oy in range(4):
				for ox in range(6):
					var ti := world_3d.get_tile_info(bx + ox, by + oy)
					if String(ti.get("tile_class", "")) != "clear":
						ok = false
						break
					var cn := int(ti.get("corner_n", -1))
					var cw := int(ti.get("corner_w", -1))
					var ce := int(ti.get("corner_e", -1))
					var cs := int(ti.get("corner_s", -1))
					if h0 < 0:
						h0 = cn
					if cn != h0 or cw != h0 or ce != h0 or cs != h0 or h0 == 0:
						ok = false
						break
				if not ok:
					break
			if ok:
				return Vector2i(bx, by)
	return Vector2i(-1, -1)

func _queue_live_kind(samples: Array, kind_str: String, fname: String) -> void:
	for sv in samples:
		var s: Dictionary = sv
		if int(s.get("kind", -1)) == 0 and int(s.get("subtype", -1)) == 0 and String(s.get("wagon_kind", "")) == kind_str:
			capture_queue.append({
				"fname": fname,
				"gx": float(s["gx"]),
				"gz": float(s["gz"]),
				"yaw": 38.0,
				"pitch": 26.0,
				"dist": 4.8,
			})
			return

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

	if wait_frames > 0:
		wait_frames -= 1
		return false

	# Stage 0: Inspect live trains in loaded savegame (9+ distinct cargo wagon types!)
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			world_3d.sync_from_openttd(0.2)
			var samples: Array = world_3d.get_vehicle_samples()
			var wagon_counts := {}
			for sv in samples:
				var s: Dictionary = sv
				if int(s.get("kind", -1)) == 0 and int(s.get("subtype", -1)) == 0:
					var wk := String(s.get("wagon_kind", ""))
					wagon_counts[wk] = int(wagon_counts.get(wk, 0)) + 1
			print("LIVE_WAGON_KINDS:", wagon_counts)
			if wagon_counts.size() < 5:
				_fail("Expected >= 5 distinct live wagon_kinds in savegame, got " + str(wagon_counts))
				return true

			_queue_live_kind(samples, "coal", "01_live_coal_train.png")
			_queue_live_kind(samples, "oil", "02_live_oil_train.png")
			_queue_live_kind(samples, "wood", "03_live_wood_train.png")
			_queue_live_kind(samples, "food", "04_live_food_train.png")
			_queue_live_kind(samples, "livestock", "05_live_livestock_train.png")
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	# Stage 1-2: Capture live train shots
	if stage == 1:
		if not capture_queue.is_empty():
			var item: Dictionary = capture_queue[0]
			world_3d.jump_to_tile(int(floor(float(item["gx"]))), int(floor(float(item["gz"]))))
			world_3d.set_camera_angles(float(item["yaw"]), float(item["pitch"]), float(item["dist"]))
			world_3d.sync_from_openttd(1.0)
			wait_frames = 14
			stage = 2
		else:
			openttd.start_new_game(0, 42424)
			wait_frames = 24
			stage = 3
		return false

	if stage == 2:
		var item: Dictionary = capture_queue.pop_front()
		_save_shot(String(item["fname"]))
		stage = 1
		return false

	# Stage 3: On Temperate flat terrain, spawn the complete 27-kind wagon showcase and capture all 4 rows
	if stage == 3:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		var patch := _find_flat_clear_patch()
		if patch.x < 0:
			_fail("Could not find flat 6x4 clear patch for wagon showcase")
			return true
		showcase_tx = patch.x
		showcase_ty = patch.y
		world_3d.spawn_wagon_showcase_at(showcase_tx, showcase_ty)
		print("SHOWCASE_PATCH:", showcase_tx, ",", showcase_ty)
		capture_queue.append({"fname": "06_showcase_row0_pax_mail_coal_ore_oil_water.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 0.5, "yaw": 10.0, "pitch": 34.0, "dist": 5.4})
		capture_queue.append({"fname": "07_showcase_row1_rubber_livestock_goods_grain_wood_steel_paper.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 1.35, "yaw": 10.0, "pitch": 34.0, "dist": 5.4})
		capture_queue.append({"fname": "08_showcase_row2_armoured_food_fruit_sugar_toffee_cotton.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 2.20, "yaw": 10.0, "pitch": 34.0, "dist": 5.4})
		capture_queue.append({"fname": "09_showcase_row3_toyland.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 3.05, "yaw": 10.0, "pitch": 34.0, "dist": 5.4})
		stage = 4
		return false

	if stage == 4:
		if not capture_queue.is_empty():
			var item: Dictionary = capture_queue[0]
			world_3d.jump_to_tile(int(round(float(item["gx"]))), int(round(float(item["gz"]))))
			world_3d.set_camera_angles(float(item["yaw"]), float(item["pitch"]), float(item["dist"]))
			world_3d.sync_from_openttd(1.0)
			wait_frames = 14
			stage = 5
		else:
			print("VERIFY_WAGONS_PASSED")
			openttd.stop_game()
			quit(0)
			return true
		return false

	if stage == 5:
		var item: Dictionary = capture_queue.pop_front()
		_save_shot(String(item["fname"]))
		stage = 4
		return false

	return false
