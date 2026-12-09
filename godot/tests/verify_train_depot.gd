extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var target_tx := 0
var target_ty := 0
var existing_rail_depot := Vector2i(-1, -1)
var existing_road_depot := Vector2i(-1, -1)

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_DEPOT_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_depot_verify"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _to_win_pos(logical_pos: Vector2) -> Vector2:
	var vp_sz := main_node.get_viewport_rect().size
	var win_sz := Vector2(get_root().size)
	if vp_sz.x > 0.0 and vp_sz.y > 0.0 and win_sz.x > 0.0 and win_sz.y > 0.0:
		return Vector2(logical_pos.x * win_sz.x / vp_sz.x, logical_pos.y * win_sz.y / vp_sz.y)
	return logical_pos

func _save_shot(fname: String, full_root: bool = false) -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img: Image = null
	if full_root:
		img = get_root().get_texture().get_image()
	else:
		img = subvp.get_texture().get_image()
	if img != null:
		img.save_png(shot_dir.path_join(fname))
		print("DEPOT_SHOT:", shot_dir.path_join(fname))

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

func _yaw_facing_dir(d: int) -> float:
	# Camera sits at target + offset(sin(yaw), ..., cos(yaw)). To look INTO doorway pointing along DiagDir d:
	match d:
		0: return 290.0 # NE = -X -> look from -X/+Z slightly angled
		1: return 25.0  # SE = +Z -> look from +Z
		2: return 70.0  # SW = +X -> look from +X
		3: return 205.0 # NW = -Z -> look from -Z
		_: return 45.0

func _find_flat_clear_site() -> Vector2i:
	var st := world_3d.get_stats()
	var sx := int(st.get("map_size_x", 256))
	var sy := int(st.get("map_size_y", 256))
	var cx0 := sx / 2
	var cy0 := sy / 2
	for r in range(0, 48):
		for dy in range(-r, r + 1):
			for dx in range(-r, r + 1):
				var tx := cx0 + dx
				var ty := cy0 + dy
				if tx < 6 or ty < 6 or tx >= sx - 6 or ty >= sy - 6:
					continue
				var info := world_3d.get_tile_info(tx, ty)
				if String(info.get("tile_class", "")) != "clear":
					continue
				var h0 := int(info.get("corner_n", -1))
				if h0 < 0 or int(info.get("corner_w", -2)) != h0 or int(info.get("corner_e", -2)) != h0 or int(info.get("corner_s", -2)) != h0:
					continue
				var all_ok := true
				for n_off in [Vector2i(-1, 0), Vector2i(0, 1), Vector2i(1, 0), Vector2i(0, -1)]:
					var ninfo := world_3d.get_tile_info(tx + n_off.x, ty + n_off.y)
					var ncls := String(ninfo.get("tile_class", ""))
					if ncls != "clear" and ncls != "trees":
						all_ok = false
						break
					if int(ninfo.get("corner_n", -2)) != h0 or int(ninfo.get("corner_w", -2)) != h0 or int(ninfo.get("corner_e", -2)) != h0 or int(ninfo.get("corner_s", -2)) != h0:
						all_ok = false
						break
				if all_ok:
					return Vector2i(tx, ty)
	return Vector2i(-1, -1)

