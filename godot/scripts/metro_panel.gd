extends Control

const MenuIconScript = preload("res://scripts/menu_icon.gd")

signal panel_visibility_changed(is_open: bool)
signal inspect_train_requested(train_id: int)

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var panel: PanelContainer = null
var glass: ColorRect = null

var lvl_l1_btn: Button = null
var lvl_l2_btn: Button = null
var lvl_all_btn: Button = null

var tab_build_btn: Button = null
var tab_lines_btn: Button = null
var build_page: VBoxContainer = null
var lines_page: VBoxContainer = null

var _tool_btns: Dictionary = {}
var _axis_btns: Dictionary = {}
var _len_btns: Dictionary = {}
var _dir_btns: Dictionary = {}
var _station_opts_row: HBoxContainer = null
var _dir_opts_row: HBoxContainer = null
var _hint_lbl: Label = null
var _feedback_panel: PanelContainer = null
var _feedback_lbl: Label = null

var _lines_vbox: VBoxContainer = null
var _catalog_vbox: VBoxContainer = null
var _selected_line_lbl: Label = null

var _active_tab: int = 0 # 0=Build, 1=Lines & Trains
var _tool_mode: int = 1
var _tool_axis: int = 0
var _tool_length: int = 2
var _tool_dir: int = 0
var _selected_line_id: int = 0
var _last_lines_sig: String = ""

var _font_regular: SystemFont = null
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

var _sb_norm: StyleBoxFlat = null
var _sb_hov: StyleBoxFlat = null
var _sb_active: StyleBoxFlat = null
var _sb_active_green: StyleBoxFlat = null
var _sb_danger: StyleBoxFlat = null
var _sb_card: StyleBoxFlat = null
var _sb_card_sel: StyleBoxFlat = null
var _sb_dis: StyleBoxFlat = null

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_register_overlays()
	if world_3d != null:
		if not world_3d.metro_feedback.is_connected(_on_metro_feedback):
			world_3d.metro_feedback.connect(_on_metro_feedback)
		if not world_3d.metro_changed.is_connected(_on_metro_changed):
			world_3d.metro_changed.connect(_on_metro_changed)
		if not world_3d.underground_view_changed.is_connected(_on_underground_view_changed):
			world_3d.underground_view_changed.connect(_on_underground_view_changed)
		if not world_3d.metro_depot_clicked.is_connected(open_depot_view):
			world_3d.metro_depot_clicked.connect(open_depot_view)
	_sync_all_ui()

func _register_overlays() -> void:
	if openttd != null and panel != null:
		openttd.add_ui_overlay_control(panel)

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	visible = false

	_init_styles()
	_build_ui()
	_register_overlays()

func _make_sb(bg: Color, border: Color, radius: int, ml: float = 0.0, mt: float = 0.0, mr: float = 0.0, mb: float = 0.0) -> StyleBoxFlat:
	var sb := StyleBoxFlat.new()
	sb.bg_color = bg
	sb.border_width_left = 1
	sb.border_width_top = 1
	sb.border_width_right = 1
	sb.border_width_bottom = 1
	sb.border_color = border
	sb.set_corner_radius_all(radius)
	if ml != 0.0 or mt != 0.0 or mr != 0.0 or mb != 0.0:
		sb.content_margin_left = ml
		sb.content_margin_top = mt
		sb.content_margin_right = mr
		sb.content_margin_bottom = mb
	return sb

func _init_styles() -> void:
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

	_sb_norm = _make_sb(Color(0.11, 0.16, 0.24, 0.78), Color(0.66, 0.80, 0.96, 0.18), 8, 9, 5, 9, 5)
	_sb_hov = _make_sb(Color(0.17, 0.25, 0.37, 0.94), Color(0.42, 0.80, 1.0, 0.55), 8, 9, 5, 9, 5)
	_sb_active = _make_sb(Color(0.06, 0.52, 0.76, 0.92), Color(0.38, 0.90, 1.0, 0.82), 8, 9, 5, 9, 5)
	_sb_active_green = _make_sb(Color(0.08, 0.54, 0.42, 0.92), Color(0.36, 0.94, 0.74, 0.78), 8, 9, 5, 9, 5)
	_sb_danger = _make_sb(Color(0.62, 0.16, 0.18, 0.88), Color(1.0, 0.42, 0.40, 0.78), 8, 9, 5, 9, 5)
	_sb_dis = _make_sb(Color(0.08, 0.11, 0.16, 0.42), Color(0.48, 0.58, 0.70, 0.10), 8, 9, 5, 9, 5)
	_sb_card = _make_sb(Color(0.08, 0.12, 0.19, 0.76), Color(0.65, 0.78, 0.95, 0.14), 10, 10, 8, 10, 8)
	_sb_card_sel = _make_sb(Color(0.10, 0.18, 0.29, 0.90), Color(0.36, 0.84, 1.0, 0.65), 10, 10, 8, 10, 8)

