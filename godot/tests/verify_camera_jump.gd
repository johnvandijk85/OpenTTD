extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

func _fail(msg: String) -> void:
	push_error("VERIFY_CAMERA_JUMP_FAIL: " + msg)
	if openttd != null:
		openttd.stop_game()
	quit(1)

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
		return false

	if world_3d == null or openttd == null:
		return false

	if wait_frames > 0:
		wait_frames -= 1
		return false

	# Stage 0: Wait for savegame loaded and jump camera to (24, 24)
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			world_3d.jump_to_tile(24, 24)
			world_3d.sync_from_openttd(1.0)
			wait_frames = 12
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world ready")
			return true
		return false

	# Stage 1: Verify settled at (24.5, 24.5), then invoke smooth ScrollMainWindowToTile via 'scrollto 210 205'
	if stage == 1:
		var cam := world_3d.get_camera_angles()
		var gx := float(cam.get("target_gx", -1.0))
		var gz := float(cam.get("target_gz", -1.0))
		if abs(gx - 24.5) > 1.0 or abs(gz - 24.5) > 1.0:
			_fail("Expected start near (24.5, 24.5), got (" + str(gx) + ", " + str(gz) + ")")
			return true
		openttd.execute_console_command("scrollto 210 205")
		wait_frames = 85
		stage = 2
		return false

	# Stage 2: After smooth multi-frame glide (across several 0.12s viewport sync ticks), verify full arrival at (210.5, 205.5)
	if stage == 2:
		var cam := world_3d.get_camera_angles()
		var gx := float(cam.get("target_gx", -1.0))
		var gz := float(cam.get("target_gz", -1.0))
		print("JUMP_1_RESULT:", cam)
		if abs(gx - 210.5) > 0.75 or abs(gz - 205.5) > 0.75:
			_fail("Camera stopped short of (210.5, 205.5)! Got (" + str(gx) + ", " + str(gz) + ")")
			return true
		openttd.execute_console_command("scrollto 45 190")
		wait_frames = 85
		stage = 3
		return false

	# Stage 3: Verify second long jump arrives completely at (45.5, 190.5)
	if stage == 3:
		var cam := world_3d.get_camera_angles()
		var gx := float(cam.get("target_gx", -1.0))
		var gz := float(cam.get("target_gz", -1.0))
		print("JUMP_2_RESULT:", cam)
		if abs(gx - 45.5) > 0.75 or abs(gz - 190.5) > 0.75:
			_fail("Camera stopped short of (45.5, 190.5)! Got (" + str(gx) + ", " + str(gz) + ")")
			return true
		print("VERIFY_CAMERA_JUMP_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
