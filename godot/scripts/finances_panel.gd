extends Control

const MenuIconScript = preload("res://scripts/menu_icon.gd")

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var panel: PanelContainer = null
var glass: ColorRect = null

var company_dot: ColorRect = null
var company_lbl: Label = null
var years_row: HBoxContainer = null
var table_vbox: VBoxContainer = null

var kpi_balance_lbl: Label = null
var kpi_own_lbl: Label = null
var kpi_loan_lbl: Label = null
var kpi_loan_sub_lbl: Label = null
var kpi_loan_bar: ProgressBar = null

var actions_row: HBoxContainer = null
var borrow_btn: Button = null
var borrow_max_btn: Button = null
var repay_btn: Button = null
var repay_max_btn: Button = null
var infra_btn: Button = null

var _font_regular: SystemFont = null
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

var _sb_btn_sec: StyleBoxFlat = null
var _sb_btn_sec_hov: StyleBoxFlat = null
var _sb_btn_borrow: StyleBoxFlat = null
var _sb_btn_borrow_hov: StyleBoxFlat = null
var _sb_btn_repay: StyleBoxFlat = null
var _sb_btn_repay_hov: StyleBoxFlat = null
var _sb_btn_dis: StyleBoxFlat = null
var _sb_close_norm: StyleBoxFlat = null
var _sb_close_hov: StyleBoxFlat = null

var _dragging: bool = false
var _drag_offset: Vector2 = Vector2.ZERO
var _was_open: bool = false
var _last_sig: String = ""

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_register_overlays()

