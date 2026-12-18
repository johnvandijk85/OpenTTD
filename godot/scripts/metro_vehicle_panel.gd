extends Control

const MenuIconScript = preload("res://scripts/menu_icon.gd")

signal inspect_line_requested(line_id: int)

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var main_win: PanelContainer = null
var details_win: PanelContainer = null
var orders_win: PanelContainer = null
var rename_win: PanelContainer = null

# Back-compat alias kept for existing overlay/test expectations
var panel: PanelContainer = null

var _train_id: int = 0
var _line_id: int = 0
var _model_id: int = 0
var _next_st_tx: int = -1
var _next_st_ty: int = -1
var _selected_order_idx: int = -1

var _positioned_once: bool = false
var _shaded: bool = false
var _details_shaded: bool = false
var _orders_shaded: bool = false
var _sticky_main: bool = false
var _sticky_details: bool = false
var _sticky_orders: bool = false
var _details_tab: int = 0 # 0=Cargo, 1=Information, 2=Total / Metro
var _last_orders_sig: String = ""

var _drag_win: Control = null
var _drag_offset: Vector2 = Vector2.ZERO
var _resize_win: Control = null
var _resize_start_mouse: Vector2 = Vector2.ZERO
var _resize_start_size: Vector2 = Vector2.ZERO

# Main VehicleView widgets
var _stripe: ColorRect = null
var _caption_lbl: Label = null
var _main_shade_icon: MenuIconScript = null
var _main_sticky_icon: MenuIconScript = null
var _main_sticky_btn: Button = null
var _main_body_pad: MarginContainer = null
var _preview_rect: TextureRect = null
var _level_badge: Label = null

var _btn_depot_line: Button = null
var _btn_clone: Button = null
var _btn_reverse: Button = null
var _btn_orders: Button = null
var _btn_details: Button = null

var _status_btn: Button = null
var _status_dot: ColorRect = null
var _status_lbl: Label = null
var _order_loc_btn: Button = null

# Details sub-window widgets (mirrors _nested_train_vehicle_details_widgets)
var _det_caption_lbl: Label = null
var _det_shade_icon: MenuIconScript = null
var _det_sticky_icon: MenuIconScript = null
var _det_sticky_btn: Button = null
var _det_body_pad: MarginContainer = null
var _det_top_line1: Label = null
var _det_top_line2: Label = null
var _det_top_line3: Label = null
var _det_matrix_vbox: VBoxContainer = null
var _det_tab_btns: Array[Button] = []

# Orders sub-window widgets (mirrors _nested_orders_train_widgets)
var _ord_caption_lbl: Label = null
var _ord_shade_icon: MenuIconScript = null
var _ord_sticky_icon: MenuIconScript = null
var _ord_sticky_btn: Button = null
var _ord_body_pad: MarginContainer = null
var _ord_list_vbox: VBoxContainer = null
var _ord_pick_btn: Button = null
var _ord_loop_btn: Button = null

# Rename popup widgets
var _rename_edit: LineEdit = null

var _font_regular: SystemFont = null
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

var _sb_win: StyleBoxFlat = null
var _sb_caption: StyleBoxFlat = null
var _sb_chrome_n: StyleBoxFlat = null
var _sb_chrome_h: StyleBoxFlat = null
var _sb_chrome_act: StyleBoxFlat = null
var _sb_chrome_close_h: StyleBoxFlat = null
var _sb_inset: StyleBoxFlat = null
var _sb_lowered: StyleBoxFlat = null
var _sb_panel_box: StyleBoxFlat = null
var _sb_btn_n: StyleBoxFlat = null
var _sb_btn_h: StyleBoxFlat = null
var _sb_btn_act: StyleBoxFlat = null
var _sb_btn_danger_h: StyleBoxFlat = null

const MAIN_DEFAULT_SIZE := Vector2(394.0, 214.0)
const DETAILS_DEFAULT_SIZE := Vector2(405.0, 206.0)
const ORDERS_DEFAULT_SIZE := Vector2(376.0, 212.0)

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_register_overlays()
	if world_3d != null:
		if not world_3d.metro_train_clicked.is_connected(open_train):
			world_3d.metro_train_clicked.connect(open_train)
		if not world_3d.metro_changed.is_connected(_on_metro_changed):
			world_3d.metro_changed.connect(_on_metro_changed)
		_bind_preview_texture()

func _register_overlays() -> void:
	if openttd == null:
		return
	for w in [main_win, details_win, orders_win, rename_win]:
		if w != null:
			openttd.add_ui_overlay_control(w)

func _bind_preview_texture() -> void:
	if world_3d != null and _preview_rect != null:
		var tex: Texture2D = world_3d.get_metro_preview_texture()
		if tex != null:
			_preview_rect.texture = tex

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	visible = false

	_init_styles()
	_build_main_window()
	_build_details_window()
	_build_orders_window()
	_build_rename_window()
	panel = main_win
	_register_overlays()
	_bind_preview_texture()

func _c8(r: int, g: int, b: int, a: int = 255) -> Color:
	return Color(float(r) / 255.0, float(g) / 255.0, float(b) / 255.0, float(a) / 255.0)

func _make_sb(bg: Color, border: Color, radius: int, bw: int = 1, ml: float = 0.0, mt: float = 0.0, mr: float = 0.0, mb: float = 0.0) -> StyleBoxFlat:
	var sb := StyleBoxFlat.new()
	sb.bg_color = bg
	sb.border_width_left = bw
	sb.border_width_top = bw
	sb.border_width_right = bw
	sb.border_width_bottom = bw
	sb.border_color = border
	sb.set_corner_radius_all(radius)
	if ml != 0.0 or mt != 0.0 or mr != 0.0 or mb != 0.0:
		sb.content_margin_left = ml
		sb.content_margin_top = mt
		sb.content_margin_right = mr
		sb.content_margin_bottom = mb
	return sb

func _init_styles() -> void:
	var families := PackedStringArray(["SF Pro Text", "SF Pro Display", "Inter", "Helvetica Neue", "Arial", "DejaVu Sans"])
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

	_sb_win = _make_sb(_c8(14, 22, 34, 244), _c8(58, 82, 112, 248), 5, 1)
	_sb_win.shadow_color = Color(0.0, 0.02, 0.06, 0.52)
	_sb_win.shadow_size = 16
	_sb_win.shadow_offset = Vector2(0.0, 5.0)

	_sb_caption = StyleBoxFlat.new()
	_sb_caption.bg_color = _c8(20, 32, 49, 250)
	_sb_caption.border_width_bottom = 1
	_sb_caption.border_color = _c8(56, 80, 112, 250)
	_sb_caption.corner_radius_top_left = 4
	_sb_caption.corner_radius_top_right = 4

	_sb_chrome_n = StyleBoxFlat.new()
	_sb_chrome_n.bg_color = Color(0, 0, 0, 0)
	_sb_chrome_h = _make_sb(_c8(36, 56, 84, 235), _c8(96, 150, 210, 180), 3, 1)
	_sb_chrome_act = _make_sb(_c8(16, 112, 184, 255), _c8(96, 204, 255, 255), 3, 1)
	_sb_chrome_close_h = _make_sb(_c8(176, 42, 54, 245), _c8(244, 114, 124, 255), 3, 1)

	_sb_inset = _make_sb(_c8(9, 15, 25, 248), _c8(48, 68, 96, 250), 5, 1, 2, 2, 2, 2)
	_sb_lowered = _make_sb(_c8(9, 15, 25, 244), _c8(48, 68, 96, 248), 5, 1, 8, 6, 8, 6)
	_sb_panel_box = _make_sb(_c8(16, 26, 40, 242), _c8(54, 78, 108, 248), 5, 1, 8, 6, 8, 6)

	_sb_btn_n = _make_sb(_c8(29, 43, 63, 255), _c8(74, 102, 138, 255), 5, 1, 4, 2, 4, 2)
	_sb_btn_h = _make_sb(_c8(38, 58, 86, 255), _c8(102, 168, 230, 255), 5, 1, 4, 2, 4, 2)
	_sb_btn_act = _make_sb(_c8(16, 112, 184, 255), _c8(96, 204, 255, 255), 5, 1, 4, 2, 4, 2)
	_sb_btn_danger_h = _make_sb(_c8(156, 40, 52, 255), _c8(244, 114, 124, 255), 5, 1, 4, 2, 4, 2)

