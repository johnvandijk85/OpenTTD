extends Control

signal new_game_requested

const MenuIconScript = preload("res://scripts/menu_icon.gd")

var _suppressed: bool = false

func set_suppressed(val: bool) -> void:
	_suppressed = val
	_sync_menu_visibility(true)

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var scrim: ColorRect = null
var menu_card: PanelContainer = null
var menu_card_glass: ColorRect = null
var bottom_pill: PanelContainer = null
var bottom_pill_glass: ColorRect = null
var back_to_menu_pill: PanelContainer = null
var back_pill_glass: ColorRect = null

var version_label: Label = null
var view_mode_btn: Button = null
var mp_status_dot: Panel = null
var _mp_dot_online_sb: StyleBoxFlat = null
var _mp_dot_offline_sb: StyleBoxFlat = null
var new_game_btn: Button = null
var load_game_btn: Button = null
var scenario_btn: Button = null
var heightmap_btn: Button = null
var multiplayer_btn: Button = null
var editor_btn: Button = null
var content_btn: Button = null
var options_btn: Button = null
var highscore_btn: Button = null
var help_btn: Button = null
var quit_btn: Button = null
var back_to_menu_btn: Button = null

var _font_regular: SystemFont = null
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null
var _last_show_menu: bool = false
var _last_show_back: bool = false
var _last_version: String = ""

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	if openttd != null:
		if menu_card != null:
			openttd.add_ui_overlay_control(menu_card)
		if bottom_pill != null:
			openttd.add_ui_overlay_control(bottom_pill)
		if back_to_menu_pill != null:
			openttd.add_ui_overlay_control(back_to_menu_pill)
	_sync_menu_visibility(true)

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	visible = false

	_init_fonts()
	_build_ui()

	if openttd != null:
		openttd.add_ui_overlay_control(menu_card)
		openttd.add_ui_overlay_control(bottom_pill)
		openttd.add_ui_overlay_control(back_to_menu_pill)

func _init_fonts() -> void:
	var families := PackedStringArray(["SF Pro Display", "SF Pro Text", "Inter", "Helvetica Neue", "Arial", "DejaVu Sans"])
	_font_regular = SystemFont.new()
	_font_regular.font_names = families
	_font_regular.font_weight = 400
	_font_regular.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_font_medium = SystemFont.new()
	_font_medium.font_names = families
	_font_medium.font_weight = 500
	_font_medium.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_font_bold = SystemFont.new()
	_font_bold.font_names = families
	_font_bold.font_weight = 700
	_font_bold.antialiasing = TextServer.FONT_ANTIALIASING_LCD

