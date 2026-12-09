extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var screenshot_dir := ""

func _init() -> void:
	screenshot_dir = OS.get_environment("OPENTTD_3D_SCREENSHOT_DIR")
	if screenshot_dir != "":
		DirAccess.make_dir_recursive_absolute(screenshot_dir)

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		if packed == null:
			push_error("VERIFY_FAIL: Could not load res://scenes/main.tscn")
			quit(1)
			return true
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
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0:
			print("VERIFY_STAGE0_STATS:", st)
			assert(int(st["map_size_x"]) >= 64, "Invalid map_size_x")
			assert(int(st["map_size_y"]) >= 64, "Invalid map_size_y")
			assert(int(st["chunks_loaded"]) > 0, "Expected chunks_loaded > 0")
			stage = 1
		elif frames > 300:
			push_error("VERIFY_FAIL: Timed out waiting for world_ready / chunks")
			openttd.stop_game()
			quit(1)
			return true
		return false

	if stage == 1:
		# Wait a few rendered frames so chunks & OpenTTD UI settle cleanly
		if frames < 25:
			return false
		var st1 := world_3d.get_stats()
		print("VERIFY_ISO_STATS:", st1)
		_maybe_save_shot("01_iso.png")

		# Test raycast at center of subviewport
		var center := Vector2(subvp.size) * 0.5
		var pick_iso := world_3d.raycast_screen(center)
		print("VERIFY_PICK_ISO:", pick_iso)
		if not pick_iso.get("hit", false):
			push_error("VERIFY_FAIL: Iso raycast missed terrain")
			openttd.stop_game()
			quit(1)
			return true

		# Test orbit & low-angle preset
		world_3d.set_camera_angles(135.0, 20.0, 22.0)
		world_3d.sync_from_openttd(0.016)
		var ang_low := world_3d.get_camera_angles()
		print("VERIFY_ANGLES_LOW:", ang_low)
		assert(abs(float(ang_low["yaw"]) - 135.0) < 1.0, "Yaw should be 135")
		assert(abs(float(ang_low["pitch"]) - 20.0) < 1.0, "Pitch should be 20")
		var pick_low := world_3d.raycast_screen(center)
		print("VERIFY_PICK_LOW:", pick_low)
		assert(pick_low.get("hit", false), "Low-angle raycast should hit terrain")
		wait_frames = 4
		stage = 2
		return false

	if stage == 2:
		if wait_frames > 0:
			wait_frames -= 1
			return false
		_maybe_save_shot("02_low_rotated.png")
		# Test top-down preset
		world_3d.set_camera_angles(225.0, 82.0, 48.0)
		world_3d.sync_from_openttd(0.016)
		var ang_top := world_3d.get_camera_angles()
		print("VERIFY_ANGLES_TOP:", ang_top)
		assert(abs(float(ang_top["pitch"]) - 82.0) < 1.0, "Pitch should be 82")
		var pick_top := world_3d.raycast_screen(Vector2(subvp.size) * 0.5)
		print("VERIFY_PICK_TOP:", pick_top)
		assert(pick_top.get("hit", false), "Top-down raycast should hit terrain")
		wait_frames = 4
		stage = 3
		return false

	if stage == 3:
		if wait_frames > 0:
			wait_frames -= 1
			return false
		_maybe_save_shot("03_top_down.png")
		# Test camera-relative panning & 3D <-> 2D toggle
		var before_target: Vector3 = world_3d.get_camera_angles()["target"]
		world_3d.pan_camera_relative(4.0, 2.0)
		world_3d.sync_from_openttd(0.5)
		var after_target: Vector3 = world_3d.get_camera_angles()["target"]
		print("VERIFY_PAN_DELTA:", after_target - before_target)
		assert(after_target.distance_to(before_target) > 0.5, "Camera target must pan in 3D")

		openttd.toggle_render_3d_mode()
		assert(not openttd.is_render_3d_mode(), "Expected 2D mode after toggle")
		openttd.toggle_render_3d_mode()
		assert(openttd.is_render_3d_mode(), "Expected 3D mode restored after toggle")

		# Open a live VehicleViewWindow and verify embedded 3D sub-viewport renders it consistently
		var opened := openttd.open_first_vehicle_window()
		print("VERIFY_VEHICLE_WIN_OPENED:", opened)
		assert(opened, "Expected a primary vehicle to open VehicleViewWindow")
		wait_frames = 8
		stage = 4
		return false

	if stage == 4:
		if wait_frames > 0:
			wait_frames -= 1
			return false
		var sv_count := world_3d.get_active_subviewport_count()
		print("VERIFY_SUBVIEWPORT_COUNT:", sv_count, " stats=", world_3d.get_stats())
		assert(sv_count >= 1, "Expected at least 1 active embedded 3D sub-viewport for VehicleViewWindow")
		world_3d.set_camera_angles(45.0, 26.0, 20.0)
		world_3d.sync_from_openttd(0.016)
		wait_frames = 4
		stage = 5
		return false

	if stage == 5:
		if wait_frames > 0:
			wait_frames -= 1
			return false
		_maybe_save_shot("04_vehicle_window.png")

		# Test zoom controls (API, real Input.parse_input_event wheel & keyboard '+'/'-')
		var dist_before: float = float(world_3d.get_camera_angles()["distance_goal"])
		world_3d.zoom_camera(0.75)
		var dist_zoom_in: float = float(world_3d.get_camera_angles()["distance_goal"])
		if dist_zoom_in >= dist_before - 1.0:
			push_error("VERIFY_FAIL: zoom_camera(0.75) failed: before=%s after=%s" % [dist_before, dist_zoom_in])
			openttd.stop_game()
			quit(1)
			return true

		var wheel_out := InputEventMouseButton.new()
		wheel_out.button_index = MOUSE_BUTTON_WHEEL_DOWN
		wheel_out.pressed = true
		wheel_out.factor = 1.0
		wheel_out.position = Vector2(root.size) * Vector2(0.72, 0.50)
		Input.parse_input_event(wheel_out)
		Input.flush_buffered_events()
		var dist_wheel_out: float = float(world_3d.get_camera_angles()["distance_goal"])
		if dist_wheel_out <= dist_zoom_in + 0.5:
			push_error("VERIFY_FAIL: wheel out failed: in=%s wheel=%s" % [dist_zoom_in, dist_wheel_out])
			openttd.stop_game()
			quit(1)
			return true

		var key_plus := InputEventKey.new()
		key_plus.keycode = KEY_EQUAL
		key_plus.pressed = true
		Input.parse_input_event(key_plus)
		Input.flush_buffered_events()
		var dist_key_in: float = float(world_3d.get_camera_angles()["distance_goal"])
		if dist_key_in >= dist_wheel_out - 0.5:
			push_error("VERIFY_FAIL: key '+' failed: wheel=%s key=%s" % [dist_wheel_out, dist_key_in])
			openttd.stop_game()
			quit(1)
			return true

		# Test CameraHUD '+' and '-' zoom buttons directly
		var zoom_out_btn: Button = main_node.get_node("CameraHUD/Margin/VBox/TopRow/ZoomOutBtn")
		var zoom_in_btn: Button = main_node.get_node("CameraHUD/Margin/VBox/TopRow/ZoomInBtn")
		zoom_out_btn.pressed.emit()
		var dist_hud_out: float = float(world_3d.get_camera_angles()["distance_goal"])
		zoom_in_btn.pressed.emit()
		var dist_hud_in: float = float(world_3d.get_camera_angles()["distance_goal"])
		if dist_hud_out <= dist_key_in + 0.5 or dist_hud_in >= dist_hud_out - 0.5:
			push_error("VERIFY_FAIL: HUD zoom buttons failed: key=%s out=%s in=%s" % [dist_key_in, dist_hud_out, dist_hud_in])
			openttd.stop_game()
			quit(1)
			return true
		print("VERIFY_ZOOM_OK: before=", dist_before, " in=", dist_zoom_in, " wheel_out=", dist_wheel_out, " key_in=", dist_key_in, " hud_out=", dist_hud_out, " hud_in=", dist_hud_in)

		# Record chunks_rebuilt and wait 60 frames (~1-2s) to ensure idle animated houses/industries do NOT trigger oscillating rebuilds (still allows live signals + moving Train #2 across 156 chunks)
		world_3d.set_camera_angles(45.0, 38.0, 32.0)
		wait_frames = 60
		stage = 6
		set_meta("rebuilt_baseline", int(world_3d.get_stats()["chunks_rebuilt"]))
		return false

	if stage == 6:
		if wait_frames > 0:
			wait_frames -= 1
			return false
		var baseline := int(get_meta("rebuilt_baseline"))
		var after_60 := int(world_3d.get_stats()["chunks_rebuilt"])
		var delta_rebuilds := after_60 - baseline
		print("VERIFY_CHUNK_STABILITY_60F: baseline=", baseline, " after=", after_60, " delta=", delta_rebuilds)
		if delta_rebuilds > 160:
			push_error("VERIFY_FAIL: Excessive chunk rebuilds over 60 idle frames: delta=%d" % delta_rebuilds)
			openttd.stop_game()
			quit(1)
			return true

		print("VERIFY_ALL_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false

func _maybe_save_shot(filename: String) -> void:
	if screenshot_dir == "" or DisplayServer.get_name() == "headless":
		return
	var img_world := subvp.get_texture().get_image()
	if img_world != null:
		img_world.save_png(screenshot_dir.path_join("world_" + filename))
	var img_full := root.get_texture().get_image()
	if img_full != null:
		img_full.save_png(screenshot_dir.path_join("full_" + filename))