func _make_icon_btn(icon_name: String, tip: String, w: float = 26.0, h: float = 26.0, chrome: bool = false, close_style: bool = false, icon_col: Color = Color(0.855, 0.910, 0.972, 0.96)) -> Button:
	var btn := Button.new()
	btn.custom_minimum_size = Vector2(w, h)
	btn.tooltip_text = tip
	btn.focus_mode = Control.FOCUS_NONE
	btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	btn.add_theme_stylebox_override("normal", _sb_chrome_n if chrome else _sb_btn_n)
	btn.add_theme_stylebox_override("hover", _sb_chrome_close_h if close_style else (_sb_chrome_h if chrome else _sb_btn_h))
	btn.add_theme_stylebox_override("pressed", _sb_chrome_act if chrome else _sb_btn_act)

	var ic: MenuIconScript = MenuIconScript.new()
	ic.name = "Icon"
	ic.icon_name = icon_name
	ic.icon_color = icon_col
	ic.set_anchors_preset(Control.PRESET_CENTER)
	ic.custom_minimum_size = Vector2(14, 14)
	ic.offset_left = -7.0
	ic.offset_top = -7.0
	ic.offset_right = 7.0
	ic.offset_bottom = 7.0
	btn.add_child(ic)
	return btn

func _make_text_btn(text_str: String, sb_n: StyleBoxFlat = null, sb_h: StyleBoxFlat = null, font_sz: int = 11, bold: bool = false) -> Button:
	var b := Button.new()
	b.text = text_str
	b.focus_mode = Control.FOCUS_NONE
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.add_theme_font_override("font", _font_bold if bold else _font_medium)
	b.add_theme_font_size_override("font_size", font_sz)
	b.add_theme_color_override("font_color", _c8(232, 240, 250))
	b.add_theme_color_override("font_hover_color", Color(1.0, 1.0, 1.0, 1.0))
	b.add_theme_stylebox_override("normal", sb_n if sb_n != null else _sb_btn_n)
	b.add_theme_stylebox_override("hover", sb_h if sb_h != null else _sb_btn_h)
	b.add_theme_stylebox_override("pressed", _sb_btn_act)
	return b

func _make_resize_handle(target_win: Control, min_sz: Vector2) -> Control:
	var box := PanelContainer.new()
	box.custom_minimum_size = Vector2(24.0, 24.0)
	box.mouse_default_cursor_shape = Control.CURSOR_FDIAGSIZE
	box.add_theme_stylebox_override("panel", _sb_btn_n)
	var ic: MenuIconScript = MenuIconScript.new()
	ic.icon_name = "resize_corner"
	ic.icon_color = _c8(168, 196, 228)
	ic.set_anchors_preset(Control.PRESET_CENTER)
	ic.custom_minimum_size = Vector2(12, 12)
	box.add_child(ic)
	box.gui_input.connect(func(ev: InputEvent) -> void:
		if ev is InputEventMouseButton:
			var mb := ev as InputEventMouseButton
			if mb.button_index == MOUSE_BUTTON_LEFT:
				if mb.pressed:
					_resize_win = target_win
					_resize_start_mouse = get_global_mouse_position()
					_resize_start_size = target_win.size
				elif _resize_win == target_win:
					_resize_win = null
		elif ev is InputEventMouseMotion and _resize_win == target_win:
			var d := get_global_mouse_position() - _resize_start_mouse
			target_win.size = Vector2(maxf(min_sz.x, _resize_start_size.x + d.x), maxf(min_sz.y, _resize_start_size.y + d.y))
	)
	return box

func _bind_title_drag(title_bar: Control, target_win: Control) -> void:
	title_bar.mouse_default_cursor_shape = Control.CURSOR_MOVE
	title_bar.gui_input.connect(func(ev: InputEvent) -> void:
		if ev is InputEventMouseButton:
			var mb := ev as InputEventMouseButton
			if mb.button_index == MOUSE_BUTTON_LEFT:
				if mb.pressed:
					_drag_win = target_win
					_drag_offset = get_global_mouse_position() - target_win.position
				elif _drag_win == target_win:
					_drag_win = null
		elif ev is InputEventMouseMotion and _drag_win == target_win:
			var vp_sz := get_viewport_rect().size
			var np := get_global_mouse_position() - _drag_offset
			np.x = clampf(np.x, 4.0, maxf(4.0, vp_sz.x - target_win.size.x - 4.0))
			np.y = clampf(np.y, 40.0, maxf(40.0, vp_sz.y - target_win.size.y - 4.0))
			target_win.position = np
	)