func _build_ui() -> void:
	# 1. Left-side directional scrim (leaves the right live 3D world open & vivid)
	scrim = ColorRect.new()
	scrim.name = "Scrim"
	scrim.set_anchors_preset(Control.PRESET_FULL_RECT)
	scrim.mouse_filter = Control.MOUSE_FILTER_IGNORE
	scrim.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	var scrim_shader: Shader = ResourceLoader.load("res://shaders/menu_scrim.gdshader")
	if scrim_shader != null:
		var scrim_mat := ShaderMaterial.new()
		scrim_mat.shader = scrim_shader
		scrim.material = scrim_mat
	else:
		scrim.color = Color(0.03, 0.05, 0.08, 0.45)
	add_child(scrim)

	# 2. Main Frosted Glass Navigation Card (Left-aligned, vertically centered)
	menu_card = PanelContainer.new()
	menu_card.name = "MenuCard"
	menu_card.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	menu_card.anchor_left = 0.0
	menu_card.anchor_right = 0.0
	menu_card.anchor_top = 0.5
	menu_card.anchor_bottom = 0.5
	menu_card.offset_left = 32.0
	menu_card.offset_right = 400.0
	menu_card.offset_top = -275.0
	menu_card.offset_bottom = 275.0
	menu_card.grow_vertical = Control.GROW_DIRECTION_BOTH
	menu_card.custom_minimum_size = Vector2(368.0, 0.0)

	var card_style := StyleBoxFlat.new()
	card_style.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	card_style.corner_radius_top_left = 16
	card_style.corner_radius_top_right = 16
	card_style.corner_radius_bottom_right = 16
	card_style.corner_radius_bottom_left = 16
	card_style.shadow_color = Color(0.0, 0.02, 0.06, 0.52)
	card_style.shadow_size = 24
	card_style.shadow_offset = Vector2(0.0, 10.0)
	menu_card.add_theme_stylebox_override("panel", card_style)
	add_child(menu_card)

	menu_card_glass = _create_glass_rect("MenuGlass", 16.0, Color(0.055, 0.085, 0.135, 0.80), Color(0.72, 0.84, 1.0, 0.22))
	menu_card.add_child(menu_card_glass)
	menu_card.resized.connect(func() -> void:
		_update_glass_size(menu_card_glass, menu_card.size)
	)

	var margin := MarginContainer.new()
	margin.name = "Margin"
	margin.add_theme_constant_override("margin_left", 22)
	margin.add_theme_constant_override("margin_right", 22)
	margin.add_theme_constant_override("margin_top", 22)
	margin.add_theme_constant_override("margin_bottom", 20)
	menu_card.add_child(margin)

	var vbox := VBoxContainer.new()
	vbox.name = "VBox"
	vbox.add_theme_constant_override("separation", 12)
	margin.add_child(vbox)

	# Brand Header
	var header := HBoxContainer.new()
	header.name = "Header"
	header.add_theme_constant_override("separation", 14)
	vbox.add_child(header)

	var logo: MenuIconScript = MenuIconScript.new()
	logo.name = "Logo"
	logo.icon_name = "logo"
	logo.custom_minimum_size = Vector2(44, 44)
	header.add_child(logo)

	var title_col := VBoxContainer.new()
	title_col.add_theme_constant_override("separation", 2)
	title_col.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	header.add_child(title_col)

	var title_row := HBoxContainer.new()
	title_row.add_theme_constant_override("separation", 8)
	title_col.add_child(title_row)

	var title_lbl := Label.new()
	title_lbl.text = "OPENTTD"
	title_lbl.add_theme_font_override("font", _font_bold)
	title_lbl.add_theme_font_size_override("font_size", 25)
	title_lbl.add_theme_color_override("font_color", Color(0.97, 0.98, 1.0, 1.0))
	title_row.add_child(title_lbl)

	var badge_panel := PanelContainer.new()
	var badge_sb := StyleBoxFlat.new()
	badge_sb.bg_color = Color(0.06, 0.56, 0.85, 0.24)
	badge_sb.border_width_left = 1
	badge_sb.border_width_top = 1
	badge_sb.border_width_right = 1
	badge_sb.border_width_bottom = 1
	badge_sb.border_color = Color(0.28, 0.78, 0.98, 0.55)
	badge_sb.corner_radius_top_left = 6
	badge_sb.corner_radius_top_right = 6
	badge_sb.corner_radius_bottom_right = 6
	badge_sb.corner_radius_bottom_left = 6
	badge_sb.content_margin_left = 7
	badge_sb.content_margin_right = 7
	badge_sb.content_margin_top = 2
	badge_sb.content_margin_bottom = 2
	badge_panel.add_theme_stylebox_override("panel", badge_sb)
	badge_panel.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	title_row.add_child(badge_panel)

	var badge_lbl := Label.new()
	badge_lbl.text = "3D"
	badge_lbl.add_theme_font_override("font", _font_bold)
	badge_lbl.add_theme_font_size_override("font_size", 11)
	badge_lbl.add_theme_color_override("font_color", Color(0.45, 0.86, 1.0, 1.0))
	badge_panel.add_child(badge_lbl)

	var subtitle_lbl := Label.new()
	subtitle_lbl.text = "Transport Simulation · 3D Edition"
	subtitle_lbl.add_theme_font_override("font", _font_regular)
	subtitle_lbl.add_theme_font_size_override("font_size", 12)
	subtitle_lbl.add_theme_color_override("font_color", Color(0.62, 0.70, 0.80, 1.0))
	title_col.add_child(subtitle_lbl)

	vbox.add_child(_make_divider())

	# PLAY Section
	vbox.add_child(_make_section_label("PLAY"))

	new_game_btn = _make_action_button("NewGameBtn", "New Game", "play", "new_game", true, 48.0, true)
	new_game_btn.tooltip_text = "Configure climate & map, or Ctrl+Click for instant Quick Start"
	vbox.add_child(new_game_btn)

	load_game_btn = _make_action_button("LoadGameBtn", "Load Game", "load", "load_game", false, 40.0, true)
	vbox.add_child(load_game_btn)

	var play_grid := GridContainer.new()
	play_grid.columns = 2
	play_grid.add_theme_constant_override("h_separation", 8)
	play_grid.add_theme_constant_override("v_separation", 8)
	vbox.add_child(play_grid)

	scenario_btn = _make_action_button("ScenarioBtn", "Scenario", "scenario", "play_scenario", false, 38.0, false)
	scenario_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	play_grid.add_child(scenario_btn)

	heightmap_btn = _make_action_button("HeightmapBtn", "Heightmap", "heightmap", "play_heightmap", false, 38.0, false)
	heightmap_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	play_grid.add_child(heightmap_btn)

	multiplayer_btn = _make_action_button("MultiplayerBtn", "Multiplayer", "multiplayer", "multiplayer", false, 40.0, false)
	# Add subtle rounded online status dot on right side of Multiplayer button
	_mp_dot_online_sb = StyleBoxFlat.new()
	_mp_dot_online_sb.bg_color = Color(0.22, 0.84, 0.50, 1.0)
	_mp_dot_online_sb.set_corner_radius_all(4)
	_mp_dot_offline_sb = StyleBoxFlat.new()
	_mp_dot_offline_sb.bg_color = Color(0.48, 0.56, 0.66, 0.72)
	_mp_dot_offline_sb.set_corner_radius_all(4)

	mp_status_dot = Panel.new()
	mp_status_dot.custom_minimum_size = Vector2(8, 8)
	mp_status_dot.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	mp_status_dot.mouse_filter = Control.MOUSE_FILTER_IGNORE
	mp_status_dot.add_theme_stylebox_override("panel", _mp_dot_online_sb)
	var mp_row := multiplayer_btn.get_node("BtnPad/Row") as HBoxContainer
	if mp_row != null:
		mp_row.add_child(mp_status_dot)
	vbox.add_child(multiplayer_btn)

	vbox.add_child(_make_divider())

	# WORLD & SETTINGS Section
	vbox.add_child(_make_section_label("WORLD & SETTINGS"))

	var tools_grid := GridContainer.new()
	tools_grid.columns = 2
	tools_grid.add_theme_constant_override("h_separation", 8)
	tools_grid.add_theme_constant_override("v_separation", 8)
	vbox.add_child(tools_grid)

	editor_btn = _make_action_button("EditorBtn", "Scenario Editor", "editor", "scenario_editor", false, 38.0, false)
	editor_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	tools_grid.add_child(editor_btn)

	content_btn = _make_action_button("ContentBtn", "Online Content", "content", "online_content", false, 38.0, false)
	content_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	tools_grid.add_child(content_btn)

	options_btn = _make_action_button("OptionsBtn", "Game Options", "options", "game_options", false, 38.0, false)
	options_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	tools_grid.add_child(options_btn)

	highscore_btn = _make_action_button("HighscoreBtn", "Highscores", "highscore", "highscore", false, 38.0, false)
	highscore_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	tools_grid.add_child(highscore_btn)

	vbox.add_child(_make_divider())

	# Footer Row
	var footer_grid := GridContainer.new()
	footer_grid.columns = 2
	footer_grid.add_theme_constant_override("h_separation", 8)
	vbox.add_child(footer_grid)

	help_btn = _make_action_button("HelpBtn", "Help & Manuals", "help", "help", false, 36.0, false)
	help_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	footer_grid.add_child(help_btn)

	quit_btn = _make_action_button("QuitBtn", "Exit", "quit", "exit", false, 36.0, false, true)
	quit_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	footer_grid.add_child(quit_btn)

	# 3. Bottom-Right Version & Mode Pill
	bottom_pill = PanelContainer.new()
	bottom_pill.name = "BottomPill"
	bottom_pill.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	bottom_pill.anchor_left = 1.0
	bottom_pill.anchor_top = 1.0
	bottom_pill.anchor_right = 1.0
	bottom_pill.anchor_bottom = 1.0
	bottom_pill.offset_left = -410.0
	bottom_pill.offset_top = -54.0
	bottom_pill.offset_right = -22.0
	bottom_pill.offset_bottom = -18.0
	bottom_pill.grow_horizontal = Control.GROW_DIRECTION_BEGIN
	bottom_pill.grow_vertical = Control.GROW_DIRECTION_BEGIN

	var pill_sb := StyleBoxFlat.new()
	pill_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	pill_sb.corner_radius_top_left = 18
	pill_sb.corner_radius_top_right = 18
	pill_sb.corner_radius_bottom_right = 18
	pill_sb.corner_radius_bottom_left = 18
	pill_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.35)
	pill_sb.shadow_size = 12
	bottom_pill.add_theme_stylebox_override("panel", pill_sb)
	add_child(bottom_pill)

	bottom_pill_glass = _create_glass_rect("BottomGlass", 18.0, Color(0.055, 0.085, 0.135, 0.78), Color(0.72, 0.84, 1.0, 0.18))
	bottom_pill.add_child(bottom_pill_glass)
	bottom_pill.resized.connect(func() -> void:
		_update_glass_size(bottom_pill_glass, bottom_pill.size)
	)

	var bp_pad := MarginContainer.new()
	bp_pad.add_theme_constant_override("margin_left", 14)
	bp_pad.add_theme_constant_override("margin_right", 8)
	bp_pad.add_theme_constant_override("margin_top", 5)
	bp_pad.add_theme_constant_override("margin_bottom", 5)
	bottom_pill.add_child(bp_pad)

	var bp_row := HBoxContainer.new()
	bp_row.add_theme_constant_override("separation", 10)
	bp_pad.add_child(bp_row)

	version_label = Label.new()
	version_label.text = "OpenTTD · 3D Edition"
	version_label.add_theme_font_override("font", _font_medium)
	version_label.add_theme_font_size_override("font_size", 12)
	version_label.add_theme_color_override("font_color", Color(0.76, 0.83, 0.92, 1.0))
	bp_row.add_child(version_label)

	view_mode_btn = Button.new()
	view_mode_btn.name = "ViewModeBtn"
	view_mode_btn.text = "3D"
	view_mode_btn.tooltip_text = "Switch between 3D and Classic 2D background (F9)"
	view_mode_btn.focus_mode = Control.FOCUS_NONE
	view_mode_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	view_mode_btn.add_theme_font_override("font", _font_bold)
	view_mode_btn.add_theme_font_size_override("font_size", 11)
	_apply_chip_button_style(view_mode_btn)
	view_mode_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.toggle_render_3d_mode()
	)
	bp_row.add_child(view_mode_btn)

	# 4. Top-Left "← Main Menu" Pill when an OpenTTD modal dialog is open
	back_to_menu_pill = PanelContainer.new()
	back_to_menu_pill.name = "BackToMenuPill"
	back_to_menu_pill.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	back_to_menu_pill.anchor_left = 0.0
	back_to_menu_pill.anchor_top = 0.0
	back_to_menu_pill.offset_left = 20.0
	back_to_menu_pill.offset_top = 18.0
	back_to_menu_pill.visible = false
	back_to_menu_pill.add_theme_stylebox_override("panel", pill_sb.duplicate())
	add_child(back_to_menu_pill)

	back_pill_glass = _create_glass_rect("BackGlass", 18.0, Color(0.055, 0.085, 0.135, 0.84), Color(0.72, 0.84, 1.0, 0.24))
	back_to_menu_pill.add_child(back_pill_glass)
	back_to_menu_pill.resized.connect(func() -> void:
		_update_glass_size(back_pill_glass, back_to_menu_pill.size)
	)

	back_to_menu_btn = _make_action_button("BackToMenuBtn", "Main Menu", "back", "close_modals", false, 36.0, false)
	back_to_menu_btn.custom_minimum_size = Vector2(138.0, 36.0)
	back_to_menu_pill.add_child(back_to_menu_btn)

