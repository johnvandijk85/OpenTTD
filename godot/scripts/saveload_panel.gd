extends Control

const MenuIconScript = preload("res://scripts/menu_icon.gd")

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var backdrop: ColorRect = null
var panel: PanelContainer = null
var glass: ColorRect = null

var title_lbl: Label = null
var path_lbl: Label = null
var free_lbl: Label = null
var filter_edit: LineEdit = null
var sort_name_btn: Button = null
var sort_date_btn: Button = null
var sort_name_icon: Control = null
var sort_date_icon: Control = null
var file_list_vbox: VBoxContainer = null
var file_scroll: ScrollContainer = null

var details_body: VBoxContainer = null
var filename_box: VBoxContainer = null
var filename_edit: LineEdit = null

var confirm_bar: PanelContainer = null
var confirm_lbl: Label = null
var confirm_yes_btn: Button = null
var confirm_no_btn: Button = null
var _pending_confirm: String = "" # "" | "overwrite" | "delete"

var left_action_btn: Button = null # Delete (Save) or Online Content (Load Scenario/Heightmap)
var left_action_lbl: Label = null
var cancel_btn: Button = null
var primary_btn: Button = null
var primary_lbl: Label = null

var _font_regular: SystemFont = null
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

var _sb_row_norm: StyleBoxFlat = null
var _sb_row_hov: StyleBoxFlat = null
var _sb_row_sel: StyleBoxFlat = null
var _sb_btn_sec: StyleBoxFlat = null
var _sb_btn_sec_hov: StyleBoxFlat = null
var _sb_btn_pri: StyleBoxFlat = null
var _sb_btn_pri_hov: StyleBoxFlat = null
var _sb_btn_pri_dis: StyleBoxFlat = null
var _sb_btn_danger: StyleBoxFlat = null
var _sb_btn_danger_hov: StyleBoxFlat = null
var _sb_sort_active: StyleBoxFlat = null

var _was_open: bool = false
var _last_sig: String = ""
var _last_selected_index: int = -2
var _last_click_index: int = -1
var _last_click_msec: int = 0
var _cur_is_save: bool = false
var _cur_can_load: bool = false
var _cur_can_delete: bool = false
var _cur_can_download: bool = false

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_register_overlays()

func _register_overlays() -> void:
	if openttd == null:
		return
	if backdrop != null:
		openttd.add_ui_overlay_control(backdrop)
	if panel != null:
		openttd.add_ui_overlay_control(panel)

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	visible = false

	_init_fonts_and_styles()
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

func _init_fonts_and_styles() -> void:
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

	_sb_row_norm = _make_sb(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 8, 8, 4, 8, 4)
	_sb_row_hov = _make_sb(Color(0.16, 0.25, 0.37, 0.72), Color(0.45, 0.78, 0.98, 0.30), 8, 8, 4, 8, 4)
	_sb_row_sel = _make_sb(Color(0.08, 0.44, 0.72, 0.78), Color(0.45, 0.84, 1.0, 0.72), 8, 8, 4, 8, 4)

	_sb_btn_sec = _make_sb(Color(0.11, 0.16, 0.24, 0.78), Color(0.68, 0.80, 0.96, 0.18), 10, 14, 7, 14, 7)
	_sb_btn_sec_hov = _make_sb(Color(0.18, 0.26, 0.38, 0.92), Color(0.45, 0.78, 0.98, 0.55), 10, 14, 7, 14, 7)
	_sb_sort_active = _make_sb(Color(0.10, 0.34, 0.56, 0.86), Color(0.45, 0.82, 0.99, 0.65), 9, 10, 5, 10, 5)

	_sb_btn_pri = _make_sb(Color(0.05, 0.54, 0.86, 0.94), Color(0.55, 0.88, 1.0, 0.82), 10, 18, 8, 18, 8)
	_sb_btn_pri_hov = _make_sb(Color(0.10, 0.64, 0.96, 0.98), Color(0.75, 0.94, 1.0, 0.95), 10, 18, 8, 18, 8)
	_sb_btn_pri_dis = _make_sb(Color(0.10, 0.15, 0.22, 0.50), Color(0.55, 0.65, 0.78, 0.12), 10, 18, 8, 18, 8)

	_sb_btn_danger = _make_sb(Color(0.52, 0.14, 0.18, 0.76), Color(0.98, 0.48, 0.52, 0.55), 10, 14, 7, 14, 7)
	_sb_btn_danger_hov = _make_sb(Color(0.68, 0.18, 0.24, 0.92), Color(1.0, 0.62, 0.65, 0.85), 10, 14, 7, 14, 7)