func _build_main_window() -> void:
	main_win = PanelContainer.new()
	main_win.name = "MetroVehicleWindow"
	main_win.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	main_win.position = Vector2(364.0, 52.0)
	main_win.custom_minimum_size = Vector2(310.0, 26.0)
	main_win.size = MAIN_DEFAULT_SIZE
	main_win.add_theme_stylebox_override("panel", _sb_win)
	add_child(main_win)

	var rv := VBoxContainer.new()
	rv.add_theme_constant_override("separation", 0)
	main_win.add_child(rv)

	# Title bar matching _nested_vehicle_view_widgets 1-to-1:
	# [X] [Rename] [Line Stripe] [Caption] [Location] [Shade] [DefSize] [Sticky]
	var tbar := PanelContainer.new()
	tbar.custom_minimum_size = Vector2(0.0, 26.0)
	tbar.add_theme_stylebox_override("panel", _sb_caption)
	_bind_title_drag(tbar, main_win)
	rv.add_child(tbar)

	var trow := HBoxContainer.new()
	trow.add_theme_constant_override("separation", 0)
	trow.mouse_filter = Control.MOUSE_FILTER_PASS
	tbar.add_child(trow)

	var close_btn := _make_icon_btn("close", "Close window", 24.0, 26.0, true, true)
	close_btn.pressed.connect(close_panel)
	trow.add_child(close_btn)

	var rename_btn := _make_icon_btn("rename", "Rename metro train", 24.0, 26.0, true)
	rename_btn.pressed.connect(_open_rename_dialog)
	trow.add_child(rename_btn)

	_stripe = ColorRect.new()
	_stripe.custom_minimum_size = Vector2(4.0, 24.0)
	_stripe.color = Color.CYAN
	_stripe.mouse_filter = Control.MOUSE_FILTER_PASS
	trow.add_child(_stripe)

	_caption_lbl = Label.new()
	_caption_lbl.text = "Metro Train #1"
	_caption_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_caption_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_caption_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_caption_lbl.clip_text = true
	_caption_lbl.mouse_filter = Control.MOUSE_FILTER_PASS
	_caption_lbl.add_theme_font_override("font", _font_bold)
	_caption_lbl.add_theme_font_size_override("font_size", 12)
	_caption_lbl.add_theme_color_override("font_color", _c8(232, 240, 250))
	trow.add_child(_caption_lbl)

	var loc_btn := _make_icon_btn("target", "Center main view on metro train", 24.0, 26.0, true)
	loc_btn.pressed.connect(func() -> void:
		if world_3d != null and _train_id > 0:
			world_3d.jump_to_metro_train(_train_id)
	)
	trow.add_child(loc_btn)

	var shade_btn := _make_icon_btn("sort_asc", "Shade / unshade window", 24.0, 26.0, true)
	_main_shade_icon = shade_btn.get_node("Icon") as MenuIconScript
	shade_btn.pressed.connect(_on_toggle_shade)
	trow.add_child(shade_btn)

	var def_btn := _make_icon_btn("defsize", "Reset default window size", 24.0, 26.0, true)
	def_btn.pressed.connect(func() -> void:
		if _shaded:
			_on_toggle_shade()
		main_win.size = MAIN_DEFAULT_SIZE
	)
	trow.add_child(def_btn)

	_main_sticky_btn = _make_icon_btn("sticky", "Pin / Follow metro train with camera", 24.0, 26.0, true, false, _c8(116, 152, 192))
	_main_sticky_icon = _main_sticky_btn.get_node("Icon") as MenuIconScript
	_main_sticky_btn.pressed.connect(func() -> void:
		_sticky_main = not _sticky_main
		if world_3d != null and _train_id > 0:
			world_3d.set_follow_metro_train(_train_id if _sticky_main else 0)
		_refresh_now()
	)
	trow.add_child(_main_sticky_btn)

	# Body
	_main_body_pad = MarginContainer.new()
	_main_body_pad.size_flags_vertical = Control.SIZE_EXPAND_FILL
	_main_body_pad.add_theme_constant_override("margin_left", 4)
	_main_body_pad.add_theme_constant_override("margin_right", 4)
	_main_body_pad.add_theme_constant_override("margin_top", 4)
	_main_body_pad.add_theme_constant_override("margin_bottom", 4)
	rv.add_child(_main_body_pad)

	var body_v := VBoxContainer.new()
	body_v.size_flags_vertical = Control.SIZE_EXPAND_FILL
	body_v.add_theme_constant_override("separation", 4)
	_main_body_pad.add_child(body_v)

	# Middle Row: Inset Live 3D Viewport + Vertical 5-Button Column
	var mid := HBoxContainer.new()
	mid.size_flags_vertical = Control.SIZE_EXPAND_FILL
	mid.add_theme_constant_override("separation", 3)
	body_v.add_child(mid)

	var vp_frame := PanelContainer.new()
	vp_frame.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	vp_frame.size_flags_vertical = Control.SIZE_EXPAND_FILL
	vp_frame.add_theme_stylebox_override("panel", _sb_inset)
	mid.add_child(vp_frame)

	var vp_box := Control.new()
	vp_box.custom_minimum_size = Vector2(260.0, 120.0)
	vp_box.clip_contents = true
	vp_box.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	vp_box.gui_input.connect(func(ev: InputEvent) -> void:
		if ev is InputEventMouseButton:
			var mb := ev as InputEventMouseButton
			if mb.pressed and mb.button_index == MOUSE_BUTTON_LEFT and world_3d != null and _train_id > 0:
				world_3d.jump_to_metro_train(_train_id)
	)
	vp_frame.add_child(vp_box)

	_preview_rect = TextureRect.new()
	_preview_rect.name = "LiveMetroViewport"
	_preview_rect.set_anchors_preset(Control.PRESET_FULL_RECT)
	_preview_rect.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_preview_rect.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
	_preview_rect.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	vp_box.add_child(_preview_rect)

	var badge_p := PanelContainer.new()
	badge_p.position = Vector2(5.0, 5.0)
	badge_p.mouse_filter = Control.MOUSE_FILTER_IGNORE
	badge_p.add_theme_stylebox_override("panel", _make_sb(_c8(10, 18, 30, 200), _c8(64, 178, 224, 170), 4, 1, 5, 1, 5, 1))
	vp_box.add_child(badge_p)

	_level_badge = Label.new()
	_level_badge.text = "L-1 Shallow"
	_level_badge.add_theme_font_override("font", _font_bold)
	_level_badge.add_theme_font_size_override("font_size", 10)
	_level_badge.add_theme_color_override("font_color", _c8(130, 232, 255))
	badge_p.add_child(_level_badge)

	# Right vertical stack matching Train #2's 5 slots + filler panel
	var side_col := VBoxContainer.new()
	side_col.add_theme_constant_override("separation", 2)
	mid.add_child(side_col)

	_btn_depot_line = _make_icon_btn("build_metro", "Open Metro Depot & Line Builder", 26.0, 24.0, false, false, _c8(242, 168, 72))
	_btn_depot_line.pressed.connect(func() -> void:
		if _line_id > 0:
			inspect_line_requested.emit(_line_id)
	)
	side_col.add_child(_btn_depot_line)

	_btn_clone = _make_icon_btn("clone", "Clone metro train onto this line", 26.0, 24.0, false, false, _c8(126, 222, 255))
	_btn_clone.pressed.connect(func() -> void:
		if world_3d != null and _line_id > 0:
			var nid := world_3d.metro_buy_train(_line_id, _model_id)
			if nid > 0:
				open_train(nid)
	)
	side_col.add_child(_btn_clone)

	_btn_reverse = _make_icon_btn("reverse", "Turn metro train around", 26.0, 24.0, false, false, _c8(245, 194, 72))
	_btn_reverse.pressed.connect(func() -> void:
		if world_3d != null and _train_id > 0:
			world_3d.metro_reverse_train(_train_id)
			_refresh_now()
	)
	side_col.add_child(_btn_reverse)

	_btn_orders = _make_icon_btn("orders_arrow", "Show metro train orders", 26.0, 24.0, false, false, _c8(245, 194, 72))
	_btn_orders.pressed.connect(func() -> void:
		set_orders_visible(not orders_win.visible)
	)
	side_col.add_child(_btn_orders)

	_btn_details = _make_icon_btn("details_sheet", "Show metro train details", 26.0, 24.0, false, false, _c8(220, 232, 248))
	_btn_details.pressed.connect(func() -> void:
		set_details_visible(not details_win.visible)
	)
	side_col.add_child(_btn_details)

	var filler := Panel.new()
	filler.custom_minimum_size = Vector2(26.0, 6.0)
	filler.size_flags_vertical = Control.SIZE_EXPAND_FILL
	filler.add_theme_stylebox_override("panel", _sb_panel_box)
	side_col.add_child(filler)

	# Bottom Row: [ (dot) Status / Start-Stop ] [ Target ] [ Resize ]
	var bot := HBoxContainer.new()
	bot.add_theme_constant_override("separation", 3)
	body_v.add_child(bot)

	_status_btn = Button.new()
	_status_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_status_btn.custom_minimum_size = Vector2(0.0, 24.0)
	_status_btn.focus_mode = Control.FOCUS_NONE
	_status_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	_status_btn.tooltip_text = "Click to Start / Stop metro train"
	_status_btn.add_theme_stylebox_override("normal", _sb_btn_n)
	_status_btn.add_theme_stylebox_override("hover", _sb_btn_h)
	_status_btn.add_theme_stylebox_override("pressed", _sb_btn_act)
	_status_btn.pressed.connect(_on_toggle_stop_pressed)
	bot.add_child(_status_btn)

	var st_hbox := HBoxContainer.new()
	st_hbox.set_anchors_preset(Control.PRESET_FULL_RECT)
	st_hbox.mouse_filter = Control.MOUSE_FILTER_IGNORE
	st_hbox.add_theme_constant_override("separation", 6)
	var st_pad := MarginContainer.new()
	st_pad.set_anchors_preset(Control.PRESET_FULL_RECT)
	st_pad.mouse_filter = Control.MOUSE_FILTER_IGNORE
	st_pad.add_theme_constant_override("margin_left", 7)
	st_pad.add_theme_constant_override("margin_right", 6)
	_status_btn.add_child(st_pad)
	st_pad.add_child(st_hbox)

	_status_dot = ColorRect.new()
	_status_dot.custom_minimum_size = Vector2(8.0, 8.0)
	_status_dot.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	_status_dot.color = _c8(92, 224, 112)
	_status_dot.mouse_filter = Control.MOUSE_FILTER_IGNORE
	st_hbox.add_child(_status_dot)

	_status_lbl = Label.new()
	_status_lbl.text = "Stopped"
	_status_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_status_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_status_lbl.clip_text = true
	_status_lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_status_lbl.add_theme_font_override("font", _font_medium)
	_status_lbl.add_theme_font_size_override("font_size", 11)
	_status_lbl.add_theme_color_override("font_color", _c8(152, 220, 255))
	st_hbox.add_child(_status_lbl)

	_order_loc_btn = _make_icon_btn("target", "Go to next destination station", 26.0, 24.0)
	_order_loc_btn.pressed.connect(func() -> void:
		if world_3d != null and _next_st_tx >= 0 and _next_st_ty >= 0:
			if not world_3d.is_underground_view():
				world_3d.set_underground_view(true, -1)
			world_3d.jump_to_tile(_next_st_tx, _next_st_ty)
	)
	bot.add_child(_order_loc_btn)

	bot.add_child(_make_resize_handle(main_win, Vector2(310.0, 175.0)))

