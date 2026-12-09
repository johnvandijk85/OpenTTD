extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""

var rail_base_site := Vector2i(-1, -1)
var bus_base_site := Vector2i(-1, -1)
var cur_pick := {}

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_STATION_DIR_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_station_dir_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _to_win_pos(logical_pos: Vector2) -> Vector2:
	var vp_sz := main_node.get_viewport_rect().size
	var win_sz := Vector2(get_root().size)
	if vp_sz.x > 0.0 and vp_sz.y > 0.0 and win_sz.x > 0.0 and win_sz.y > 0.0:
		return Vector2(logical_pos.x * win_sz.x / vp_sz.x, logical_pos.y * win_sz.y / vp_sz.y)
	return logical_pos

func _frac_to_win(frac: Vector2) -> Vector2:
	return _to_win_pos(main_node.get_viewport_rect().size * frac)

func _ui_btn(right_offset: float, top_px: float) -> Vector2:
	var vp_sz := main_node.get_viewport_rect().size
	return _to_win_pos(Vector2(vp_sz.x - right_offset, top_px))

func _raycast_frac(frac: Vector2) -> Dictionary:
	return world_3d.raycast_screen(Vector2(subvp.size) * frac)

func _save_shot(fname: String, full_root: bool = true) -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img: Image = get_root().get_texture().get_image() if full_root else subvp.get_texture().get_image()
	if img != null:
		img.save_png(shot_dir.path_join(fname))
		print("STATION_DIR_SHOT:", shot_dir.path_join(fname))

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

func _send_left_click(pos: Vector2) -> void:
	_send_mouse_move(pos)
	var ev_d := InputEventMouseButton.new()
	ev_d.button_index = MOUSE_BUTTON_LEFT
	ev_d.pressed = true
	ev_d.position = pos
	ev_d.global_position = pos
	Input.parse_input_event(ev_d)
	var ev_u := InputEventMouseButton.new()
	ev_u.button_index = MOUSE_BUTTON_LEFT
	ev_u.pressed = false
	ev_u.position = pos
	ev_u.global_position = pos
	Input.parse_input_event(ev_u)
	Input.flush_buffered_events()

func _is_flat_clear_block(x0: int, y0: int, w: int, h: int) -> bool:
	var first := world_3d.get_tile_info(x0, y0)
	var h0 := int(first.get("corner_n", -1))
	if h0 < 1:
		return false
	for dy in range(h):
		for dx in range(w):
			var info := world_3d.get_tile_info(x0 + dx, y0 + dy)
			var cls := String(info.get("tile_class", ""))
			if cls != "clear" and cls != "trees":
				return false
			if int(info.get("corner_n", -2)) != h0 or int(info.get("corner_w", -2)) != h0 or int(info.get("corner_e", -2)) != h0 or int(info.get("corner_s", -2)) != h0:
				return false
	return true

func _find_flat_block(w: int, h: int, exclude_origin: Vector2i = Vector2i(-999, -999)) -> Vector2i:
	var st := world_3d.get_stats()
	var sx := int(st.get("map_size_x", 256))
	var sy := int(st.get("map_size_y", 256))
	var cx0 := sx / 2
	var cy0 := sy / 2
	for r in range(0, 90, 2):
		for dy in range(-r, r + 1, 2):
			for dx in range(-r, r + 1, 2):
				var tx := cx0 + dx
				var ty := cy0 + dy
				if tx < 10 or ty < 10 or tx + w >= sx - 10 or ty + h >= sy - 10:
					continue
				if exclude_origin.x >= 0 and abs(tx - exclude_origin.x) < 22 and abs(ty - exclude_origin.y) < 22:
					continue
				if _is_flat_clear_block(tx, ty, w, h):
					return Vector2i(tx, ty)
	return Vector2i(-1, -1)

func _aim_hover_at_tile(desired_tx: int, desired_ty: int, screen_frac: Vector2) -> void:
	world_3d.jump_to_tile(desired_tx, desired_ty)
	world_3d.sync_from_openttd(1.0)
	var probe := _raycast_frac(screen_frac)
	if probe.get("hit", false):
		var dx := desired_tx - int(probe["tx"])
		var dy := desired_ty - int(probe["ty"])
		world_3d.jump_to_tile(desired_tx + dx, desired_ty + dy)
		world_3d.sync_from_openttd(1.0)

func _fail(msg: String) -> void:
	push_error("VERIFY_STATION_DIR_FAIL: " + msg)
	openttd.stop_game()
	quit(1)

