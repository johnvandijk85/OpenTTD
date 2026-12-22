extends Control

signal metro_button_pressed

const MenuIconScript = preload("res://scripts/menu_icon.gd")

# Normal Toolbar Widget IDs (mirrors src/widgets/toolbar_widget.h)
const WID_TN_PAUSE := 0
const WID_TN_FAST_FORWARD := 1
const WID_TN_SETTINGS := 2
const WID_TN_SAVE := 3
const WID_TN_SMALL_MAP := 4
const WID_TN_TOWNS := 5
const WID_TN_SUBSIDIES := 6
const WID_TN_STATIONS := 7
const WID_TN_FINANCES := 8
const WID_TN_COMPANIES := 9
const WID_TN_STORY := 10
const WID_TN_GOAL := 11
const WID_TN_GRAPHS := 12
const WID_TN_LEAGUE := 13
const WID_TN_INDUSTRIES := 14
const WID_TN_TRAINS := 15
const WID_TN_ROADVEHS := 16
const WID_TN_SHIPS := 17
const WID_TN_AIRCRAFT := 18
const WID_TN_ZOOM_IN := 19
const WID_TN_ZOOM_OUT := 20
const WID_TN_RAILS := 21
const WID_TN_ROADS := 22
const WID_TN_TRAMS := 23
const WID_TN_METRO := 100
const WID_TN_WATER := 24
const WID_TN_AIR := 25
const WID_TN_LANDSCAPE := 26
const WID_TN_MUSIC_SOUND := 27
const WID_TN_MESSAGES := 28
const WID_TN_HELP := 29

# Editor Toolbar Widget IDs
const WID_TE_PAUSE := 0
const WID_TE_FAST_FORWARD := 1
const WID_TE_SETTINGS := 2
const WID_TE_SAVE := 3
const WID_TE_DATE_BACKWARD := 6
const WID_TE_DATE_FORWARD := 7
const WID_TE_SMALL_MAP := 8
const WID_TE_ZOOM_IN := 9
const WID_TE_ZOOM_OUT := 10
const WID_TE_LAND_GENERATE := 11
const WID_TE_TOWN_GENERATE := 12
const WID_TE_INDUSTRY := 13
const WID_TE_ROADS := 14
const WID_TE_TRAMS := 15
const WID_TE_WATER := 16
const WID_TE_TREES := 17
const WID_TE_SIGNS := 18
const WID_TE_MUSIC_SOUND := 20
const WID_TE_HELP := 21

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var toolbar_panel: PanelContainer = null
var toolbar_glass: ColorRect = null
var toolbar_pad: MarginContainer = null
var toolbar_row: HBoxContainer = null

var dropdown_panel: PanelContainer = null
var dropdown_glass: ColorRect = null
var dropdown_scroll: ScrollContainer = null
var dropdown_vbox: VBoxContainer = null

var status_pill: PanelContainer = null
var status_glass: ColorRect = null
var status_date_lbl: Label = null
var status_center_btn: Button = null
var status_center_lbl: Label = null
var status_money_btn: Button = null
var status_money_lbl: Label = null
var status_div2: ColorRect = null

var _normal_buttons: Dictionary = {} # int -> Button
var _editor_buttons: Dictionary = {} # int -> Button
var _normal_dividers: Array[ColorRect] = []
var _editor_dividers: Array[ColorRect] = []
var _editor_date_pill: PanelContainer = null
var _editor_date_lbl: Label = null

var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

var _sb_norm: StyleBoxFlat = null
var _sb_hov: StyleBoxFlat = null
var _sb_prs: StyleBoxFlat = null
var _sb_dis: StyleBoxFlat = null
var _sb_active_amber: StyleBoxFlat = null
var _sb_active_sky: StyleBoxFlat = null
var _sb_open_dd: StyleBoxFlat = null
var _sb_chip_norm: StyleBoxFlat = null
var _sb_chip_hov: StyleBoxFlat = null
var _sb_dd_item_norm: StyleBoxFlat = null
var _sb_dd_item_hov: StyleBoxFlat = null
var _sb_dd_item_sel: StyleBoxFlat = null
var _sb_dd_item_dis: StyleBoxFlat = null

var _built_editor_mode: int = -1
var _last_dd_sig: String = ""
var _last_dd_widget: int = -1
var _last_layout_sig: String = ""
var _metro_panel_open: bool = false

func set_metro_active(active: bool) -> void:
	_metro_panel_open = active

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_register_overlays()

func _register_overlays() -> void:
	if openttd == null:
		return
	if toolbar_panel != null:
		openttd.add_ui_overlay_control(toolbar_panel)
	if dropdown_panel != null:
		openttd.add_ui_overlay_control(dropdown_panel)
	if status_pill != null:
		openttd.add_ui_overlay_control(status_pill)

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	visible = false

	_init_fonts_and_styles()
	_build_toolbar_panel()
	_build_dropdown_panel()
	_build_status_pill()
	_register_overlays()

