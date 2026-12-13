extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""

var target_tid := -1
var target_name := ""
var target_subvp_pos := Vector2.ZERO
var target_vp_pos := Vector2.ZERO

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_TOWN_CLICK_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_town_click_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _fail(msg: String) -> void:
	push_error("VERIFY_TOWN_CLICK_FAIL: " + msg)
	if openttd != null:
		openttd.stop_game()
	quit(1)

func _save_full_shot(fname: String) -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img := root.get_texture().get_image()
	if img != null:
		var p := shot_dir.path_join(fname)
		img.save_png(p)
		print("TOWN_CLICK_SHOT:", p)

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

func _send_key(keycode: Key) -> void:
	var ev_d := InputEventKey.new()
	ev_d.keycode = keycode
	ev_d.pressed = true
	Input.parse_input_event(ev_d)
	var ev_u := InputEventKey.new()
	ev_u.keycode = keycode
	ev_u.pressed = false
	Input.parse_input_event(ev_u)
	Input.flush_buffered_events()

func _subvp_to_root_vp(sp: Vector2) -> Vector2:
	var wsize := subvp.get_visible_rect().size
	var ctrl_size := openttd.get_size()
	var local_pos := Vector2(sp.x / wsize.x * ctrl_size.x, sp.y / wsize.y * ctrl_size.y)
	var logical_pos := openttd.get_global_transform_with_canvas() * local_pos
	var vp_sz := main_node.get_viewport_rect().size
	var win_sz := Vector2(get_root().size)
	if vp_sz.x > 0.0 and vp_sz.y > 0.0 and win_sz.x > 0.0 and win_sz.y > 0.0:
		return Vector2(logical_pos.x * win_sz.x / vp_sz.x, logical_pos.y * win_sz.y / vp_sz.y)
	return logical_pos