func _style_btn(btn: Button, sb_n: StyleBoxFlat, sb_h: StyleBoxFlat = null, font_sz: int = 12, bold: bool = false) -> void:
	btn.focus_mode = Control.FOCUS_NONE
	btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	btn.add_theme_font_override("font", _font_bold if bold else _font_medium)
	btn.add_theme_font_size_override("font_size", font_sz)
	btn.add_theme_color_override("font_color", Color(0.92, 0.96, 1.0, 1.0))
	btn.add_theme_color_override("font_hover_color", Color(1.0, 1.0, 1.0, 1.0))
	btn.add_theme_color_override("font_disabled_color", Color(0.50, 0.58, 0.68, 0.55))
	btn.add_theme_stylebox_override("normal", sb_n)
	btn.add_theme_stylebox_override("hover", sb_h if sb_h != null else _sb_hov)
	btn.add_theme_stylebox_override("pressed", _sb_active)
	btn.add_theme_stylebox_override("disabled", _sb_dis)

func _build_ui() -> void:
	panel = PanelContainer.new()
	panel.name = "MetroDrawer"
	panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	panel.anchor_left = 0.0
	panel.anchor_top = 0.0
	panel.anchor_right = 0.0
	panel.anchor_bottom = 0.0
	panel.position = Vector2(14.0, 52.0)
	panel.custom_minimum_size = Vector2(334.0, 120.0)

	var panel_sb := StyleBoxFlat.new()
	panel_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	panel_sb.set_corner_radius_all(14)
	panel_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.55)
	panel_sb.shadow_size = 20
	panel_sb.shadow_offset = Vector2(0.0, 6.0)
	panel.add_theme_stylebox_override("panel", panel_sb)
	add_child(panel)

	glass = ColorRect.new()
	glass.name = "MetroGlass"
	glass.set_anchors_preset(Control.PRESET_FULL_RECT)
	glass.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var sh: Shader = ResourceLoader.load("res://shaders/frosted_glass.gdshader")
	if sh != null:
		var mat := ShaderMaterial.new()
		mat.shader = sh
		mat.set_shader_parameter("corner_radius", 14.0)
		mat.set_shader_parameter("blur_radius", 2.8)
		mat.set_shader_parameter("tint_color", Color(0.05, 0.08, 0.13, 0.90))
		mat.set_shader_parameter("border_color", Color(0.45, 0.84, 1.0, 0.28))
		glass.material = mat
	else:
		glass.color = Color(0.05, 0.08, 0.13, 0.92)
	panel.add_child(glass)
	panel.resized.connect(func() -> void:
		var mat := glass.material as ShaderMaterial
		if mat != null:
			mat.set_shader_parameter("panel_size", panel.size)
	)

	var margin := MarginContainer.new()
	margin.add_theme_constant_override("margin_left", 12)
	margin.add_theme_constant_override("margin_right", 12)
	margin.add_theme_constant_override("margin_top", 10)
	margin.add_theme_constant_override("margin_bottom", 12)
	panel.add_child(margin)

	var root_vbox := VBoxContainer.new()
	root_vbox.add_theme_constant_override("separation", 8)
	margin.add_child(root_vbox)

	# Header Row
	var header := HBoxContainer.new()
	header.add_theme_constant_override("separation", 6)
	root_vbox.add_child(header)

	var ic: MenuIconScript = MenuIconScript.new()
	ic.icon_name = "build_metro"
	ic.icon_color = Color(0.32, 0.92, 1.0, 1.0)
	ic.custom_minimum_size = Vector2(18, 18)
	header.add_child(ic)

	var title_lbl := Label.new()
	title_lbl.text = "Underground Metro"
	title_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title_lbl.add_theme_font_override("font", _font_bold)
	title_lbl.add_theme_font_size_override("font_size", 15)
	title_lbl.add_theme_color_override("font_color", Color(0.95, 0.98, 1.0, 1.0))
	header.add_child(title_lbl)

	var close_btn := Button.new()
	close_btn.text = "×"
	close_btn.custom_minimum_size = Vector2(26, 24)
	_style_btn(close_btn, _sb_norm, _sb_danger, 14, true)
	close_btn.pressed.connect(close_panel)
	header.add_child(close_btn)

	# Depth Selector Bar
	var depth_bar := HBoxContainer.new()
	depth_bar.add_theme_constant_override("separation", 4)
	root_vbox.add_child(depth_bar)

	var depth_lbl := Label.new()
	depth_lbl.text = "Level:"
	depth_lbl.add_theme_font_override("font", _font_medium)
	depth_lbl.add_theme_font_size_override("font_size", 12)
	depth_lbl.add_theme_color_override("font_color", Color(0.72, 0.82, 0.94, 0.95))
	depth_bar.add_child(depth_lbl)

	lvl_l1_btn = Button.new()
	lvl_l1_btn.text = "L-1 Shallow"
	lvl_l1_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_style_btn(lvl_l1_btn, _sb_norm, _sb_hov, 11)
	lvl_l1_btn.pressed.connect(func() -> void: _set_level(0))
	depth_bar.add_child(lvl_l1_btn)

	lvl_l2_btn = Button.new()
	lvl_l2_btn.text = "L-2 Deep"
	lvl_l2_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_style_btn(lvl_l2_btn, _sb_norm, _sb_hov, 11)
	lvl_l2_btn.pressed.connect(func() -> void: _set_level(1))
	depth_bar.add_child(lvl_l2_btn)

	lvl_all_btn = Button.new()
	lvl_all_btn.text = "All"
	_style_btn(lvl_all_btn, _sb_norm, _sb_hov, 11)
	lvl_all_btn.pressed.connect(func() -> void: _set_level(-1))
	depth_bar.add_child(lvl_all_btn)

	# Tab Selector
	var tab_row := HBoxContainer.new()
	tab_row.add_theme_constant_override("separation", 6)
	root_vbox.add_child(tab_row)

	tab_build_btn = Button.new()
	tab_build_btn.text = "Build"
	tab_build_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_style_btn(tab_build_btn, _sb_active, _sb_hov, 12, true)
	tab_build_btn.pressed.connect(func() -> void: switch_tab(0))
	tab_row.add_child(tab_build_btn)

	tab_lines_btn = Button.new()
	tab_lines_btn.text = "Lines & Trains"
	tab_lines_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_style_btn(tab_lines_btn, _sb_norm, _sb_hov, 12, true)
	tab_lines_btn.pressed.connect(func() -> void: switch_tab(1))
	tab_row.add_child(tab_lines_btn)

	# Build Page
	build_page = VBoxContainer.new()
	build_page.add_theme_constant_override("separation", 6)
	root_vbox.add_child(build_page)

	var grid := GridContainer.new()
	grid.columns = 2
	grid.add_theme_constant_override("h_separation", 6)
	grid.add_theme_constant_override("v_separation", 6)
	build_page.add_child(grid)

	var tool_defs := [
		[1, "Tunnel (Drag)"],
		[2, "Station"],
		[3, "Ramp (L-1 ↔ L-2)"],
		[4, "Depot"],
		[5, "Demolish"],
		[0, "Clear Tool"],
	]
	for td in tool_defs:
		var m: int = td[0]
		var lbl: String = td[1]
		var b := Button.new()
		b.text = lbl
		b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		_style_btn(b, _sb_norm, _sb_hov, 12)
		b.pressed.connect(func() -> void: _select_tool(m))
		grid.add_child(b)
		_tool_btns[m] = b

	_station_opts_row = HBoxContainer.new()
	_station_opts_row.add_theme_constant_override("separation", 4)
	build_page.add_child(_station_opts_row)

	var ax_lbl := Label.new()
	ax_lbl.text = "Axis:"
	ax_lbl.add_theme_font_override("font", _font_medium)
	ax_lbl.add_theme_font_size_override("font_size", 11)
	ax_lbl.add_theme_color_override("font_color", Color(0.75, 0.84, 0.94, 0.95))
	_station_opts_row.add_child(ax_lbl)
	for ax in [0, 1]:
		var b := Button.new()
		b.text = "X" if ax == 0 else "Y"
		_style_btn(b, _sb_norm, _sb_hov, 11)
		b.pressed.connect(func() -> void:
			_tool_axis = ax
			_push_tool_to_world()
		)
		_station_opts_row.add_child(b)
		_axis_btns[ax] = b

	var len_lbl := Label.new()
	len_lbl.text = "  Len:"
	len_lbl.add_theme_font_override("font", _font_medium)
	len_lbl.add_theme_font_size_override("font_size", 11)
	len_lbl.add_theme_color_override("font_color", Color(0.75, 0.84, 0.94, 0.95))
	_station_opts_row.add_child(len_lbl)
	for ln in [1, 2, 3]:
		var b := Button.new()
		b.text = str(ln)
		_style_btn(b, _sb_norm, _sb_hov, 11)
		b.pressed.connect(func() -> void:
			_tool_length = ln
			_push_tool_to_world()
		)
		_station_opts_row.add_child(b)
		_len_btns[ln] = b

	_dir_opts_row = HBoxContainer.new()
	_dir_opts_row.add_theme_constant_override("separation", 4)
	build_page.add_child(_dir_opts_row)
	var dir_lbl := Label.new()
	dir_lbl.text = "Exit Dir:"
	dir_lbl.add_theme_font_override("font", _font_medium)
	dir_lbl.add_theme_font_size_override("font_size", 11)
	dir_lbl.add_theme_color_override("font_color", Color(0.75, 0.84, 0.94, 0.95))
	_dir_opts_row.add_child(dir_lbl)
	var dir_names := ["NE", "SE", "SW", "NW"]
	for d in range(4):
		var b := Button.new()
		b.text = dir_names[d]
		b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		_style_btn(b, _sb_norm, _sb_hov, 11)
		b.pressed.connect(func() -> void:
			_tool_dir = d
			_push_tool_to_world()
		)
		_dir_opts_row.add_child(b)
		_dir_btns[d] = b

	_hint_lbl = Label.new()
	_hint_lbl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_hint_lbl.text = "Drag beneath any city block to bore tunnels. Stations leave surface houses intact and stack across L-1 & L-2 for interchanges."
	_hint_lbl.add_theme_font_override("font", _font_regular)
	_hint_lbl.add_theme_font_size_override("font_size", 11)
	_hint_lbl.add_theme_color_override("font_color", Color(0.74, 0.82, 0.92, 0.90))
	build_page.add_child(_hint_lbl)

	# Lines & Trains Page
	lines_page = VBoxContainer.new()
	lines_page.add_theme_constant_override("separation", 6)
	lines_page.visible = false
	root_vbox.add_child(lines_page)

	var new_line_row := HBoxContainer.new()
	new_line_row.add_theme_constant_override("separation", 6)
	lines_page.add_child(new_line_row)

	var create_btn := Button.new()
	create_btn.text = "+ New Metro Line"
	create_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_style_btn(create_btn, _sb_active_green, _sb_hov, 12, true)
	create_btn.pressed.connect(_on_create_line_pressed)
	new_line_row.add_child(create_btn)

	_selected_line_lbl = Label.new()
	_selected_line_lbl.text = "Select a line"
	_selected_line_lbl.add_theme_font_override("font", _font_medium)
	_selected_line_lbl.add_theme_font_size_override("font_size", 11)
	_selected_line_lbl.add_theme_color_override("font_color", Color(0.68, 0.86, 0.98, 0.95))
	new_line_row.add_child(_selected_line_lbl)

	var lines_scroll := ScrollContainer.new()
	lines_scroll.custom_minimum_size = Vector2(0.0, 175.0)
	lines_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	lines_page.add_child(lines_scroll)

	_lines_vbox = VBoxContainer.new()
	_lines_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_lines_vbox.add_theme_constant_override("separation", 6)
	lines_scroll.add_child(_lines_vbox)

	var cat_hdr := Label.new()
	cat_hdr.text = "Metro Train Fleet (Buy onto selected line)"
	cat_hdr.add_theme_font_override("font", _font_bold)
	cat_hdr.add_theme_font_size_override("font_size", 12)
	cat_hdr.add_theme_color_override("font_color", Color(0.88, 0.94, 1.0, 1.0))
	lines_page.add_child(cat_hdr)

	var cat_scroll := ScrollContainer.new()
	cat_scroll.custom_minimum_size = Vector2(0.0, 130.0)
	cat_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	lines_page.add_child(cat_scroll)

	_catalog_vbox = VBoxContainer.new()
	_catalog_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_catalog_vbox.add_theme_constant_override("separation", 4)
	cat_scroll.add_child(_catalog_vbox)

	# Feedback Status Bar
	_feedback_panel = PanelContainer.new()
	_feedback_panel.add_theme_stylebox_override("panel", _make_sb(Color(0.06, 0.10, 0.16, 0.84), Color(0.45, 0.72, 0.95, 0.25), 8, 8, 5, 8, 5))
	root_vbox.add_child(_feedback_panel)

	_feedback_lbl = Label.new()
	_feedback_lbl.text = "Underground Metro ready"
	_feedback_lbl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_feedback_lbl.add_theme_font_override("font", _font_medium)
	_feedback_lbl.add_theme_font_size_override("font_size", 11)
	_feedback_lbl.add_theme_color_override("font_color", Color(0.76, 0.90, 1.0, 1.0))
	_feedback_panel.add_child(_feedback_lbl)