func _create_glass_rect(rect_name: String, radius: float, tint: Color, border: Color) -> ColorRect:
	var r := ColorRect.new()
	r.name = rect_name
	r.set_anchors_preset(Control.PRESET_FULL_RECT)
	r.mouse_filter = Control.MOUSE_FILTER_IGNORE
	r.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	var sh: Shader = ResourceLoader.load("res://shaders/frosted_glass.gdshader")
	if sh != null:
		var mat := ShaderMaterial.new()
		mat.shader = sh
		mat.set_shader_parameter("corner_radius", radius)
		mat.set_shader_parameter("blur_radius", 2.8)
		mat.set_shader_parameter("tint_color", tint)
		mat.set_shader_parameter("border_color", border)
		r.material = mat
	else:
		r.color = tint
	return r

func _update_glass_size(glass_rect: ColorRect, sz: Vector2) -> void:
	if glass_rect == null:
		return
	var mat := glass_rect.material as ShaderMaterial
	if mat != null:
		mat.set_shader_parameter("panel_size", sz)

func _make_divider() -> ColorRect:
	var d := ColorRect.new()
	d.custom_minimum_size = Vector2(0.0, 1.0)
	d.mouse_filter = Control.MOUSE_FILTER_IGNORE
	d.color = Color(0.72, 0.84, 1.0, 0.10)
	return d

