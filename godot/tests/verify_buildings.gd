extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var stadium_designs_total := {}
var capture_queue := []
var recorded_1954 := []
var ff_poll_frames := 0

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_BUILDING_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_building_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _save_shot(fname: String) -> void:
	if DisplayServer.get_name() == "headless":
		return
	var img := subvp.get_texture().get_image()
	if img != null:
		img.save_png(shot_dir.path_join(fname))
		print("BUILDING_SHOT:", shot_dir.path_join(fname))

func _fail(msg: String) -> void:
	push_error("VERIFY_BUILDINGS_FAIL: " + msg)
	openttd.stop_game()
	quit(1)

func _find_sample(samples: Array, kind_name: String, preferred_design: int = -1) -> Dictionary:
	for s in samples:
		if String(s.get("kind", "")) == kind_name:
			if preferred_design < 0 or int(s.get("design", -1)) == preferred_design:
				return s
	return {}

func _queue_building_shot(fname: String, tx: int, ty: int, yaw: float, pitch: float, dist: float, is_2x2: bool = false) -> void:
	capture_queue.append({
		"fname": fname,
		"tx": tx + (1 if is_2x2 else 0),
		"ty": ty + (1 if is_2x2 else 0),
		"yaw": yaw,
		"pitch": pitch,
		"dist": dist,
	})

func _collect_design_stats(samples: Array) -> Dictionary:
	var by_kind := {}
	var sample_counts := {}
	var total_pairs := {}
	for s in samples:
		var k := String(s.get("kind", ""))
		var d := int(s.get("design", -1))
		if not by_kind.has(k):
			by_kind[k] = {}
			sample_counts[k] = 0
		by_kind[k][d] = true
		sample_counts[k] += 1
		total_pairs[k + ":" + str(d)] = true
	return {"by_kind": by_kind, "counts": sample_counts, "total_pairs": total_pairs.size()}