func toggle_panel() -> void:
	if visible:
		close_panel()
	else:
		open_panel()

func open_panel() -> void:
	visible = true
	if world_3d != null:
		if not world_3d.is_underground_view():
			world_3d.set_underground_view(true, world_3d.get_underground_level())
		if _active_tab == 0 and world_3d.get_metro_tool() == 0:
			_tool_mode = 1
			_push_tool_to_world()
	_sync_all_ui()
	panel_visibility_changed.emit(true)

func close_panel() -> void:
	visible = false
	if world_3d != null:
		world_3d.clear_metro_tools()
	panel_visibility_changed.emit(false)

func is_panel_open() -> bool:
	return visible

func open_depot_view(tx: int, ty: int, level: int) -> void:
	visible = true
	if world_3d != null:
		world_3d.clear_metro_tools()
		var lines: Array = world_3d.get_metro_lines()
		var cur_valid := false
		for l: Dictionary in lines:
			if int(l.get("id", 0)) == _selected_line_id and bool(l.get("path_valid", false)):
				cur_valid = true
				break
		if not cur_valid:
			for l: Dictionary in lines:
				if bool(l.get("path_valid", false)):
					_selected_line_id = int(l.get("id", 0))
					break
	switch_tab(1)
	_on_metro_feedback(true, "Metro Depot (L-%d · %d,%d) — buy or manage trains" % [level + 1, tx, ty])
	panel_visibility_changed.emit(true)

