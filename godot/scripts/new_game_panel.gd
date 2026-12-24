extends Control

signal panel_visibility_changed(is_open: bool)

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var backdrop: ColorRect = null
var panel: PanelContainer = null
var glass: ColorRect = null

var _is_open: bool = false
var _font_regular: SystemFont = null
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

# Random world options
var _rand_climate: int = 0
var _rand_size_pow: int = 8 # 256
var _rand_year: int = 1950
var _rand_ind_density: int = 3 # Normal
var _rand_climate_btns: Array[Button] = []
var _rand_size_btns: Array[Button] = []
var _rand_ind_btns: Array[Button] = []
var _rand_year_lbl: Label = null

# Amsterdam preset options
var _ams_year: int = 1990
var _ams_ind_density: int = 3
var _ams_ind_btns: Array[Button] = []
var _ams_year_lbl: Label = null
var _ams_preview_rect: TextureRect = null
var _ams_start_btn: Button = null
var _ams_status_lbl: Label = null
var _preview_loaded: bool = false

var _sb_chip_norm: StyleBoxFlat = null
var _sb_chip_act: StyleBoxFlat = null
var _sb_chip_hov: StyleBoxFlat = null
var _sb_pri: StyleBoxFlat = null
var _sb_pri_hov: StyleBoxFlat = null
var _sb_sec: StyleBoxFlat = null
var _sb_sec_hov: StyleBoxFlat = null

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

func is_open() -> bool:
	return _is_open

func open_panel() -> void:
	_is_open = true
	visible = true
	_ensure_preview_loaded()
	if glass != null and panel != null:
		var mat := glass.material as ShaderMaterial
		if mat != null:
			mat.set_shader_parameter("panel_size", panel.size)
	panel_visibility_changed.emit(true)

func close_panel() -> void:
	if not _is_open:
		return
	_is_open = false
	visible = false
	panel_visibility_changed.emit(false)

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	visible = false
	_init_styles()
	_build_ui()
	_register_overlays()

func _unhandled_input(event: InputEvent) -> void:
	if not _is_open:
		return
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_ESCAPE:
		close_panel()
		get_viewport().set_input_as_handled()

func _process(_delta: float) -> void:
	if not _is_open:
		return
	if openttd == null or not openttd.is_running():
		close_panel()
		return
	var st: Dictionary = openttd.get_menu_state()
	if not bool(st.get("in_title_menu", false)) or bool(st.get("has_modal_window", false)):
		close_panel()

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
	var fam := PackedStringArray(["SF Pro Text", "SF Pro Display", "Inter", "Helvetica Neue", "Arial", "DejaVu Sans"])
	_font_regular = SystemFont.new(); _font_regular.font_names = fam; _font_regular.font_weight = 400
	_font_medium = SystemFont.new(); _font_medium.font_names = fam; _font_medium.font_weight = 500
	_font_bold = SystemFont.new(); _font_bold.font_names = fam; _font_bold.font_weight = 700

	_sb_chip_norm = _make_sb(Color(0.11, 0.16, 0.24, 0.78), Color(0.66, 0.78, 0.94, 0.18), 8, 10, 5, 10, 5)
	_sb_chip_hov = _make_sb(Color(0.17, 0.24, 0.36, 0.92), Color(0.45, 0.78, 0.98, 0.50), 8, 10, 5, 10, 5)
	_sb_chip_act = _make_sb(Color(0.06, 0.50, 0.80, 0.92), Color(0.44, 0.86, 1.0, 0.85), 8, 10, 5, 10, 5)

	_sb_pri = _make_sb(Color(0.055, 0.56, 0.86, 0.96), Color(0.38, 0.84, 1.0, 0.65), 10, 16, 10, 16, 10)
	_sb_pri_hov = _make_sb(Color(0.10, 0.64, 0.94, 1.0), Color(0.58, 0.90, 1.0, 0.90), 10, 16, 10, 16, 10)
	_sb_sec = _make_sb(Color(0.12, 0.17, 0.26, 0.86), Color(0.68, 0.80, 0.96, 0.20), 10, 14, 9, 14, 9)
	_sb_sec_hov = _make_sb(Color(0.18, 0.25, 0.37, 0.95), Color(0.45, 0.78, 0.98, 0.52), 10, 14, 9, 14, 9)