func _create_glass_rect(rect_name: String, radius: float) -> ColorRect:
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
		mat.set_shader_parameter("blur_radius", 3.0)
		mat.set_shader_parameter("tint_color", Color(0.055, 0.085, 0.135, 0.90))
		mat.set_shader_parameter("border_color", Color(0.70, 0.84, 1.0, 0.24))
		r.material = mat
	else:
		r.color = Color(0.055, 0.085, 0.135, 0.92)
	return r

func _update_glass() -> void:
	if glass != null and panel != null:
		var mat := glass.material as ShaderMaterial
		if mat != null:
			mat.set_shader_parameter("panel_size", panel.size)

func _build_ui() -> void:
	backdrop = ColorRect.new()
	backdrop.name = "Backdrop"
	backdrop.set_anchors_preset(Control.PRESET_FULL_RECT)
	backdrop.mouse_filter = Control.MOUSE_FILTER_STOP
	backdrop.color = Color(0.02, 0.04, 0.08, 0.54)
	add_child(backdrop)

	panel = PanelContainer.new()
	panel.name = "ModalCard"
	panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	panel.anchor_left = 0.5
	panel.anchor_top = 0.5
	panel.anchor_right = 0.5
	panel.anchor_bottom = 0.5
	panel.offset_left = -420.0
	panel.offset_top = -278.0
	panel.offset_right = 420.0
	panel.offset_bottom = 278.0
	panel.custom_minimum_size = Vector2(760.0, 500.0)

	var p_sb := StyleBoxFlat.new()
	p_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	p_sb.set_corner_radius_all(18)
	p_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.65)
	p_sb.shadow_size = 32
	p_sb.shadow_offset = Vector2(0.0, 12.0)
	panel.add_theme_stylebox_override("panel", p_sb)
	add_child(panel)

	glass = _create_glass_rect("ModalGlass", 18.0)
	panel.add_child(glass)
	panel.resized.connect(_update_glass)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 20)
	pad.add_theme_constant_override("margin_right", 20)
	pad.add_theme_constant_override("margin_top", 16)
	pad.add_theme_constant_override("margin_bottom", 16)
	panel.add_child(pad)

	var root_vbox := VBoxContainer.new()
	root_vbox.add_theme_constant_override("separation", 12)
	pad.add_child(root_vbox)

	# Header
	var hdr := HBoxContainer.new()
	hdr.add_theme_constant_override("separation", 10)
	root_vbox.add_child(hdr)

	var hdr_ic: MenuIconScript = MenuIconScript.new()
	hdr_ic.icon_name = "folder"
	hdr_ic.icon_color = Color(0.45, 0.82, 0.99, 0.96)
	hdr_ic.custom_minimum_size = Vector2(22, 22)
	hdr_ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	hdr.add_child(hdr_ic)

	title_lbl = Label.new()
	title_lbl.text = "Load Game"
	title_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title_lbl.add_theme_font_override("font", _font_bold)
	title_lbl.add_theme_font_size_override("font_size", 20)
	title_lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
	hdr.add_child(title_lbl)

	var close_btn := Button.new()
	close_btn.custom_minimum_size = Vector2(32, 32)
	close_btn.focus_mode = Control.FOCUS_NONE
	close_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	close_btn.add_theme_stylebox_override("normal", _sb_row_norm)
	close_btn.add_theme_stylebox_override("hover", _sb_row_hov)
	close_btn.add_theme_stylebox_override("pressed", _sb_row_sel)
	var close_ic: MenuIconScript = MenuIconScript.new()
	close_ic.icon_name = "close"
	close_ic.icon_color = Color(0.84, 0.90, 0.98, 0.9)
	close_ic.set_anchors_preset(Control.PRESET_CENTER)
	close_ic.custom_minimum_size = Vector2(16, 16)
	close_ic.offset_left = -8.0
	close_ic.offset_top = -8.0
	close_ic.offset_right = 8.0
	close_ic.offset_bottom = 8.0
	close_btn.add_child(close_ic)
	close_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.saveload_close()
	)
	hdr.add_child(close_btn)

	# Path Bar
	var path_bar := PanelContainer.new()
	path_bar.add_theme_stylebox_override("panel", _make_sb(Color(0.08, 0.12, 0.19, 0.68), Color(0.70, 0.84, 1.0, 0.12), 10, 10, 6, 10, 6))
	root_vbox.add_child(path_bar)

	var path_row := HBoxContainer.new()
	path_row.add_theme_constant_override("separation", 8)
	path_bar.add_child(path_row)

	var home_btn := Button.new()
	home_btn.custom_minimum_size = Vector2(28, 28)
	home_btn.focus_mode = Control.FOCUS_NONE
	home_btn.tooltip_text = "Jump to Default Folder"
	home_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	home_btn.add_theme_stylebox_override("normal", _sb_row_hov)
	home_btn.add_theme_stylebox_override("hover", _sb_btn_sec_hov)
	home_btn.add_theme_stylebox_override("pressed", _sb_row_sel)
	var home_ic: MenuIconScript = MenuIconScript.new()
	home_ic.icon_name = "home"
	home_ic.icon_color = Color(0.45, 0.82, 0.99, 0.95)
	home_ic.set_anchors_preset(Control.PRESET_CENTER)
	home_ic.custom_minimum_size = Vector2(15, 15)
	home_ic.offset_left = -7.5
	home_ic.offset_top = -7.5
	home_ic.offset_right = 7.5
	home_ic.offset_bottom = 7.5
	home_btn.add_child(home_ic)
	home_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.saveload_go_home()
			_last_sig = ""
			_refresh_now()
	)
	path_row.add_child(home_btn)

	path_lbl = Label.new()
	path_lbl.text = "~/Documents/OpenTTD/save"
	path_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	path_lbl.clip_text = true
	path_lbl.text_overrun_behavior = TextServer.OVERRUN_TRIM_ELLIPSIS
	path_lbl.add_theme_font_override("font", _font_regular)
	path_lbl.add_theme_font_size_override("font_size", 13)
	path_lbl.add_theme_color_override("font_color", Color(0.78, 0.86, 0.96, 0.92))
	path_row.add_child(path_lbl)

	free_lbl = Label.new()
	free_lbl.text = ""
	free_lbl.add_theme_font_override("font", _font_medium)
	free_lbl.add_theme_font_size_override("font_size", 13)
	free_lbl.add_theme_color_override("font_color", Color(0.56, 0.82, 0.96, 0.90))
	path_row.add_child(free_lbl)

	# 2-Column Content
	var body := HBoxContainer.new()
	body.size_flags_vertical = Control.SIZE_EXPAND_FILL
	body.add_theme_constant_override("separation", 14)
	root_vbox.add_child(body)

	# Left Column: Search + Sort + Scrollable List
	var left_col := VBoxContainer.new()
	left_col.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	left_col.size_flags_stretch_ratio = 1.32
	left_col.add_theme_constant_override("separation", 8)
	body.add_child(left_col)

	var search_sort := HBoxContainer.new()
	search_sort.add_theme_constant_override("separation", 6)
	left_col.add_child(search_sort)

	var search_wrap := PanelContainer.new()
	search_wrap.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	search_wrap.add_theme_stylebox_override("panel", _make_sb(Color(0.08, 0.12, 0.19, 0.86), Color(0.68, 0.82, 0.98, 0.22), 9, 8, 2, 8, 2))
	search_sort.add_child(search_wrap)

	var search_inner := HBoxContainer.new()
	search_inner.add_theme_constant_override("separation", 6)
	search_wrap.add_child(search_inner)

	var search_ic: MenuIconScript = MenuIconScript.new()
	search_ic.icon_name = "search"
	search_ic.icon_color = Color(0.60, 0.72, 0.86, 0.85)
	search_ic.custom_minimum_size = Vector2(14, 14)
	search_ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	search_inner.add_child(search_ic)

	filter_edit = LineEdit.new()
	filter_edit.placeholder_text = "Filter files..."
	filter_edit.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	filter_edit.flat = true
	filter_edit.add_theme_font_override("font", _font_regular)
	filter_edit.add_theme_font_size_override("font_size", 14)
	filter_edit.add_theme_color_override("font_color", Color(0.95, 0.98, 1.0, 1.0))
	filter_edit.add_theme_color_override("font_placeholder_color", Color(0.55, 0.64, 0.76, 0.72))
	filter_edit.text_changed.connect(func(new_txt: String) -> void:
		if openttd != null:
			openttd.saveload_set_filter(new_txt)
			_last_sig = ""
			_refresh_now()
	)
	search_inner.add_child(filter_edit)

	sort_name_btn = Button.new()
	sort_name_btn.text = "Name"
	sort_name_btn.focus_mode = Control.FOCUS_NONE
	sort_name_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	sort_name_btn.add_theme_font_override("font", _font_medium)
	sort_name_btn.add_theme_font_size_override("font_size", 13)
	sort_name_btn.add_theme_color_override("font_color", Color(0.90, 0.95, 1.0, 1.0))
	sort_name_btn.add_theme_stylebox_override("normal", _sb_btn_sec)
	sort_name_btn.add_theme_stylebox_override("hover", _sb_btn_sec_hov)
	sort_name_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.saveload_set_sort(0)
			_last_sig = ""
			_refresh_now()
	)
	search_sort.add_child(sort_name_btn)

	sort_date_btn = Button.new()
	sort_date_btn.text = "Date"
	sort_date_btn.focus_mode = Control.FOCUS_NONE
	sort_date_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	sort_date_btn.add_theme_font_override("font", _font_medium)
	sort_date_btn.add_theme_font_size_override("font_size", 13)
	sort_date_btn.add_theme_color_override("font_color", Color(0.90, 0.95, 1.0, 1.0))
	sort_date_btn.add_theme_stylebox_override("normal", _sb_btn_sec)
	sort_date_btn.add_theme_stylebox_override("hover", _sb_btn_sec_hov)
	sort_date_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.saveload_set_sort(1)
			_last_sig = ""
			_refresh_now()
	)
	search_sort.add_child(sort_date_btn)

	var list_panel := PanelContainer.new()
	list_panel.size_flags_vertical = Control.SIZE_EXPAND_FILL
	list_panel.add_theme_stylebox_override("panel", _make_sb(Color(0.05, 0.08, 0.13, 0.72), Color(0.68, 0.80, 0.96, 0.14), 12, 6, 6, 6, 6))
	left_col.add_child(list_panel)

	file_scroll = ScrollContainer.new()
	file_scroll.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	file_scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	file_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	list_panel.add_child(file_scroll)

	file_list_vbox = VBoxContainer.new()
	file_list_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	file_list_vbox.add_theme_constant_override("separation", 2)
	file_scroll.add_child(file_list_vbox)

	# Right Column: Details + Filename Input (Save mode)
	var right_col := VBoxContainer.new()
	right_col.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	right_col.size_flags_stretch_ratio = 0.92
	right_col.add_theme_constant_override("separation", 10)
	body.add_child(right_col)

	var details_card := PanelContainer.new()
	details_card.size_flags_vertical = Control.SIZE_EXPAND_FILL
	details_card.add_theme_stylebox_override("panel", _make_sb(Color(0.07, 0.11, 0.18, 0.72), Color(0.68, 0.80, 0.96, 0.15), 12, 14, 12, 14, 12))
	right_col.add_child(details_card)

	var det_scroll := ScrollContainer.new()
	det_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	details_card.add_child(det_scroll)

	details_body = VBoxContainer.new()
	details_body.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	details_body.add_theme_constant_override("separation", 8)
	det_scroll.add_child(details_body)

	filename_box = VBoxContainer.new()
	filename_box.add_theme_constant_override("separation", 4)
	filename_box.visible = false
	right_col.add_child(filename_box)

	var fn_lbl := Label.new()
	fn_lbl.text = "Save Filename"
	fn_lbl.add_theme_font_override("font", _font_bold)
	fn_lbl.add_theme_font_size_override("font_size", 13)
	fn_lbl.add_theme_color_override("font_color", Color(0.72, 0.82, 0.94, 0.92))
	filename_box.add_child(fn_lbl)

	var fn_wrap := PanelContainer.new()
	fn_wrap.add_theme_stylebox_override("panel", _make_sb(Color(0.08, 0.12, 0.19, 0.92), Color(0.45, 0.82, 0.99, 0.40), 10, 10, 4, 10, 4))
	filename_box.add_child(fn_wrap)

	filename_edit = LineEdit.new()
	filename_edit.placeholder_text = "Enter save name..."
	filename_edit.flat = true
	filename_edit.add_theme_font_override("font", _font_medium)
	filename_edit.add_theme_font_size_override("font_size", 15)
	filename_edit.add_theme_color_override("font_color", Color(0.98, 0.99, 1.0, 1.0))
	filename_edit.text_submitted.connect(func(_t: String) -> void:
		_on_primary_pressed()
	)
	filename_edit.text_changed.connect(func(new_t: String) -> void:
		if _cur_is_save:
			primary_btn.disabled = new_t.strip_edges().is_empty()
	)
	fn_wrap.add_child(filename_edit)

	# Inline Confirm Banner
	confirm_bar = PanelContainer.new()
	confirm_bar.visible = false
	confirm_bar.add_theme_stylebox_override("panel", _make_sb(Color(0.28, 0.18, 0.08, 0.90), Color(0.98, 0.72, 0.28, 0.72), 10, 12, 8, 12, 8))
	root_vbox.add_child(confirm_bar)

	var conf_row := HBoxContainer.new()
	conf_row.add_theme_constant_override("separation", 8)
	confirm_bar.add_child(conf_row)

	confirm_lbl = Label.new()
	confirm_lbl.text = "Confirm action?"
	confirm_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	confirm_lbl.add_theme_font_override("font", _font_medium)
	confirm_lbl.add_theme_font_size_override("font_size", 13)
	confirm_lbl.add_theme_color_override("font_color", Color(1.0, 0.92, 0.78, 1.0))
	conf_row.add_child(confirm_lbl)

	confirm_no_btn = Button.new()
	confirm_no_btn.text = "Cancel"
	confirm_no_btn.focus_mode = Control.FOCUS_NONE
	confirm_no_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	confirm_no_btn.add_theme_font_override("font", _font_medium)
	confirm_no_btn.add_theme_font_size_override("font_size", 12)
	confirm_no_btn.add_theme_stylebox_override("normal", _sb_btn_sec)
	confirm_no_btn.add_theme_stylebox_override("hover", _sb_btn_sec_hov)
	confirm_no_btn.pressed.connect(func() -> void:
		_pending_confirm = ""
		confirm_bar.visible = false
	)
	conf_row.add_child(confirm_no_btn)

	confirm_yes_btn = Button.new()
	confirm_yes_btn.text = "Confirm"
	confirm_yes_btn.focus_mode = Control.FOCUS_NONE
	confirm_yes_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	confirm_yes_btn.add_theme_font_override("font", _font_bold)
	confirm_yes_btn.add_theme_font_size_override("font_size", 12)
	confirm_yes_btn.add_theme_stylebox_override("normal", _sb_btn_danger)
	confirm_yes_btn.add_theme_stylebox_override("hover", _sb_btn_danger_hov)
	confirm_yes_btn.pressed.connect(_on_confirm_yes)
	conf_row.add_child(confirm_yes_btn)

	# Footer
	var footer := HBoxContainer.new()
	footer.add_theme_constant_override("separation", 10)
	root_vbox.add_child(footer)

	left_action_btn = Button.new()
	left_action_btn.text = "Delete"
	left_action_btn.focus_mode = Control.FOCUS_NONE
	left_action_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	left_action_btn.add_theme_font_override("font", _font_medium)
	left_action_btn.add_theme_font_size_override("font_size", 13)
	left_action_btn.add_theme_stylebox_override("normal", _sb_btn_danger)
	left_action_btn.add_theme_stylebox_override("hover", _sb_btn_danger_hov)
	left_action_btn.add_theme_stylebox_override("disabled", _sb_btn_pri_dis)
	left_action_btn.pressed.connect(_on_left_action_pressed)
	footer.add_child(left_action_btn)

	var spacer := Control.new()
	spacer.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	spacer.mouse_filter = Control.MOUSE_FILTER_IGNORE
	footer.add_child(spacer)

	cancel_btn = Button.new()
	cancel_btn.text = "Cancel"
	cancel_btn.focus_mode = Control.FOCUS_NONE
	cancel_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	cancel_btn.add_theme_font_override("font", _font_medium)
	cancel_btn.add_theme_font_size_override("font_size", 14)
	cancel_btn.add_theme_color_override("font_color", Color(0.90, 0.95, 1.0, 1.0))
	cancel_btn.add_theme_stylebox_override("normal", _sb_btn_sec)
	cancel_btn.add_theme_stylebox_override("hover", _sb_btn_sec_hov)
	cancel_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.saveload_close()
	)
	footer.add_child(cancel_btn)

	primary_btn = Button.new()
	primary_btn.text = "Load Game"
	primary_btn.focus_mode = Control.FOCUS_NONE
	primary_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	primary_btn.add_theme_font_override("font", _font_bold)
	primary_btn.add_theme_font_size_override("font_size", 14)
	primary_btn.add_theme_color_override("font_color", Color(0.98, 0.99, 1.0, 1.0))
	primary_btn.add_theme_stylebox_override("normal", _sb_btn_pri)
	primary_btn.add_theme_stylebox_override("hover", _sb_btn_pri_hov)
	primary_btn.add_theme_stylebox_override("disabled", _sb_btn_pri_dis)
	primary_btn.pressed.connect(_on_primary_pressed)
	footer.add_child(primary_btn)