func open_line_view(line_id: int) -> void:
	if line_id > 0:
		_selected_line_id = line_id
	visible = true
	if world_3d != null and not world_3d.is_underground_view():
		world_3d.set_underground_view(true, world_3d.get_underground_level())
	switch_tab(1)
	panel_visibility_changed.emit(true)

func switch_tab(tab_idx: int) -> void:
	_active_tab = tab_idx
	build_page.visible = (_active_tab == 0)
	lines_page.visible = (_active_tab == 1)
	if world_3d != null and _active_tab == 1:
		world_3d.set_metro_tool(0, _tool_axis, _tool_length, _tool_dir)
	_sync_all_ui()

func _set_level(lvl: int) -> void:
	if world_3d != null:
		world_3d.set_underground_view(true, lvl)
	_sync_all_ui()

func _select_tool(mode: int) -> void:
	_tool_mode = mode
	if world_3d != null:
		if mode == 0:
			world_3d.clear_metro_tools()
		else:
			if not world_3d.is_underground_view():
				world_3d.set_underground_view(true, world_3d.get_underground_level())
			_push_tool_to_world()
	_sync_all_ui()

func _push_tool_to_world() -> void:
	if world_3d != null:
		world_3d.set_metro_pick_line(0)
		world_3d.set_metro_tool(_tool_mode, _tool_axis, _tool_length, _tool_dir)
	_sync_all_ui()