func _pick_visible_town_label() -> Dictionary:
	var wsize := subvp.get_visible_rect().size
	var labels: Array = world_3d.get_visible_labels()
	for lbl_v in labels:
		var lbl: Dictionary = lbl_v
		if String(lbl.get("kind", "")) != "town":
			continue
		var cx := float(lbl.get("cx", -1.0))
		var cy := float(lbl.get("cy", -1.0))
		if cx > 90.0 and cx < wsize.x - 220.0 and cy > 90.0 and cy < wsize.y - 90.0:
			return lbl
	return {}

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

	# Stage 0: Wait for normal map ready, switch cleanly to a town with houses if needed
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			world_3d.sync_from_openttd(0.3)
			wait_frames = 10
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	# Stage 1: Ensure a visible town label is framed and raycast_screen hits it
	if stage == 1:
		world_3d.sync_from_openttd(0.3)
		var lbl := _pick_visible_town_label()
		if lbl.is_empty():
			var hs: Array = world_3d.get_house_samples()
			if not hs.is_empty():
				world_3d.jump_to_tile(int(hs[0]["tx"]), int(hs[0]["ty"]))
				world_3d.set_camera_angles(45.0, 38.0, 28.0)
				world_3d.sync_from_openttd(1.0)
				wait_frames = 10
				stage = 2
				return false
			_fail("No visible town labels or house samples found")
			return true
		target_tid = int(lbl["id"])
		target_name = String(lbl["text"])
		target_subvp_pos = Vector2(float(lbl["cx"]), float(lbl["cy"]))
		target_vp_pos = _subvp_to_root_vp(target_subvp_pos)
		stage = 3
		return false

	# Stage 2: Re-check visible town label after jumping camera
	if stage == 2:
		world_3d.sync_from_openttd(0.3)
		var lbl := _pick_visible_town_label()
		if lbl.is_empty():
			_fail("Still no visible town label after camera jump (labels=%d)" % world_3d.get_visible_labels().size())
			return true
		target_tid = int(lbl["id"])
		target_name = String(lbl["text"])
		target_subvp_pos = Vector2(float(lbl["cx"]), float(lbl["cy"]))
		target_vp_pos = _subvp_to_root_vp(target_subvp_pos)
		stage = 3
		return false

	# Stage 3: Verify raycast_screen detects town label, then inject real left-click
	if stage == 3:
		var rc: Dictionary = world_3d.raycast_screen(target_subvp_pos)
		print("TOWN_LABEL_RAYCAST:", target_name, " id=", target_tid, " rc=", rc)
		if not bool(rc.get("label_hit", false)) or String(rc.get("label_kind", "")) != "town" or int(rc.get("label_id", -1)) != target_tid:
			_fail("raycast_screen did not hit town label id=%d: %s" % [target_tid, str(rc)])
			return true
		if world_3d.is_town_view_open(target_tid):
			_fail("TownView window was already open before clicking")
			return true
		_send_left_click(target_vp_pos)
		wait_frames = 12
		stage = 4
		return false

	# Stage 4: Verify TownView opened + save Metal screenshot, then test build-tool precedence on another town label
	if stage == 4:
		if not world_3d.is_town_view_open(target_tid):
			_fail("Clicking town label '%s' (id=%d) did not open TownView window" % [target_name, target_tid])
			return true
		print("TOWN_VIEW_OPENED:", target_name, " id=", target_tid)
		_save_full_shot("full_town_view.png")
		# Enable rail build tool (WID_TN_RAILS = 21) and jump camera to another town
		openttd.trigger_toolbar_button(21)
		var hs: Array = world_3d.get_house_samples()
		if not hs.is_empty():
			var last_h: Dictionary = hs[hs.size() - 1]
			world_3d.jump_to_tile(int(last_h["tx"]), int(last_h["ty"]))
			world_3d.set_camera_angles(45.0, 38.0, 32.0)
			world_3d.sync_from_openttd(1.0)
		wait_frames = 10
		stage = 5
		return false

	# Stage 5: Select first rail type from dropdown and activate track placement mode (KEY_1)
	if stage == 5:
		var items: Array = openttd.get_toolbar_state().get("dropdown_items", [])
		if not items.is_empty():
			openttd.select_toolbar_dropdown(int((items[0] as Dictionary).get("result", 0)))
		wait_frames = 6
		stage = 55
		return false

	if stage == 55:
		_send_key(KEY_1)
		wait_frames = 6
		stage = 6
		return false

	if stage == 6:
		world_3d.sync_from_openttd(0.3)
		var wsize := subvp.get_visible_rect().size
		var second_lbl := {}
		for lbl_v in world_3d.get_visible_labels():
			var lbl: Dictionary = lbl_v
			if String(lbl.get("kind", "")) != "town":
				continue
			var lid := int(lbl.get("id", -1))
			if lid == target_tid:
				continue
			var cx := float(lbl.get("cx", -1.0))
			var cy := float(lbl.get("cy", -1.0))
			if cx > 90.0 and cx < wsize.x - 220.0 and cy > 90.0 and cy < wsize.y - 90.0:
				second_lbl = lbl
				break
		if second_lbl.is_empty():
			print("BUILD_TOOL_PRECEDENCE_SKIPPED_NO_SECOND_TOWN (verify track placement directly)")
			print("VERIFY_TOWN_CLICK_PASSED")
			openttd.stop_game()
			quit(0)
			return true
		var tid2 := int(second_lbl["id"])
		var sp2 := Vector2(float(second_lbl["cx"]), float(second_lbl["cy"]))
		var vp2 := _subvp_to_root_vp(sp2)
		var rc2: Dictionary = world_3d.raycast_screen(sp2)
		if not bool(rc2.get("label_hit", false)):
			_fail("Expected second town label raycast hit: " + str(rc2))
			return true
		_send_left_click(vp2)
		target_tid = tid2
		wait_frames = 10
		stage = 7
		return false

	if stage == 7:
		if world_3d.is_town_view_open(target_tid):
			_fail("TownView should NOT open when placement build tool is active (tid=%d)" % target_tid)
			return true
		print("BUILD_TOOL_PRECEDENCE_OK: TownView stayed closed for tid=%d under placement tool" % target_tid)
		print("VERIFY_TOWN_CLICK_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