func _make_section_label(txt: String) -> Label:
	var lbl := Label.new()
	lbl.text = txt
	lbl.add_theme_font_override("font", _font_bold)
	lbl.add_theme_font_size_override("font_size", 10)
	lbl.add_theme_color_override("font_color", Color(0.52, 0.62, 0.74, 0.90))
	return lbl

func _make_action_button(btn_name: String, label_text: String, icon_id: String, action_name: String, is_primary: bool, height: float, show_chevron: bool, is_danger: bool = false) -> Button:
	var btn := Button.new()
	btn.name = btn_name
	btn.custom_minimum_size = Vector2(0.0, height)
	btn.focus_mode = Control.FOCUS_ALL
	btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	btn.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	_apply_menu_button_styles(btn, is_primary, is_danger)

	var pad := MarginContainer.new()
	pad.name = "BtnPad"
	pad.set_anchors_preset(Control.PRESET_FULL_RECT)
	pad.mouse_filter = Control.MOUSE_FILTER_IGNORE
	pad.add_theme_constant_override("margin_left", 14)
	pad.add_theme_constant_override("margin_right", 12)
	btn.add_child(pad)

	var row := HBoxContainer.new()
	row.name = "Row"
	row.mouse_filter = Control.MOUSE_FILTER_IGNORE
	row.add_theme_constant_override("separation", 10)
	pad.add_child(row)

	var ic: MenuIconScript = MenuIconScript.new()
	ic.icon_name = icon_id
	ic.custom_minimum_size = Vector2(16, 16)
	ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	if is_primary:
		ic.icon_color = Color(1.0, 1.0, 1.0, 0.98)
	elif is_danger:
		ic.icon_color = Color(0.96, 0.56, 0.62, 0.92)
	else:
		ic.icon_color = Color(0.45, 0.80, 0.98, 0.95)
	row.add_child(ic)

	var lbl := Label.new()
	lbl.text = label_text
	lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
	lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	lbl.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	lbl.add_theme_font_override("font", _font_bold if is_primary else _font_medium)
	lbl.add_theme_font_size_override("font_size", 15 if is_primary else 13)
	lbl.add_theme_color_override("font_color", Color(0.98, 0.99, 1.0, 1.0) if is_primary else Color(0.89, 0.93, 0.98, 1.0))
	row.add_child(lbl)

	if show_chevron:
		var ch: MenuIconScript = MenuIconScript.new()
		ch.icon_name = "chevron"
		ch.custom_minimum_size = Vector2(12, 12)
		ch.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		ch.icon_color = Color(1.0, 1.0, 1.0, 0.72) if is_primary else Color(0.58, 0.68, 0.80, 0.70)
		row.add_child(ch)

	btn.pressed.connect(func() -> void:
		if openttd == null:
			return
		if action_name == "new_game" and Input.is_key_pressed(KEY_CTRL):
			openttd.trigger_main_menu_action("quick_new_game")
		elif action_name == "new_game":
			new_game_requested.emit()
		else:
			openttd.trigger_main_menu_action(action_name)
	)
	return btn