func _on_metro_feedback(ok: bool, message: String) -> void:
	if _feedback_lbl != null:
		_feedback_lbl.text = message
		_feedback_lbl.add_theme_color_override("font_color",
			Color(0.45, 0.96, 0.72, 1.0) if ok else Color(1.0, 0.56, 0.48, 1.0))

func _on_metro_changed() -> void:
	_last_lines_sig = ""
	if visible:
		_sync_all_ui()

func _on_underground_view_changed(_enabled: bool, _active_level: int) -> void:
	if visible:
		_sync_all_ui()

func _on_create_line_pressed() -> void:
	if world_3d == null:
		return
	var existing: Array = world_3d.get_metro_lines()
	var col_idx := existing.size() % 8
	var line_name := "Line M%d" % (existing.size() + 1)
	var lid := world_3d.metro_create_line(line_name, col_idx)
	if lid > 0:
		_selected_line_id = lid
		world_3d.set_metro_pick_line(lid)
		_sync_all_ui()

func _process(_delta: float) -> void:
	if openttd == null or not openttd.is_running():
		if visible:
			close_panel()
		return
	var menu_st: Dictionary = openttd.get_menu_state()
	if bool(menu_st.get("in_title_menu", false)) and bool(menu_st.get("modern_menu_enabled", true)):
		if visible:
			close_panel()
		return
	if visible and _active_tab == 1:
		_rebuild_lines_and_catalog_if_needed()