func _build_ui() -> void:
	backdrop = ColorRect.new()
	backdrop.name = "NewGameBackdrop"
	backdrop.set_anchors_preset(Control.PRESET_FULL_RECT)
	backdrop.color = Color(0.02, 0.04, 0.08, 0.52)
	backdrop.mouse_filter = Control.MOUSE_FILTER_STOP
	add_child(backdrop)

	panel = PanelContainer.new()
	panel.name = "NewGameCard"
	panel.anchor_left = 0.5
	panel.anchor_top = 0.5
	panel.anchor_right = 0.5
	panel.anchor_bottom = 0.5
	panel.custom_minimum_size = Vector2(920, 580)
	panel.offset_left = -460
	panel.offset_top = -290
	panel.offset_right = 460
	panel.offset_bottom = 290
	panel.mouse_filter = Control.MOUSE_FILTER_STOP
	var card_sb := StyleBoxFlat.new()
	card_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	card_sb.set_corner_radius_all(20)
	card_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.52)
	card_sb.shadow_size = 28
	panel.add_theme_stylebox_override("panel", card_sb)
	add_child(panel)

	glass = ColorRect.new()
	glass.set_anchors_preset(Control.PRESET_FULL_RECT)
	glass.mouse_filter = Control.MOUSE_FILTER_IGNORE
	var sh: Shader = ResourceLoader.load("res://shaders/frosted_glass.gdshader")
	if sh != null:
		var mat := ShaderMaterial.new()
		mat.shader = sh
		mat.set_shader_parameter("corner_radius", 20.0)
		mat.set_shader_parameter("blur_radius", 3.5)
		mat.set_shader_parameter("tint_color", Color(0.055, 0.085, 0.135, 0.90))
		mat.set_shader_parameter("border_color", Color(0.72, 0.84, 1.0, 0.22))
		glass.material = mat
	else:
		glass.color = Color(0.055, 0.085, 0.135, 0.94)
	panel.add_child(glass)
	panel.resized.connect(func() -> void:
		var m := glass.material as ShaderMaterial
		if m != null:
			m.set_shader_parameter("panel_size", panel.size)
	)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 26)
	pad.add_theme_constant_override("margin_right", 26)
	pad.add_theme_constant_override("margin_top", 22)
	pad.add_theme_constant_override("margin_bottom", 22)
	panel.add_child(pad)

	var root_vbox := VBoxContainer.new()
	root_vbox.add_theme_constant_override("separation", 16)
	pad.add_child(root_vbox)

	# Header
	var hdr := HBoxContainer.new()
	hdr.add_theme_constant_override("separation", 12)
	root_vbox.add_child(hdr)

	var title_col := VBoxContainer.new()
	title_col.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title_col.add_theme_constant_override("separation", 2)
	hdr.add_child(title_col)

	var t_lbl := Label.new()
	t_lbl.text = "New Game"
	t_lbl.add_theme_font_override("font", _font_bold)
	t_lbl.add_theme_font_size_override("font_size", 24)
	t_lbl.add_theme_color_override("font_color", Color(0.97, 0.98, 1.0, 1.0))
	title_col.add_child(t_lbl)

	var sub_lbl := Label.new()
	sub_lbl.text = "Choose between a procedural world or the real-world Greater Amsterdam map."
	sub_lbl.add_theme_font_override("font", _font_regular)
	sub_lbl.add_theme_font_size_override("font_size", 13)
	sub_lbl.add_theme_color_override("font_color", Color(0.68, 0.76, 0.86, 1.0))
	title_col.add_child(sub_lbl)

	var back_btn := _make_styled_btn("Back", false)
	back_btn.custom_minimum_size = Vector2(96, 38)
	back_btn.pressed.connect(close_panel)
	hdr.add_child(back_btn)

	# Side-by-side map cards
	var cols := HBoxContainer.new()
	cols.size_flags_vertical = Control.SIZE_EXPAND_FILL
	cols.add_theme_constant_override("separation", 18)
	root_vbox.add_child(cols)

	cols.add_child(_build_amsterdam_card())
	cols.add_child(_build_random_card())