func _unhandled_input(event: InputEvent) -> void:
	if not visible or openttd == null:
		return
	if event is InputEventKey:
		var ke := event as InputEventKey
		if ke.pressed and not ke.echo and ke.keycode == KEY_ESCAPE:
			openttd.saveload_close()
			get_viewport().set_input_as_handled()

func _process(_delta: float) -> void:
	_refresh_now()

func _refresh_now() -> void:
	if openttd == null or not openttd.is_running() or not openttd.is_modern_menu_enabled():
		visible = false
		_was_open = false
		return

	var st: Dictionary = openttd.get_saveload_state()
	var is_open := bool(st.get("open", false))
	if not is_open:
		visible = false
		_was_open = false
		_last_sig = ""
		_pending_confirm = ""
		confirm_bar.visible = false
		return

	visible = true
	_fit_modal_to_viewport()

	var just_opened := not _was_open
	_was_open = true

	var items: Array = st.get("items", [])
	var caption := String(st.get("caption", ""))
	var path := String(st.get("current_path", ""))
	var sort_mode := int(st.get("sort_mode", 0))
	var sort_asc := bool(st.get("sort_ascending", true))
	var sel_idx := int(st.get("selected_index", -1))
	var is_save := bool(st.get("is_save", false))
	var can_load := bool(st.get("can_load", false))
	var can_del := bool(st.get("can_delete", false))
	var can_dl := bool(st.get("can_download_content", false))
	var fn_srv := String(st.get("filename", ""))
	var flt_srv := String(st.get("filter_text", ""))

	_cur_is_save = is_save
	_cur_can_load = can_load
	_cur_can_delete = can_del
	_cur_can_download = can_dl

	var sig := "%s|%s|%d|%d|%d|%d|%d|%d" % [caption, path, sort_mode, 1 if sort_asc else 0, sel_idx, items.size(), 1 if is_save else 0, 1 if bool(st.get("has_error", false)) else 0]
	for it in items:
		var d := it as Dictionary
		sig += "|%s" % String(d.get("title", ""))

	if just_opened or not filter_edit.has_focus():
		if filter_edit.text != flt_srv:
			filter_edit.text = flt_srv
	if just_opened or (sel_idx != _last_selected_index and not filename_edit.has_focus()):
		filename_edit.text = fn_srv
	_last_selected_index = sel_idx

	if sig == _last_sig and not just_opened:
		return
	_last_sig = sig

	title_lbl.text = caption
	path_lbl.text = path
	free_lbl.text = String(st.get("free_space_text", ""))

	var arrow_txt := " ▲" if sort_asc else " ▼"
	sort_name_btn.text = "Name" + (arrow_txt if sort_mode == 0 else "")
	sort_date_btn.text = "Date" + (arrow_txt if sort_mode == 1 else "")
	sort_name_btn.add_theme_stylebox_override("normal", _sb_sort_active if sort_mode == 0 else _sb_btn_sec)
	sort_date_btn.add_theme_stylebox_override("normal", _sb_sort_active if sort_mode == 1 else _sb_btn_sec)

	filename_box.visible = is_save
	if is_save:
		primary_btn.text = "Save Game"
		primary_btn.disabled = filename_edit.text.strip_edges().is_empty()
		left_action_btn.visible = true
		left_action_btn.text = "Delete File"
		left_action_btn.disabled = not can_del
	else:
		primary_btn.text = "Load"
		primary_btn.disabled = not can_load
		left_action_btn.visible = can_dl
		left_action_btn.text = "Online Content"
		left_action_btn.disabled = false

	_rebuild_file_list(items)
	_rebuild_details(st)
	_update_glass()

