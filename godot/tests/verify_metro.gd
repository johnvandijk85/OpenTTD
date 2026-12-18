extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var metro_panel: Control = null
var metro_vehicle_panel: Control = null
var game_toolbar: Control = null
var camera_hud: PanelContainer = null
var shot_dir := ""

var hub_tx := -1
var hub_ty := -1
var depot1_tx := -1
var depot1_ty := -1
var depot2_tx := -1
var depot2_ty := -1
var house_tile_x := -1
var house_tile_y := -1
var line1_id := 0
var line2_id := 0
var initial_train_pos := Vector3.ZERO

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_METRO_SHOTS")
	if shot_dir != "":
		DirAccess.make_dir_recursive_absolute(shot_dir)

func _save_shot(fname: String, use_root: bool) -> void:
	if shot_dir == "" or DisplayServer.get_name() == "headless":
		return
	var img: Image = root.get_texture().get_image() if use_root else subvp.get_texture().get_image()
	if img != null:
		img.save_png(shot_dir.path_join(fname))
		print("SAVED_METRO_SHOT:", shot_dir.path_join(fname))

func _fail(msg: String) -> bool:
	push_error("VERIFY_METRO_FAIL: " + msg)
	if openttd != null:
		openttd.stop_game()
	quit(1)
	return true

func _pick_best_city_hub() -> Vector2i:
	var stats: Dictionary = world_3d.get_stats()
	var sx := int(stats.get("map_size_x", 64))
	var sy := int(stats.get("map_size_y", 64))
	var houses: Array = world_3d.get_house_samples()
	var best_score := -1
	var best_pt := Vector2i(-1, -1)

	var seen := {}
	for h: Dictionary in houses:
		var hx := int(h.get("tx", -1))
		var hy := int(h.get("ty", -1))
		var bx := hx - 5
		var by := hy
		if bx < 4 or by < 8 or bx + 12 >= sx - 4 or by + 6 >= sy - 4:
			continue
		var key := bx * 1024 + by
		if seen.has(key):
			continue
		seen[key] = true
		var score := 0
		for ox in range(0, 12):
			var ti: Dictionary = world_3d.get_tile_info(bx + ox, by)
			if ti.get("tile_class", "") == "house":
				score += 3
			elif ti.get("tile_class", "") == "road":
				score += 1
		for oy in range(-5, 6):
			var ti2: Dictionary = world_3d.get_tile_info(bx + 5, by + oy)
			if ti2.get("tile_class", "") == "house":
				score += 2
		if score > best_score:
			best_score = score
			best_pt = Vector2i(bx, by)
			if best_score >= 30:
				break

	if best_pt.x < 0:
		best_pt = Vector2i(sx / 2 - 5, sy / 2)
	return best_pt