func _build_inner_card_style(featured: bool) -> StyleBoxFlat:
	var bg := Color(0.08, 0.13, 0.21, 0.82) if featured else Color(0.07, 0.11, 0.17, 0.72)
	var bd := Color(0.32, 0.78, 0.98, 0.55) if featured else Color(0.68, 0.80, 0.96, 0.14)
	var sb := _make_sb(bg, bd, 14, 18, 16, 18, 16)
	return sb

func _build_badge(txt: String, col_bg: Color, col_fg: Color) -> PanelContainer:
	var pc := PanelContainer.new()
	var sb := _make_sb(col_bg, col_fg * Color(1, 1, 1, 0.4), 6, 8, 2, 8, 2)
	pc.add_theme_stylebox_override("panel", sb)
	var l := Label.new()
	l.text = txt
	l.add_theme_font_override("font", _font_medium)
	l.add_theme_font_size_override("font_size", 11)
	l.add_theme_color_override("font_color", col_fg)
	pc.add_child(l)
	return pc

func _build_amsterdam_card() -> PanelContainer:
	var card := PanelContainer.new()
	card.name = "AmsterdamCard"
	card.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	card.size_flags_vertical = Control.SIZE_EXPAND_FILL
	card.add_theme_stylebox_override("panel", _build_inner_card_style(true))

	var vb := VBoxContainer.new()
	vb.add_theme_constant_override("separation", 10)
	card.add_child(vb)

	var top_row := HBoxContainer.new()
	vb.add_child(top_row)
	var title := Label.new()
	title.text = "Amsterdam & Surroundings"
	title.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	title.add_theme_font_override("font", _font_bold)
	title.add_theme_font_size_override("font_size", 18)
	title.add_theme_color_override("font_color", Color(0.97, 0.99, 1.0, 1.0))
	top_row.add_child(title)
	top_row.add_child(_build_badge("REAL MAP", Color(0.06, 0.48, 0.72, 0.35), Color(0.45, 0.88, 1.0, 1.0)))

	# Preview box
	var prev_frame := PanelContainer.new()
	prev_frame.add_theme_stylebox_override("panel", _make_sb(Color(0.03, 0.06, 0.11, 0.95), Color(0.42, 0.72, 0.94, 0.28), 10, 4, 4, 4, 4))
	prev_frame.custom_minimum_size = Vector2(0, 196)
	vb.add_child(prev_frame)

	_ams_preview_rect = TextureRect.new()
	_ams_preview_rect.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	_ams_preview_rect.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	_ams_preview_rect.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	prev_frame.add_child(_ams_preview_rect)

	var chips := HBoxContainer.new()
	chips.add_theme_constant_override("separation", 6)
	vb.add_child(chips)
	chips.add_child(_build_badge("1024×1024", Color(0.14, 0.22, 0.32, 0.9), Color(0.84, 0.92, 1.0, 1.0)))
	chips.add_child(_build_badge("OSM Streets", Color(0.14, 0.22, 0.32, 0.9), Color(0.84, 0.92, 1.0, 1.0)))
	chips.add_child(_build_badge("167 Landmarks", Color(0.14, 0.22, 0.32, 0.9), Color(0.84, 0.92, 1.0, 1.0)))
	chips.add_child(_build_badge("15 Towns", Color(0.14, 0.22, 0.32, 0.9), Color(0.84, 0.92, 1.0, 1.0)))

	var desc := Label.new()
	desc.text = "Real Grachtengordel canals, Dam Square, Het IJ, Haarlem, Zaandam, Purmerend, Almere, Amstelveen & cleared Schiphol polder."
	desc.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	desc.add_theme_font_override("font", _font_regular)
	desc.add_theme_font_size_override("font_size", 12)
	desc.add_theme_color_override("font_color", Color(0.74, 0.82, 0.92, 1.0))
	vb.add_child(desc)

	# Year selector
	var y_row := HBoxContainer.new()
	y_row.add_theme_constant_override("separation", 8)
	vb.add_child(y_row)
	var y_txt := Label.new(); y_txt.text = "Start Year"; y_txt.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	y_txt.add_theme_font_override("font", _font_medium); y_txt.add_theme_font_size_override("font_size", 13)
	y_txt.add_theme_color_override("font_color", Color(0.84, 0.90, 0.97, 1.0))
	y_row.add_child(y_txt)
	var ym := _make_chip_btn("−"); ym.pressed.connect(func() -> void: _ams_year = clampi(_ams_year - 10, 1950, 2025); _ams_year_lbl.text = str(_ams_year))
	y_row.add_child(ym)
	_ams_year_lbl = Label.new(); _ams_year_lbl.text = str(_ams_year); _ams_year_lbl.custom_minimum_size = Vector2(54, 0); _ams_year_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_ams_year_lbl.add_theme_font_override("font", _font_bold); _ams_year_lbl.add_theme_font_size_override("font_size", 14)
	_ams_year_lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
	y_row.add_child(_ams_year_lbl)
	var yp := _make_chip_btn("+"); yp.pressed.connect(func() -> void: _ams_year = clampi(_ams_year + 10, 1950, 2025); _ams_year_lbl.text = str(_ams_year))
	y_row.add_child(yp)

	# Industry density selector
	var i_row := HBoxContainer.new()
	i_row.add_theme_constant_override("separation", 6)
	vb.add_child(i_row)
	var i_txt := Label.new(); i_txt.text = "Industries"; i_txt.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	i_txt.add_theme_font_override("font", _font_medium); i_txt.add_theme_font_size_override("font_size", 13)
	i_txt.add_theme_color_override("font_color", Color(0.84, 0.90, 0.97, 1.0))
	i_row.add_child(i_txt)
	var ind_opts := [["None", 0], ["Low", 2], ["Normal", 3]]
	for opt in ind_opts:
		var val: int = int(opt[1])
		var b := _make_chip_btn(String(opt[0]))
		b.pressed.connect(func() -> void: _ams_ind_density = val; _sync_chips(_ams_ind_btns, [0, 2, 3], val))
		i_row.add_child(b)
		_ams_ind_btns.append(b)
	_sync_chips(_ams_ind_btns, [0, 2, 3], _ams_ind_density)

	var spacer := Control.new(); spacer.size_flags_vertical = Control.SIZE_EXPAND_FILL
	vb.add_child(spacer)

	_ams_status_lbl = Label.new()
	_ams_status_lbl.text = ""
	_ams_status_lbl.add_theme_font_override("font", _font_regular)
	_ams_status_lbl.add_theme_font_size_override("font_size", 12)
	_ams_status_lbl.add_theme_color_override("font_color", Color(0.98, 0.62, 0.45, 1.0))
	vb.add_child(_ams_status_lbl)

	_ams_start_btn = _make_styled_btn("Start Amsterdam", true)
	_ams_start_btn.name = "StartAmsterdamBtn"
	_ams_start_btn.custom_minimum_size = Vector2(0, 44)
	_ams_start_btn.pressed.connect(func() -> void:
		if openttd == null:
			return
		var ok: bool = openttd.start_preset_map("amsterdam_1024", _ams_year, _ams_ind_density)
		if ok:
			close_panel()
		else:
			_ams_status_lbl.text = "Could not find maps/amsterdam_1024.omap."
	)
	vb.add_child(_ams_start_btn)
	return card