func _assert_diversity(label: String, samples: Array, min_total_pairs: int) -> Dictionary:
	var stats := _collect_design_stats(samples)
	var by_kind: Dictionary = stats["by_kind"]
	var counts: Dictionary = stats["counts"]
	var summary := {}
	for k in by_kind.keys():
		var distinct_n: int = by_kind[k].size()
		var cnt: int = counts[k]
		summary[k] = "%d/%d" % [distinct_n, cnt]
		var min_req := 2 if k in ["stadium", "shopping_mall", "fountain", "statue"] else 3
		if cnt >= 6 and distinct_n < min_req:
			_fail("%s: kind '%s' had %d samples but only %d distinct designs (expected >= %d)" % [label, k, cnt, distinct_n, min_req])
			return {}
	print(label, "_DIVERSITY:", summary, " TOTAL_PAIRS:", stats["total_pairs"])
	if int(stats["total_pairs"]) < min_total_pairs:
		_fail("%s: expected >= %d total distinct (kind, design) variants, got %d" % [label, min_total_pairs, int(stats["total_pairs"])])
		return {}
	return stats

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

	# Stage 0: Wait for initial world, then generate a 1950 Temperate map
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 20:
			openttd.execute_console_command("setting_newgame game_creation.starting_year 1950")
			openttd.execute_console_command("setting_newgame economy.timekeeping_units 0")
			openttd.start_new_game(0, 42424)
			wait_frames = 24
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	# Stage 1: Inspect 1950 buildings, assert era == 0 & multi-design diversity, queue 1950 screenshots
	if stage == 1:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		var samples: Array = world_3d.get_house_samples()
		print("1950_SAMPLE_COUNT:", samples.size(), " YEAR:", st.get("calendar_year", 0))
		if samples.is_empty():
			_fail("No house samples found in 1950 game")
			return true

		var stad_1950 := []
		for s in samples:
			var era := int(s.get("era", -1))
			var k := String(s.get("kind", ""))
			if era != 0:
				_fail("Expected era=0 for all 1950 buildings, got era=%d on %s" % [era, str(s)])
				return true
			if k == "stadium":
				var d := int(s.get("design", -1))
				stadium_designs_total[d] = true
				stad_1950.append(s)

		var div_stats := _assert_diversity("1950", samples, 16)
		if div_stats.is_empty():
			return true
		var sub_d: Dictionary = div_stats["by_kind"].get("suburban_house", {})
		if sub_d.size() < 4:
			_fail("Expected >= 4 distinct suburban_house designs in 1950, got %d" % sub_d.size())
			return true

		var overview_target := _find_sample(samples, "theatre")
		if overview_target.is_empty():
			overview_target = _find_sample(samples, "church")
		if overview_target.is_empty():
			overview_target = samples[0]
		_queue_building_shot("01_1950_town_overview.png", int(overview_target["tx"]), int(overview_target["ty"]), 45.0, 38.0, 14.0, false)

		var hood_target := _find_sample(samples, "suburban_house")
		if not hood_target.is_empty():
			_queue_building_shot("02_1950_neighborhood_variety.png", int(hood_target["tx"]), int(hood_target["ty"]), 38.0, 34.0, 8.5, false)

		var seen_1950_d := {}
		for st_s in stad_1950:
			var d := int(st_s.get("design", -1))
			if seen_1950_d.has(d):
				continue
			seen_1950_d[d] = true
			_queue_building_shot("03_1950_stadium_d%d.png" % d, int(st_s["tx"]), int(st_s["ty"]), 45.0, 42.0, 8.2, true)

		var cin := _find_sample(samples, "cinema")
		if not cin.is_empty():
			_queue_building_shot("04_1950_cinema.png", int(cin["tx"]), int(cin["ty"]), 28.0, 26.0, 5.2, false)
		var th := _find_sample(samples, "theatre")
		if not th.is_empty():
			_queue_building_shot("05_1950_theatre.png", int(th["tx"]), int(th["ty"]), 35.0, 28.0, 5.2, false)
		var ch := _find_sample(samples, "church")
		if not ch.is_empty():
			_queue_building_shot("06_1950_church.png", int(ch["tx"]), int(ch["ty"]), 45.0, 30.0, 5.2, false)

		stage = 2
		return false

	# Stage 2-3: Drain capture queue for 1950 shots
	if stage == 2:
		if not capture_queue.is_empty():
			var item: Dictionary = capture_queue[0]
			world_3d.jump_to_tile(int(item["tx"]), int(item["ty"]))
			world_3d.set_camera_angles(float(item["yaw"]), float(item["pitch"]), float(item["dist"]))
			world_3d.sync_from_openttd(1.0)
			wait_frames = 14
			stage = 3
		else:
			stage = 4
		return false

	if stage == 3:
		var item: Dictionary = capture_queue.pop_front()
		_save_shot(String(item["fname"]))
		stage = 2
		return false

	# Stage 4: Phase B - Start 1954 map and verify buildings persist across 1954 -> 1956 era boundary!
	if stage == 4:
		openttd.execute_console_command("setting_newgame game_creation.starting_year 1954")
		openttd.execute_console_command("setting_newgame economy.timekeeping_units 0")
		openttd.execute_console_command("setting gui.fast_forward_speed_limit 0")
		openttd.start_new_game(0, 55555)
		wait_frames = 24
		stage = 5
		return false

	# Stage 5: Record 1954 era-0 buildings before advancing calendar across 1955 boundary
	if stage == 5:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		var yr := int(st.get("calendar_year", 0))
		if yr != 1954:
			_fail("Expected starting calendar_year=1954, got %d" % yr)
			return true
		var samples: Array = world_3d.get_house_samples()
		recorded_1954.clear()
		var seen_tiles := {}
		for s in samples:
			var tx := int(s.get("tx", -1))
			var ty := int(s.get("ty", -1))
			var key := "%d,%d" % [tx, ty]
			if seen_tiles.has(key):
				continue
			seen_tiles[key] = true
			var ti: Dictionary = world_3d.get_tile_info(tx, ty)
			if String(ti.get("tile_class", "")) == "house" and int(ti.get("house_era", -1)) == 0:
				recorded_1954.append({
					"tx": tx,
					"ty": ty,
					"house_id": int(ti.get("house_id", -1)),
					"house_era": int(ti.get("house_era", -1)),
					"house_design": int(ti.get("house_design", -1)),
					"house_style": int(ti.get("house_style", -1)),
					"kind": String(ti.get("house_kind", "")),
				})
			if recorded_1954.size() >= 40:
				break
		if recorded_1954.size() < 15:
			_fail("Expected >= 15 recorded 1954 houses for persistence test, got %d" % recorded_1954.size())
			return true
		print("PERSISTENCE_RECORDED_1954:", recorded_1954.size(), " YEAR:", yr)
		var tb: Dictionary = openttd.get_toolbar_state()
		if tb.get("is_paused", false):
			openttd.trigger_toolbar_button(0) # Unpause
		if not tb.get("is_fast_forward", false):
			openttd.trigger_toolbar_button(1) # WID_TN_FAST_FORWARD ON
		ff_poll_frames = 0
		wait_frames = 5
		stage = 6
		return false

	# Stage 6: Fast-forward until calendar_year >= 1956 (past 1955 Era 1 threshold), then verify unchanged buildings
	if stage == 6:
		ff_poll_frames += 5
		world_3d.sync_from_openttd(0.05)
		var st := world_3d.get_stats()
		var yr := int(st.get("calendar_year", 0))
		if yr < 1956:
			if ff_poll_frames > 3000:
				var tb_t: Dictionary = openttd.get_toolbar_state()
				if tb_t.get("is_fast_forward", false):
					openttd.trigger_toolbar_button(1)
				openttd.execute_console_command("setting gui.fast_forward_speed_limit 2500")
				_fail("Timed out fast-forwarding from 1954 to 1956 (year=%d, date=%s, ff=%s)" % [yr, String(tb_t.get("date_text", "")), str(tb_t.get("is_fast_forward", false))])
				return true
			wait_frames = 5
			return false

		var tb_done: Dictionary = openttd.get_toolbar_state()
		if tb_done.get("is_fast_forward", false):
			openttd.trigger_toolbar_button(1) # WID_TN_FAST_FORWARD OFF
		openttd.execute_console_command("setting gui.fast_forward_speed_limit 2500")
		var surviving := 0
		var rebuilt := 0
		for rec in recorded_1954:
			var ti: Dictionary = world_3d.get_tile_info(int(rec["tx"]), int(rec["ty"]))
			if String(ti.get("tile_class", "")) == "house" and int(ti.get("house_id", -1)) == int(rec["house_id"]) and int(ti.get("house_style", -1)) == int(rec["house_style"]):
				surviving += 1
				if int(ti.get("house_era", -1)) != int(rec["house_era"]) or \
				   int(ti.get("house_design", -1)) != int(rec["house_design"]):
					_fail("Existing 1954 building changed after entering year %d! orig=%s now=%s" % [yr, str(rec), str(ti)])
					return true
			else:
				rebuilt += 1
		print("PERSISTENCE_1954_TO_%d: surviving=%d/%d rebuilt=%d" % [yr, surviving, recorded_1954.size(), rebuilt])
		if surviving < int(recorded_1954.size() * 0.65):
			_fail("Too few 1954 buildings survived to %d (%d/%d)" % [yr, surviving, recorded_1954.size()])
			return true
		stage = 7
		return false

	# Stage 7: Phase C - Switch to 2010 modern Temperate map
	if stage == 7:
		openttd.execute_console_command("setting_newgame game_creation.starting_year 2010")
		openttd.start_new_game(0, 77777)
		wait_frames = 24
		stage = 8
		return false

	# Stage 8: Inspect 2010 buildings, assert era >= 2 modern buildings, diversity, and >= 2 stadium designs total
	if stage == 8:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		var samples: Array = world_3d.get_house_samples()
		print("2010_SAMPLE_COUNT:", samples.size(), " YEAR:", st.get("calendar_year", 0))
		if samples.is_empty():
			_fail("No house samples found in 2010 game")
			return true

		var modern_count := 0
		var stad_2010 := []
		for s in samples:
			var era := int(s.get("era", -1))
			var k := String(s.get("kind", ""))
			if era >= 2:
				modern_count += 1
			if k == "stadium":
				var d := int(s.get("design", -1))
				stadium_designs_total[d] = true
				stad_2010.append(s)

		var div2010 := _assert_diversity("2010", samples, 20)
		if div2010.is_empty():
			return true
		print("2010_MODERN_COUNT:", modern_count, " STADIUM_DESIGNS_TOTAL:", stadium_designs_total.keys())
		if modern_count == 0:
			_fail("Expected modern era >= 2 buildings in 2010 city, got 0")
			return true
		if stadium_designs_total.size() < 2:
			_fail("Expected at least 2 distinct stadium designs across 1950 & 2010 worlds, got " + str(stadium_designs_total.keys()))
			return true

		var ot := _find_sample(samples, "office_tall")
		if ot.is_empty():
			ot = _find_sample(samples, "office_medium")
		if not ot.is_empty():
			_queue_building_shot("07_2010_city_skyline.png", int(ot["tx"]), int(ot["ty"]), 45.0, 36.0, 14.0, false)
			_queue_building_shot("08_2010_office_closeup.png", int(ot["tx"]), int(ot["ty"]), 45.0, 30.0, 5.6, false)

		var seen_2010_d := {}
		var idx_s := 0
		for st_s in stad_2010:
			var d := int(st_s.get("design", -1))
			if seen_2010_d.has(d):
				continue
			seen_2010_d[d] = true
			_queue_building_shot("09_2010_stadium_d%d.png" % d, int(st_s["tx"]), int(st_s["ty"]), 45.0, 42.0, 8.2, true)
			idx_s += 1
			if idx_s >= 2:
				break

		var cin2 := _find_sample(samples, "cinema")
		if not cin2.is_empty():
			_queue_building_shot("10_2010_cinema.png", int(cin2["tx"]), int(cin2["ty"]), 28.0, 26.0, 5.2, false)
		var mall := _find_sample(samples, "shopping_mall")
		if not mall.is_empty():
			_queue_building_shot("11_2010_shopping_mall.png", int(mall["tx"]), int(mall["ty"]), 45.0, 40.0, 7.6, true)
		var hotel := _find_sample(samples, "hotel")
		if not hotel.is_empty():
			_queue_building_shot("12_2010_hotel_closeup.png", int(hotel["tx"]), int(hotel["ty"]), 55.0, 32.0, 6.0, false)
		var ow := _find_sample(samples, "office_wide")
		if not ow.is_empty():
			_queue_building_shot("13_2010_office_wide.png", int(ow["tx"]), int(ow["ty"]), 38.0, 30.0, 6.4, false)

		stage = 9
		return false

	# Stage 9-10: Drain capture queue for 2010 shots
	if stage == 9:
		if not capture_queue.is_empty():
			var item: Dictionary = capture_queue[0]
			world_3d.jump_to_tile(int(item["tx"]), int(item["ty"]))
			world_3d.set_camera_angles(float(item["yaw"]), float(item["pitch"]), float(item["dist"]))
			world_3d.sync_from_openttd(1.0)
			wait_frames = 14
			stage = 10
		else:
			print("VERIFY_BUILDINGS_PASSED")
			openttd.stop_game()
			quit(0)
			return true
		return false

	if stage == 10:
		var item: Dictionary = capture_queue.pop_front()
		_save_shot(String(item["fname"]))
		stage = 9
		return false

	return false