func _fit_modal_to_viewport() -> void:
	var vp := get_viewport_rect().size
	var w := clampf(vp.x - 48.0, 620.0, 860.0)
	var h := clampf(vp.y - 48.0, 440.0, 580.0)
	panel.offset_left = -w * 0.5
	panel.offset_right = w * 0.5
	panel.offset_top = -h * 0.5
	panel.offset_bottom = h * 0.5

func _rebuild_file_list(items: Array) -> void:
	for c in file_list_vbox.get_children():
		c.queue_free()

	if items.is_empty():
		var empty_lbl := Label.new()
		empty_lbl.text = "No matching files found"
		empty_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		empty_lbl.add_theme_font_override("font", _font_regular)
		empty_lbl.add_theme_font_size_override("font_size", 13)
		empty_lbl.add_theme_color_override("font_color", Color(0.62, 0.72, 0.84, 0.75))
		file_list_vbox.add_child(empty_lbl)
		return

	for i in range(items.size()):
		var d := items[i] as Dictionary
		var title := String(d.get("title", ""))
		var kind := int(d.get("kind", 3))
		var is_sel := bool(d.get("is_selected", false))

		var btn := Button.new()
		btn.custom_minimum_size = Vector2(0.0, 36.0)
		btn.focus_mode = Control.FOCUS_NONE
		btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
		btn.add_theme_stylebox_override("normal", _sb_row_sel if is_sel else _sb_row_norm)
		btn.add_theme_stylebox_override("hover", _sb_row_sel if is_sel else _sb_row_hov)
		btn.add_theme_stylebox_override("pressed", _sb_row_sel)

		var row := HBoxContainer.new()
		row.set_anchors_preset(Control.PRESET_FULL_RECT)
		row.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_theme_constant_override("separation", 8)
		btn.add_child(row)

		var sp := Control.new()
		sp.custom_minimum_size = Vector2(4.0, 0.0)
		sp.mouse_filter = Control.MOUSE_FILTER_IGNORE
		row.add_child(sp)

		var ic: MenuIconScript = MenuIconScript.new()
		if kind == 0:
			ic.icon_name = "folder_up"
			ic.icon_color = Color(0.55, 0.85, 1.0, 0.95)
		elif kind == 1 or kind == 2:
			ic.icon_name = "folder"
			ic.icon_color = Color(0.98, 0.78, 0.36, 0.95)
		else:
			ic.icon_name = "file"
			ic.icon_color = Color(0.74, 0.86, 0.98, 0.90)
		ic.custom_minimum_size = Vector2(16, 16)
		ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		row.add_child(ic)

		var lbl := Label.new()
		lbl.text = title
		lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
		lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		lbl.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		lbl.clip_text = true
		lbl.add_theme_font_override("font", _font_bold if is_sel else _font_regular)
		lbl.add_theme_font_size_override("font_size", 14)
		if kind == 0 or kind == 1 or kind == 2:
			lbl.add_theme_color_override("font_color", Color(0.98, 0.88, 0.62, 1.0) if kind == 1 else Color(0.75, 0.90, 1.0, 1.0))
		else:
			lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
		row.add_child(lbl)

		var row_idx := i
		btn.pressed.connect(func() -> void:
			_on_item_clicked(row_idx, kind)
		)
		file_list_vbox.add_child(btn)

