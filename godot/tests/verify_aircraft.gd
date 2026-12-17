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

const EXPECTED_AIRCRAFT_NAMES := [
	"light_prop",
	"heavy_propliner",
	"regional_jet",
	"narrowbody_jet",
	"widebody_trijet",
	"widebody_twin",
	"jumbo_jet",
	"super_jumbo",
	"light_cargo_freighter",
	"heavy_cargo_freighter",
	"supersonic_sst",
	"supersonic_heavy",
	"light_helicopter",
	"heavy_helicopter",
]

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_AIRCRAFT_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_aircraft_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _fail(msg: String) -> void:
	push_error("VERIFY_AIRCRAFT_FAIL: " + msg)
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
		print("AIRCRAFT_SHOT:", p)

func _find_flat_clear_patch() -> Vector2i:
	var st := world_3d.get_stats()
	var sx := int(st.get("map_size_x", 256))
	var sy := int(st.get("map_size_y", 256))
	for by in range(16, sy - 18, 2):
		for bx in range(16, sx - 18, 2):
			var ok := true
			var h0 := -1
			for oy in range(6):
				for ox in range(9):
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
	var vert_signatures := {}
	for ak_var in EXPECTED_AIRCRAFT_NAMES:
		var ak := String(ak_var)
		var node_name := "Aircraft_" + ak
		var mmi := world_3d.get_node_or_null(node_name) as MultiMeshInstance3D
		if mmi == null:
			_fail("Missing MultiMeshInstance3D node: " + node_name)
			return
		var mm := mmi.multimesh
		if mm == null or mm.mesh == null:
			_fail("Null mesh on node: " + node_name)
			return
		var arr_mesh := mm.mesh as ArrayMesh
		if arr_mesh == null or arr_mesh.get_surface_count() == 0:
			_fail("Empty ArrayMesh surface on node: " + node_name)
			return
		var arrays := arr_mesh.surface_get_arrays(0)
		var verts: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		if verts.size() < 40:
			_fail("Too few vertices on " + node_name + ": " + str(verts.size()))
			return
		var aabb := arr_mesh.get_aabb()
		vert_signatures[ak] = [verts.size(), snapped(aabb.size.x, 0.001), snapped(aabb.size.z, 0.001)]
	print("AIRCRAFT_MESH_SIGNATURES:", vert_signatures)

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		main_node = packed.instantiate()
		openttd = main_node.get_node("OpenTTDGame")
		var save_path := OS.get_environment("OPENTTD_3D_SAVEGAME")
		if save_path == "":
			save_path = "/tmp/openttd_verify_save.sav"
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

	# Stage 0: Verify all 14 MultiMesh nodes + live aircraft classification in loaded savegame
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			world_3d.sync_from_openttd(0.2)
			_verify_all_multimesh_nodes()

			var samples: Array = world_3d.get_vehicle_samples()
			var live_air := []
			for sv in samples:
				var s: Dictionary = sv
				if int(s.get("kind", -1)) == 3:
					var ak := String(s.get("aircraft_kind", ""))
					var sc := int(s.get("aircraft_scale_pct", 0))
					if not EXPECTED_AIRCRAFT_NAMES.has(ak):
						_fail("Invalid live aircraft_kind: " + ak)
						return true
					if sc < 85 or sc > 115:
						_fail("Out-of-range aircraft_scale_pct: " + str(sc))
						return true
					live_air.append(s)
			print("LIVE_AIRCRAFT_COUNT:", live_air.size())
			for s in live_air:
				print("  LIVE_AIR:", s.get("aircraft_kind"), " scale=", s.get("aircraft_scale_pct"), "% at (", s.get("gx"), ", ", s.get("gz"), ")")

			if not live_air.is_empty():
				var first: Dictionary = live_air[0]
				capture_queue.append({
					"fname": "aircraft_live_airport.png",
					"gx": float(first["gx"]),
					"gz": float(first["gz"]),
					"yaw": 40.0,
					"pitch": 28.0,
					"dist": 5.2,
				})
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	# Stage 1-2: Capture live aircraft shot, then start Temperate flat game for full 14-model showcase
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

	# Stage 3: Wait for Temperate new game (climate==0), find flat clear patch, stream its chunks, and spawn showcase
	if stage == 3:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false) or int(st.get("climate", -1)) != 0:
			wait_frames = 8
			return false
		var patch := _find_flat_clear_patch()
		if patch.x < 0:
			_fail("Could not find flat 9x6 clear patch for aircraft showcase")
			return true
		showcase_tx = patch.x
		showcase_ty = patch.y
		world_3d.jump_to_tile(showcase_tx + 4, showcase_ty + 2)
		world_3d.sync_from_openttd(1.0)
		wait_frames = 8
		stage = 35
		return false

	if stage == 35:
		world_3d.sync_from_openttd(1.0)
		world_3d.spawn_aircraft_showcase_at(showcase_tx, showcase_ty)
		print("AIRCRAFT_SHOWCASE_PATCH:", showcase_tx, ",", showcase_ty)
		capture_queue.append({"fname": "aircraft_showcase_overview.png", "gx": float(showcase_tx) + 4.1, "gz": float(showcase_ty) + 2.55, "yaw": 32.0, "pitch": 38.0, "dist": 10.5})
		capture_queue.append({"fname": "aircraft_row0_props_regional_narrow_trijet.png", "gx": float(showcase_tx) + 4.1, "gz": float(showcase_ty) + 0.80, "yaw": 24.0, "pitch": 30.0, "dist": 6.4})
		capture_queue.append({"fname": "aircraft_row1_widetwin_jumbo_cargo.png", "gx": float(showcase_tx) + 4.1, "gz": float(showcase_ty) + 2.55, "yaw": 24.0, "pitch": 30.0, "dist": 6.8})
		capture_queue.append({"fname": "aircraft_row2_supersonic_helis.png", "gx": float(showcase_tx) + 3.2, "gz": float(showcase_ty) + 4.30, "yaw": 24.0, "pitch": 30.0, "dist": 6.2})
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
			print("VERIFY_AIRCRAFT_PASSED")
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