func _make_sb(bg: Color, border: Color, radius: float, ml: float = 0.0, mt: float = 0.0, mr: float = 0.0, mb: float = 0.0) -> StyleBoxFlat:
	var sb := StyleBoxFlat.new()
	sb.bg_color = bg
	sb.border_width_left = 1
	sb.border_width_top = 1
	sb.border_width_right = 1
	sb.border_width_bottom = 1
	sb.border_color = border
	sb.set_corner_radius_all(int(radius))
	if ml != 0.0 or mt != 0.0 or mr != 0.0 or mb != 0.0:
		sb.content_margin_left = ml
		sb.content_margin_top = mt
		sb.content_margin_right = mr
		sb.content_margin_bottom = mb
	return sb

func _init_fonts_and_styles() -> void:
	var families := PackedStringArray(["SF Pro Display", "SF Pro Text", "Inter", "Helvetica Neue", "Arial", "DejaVu Sans"])
	_font_medium = SystemFont.new()
	_font_medium.font_names = families
	_font_medium.font_weight = 500
	_font_medium.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_font_bold = SystemFont.new()
	_font_bold.font_names = families
	_font_bold.font_weight = 700
	_font_bold.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_sb_norm = _make_sb(Color(0.11, 0.16, 0.24, 0.72), Color(0.68, 0.80, 0.96, 0.12), 6)
	_sb_hov = _make_sb(Color(0.18, 0.26, 0.38, 0.94), Color(0.45, 0.78, 0.98, 0.55), 6)
	_sb_prs = _make_sb(Color(0.08, 0.13, 0.20, 0.96), Color(0.45, 0.78, 0.98, 0.70), 6)
	_sb_dis = _make_sb(Color(0.07, 0.10, 0.15, 0.35), Color(0.50, 0.60, 0.72, 0.06), 6)

	_sb_active_amber = _make_sb(Color(0.80, 0.48, 0.08, 0.88), Color(0.98, 0.75, 0.28, 0.82), 6)
	_sb_active_sky = _make_sb(Color(0.06, 0.52, 0.84, 0.90), Color(0.42, 0.84, 1.0, 0.82), 6)
	_sb_open_dd = _make_sb(Color(0.10, 0.42, 0.70, 0.92), Color(0.45, 0.84, 1.0, 0.85), 6)

	_sb_chip_norm = _make_sb(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 7, 8, 2, 8, 2)
	_sb_chip_hov = _make_sb(Color(0.18, 0.26, 0.38, 0.82), Color(0.45, 0.78, 0.98, 0.42), 7, 8, 2, 8, 2)

	_sb_dd_item_norm = _make_sb(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 9)
	_sb_dd_item_hov = _make_sb(Color(0.14, 0.32, 0.52, 0.82), Color(0.42, 0.78, 0.98, 0.48), 9)
	_sb_dd_item_sel = _make_sb(Color(0.08, 0.46, 0.74, 0.78), Color(0.45, 0.84, 1.0, 0.65), 9)
	_sb_dd_item_dis = _make_sb(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 9)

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
		mat.set_shader_parameter("blur_radius", 2.6)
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