func _build_random_card() -> PanelContainer:
	var card := PanelContainer.new()
	card.name = "RandomWorldCard"
	card.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	card.size_flags_vertical = Control.SIZE_EXPAND_FILL
	card.add_theme_stylebox_override("panel", _build_inner_card_style(false))

	var vb := VBoxContainer.new()
	vb.add_theme_constant_override("separation", 12)
	card.add_child(vb)

	var title := Label.new()
	title.text = "Random World"
	title.add_theme_font_override("font", _font_bold)
	title.add_theme_font_size_override("font_size", 18)
	title.add_theme_color_override("font_color", Color(0.95, 0.97, 1.0, 1.0))
	vb.add_child(title)

	var desc := Label.new()
	desc.text = "Generate a fresh procedural landscape with OpenTTD climate, terrain, towns, and industries."
	desc.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	desc.add_theme_font_override("font", _font_regular)
	desc.add_theme_font_size_override("font_size", 13)
	desc.add_theme_color_override("font_color", Color(0.70, 0.78, 0.88, 1.0))
	vb.add_child(desc)

	# Climate
	var cl_lbl := Label.new(); cl_lbl.text = "Climate"
	cl_lbl.add_theme_font_override("font", _font_medium); cl_lbl.add_theme_font_size_override("font_size", 13)
	cl_lbl.add_theme_color_override("font_color", Color(0.84, 0.90, 0.97, 1.0))
	vb.add_child(cl_lbl)
	var cl_row := HBoxContainer.new(); cl_row.add_theme_constant_override("separation", 6)
	vb.add_child(cl_row)
	var cl_names := ["Temperate", "Arctic", "Tropic", "Toyland"]
	for i in range(4):
		var ci: int = i
		var b := _make_chip_btn(cl_names[i])
		b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		b.pressed.connect(func() -> void: _rand_climate = ci; _sync_chips(_rand_climate_btns, [0, 1, 2, 3], ci))
		cl_row.add_child(b)
		_rand_climate_btns.append(b)
	_sync_chips(_rand_climate_btns, [0, 1, 2, 3], _rand_climate)

	# Map Size
	var sz_lbl := Label.new(); sz_lbl.text = "Map Size"
	sz_lbl.add_theme_font_override("font", _font_medium); sz_lbl.add_theme_font_size_override("font_size", 13)
	sz_lbl.add_theme_color_override("font_color", Color(0.84, 0.90, 0.97, 1.0))
	vb.add_child(sz_lbl)
	var sz_row := HBoxContainer.new(); sz_row.add_theme_constant_override("separation", 6)
	vb.add_child(sz_row)
	var sz_opts := [["256×256", 8], ["512×512", 9], ["1024×1024", 10]]
	for opt in sz_opts:
		var sp: int = int(opt[1])
		var b := _make_chip_btn(String(opt[0]))
		b.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		b.pressed.connect(func() -> void: _rand_size_pow = sp; _sync_chips(_rand_size_btns, [8, 9, 10], sp))
		sz_row.add_child(b)
		_rand_size_btns.append(b)
	_sync_chips(_rand_size_btns, [8, 9, 10], _rand_size_pow)

	# Start year
	var y_row := HBoxContainer.new(); y_row.add_theme_constant_override("separation", 8)
	vb.add_child(y_row)
	var y_txt := Label.new(); y_txt.text = "Start Year"; y_txt.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	y_txt.add_theme_font_override("font", _font_medium); y_txt.add_theme_font_size_override("font_size", 13)
	y_txt.add_theme_color_override("font_color", Color(0.84, 0.90, 0.97, 1.0))
	y_row.add_child(y_txt)
	var ym := _make_chip_btn("−"); ym.pressed.connect(func() -> void: _rand_year = clampi(_rand_year - 10, 1950, 2025); _rand_year_lbl.text = str(_rand_year))
	y_row.add_child(ym)
	_rand_year_lbl = Label.new(); _rand_year_lbl.text = str(_rand_year); _rand_year_lbl.custom_minimum_size = Vector2(54, 0); _rand_year_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_rand_year_lbl.add_theme_font_override("font", _font_bold); _rand_year_lbl.add_theme_font_size_override("font_size", 14)
	_rand_year_lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
	y_row.add_child(_rand_year_lbl)
	var yp := _make_chip_btn("+"); yp.pressed.connect(func() -> void: _rand_year = clampi(_rand_year + 10, 1950, 2025); _rand_year_lbl.text = str(_rand_year))
	y_row.add_child(yp)

	# Industry density
	var i_row := HBoxContainer.new(); i_row.add_theme_constant_override("separation", 6)
	vb.add_child(i_row)
	var i_txt := Label.new(); i_txt.text = "Industries"; i_txt.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	i_txt.add_theme_font_override("font", _font_medium); i_txt.add_theme_font_size_override("font_size", 13)
	i_txt.add_theme_color_override("font_color", Color(0.84, 0.90, 0.97, 1.0))
	i_row.add_child(i_txt)
	var ind_opts := [["Low", 2], ["Normal", 3], ["High", 4]]
	for opt in ind_opts:
		var iv: int = int(opt[1])
		var b := _make_chip_btn(String(opt[0]))
		b.pressed.connect(func() -> void: _rand_ind_density = iv; _sync_chips(_rand_ind_btns, [2, 3, 4], iv))
		i_row.add_child(b)
		_rand_ind_btns.append(b)
	_sync_chips(_rand_ind_btns, [2, 3, 4], _rand_ind_density)

	var spacer := Control.new(); spacer.size_flags_vertical = Control.SIZE_EXPAND_FILL
	vb.add_child(spacer)

	var classic_btn := _make_styled_btn("Classic Options...", false)
	classic_btn.pressed.connect(func() -> void:
		if openttd != null:
			close_panel()
			openttd.trigger_main_menu_action("new_game")
	)
	vb.add_child(classic_btn)

	var start_rand_btn := _make_styled_btn("Start Random World", false)
	start_rand_btn.name = "StartRandomBtn"
	start_rand_btn.custom_minimum_size = Vector2(0, 44)
	start_rand_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.start_custom_new_game(_rand_climate, _rand_size_pow, _rand_size_pow, _rand_year, _rand_ind_density, 0)
			close_panel()
	)
	vb.add_child(start_rand_btn)
	return card

