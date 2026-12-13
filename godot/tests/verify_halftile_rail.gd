extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""

var target_tx := -1
var target_ty := -1
var click_attempts := []

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_HALFTILE_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_halftile_rail_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _fail(msg: String) -> void:
	push_error("VERIFY_HALFTILE_RAIL_FAIL: " + msg)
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
		print("HALFTILE_SHOT:", p)

func _to_win_pos(logical_pos: Vector2) -> Vector2:
	var vp_sz := main_node.get_viewport_rect().size
	var win_sz := Vector2(get_root().size)
	if vp_sz.x > 0.0 and vp_sz.y > 0.0 and win_sz.x > 0.0 and win_sz.y > 0.0:
		return Vector2(logical_pos.x * win_sz.x / vp_sz.x, logical_pos.y * win_sz.y / vp_sz.y)
	return logical_pos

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

func _find_single_corner_slope() -> Vector2i:
	var st := world_3d.get_stats()
	var sx := int(st.get("map_size_x", 256))
	var sy := int(st.get("map_size_y", 256))
	var cx0 := sx / 2
	var cy0 := sy / 2
	for r in range(2, 60):
		for dy in range(-r, r + 1):
			for dx in range(-r, r + 1):
				var tx := cx0 + dx
				var ty := cy0 + dy
				if tx < 8 or ty < 8 or tx >= sx - 8 or ty >= sy - 8:
					continue
				var ti := world_3d.get_tile_info(tx, ty)
				if String(ti.get("tile_class", "")) != "clear":
					continue
				var cn := int(ti.get("corner_n", 0))
				var cw := int(ti.get("corner_w", 0))
				var ce := int(ti.get("corner_e", 0))
				var cs := int(ti.get("corner_s", 0))
				# Prefer SLOPE_N (only corner_n raised by 1)
				if cn == cw + 1 and cw == ce and ce == cs and cw > 0:
					return Vector2i(tx, ty)
	return Vector2i(-1, -1)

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
			var site := _find_single_corner_slope()
			if site.x < 0:
				_fail("Could not find clear single-corner-raised slope tile")
				return true
			target_tx = site.x
			target_ty = site.y
			print("SLOPED_SITE_FOUND:", target_tx, ",", target_ty, " info=", world_3d.get_tile_info(target_tx, target_ty))
			world_3d.jump_to_tile(target_tx, target_ty)
			world_3d.set_camera_angles(45.0, 38.0, 12.0)
			world_3d.sync_from_openttd(1.0)
			wait_frames = 12
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	if stage == 1:
		openttd.trigger_toolbar_button(21) # WID_TN_RAILS
		wait_frames = 6
		stage = 2
		return false

	if stage == 2:
		var tbs := openttd.get_toolbar_state()
		var items: Array = tbs.get("dropdown_items", [])
		if items.is_empty():
			_fail("Rail dropdown empty")
			return true
		openttd.select_toolbar_dropdown(int((items[0] as Dictionary).get("result", 0)))
		# Queue upper horizontal (KEY_3) probes on SLOPE_N so TRACK_BIT_UPPER (4) triggers HalftileFoundation(Corner::N)
		click_attempts = [
			{"key": KEY_3, "cp": 51, "off": Vector2(0.0, -22.0)},
			{"key": KEY_3, "cp": 51, "off": Vector2(0.0, -16.0)},
			{"key": KEY_3, "cp": 51, "off": Vector2(0.0, -10.0)},
			{"key": KEY_3, "cp": 51, "off": Vector2(0.0, -4.0)},
			{"key": KEY_3, "cp": 51, "off": Vector2(0.0, 2.0)},
			{"key": KEY_3, "cp": 51, "off": Vector2(0.0, 8.0)},
		]
		wait_frames = 8
		stage = 3
		return false

	if stage == 3:
		if click_attempts.is_empty():
			_fail("Could not build TRACK_BIT_UPPER halftile track on SLOPE_N (%d,%d), last=%s" % [target_tx, target_ty, str(world_3d.get_tile_info(target_tx, target_ty))])
			return true
		var cur: Dictionary = click_attempts[0]
		_send_key(cur["key"], int(cur["cp"]))
		wait_frames = 5
		stage = 4
		return false

	if stage == 4:
		var cur: Dictionary = click_attempts[0]
		var logical_center := main_node.get_viewport_rect().size * 0.5 + Vector2(cur["off"])
		var vp_sz := main_node.get_viewport_rect().size
		var sub_pos := Vector2(logical_center.x / vp_sz.x * subvp.get_visible_rect().size.x, logical_center.y / vp_sz.y * subvp.get_visible_rect().size.y)
		var pick := world_3d.raycast_screen(sub_pos)
		if int(pick.get("tx", -1)) == target_tx and int(pick.get("ty", -1)) == target_ty:
			_send_left_click(_to_win_pos(logical_center))
		wait_frames = 8
		stage = 5
		return false

	if stage == 5:
		click_attempts.pop_front()
		world_3d.sync_from_openttd(0.2)
		var info := world_3d.get_tile_info(target_tx, target_ty)
		if String(info.get("tile_class", "")) == "rail" and (int(info.get("rail_bits", 0)) & 4) != 0:
			print("BUILT_HALFTILE_RAIL_INFO:", info)
			wait_frames = 10
			stage = 6
		else:
			stage = 3
		return false

	if stage == 6:
		world_3d.sync_from_openttd(0.2)
		_save_shot("halftile_rail.png")
		print("VERIFY_HALFTILE_RAIL_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