func _register_overlays() -> void:
	if openttd != null and panel != null:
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

	_sb_btn_sec = _make_sb(Color(0.11, 0.16, 0.24, 0.80), Color(0.68, 0.80, 0.96, 0.20), 9, 12, 6, 12, 6)
	_sb_btn_sec_hov = _make_sb(Color(0.18, 0.26, 0.38, 0.94), Color(0.45, 0.78, 0.98, 0.55), 9, 12, 6, 12, 6)
	_sb_btn_borrow = _make_sb(Color(0.06, 0.42, 0.68, 0.84), Color(0.45, 0.82, 0.99, 0.65), 9, 12, 6, 12, 6)
	_sb_btn_borrow_hov = _make_sb(Color(0.08, 0.52, 0.82, 0.95), Color(0.65, 0.90, 1.0, 0.88), 9, 12, 6, 12, 6)
	_sb_btn_repay = _make_sb(Color(0.08, 0.46, 0.32, 0.84), Color(0.38, 0.90, 0.66, 0.62), 9, 12, 6, 12, 6)
	_sb_btn_repay_hov = _make_sb(Color(0.10, 0.56, 0.40, 0.95), Color(0.55, 0.96, 0.75, 0.88), 9, 12, 6, 12, 6)
	_sb_btn_dis = _make_sb(Color(0.08, 0.11, 0.17, 0.40), Color(0.50, 0.60, 0.72, 0.08), 9, 12, 6, 12, 6)
	_sb_close_norm = _make_sb(Color(0.0, 0.0, 0.0, 0.0), Color(0.0, 0.0, 0.0, 0.0), 8)
	_sb_close_hov = _make_sb(Color(0.18, 0.26, 0.38, 0.82), Color(0.45, 0.78, 0.98, 0.42), 8)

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
		mat.set_shader_parameter("blur_radius", 2.8)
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
	panel = PanelContainer.new()
	panel.name = "FinancesCard"
	panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	panel.custom_minimum_size = Vector2(640.0, 500.0)
	panel.size = Vector2(656.0, 566.0)

	var p_sb := StyleBoxFlat.new()
	p_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	p_sb.set_corner_radius_all(18)
	p_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.60)
	p_sb.shadow_size = 28
	p_sb.shadow_offset = Vector2(0.0, 10.0)
	panel.add_theme_stylebox_override("panel", p_sb)
	add_child(panel)

	glass = _create_glass_rect("FinancesGlass", 18.0)
	panel.add_child(glass)
	panel.resized.connect(_update_glass)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 20)
	pad.add_theme_constant_override("margin_right", 20)
	pad.add_theme_constant_override("margin_top", 14)
	pad.add_theme_constant_override("margin_bottom", 14)
	panel.add_child(pad)

	var root_vbox := VBoxContainer.new()
	root_vbox.add_theme_constant_override("separation", 10)
	pad.add_child(root_vbox)

	# Draggable Header
	var hdr := HBoxContainer.new()
	hdr.add_theme_constant_override("separation", 10)
	hdr.mouse_default_cursor_shape = Control.CURSOR_MOVE
	hdr.gui_input.connect(_on_header_gui_input)
	root_vbox.add_child(hdr)

	var badge := PanelContainer.new()
	badge.custom_minimum_size = Vector2(14, 14)
	badge.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	badge.mouse_filter = Control.MOUSE_FILTER_IGNORE
	badge.add_theme_stylebox_override("panel", _make_sb(Color(0.22, 0.74, 0.97, 1.0), Color(1, 1, 1, 0.3), 7))
	hdr.add_child(badge)

	company_dot = ColorRect.new()
	company_dot.custom_minimum_size = Vector2(14, 14)
	company_dot.color = Color(0.22, 0.74, 0.97, 1.0)
	company_dot.visible = false
	hdr.add_child(company_dot)
	# Store ref to badge background style via metadata on company_dot
	company_dot.set_meta("badge_panel", badge)

	var title_box := VBoxContainer.new()
	title_box.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title_box.mouse_filter = Control.MOUSE_FILTER_IGNORE
	title_box.add_theme_constant_override("separation", 1)
	hdr.add_child(title_box)

	company_lbl = Label.new()
	company_lbl.text = "Company Finances"
	company_lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
	company_lbl.add_theme_font_override("font", _font_bold)
	company_lbl.add_theme_font_size_override("font_size", 18)
	company_lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
	title_box.add_child(company_lbl)

	var sub_lbl := Label.new()
	sub_lbl.text = "Yearly Financial Statement"
	sub_lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
	sub_lbl.add_theme_font_override("font", _font_regular)
	sub_lbl.add_theme_font_size_override("font_size", 12)
	sub_lbl.add_theme_color_override("font_color", Color(0.62, 0.75, 0.88, 0.85))
	title_box.add_child(sub_lbl)

	var close_btn := Button.new()
	close_btn.custom_minimum_size = Vector2(30, 30)
	close_btn.focus_mode = Control.FOCUS_NONE
	close_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	close_btn.add_theme_stylebox_override("normal", _sb_close_norm)
	close_btn.add_theme_stylebox_override("hover", _sb_close_hov)
	close_btn.add_theme_stylebox_override("pressed", _sb_close_hov)
	var close_ic: MenuIconScript = MenuIconScript.new()
	close_ic.icon_name = "close"
	close_ic.icon_color = Color(0.84, 0.90, 0.98, 0.9)
	close_ic.set_anchors_preset(Control.PRESET_CENTER)
	close_ic.custom_minimum_size = Vector2(15, 15)
	close_ic.offset_left = -7.5
	close_ic.offset_top = -7.5
	close_ic.offset_right = 7.5
	close_ic.offset_bottom = 7.5
	close_btn.add_child(close_ic)
	close_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.finances_close()
	)
	hdr.add_child(close_btn)

	# Financial Table Card
	var tbl_card := PanelContainer.new()
	tbl_card.size_flags_vertical = Control.SIZE_EXPAND_FILL
	tbl_card.add_theme_stylebox_override("panel", _make_sb(Color(0.05, 0.08, 0.14, 0.72), Color(0.68, 0.80, 0.96, 0.14), 12, 12, 10, 12, 10))
	root_vbox.add_child(tbl_card)

	var tbl_outer := VBoxContainer.new()
	tbl_outer.add_theme_constant_override("separation", 6)
	tbl_card.add_child(tbl_outer)

	years_row = HBoxContainer.new()
	years_row.add_theme_constant_override("separation", 8)
	tbl_outer.add_child(years_row)

	var hdr_div := ColorRect.new()
	hdr_div.custom_minimum_size = Vector2(0.0, 1.0)
	hdr_div.mouse_filter = Control.MOUSE_FILTER_IGNORE
	hdr_div.color = Color(0.70, 0.84, 1.0, 0.18)
	tbl_outer.add_child(hdr_div)

	var tbl_scroll := ScrollContainer.new()
	tbl_scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	tbl_scroll.custom_minimum_size = Vector2(0.0, 376.0)
	tbl_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	tbl_outer.add_child(tbl_scroll)

	table_vbox = VBoxContainer.new()
	table_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	table_vbox.add_theme_constant_override("separation", 1)
	tbl_scroll.add_child(table_vbox)

	# KPI Cards Strip
	var kpi_row := HBoxContainer.new()
	kpi_row.add_theme_constant_override("separation", 10)
	root_vbox.add_child(kpi_row)

	# Card 1: Bank Balance
	var kpi1 := PanelContainer.new()
	kpi1.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	kpi1.add_theme_stylebox_override("panel", _make_sb(Color(0.07, 0.11, 0.18, 0.76), Color(0.68, 0.80, 0.96, 0.14), 11, 12, 8, 12, 8))
	kpi_row.add_child(kpi1)
	var k1_v := VBoxContainer.new()
	k1_v.add_theme_constant_override("separation", 2)
	kpi1.add_child(k1_v)
	var k1_t := Label.new()
	k1_t.text = "BANK BALANCE"
	k1_t.add_theme_font_override("font", _font_bold)
	k1_t.add_theme_font_size_override("font_size", 10)
	k1_t.add_theme_color_override("font_color", Color(0.58, 0.72, 0.88, 0.90))
	k1_v.add_child(k1_t)
	kpi_balance_lbl = Label.new()
	kpi_balance_lbl.text = "£100,000"
	kpi_balance_lbl.add_theme_font_override("font", _font_bold)
	kpi_balance_lbl.add_theme_font_size_override("font_size", 17)
	kpi_balance_lbl.add_theme_color_override("font_color", Color(0.42, 0.92, 0.68, 1.0))
	k1_v.add_child(kpi_balance_lbl)

	# Card 2: Own Funds
	var kpi2 := PanelContainer.new()
	kpi2.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	kpi2.add_theme_stylebox_override("panel", _make_sb(Color(0.07, 0.11, 0.18, 0.76), Color(0.68, 0.80, 0.96, 0.14), 11, 12, 8, 12, 8))
	kpi_row.add_child(kpi2)
	var k2_v := VBoxContainer.new()
	k2_v.add_theme_constant_override("separation", 2)
	kpi2.add_child(k2_v)
	var k2_t := Label.new()
	k2_t.text = "OWN FUNDS"
	k2_t.add_theme_font_override("font", _font_bold)
	k2_t.add_theme_font_size_override("font_size", 10)
	k2_t.add_theme_color_override("font_color", Color(0.58, 0.72, 0.88, 0.90))
	k2_v.add_child(k2_t)
	kpi_own_lbl = Label.new()
	kpi_own_lbl.text = "£0"
	kpi_own_lbl.add_theme_font_override("font", _font_bold)
	kpi_own_lbl.add_theme_font_size_override("font_size", 17)
	kpi_own_lbl.add_theme_color_override("font_color", Color(0.94, 0.97, 1.0, 1.0))
	k2_v.add_child(kpi_own_lbl)

	# Card 3: Current Loan
	var kpi3 := PanelContainer.new()
	kpi3.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	kpi3.size_flags_stretch_ratio = 1.25
	kpi3.add_theme_stylebox_override("panel", _make_sb(Color(0.07, 0.11, 0.18, 0.76), Color(0.68, 0.80, 0.96, 0.14), 11, 12, 8, 12, 8))
	kpi_row.add_child(kpi3)
	var k3_v := VBoxContainer.new()
	k3_v.add_theme_constant_override("separation", 3)
	kpi3.add_child(k3_v)
	var k3_top := HBoxContainer.new()
	k3_v.add_child(k3_top)
	var k3_t := Label.new()
	k3_t.text = "CURRENT LOAN"
	k3_t.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	k3_t.add_theme_font_override("font", _font_bold)
	k3_t.add_theme_font_size_override("font_size", 10)
	k3_t.add_theme_color_override("font_color", Color(0.58, 0.72, 0.88, 0.90))
	k3_top.add_child(k3_t)
	kpi_loan_sub_lbl = Label.new()
	kpi_loan_sub_lbl.text = "2% Interest"
	kpi_loan_sub_lbl.add_theme_font_override("font", _font_regular)
	kpi_loan_sub_lbl.add_theme_font_size_override("font_size", 10)
	kpi_loan_sub_lbl.add_theme_color_override("font_color", Color(0.70, 0.80, 0.92, 0.85))
	k3_top.add_child(kpi_loan_sub_lbl)

	kpi_loan_lbl = Label.new()
	kpi_loan_lbl.text = "£100,000"
	kpi_loan_lbl.add_theme_font_override("font", _font_bold)
	kpi_loan_lbl.add_theme_font_size_override("font_size", 17)
	kpi_loan_lbl.add_theme_color_override("font_color", Color(0.98, 0.78, 0.36, 1.0))
	k3_v.add_child(kpi_loan_lbl)

	kpi_loan_bar = ProgressBar.new()
	kpi_loan_bar.custom_minimum_size = Vector2(0.0, 4.0)
	kpi_loan_bar.max_value = 100.0
	kpi_loan_bar.value = 50.0
	kpi_loan_bar.show_percentage = false
	var bar_bg := StyleBoxFlat.new()
	bar_bg.bg_color = Color(0.14, 0.20, 0.28, 0.80)
	bar_bg.set_corner_radius_all(2)
	var bar_fg := StyleBoxFlat.new()
	bar_fg.bg_color = Color(0.96, 0.72, 0.28, 0.95)
	bar_fg.set_corner_radius_all(2)
	kpi_loan_bar.add_theme_stylebox_override("background", bar_bg)
	kpi_loan_bar.add_theme_stylebox_override("fill", bar_fg)
	k3_v.add_child(kpi_loan_bar)

	# Loan & Infra Action Buttons
	actions_row = HBoxContainer.new()
	actions_row.add_theme_constant_override("separation", 8)
	root_vbox.add_child(actions_row)

	borrow_btn = _make_action_btn("Borrow £10,000", _sb_btn_borrow, _sb_btn_borrow_hov)
	borrow_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.finances_borrow(false)
			_last_sig = ""
	)
	actions_row.add_child(borrow_btn)

	borrow_max_btn = _make_action_btn("Max", _sb_btn_sec, _sb_btn_sec_hov)
	borrow_max_btn.tooltip_text = "Borrow Maximum Available Loan"
	borrow_max_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.finances_borrow(true)
			_last_sig = ""
	)
	actions_row.add_child(borrow_max_btn)

	repay_btn = _make_action_btn("Repay £10,000", _sb_btn_repay, _sb_btn_repay_hov)
	repay_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.finances_repay(false)
			_last_sig = ""
	)
	actions_row.add_child(repay_btn)

	repay_max_btn = _make_action_btn("All", _sb_btn_sec, _sb_btn_sec_hov)
	repay_max_btn.tooltip_text = "Repay As Much Loan As Possible"
	repay_max_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.finances_repay(true)
			_last_sig = ""
	)
	actions_row.add_child(repay_max_btn)

	var act_sp := Control.new()
	act_sp.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	act_sp.mouse_filter = Control.MOUSE_FILTER_IGNORE
	actions_row.add_child(act_sp)

	infra_btn = _make_action_btn("Infrastructure", _sb_btn_sec, _sb_btn_sec_hov)
	infra_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.finances_show_infrastructure()
	)
	actions_row.add_child(infra_btn)