func _build_toolbar_panel() -> void:
	toolbar_panel = PanelContainer.new()
	toolbar_panel.name = "ToolbarPanel"
	toolbar_panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	toolbar_panel.anchor_left = 0.0
	toolbar_panel.anchor_right = 0.0
	toolbar_panel.anchor_top = 0.0
	toolbar_panel.anchor_bottom = 0.0
	toolbar_panel.position = Vector2(12.0, 8.0)
	toolbar_panel.grow_horizontal = Control.GROW_DIRECTION_END
	toolbar_panel.grow_vertical = Control.GROW_DIRECTION_END

	var panel_sb := StyleBoxFlat.new()
	panel_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	panel_sb.set_corner_radius_all(10)
	panel_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.48)
	panel_sb.shadow_size = 14
	panel_sb.shadow_offset = Vector2(0.0, 4.0)
	toolbar_panel.add_theme_stylebox_override("panel", panel_sb)
	add_child(toolbar_panel)

	toolbar_glass = _create_glass_rect("ToolbarGlass", 10.0, Color(0.055, 0.085, 0.135, 0.86), Color(0.70, 0.84, 1.0, 0.22))
	toolbar_panel.add_child(toolbar_glass)
	toolbar_panel.resized.connect(_center_toolbar_panel)
	toolbar_panel.minimum_size_changed.connect(_center_toolbar_panel)

	toolbar_pad = MarginContainer.new()
	toolbar_pad.name = "Pad"
	toolbar_pad.add_theme_constant_override("margin_left", 6)
	toolbar_pad.add_theme_constant_override("margin_right", 6)
	toolbar_pad.add_theme_constant_override("margin_top", 4)
	toolbar_pad.add_theme_constant_override("margin_bottom", 4)
	toolbar_panel.add_child(toolbar_pad)

	toolbar_row = HBoxContainer.new()
	toolbar_row.name = "Row"
	toolbar_row.alignment = BoxContainer.ALIGNMENT_CENTER
	toolbar_row.add_theme_constant_override("separation", 2)
	toolbar_pad.add_child(toolbar_row)

	var silver := Color(0.88, 0.93, 0.99, 0.96)
	var sky := Color(0.45, 0.82, 0.99, 0.96)
	var emerald := Color(0.38, 0.90, 0.66, 0.96)
	var amber := Color(0.98, 0.78, 0.36, 0.96)

	# Normal toolbar layout — Single row: Speed | System | World | Management | Fleet | Construction | Utilities
	_add_tb_btn(false, toolbar_row, WID_TN_PAUSE, "pause", "Pause / Unpause (F1)", amber)
	_add_tb_btn(false, toolbar_row, WID_TN_FAST_FORWARD, "fast_forward", "Fast Forward", sky)
	_add_tb_divider(false, toolbar_row)
	_add_tb_btn(false, toolbar_row, WID_TN_SETTINGS, "options", "Options & Display (F2)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_SAVE, "save", "Save / Load / Exit to Menu (F3)", silver)
	_add_tb_divider(false, toolbar_row)
	_add_tb_btn(false, toolbar_row, WID_TN_SMALL_MAP, "map", "Map & Extra Viewports (F4)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_TOWNS, "towns", "Towns Directory (F5)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_SUBSIDIES, "subsidies", "Subsidies (F6)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_INDUSTRIES, "industries", "Industries (Ctrl+F)", silver)
	_add_tb_divider(false, toolbar_row)
	_add_tb_btn(false, toolbar_row, WID_TN_STATIONS, "stations", "Stations (F7)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_FINANCES, "finances", "Company Finances (F8)", amber)
	_add_tb_btn(false, toolbar_row, WID_TN_COMPANIES, "companies", "Companies (F9)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_STORY, "story", "Story Book", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_GOAL, "goals", "Company Goals", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_GRAPHS, "graphs", "Graphs (F10)", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_LEAGUE, "league", "Company League Table (F11)", silver)
	_add_tb_divider(false, toolbar_row)
	_add_tb_btn(false, toolbar_row, WID_TN_TRAINS, "train", "Trains", sky)
	_add_tb_btn(false, toolbar_row, WID_TN_ROADVEHS, "road_veh", "Road Vehicles", sky)
	_add_tb_btn(false, toolbar_row, WID_TN_SHIPS, "ship", "Ships", sky)
	_add_tb_btn(false, toolbar_row, WID_TN_AIRCRAFT, "aircraft", "Aircraft", sky)
	_add_tb_divider(false, toolbar_row)
	_add_tb_btn(false, toolbar_row, WID_TN_RAILS, "build_rail", "Build Railway", emerald)
	_add_tb_btn(false, toolbar_row, WID_TN_ROADS, "build_road", "Build Road", emerald)
	_add_tb_btn(false, toolbar_row, WID_TN_TRAMS, "build_tram", "Build Tramway", emerald)
	_add_tb_btn(false, toolbar_row, WID_TN_METRO, "build_metro", "Underground Metro Builder (U)", Color(0.28, 0.90, 0.98, 1.0))
	_add_tb_btn(false, toolbar_row, WID_TN_WATER, "build_water", "Build Waterways & Docks", emerald)
	_add_tb_btn(false, toolbar_row, WID_TN_AIR, "build_air", "Build Airports", emerald)
	_add_tb_btn(false, toolbar_row, WID_TN_LANDSCAPE, "landscape", "Landscaping", emerald)
	_add_tb_divider(false, toolbar_row)
	_add_tb_btn(false, toolbar_row, WID_TN_ZOOM_IN, "zoom_in", "Zoom In", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_ZOOM_OUT, "zoom_out", "Zoom Out", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_MUSIC_SOUND, "music", "Sound & Music", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_MESSAGES, "news", "Messages & News History", silver)
	_add_tb_btn(false, toolbar_row, WID_TN_HELP, "help", "Help & Land Info", silver)

	# Scenario editor toolbar layout — Single row: Speed | System | Date | World Building | Utilities
	_add_tb_btn(true, toolbar_row, WID_TE_PAUSE, "pause", "Pause", amber)
	_add_tb_btn(true, toolbar_row, WID_TE_FAST_FORWARD, "fast_forward", "Fast Forward", sky)
	_add_tb_divider(true, toolbar_row)
	_add_tb_btn(true, toolbar_row, WID_TE_SETTINGS, "options", "Options", silver)
	_add_tb_btn(true, toolbar_row, WID_TE_SAVE, "save", "Save / Load / Menu", silver)
	_add_tb_divider(true, toolbar_row)
	_add_tb_btn(true, toolbar_row, WID_TE_DATE_BACKWARD, "minus", "Earlier Starting Year", silver)

	_editor_date_pill = PanelContainer.new()
	_editor_date_pill.add_theme_stylebox_override("panel", _make_sb(Color(0.10, 0.14, 0.22, 0.78), Color(0.68, 0.80, 0.96, 0.16), 6, 8, 0, 8, 0))
	toolbar_row.add_child(_editor_date_pill)
	_editor_date_lbl = Label.new()
	_editor_date_lbl.text = "1st Jan 1950"
	_editor_date_lbl.add_theme_font_override("font", _font_medium)
	_editor_date_lbl.add_theme_font_size_override("font_size", 11)
	_editor_date_lbl.add_theme_color_override("font_color", Color(0.92, 0.95, 0.99, 1.0))
	_editor_date_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_editor_date_pill.add_child(_editor_date_lbl)

	_add_tb_btn(true, toolbar_row, WID_TE_DATE_FORWARD, "plus", "Later Starting Year", silver)
	_add_tb_divider(true, toolbar_row)
	_add_tb_btn(true, toolbar_row, WID_TE_SMALL_MAP, "map", "Map & Extra Viewports", silver)
	_add_tb_btn(true, toolbar_row, WID_TE_LAND_GENERATE, "landscape", "Landscape Generation", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_TOWN_GENERATE, "towns", "Town Generation", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_INDUSTRY, "industries", "Industry Generation", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_ROADS, "build_road", "Build Road", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_TRAMS, "build_tram", "Build Tramway", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_WATER, "build_water", "Build Waterways", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_TREES, "trees", "Plant Trees", emerald)
	_add_tb_btn(true, toolbar_row, WID_TE_SIGNS, "sign", "Place Sign", silver)
	_add_tb_divider(true, toolbar_row)
	_add_tb_btn(true, toolbar_row, WID_TE_ZOOM_IN, "zoom_in", "Zoom In", silver)
	_add_tb_btn(true, toolbar_row, WID_TE_ZOOM_OUT, "zoom_out", "Zoom Out", silver)
	_add_tb_btn(true, toolbar_row, WID_TE_MUSIC_SOUND, "music", "Sound & Music", silver)
	_add_tb_btn(true, toolbar_row, WID_TE_HELP, "help", "Help & Land Info", silver)

func _add_tb_divider(is_editor: bool, target_row: HBoxContainer) -> void:
	var d := ColorRect.new()
	d.custom_minimum_size = Vector2(1.0, 16.0)
	d.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	d.mouse_filter = Control.MOUSE_FILTER_IGNORE
	d.color = Color(0.72, 0.84, 1.0, 0.16)
	target_row.add_child(d)
	if is_editor:
		_editor_dividers.append(d)
	else:
		_normal_dividers.append(d)

func _add_tb_btn(is_editor: bool, target_row: HBoxContainer, widget_id: int, icon_id: String, tip: String, icon_col: Color) -> void:
	var btn := Button.new()
	btn.name = ("EdBtn_%d" if is_editor else "TbBtn_%d") % widget_id
	btn.custom_minimum_size = Vector2(24.0, 26.0)
	btn.focus_mode = Control.FOCUS_NONE
	btn.tooltip_text = tip
	btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	btn.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	btn.add_theme_stylebox_override("normal", _sb_norm)
	btn.add_theme_stylebox_override("hover", _sb_hov)
	btn.add_theme_stylebox_override("pressed", _sb_prs)
	btn.add_theme_stylebox_override("disabled", _sb_dis)

	var ic: MenuIconScript = MenuIconScript.new()
	ic.name = "Icon"
	ic.icon_name = icon_id
	ic.icon_color = icon_col
	ic.set_anchors_preset(Control.PRESET_CENTER)
	ic.custom_minimum_size = Vector2(14, 14)
	ic.offset_left = -7.0
	ic.offset_top = -7.0
	ic.offset_right = 7.0
	ic.offset_bottom = 7.0
	btn.add_child(ic)

	btn.pressed.connect(func() -> void:
		if btn.disabled:
			return
		if not is_editor and widget_id == WID_TN_METRO:
			metro_button_pressed.emit()
			return
		if openttd == null:
			return
		openttd.trigger_toolbar_button(widget_id)
	)
	target_row.add_child(btn)
	if is_editor:
		_editor_buttons[widget_id] = btn
	else:
		_normal_buttons[widget_id] = btn

func _build_dropdown_panel() -> void:
	dropdown_panel = PanelContainer.new()
	dropdown_panel.name = "ToolbarDropdown"
	dropdown_panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	dropdown_panel.visible = false
	dropdown_panel.custom_minimum_size = Vector2(260.0, 48.0)

	var dd_sb := StyleBoxFlat.new()
	dd_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	dd_sb.set_corner_radius_all(14)
	dd_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.55)
	dd_sb.shadow_size = 22
	dd_sb.shadow_offset = Vector2(0.0, 8.0)
	dropdown_panel.add_theme_stylebox_override("panel", dd_sb)
	add_child(dropdown_panel)

	dropdown_glass = _create_glass_rect("DropdownGlass", 14.0, Color(0.05, 0.08, 0.13, 0.92), Color(0.70, 0.84, 1.0, 0.24))
	dropdown_panel.add_child(dropdown_glass)
	dropdown_panel.resized.connect(func() -> void:
		_update_glass_size(dropdown_glass, dropdown_panel.size)
	)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 6)
	pad.add_theme_constant_override("margin_right", 6)
	pad.add_theme_constant_override("margin_top", 6)
	pad.add_theme_constant_override("margin_bottom", 6)
	dropdown_panel.add_child(pad)

	dropdown_scroll = ScrollContainer.new()
	dropdown_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	dropdown_scroll.vertical_scroll_mode = ScrollContainer.SCROLL_MODE_AUTO
	pad.add_child(dropdown_scroll)

	dropdown_vbox = VBoxContainer.new()
	dropdown_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	dropdown_vbox.add_theme_constant_override("separation", 2)
	dropdown_scroll.add_child(dropdown_vbox)

func _build_status_pill() -> void:
	status_pill = PanelContainer.new()
	status_pill.name = "StatusPill"
	status_pill.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	status_pill.anchor_left = 0.0
	status_pill.anchor_right = 0.0
	status_pill.anchor_top = 1.0
	status_pill.anchor_bottom = 1.0
	status_pill.offset_left = 14.0
	status_pill.offset_top = -56.0
	status_pill.offset_right = 470.0
	status_pill.offset_bottom = -14.0
	status_pill.grow_vertical = Control.GROW_DIRECTION_BEGIN

	var sb := StyleBoxFlat.new()
	sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	sb.set_corner_radius_all(12)
	sb.shadow_color = Color(0.0, 0.02, 0.06, 0.42)
	sb.shadow_size = 14
	sb.shadow_offset = Vector2(0.0, 4.0)
	status_pill.add_theme_stylebox_override("panel", sb)
	add_child(status_pill)

	status_glass = _create_glass_rect("StatusGlass", 12.0, Color(0.055, 0.085, 0.135, 0.86), Color(0.70, 0.84, 1.0, 0.22))
	status_pill.add_child(status_glass)
	status_pill.resized.connect(func() -> void:
		_update_glass_size(status_glass, status_pill.size)
	)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 12)
	pad.add_theme_constant_override("margin_right", 10)
	pad.add_theme_constant_override("margin_top", 5)
	pad.add_theme_constant_override("margin_bottom", 5)
	status_pill.add_child(pad)

	var row := HBoxContainer.new()
	row.add_theme_constant_override("separation", 8)
	pad.add_child(row)

	var cal: MenuIconScript = MenuIconScript.new()
	cal.icon_name = "calendar"
	cal.icon_color = Color(0.45, 0.82, 0.99, 0.95)
	cal.custom_minimum_size = Vector2(16, 16)
	cal.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	row.add_child(cal)

	status_date_lbl = Label.new()
	status_date_lbl.text = "1st Jan 1950"
	status_date_lbl.add_theme_font_override("font", _font_medium)
	status_date_lbl.add_theme_font_size_override("font_size", 14)
	status_date_lbl.add_theme_color_override("font_color", Color(0.92, 0.95, 0.99, 1.0))
	row.add_child(status_date_lbl)

	var div1 := ColorRect.new()
	div1.custom_minimum_size = Vector2(1.0, 16.0)
	div1.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	div1.mouse_filter = Control.MOUSE_FILTER_IGNORE
	div1.color = Color(0.72, 0.84, 1.0, 0.16)
	row.add_child(div1)

	status_center_btn = Button.new()
	status_center_btn.focus_mode = Control.FOCUS_NONE
	status_center_btn.tooltip_text = "Show Last News Message"
	status_center_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	status_center_btn.add_theme_stylebox_override("normal", _sb_chip_norm)
	status_center_btn.add_theme_stylebox_override("hover", _sb_chip_hov)
	status_center_btn.add_theme_stylebox_override("pressed", _sb_chip_hov)
	status_center_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.trigger_status_action(0)
	)
	row.add_child(status_center_btn)

	status_center_lbl = Label.new()
	status_center_lbl.text = "-- Unnamed --"
	status_center_lbl.add_theme_font_override("font", _font_medium)
	status_center_lbl.add_theme_font_size_override("font_size", 14)
	status_center_lbl.add_theme_color_override("font_color", Color(0.76, 0.84, 0.94, 1.0))
	status_center_lbl.clip_text = true
	status_center_lbl.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	status_center_lbl.custom_minimum_size = Vector2(210.0, 0.0)
	status_center_btn.add_child(status_center_lbl)
	status_center_btn.custom_minimum_size = Vector2(236.0, 30.0)
	status_center_lbl.set_anchors_preset(Control.PRESET_FULL_RECT)
	status_center_lbl.offset_left = 10.0
	status_center_lbl.offset_right = -10.0
	status_center_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	status_center_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER

	status_div2 = ColorRect.new()
	status_div2.custom_minimum_size = Vector2(1.0, 16.0)
	status_div2.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	status_div2.mouse_filter = Control.MOUSE_FILTER_IGNORE
	status_div2.color = Color(0.72, 0.84, 1.0, 0.16)
	row.add_child(status_div2)

	status_money_btn = Button.new()
	status_money_btn.focus_mode = Control.FOCUS_NONE
	status_money_btn.tooltip_text = "Company Finances"
	status_money_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	status_money_btn.add_theme_stylebox_override("normal", _sb_chip_norm)
	status_money_btn.add_theme_stylebox_override("hover", _sb_chip_hov)
	status_money_btn.add_theme_stylebox_override("pressed", _sb_chip_hov)
	status_money_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.trigger_status_action(1)
	)
	row.add_child(status_money_btn)

	status_money_lbl = Label.new()
	status_money_lbl.text = "£100,000"
	status_money_lbl.add_theme_font_override("font", _font_bold)
	status_money_lbl.add_theme_font_size_override("font_size", 14)
	status_money_lbl.add_theme_color_override("font_color", Color(0.42, 0.92, 0.68, 1.0))
	status_money_lbl.set_anchors_preset(Control.PRESET_FULL_RECT)
	status_money_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	status_money_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	status_money_btn.add_child(status_money_lbl)
	status_money_btn.custom_minimum_size = Vector2(114.0, 30.0)

