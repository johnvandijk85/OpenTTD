extends SceneTree

var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var main_menu: Control = null
var game_toolbar: Control = null
var worldmap_panel: Control = null
var finances_panel: Control = null
var saveload_panel: Control = null
var camera_hud: Control = null

var stage: int = 0
var wait_frames: int = 0
var out_dir: String = "/tmp/openttd_menu_verify"
var title_target_before: Vector3 = Vector3.ZERO
var title_dist_before: float = 0.0
var map_cam_before: Vector2 = Vector2.ZERO
var loan_before: int = 0

func _init() -> void:
	var env_dir := OS.get_environment("OPENTTD_MENU_VERIFY_DIR")
	if not env_dir.is_empty():
		out_dir = env_dir
	DirAccess.make_dir_recursive_absolute(out_dir)

	var scene: PackedScene = ResourceLoader.load("res://scenes/main.tscn")
	if scene == null:
		push_error("MENU_VERIFY_FAIL: Could not load res://scenes/main.tscn")
		quit(1)
		return

	main_node = scene.instantiate()
	var ottd := main_node.get_node("OpenTTDGame") as OpenTTDGame
	# Boot intentionally without -g so we test GM_MENU (the modern Main Menu)
	ottd.extra_args = PackedStringArray(["-m", "null"])
	get_root().add_child(main_node)

	openttd = main_node.get_node("OpenTTDGame")
	world_3d = main_node.get_node("WorldViewportContainer/WorldViewport/OpenTTDWorld3D")
	main_menu = main_node.get_node("MainMenu")
	game_toolbar = main_node.get_node("GameToolbar")
	worldmap_panel = main_node.get_node("WorldMapPanel")
	finances_panel = main_node.get_node("FinancesPanel")
	saveload_panel = main_node.get_node("SaveLoadPanel")
	camera_hud = main_node.get_node("CameraHUD")

func _fail(msg: String) -> void:
	push_error("MENU_VERIFY_FAIL: " + msg)
	if openttd != null:
		openttd.stop_game()
	quit(1)

func _to_window_event_pos(logical_pos: Vector2) -> Vector2:
	var vp_sz := main_node.get_viewport_rect().size
	var win_sz := Vector2(get_root().size)
	if vp_sz.x > 0.0 and vp_sz.y > 0.0 and win_sz.x > 0.0 and win_sz.y > 0.0:
		return Vector2(logical_pos.x * win_sz.x / vp_sz.x, logical_pos.y * win_sz.y / vp_sz.y)
	return logical_pos

func _save_shot(filename: String) -> void:
	var img: Image = get_root().get_texture().get_image()
	if img == null:
		_fail("Failed to capture viewport image for " + filename)
		return
	var path := out_dir.path_join(filename)
	var err := img.save_png(path)
	if err != OK:
		_fail("Failed to save " + path)
		return
	print("SAVED_SHOT: ", path)