func _build_details_window() -> void:
	details_win = PanelContainer.new()
	details_win.name = "MetroDetailsWindow"
	details_win.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	details_win.visible = false
	details_win.position = Vector2(364.0, 274.0)
	details_win.size = DETAILS_DEFAULT_SIZE
	details_win.add_theme_stylebox_override("panel", _sb_win)
	add_child(details_win)

	var rv := VBoxContainer.new()
	rv.add_theme_constant_override("separation", 0)
	details_win.add_child(rv)

	# Title bar mirroring _nested_train_vehicle_details_widgets
	var tbar := PanelContainer.new()
	tbar.custom_minimum_size = Vector2(0.0, 26.0)
	tbar.add_theme_stylebox_override("panel", _sb_caption)
	_bind_title_drag(tbar, details_win)
	rv.add_child(tbar)

	var trow := HBoxContainer.new()
	trow.add_theme_constant_override("separation", 0)
	trow.mouse_filter = Control.MOUSE_FILTER_PASS
	tbar.add_child(trow)

	var close_btn := _make_icon_btn("close", "Close Details window", 24.0, 26.0, true, true)
	close_btn.pressed.connect(func() -> void: set_details_visible(false))
	trow.add_child(close_btn)

	_det_caption_lbl = Label.new()
	_det_caption_lbl.text = "Metro Train #1 (Details)"
	_det_caption_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_det_caption_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_det_caption_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_det_caption_lbl.clip_text = true
	_det_caption_lbl.mouse_filter = Control.MOUSE_FILTER_PASS
	_det_caption_lbl.add_theme_font_override("font", _font_bold)
	_det_caption_lbl.add_theme_font_size_override("font_size", 12)
	_det_caption_lbl.add_theme_color_override("font_color", _c8(232, 240, 250))
	trow.add_child(_det_caption_lbl)

	var sh_btn := _make_icon_btn("sort_asc", "Shade window", 24.0, 26.0, true)
	_det_shade_icon = sh_btn.get_node("Icon") as MenuIconScript
	sh_btn.pressed.connect(func() -> void:
		_details_shaded = not _details_shaded
		_det_body_pad.visible = not _details_shaded
		_det_shade_icon.icon_name = "sort_desc" if _details_shaded else "sort_asc"
		_det_shade_icon.queue_redraw()
		details_win.size = Vector2(details_win.size.x, 26.0) if _details_shaded else DETAILS_DEFAULT_SIZE
	)
	trow.add_child(sh_btn)

	var def_btn := _make_icon_btn("defsize", "Reset size", 24.0, 26.0, true)
	def_btn.pressed.connect(func() -> void:
		if _details_shaded:
			_details_shaded = false
			_det_body_pad.visible = true
		details_win.size = DETAILS_DEFAULT_SIZE
	)
	trow.add_child(def_btn)

	_det_sticky_btn = _make_icon_btn("sticky", "Pin Details window open", 24.0, 26.0, true, false, _c8(116, 152, 192))
	_det_sticky_icon = _det_sticky_btn.get_node("Icon") as MenuIconScript
	_det_sticky_btn.pressed.connect(func() -> void:
		_sticky_details = not _sticky_details
		_refresh_details_window()
	)
	trow.add_child(_det_sticky_btn)

	_det_body_pad = MarginContainer.new()
	_det_body_pad.size_flags_vertical = Control.SIZE_EXPAND_FILL
	_det_body_pad.add_theme_constant_override("margin_left", 4)
	_det_body_pad.add_theme_constant_override("margin_right", 4)
	_det_body_pad.add_theme_constant_override("margin_top", 4)
	_det_body_pad.add_theme_constant_override("margin_bottom", 4)
	rv.add_child(_det_body_pad)

	var dv := VBoxContainer.new()
	dv.size_flags_vertical = Control.SIZE_EXPAND_FILL
	dv.add_theme_constant_override("separation", 4)
	_det_body_pad.add_child(dv)

	# WID_VD_TOP_DETAILS
	var top_p := PanelContainer.new()
	top_p.add_theme_stylebox_override("panel", _sb_panel_box)
	dv.add_child(top_p)
	var tv := VBoxContainer.new()
	tv.add_theme_constant_override("separation", 2)
	top_p.add_child(tv)

	_det_top_line1 = Label.new()
	_det_top_line1.add_theme_font_override("font", _font_medium)
	_det_top_line1.add_theme_font_size_override("font_size", 11)
	_det_top_line1.add_theme_color_override("font_color", _c8(230, 238, 248))
	tv.add_child(_det_top_line1)

	_det_top_line2 = Label.new()
	_det_top_line2.add_theme_font_override("font", _font_regular)
	_det_top_line2.add_theme_font_size_override("font_size", 11)
	_det_top_line2.add_theme_color_override("font_color", _c8(188, 214, 242))
	tv.add_child(_det_top_line2)

	_det_top_line3 = Label.new()
	_det_top_line3.add_theme_font_override("font", _font_medium)
	_det_top_line3.add_theme_font_size_override("font_size", 11)
	tv.add_child(_det_top_line3)

	# WID_VD_MATRIX
	var mat_p := PanelContainer.new()
	mat_p.size_flags_vertical = Control.SIZE_EXPAND_FILL
	mat_p.add_theme_stylebox_override("panel", _sb_lowered)
	dv.add_child(mat_p)

	_det_matrix_vbox = VBoxContainer.new()
	_det_matrix_vbox.add_theme_constant_override("separation", 4)
	mat_p.add_child(_det_matrix_vbox)

	# Bottom Tab Row mirroring [Cargo | Information | Total] + [Resize]
	var tab_row := HBoxContainer.new()
	tab_row.add_theme_constant_override("separation", 3)
	dv.add_child(tab_row)

	_det_tab_btns.clear()
	var tab_names := ["Cargo", "Information", "Total / Metro"]
	for i in range(3):
		var idx := i
		var tb := _make_text_btn(tab_names[i], _sb_btn_n, _sb_btn_h, 11, false)
		tb.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		tb.custom_minimum_size = Vector2(0.0, 24.0)
		tb.pressed.connect(func() -> void:
			_details_tab = idx
			_refresh_details_window()
		)
		tab_row.add_child(tb)
		_det_tab_btns.append(tb)

	tab_row.add_child(_make_resize_handle(details_win, Vector2(340.0, 165.0)))

