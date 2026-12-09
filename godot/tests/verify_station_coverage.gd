extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var airport_pos := Vector2i(-1, -1)

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_COVERAGE_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_coverage_verify"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _to_win_pos(logical_pos: Vector2) -> Vector2:
	var vp_sz := main_node.get_viewport_rect().size
	var win_sz := Vector2(get_root().size)
	if vp_sz.x > 0.0 and vp_sz.y > 0.0 and win_sz.x > 0.0 and win_sz.y > 0.0:
		return Vector2(logical_pos.x * win_sz.x / vp_sz.x, logical_pos.y * win_sz.y / vp_sz.y)
	return logical_pos

func _save_shot(fname: String, full_root: bool = true) -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img: Image = get_root().get_texture().get_image() if full_root else subvp.get_texture().get_image()
	if img != null:
		img.save_png(shot_dir.path_join(fname))
		print("COVERAGE_SHOT:", shot_dir.path_join(fname))

func _send_key(keycode: Key, unicode_cp: int) -> void:
	var ev_d := InputEventKey.new()
	ev_d.keycode = keycode
	ev_d.unicode = unicode_cp
	ev_d.pressed = true
	Input.parse_input_event(ev_d)
	var ev_u := InputEventKey.new()
	ev_u.keycode = keycode
	ev_u.unicode = unicode_cp
	ev_u.pressed = false
	Input.parse_input_event(ev_u)
	Input.flush_buffered_events()

func _send_mouse_move(pos: Vector2) -> void:
	var ev := InputEventMouseMotion.new()
	ev.position = pos
	ev.global_position = pos
	Input.parse_input_event(ev)
	Input.flush_buffered_events()

func _fail(msg: String) -> void:
	push_error("VERIFY_COVERAGE_FAIL: " + msg)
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
		subvp = main_node.get_node("WorldViewportContainer/WorldViewport")
		return false

	if world_3d == null or openttd == null:
		return false

	if wait_frames > 0:
		wait_frames -= 1
		return false

	# Stage 0: Wait for initial savegame, record airport location, then start fresh Temperate map
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			for s in world_3d.get_transport_samples():
				if String(s.get("kind", "")) == "airport":
					airport_pos = Vector2i(int(s["tx"]), int(s["ty"]))
					break
			openttd.start_new_game(0, 42424)
			wait_frames = 20
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	if stage == 1:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		# Focus near a town / hill edge so terrain-conforming coverage looks clear
		var target := Vector2i(128, 128)
		for l in openttd.get_menu_state().values():
			pass
		world_3d.jump_to_tile(target.x, target.y)
		world_3d.set_camera_angles(45.0, 40.0, 22.0)
		world_3d.sync_from_openttd(1.0)
		openttd.execute_console_command("setting gui.station_show_coverage 1")
		wait_frames = 10
		stage = 2
		return false

	# Stage 2: Open Rail Construction Toolbar
	if stage == 2:
		openttd.trigger_toolbar_button(21) # WID_TN_RAILS
		wait_frames = 6
		stage = 3
		return false

	if stage == 3:
		var tbs := openttd.get_toolbar_state()
		var items: Array = tbs.get("dropdown_items", [])
		if items.is_empty():
			_fail("No rail dropdown items")
			return true
		openttd.select_toolbar_dropdown(int((items[0] as Dictionary).get("result", 0)))
		wait_frames = 8
		stage = 4
		return false

	# Stage 4: Press '9' for Build Rail Station + hover viewport center
	if stage == 4:
		_send_key(KEY_9, 57)
		wait_frames = 6
		stage = 5
		return false

	if stage == 5:
		var hover_pt := _to_win_pos(main_node.get_viewport_rect().size * Vector2(0.35, 0.65))
		_send_mouse_move(hover_pt)
		wait_frames = 10
		stage = 6
		return false

	# Stage 6: Assert placement coverage area is populated & visible
	if stage == 6:
		var pick := world_3d.raycast_screen(main_node.get_viewport_rect().size * Vector2(0.35, 0.65))
		var st := world_3d.get_stats()
		var cov_cnt := int(st.get("coverage_tile_count", 0))
		print("STATION_COVERAGE_PICK:", pick, " STATION_COVERAGE_ON_COUNT:", cov_cnt)
		_save_shot("01_station_placement_coverage_on.png", true)
		if cov_cnt < 40:
			_fail("Expected coverage_tile_count >= 40 when coverage is ON, got " + str(cov_cnt))
			return true

		# Turn coverage highlight OFF and re-open station placement
		openttd.execute_console_command("setting gui.station_show_coverage 0")
		_send_key(KEY_ESCAPE, 0)
		wait_frames = 6
		stage = 7
		return false

	if stage == 7:
		_send_key(KEY_9, 57)
		wait_frames = 6
		stage = 8
		return false

	if stage == 8:
		var hover_pt := _to_win_pos(main_node.get_viewport_rect().size * Vector2(0.35, 0.65))
		_send_mouse_move(hover_pt)
		wait_frames = 8
		stage = 9
		return false

	if stage == 9:
		var st := world_3d.get_stats()
		var cov_off := int(st.get("coverage_tile_count", -1))
		print("STATION_COVERAGE_OFF_COUNT:", cov_off)
		if cov_off != 0:
			_fail("Expected coverage_tile_count == 0 when coverage is OFF, got " + str(cov_off))
			return true
		_save_shot("02_station_placement_coverage_off.png", true)

		# Test Airport placement coverage ON across wider area & hills
		_send_key(KEY_ESCAPE, 0)
		openttd.execute_console_command("setting gui.station_show_coverage 1")
		world_3d.set_camera_angles(45.0, 42.0, 30.0)
		world_3d.sync_from_openttd(0.5)
		openttd.trigger_toolbar_button(25) # WID_TN_AIR
		wait_frames = 6
		stage = 10
		return false

	if stage == 10:
		var tbs := openttd.get_toolbar_state()
		var items: Array = tbs.get("dropdown_items", [])
		if items.is_empty():
			_fail("No air dropdown items")
			return true
		openttd.select_toolbar_dropdown(int((items[0] as Dictionary).get("result", 0)))
		wait_frames = 8
		stage = 11
		return false

	if stage == 11:
		_send_key(KEY_1, 49) # WID_AT_AIRPORT
		wait_frames = 6
		stage = 12
		return false

	if stage == 12:
		var hover_pt := _to_win_pos(main_node.get_viewport_rect().size * Vector2(0.35, 0.65))
		_send_mouse_move(hover_pt)
		wait_frames = 10
		stage = 13
		return false

	if stage == 13:
		var st := world_3d.get_stats()
		var air_cov := int(st.get("coverage_tile_count", 0))
		print("AIRPORT_COVERAGE_ON_COUNT:", air_cov)
		if air_cov < 80:
			_fail("Expected airport coverage_tile_count >= 80, got " + str(air_cov))
			return true
		_save_shot("03_airport_placement_coverage_on.png", true)
		print("VERIFY_STATION_COVERAGE_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