func _on_item_clicked(idx: int, kind: int) -> void:
	if openttd == null:
		return
	_pending_confirm = ""
	confirm_bar.visible = false
	var now := Time.get_ticks_msec()
	var is_double := (kind == 3 and idx == _last_click_index and (now - _last_click_msec) <= 420)
	_last_click_index = idx
	_last_click_msec = now
	openttd.saveload_click_item(idx, is_double)
	_last_sig = ""
	_refresh_now()

func _add_detail_row(k: String, v: String, val_col: Color = Color(0.94, 0.97, 1.0, 1.0)) -> void:
	if v.is_empty():
		return
	var lbl := Label.new()
	lbl.text = ("%s:  %s" % [k, v]) if not k.is_empty() else v
	lbl.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	lbl.add_theme_font_override("font", _font_medium)
	lbl.add_theme_font_size_override("font_size", 14)
	lbl.add_theme_color_override("font_color", val_col)
	details_body.add_child(lbl)

func _rebuild_details(st: Dictionary) -> void:
	for c in details_body.get_children():
		c.queue_free()

	var hdr := Label.new()
	hdr.text = "GAME DETAILS"
	hdr.add_theme_font_override("font", _font_bold)
	hdr.add_theme_font_size_override("font_size", 11)
	hdr.add_theme_color_override("font_color", Color(0.56, 0.72, 0.90, 0.90))
	details_body.add_child(hdr)

	if not bool(st.get("has_details", false)):
		var hint := Label.new()
		hint.text = "Select a savegame or scenario from the list to inspect its map size, climate, date, and companies."
		hint.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		hint.add_theme_font_override("font", _font_regular)
		hint.add_theme_font_size_override("font_size", 14)
		hint.add_theme_color_override("font_color", Color(0.68, 0.78, 0.88, 0.85))
		details_body.add_child(hint)
		return

	if bool(st.get("has_error", false)) or not bool(st.get("checkable", true)):
		_add_detail_row("", String(st.get("error_text", "Unavailable")), Color(0.98, 0.50, 0.52, 1.0))
		return

	_add_detail_row("", String(st.get("map_size_text", "")))
	_add_detail_row("", String(st.get("climate_text", "")))
	_add_detail_row("", String(st.get("start_date_text", "")))
	_add_detail_row("", String(st.get("current_date_text", "")))
	_add_detail_row("", String(st.get("grf_status_text", "")), Color(0.75, 0.86, 0.98, 0.90))

	var companies: Array = st.get("companies", [])
	if not companies.is_empty():
		var comp_hdr := Label.new()
		comp_hdr.text = "COMPANIES"
		comp_hdr.add_theme_font_override("font", _font_bold)
		comp_hdr.add_theme_font_size_override("font_size", 11)
		comp_hdr.add_theme_color_override("font_color", Color(0.56, 0.72, 0.90, 0.90))
		details_body.add_child(comp_hdr)
		for comp in companies:
			_add_detail_row("", String(comp), Color(0.50, 0.92, 0.72, 1.0))