func _build_orders_window() -> void:
	orders_win = PanelContainer.new()
	orders_win.name = "MetroOrdersWindow"
	orders_win.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	orders_win.visible = false
	orders_win.position = Vector2(780.0, 274.0)
	orders_win.size = ORDERS_DEFAULT_SIZE
	orders_win.add_theme_stylebox_override("panel", _sb_win)
	add_child(orders_win)

	var rv := VBoxContainer.new()
	rv.add_theme_constant_override("separation", 0)
	orders_win.add_child(rv)

	# Title bar mirroring _nested_orders_train_widgets:
	# [X] [Centered Caption] [Line Button (in Timetable slot)] [Shade] [DefSize] [Sticky]
	var tbar := PanelContainer.new()
	tbar.custom_minimum_size = Vector2(0.0, 26.0)
	tbar.add_theme_stylebox_override("panel", _sb_caption)
	_bind_title_drag(tbar, orders_win)
	rv.add_child(tbar)

	var trow := HBoxContainer.new()
	trow.add_theme_constant_override("separation", 0)
	trow.mouse_filter = Control.MOUSE_FILTER_PASS
	tbar.add_child(trow)

	var close_btn := _make_icon_btn("close", "Close Orders window", 24.0, 26.0, true, true)
	close_btn.pressed.connect(func() -> void: set_orders_visible(false))
	trow.add_child(close_btn)

	_ord_caption_lbl = Label.new()
	_ord_caption_lbl.text = "Metro Train #1 (Orders)"
	_ord_caption_lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ord_caption_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_ord_caption_lbl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	_ord_caption_lbl.clip_text = true
	_ord_caption_lbl.mouse_filter = Control.MOUSE_FILTER_PASS
	_ord_caption_lbl.add_theme_font_override("font", _font_bold)
	_ord_caption_lbl.add_theme_font_size_override("font_size", 12)
	_ord_caption_lbl.add_theme_color_override("font_color", _c8(232, 240, 250))
	trow.add_child(_ord_caption_lbl)

	var line_hdr_btn := _make_text_btn("Line", _sb_chrome_n, _sb_chrome_h, 11, false)
	line_hdr_btn.custom_minimum_size = Vector2(42.0, 26.0)
	line_hdr_btn.tooltip_text = "Open Metro Line Builder"
	line_hdr_btn.pressed.connect(func() -> void:
		if _line_id > 0:
			inspect_line_requested.emit(_line_id)
	)
	trow.add_child(line_hdr_btn)

	var sh_btn := _make_icon_btn("sort_asc", "Shade window", 24.0, 26.0, true)
	_ord_shade_icon = sh_btn.get_node("Icon") as MenuIconScript
	sh_btn.pressed.connect(func() -> void:
		_orders_shaded = not _orders_shaded
		_ord_body_pad.visible = not _orders_shaded
		_ord_shade_icon.icon_name = "sort_desc" if _orders_shaded else "sort_asc"
		_ord_shade_icon.queue_redraw()
		orders_win.size = Vector2(orders_win.size.x, 26.0) if _orders_shaded else ORDERS_DEFAULT_SIZE
	)
	trow.add_child(sh_btn)

	var def_btn := _make_icon_btn("defsize", "Reset size", 24.0, 26.0, true)
	def_btn.pressed.connect(func() -> void:
		if _orders_shaded:
			_orders_shaded = false
			_ord_body_pad.visible = true
		orders_win.size = ORDERS_DEFAULT_SIZE
	)
	trow.add_child(def_btn)

	_ord_sticky_btn = _make_icon_btn("sticky", "Pin Orders window open", 24.0, 26.0, true, false, _c8(116, 152, 192))
	_ord_sticky_icon = _ord_sticky_btn.get_node("Icon") as MenuIconScript
	_ord_sticky_btn.pressed.connect(func() -> void:
		_sticky_orders = not _sticky_orders
		_refresh_orders_window()
	)
	trow.add_child(_ord_sticky_btn)

	_ord_body_pad = MarginContainer.new()
	_ord_body_pad.size_flags_vertical = Control.SIZE_EXPAND_FILL
	_ord_body_pad.add_theme_constant_override("margin_left", 4)
	_ord_body_pad.add_theme_constant_override("margin_right", 4)
	_ord_body_pad.add_theme_constant_override("margin_top", 4)
	_ord_body_pad.add_theme_constant_override("margin_bottom", 4)
	rv.add_child(_ord_body_pad)

	var ov := VBoxContainer.new()
	ov.size_flags_vertical = Control.SIZE_EXPAND_FILL
	ov.add_theme_constant_override("separation", 4)
	_ord_body_pad.add_child(ov)

	var list_p := PanelContainer.new()
	list_p.size_flags_vertical = Control.SIZE_EXPAND_FILL
	list_p.add_theme_stylebox_override("panel", _sb_lowered)
	ov.add_child(list_p)

	var sc := ScrollContainer.new()
	sc.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	list_p.add_child(sc)

	_ord_list_vbox = VBoxContainer.new()
	_ord_list_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ord_list_vbox.add_theme_constant_override("separation", 2)
	sc.add_child(_ord_list_vbox)

	var bot := HBoxContainer.new()
	bot.add_theme_constant_override("separation", 3)
	ov.add_child(bot)

	_ord_pick_btn = _make_text_btn("+ Stop", _sb_btn_n, _sb_btn_h, 11)
	_ord_pick_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ord_pick_btn.custom_minimum_size = Vector2(0.0, 24.0)
	_ord_pick_btn.pressed.connect(func() -> void:
		if world_3d != null and _line_id > 0:
			var cur := world_3d.get_metro_pick_line()
			world_3d.set_metro_pick_line(0 if cur == _line_id else _line_id)
			_refresh_orders_window()
	)
	bot.add_child(_ord_pick_btn)

	_ord_loop_btn = _make_text_btn("Loop", _sb_btn_n, _sb_btn_h, 11)
	_ord_loop_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	_ord_loop_btn.custom_minimum_size = Vector2(0.0, 24.0)
	_ord_loop_btn.pressed.connect(func() -> void:
		if world_3d != null and _line_id > 0:
			world_3d.metro_toggle_line_loop(_line_id)
			_last_orders_sig = ""
			_refresh_now()
	)
	bot.add_child(_ord_loop_btn)

	var skip_rev_btn := _make_text_btn("Reverse", _sb_btn_n, _sb_btn_h, 11)
	skip_rev_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	skip_rev_btn.custom_minimum_size = Vector2(0.0, 24.0)
	skip_rev_btn.pressed.connect(func() -> void:
		if world_3d != null and _train_id > 0:
			world_3d.metro_reverse_train(_train_id)
			_last_orders_sig = ""
			_refresh_now()
	)
	bot.add_child(skip_rev_btn)

	var del_stop_btn := _make_text_btn("Delete", _sb_btn_n, _sb_btn_danger_h, 11)
	del_stop_btn.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	del_stop_btn.custom_minimum_size = Vector2(0.0, 24.0)
	del_stop_btn.pressed.connect(func() -> void:
		if world_3d != null and _line_id > 0 and _selected_order_idx >= 0:
			if world_3d.metro_remove_line_stop(_line_id, _selected_order_idx):
				_selected_order_idx = -1
				_last_orders_sig = ""
				_refresh_now()
	)
	bot.add_child(del_stop_btn)

	bot.add_child(_make_resize_handle(orders_win, Vector2(310.0, 165.0)))