func _process(_delta: float) -> void:
	if openttd == null or not openttd.is_running() or not openttd.is_modern_menu_enabled():
		visible = false
		return

	var st: Dictionary = openttd.get_toolbar_state()
	if not bool(st.get("active", false)):
		visible = false
		dropdown_panel.visible = false
		return

	visible = true
	var is_editor := bool(st.get("is_editor", false))
	_sync_layout_mode(is_editor, st)
	_update_responsive_button_sizes(is_editor)
	_sync_button_states(is_editor, st)
	_sync_status_pill(is_editor, st)
	_sync_dropdown(is_editor, st)

func _center_toolbar_panel() -> void:
	if toolbar_panel == null:
		return
	var vp_w := get_viewport_rect().size.x
	if vp_w <= 10.0:
		return
	var min_sz := toolbar_panel.get_combined_minimum_size()
	toolbar_panel.size = min_sz
	toolbar_panel.position = Vector2(floor((vp_w - min_sz.x) * 0.5), 8.0)
	_update_glass_size(toolbar_glass, toolbar_panel.size)

func _update_responsive_button_sizes(is_editor: bool) -> void:
	var vp_w := get_viewport_rect().size.x
	if vp_w <= 10.0:
		return
	var map: Dictionary = _editor_buttons if is_editor else _normal_buttons
	var divs: Array[ColorRect] = _editor_dividers if is_editor else _normal_dividers

	var n_btns := 0
	for w_id: int in map:
		if (map[w_id] as Button).visible:
			n_btns += 1
	var n_divs := 0
	for d in divs:
		if d.visible:
			n_divs += 1

	var sig := "%d|%d|%d|%d" % [int(vp_w), 1 if is_editor else 0, n_btns, n_divs]
	if sig == _last_layout_sig:
		return
	_last_layout_sig = sig

	var sep := 2
	var pad_x := 6
	toolbar_row.add_theme_constant_override("separation", sep)
	toolbar_pad.add_theme_constant_override("margin_left", pad_x)
	toolbar_pad.add_theme_constant_override("margin_right", pad_x)

	var total_items := n_btns + n_divs + (1 if is_editor else 0)
	var overhead := float(pad_x * 2) + float(maxi(0, total_items - 1) * sep) + float(n_divs) * 1.0
	if is_editor:
		overhead += 96.0

	var avail_w := maxf(360.0, vp_w - 16.0)
	var btn_w := clampf(floor((avail_w - overhead) / float(maxi(1, n_btns))), 18.0, 24.0)
	var btn_h := clampf(round(btn_w * 1.08), 22.0, 26.0)
	var icon_s := clampf(round(btn_w * 0.58), 11.0, 14.0)
	var half_icon := icon_s * 0.5

	for w_id: int in map:
		var btn := map[w_id] as Button
		btn.custom_minimum_size = Vector2(btn_w, btn_h)
		var ic := btn.get_node_or_null("Icon") as Control
		if ic != null:
			ic.custom_minimum_size = Vector2(icon_s, icon_s)
			ic.offset_left = -half_icon
			ic.offset_top = -half_icon
			ic.offset_right = half_icon
			ic.offset_bottom = half_icon

	var div_h := clampf(round(btn_h * 0.62), 14.0, 16.0)
	for d in divs:
		d.custom_minimum_size = Vector2(1.0, div_h)
	if _editor_date_pill != null:
		_editor_date_pill.custom_minimum_size = Vector2(96.0, btn_h)

	_center_toolbar_panel()