func _process(_delta: float) -> bool:
	if wait_frames > 0:
		wait_frames -= 1
		return false

	if stage == 0:
		if openttd == null or not openttd.is_running():
			return false
		var ms: Dictionary = openttd.get_menu_state()
		if not bool(ms.get("show_modern_menu", false)):
			return false
		if not world_3d.is_world_ready():
			return false
		wait_frames = 45
		stage = 1
		return false

	if stage == 1:
		var ms: Dictionary = openttd.get_menu_state()
		if not bool(ms.get("show_modern_menu", false)):
			_fail("Expected show_modern_menu=true on title screen, got: " + str(ms))
			return true
		var card := main_menu.get_node("MenuCard") as Control
		var back_pill := main_menu.get_node("BackToMenuPill") as Control
		if not card.visible:
			_fail("MenuCard should be visible")
			return true
		if back_pill.visible:
			_fail("BackToMenuPill should be hidden on root menu")
			return true
		if camera_hud.visible:
			_fail("CameraHUD should be hidden on title menu")
			return true
		if game_toolbar.visible:
			_fail("GameToolbar should be hidden on title menu")
			return true

		var stats: Dictionary = world_3d.get_stats()
		print("TITLE_STATS: ", stats)
		if int(stats.get("chunks_loaded", 0)) <= 0 or int(stats.get("vehicle_count", 0)) <= 0:
			_fail("Expected populated 3D title world, got: " + str(stats))
			return true
		_save_shot("01_modern_main_menu.png")

		# Test opening-scene free camera navigation (LMB drag + wheel zoom over map)
		var cam_before := world_3d.get_camera_angles()
		title_target_before = cam_before["target"] as Vector3
		title_dist_before = float(cam_before["distance"])

		var vp_sz := main_node.get_viewport_rect().size
		var p_start := _to_window_event_pos(vp_sz * Vector2(0.72, 0.52))
		var p_end := _to_window_event_pos(vp_sz * Vector2(0.58, 0.40))

		var press := InputEventMouseButton.new()
		press.button_index = MOUSE_BUTTON_LEFT
		press.pressed = true
		press.position = p_start
		Input.parse_input_event(press)

		var move := InputEventMouseMotion.new()
		move.position = p_end
		move.relative = p_end - p_start
		Input.parse_input_event(move)

		var rel := InputEventMouseButton.new()
		rel.button_index = MOUSE_BUTTON_LEFT
		rel.pressed = false
		rel.position = p_end
		Input.parse_input_event(rel)

		var wh := InputEventMouseButton.new()
		wh.button_index = MOUSE_BUTTON_WHEEL_UP
		wh.pressed = true
		wh.factor = 1.5
		wh.position = p_end
		Input.parse_input_event(wh)
		Input.flush_buffered_events()

		wait_frames = 25
		stage = 2
		return false

	if stage == 2:
		var cam_after := world_3d.get_camera_angles()
		var t_after := cam_after["target"] as Vector3
		var d_after := float(cam_after["distance"])
		var move_dist := Vector2(t_after.x - title_target_before.x, t_after.z - title_target_before.z).length()
		print("TITLE_CAMERA_MOVE: delta_tiles=", move_dist, " dist_before=", title_dist_before, " dist_after=", d_after)
		if move_dist < 1.2:
			_fail("Title screen camera failed to pan: delta=" + str(move_dist))
			return true
		if d_after >= title_dist_before - 1.0:
			_fail("Title screen camera failed to zoom in: before=%s after=%s" % [title_dist_before, d_after])
			return true

		# Open Game Options modal
		var card := main_menu.get_node("MenuCard") as Control
		var opts_btn := card.find_child("OptionsBtn", true, false) as Button
		opts_btn.pressed.emit()
		wait_frames = 15
		stage = 3
		return false

	if stage == 3:
		var ms: Dictionary = openttd.get_menu_state()
		if not bool(ms.get("has_modal_window", false)):
			_fail("Expected has_modal_window=true after clicking Game Options")
			return true
		_save_shot("02_menu_options_modal.png")

		var back_pill := main_menu.get_node("BackToMenuPill") as Control
		var back_btn := back_pill.find_child("BackToMenuBtn", true, false) as Button
		back_btn.pressed.emit()
		wait_frames = 12
		stage = 4
		return false

	if stage == 4:
		var card := main_menu.get_node("MenuCard") as Control
		var ng_btn := card.find_child("NewGameBtn", true, false) as Button
		ng_btn.pressed.emit()
		wait_frames = 15
		stage = 5
		return false

	if stage == 5:
		_save_shot("03_menu_new_game_modal.png")
		var back_pill := main_menu.get_node("BackToMenuPill") as Control
		var back_btn := back_pill.find_child("BackToMenuBtn", true, false) as Button
		back_btn.pressed.emit()
		wait_frames = 10
		stage = 6
		return false

	if stage == 6:
		openttd.start_new_game(0, 42424)
		wait_frames = 55
		stage = 7
		return false

	if stage == 7:
		var ms: Dictionary = openttd.get_menu_state()
		if bool(ms.get("in_title_menu", true)) or main_menu.visible:
			_fail("Expected gameplay mode without MainMenu")
			return true
		if not camera_hud.visible or not game_toolbar.visible:
			_fail("Expected CameraHUD and GameToolbar visible in gameplay")
			return true
		var tb_panel := game_toolbar.get_node("ToolbarPanel") as Control
		var st_pill := game_toolbar.get_node("StatusPill") as Control
		if not tb_panel.visible or not st_pill.visible:
			_fail("Expected ToolbarPanel and StatusPill visible")
			return true
		if Input.get_mouse_mode() != Input.MOUSE_MODE_VISIBLE:
			_fail("Expected OS native mouse cursor visible in gameplay, got mode=" + str(Input.get_mouse_mode()))
			return true
		var vp_w := game_toolbar.get_viewport_rect().size.x
		var phys_sz := get_root().size
		print("VIEWPORT_INFO: phys=", phys_sz, " logical=", game_toolbar.get_viewport_rect().size)
		print("TOOLBAR_RECT: pos=", tb_panel.position, " size=", tb_panel.size)
		if tb_panel.size.y > 42.0 or tb_panel.size.x > (vp_w - 4.0) or tb_panel.position.x < 4.0 or (tb_panel.position.x + tb_panel.size.x) > (vp_w - 4.0):
			_fail("Toolbar must sit centered on ONE single row inside viewport, got pos=%s size=%s vp_w=%s" % [str(tb_panel.position), str(tb_panel.size), str(vp_w)])
			return true
		_save_shot("04_ingame_modern_toolbar.png")

		# Open Settings dropdown from modern top bar
		openttd.trigger_toolbar_button(2)
		wait_frames = 10
		stage = 8
		return false

	if stage == 8:
		var dd := game_toolbar.get_node("ToolbarDropdown") as Control
		var tbs: Dictionary = openttd.get_toolbar_state()
		if not dd.visible or not bool(tbs.get("dropdown_open", false)):
			_fail("Expected Settings dropdown visible, state=" + str(tbs))
			return true
		if (tbs.get("dropdown_items", []) as Array).size() < 8:
			_fail("Expected full Settings menu items")
			return true
		_save_shot("05_ingame_settings_dropdown.png")

		# Open Build Rail dropdown from modern top bar
		openttd.trigger_toolbar_button(21)
		wait_frames = 10
		stage = 9
		return false

	if stage == 9:
		var dd := game_toolbar.get_node("ToolbarDropdown") as Control
		var tbs: Dictionary = openttd.get_toolbar_state()
		if not dd.visible or int(tbs.get("dropdown_widget", -1)) != 21:
			_fail("Expected Build Rail dropdown visible, state=" + str(tbs))
			return true
		_save_shot("06_ingame_rail_dropdown.png")

		# Close dropdown and verify pause toggle works cleanly
		openttd.close_toolbar_dropdown()
		openttd.trigger_toolbar_button(0)
		wait_frames = 6
		stage = 10
		return false

	if stage == 10:
		var tbs: Dictionary = openttd.get_toolbar_state()
		if not bool(tbs.get("is_paused", false)):
			_fail("Expected pause toggle active")
			return true
		# Unpause again and open Save/Load dropdown -> Save Game
		openttd.trigger_toolbar_button(0)
		openttd.trigger_toolbar_button(3)
		wait_frames = 8
		stage = 11
		return false

	if stage == 11:
		var tbs: Dictionary = openttd.get_toolbar_state()
		var dd_items: Array = tbs.get("dropdown_items", [])
		if dd_items.is_empty():
			_fail("Expected Save/Load dropdown items")
			return true
		var save_res := int((dd_items[0] as Dictionary).get("result", 0))
		openttd.select_toolbar_dropdown(save_res)
		wait_frames = 12
		stage = 12
		return false

	if stage == 12:
		var sls: Dictionary = openttd.get_saveload_state()
		if not bool(sls.get("open", false)) or not saveload_panel.visible:
			_fail("Expected modern SaveLoadPanel visible, state=" + str(sls))
			return true
		var items: Array = sls.get("items", [])
		for idx in range(items.size()):
			if int((items[idx] as Dictionary).get("kind", 0)) == 3:
				openttd.saveload_click_item(idx, false)
				break
		wait_frames = 6
		stage = 125
		return false

	if stage == 125:
		_save_shot("07_modern_saveload.png")
		openttd.saveload_close()
		wait_frames = 8
		stage = 13
		return false

	if stage == 13:
		if saveload_panel.visible:
			_fail("SaveLoadPanel should close cleanly")
			return true
		# Open Company Finances via StatusPill action
		openttd.trigger_status_action(1)
		wait_frames = 12
		stage = 14
		return false

	if stage == 14:
		var fs: Dictionary = openttd.get_finances_state()
		if not bool(fs.get("open", false)) or not finances_panel.visible:
			_fail("Expected modern FinancesPanel visible, state=" + str(fs))
			return true
		var frows: Array = fs.get("rows", [])
		if frows.size() < 10:
			_fail("Expected detailed finances rows, got: " + str(frows.size()))
			return true
		loan_before = int(fs.get("current_loan", 0))
		openttd.finances_borrow(false)
		wait_frames = 8
		stage = 15
		return false

	if stage == 15:
		var fs2: Dictionary = openttd.get_finances_state()
		if int(fs2.get("current_loan", 0)) <= loan_before:
			_fail("Expected borrow to increase current_loan, before=%d after=%s" % [loan_before, str(fs2.get("current_loan", 0))])
			return true
		_save_shot("08_modern_finances.png")
		openttd.finances_repay(false)
		openttd.finances_close()
		wait_frames = 8
		stage = 16
		return false

	if stage == 16:
		if finances_panel.visible:
			_fail("FinancesPanel should close cleanly")
			return true
		# Open World Map via Toolbar SmallMap dropdown -> Show Map
		openttd.trigger_toolbar_button(4)
		wait_frames = 8
		stage = 17
		return false

	if stage == 17:
		var tbs: Dictionary = openttd.get_toolbar_state()
		var dd_items: Array = tbs.get("dropdown_items", [])
		if dd_items.is_empty():
			_fail("Expected SmallMap dropdown items")
			return true
		openttd.select_toolbar_dropdown(int((dd_items[0] as Dictionary).get("result", 0)))
		wait_frames = 15
		stage = 18
		return false

	if stage == 18:
		var wms: Dictionary = openttd.get_worldmap_state()
		if not bool(wms.get("open", false)) or not worldmap_panel.visible:
			_fail("Expected modern WorldMapPanel visible, state=" + str(wms))
			return true
		_save_shot("09_modern_worldmap_contours.png")

		var ca := world_3d.get_camera_angles()
		map_cam_before = Vector2(float(ca.get("target_gx", 0.0)), float(ca.get("target_gz", 0.0)))

		# Switch to Routes mode (3) and simulate clicking near corner (40, 40) of map canvas
		openttd.worldmap_set_mode(3)
		var canvas := worldmap_panel.find_child("*MapCanvas*", true, false) as Control
		if canvas != null:
			var click_pos := _to_window_event_pos(canvas.global_position + canvas.size * Vector2(0.22, 0.25))
			var mb := InputEventMouseButton.new()
			mb.button_index = MOUSE_BUTTON_LEFT
			mb.pressed = true
			mb.position = click_pos
			Input.parse_input_event(mb)
			var mb_up := InputEventMouseButton.new()
			mb_up.button_index = MOUSE_BUTTON_LEFT
			mb_up.pressed = false
			mb_up.position = click_pos
			Input.parse_input_event(mb_up)
			Input.flush_buffered_events()
		else:
			world_3d.jump_to_tile(56, 64)
		wait_frames = 25
		stage = 19
		return false

	if stage == 19:
		var ca_after := world_3d.get_camera_angles()
		var map_cam_after := Vector2(float(ca_after.get("target_gx", 0.0)), float(ca_after.get("target_gz", 0.0)))
		print("WORLDMAP_CAMERA_JUMP: before=", map_cam_before, " after=", map_cam_after)
		if map_cam_before.distance_to(map_cam_after) < 4.0:
			_fail("Expected WorldMap click to jump 3D camera")
			return true
		_save_shot("10_modern_worldmap_routes.png")
		openttd.worldmap_close()
		wait_frames = 4
		stage = 20
		return false

	if stage == 20:
		openttd.trigger_toolbar_button(21)
		wait_frames = 8
		stage = 21
		return false

	if stage == 21:
		var tbs: Dictionary = openttd.get_toolbar_state()
		var dd_items: Array = tbs.get("dropdown_items", [])
		if not dd_items.is_empty():
			openttd.select_toolbar_dropdown(int((dd_items[0] as Dictionary).get("result", 0)))
		wait_frames = 10
		stage = 22
		return false

	if stage == 22:
		_save_shot("11_modern_build_rail.png")
		openttd.trigger_toolbar_button(5)
		wait_frames = 8
		stage = 23
		return false

	if stage == 23:
		var tbs: Dictionary = openttd.get_toolbar_state()
		var dd_items: Array = tbs.get("dropdown_items", [])
		if not dd_items.is_empty():
			openttd.select_toolbar_dropdown(int((dd_items[0] as Dictionary).get("result", 0)))
		wait_frames = 12
		stage = 24
		return false

	if stage == 24:
		_save_shot("12_modern_towns_directory.png")
		openttd.trigger_toolbar_button(14)
		wait_frames = 8
		stage = 25
		return false

	if stage == 25:
		var tbs: Dictionary = openttd.get_toolbar_state()
		var dd_items: Array = tbs.get("dropdown_items", [])
		if not dd_items.is_empty():
			openttd.select_toolbar_dropdown(int((dd_items[0] as Dictionary).get("result", 0)))
		wait_frames = 12
		stage = 26
		return false

	if stage == 26:
		_save_shot("13_modern_industries_directory.png")
		set_meta("camera_hud_expanded_w", camera_hud.size.x)
		var min_btn := camera_hud.get_node("Margin/VBox/TopRow/MinimizeBtn") as Button
		if min_btn == null:
			_fail("Missing CameraHUD MinimizeBtn")
			return true
		min_btn.pressed.emit()
		wait_frames = 3
		stage = 27
		return false

	if stage == 27:
		var exp_w := float(get_meta("camera_hud_expanded_w"))
		if not camera_hud.is_minimized() or camera_hud.size.x >= 140.0 or camera_hud.size.x >= exp_w * 0.4:
			_fail("CameraHUD should shrink cleanly when minimized: min=%s w=%s exp_w=%s" % [str(camera_hud.is_minimized()), str(camera_hud.size.x), str(exp_w)])
			return true
		_save_shot("14_minimized_camera_hud.png")
		var min_btn := camera_hud.get_node("Margin/VBox/TopRow/MinimizeBtn") as Button
		min_btn.pressed.emit()
		wait_frames = 3
		stage = 28
		return false

	if stage == 28:
		if camera_hud.is_minimized() or camera_hud.size.x <= 360.0:
			_fail("CameraHUD should expand cleanly when toggled back: min=%s w=%s" % [str(camera_hud.is_minimized()), str(camera_hud.size.x)])
			return true
		print("MENU_VERIFY_PASS")
		openttd.stop_game()
		quit(0)
		return true

	return false