func _build_rename_window() -> void:
	rename_win = PanelContainer.new()
	rename_win.name = "MetroRenameDialog"
	rename_win.visible = false
	rename_win.custom_minimum_size = Vector2(280.0, 96.0)
	rename_win.add_theme_stylebox_override("panel", _sb_win)
	add_child(rename_win)

	var rv := VBoxContainer.new()
	rv.add_theme_constant_override("separation", 6)
	rename_win.add_child(rv)

	var tbar := PanelContainer.new()
	tbar.custom_minimum_size = Vector2(0.0, 24.0)
	tbar.add_theme_stylebox_override("panel", _sb_caption)
	rv.add_child(tbar)
	var trow := HBoxContainer.new()
	tbar.add_child(trow)
	var cbtn := _make_icon_btn("close", "Cancel", 22.0, 24.0, true, true)
	cbtn.pressed.connect(func() -> void: rename_win.visible = false)
	trow.add_child(cbtn)
	var clbl := Label.new()
	clbl.text = "Rename Metro Train"
	clbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	clbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	clbl.add_theme_font_override("font", _font_bold)
	clbl.add_theme_font_size_override("font_size", 11)
	clbl.add_theme_color_override("font_color", _c8(232, 240, 250))
	trow.add_child(clbl)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 8)
	pad.add_theme_constant_override("margin_right", 8)
	pad.add_theme_constant_override("margin_bottom", 8)
	rv.add_child(pad)
	var bv := VBoxContainer.new()
	bv.add_theme_constant_override("separation", 6)
	pad.add_child(bv)

	_rename_edit = LineEdit.new()
	_rename_edit.max_length = 48
	_rename_edit.placeholder_text = "Enter metro train name..."
	_rename_edit.add_theme_font_override("font", _font_medium)
	_rename_edit.add_theme_font_size_override("font_size", 12)
	_rename_edit.text_submitted.connect(func(txt: String) -> void:
		if world_3d != null and _train_id > 0:
			world_3d.metro_rename_train(_train_id, txt.strip_edges())
		rename_win.visible = false
		_refresh_now()
	)
	bv.add_child(_rename_edit)

	var brow := HBoxContainer.new()
	brow.add_theme_constant_override("separation", 6)
	bv.add_child(brow)
	var cancel_b := _make_text_btn("Cancel", _sb_btn_n, _sb_btn_h, 11)
	cancel_b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	cancel_b.pressed.connect(func() -> void: rename_win.visible = false)
	brow.add_child(cancel_b)
	var ok_b := _make_text_btn("OK", _sb_btn_act, _sb_btn_h, 11, true)
	ok_b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	ok_b.pressed.connect(func() -> void:
		if world_3d != null and _train_id > 0:
			world_3d.metro_rename_train(_train_id, _rename_edit.text.strip_edges())
		rename_win.visible = false
		_refresh_now()
	)
	brow.add_child(ok_b)

func _open_rename_dialog() -> void:
	if _train_id <= 0 or world_3d == null:
		return
	var d: Dictionary = world_3d.get_metro_train_info(_train_id)
	_rename_edit.text = str(d.get("custom_name", ""))
	rename_win.position = main_win.position + Vector2(30.0, 42.0)
	rename_win.visible = true
	_rename_edit.grab_focus()
	_rename_edit.select_all()

func _on_toggle_shade() -> void:
	_shaded = not _shaded
	_main_body_pad.visible = not _shaded
	if _main_shade_icon != null:
		_main_shade_icon.icon_name = "sort_desc" if _shaded else "sort_asc"
		_main_shade_icon.queue_redraw()
	main_win.size = Vector2(main_win.size.x, 26.0) if _shaded else MAIN_DEFAULT_SIZE

func _on_toggle_stop_pressed() -> void:
	if world_3d != null and _train_id > 0:
		world_3d.metro_toggle_train_stopped(_train_id)
		_refresh_now()

func _on_metro_changed() -> void:
	_last_orders_sig = ""
	if visible:
		_refresh_now()

func open_train(train_id: int) -> void:
	if train_id <= 0 or world_3d == null:
		return
	_train_id = train_id
	_selected_order_idx = -1
	_last_orders_sig = ""
	_bind_preview_texture()
	world_3d.set_metro_preview_train(train_id)
	if not _positioned_once:
		var vp_sz := get_viewport_rect().size
		if vp_sz.x >= 760.0:
			main_win.position = Vector2(vp_sz.x - MAIN_DEFAULT_SIZE.x - 16.0, 52.0)
			details_win.position = Vector2(main_win.position.x - 11.0, main_win.position.y + MAIN_DEFAULT_SIZE.y + 8.0)
			orders_win.position = Vector2(main_win.position.x - ORDERS_DEFAULT_SIZE.x - 10.0, main_win.position.y + 18.0)
		_positioned_once = true
	visible = true
	main_win.visible = true
	_refresh_now()