func _assert_rail_station_tiles(tx: int, ty: int, expected_dir: int, span_x: int, span_y: int, label: String) -> void:
	var expected_rail_bits := 1 << expected_dir
	for dy in range(span_y):
		for dx in range(span_x):
			var info := world_3d.get_tile_info(tx + dx, ty + dy)
			if String(info.get("tile_class", "")) != "station" or int(info.get("rail_bits", 0)) != expected_rail_bits:
				_fail("%s: expected rail station rail_bits=%d at (%d,%d), got %s" % [label, expected_rail_bits, tx + dx, ty + dy, str(info)])
				return
			if int(info.get("dir", -1)) != expected_dir:
				_fail("%s: expected rail station dir=%d at (%d,%d), got %s" % [label, expected_dir, tx + dx, ty + dy, str(info)])
				return
	print("ASSERT_OK:", label, " base=(", tx, ",", ty, ") dir=", expected_dir, " rail_bits=", expected_rail_bits)

func _assert_bus_stop(tx: int, ty: int, expected_variant: int, expected_dir: int, label: String) -> void:
	var info := world_3d.get_tile_info(tx, ty)
	if String(info.get("tile_class", "")) != "station" or int(info.get("rail_bits", -1)) != 0:
		_fail("%s: expected bus stop at (%d,%d), got %s" % [label, tx, ty, str(info)])
		return
	if int(info.get("variant", -1)) != expected_variant or int(info.get("dir", -1)) != expected_dir:
		_fail("%s: expected bus variant=%d dir=%d at (%d,%d), got %s" % [label, expected_variant, expected_dir, tx, ty, str(info)])
		return
	print("ASSERT_OK:", label, " tile=(", tx, ",", ty, ") variant=", expected_variant, " dir=", expected_dir)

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

	# Stage 0: Wait for initial world, then start clean Temperate game
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 20:
			openttd.start_new_game(0, 42424)
			wait_frames = 20
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	# Stage 1: Find flat clear terrain blocks & set default yaw=45
	if stage == 1:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		rail_base_site = _find_flat_block(12, 12)
		bus_base_site = _find_flat_block(10, 10, rail_base_site)
		if rail_base_site.x < 0 or bus_base_site.x < 0:
			_fail("Could not find flat blocks for station tests")
			return true
		print("FLAT_BLOCKS: rail=", rail_base_site, " bus=", bus_base_site, " subvp=", subvp.size, " vp=", main_node.get_viewport_rect().size, " root=", get_root().size)
		world_3d.set_camera_angles(45.0, 44.0, 18.0)
		_aim_hover_at_tile(rail_base_site.x + 1, rail_base_site.y + 1, Vector2(0.28, 0.56))
		openttd.execute_console_command("setting gui.station_dragdrop 0")
		openttd.execute_console_command("setting gui.station_numtracks 1")
		openttd.execute_console_command("setting gui.station_platlength 3")
		openttd.execute_console_command("setting gui.station_show_coverage 0")
		wait_frames = 10
		stage = 2
		return false

	# Stage 2: Open Rail dropdown -> first rail type -> open Rail Station Selection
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

	if stage == 4:
		_send_key(KEY_9, 57) # Build Rail Station
		wait_frames = 8
		stage = 5
		return false

	# Stage 5: Click left '/' button (WID_BRAS_PLATFORM_DIR_X) and hover terrain at yaw=45
	if stage == 5:
		_send_left_click(_ui_btn(647.0, 200.0))
		wait_frames = 4
		stage = 6
		return false

	if stage == 6:
		_send_mouse_move(_frac_to_win(Vector2(0.28, 0.56)))
		wait_frames = 8
		stage = 7
		return false

	if stage == 7:
		cur_pick = _raycast_frac(Vector2(0.28, 0.56))
		print("RAIL_SLASH_PICK_45:", cur_pick)
		if not cur_pick.get("hit", false):
			_fail("Rail '/' hover did not hit terrain")
			return true
		_save_shot("01_rail_slash_preview_45.png", true)
		_send_left_click(_frac_to_win(Vector2(0.28, 0.56)))
		wait_frames = 10
		stage = 8
		return false

	# Stage 8: Assert left '/' button at yaw=45 built Axis::Y (dir=1) spanning 3 tiles along ty!
	if stage == 8:
		var ptx := int(cur_pick["tx"])
		var pty := int(cur_pick["ty"])
		_assert_rail_station_tiles(ptx, pty, 1, 1, 3, "rail_slash_yaw45")

		# Click right '\' button (WID_BRAS_PLATFORM_DIR_Y) & aim second clear spot inside flat block
		_send_left_click(_ui_btn(512.0, 200.0))
		_aim_hover_at_tile(rail_base_site.x + 5, rail_base_site.y + 6, Vector2(0.32, 0.64))
		wait_frames = 6
		stage = 9
		return false

	if stage == 9:
		_send_mouse_move(_frac_to_win(Vector2(0.32, 0.64)))
		wait_frames = 8
		stage = 10
		return false

	if stage == 10:
		cur_pick = _raycast_frac(Vector2(0.32, 0.64))
		print("RAIL_BACKSLASH_PICK_45:", cur_pick)
		if not cur_pick.get("hit", false):
			_fail("Rail '\\' hover did not hit terrain")
			return true
		_save_shot("02_rail_backslash_preview_45.png", true)
		_send_left_click(_frac_to_win(Vector2(0.32, 0.64)))
		wait_frames = 10
		stage = 11
		return false

	# Stage 11: Assert right '\' button at yaw=45 built Axis::X (dir=0) spanning 3 tiles along tx!
	if stage == 11:
		var ptx := int(cur_pick["tx"])
		var pty := int(cur_pick["ty"])
		_assert_rail_station_tiles(ptx, pty, 0, 3, 1, "rail_backslash_yaw45")
		_save_shot("03_rail_both_built_45.png", true)

		# Rotate camera to yaw=135 and select left '/' button again!
		world_3d.set_camera_angles(135.0, 44.0, 18.0)
		_aim_hover_at_tile(rail_base_site.x + 8, rail_base_site.y + 1, Vector2(0.28, 0.62))
		_send_left_click(_ui_btn(647.0, 200.0))
		wait_frames = 10
		stage = 12
		return false

	if stage == 12:
		_send_mouse_move(_frac_to_win(Vector2(0.28, 0.62)))
		wait_frames = 8
		stage = 13
		return false

	if stage == 13:
		cur_pick = _raycast_frac(Vector2(0.28, 0.62))
		print("RAIL_SLASH_PICK_135:", cur_pick)
		if not cur_pick.get("hit", false):
			_fail("Rail '/' hover at yaw=135 did not hit terrain")
			return true
		_save_shot("04_rail_slash_preview_135.png", true)
		_send_left_click(_frac_to_win(Vector2(0.28, 0.62)))
		wait_frames = 10
		stage = 14
		return false

	# Stage 14: Assert '/' at yaw=135 built Axis::X (dir=0) spanning 3 tiles along tx!
	if stage == 14:
		var ptx := int(cur_pick["tx"])
		var pty := int(cur_pick["ty"])
		_assert_rail_station_tiles(ptx, pty, 0, 3, 1, "rail_slash_yaw135")
		_save_shot("05_rail_slash_built_135.png", true)

		# Close rail station picker & toolbar, reset camera to yaw=45 at bus_base_site
		_send_key(KEY_ESCAPE, 0)
		_send_key(KEY_ESCAPE, 0)
		world_3d.set_camera_angles(45.0, 42.0, 14.0)
		_aim_hover_at_tile(bus_base_site.x + 4, bus_base_site.y + 4, Vector2(0.28, 0.56))
		wait_frames = 8
		stage = 15
		return false

	# Stage 15: Open Road dropdown -> select Road -> press '6' for Bus Station picker
	if stage == 15:
		openttd.trigger_toolbar_button(22) # WID_TN_ROADS
		wait_frames = 6
		stage = 16
		return false

	if stage == 16:
		var tbs := openttd.get_toolbar_state()
		var items: Array = tbs.get("dropdown_items", [])
		if items.is_empty():
			_fail("No road dropdown items")
			return true
		openttd.select_toolbar_dropdown(int((items[0] as Dictionary).get("result", 0)))
		wait_frames = 8
		stage = 17
		return false

	if stage == 17:
		_send_key(KEY_6, 54) # WID_ROT_BUS_STATION
		wait_frames = 8
		stage = 18
		return false

	# Stage 18: Hover left area to verify default bus station bay direction & inspect bus picker bounds
	if stage == 18:
		_send_mouse_move(_frac_to_win(Vector2(0.28, 0.56)))
		wait_frames = 8
		stage = 19
		return false

	if stage == 19:
		cur_pick = _raycast_frac(Vector2(0.28, 0.56))
		print("BUS_DEFAULT_PICK_45:", cur_pick)
		if not cur_pick.get("hit", false):
			_fail("Bus hover did not hit terrain")
			return true
		_save_shot("06_bus_picker_preview_45.png", true)
		_send_left_click(_frac_to_win(Vector2(0.28, 0.56)))
		wait_frames = 10
		stage = 20
		return false

	# Stage 20: Assert default Bus stop (NW '↖' -> at yaw=45 builds dir == NE (0), facing top-left!)
	if stage == 20:
		var ptx := int(cur_pick["tx"])
		var pty := int(cur_pick["ty"])
		_assert_bus_stop(ptx, pty, 0, 0, "bus_default_nw_yaw45")

		# Click NE ('↗') button
		_send_left_click(_ui_btn(422.0, 212.0))
		_aim_hover_at_tile(bus_base_site.x + 2, bus_base_site.y + 4, Vector2(0.26, 0.56))
		wait_frames = 6
		stage = 21
		return false

	if stage == 21:
		_send_mouse_move(_frac_to_win(Vector2(0.26, 0.56)))
		wait_frames = 8
		stage = 22
		return false

	if stage == 22:
		cur_pick = _raycast_frac(Vector2(0.26, 0.56))
		if not cur_pick.get("hit", false):
			_fail("Bus NE hover did not hit terrain")
			return true
		_send_left_click(_frac_to_win(Vector2(0.26, 0.56)))
		wait_frames = 8
		stage = 23
		return false

	if stage == 23:
		_assert_bus_stop(int(cur_pick["tx"]), int(cur_pick["ty"]), 0, 3, "bus_ne_yaw45")

		# Click SE ('↘') button
		_send_left_click(_ui_btn(422.0, 326.0))
		_aim_hover_at_tile(bus_base_site.x + 4, bus_base_site.y + 6, Vector2(0.30, 0.62))
		wait_frames = 6
		stage = 24
		return false

	if stage == 24:
		_send_mouse_move(_frac_to_win(Vector2(0.30, 0.62)))
		wait_frames = 8
		stage = 25
		return false

	if stage == 25:
		cur_pick = _raycast_frac(Vector2(0.30, 0.62))
		if not cur_pick.get("hit", false):
			_fail("Bus SE hover did not hit terrain")
			return true
		_send_left_click(_frac_to_win(Vector2(0.30, 0.62)))
		wait_frames = 8
		stage = 26
		return false

	if stage == 26:
		_assert_bus_stop(int(cur_pick["tx"]), int(cur_pick["ty"]), 0, 2, "bus_se_yaw45")

		# Click drive-through '/' (WID_BROS_STATION_X)
		_send_left_click(_ui_btn(280.0, 212.0))
		_aim_hover_at_tile(bus_base_site.x + 6, bus_base_site.y + 4, Vector2(0.34, 0.56))
		wait_frames = 6
		stage = 27
		return false

	if stage == 27:
		_send_mouse_move(_frac_to_win(Vector2(0.34, 0.56)))
		wait_frames = 8
		stage = 28
		return false

	if stage == 28:
		cur_pick = _raycast_frac(Vector2(0.34, 0.56))
		if not cur_pick.get("hit", false):
			_fail("Bus drive-through '/' hover did not hit terrain")
			return true
		_save_shot("07_bus_dt_slash_preview_45.png", true)
		_send_left_click(_frac_to_win(Vector2(0.34, 0.56)))
		wait_frames = 8
		stage = 29
		return false

	if stage == 29:
		_assert_bus_stop(int(cur_pick["tx"]), int(cur_pick["ty"]), 1, 1, "bus_dt_slash_yaw45")

		# Click drive-through '\' (WID_BROS_STATION_Y)
		_send_left_click(_ui_btn(280.0, 326.0))
		_aim_hover_at_tile(bus_base_site.x + 6, bus_base_site.y + 6, Vector2(0.34, 0.64))
		wait_frames = 6
		stage = 30
		return false

	if stage == 30:
		_send_mouse_move(_frac_to_win(Vector2(0.34, 0.64)))
		wait_frames = 8
		stage = 31
		return false

	if stage == 31:
		cur_pick = _raycast_frac(Vector2(0.34, 0.64))
		if not cur_pick.get("hit", false):
			_fail("Bus drive-through '\\' hover did not hit terrain")
			return true
		_send_left_click(_frac_to_win(Vector2(0.34, 0.64)))
		wait_frames = 10
		stage = 32
		return false

	if stage == 32:
		_assert_bus_stop(int(cur_pick["tx"]), int(cur_pick["ty"]), 1, 0, "bus_dt_backslash_yaw45")
		_save_shot("08_bus_all_built_45.png", true)
		print("VERIFY_STATION_DIRECTION_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