func _apply_menu_button_styles(btn: Button, is_primary: bool, is_danger: bool) -> void:
	var make_sb := func(bg: Color, border: Color) -> StyleBoxFlat:
		var sb := StyleBoxFlat.new()
		sb.bg_color = bg
		sb.border_width_left = 1
		sb.border_width_top = 1
		sb.border_width_right = 1
		sb.border_width_bottom = 1
		sb.border_color = border
		sb.corner_radius_top_left = 10
		sb.corner_radius_top_right = 10
		sb.corner_radius_bottom_right = 10
		sb.corner_radius_bottom_left = 10
		return sb

	if is_primary:
		btn.add_theme_stylebox_override("normal", make_sb.call(Color(0.055, 0.56, 0.86, 0.95), Color(0.38, 0.84, 1.0, 0.55)))
		btn.add_theme_stylebox_override("hover", make_sb.call(Color(0.10, 0.64, 0.94, 1.0), Color(0.56, 0.90, 1.0, 0.80)))
		btn.add_theme_stylebox_override("pressed", make_sb.call(Color(0.03, 0.45, 0.72, 1.0), Color(0.32, 0.78, 0.96, 0.65)))
		btn.add_theme_stylebox_override("focus", make_sb.call(Color(0.08, 0.60, 0.90, 0.98), Color(0.65, 0.92, 1.0, 0.90)))
	elif is_danger:
		btn.add_theme_stylebox_override("normal", make_sb.call(Color(0.11, 0.15, 0.22, 0.72), Color(0.65, 0.76, 0.90, 0.12)))
		btn.add_theme_stylebox_override("hover", make_sb.call(Color(0.65, 0.14, 0.24, 0.48), Color(0.95, 0.42, 0.52, 0.55)))
		btn.add_theme_stylebox_override("pressed", make_sb.call(Color(0.52, 0.10, 0.18, 0.65), Color(0.95, 0.42, 0.52, 0.70)))
		btn.add_theme_stylebox_override("focus", make_sb.call(Color(0.14, 0.18, 0.26, 0.85), Color(0.88, 0.46, 0.54, 0.75)))
	else:
		btn.add_theme_stylebox_override("normal", make_sb.call(Color(0.11, 0.16, 0.24, 0.76), Color(0.68, 0.80, 0.96, 0.13)))
		btn.add_theme_stylebox_override("hover", make_sb.call(Color(0.16, 0.23, 0.34, 0.92), Color(0.45, 0.78, 0.98, 0.45)))
		btn.add_theme_stylebox_override("pressed", make_sb.call(Color(0.09, 0.14, 0.21, 0.95), Color(0.45, 0.78, 0.98, 0.60)))
		btn.add_theme_stylebox_override("focus", make_sb.call(Color(0.14, 0.20, 0.30, 0.90), Color(0.48, 0.82, 1.0, 0.78)))