func _make_action_btn(txt: String, sb_n: StyleBoxFlat, sb_h: StyleBoxFlat) -> Button:
	var b := Button.new()
	b.text = txt
	b.focus_mode = Control.FOCUS_NONE
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.add_theme_font_override("font", _font_medium)
	b.add_theme_font_size_override("font_size", 14)
	b.add_theme_color_override("font_color", Color(0.95, 0.98, 1.0, 1.0))
	b.add_theme_color_override("font_disabled_color", Color(0.50, 0.58, 0.68, 0.65))
	b.add_theme_stylebox_override("normal", sb_n)
	b.add_theme_stylebox_override("hover", sb_h)
	b.add_theme_stylebox_override("pressed", sb_h)
	b.add_theme_stylebox_override("disabled", _sb_btn_dis)
	return b

func _on_header_gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		var mb := event as InputEventMouseButton
		if mb.button_index == MOUSE_BUTTON_LEFT:
			if mb.pressed:
				_dragging = true
				_drag_offset = get_global_mouse_position() - panel.position
			else:
				_dragging = false
	elif event is InputEventMouseMotion and _dragging:
		var vp := get_viewport_rect().size
		var np := get_global_mouse_position() - _drag_offset
		np.x = clampf(np.x, 8.0, maxf(8.0, vp.x - panel.size.x - 8.0))
		np.y = clampf(np.y, 8.0, maxf(8.0, vp.y - panel.size.y - 8.0))
		panel.position = np