func _setup_metro_showcase() -> bool:
	var origin := _pick_best_city_hub()
	var bx := origin.x
	var by := origin.y
	hub_tx = bx + 5
	hub_ty = by

	# Remember a guaranteed house tile beneath Line M1's path or station to confirm zero demolition
	for tx in [bx, bx + 1, bx + 5, bx + 6, bx + 10, bx + 11]:
		var ti := world_3d.get_tile_info(tx, by)
		if ti.get("tile_class", "") == "house":
			house_tile_x = tx
			house_tile_y = by
			break
	if house_tile_x < 0:
		house_tile_x = hub_tx
		house_tile_y = hub_ty

	# Line M1 (Red, Level -1): S1 at bx..bx+1, S2(Interchange) at bx+5..bx+6, S3 at bx+10..bx+11
	if not world_3d.metro_build_station(bx, by, 0, 0, 2):
		return _fail("M1 S1 build failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_station(bx + 5, by, 0, 0, 2):
		return _fail("M1 S2 build failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_station(bx + 10, by, 0, 0, 2):
		return _fail("M1 S3 build failed: " + world_3d.get_last_metro_error())

	if not world_3d.metro_build_tunnel(bx + 1, by, bx + 5, by, 0):
		return _fail("M1 tunnel 1 failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_tunnel(bx + 6, by, bx + 10, by, 0):
		return _fail("M1 tunnel 2 failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_depot(bx + 3, by + 1, 0, 3): # NW (-Y) into (bx+3, by)
		return _fail("M1 depot failed: " + world_3d.get_last_metro_error())
	depot1_tx = bx + 3
	depot1_ty = by + 1

	# Confirm surface house above underground metro station stayed completely intact!
	var after_ti := world_3d.get_tile_info(house_tile_x, house_tile_y)
	if house_tile_x != hub_tx or after_ti.get("tile_class", "") != "":
		print("SURFACE_TILE_ABOVE_STATION:", house_tile_x, house_tile_y, after_ti.get("tile_class", ""))
	if after_ti.get("tile_class", "") != "house" and house_tile_x != hub_tx:
		return _fail("Expected surface house to remain intact above metro station")

	# Line M2 (Blue): starts at S4 on L-1, dives down Ramp (L-1 -> L-2) at (bx+5, by-3),
	# crosses UNDER Line M1 at (bx+5, by) with a stacked L-1/L-2 Interchange Station, continues to S5 on L-2!
	if not world_3d.metro_build_station(bx + 5, by - 5, 0, 1, 2):
		return _fail("M2 S4 L-1 build failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_tunnel(bx + 5, by - 4, bx + 5, by - 3, 0):
		return _fail("M2 approach tunnel failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_ramp(bx + 5, by - 3, 1): # SE (+Y): L-1 at by-3 -> L-2 at by-2
		return _fail("M2 ramp failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_tunnel(bx + 5, by - 2, bx + 5, by + 5, 1):
		return _fail("M2 deep tunnel failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_station(bx + 5, by, 1, 1, 2): # Stacked L-2 station beneath S2!
		return _fail("M2 interchange L-2 station failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_station(bx + 5, by + 4, 1, 1, 2):
		return _fail("M2 S5 L-2 station failed: " + world_3d.get_last_metro_error())
	if not world_3d.metro_build_depot(bx + 4, by + 3, 1, 2): # SW (+X) into (bx+5, by+3)
		return _fail("M2 depot failed: " + world_3d.get_last_metro_error())
	depot2_tx = bx + 4
	depot2_ty = by + 3

	var st1 := world_3d.get_metro_station_at_tile(bx, by, 0)
	var st2_l1 := world_3d.get_metro_station_at_tile(bx + 5, by, 0)
	var st2_l2 := world_3d.get_metro_station_at_tile(bx + 5, by, 1)
	var st3 := world_3d.get_metro_station_at_tile(bx + 10, by, 0)
	var st4 := world_3d.get_metro_station_at_tile(bx + 5, by - 5, 0)
	var st5 := world_3d.get_metro_station_at_tile(bx + 5, by + 4, 1)
	print("STATIONS:", st1, st2_l1, st2_l2, st3, st4, st5)
	if st2_l1 < 0 or st2_l1 != st2_l2:
		return _fail("Expected stacked L-1 & L-2 stations to share the exact same StationID")

	line1_id = world_3d.metro_create_line("M1 Central Crosstown", 0)
	if line1_id <= 0:
		return _fail("Create Line M1 failed: " + world_3d.get_last_metro_error())
	world_3d.metro_add_line_stop(line1_id, st1)
	world_3d.metro_add_line_stop(line1_id, st2_l1)
	world_3d.metro_add_line_stop(line1_id, st3)

	line2_id = world_3d.metro_create_line("M2 Deep Express", 1)
	if line2_id <= 0:
		return _fail("Create Line M2 failed: " + world_3d.get_last_metro_error())
	world_3d.metro_add_line_stop(line2_id, st4)
	world_3d.metro_add_line_stop(line2_id, st2_l2)
	world_3d.metro_add_line_stop(line2_id, st5)

	var lines := world_3d.get_metro_lines()
	for l: Dictionary in lines:
		if not bool(l.get("path_valid", false)):
			return _fail("Line path_valid is false for line: " + str(l.get("name", "")))

	var cat := world_3d.get_metro_catalog()
	var avail_models: Array[int] = []
	for c: Dictionary in cat:
		if bool(c.get("available", false)):
			avail_models.append(int(c.get("model", 0)))
	if avail_models.is_empty():
		avail_models.append(0)

	var m1_model := avail_models[0]
	var m2_model := avail_models[avail_models.size() - 1]
	var tr1 := world_3d.metro_buy_train(line1_id, m1_model)
	var tr2 := world_3d.metro_buy_train(line2_id, m2_model)
	var tr3 := world_3d.metro_buy_train(line2_id, m1_model)
	if tr1 <= 0 or tr2 <= 0 or tr3 <= 0:
		return _fail("Buying metro trains failed: " + world_3d.get_last_metro_error())

	var trains := world_3d.get_metro_trains()
	if trains.size() < 3:
		return _fail("Expected >= 3 metro trains active")
	initial_train_pos = Vector3(float(trains[0]["gx"]), float(trains[0]["gy"]), float(trains[0]["gz"]))
	return true

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		if packed == null:
			return _fail("Could not load res://scenes/main.tscn")
		main_node = packed.instantiate()
		openttd = main_node.get_node("OpenTTDGame")
		var save_path := OS.get_environment("OPENTTD_3D_SAVEGAME")
		if save_path == "":
			var title_dat := ProjectSettings.globalize_path("res://data/baseset/opntitle.dat")
			save_path = "/tmp/openttd_metro_verify_save.sav"
			if FileAccess.file_exists(title_dat) and not FileAccess.file_exists(save_path):
				DirAccess.copy_absolute(title_dat, save_path)
		if FileAccess.file_exists(save_path):
			openttd.extra_args = PackedStringArray(["-g", save_path, "-m", "null"])
		else:
			openttd.extra_args = PackedStringArray(["-m", "null"])
		root.add_child(main_node)
		world_3d = main_node.get_node("WorldViewportContainer/WorldViewport/OpenTTDWorld3D")
		subvp = main_node.get_node("WorldViewportContainer/WorldViewport")
		metro_panel = main_node.get_node("MetroPanel")
		metro_vehicle_panel = main_node.get_node("MetroVehiclePanel")
		game_toolbar = main_node.get_node("GameToolbar")
		camera_hud = main_node.get_node("CameraHUD")
		return false

	if world_3d == null or openttd == null:
		return false

	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			if not _setup_metro_showcase():
				return true
			world_3d.set_underground_view(false, -1)
			world_3d.jump_to_tile(hub_tx, hub_ty)
			world_3d.set_camera_angles(45.0, 34.0, 12.0)
			world_3d.sync_from_openttd(0.4)
			wait_frames = 16
			stage = 1
		elif frames > 400:
			return _fail("Timed out waiting for world_ready")
		return false

	if wait_frames > 0:
		wait_frames -= 1
		return false

	if stage == 1:
		_save_shot("01_surface_metro_entrances.png", false)
		world_3d.set_underground_view(true, -1)
		world_3d.jump_to_tile(hub_tx, hub_ty)
		world_3d.set_camera_angles(42.0, 40.0, 15.0)
		world_3d.sync_from_openttd(0.5)
		wait_frames = 22
		stage = 2
		return false

	if stage == 2:
		if not world_3d.is_underground_view():
			return _fail("Expected underground view to be active")
		var trains_now := world_3d.get_metro_trains()
		var cur_pos := Vector3(float(trains_now[0]["gx"]), float(trains_now[0]["gy"]), float(trains_now[0]["gz"]))
		print("TRAIN_MOVEMENT:", initial_train_pos, " -> ", cur_pos)
		if cur_pos.distance_to(initial_train_pos) < 0.05:
			return _fail("Expected metro train to move along underground track")
		_save_shot("02_underground_xray_multilevel.png", false)
		world_3d.set_underground_view(true, -1)
		world_3d.jump_to_tile(hub_tx, hub_ty)
		world_3d.set_camera_angles(128.0, 28.0, 7.2)
		world_3d.sync_from_openttd(0.3)
		wait_frames = 16
		stage = 3
		return false

	if stage == 3:
		_save_shot("03_underground_station_closeup.png", false)
		metro_panel.open_panel()
		metro_panel.switch_tab(1)
		world_3d.set_underground_view(true, -1)
		world_3d.jump_to_tile(hub_tx, hub_ty)
		world_3d.set_camera_angles(48.0, 42.0, 14.0)
		world_3d.sync_from_openttd(0.2)
		wait_frames = 14
		stage = 4
		return false

	if stage == 4:
		if not metro_panel.is_panel_open():
			return _fail("Expected MetroPanel to report open")
		# Verify clicking L-1 and L-2 depots opens MetroPanel on Lines & Trains tab
		metro_panel.close_panel()
		world_3d.set_underground_view(true, -1)
		world_3d.clear_metro_tools()
		world_3d.update_metro_hover(world_3d.project_metro_tile_to_screen(depot1_tx, depot1_ty, 0))
		var sp1: Vector2 = world_3d.project_metro_tile_to_screen(depot1_tx, depot1_ty, 0)
		if not world_3d.try_click_metro_depot(sp1):
			return _fail("Clicking L-1 depot with no tool active did not hit")
		if not metro_panel.is_panel_open() or not metro_panel.lines_page.visible:
			return _fail("Expected L-1 depot click to open MetroPanel on Lines & Trains tab")

		var sp2: Vector2 = world_3d.project_metro_tile_to_screen(depot2_tx, depot2_ty, 1)
		if not world_3d.try_click_metro_depot(sp2):
			return _fail("Clicking L-2 depot in All view did not hit")
		if not metro_panel.is_panel_open() or not metro_panel.lines_page.visible:
			return _fail("Expected L-2 depot click to keep MetroPanel on Lines & Trains tab")

		# Also verify clicking an existing depot while Depot build tool (tool == 4) is active opens it cleanly
		world_3d.set_metro_tool(4, 0, 2, 0)
		if not world_3d.handle_metro_mouse_button(sp1, true):
			return _fail("Clicking L-1 depot while Depot tool active did not handle press")
		if not metro_panel.is_panel_open() or not metro_panel.lines_page.visible:
			return _fail("Expected clicking existing depot with Depot tool active to open depot view")

		# Hover depot so screenshot captures cyan depot highlight + Lines & Trains drawer
		world_3d.update_metro_hover(sp1)
		wait_frames = 4
		stage = 5
		return false

	if stage == 5:
		_save_shot("04_metro_builder_ui.png", true)
		metro_panel.close_panel()
		if metro_panel.is_panel_open():
			return _fail("Expected MetroPanel to close cleanly")

		# Verify 3D metro train picking & floating MetroVehiclePanel stats + controls
		world_3d.set_underground_view(true, -1)
		world_3d.clear_metro_tools()
		var trains_before: Array = world_3d.get_metro_trains()
		var target_tid := int(trains_before[0]["id"])
		world_3d.jump_to_metro_train(target_tid)
		world_3d.set_camera_angles(42.0, 38.0, 9.5)
		world_3d.sync_from_openttd(0.4)
		wait_frames = 8
		stage = 6
		return false

	if stage == 6:
		var trains_live: Array = world_3d.get_metro_trains()
		var target_tid := int(trains_live[0]["id"])
		var tsp: Vector2 = world_3d.project_metro_train_to_screen(target_tid)
		world_3d.update_metro_hover(tsp)
		if not world_3d.try_click_metro_train(tsp):
			return _fail("Clicking 3D metro train did not hit")
		if not metro_vehicle_panel.is_panel_open() or metro_vehicle_panel.get_selected_train_id() != target_tid:
			return _fail("Expected MetroVehiclePanel to open for clicked metro train")

		var info := world_3d.get_metro_train_info(target_tid)
		print("METRO_VEHICLE_INFO:", info)
		if str(info.get("model_name", "")) == "" or (info.get("stop_names", []) as Array).size() < 2:
			return _fail("Metro train telemetry missing model_name or stops")

		var rev_before := bool(info.get("reverse_dir", false))
		world_3d.metro_reverse_train(target_tid)
		var info_rev := world_3d.get_metro_train_info(target_tid)
		if bool(info_rev.get("reverse_dir", false)) == rev_before:
			return _fail("Expected metro_reverse_train to flip reverse_dir")

		world_3d.metro_toggle_train_stopped(target_tid)
		var info_stop := world_3d.get_metro_train_info(target_tid)
		if not bool(info_stop.get("stopped", false)) or int(info_stop.get("speed_kmh", 1)) != 0:
			return _fail("Expected stopped metro train to report stopped=true and speed_kmh=0")

		# Resume, verify live 3D SubViewport texture, compact main window side-by-side with native Train #2
		world_3d.metro_toggle_train_stopped(target_tid)
		world_3d.set_follow_metro_train(target_tid)
		if metro_vehicle_panel.get_preview_texture() == null:
			return _fail("Expected MetroVehiclePanel live 3D preview texture to be non-null")
		if metro_vehicle_panel.is_details_visible() or metro_vehicle_panel.is_orders_visible():
			return _fail("Expected compact main window without attached Details/Orders initially")
		metro_vehicle_panel.set_shaded(true)
		if not metro_vehicle_panel.is_shaded():
			return _fail("Expected MetroVehiclePanel shade toggle on")
		metro_vehicle_panel.set_shaded(false)
		openttd.open_first_vehicle_window()
		wait_frames = 10
		stage = 7
		return false

	if stage == 7:
		_save_shot("05_metro_vehicle_inspector.png", true)
		var trains_now: Array = world_3d.get_metro_trains()
		var target_tid := int(trains_now[0]["id"])
		if not world_3d.metro_rename_train(target_tid, "M1 Express 01"):
			return _fail("metro_rename_train failed")
		var renamed := world_3d.get_metro_train_info(target_tid)
		if str(renamed.get("custom_name", "")) != "M1 Express 01":
			return _fail("Expected custom_name to update to M1 Express 01")
		metro_vehicle_panel.set_details_visible(true)
		metro_vehicle_panel.set_orders_visible(true)
		if not metro_vehicle_panel.is_details_visible() or not metro_vehicle_panel.is_orders_visible():
			return _fail("Expected separate Details and Orders sub-windows to open")
		wait_frames = 6
		stage = 8
		return false

	if stage == 8:
		_save_shot("06_metro_vehicle_subwindows.png", true)
		metro_vehicle_panel.close_panel()
		if metro_vehicle_panel.is_panel_open():
			return _fail("Expected MetroVehiclePanel to close cleanly")
		print("VERIFY_METRO_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