func _make_chip_btn(txt: String) -> Button:
	var b := Button.new()
	b.text = txt
	b.focus_mode = Control.FOCUS_NONE
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.add_theme_font_override("font", _font_medium)
	b.add_theme_font_size_override("font_size", 12)
	b.add_theme_color_override("font_color", Color(0.92, 0.96, 1.0, 1.0))
	b.add_theme_stylebox_override("normal", _sb_chip_norm)
	b.add_theme_stylebox_override("hover", _sb_chip_hov)
	b.add_theme_stylebox_override("pressed", _sb_chip_act)
	return b

func _make_styled_btn(txt: String, is_primary: bool) -> Button:
	var b := Button.new()
	b.text = txt
	b.focus_mode = Control.FOCUS_NONE
	b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	b.add_theme_font_override("font", _font_bold if is_primary else _font_medium)
	b.add_theme_font_size_override("font_size", 15 if is_primary else 13)
	b.add_theme_color_override("font_color", Color(0.98, 0.99, 1.0, 1.0) if is_primary else Color(0.90, 0.94, 0.99, 1.0))
	b.add_theme_stylebox_override("normal", _sb_pri if is_primary else _sb_sec)
	b.add_theme_stylebox_override("hover", _sb_pri_hov if is_primary else _sb_sec_hov)
	b.add_theme_stylebox_override("pressed", _sb_pri if is_primary else _sb_sec)
	return b

func _sync_chips(btns: Array[Button], vals: Array, active_val: int) -> void:
	for i in range(btns.size()):
		var active: bool = (int(vals[i]) == active_val)
		btns[i].add_theme_stylebox_override("normal", _sb_chip_act if active else _sb_chip_norm)
		btns[i].add_theme_stylebox_override("hover", _sb_chip_act if active else _sb_chip_hov)

func _ensure_preview_loaded() -> void:
	if _preview_loaded or openttd == null or _ams_preview_rect == null:
		return
	var img: Image = openttd.get_preset_map_preview("amsterdam_1024")
	if img != null and not img.is_empty():
		_ams_preview_rect.texture = ImageTexture.create_from_image(img)
		_preview_loaded = true
		if _ams_status_lbl != null:
			_ams_status_lbl.text = ""
	else:
		if _ams_status_lbl != null:
			_ams_status_lbl.text = "Map asset not found yet."