func _apply_chip_button_style(btn: Button) -> void:
	var make_sb := func(bg: Color, border: Color) -> StyleBoxFlat:
		var sb := StyleBoxFlat.new()
		sb.bg_color = bg
		sb.border_width_left = 1
		sb.border_width_top = 1
		sb.border_width_right = 1
		sb.border_width_bottom = 1
		sb.border_color = border
		sb.corner_radius_top_left = 12
		sb.corner_radius_top_right = 12
		sb.corner_radius_bottom_right = 12
		sb.corner_radius_bottom_left = 12
		sb.content_margin_left = 9
		sb.content_margin_right = 9
		sb.content_margin_top = 3
		sb.content_margin_bottom = 3
		return sb
	btn.add_theme_stylebox_override("normal", make_sb.call(Color(0.08, 0.42, 0.68, 0.42), Color(0.36, 0.78, 0.98, 0.45)))
	btn.add_theme_stylebox_override("hover", make_sb.call(Color(0.12, 0.52, 0.82, 0.65), Color(0.52, 0.86, 1.0, 0.75)))
	btn.add_theme_stylebox_override("pressed", make_sb.call(Color(0.06, 0.35, 0.58, 0.80), Color(0.36, 0.78, 0.98, 0.60)))
	btn.add_theme_color_override("font_color", Color(0.86, 0.95, 1.0, 1.0))