func close_panel() -> void:
	visible = false
	main_win.visible = false
	if not _sticky_details:
		details_win.visible = false
	if not _sticky_orders:
		orders_win.visible = false
	rename_win.visible = false
	_drag_win = null
	_resize_win = null
	if world_3d != null:
		world_3d.set_metro_preview_train(0)
		if _train_id > 0 and world_3d.get_follow_metro_train() == _train_id:
			world_3d.set_follow_metro_train(0)
	_train_id = 0

func is_panel_open() -> bool:
	return visible and main_win.visible

func get_selected_train_id() -> int:
	return _train_id

func set_shaded(shaded: bool) -> void:
	if _shaded != shaded:
		_on_toggle_shade()

func is_shaded() -> bool:
	return _shaded

func set_details_visible(show: bool) -> void:
	details_win.visible = show
	if show:
		var vp_sz := get_viewport_rect().size
		if details_win.position.y + details_win.size.y > vp_sz.y - 80.0:
			details_win.position = Vector2(maxf(8.0, main_win.position.x - 11.0), minf(vp_sz.y - details_win.size.y - 88.0, main_win.position.y + MAIN_DEFAULT_SIZE.y + 6.0))
	_refresh_now()

func is_details_visible() -> bool:
	return details_win.visible

func set_orders_visible(show: bool) -> void:
	orders_win.visible = show
	_last_orders_sig = ""
	if show:
		if orders_win.position.x < 12.0 or orders_win.position.x + orders_win.size.x > get_viewport_rect().size.x - 8.0:
			orders_win.position = Vector2(maxf(12.0, main_win.position.x - ORDERS_DEFAULT_SIZE.x - 10.0), main_win.position.y + 12.0)
	_refresh_now()

func is_orders_visible() -> bool:
	return orders_win.visible

func get_preview_texture() -> Texture2D:
	return _preview_rect.texture if _preview_rect != null else null

func _fmt_money(amount: int) -> String:
	var neg := amount < 0
	var v := absi(amount)
	var s := str(v)
	var out := ""
	var cnt := 0
	for i in range(s.length() - 1, -1, -1):
		if cnt > 0 and (cnt % 3) == 0:
			out = "," + out
		out = s[i] + out
		cnt += 1
	return ("-£" + out) if neg else ("£" + out)

func _process(_delta: float) -> void:
	if not visible:
		return
	if openttd == null or not openttd.is_running() or world_3d == null:
		close_panel()
		return
	var menu_st: Dictionary = openttd.get_menu_state()
	if bool(menu_st.get("in_title_menu", false)) and bool(menu_st.get("modern_menu_enabled", true)):
		close_panel()
		return
	_refresh_now()

func _refresh_now() -> void:
	if world_3d == null or _train_id <= 0:
		return
	_bind_preview_texture()
	var d: Dictionary = world_3d.get_metro_train_info(_train_id)
	if d.is_empty():
		close_panel()
		return

	_line_id = int(d.get("line_id", 0))
	_model_id = int(d.get("model", 0))
	_next_st_tx = int(d.get("next_station_tx", -1))
	_next_st_ty = int(d.get("next_station_ty", -1))

	_stripe.color = d.get("color", Color.CYAN)
	var cname := str(d.get("custom_name", ""))
	var base_title := cname if cname != "" else ("Metro Train #%d" % int(d.get("id", _train_id)))
	_caption_lbl.text = base_title

	var lv := int(d.get("level", 0))
	_level_badge.text = "L-%d %s" % [lv + 1, "Shallow" if lv == 0 else "Deep Bore"]

	var stopped := bool(d.get("stopped", false))
	var at_st := bool(d.get("at_station", false))
	var st_txt := str(d.get("status_text", "In Service"))
	_status_lbl.text = st_txt
	if stopped:
		_status_dot.color = _c8(242, 72, 78)
		_status_lbl.add_theme_color_override("font_color", _c8(255, 118, 112))
	elif at_st:
		_status_dot.color = _c8(245, 186, 66)
		_status_lbl.add_theme_color_override("font_color", _c8(248, 214, 126))
	else:
		_status_dot.color = _c8(92, 224, 112)
		_status_lbl.add_theme_color_override("font_color", _c8(152, 220, 255))

	_sticky_main = (world_3d.get_follow_metro_train() == _train_id)
	_main_sticky_btn.add_theme_stylebox_override("normal", _sb_chrome_act if _sticky_main else _sb_chrome_n)
	_main_sticky_icon.icon_name = "sticky_on" if _sticky_main else "sticky"
	_main_sticky_icon.icon_color = Color(1, 1, 1, 1) if _sticky_main else _c8(116, 152, 192)
	_main_sticky_icon.queue_redraw()

	_btn_orders.add_theme_stylebox_override("normal", _sb_btn_act if orders_win.visible else _sb_btn_n)
	_btn_details.add_theme_stylebox_override("normal", _sb_btn_act if details_win.visible else _sb_btn_n)

	if details_win.visible:
		_refresh_details_window(d, base_title)
	if orders_win.visible:
		_refresh_orders_window(d, base_title)

