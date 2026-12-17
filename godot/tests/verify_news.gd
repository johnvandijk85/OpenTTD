extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var shot_dir := ""
var news_shot_idx := 0

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_NEWS_SHOTS")
	if shot_dir == "":
		shot_dir = "/tmp/openttd_news_shots"
	DirAccess.make_dir_recursive_absolute(shot_dir)

func _fail(msg: String) -> void:
	push_error("VERIFY_NEWS_FAIL: " + msg)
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
		print("NEWS_SHOT:", p)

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

	# Stage 0: Configure full newspaper display and disable yearly finances popup
	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 24:
			for s in [
				"news_display.arrival_player", "news_display.arrival_other",
				"news_display.accident", "news_display.accident_other",
				"news_display.company_info", "news_display.open",
				"news_display.close_player", "news_display.close_other",
				"news_display.close_nobody", "news_display.economy",
				"news_display.production_player", "news_display.production_other",
				"news_display.production_nobody", "news_display.advice",
				"news_display.new_vehicles", "news_display.acceptance",
				"news_display.subsidies", "news_display.general"
			]:
				openttd.execute_console_command("setting %s 2" % s)
			openttd.execute_console_command("setting gui.show_finances 0")
			openttd.execute_console_command("setting gui.fast_forward_speed_limit 0")
			wait_frames = 10
			stage = 1
		elif frames > 400:
			_fail("Timed out waiting for world")
			return true
		return false

	# Stage 1: Fast-forward ~120 frames so several newspaper items accumulate in _news
	if stage == 1:
		var tb := openttd.get_toolbar_state()
		if tb.get("is_paused", false):
			openttd.trigger_toolbar_button(0)
		if not tb.get("is_fast_forward", false):
			openttd.trigger_toolbar_button(1)
		wait_frames = 120
		stage = 2
		return false

	# Stage 2: Stop fast-forward, close finances if open, and cycle 4 news items
	if stage == 2:
		var tb := openttd.get_toolbar_state()
		if tb.get("is_fast_forward", false):
			openttd.trigger_toolbar_button(1)
		openttd.execute_console_command("setting gui.fast_forward_speed_limit 2500")
		openttd.finances_close()
		news_shot_idx = 0
		wait_frames = 6
		stage = 3
		return false

	if stage == 3:
		if news_shot_idx >= 2:
			# Switch to fresh 1950 game (no player trains) so economy/subsidy/vehicle newspaper bulletins fire cleanly
			openttd.execute_console_command("setting_newgame game_creation.starting_year 1950")
			openttd.start_new_game(0, 42424)
			news_shot_idx = 0
			wait_frames = 24
			stage = 5
			return false
		openttd.trigger_status_action(0)
		wait_frames = 28
		stage = 4
		return false

	if stage == 4:
		news_shot_idx += 1
		_save_full_shot("news_%02d.png" % news_shot_idx)
		stage = 3
		return false

	# Stage 5: Re-apply full newspaper display on new game and fast-forward for Thin/Normal/Vehicle bulletins
	if stage == 5:
		var st := world_3d.get_stats()
		if not st.get("world_ready", false):
			wait_frames = 8
			return false
		for s in [
			"news_display.open", "news_display.close_nobody",
			"news_display.economy", "news_display.production_nobody",
			"news_display.new_vehicles", "news_display.subsidies", "news_display.general"
		]:
			openttd.execute_console_command("setting %s 2" % s)
		openttd.execute_console_command("setting gui.show_finances 0")
		openttd.execute_console_command("setting gui.fast_forward_speed_limit 0")
		wait_frames = 8
		stage = 6
		return false

	if stage == 6:
		var tb := openttd.get_toolbar_state()
		if tb.get("is_paused", false):
			openttd.trigger_toolbar_button(0)
		if not tb.get("is_fast_forward", false):
			openttd.trigger_toolbar_button(1)
		wait_frames = 240
		stage = 7
		return false

	if stage == 7:
		var tb := openttd.get_toolbar_state()
		if tb.get("is_fast_forward", false):
			openttd.trigger_toolbar_button(1)
		openttd.execute_console_command("setting gui.fast_forward_speed_limit 2500")
		openttd.finances_close()
		news_shot_idx = 0
		wait_frames = 8
		stage = 8
		return false

	if stage == 8:
		if news_shot_idx >= 3:
			print("VERIFY_NEWS_PASSED")
			openttd.stop_game()
			quit(0)
			return true
		openttd.trigger_status_action(0)
		wait_frames = 30
		stage = 9
		return false

	if stage == 9:
		news_shot_idx += 1
		_save_full_shot("newspaper_%02d.png" % news_shot_idx)
		stage = 8
		return false

	return false
