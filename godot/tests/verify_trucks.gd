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

const EXPECTED_CARGO_NAMES := [
	"passenger", "mail", "coal", "iron_ore", "copper_ore", "oil", "water",
	"rubber", "livestock", "goods", "grain", "wood", "steel", "paper",
	"armoured", "food", "fruit", "sugar", "toffee", "cotton_candy", "cola",
	"plastic", "toys", "batteries", "sweets", "bubbles", "fizzy_drinks",
]

const OPEN_CARGO_NAMES := [
	"coal", "iron_ore", "copper_ore", "grain", "wood", "steel", "paper",
	"fruit", "sugar", "toffee", "cotton_candy", "batteries", "bubbles", "fizzy_drinks",
]

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_TRUCK_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_truck_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _fail(msg: String) -> void:
	push_error("VERIFY_TRUCKS_FAIL: " + msg)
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
		print("TRUCK_SHOT:", p)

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

func _verify_all_multimesh_nodes() -> void:
	var empty_verts := {}
	var loaded_verts := {}
	for wk_var in EXPECTED_CARGO_NAMES:
		var wk := String(wk_var)
		var ne := "RoadTruck_" + wk + "_Empty"
		var me := world_3d.get_node_or_null(ne) as MultiMeshInstance3D
		if me == null or me.multimesh == null or me.multimesh.mesh == null:
			_fail("Missing RoadTruck empty node: " + ne)
			return
		var ame := me.multimesh.mesh as ArrayMesh
		var ve: PackedVector3Array = ame.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
		if ve.size() < 40:
			_fail("Too few vertices on " + ne + ": " + str(ve.size()))
			return
		empty_verts[wk] = ve.size()

		if OPEN_CARGO_NAMES.has(wk):
			var nl := "RoadTruck_" + wk + "_Loaded"
			var ml := world_3d.get_node_or_null(nl) as MultiMeshInstance3D
			if ml == null or ml.multimesh == null or ml.multimesh.mesh == null:
				_fail("Missing RoadTruck loaded node: " + nl)
				return
			var aml := ml.multimesh.mesh as ArrayMesh
			var vl: PackedVector3Array = aml.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
			if vl.size() <= ve.size():
				_fail("Loaded truck should have more vertices than empty for " + wk)
				return
			loaded_verts[wk] = vl.size()

	if int(loaded_verts.get("steel", 0)) == int(loaded_verts.get("iron_ore", 0)):
		_fail("Steel and IronOre loaded truck meshes must differ!")
		return
	print("TRUCK_OPEN_VERTS_LOADED:", loaded_verts)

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

	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			world_3d.sync_from_openttd(0.2)
			_verify_all_multimesh_nodes()

			var samples: Array = world_3d.get_vehicle_samples()
			var truck_counts := {}
			var first_truck := {}
			for sv in samples:
				var s: Dictionary = sv
				if int(s.get("kind", -1)) == 1 and int(s.get("subtype", -1)) == 0:
					var wk := String(s.get("wagon_kind", ""))
					truck_counts[wk] = int(truck_counts.get(wk, 0)) + 1
					if first_truck.is_empty():
						first_truck = s
			print("LIVE_TRUCK_KINDS:", truck_counts)
			if not first_truck.is_empty():
				capture_queue.append({
					"fname": "01_live_road_truck.png",
					"gx": float(first_truck["gx"]),
					"gz": float(first_truck["gz"]),
					"yaw": 36.0,
					"pitch": 28.0,
					"dist": 3.4,
				})
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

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

	if stage == 3:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false) or int(st.get("climate", -1)) != 0:
			wait_frames = 8
			return false
		var patch := _find_flat_clear_patch()
		if patch.x < 0:
			_fail("Could not find flat 6x4 clear patch for truck showcase")
			return true
		showcase_tx = patch.x
		showcase_ty = patch.y
		world_3d.jump_to_tile(showcase_tx + 3, showcase_ty + 2)
		world_3d.sync_from_openttd(1.0)
		wait_frames = 8
		stage = 35
		return false

	if stage == 35:
		world_3d.sync_from_openttd(1.0)
		world_3d.spawn_truck_showcase_at(showcase_tx, showcase_ty)
		print("TRUCK_SHOWCASE_PATCH:", showcase_tx, ",", showcase_ty)
		capture_queue.append({"fname": "02_truck_row0_pax_mail_coal_iron_copper_oil_water.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 0.5, "yaw": 12.0, "pitch": 34.0, "dist": 4.8})
		capture_queue.append({"fname": "03_truck_row1_rubber_livestock_goods_grain_wood_steel_paper.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 1.35, "yaw": 12.0, "pitch": 34.0, "dist": 4.8})
		capture_queue.append({"fname": "04_truck_row2_armoured_food_fruit_sugar_toffee_cotton.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 2.20, "yaw": 12.0, "pitch": 34.0, "dist": 4.8})
		capture_queue.append({"fname": "05_truck_row3_toyland.png", "gx": float(showcase_tx) + 3.0, "gz": float(showcase_ty) + 3.05, "yaw": 12.0, "pitch": 34.0, "dist": 4.8})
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
			print("VERIFY_TRUCKS_PASSED")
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