func _sync_layout_mode(is_editor: bool, st: Dictionary) -> void:
	var mode_int := 1 if is_editor else 0
	if _built_editor_mode != mode_int:
		_built_editor_mode = mode_int
		for w_id: int in _normal_buttons:
			(_normal_buttons[w_id] as Button).visible = not is_editor
		for d in _normal_dividers:
			d.visible = not is_editor
		for w_id: int in _editor_buttons:
			(_editor_buttons[w_id] as Button).visible = is_editor
		for d in _editor_dividers:
			d.visible = is_editor
		_editor_date_pill.visible = is_editor

	var has_trams := bool(st.get("has_trams", false))
	if not is_editor:
		(_normal_buttons[WID_TN_TRAMS] as Button).visible = has_trams
		(_normal_buttons[WID_TN_STORY] as Button).visible = not bool(st.get("story_empty", true))
		(_normal_buttons[WID_TN_GOAL] as Button).visible = not bool(st.get("goals_empty", true))
	else:
		(_editor_buttons[WID_TE_TRAMS] as Button).visible = has_trams
		_editor_date_lbl.text = String(st.get("date_text", ""))

func _sync_button_states(is_editor: bool, st: Dictionary) -> void:
	var is_paused := bool(st.get("is_paused", false))
	var is_ff := bool(st.get("is_fast_forward", false))
	var pause_dis := bool(st.get("pause_disabled", false))
	var ff_dis := bool(st.get("ff_disabled", false))
	var dd_open := bool(st.get("dropdown_open", false))
	var dd_wid := int(st.get("dropdown_widget", -1))

	var map: Dictionary = _editor_buttons if is_editor else _normal_buttons
	for w_id: int in map:
		var btn := map[w_id] as Button
		btn.disabled = false
		var style_norm := _sb_norm
		if dd_open and dd_wid == w_id:
			style_norm = _sb_open_dd
		elif w_id == WID_TN_PAUSE and is_paused:
			style_norm = _sb_active_amber
		elif w_id == WID_TN_FAST_FORWARD and is_ff:
			style_norm = _sb_active_sky
		elif not is_editor and w_id == WID_TN_METRO and _metro_panel_open:
			style_norm = _sb_active_sky
		btn.add_theme_stylebox_override("normal", style_norm)

	if is_editor:
		(_editor_buttons[WID_TE_PAUSE] as Button).disabled = pause_dis
		(_editor_buttons[WID_TE_FAST_FORWARD] as Button).disabled = ff_dis
	else:
		(_normal_buttons[WID_TN_PAUSE] as Button).disabled = pause_dis
		(_normal_buttons[WID_TN_FAST_FORWARD] as Button).disabled = ff_dis
		var build_dis := bool(st.get("build_disabled", false))
		for bw in [WID_TN_RAILS, WID_TN_ROADS, WID_TN_TRAMS, WID_TN_METRO, WID_TN_WATER, WID_TN_AIR, WID_TN_LANDSCAPE]:
			(_normal_buttons[bw] as Button).disabled = build_dis
		var comp_empty := bool(st.get("companies_empty", false))
		for cw in [WID_TN_STATIONS, WID_TN_FINANCES, WID_TN_TRAINS, WID_TN_ROADVEHS, WID_TN_SHIPS, WID_TN_AIRCRAFT]:
			(_normal_buttons[cw] as Button).disabled = comp_empty

	_update_glass_size(toolbar_glass, toolbar_panel.size)