func _refresh_details_window(d: Dictionary = {}, base_title: String = "") -> void:
	if d.is_empty() and world_3d != null and _train_id > 0:
		d = world_3d.get_metro_train_info(_train_id)
	if d.is_empty():
		return
	if base_title == "":
		var cname := str(d.get("custom_name", ""))
		base_title = cname if cname != "" else ("Metro Train #%d" % int(d.get("id", _train_id)))

	_det_caption_lbl.text = "%s (Details)" % base_title
	_det_sticky_btn.add_theme_stylebox_override("normal", _sb_chrome_act if _sticky_details else _sb_chrome_n)
	_det_sticky_icon.icon_name = "sticky_on" if _sticky_details else "sticky"
	_det_sticky_icon.icon_color = Color(1, 1, 1, 1) if _sticky_details else _c8(116, 152, 192)
	_det_sticky_icon.queue_redraw()

	var ln := str(d.get("line_name", "Metro"))
	var lv := int(d.get("level", 0))
	var is_loop := bool(d.get("line_is_loop", false))
	var py := int(d.get("profit_this_year", 0))
	var pl := int(d.get("profit_last_year", 0))

	_det_top_line1.text = "Line: %s · Level -%d (%s) · %s" % [ln, lv + 1, "Shallow" if lv == 0 else "Deep", "Loop" if is_loop else "Shuttle"]
	_det_top_line2.text = "Value: — · Running cost: %s/yr · Max speed: %d km/h" % [_fmt_money(int(d.get("run_cost_per_year", 4200))), int(d.get("max_speed_kmh", 65))]
	_det_top_line3.text = "Profit this year: %s (last year: %s)" % [_fmt_money(py), _fmt_money(pl)]
	_det_top_line3.add_theme_color_override("font_color", _c8(108, 236, 162) if py >= 0 else _c8(255, 132, 128))

	for i in range(_det_tab_btns.size()):
		_det_tab_btns[i].add_theme_stylebox_override("normal", _sb_btn_act if _details_tab == i else _sb_btn_n)

	for ch in _det_matrix_vbox.get_children():
		ch.queue_free()

	var pax := int(d.get("passengers", 0))
	var cap := maxi(1, int(d.get("capacity", 240)))
	var pct := int(round(100.0 * float(pax) / float(cap)))

	if _details_tab == 0: # Cargo
		var l1 := Label.new()
		l1.text = "Cargo: %d / %d passengers (%d%% full)" % [pax, cap, pct]
		l1.add_theme_font_override("font", _font_bold)
		l1.add_theme_font_size_override("font_size", 11)
		l1.add_theme_color_override("font_color", _c8(116, 224, 255))
		_det_matrix_vbox.add_child(l1)

		var bar := ProgressBar.new()
		bar.custom_minimum_size = Vector2(0.0, 6.0)
		bar.show_percentage = false
		bar.max_value = float(cap)
		bar.value = float(pax)
		var bg := StyleBoxFlat.new()
		bg.bg_color = _c8(16, 26, 40)
		var fg := StyleBoxFlat.new()
		fg.bg_color = _c8(52, 186, 248)
		bar.add_theme_stylebox_override("background", bg)
		bar.add_theme_stylebox_override("fill", fg)
		_det_matrix_vbox.add_child(bar)

		var nst := str(d.get("next_station_name", ""))
		var l2 := Label.new()
		l2.text = ("Next destination: " + nst) if nst != "" else "Route destination: Pending"
		l2.add_theme_font_override("font", _font_regular)
		l2.add_theme_font_size_override("font_size", 11)
		l2.add_theme_color_override("font_color", _c8(212, 226, 242))
		_det_matrix_vbox.add_child(l2)
	elif _details_tab == 1: # Information
		var num_cars := int(d.get("num_cars", 3))
		var per_car := int(round(float(cap) / float(maxi(1, num_cars))))
		for txt in [
			"Model: %s" % str(d.get("model_name", "Metro")),
			"Consist: %d articulated cars (%d pax/car)" % [num_cars, per_car],
			"Current Speed: %d / %d km/h" % [int(d.get("speed_kmh", 0)), int(d.get("max_speed_kmh", 65))],
			"Location: Underground Level -%d" % (lv + 1),
		]:
			var lb := Label.new()
			lb.text = txt
			lb.add_theme_font_override("font", _font_regular)
			lb.add_theme_font_size_override("font_size", 11)
			lb.add_theme_color_override("font_color", _c8(216, 228, 242))
			_det_matrix_vbox.add_child(lb)
	else: # Total / Metro
		var lines: Array = world_3d.get_metro_lines()
		var line_riders := 0
		var line_tr_cnt := 0
		for l: Dictionary in lines:
			if int(l.get("id", 0)) == _line_id:
				line_riders = int(l.get("riders_this_month", 0))
				line_tr_cnt = int(l.get("train_count", 0))
				break
		var lb := Label.new()
		lb.text = "%s: %d train(s) · %d monthly riders" % [ln, line_tr_cnt, line_riders]
		lb.add_theme_font_override("font", _font_medium)
		lb.add_theme_font_size_override("font_size", 11)
		lb.add_theme_color_override("font_color", _c8(216, 228, 242))
		_det_matrix_vbox.add_child(lb)

		var act_row := HBoxContainer.new()
		act_row.add_theme_constant_override("separation", 6)
		_det_matrix_vbox.add_child(act_row)
		var open_lb := _make_text_btn("Open Line Builder", _sb_btn_n, _sb_btn_h, 11)
		open_lb.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		open_lb.pressed.connect(func() -> void: inspect_line_requested.emit(_line_id))
		act_row.add_child(open_lb)
		var sell_b := _make_text_btn("Retire / Sell Train", _sb_btn_n, _sb_btn_danger_h, 11)
		sell_b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		sell_b.pressed.connect(func() -> void:
			if world_3d != null and _train_id > 0 and world_3d.metro_sell_train(_train_id):
				close_panel()
		)
		act_row.add_child(sell_b)

func _refresh_orders_window(d: Dictionary = {}, base_title: String = "") -> void:
	if d.is_empty() and world_3d != null and _train_id > 0:
		d = world_3d.get_metro_train_info(_train_id)
	if d.is_empty():
		return
	if base_title == "":
		var cname := str(d.get("custom_name", ""))
		base_title = cname if cname != "" else ("Metro Train #%d" % int(d.get("id", _train_id)))

	_ord_caption_lbl.text = "%s (Orders)" % base_title
	_ord_sticky_btn.add_theme_stylebox_override("normal", _sb_chrome_act if _sticky_orders else _sb_chrome_n)
	_ord_sticky_icon.icon_name = "sticky_on" if _sticky_orders else "sticky"
	_ord_sticky_icon.icon_color = Color(1, 1, 1, 1) if _sticky_orders else _c8(116, 152, 192)
	_ord_sticky_icon.queue_redraw()

	var is_picking := (world_3d.get_metro_pick_line() == _line_id and _line_id > 0)
	_ord_pick_btn.add_theme_stylebox_override("normal", _sb_btn_act if is_picking else _sb_btn_n)
	_ord_pick_btn.text = "Picking..." if is_picking else "+ Stop"

	var is_loop := bool(d.get("line_is_loop", false))
	_ord_loop_btn.text = "Loop" if is_loop else "Shuttle"

	var stop_names: Array = d.get("stop_names", [])
	var next_idx := int(d.get("next_stop_index", -1))
	var sig := "%d|%d|%s|%s" % [next_idx, _selected_order_idx, str(is_loop), "|".join(PackedStringArray(stop_names))]
	if sig == _last_orders_sig:
		return
	_last_orders_sig = sig

	for ch in _ord_list_vbox.get_children():
		ch.queue_free()

	if stop_names.is_empty():
		var empty_l := Label.new()
		empty_l.text = "-- No orders --"
		empty_l.add_theme_font_override("font", _font_regular)
		empty_l.add_theme_font_size_override("font_size", 11)
		empty_l.add_theme_color_override("font_color", _c8(168, 186, 208))
		_ord_list_vbox.add_child(empty_l)
	else:
		for i in range(stop_names.size()):
			var idx := i
			var is_next := (i == next_idx)
			var is_sel := (i == _selected_order_idx)
			var rb := Button.new()
			rb.text = "%s %d: Go non-stop to %s" % ["▸" if is_next else " ", i + 1, str(stop_names[i])]
			rb.flat = not is_sel
			rb.alignment = HORIZONTAL_ALIGNMENT_LEFT
			rb.focus_mode = Control.FOCUS_NONE
			rb.add_theme_font_override("font", _font_bold if is_next else _font_regular)
			rb.add_theme_font_size_override("font_size", 11)
			rb.add_theme_color_override("font_color", _c8(96, 224, 255) if is_next else _c8(224, 234, 246))
			if is_sel:
				rb.add_theme_stylebox_override("normal", _sb_btn_act)
			rb.pressed.connect(func() -> void:
				_selected_order_idx = idx
				_last_orders_sig = ""
				_refresh_orders_window()
			)
			_ord_list_vbox.add_child(rb)

		var end_l := Label.new()
		end_l.text = " -- End of Orders (%s) --" % ("Loop" if is_loop else "Reverse Shuttle")
		end_l.add_theme_font_override("font", _font_regular)
		end_l.add_theme_font_size_override("font_size", 10)
		end_l.add_theme_color_override("font_color", _c8(146, 166, 192))
		_ord_list_vbox.add_child(end_l)
