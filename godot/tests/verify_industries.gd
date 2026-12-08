extends SceneTree

var frames := 0
var stage := 0
var wait_frames := 0
var main_node: Control = null
var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null
var subvp: SubViewport = null
var shot_dir := ""
var targets := []
var target_idx := 0
var seen_types := {}
var climate_pass := 0

const WANT_TYPES := {
	0: "00_coal_mine",
	1: "01_power_station",
	2: "02_sawmill",
	3: "03_forest",
	4: "04_oil_refinery",
	6: "06_factory",
	7: "07_printing_works",
	8: "08_steel_mill",
	9: "09_farm",
	11: "11_oil_wells",
	12: "12_bank_temp",
	13: "13_food_processing",
	14: "14_paper_mill",
	15: "15_gold_mine",
	18: "18_iron_ore_mine",
}

func _init() -> void:
	shot_dir = OS.get_environment("OPENTTD_3D_INDUSTRY_SHOTS")
	if shot_dir != "":
		DirAccess.make_dir_recursive_absolute(shot_dir)

func _collect_targets() -> void:
	targets.clear()
	var inds := world_3d.get_industries()
	for d in inds:
		var t: int = int(d["type"])
		if WANT_TYPES.has(t) and not seen_types.has(t):
			seen_types[t] = true
			targets.append(d)
	target_idx = 0

func _process(_delta: float) -> bool:
	frames += 1
	if frames == 1:
		var packed: PackedScene = load("res://scenes/main.tscn")
		main_node = packed.instantiate()
		openttd = main_node.get_node("OpenTTDGame")
		var save_path := OS.get_environment("OPENTTD_3D_SAVEGAME")
		if save_path == "":
			var title_dat := ProjectSettings.globalize_path("res://data/baseset/opntitle.dat")
			save_path = "/tmp/openttd_verify_save.sav"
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

	if stage == 0:
		var st := world_3d.get_stats()
		if st.get("world_ready", false) and int(st.get("chunks_loaded", 0)) > 0 and frames >= 20:
			_collect_targets()
			print("INDUSTRY_PASS_0_TARGETS:", targets.size())
			stage = 1
			wait_frames = 0
		elif frames > 400:
			push_error("Timed out waiting for initial world")
			openttd.stop_game()
			quit(1)
			return true
		return false

	if stage == 1:
		if target_idx < targets.size():
			if wait_frames == 0:
				var d: Dictionary = targets[target_idx]
				var cx: int = int(d["tx"]) + int(d["w"]) / 2
				var cy: int = int(d["ty"]) + int(d["h"]) / 2
				var dist := 10.5
				if int(d["w"]) >= 4 or int(d["h"]) >= 4:
					dist = 12.0
				world_3d.jump_to_tile(cx, cy)
				world_3d.set_camera_angles(45.0, 32.0, dist)
				world_3d.sync_from_openttd(1.0)
				wait_frames = 14
				return false
			wait_frames -= 1
			if wait_frames == 0:
				var d: Dictionary = targets[target_idx]
				var t: int = int(d["type"])
				var fname: String = String(WANT_TYPES[t]) + ".png"
				print("INDUSTRY_SHOT:", t, " name=", d["name"], " tile=(", d["tx"], ",", d["ty"], ") size=", d["w"], "x", d["h"], " -> ", fname)
				if shot_dir != "" and DisplayServer.get_name() != "headless":
					var img := subvp.get_texture().get_image()
					if img != null:
						img.save_png(shot_dir.path_join(fname))
				target_idx += 1
			return false

		# Done current climate pass -> start Temperate new game if pass 0 just finished
		if climate_pass == 0:
			climate_pass = 1
			openttd.start_new_game(0, 12345)
			wait_frames = 60
			stage = 2
			return false
		else:
			print("VERIFY_INDUSTRIES_PASSED captured=", seen_types.size())
			openttd.stop_game()
			quit(0)
			return true

	if stage == 2:
		if wait_frames > 0:
			wait_frames -= 1
			return false
		var st2 := world_3d.get_stats()
		if st2.get("world_ready", false) and int(st2.get("climate", -1)) == 0:
			_collect_targets()
			print("INDUSTRY_PASS_1_TEMPERATE_TARGETS:", targets.size())
			stage = 1
			wait_frames = 0
		elif frames > 1200:
			push_error("Timed out waiting for Temperate map generation")
			openttd.stop_game()
			quit(1)
			return true
		return false

	return false
