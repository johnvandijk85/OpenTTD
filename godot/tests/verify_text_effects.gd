extends SceneTree

var frames: int = 0
var stage: int = 0
var wait_frames: int = 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir: String = ""

var saw_loading: bool = false
var saw_income: bool = false
var pending_shot: String = ""

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_TEXT_EFFECT_SHOTS")
	if not shot_dir.is_empty():
		DirAccess.make_dir_recursive_absolute(shot_dir)

	var packed: PackedScene = load("res://scenes/main.tscn")
	if packed == null:
		push_error("VERIFY_TEXT_EFFECTS_FAIL: Could not load res://scenes/main.tscn")
		quit(1)
		return

	main_node = packed.instantiate()
	openttd = main_node.get_node("OpenTTDGame")
	var title_dat := ProjectSettings.globalize_path("res://data/baseset/opntitle.dat")
	var save_path := "/tmp/openttd_verify_save.sav"
	if FileAccess.file_exists(title_dat) and not FileAccess.file_exists(save_path):
		DirAccess.copy_absolute(title_dat, save_path)
	if FileAccess.file_exists(save_path):
		openttd.extra_args = PackedStringArray(["-g", save_path, "-m", "null"])
	else:
		openttd.extra_args = PackedStringArray(["-m", "null"])
	root.add_child(main_node)
	world_3d = main_node.get_node("WorldViewportContainer/WorldViewport/OpenTTDWorld3D")
	subvp = main_node.get_node("WorldViewportContainer/WorldViewport")

func _has_pua(txt: String) -> bool:
	for i in range(txt.length()):
		var c := txt.unicode_at(i)
		if c >= 0xE000 and c <= 0xF8FF:
			return true
	return false

func _save_shot(name: String) -> void:
	if shot_dir.is_empty() or DisplayServer.get_name() == "headless":
		return
	var img_world := subvp.get_texture().get_image()
	if img_world != null:
		img_world.save_png(shot_dir.path_join("world_" + name))
	var img_full := root.get_texture().get_image()
	if img_full != null:
		img_full.save_png(shot_dir.path_join("full_" + name))
	print("SAVED_SHOT: ", shot_dir.path_join("full_" + name))

func _process(_delta: float) -> bool:
	frames += 1
	if world_3d == null or openttd == null or not openttd.is_running():
		return false

	if stage == 0:
		if world_3d.is_world_ready() and int(world_3d.get_stats().get("chunks_loaded", 0)) > 0:
			# Turn on fast-forward via toolbar button WID_TN_FAST_FORWARD (1)
			openttd.trigger_toolbar_button(1)
			stage = 1
			wait_frames = 5
		elif frames > 300:
			push_error("VERIFY_TEXT_EFFECTS_FAIL: World did not become ready")
			openttd.stop_game()
			quit(1)
			return true
		return false

	if wait_frames > 0:
		wait_frames -= 1
		if wait_frames == 0 and not pending_shot.is_empty():
			_save_shot(pending_shot)
			pending_shot = ""
		return false

	if frames > 1600:
		push_error("VERIFY_TEXT_EFFECTS_FAIL: Timed out waiting for text effects (saw_loading=%s saw_income=%s)" % [str(saw_loading), str(saw_income)])
		openttd.stop_game()
		quit(1)
		return true

	var effects: Array = world_3d.get_text_effects()
	for eff_v in effects:
		var eff: Dictionary = eff_v
		var kind := String(eff.get("kind", ""))
		var txt := String(eff.get("text", ""))
		if _has_pua(txt):
			push_error("VERIFY_TEXT_EFFECTS_FAIL: Unexpected OpenTTD PUA glyph in text effect: " + txt)
			openttd.stop_game()
			quit(1)
			return true

		var gx := float(eff.get("gx", 64.0))
		var gz := float(eff.get("gz", 64.0))

		if not saw_loading and kind == "loading" and txt.contains("%"):
			saw_loading = true
			print("FOUND_LOADING_EFFECT: text='", txt, "' gx=", gx, " gz=", gz)
			world_3d.jump_to_tile(int(floor(gx)), int(floor(gz)))
			world_3d.set_camera_angles(45.0, 35.0, 16.0)
			pending_shot = "01_loading_percent.png"
			wait_frames = 3
			return false

		if not saw_income and kind == "rising" and (txt.contains("Income:") or txt.contains("Transfer:") or txt.contains("Cost:")):
			saw_income = true
			print("FOUND_INCOME_EFFECT: text='", txt, "' gx=", gx, " gz=", gz, " color=", eff.get("colour_rgb", 0))
			world_3d.jump_to_tile(int(floor(gx)), int(floor(gz)))
			world_3d.set_camera_angles(45.0, 35.0, 18.0)
			pending_shot = "02_income_earned.png"
			wait_frames = 3
			return false

	if saw_loading and saw_income:
		print("VERIFY_TEXT_EFFECTS_PASSED")
		openttd.stop_game()
		quit(0)
		return true

	return false