func _unhandled_input(event: InputEvent) -> void:
	if not visible or openttd == null:
		return
	if event is InputEventKey:
		var ke := event as InputEventKey
		if ke.pressed and not ke.echo and ke.keycode == KEY_ESCAPE:
			openttd.finances_close()
			get_viewport().set_input_as_handled()

func _process(_delta: float) -> void:
	if openttd == null or not openttd.is_running() or not openttd.is_modern_menu_enabled():
		visible = false
		_was_open = false
		return

	var st: Dictionary = openttd.get_finances_state()
	if not bool(st.get("open", false)):
		visible = false
		_was_open = false
		_last_sig = ""
		return

	visible = true
	if not _was_open:
		_was_open = true
		_center_panel()

	var sig := "%d|%s|%s|%s|%d|%d" % [
		int(st.get("company_id", -1)),
		String(st.get("bank_balance_text", "")),
		String(st.get("current_loan_text", "")),
		String(st.get("max_loan_text", "")),
		1 if bool(st.get("can_borrow", false)) else 0,
		1 if bool(st.get("can_repay", false)) else 0,
	]
	var rows: Array = st.get("rows", [])
	for r in rows:
		var rd := r as Dictionary
		var fmts: Array = rd.get("formatted", [])
		for f in fmts:
			sig += "|%s" % String(f)

	if sig == _last_sig:
		return
	_last_sig = sig

	_apply_state(st)