func _sync_status_pill(is_editor: bool, st: Dictionary) -> void:
	if is_editor:
		status_pill.visible = false
		return
	status_pill.visible = true
	status_date_lbl.text = String(st.get("date_text", ""))

	var is_paused := bool(st.get("is_paused", false))
	var has_news := bool(st.get("has_unread_news", false))
	var s_txt := String(st.get("status_text", ""))
	if s_txt.is_empty():
		s_txt = "OpenTTD 3D"
	status_center_lbl.text = s_txt
	if is_paused:
		status_center_lbl.add_theme_color_override("font_color", Color(0.99, 0.78, 0.34, 1.0))
	elif has_news:
		status_center_lbl.add_theme_color_override("font_color", Color(0.55, 0.86, 1.0, 1.0))
	else:
		status_center_lbl.add_theme_color_override("font_color", Color(0.80, 0.87, 0.96, 1.0))

	var m_txt := String(st.get("money_text", ""))
	status_money_lbl.text = m_txt
	if m_txt.begins_with("-"):
		status_money_lbl.add_theme_color_override("font_color", Color(0.98, 0.46, 0.50, 1.0))
	else:
		status_money_lbl.add_theme_color_override("font_color", Color(0.42, 0.92, 0.68, 1.0))
	_update_glass_size(status_glass, status_pill.size)