func _fail(msg: String) -> void:
	push_error("VERIFY_DEPOT_FAIL: " + msg)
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

	# Stage 0: Wait for initial savegame and locate existing depots
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			var samples := world_3d.get_transport_samples()
			for s in samples:
				var k := String(s.get("kind", ""))
				if k == "rail_depot" and existing_rail_depot.x < 0:
					existing_rail_depot = Vector2i(int(s["tx"]), int(s["ty"]))
				elif k == "road_depot" and existing_road_depot.x < 0:
					existing_road_depot = Vector2i(int(s["tx"]), int(s["ty"]))
			if existing_rail_depot.x >= 0:
				var dinfo := world_3d.get_tile_info(existing_rail_depot.x, existing_rail_depot.y)
				var yaw := _yaw_facing_dir(int(dinfo.get("dir", 1)))
				world_3d.jump_to_tile(existing_rail_depot.x, existing_rail_depot.y)
				world_3d.set_camera_angles(yaw, 28.0, 6.2)
				world_3d.sync_from_openttd(0.25)
				wait_frames = 14
				stage = 1
			else:
				stage = 2
		elif frames > 400:
			_fail("Timed out waiting for savegame")
			return true
		return false

	# Stage 1: Capture existing rail depot, then road depot
	if stage == 1:
		_save_shot("01_existing_rail_depot.png")
		if existing_road_depot.x >= 0:
			var rinfo := world_3d.get_tile_info(existing_road_depot.x, existing_road_depot.y)
			var ryaw := _yaw_facing_dir(int(rinfo.get("dir", 1)))
			world_3d.jump_to_tile(existing_road_depot.x, existing_road_depot.y)
			world_3d.set_camera_angles(ryaw, 28.0, 6.2)
			world_3d.sync_from_openttd(0.25)
			wait_frames = 14
			stage = 101
		else:
			stage = 2
		return false

	if stage == 101:
		_save_shot("02_existing_road_depot.png")
		stage = 2
		return false

	# Stage 2: Start new Temperate game to test live depot placement + auto-track
	if stage == 2:
		openttd.start_new_game(0, 42424)
		wait_frames = 20
		stage = 3
		return false

	if stage == 3:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		var site := _find_flat_clear_site()
		if site.x < 0:
			_fail("Could not find flat clear site")
			return true
		target_tx = site.x
		target_ty = site.y
		print("FLAT_SITE_FOUND:", target_tx, ",", target_ty)
		world_3d.jump_to_tile(target_tx, target_ty)
		world_3d.set_camera_angles(45.0, 38.0, 14.0)
		world_3d.sync_from_openttd(1.0)
		wait_frames = 12
		stage = 4
		return false

	# Stage 4: Open Rail dropdown -> select first rail type -> open Rail Toolbar
	if stage == 4:
		openttd.trigger_toolbar_button(21) # WID_TN_RAILS
		wait_frames = 6
		stage = 5
		return false

	if stage == 5:
		var tbs: Dictionary = openttd.get_toolbar_state()
		var items: Array = tbs.get("dropdown_items", [])
		if items.is_empty():
			_fail("Rail dropdown had no items: " + str(tbs))
			return true
		openttd.select_toolbar_dropdown(int((items[0] as Dictionary).get("result", 0)))
		wait_frames = 8
		stage = 6
		return false

	# Stage 6: Press '7' to activate Build Train Depot tool, hover center tile
	if stage == 6:
		_send_key(KEY_7, 55)
		wait_frames = 6
		stage = 7
		return false

	if stage == 7:
		var vp_center := _to_win_pos(main_node.get_viewport_rect().size * 0.5)
		_send_mouse_move(vp_center)
		wait_frames = 8
		stage = 8
		return false

	# Stage 8: Capture hover preview with directional exit arrow, then click to build depot
	if stage == 8:
		var pick := world_3d.raycast_screen(main_node.get_viewport_rect().size * 0.5)
		print("HOVER_PICK:", pick)
		_save_shot("03_depot_hover_preview.png", true)
		var vp_center := _to_win_pos(main_node.get_viewport_rect().size * 0.5)
		_send_left_click(vp_center)
		wait_frames = 12
		stage = 9
		return false

	# Stage 9: Assert depot built & connecting track built automatically on exit tile!
	if stage == 9:
		var dinfo := world_3d.get_tile_info(target_tx, target_ty)
		print("BUILT_DEPOT_INFO:", dinfo)
		if String(dinfo.get("tile_class", "")) != "depot" or int(dinfo.get("variant", -1)) != 0:
			_fail("Expected train depot at (%d,%d), got %s" % [target_tx, target_ty, str(dinfo)])
			return true
		var dir := int(dinfo.get("dir", -1))
		var dx := -1 if dir == 0 else (1 if dir == 2 else 0)
		var dy := 1 if dir == 1 else (-1 if dir == 3 else 0)
		var exit_info := world_3d.get_tile_info(target_tx + dx, target_ty + dy)
		print("EXIT_TILE_INFO:", exit_info)
		if String(exit_info.get("tile_class", "")) != "rail" or int(exit_info.get("rail_bits", 0)) == 0:
			_fail("Expected automatic connecting track at exit tile (%d,%d), got %s" % [target_tx + dx, target_ty + dy, str(exit_info)])
			return true

		# Close rail toolbar/tool with Escape and orbit to look cleanly into open engine-shed doorway
		_send_key(KEY_ESCAPE, 0)
		world_3d.set_camera_angles(_yaw_facing_dir(dir), 28.0, 6.2)
		world_3d.sync_from_openttd(0.25)
		wait_frames = 14
		stage = 10
		return false

	if stage == 10:
		_save_shot("04_newly_built_train_depot_front.png")
		print("VERIFY_TRAIN_DEPOT_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