func _center_panel() -> void:
	var vp := get_viewport_rect().size
	var pw := clampf(680.0, 520.0, vp.x - 24.0)
	var ph := clampf(646.0, 440.0, vp.y - 76.0)
	panel.size = Vector2(pw, ph)
	panel.position = Vector2((vp.x - pw) * 0.5, maxf(78.0, (vp.y - ph) * 0.5))
	_update_glass()

func _apply_state(st: Dictionary) -> void:
	company_lbl.text = String(st.get("company_name", "Finances"))
	var c_col := st.get("company_color", Color(0.22, 0.74, 0.97, 1.0)) as Color
	var badge := company_dot.get_meta("badge_panel") as PanelContainer
	if badge != null:
		badge.add_theme_stylebox_override("panel", _make_sb(c_col, Color(1, 1, 1, 0.35), 7))

	var years: Array = st.get("year_headers", [])
	var n_years := years.size()
	for c in years_row.get_children():
		c.queue_free()

	var cat_hdr := Label.new()
	cat_hdr.text = String(st.get("period_caption", "Year"))
	cat_hdr.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	cat_hdr.add_theme_font_override("font", _font_bold)
	cat_hdr.add_theme_font_size_override("font_size", 13)
	cat_hdr.add_theme_color_override("font_color", Color(0.62, 0.74, 0.88, 0.92))
	years_row.add_child(cat_hdr)

	for yi in range(n_years):
		var yl := Label.new()
		yl.text = String(years[yi])
		yl.custom_minimum_size = Vector2(118.0, 0.0)
		yl.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
		yl.add_theme_font_override("font", _font_bold)
		yl.add_theme_font_size_override("font_size", 14)
		yl.add_theme_color_override("font_color", Color(0.45, 0.82, 0.99, 1.0) if yi == n_years - 1 else Color(0.76, 0.84, 0.94, 0.88))
		years_row.add_child(yl)

	for c in table_vbox.get_children():
		c.queue_free()

	var rows: Array = st.get("rows", [])
	for r in rows:
		var rd := r as Dictionary
		var kind := int(rd.get("row_kind", 0))
		var lbl_txt := String(rd.get("label", ""))
		var vals: Array = rd.get("values", [0, 0, 0])
		var fmts: Array = rd.get("formatted", ["", "", ""])

		if kind == 1:
			var sec := Label.new()
			sec.text = lbl_txt.to_upper()
			sec.add_theme_font_override("font", _font_bold)
			sec.add_theme_font_size_override("font_size", 10)
			sec.add_theme_color_override("font_color", Color(0.45, 0.82, 0.99, 0.92))
			var sp_box := MarginContainer.new()
			sp_box.add_theme_constant_override("margin_top", 2)
			sp_box.add_child(sec)
			table_vbox.add_child(sp_box)
			continue

		if kind == 2 or kind == 3:
			var line := ColorRect.new()
			line.custom_minimum_size = Vector2(0.0, 1.0)
			line.mouse_filter = Control.MOUSE_FILTER_IGNORE
			line.color = Color(0.70, 0.84, 1.0, 0.24 if kind == 3 else 0.14)
			table_vbox.add_child(line)

		var row_holder: Control = null
		var row_hb := HBoxContainer.new()
		row_hb.add_theme_constant_override("separation", 8)
		if kind == 3:
			var card := PanelContainer.new()
			card.add_theme_stylebox_override("panel", _make_sb(Color(0.10, 0.16, 0.26, 0.72), Color(0.45, 0.82, 0.99, 0.22), 8, 8, 5, 8, 5))
			card.add_child(row_hb)
			row_holder = card
		else:
			row_holder = row_hb

		var l_lbl := Label.new()
		l_lbl.text = ("  " + lbl_txt) if kind == 0 else lbl_txt
		l_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		l_lbl.add_theme_font_override("font", _font_bold if kind >= 2 else _font_regular)
		l_lbl.add_theme_font_size_override("font_size", 14 if kind == 3 else 13)
		l_lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0) if kind >= 2 else Color(0.84, 0.90, 0.98, 0.92))
		row_hb.add_child(l_lbl)

		for yi in range(n_years):
			var v := int(vals[yi])
			var f_txt := String(fmts[yi])
			var v_lbl := Label.new()
			v_lbl.text = f_txt
			v_lbl.custom_minimum_size = Vector2(118.0, 0.0)
			v_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
			v_lbl.add_theme_font_override("font", _font_bold if kind >= 2 else _font_medium)
			v_lbl.add_theme_font_size_override("font_size", 14 if kind == 3 else 13)
			if v > 0:
				v_lbl.add_theme_color_override("font_color", Color(0.40, 0.92, 0.66, 1.0))
			elif v < 0:
				v_lbl.add_theme_color_override("font_color", Color(0.98, 0.50, 0.52, 1.0))
			else:
				v_lbl.add_theme_color_override("font_color", Color(0.50, 0.60, 0.72, 0.65))
			row_hb.add_child(v_lbl)

		table_vbox.add_child(row_holder)

	var bal := int(st.get("bank_balance", 0))
	kpi_balance_lbl.text = String(st.get("bank_balance_text", ""))
	kpi_balance_lbl.add_theme_color_override("font_color", Color(0.98, 0.48, 0.50, 1.0) if bal < 0 else Color(0.42, 0.92, 0.68, 1.0))

	var own := int(st.get("own_funds", 0))
	kpi_own_lbl.text = String(st.get("own_funds_text", ""))
	kpi_own_lbl.add_theme_color_override("font_color", Color(0.98, 0.52, 0.52, 1.0) if own < 0 else Color(0.94, 0.97, 1.0, 1.0))

	var cur_l := int(st.get("current_loan", 0))
	var max_l := int(st.get("max_loan", 1))
	kpi_loan_lbl.text = String(st.get("current_loan_text", ""))
	kpi_loan_sub_lbl.text = "%s · %s" % [String(st.get("max_loan_text", "")), String(st.get("interest_rate_text", ""))]
	kpi_loan_bar.max_value = maxf(1.0, float(max_l))
	kpi_loan_bar.value = clampf(float(cur_l), 0.0, float(max_l))

	var is_local := bool(st.get("is_local_company", false))
	borrow_btn.visible = is_local
	borrow_max_btn.visible = is_local
	repay_btn.visible = is_local
	repay_max_btn.visible = is_local
	if is_local:
		borrow_btn.text = String(st.get("borrow_btn_text", "Borrow"))
		repay_btn.text = String(st.get("repay_btn_text", "Repay"))
		borrow_btn.disabled = not bool(st.get("can_borrow", false))
		borrow_max_btn.disabled = borrow_btn.disabled
		repay_btn.disabled = not bool(st.get("can_repay", false))
		repay_max_btn.disabled = repay_btn.disabled

	_update_glass()