func _sync_dropdown(is_editor: bool, st: Dictionary) -> void:
	var dd_open := bool(st.get("dropdown_open", false))
	if not dd_open:
		dropdown_panel.visible = false
		_last_dd_sig = ""
		_last_dd_widget = -1
		return

	var dd_wid := int(st.get("dropdown_widget", -1))
	var dd_sel := int(st.get("dropdown_selected", 0))
	var items: Array = st.get("dropdown_items", [])
	if items.is_empty():
		dropdown_panel.visible = false
		return

	var sig := "%d|%d|" % [dd_wid, dd_sel]
	for it in items:
		var d := it as Dictionary
		sig += "%s:%d:%d:%d;" % [String(d.get("text", "")), int(d.get("result", 0)), int(d.get("check_state", -1)), 1 if bool(d.get("disabled", false)) else 0]

	if sig != _last_dd_sig or dd_wid != _last_dd_widget or not dropdown_panel.visible:
		_last_dd_sig = sig
		_last_dd_widget = dd_wid
		_rebuild_dropdown_items(items, dd_sel)

	dropdown_panel.visible = true
	_position_dropdown(is_editor, dd_wid)
	_update_glass_size(dropdown_glass, dropdown_panel.size)

func _rebuild_dropdown_items(items: Array, dd_sel: int) -> void:
	for child in dropdown_vbox.get_children():
		child.queue_free()

	var total_h := 0.0
	var max_w := 284.0
	var has_any_check := false
	for it in items:
		var d := it as Dictionary
		if int(d.get("check_state", -1)) >= 0:
			has_any_check = true
			break

	for it in items:
		var d := it as Dictionary
		if bool(d.get("is_divider", false)):
			var div := ColorRect.new()
			div.custom_minimum_size = Vector2(0.0, 1.0)
			div.mouse_filter = Control.MOUSE_FILTER_IGNORE
			div.color = Color(0.72, 0.84, 1.0, 0.14)
			var div_pad := MarginContainer.new()
			div_pad.add_theme_constant_override("margin_top", 3)
			div_pad.add_theme_constant_override("margin_bottom", 3)
			div_pad.add_theme_constant_override("margin_left", 6)
			div_pad.add_theme_constant_override("margin_right", 6)
			div_pad.add_child(div)
			dropdown_vbox.add_child(div_pad)
			total_h += 9.0
			continue

		var txt := String(d.get("text", ""))
		var res_val := int(d.get("result", 0))
		var chk := int(d.get("check_state", -1))
		var indent := int(d.get("indent", 0))
		var is_dis := bool(d.get("disabled", false))
		var is_shaded := bool(d.get("shaded", false))
		var is_sel := (not is_dis) and (chk < 0) and (res_val == dd_sel) and items.size() > 1

		var btn := Button.new()
		btn.custom_minimum_size = Vector2(0.0, 38.0)
		btn.focus_mode = Control.FOCUS_NONE
		btn.disabled = is_dis
		btn.mouse_default_cursor_shape = Control.CURSOR_ARROW if is_dis else Control.CURSOR_POINTING_HAND
		btn.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
		if is_dis:
			btn.add_theme_stylebox_override("disabled", _sb_dd_item_dis)
		elif is_sel:
			btn.add_theme_stylebox_override("normal", _sb_dd_item_sel)
			btn.add_theme_stylebox_override("hover", _sb_dd_item_hov)
			btn.add_theme_stylebox_override("pressed", _sb_dd_item_sel)
		else:
			btn.add_theme_stylebox_override("normal", _sb_dd_item_norm)
			btn.add_theme_stylebox_override("hover", _sb_dd_item_hov)
			btn.add_theme_stylebox_override("pressed", _sb_dd_item_sel)

		var row := HBoxContainer.new()
		row.set_anchors_preset(Control.PRESET_FULL_RECT)
		row.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_theme_constant_override("separation", 10)
		btn.add_child(row)

		var left_pad := 12.0 + float(indent) * 16.0
		var spacer_l := Control.new()
		spacer_l.custom_minimum_size = Vector2(left_pad, 0.0)
		spacer_l.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_child(spacer_l)

		if has_any_check:
			var chk_slot := Control.new()
			chk_slot.custom_minimum_size = Vector2(18.0, 18.0)
			chk_slot.size_flags_vertical = Control.SIZE_SHRINK_CENTER
			chk_slot.mouse_filter = Control.MOUSE_FILTER_IGNORE
			row.add_child(chk_slot)
			if chk == 1:
				var ic: MenuIconScript = MenuIconScript.new()
				ic.icon_name = "check"
				ic.icon_color = Color(0.42, 0.90, 0.68, 1.0)
				ic.custom_minimum_size = Vector2(18.0, 18.0)
				ic.set_anchors_preset(Control.PRESET_FULL_RECT)
				chk_slot.add_child(ic)

		var lbl := Label.new()
		lbl.text = txt
		lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
		lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		lbl.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		lbl.add_theme_font_override("font", _font_medium)
		lbl.add_theme_font_size_override("font_size", 16)
		if is_dis or is_shaded:
			lbl.add_theme_color_override("font_color", Color(0.50, 0.56, 0.64, 0.72))
		else:
			lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
		row.add_child(lbl)

		var est_w := left_pad + (28.0 if has_any_check else 0.0) + float(txt.length()) * 9.2 + 36.0
		max_w = maxf(max_w, minf(est_w, 480.0))
		total_h += 40.0

		btn.pressed.connect(func() -> void:
			if openttd != null and not is_dis:
				openttd.select_toolbar_dropdown(res_val)
		)
		dropdown_vbox.add_child(btn)

	var scroll_h := minf(total_h + 4.0, 560.0)
	dropdown_scroll.custom_minimum_size = Vector2(max_w, scroll_h)
	dropdown_panel.size = Vector2(max_w + 12.0, scroll_h + 12.0)

func _position_dropdown(is_editor: bool, dd_wid: int) -> void:
	var map: Dictionary = _editor_buttons if is_editor else _normal_buttons
	var anchor_btn := map.get(dd_wid, null) as Control
	var vp_size := get_viewport_rect().size
	var panel_w := dropdown_panel.size.x
	var panel_h := dropdown_panel.size.y

	var target_x := toolbar_panel.position.x
	var target_y := toolbar_panel.position.y + toolbar_panel.size.y + 8.0
	if anchor_btn != null and anchor_btn.visible:
		target_x = anchor_btn.global_position.x
	target_x = clampf(target_x, 10.0, maxf(10.0, vp_size.x - panel_w - 10.0))
	if target_y + panel_h > vp_size.y - 68.0:
		target_h_cap(vp_size.y - target_y - 68.0)
	dropdown_panel.position = Vector2(target_x, target_y)

func target_h_cap(max_h: float) -> void:
	var clamped_h := maxf(120.0, max_h)
	if dropdown_panel.size.y > clamped_h:
		dropdown_scroll.custom_minimum_size.y = clamped_h - 12.0
		dropdown_panel.size.y = clamped_h