func _sync_all_ui() -> void:
	if panel == null:
		return
	tab_build_btn.add_theme_stylebox_override("normal", _sb_active if _active_tab == 0 else _sb_norm)
	tab_lines_btn.add_theme_stylebox_override("normal", _sb_active if _active_tab == 1 else _sb_norm)

	var active_lv := world_3d.get_underground_level() if world_3d != null else 0
	lvl_l1_btn.add_theme_stylebox_override("normal", _sb_active if active_lv == 0 else _sb_norm)
	lvl_l2_btn.add_theme_stylebox_override("normal", _sb_active if active_lv == 1 else _sb_norm)
	lvl_all_btn.add_theme_stylebox_override("normal", _sb_active if active_lv < 0 else _sb_norm)

	var cur_tool := world_3d.get_metro_tool() if world_3d != null else _tool_mode
	for m: int in _tool_btns:
		var b := _tool_btns[m] as Button
		var sb := _sb_norm
		if m == cur_tool and m != 0:
			sb = _sb_danger if m == 5 else _sb_active
		b.add_theme_stylebox_override("normal", sb)

	_station_opts_row.visible = (cur_tool == 2)
	_dir_opts_row.visible = (cur_tool == 3 or cur_tool == 4)
	for ax: int in _axis_btns:
		(_axis_btns[ax] as Button).add_theme_stylebox_override("normal", _sb_active if _tool_axis == ax else _sb_norm)
	for ln: int in _len_btns:
		(_len_btns[ln] as Button).add_theme_stylebox_override("normal", _sb_active if _tool_length == ln else _sb_norm)
	for d: int in _dir_btns:
		(_dir_btns[d] as Button).add_theme_stylebox_override("normal", _sb_active if _tool_dir == d else _sb_norm)

	_last_lines_sig = ""
	if visible:
		_rebuild_lines_and_catalog_if_needed()