func _process(_delta: float) -> void:
	_sync_menu_visibility(false)

func _sync_menu_visibility(force: bool) -> void:
	if openttd == null or not openttd.is_running():
		visible = false
		return

	var st: Dictionary = openttd.get_menu_state()
	var in_menu := bool(st.get("in_title_menu", false))
	var modern_enabled := bool(st.get("modern_menu_enabled", true))
	var show_menu := bool(st.get("show_modern_menu", false)) and not _suppressed
	var show_back := in_menu and modern_enabled and bool(st.get("has_modal_window", false)) and not _suppressed

	visible = in_menu and modern_enabled
	if force or show_menu != _last_show_menu or show_back != _last_show_back:
		_last_show_menu = show_menu
		_last_show_back = show_back
		scrim.visible = show_menu
		menu_card.visible = show_menu
		bottom_pill.visible = show_menu
		back_to_menu_pill.visible = show_back
		if show_menu and menu_card_glass != null:
			_update_glass_size(menu_card_glass, menu_card.size)
		if show_menu and bottom_pill_glass != null:
			_update_glass_size(bottom_pill_glass, bottom_pill.size)
		if show_back and back_pill_glass != null:
			_update_glass_size(back_pill_glass, back_to_menu_pill.size)

	if show_menu:
		var ver := String(st.get("version", ""))
		if ver != _last_version:
			_last_version = ver
			if ver.is_empty() or ver.contains("-master-") or ver.length() > 14:
				version_label.text = "Drag map to explore · OpenTTD 17.0"
			else:
				version_label.text = "Drag map to explore · OpenTTD %s" % ver
		if view_mode_btn != null:
			view_mode_btn.text = "3D" if openttd.is_render_3d_mode() else "2D"
		if mp_status_dot != null:
			var net_ok := bool(st.get("network_available", false))
			mp_status_dot.add_theme_stylebox_override("panel", _mp_dot_online_sb if net_ok else _mp_dot_offline_sb)