func _on_primary_pressed() -> void:
	if openttd == null:
		return
	if _cur_is_save:
		var fn := filename_edit.text.strip_edges()
		if fn.is_empty():
			return
		var res := openttd.saveload_save(fn, false)
		if res == 2:
			_pending_confirm = "overwrite"
			confirm_lbl.text = "File '%s' already exists. Overwrite it?" % fn
			confirm_yes_btn.text = "Overwrite"
			confirm_bar.visible = true
		elif res == 1:
			_last_sig = ""
			_refresh_now()
	else:
		openttd.saveload_load_selected()

func _on_left_action_pressed() -> void:
	if openttd == null:
		return
	if _cur_is_save:
		if not _cur_can_delete:
			return
		_pending_confirm = "delete"
		confirm_lbl.text = "Delete the selected save file permanently?"
		confirm_yes_btn.text = "Delete"
		confirm_bar.visible = true
	else:
		openttd.saveload_download_content()

func _on_confirm_yes() -> void:
	if openttd == null:
		return
	var act := _pending_confirm
	_pending_confirm = ""
	confirm_bar.visible = false
	if act == "overwrite":
		openttd.saveload_save(filename_edit.text.strip_edges(), true)
	elif act == "delete":
		openttd.saveload_delete_selected()
		_last_sig = ""
		_refresh_now()