func _rebuild_lines_and_catalog_if_needed() -> void:
	if world_3d == null or _lines_vbox == null or _catalog_vbox == null:
		return
	var lines: Array = world_3d.get_metro_lines()
	var cat: Array = world_3d.get_metro_catalog()
	var pick_id := world_3d.get_metro_pick_line()

	var found_sel := false
	for l: Dictionary in lines:
		if int(l.get("id", 0)) == _selected_line_id:
			found_sel = true
			break
	if not found_sel:
		_selected_line_id = int(lines[0].get("id", 0)) if lines.size() > 0 else 0

	var sig := "%d|%d|" % [_selected_line_id, pick_id]
	for l: Dictionary in lines:
		sig += "%s:%s:%d:%d:%d;" % [str(l.get("id", 0)), str(l.get("path_valid", false)), int(l.get("train_count", 0)), int(l.get("riders_this_month", 0)), (l.get("stop_ids", []) as Array).size()]
	for c: Dictionary in cat:
		sig += "%d:%s|" % [int(c.get("model", 0)), str(c.get("available", false))]
	if sig == _last_lines_sig:
		return
	_last_lines_sig = sig

	for ch in _lines_vbox.get_children():
		ch.queue_free()

	if lines.is_empty():
		_selected_line_lbl.text = "No lines yet"
		var empty_lbl := Label.new()
		empty_lbl.text = "Click '+ New Metro Line', then pick underground stations."
		empty_lbl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		empty_lbl.add_theme_font_override("font", _font_regular)
		empty_lbl.add_theme_font_size_override("font_size", 11)
		empty_lbl.add_theme_color_override("font_color", Color(0.70, 0.78, 0.88, 0.85))
		_lines_vbox.add_child(empty_lbl)
	else:
		for l: Dictionary in lines:
			var lid := int(l.get("id", 0))
			if lid == _selected_line_id:
				_selected_line_lbl.text = "Selected: %s" % str(l.get("name", ""))
			var card := PanelContainer.new()
			card.add_theme_stylebox_override("panel", _sb_card_sel if lid == _selected_line_id else _sb_card)
			_lines_vbox.add_child(card)

			var cv := VBoxContainer.new()
			cv.add_theme_constant_override("separation", 4)
			card.add_child(cv)

			var top := HBoxContainer.new()
			top.add_theme_constant_override("separation", 6)
			cv.add_child(top)

			var sw := ColorRect.new()
			sw.color = l.get("color", Color.CYAN)
			sw.custom_minimum_size = Vector2(12, 12)
			sw.size_flags_vertical = Control.SIZE_SHRINK_CENTER
			top.add_child(sw)

			var sel_btn := Button.new()
			sel_btn.text = str(l.get("name", "Line"))
			sel_btn.flat = true
			sel_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
			sel_btn.alignment = HORIZONTAL_ALIGNMENT_LEFT
			sel_btn.add_theme_font_override("font", _font_bold)
			sel_btn.add_theme_font_size_override("font_size", 12)
			sel_btn.add_theme_color_override("font_color", Color(0.95, 0.98, 1.0, 1.0))
			sel_btn.pressed.connect(func() -> void:
				_selected_line_id = lid
				_last_lines_sig = ""
				_rebuild_lines_and_catalog_if_needed()
			)
			top.add_child(sel_btn)

			var valid_lbl := Label.new()
			var ok_path := bool(l.get("path_valid", false))
			valid_lbl.text = "Active" if ok_path else "No Route"
			valid_lbl.add_theme_font_override("font", _font_medium)
			valid_lbl.add_theme_font_size_override("font_size", 10)
			valid_lbl.add_theme_color_override("font_color", Color(0.40, 0.96, 0.68) if ok_path else Color(0.98, 0.72, 0.34))
			top.add_child(valid_lbl)

			var stops_arr: Array = l.get("stop_names", [])
			var stops_lbl := Label.new()
			stops_lbl.text = "Stops: " + (", ".join(PackedStringArray(stops_arr)) if not stops_arr.is_empty() else "None picked")
			stops_lbl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
			stops_lbl.add_theme_font_override("font", _font_regular)
			stops_lbl.add_theme_font_size_override("font_size", 10)
			stops_lbl.add_theme_color_override("font_color", Color(0.76, 0.85, 0.95, 0.92))
			cv.add_child(stops_lbl)

			var act := HBoxContainer.new()
			act.add_theme_constant_override("separation", 4)
			cv.add_child(act)

			var pick_btn := Button.new()
			var is_picking := (pick_id == lid)
			pick_btn.text = "Picking..." if is_picking else "+ Stops"
			_style_btn(pick_btn, _sb_active_green if is_picking else _sb_norm, _sb_hov, 10)
			pick_btn.pressed.connect(func() -> void:
				_selected_line_id = lid
				world_3d.set_metro_pick_line(0 if is_picking else lid)
				_last_lines_sig = ""
				_rebuild_lines_and_catalog_if_needed()
			)
			act.add_child(pick_btn)

			var loop_btn := Button.new()
			loop_btn.text = "Loop" if bool(l.get("is_loop", true)) else "Shuttle"
			_style_btn(loop_btn, _sb_norm, _sb_hov, 10)
			loop_btn.pressed.connect(func() -> void:
				world_3d.metro_toggle_line_loop(lid)
			)
			act.add_child(loop_btn)

			if int(l.get("train_count", 0)) > 0:
				var sell_btn := Button.new()
				sell_btn.text = "-1 Train"
				_style_btn(sell_btn, _sb_norm, _sb_danger, 10)
				sell_btn.pressed.connect(func() -> void:
					for mtr: Dictionary in world_3d.get_metro_trains():
						if int(mtr.get("line_id", 0)) == lid:
							world_3d.metro_sell_train(int(mtr.get("id", 0)))
							break
				)
				act.add_child(sell_btn)

			var stat_lbl := Label.new()
			stat_lbl.text = "%d tr · %d pax" % [int(l.get("train_count", 0)), int(l.get("riders_this_month", 0))]
			stat_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
			stat_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
			stat_lbl.add_theme_font_override("font", _font_regular)
			stat_lbl.add_theme_font_size_override("font_size", 10)
			stat_lbl.add_theme_color_override("font_color", Color(0.68, 0.82, 0.94, 0.90))
			act.add_child(stat_lbl)

			var del_btn := Button.new()
			del_btn.text = "Del"
			_style_btn(del_btn, _sb_norm, _sb_danger, 10)
			del_btn.pressed.connect(func() -> void:
				world_3d.metro_delete_line(lid)
			)
			act.add_child(del_btn)

			if int(l.get("train_count", 0)) > 0:
				var tr_row := HBoxContainer.new()
				tr_row.add_theme_constant_override("separation", 4)
				cv.add_child(tr_row)
				for mtr: Dictionary in world_3d.get_metro_trains():
					if int(mtr.get("line_id", 0)) != lid:
						continue
					var tid := int(mtr.get("id", 0))
					var tb := Button.new()
					tb.text = "#%d (%d pax)" % [tid, int(mtr.get("passengers", 0))]
					_style_btn(tb, _sb_norm, _sb_hov, 10)
					tb.pressed.connect(func() -> void:
						inspect_train_requested.emit(tid)
					)
					tr_row.add_child(tb)

	for ch in _catalog_vbox.get_children():
		ch.queue_free()

	var sel_valid := false
	for l: Dictionary in lines:
		if int(l.get("id", 0)) == _selected_line_id:
			sel_valid = bool(l.get("path_valid", false))
			break
	if not sel_valid:
		var need_lbl := Label.new()
		need_lbl.text = "Create a Metro Line above & pick 2+ connected stations to buy trains."
		need_lbl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		need_lbl.add_theme_font_override("font", _font_regular)
		need_lbl.add_theme_font_size_override("font_size", 10)
		need_lbl.add_theme_color_override("font_color", Color(0.98, 0.78, 0.40, 0.95))
		_catalog_vbox.add_child(need_lbl)

	for c: Dictionary in cat:
		var mid := int(c.get("model", 0))
		var avail := bool(c.get("available", false))
		var row := HBoxContainer.new()
		row.add_theme_constant_override("separation", 6)
		_catalog_vbox.add_child(row)

		var info := Label.new()
		info.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		info.text = "%s (%d) · %d pax · %d km/h" % [
			str(c.get("name", "")),
			int(c.get("intro_year", 1925)),
			int(c.get("capacity", 240)),
			int(c.get("speed_kmh", 65)),
		]
		info.add_theme_font_override("font", _font_medium if avail else _font_regular)
		info.add_theme_font_size_override("font_size", 10)
		info.add_theme_color_override("font_color",
			Color(0.90, 0.95, 1.0, 1.0) if avail else Color(0.55, 0.62, 0.72, 0.75))
		row.add_child(info)

		var buy_btn := Button.new()
		buy_btn.text = "Buy"
		buy_btn.disabled = (not avail) or (_selected_line_id <= 0) or (not sel_valid)
		_style_btn(buy_btn, _sb_active if (avail and sel_valid) else _sb_dis, _sb_hov, 10, true)
		buy_btn.pressed.connect(func() -> void:
			if _selected_line_id > 0:
				world_3d.metro_buy_train(_selected_line_id, mid)
		)
		row.add_child(buy_btn)
