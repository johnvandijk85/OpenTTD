extends Control

const MenuIconScript = preload("res://scripts/menu_icon.gd")

const MODE_LABELS: Array[String] = ["Contours", "Vehicles", "Industries", "Routes", "Vegetation", "Owners"]

class MapCanvas extends Control:
	var map_tex: ImageTexture = null
	var map_size_x: int = 256
	var map_size_y: int = 256
	var towns: Array = []
	var show_towns: bool = true
	var cam_gx: float = 128.0
	var cam_gz: float = 128.0
	var cam_distance: float = 32.0
	var zoom_level: float = 1.0
	var pan_uv: Vector2 = Vector2(0.5, 0.5)
	var hover_tile: Vector2i = Vector2i(-1, -1)
	var font_label: SystemFont = null

	var _lmb_nav: bool = false
	var _rmb_pan: bool = false
	var _rmb_last: Vector2 = Vector2.ZERO

	signal tile_navigate(tx: int, ty: int)
	signal hover_changed(tx: int, ty: int)
	signal zoom_changed(new_zoom: float)

	func _init() -> void:
		mouse_filter = Control.MOUSE_FILTER_STOP
		clip_contents = true
		texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
		mouse_default_cursor_shape = Control.CURSOR_CROSS

	func set_zoom_centered(nz: float) -> void:
		zoom_level = clampf(nz, 1.0, 4.0)
		_clamp_pan()
		queue_redraw()
		zoom_changed.emit(zoom_level)

	func center_on_uv(u: float, v: float) -> void:
		pan_uv = Vector2(u, v)
		_clamp_pan()
		queue_redraw()

	func _clamp_pan() -> void:
		var half_w := 0.5 / zoom_level
		pan_uv.x = clampf(pan_uv.x, half_w, 1.0 - half_w)
		pan_uv.y = clampf(pan_uv.y, half_w, 1.0 - half_w)

	func _get_draw_rect() -> Rect2:
		var aspect := float(maxi(1, map_size_x)) / float(maxi(1, map_size_y))
		var avail := size - Vector2(8.0, 8.0)
		if avail.x <= 4.0 or avail.y <= 4.0:
			return Rect2(Vector2.ZERO, size)
		var fit_w := avail.x
		var fit_h := fit_w / aspect
		if fit_h > avail.y:
			fit_h = avail.y
			fit_w = fit_h * aspect
		var origin := (size - Vector2(fit_w, fit_h)) * 0.5
		return Rect2(origin, Vector2(fit_w, fit_h))

	func _uv_to_screen(u: float, v: float, r: Rect2) -> Vector2:
		var span := 1.0 / zoom_level
		var su := (u - (pan_uv.x - span * 0.5)) / span
		var sv := (v - (pan_uv.y - span * 0.5)) / span
		return r.position + Vector2(su * r.size.x, sv * r.size.y)

	func _screen_to_uv(pos: Vector2, r: Rect2) -> Vector2:
		var span := 1.0 / zoom_level
		var su := (pos.x - r.position.x) / maxf(1.0, r.size.x)
		var sv := (pos.y - r.position.y) / maxf(1.0, r.size.y)
		return Vector2(pan_uv.x - span * 0.5 + su * span, pan_uv.y - span * 0.5 + sv * span)

	func _emit_nav_for_pos(pos: Vector2) -> void:
		var r := _get_draw_rect()
		var uv := _screen_to_uv(pos, r)
		var tx := clampi(int(floor(uv.x * float(map_size_x))), 0, maxi(0, map_size_x - 1))
		var ty := clampi(int(floor(uv.y * float(map_size_y))), 0, maxi(0, map_size_y - 1))
		tile_navigate.emit(tx, ty)

	func _gui_input(event: InputEvent) -> void:
		if event is InputEventMouseButton:
			var mb := event as InputEventMouseButton
			if mb.button_index == MOUSE_BUTTON_LEFT:
				if mb.pressed:
					_lmb_nav = true
					_emit_nav_for_pos(mb.position)
				else:
					_lmb_nav = false
				accept_event()
			elif mb.button_index == MOUSE_BUTTON_RIGHT:
				_rmb_pan = mb.pressed
				_rmb_last = mb.position
				accept_event()
			elif (mb.button_index == MOUSE_BUTTON_WHEEL_UP or mb.button_index == MOUSE_BUTTON_WHEEL_DOWN) and mb.pressed:
				var r := _get_draw_rect()
				var before_uv := _screen_to_uv(mb.position, r)
				var mul := 1.25 if mb.button_index == MOUSE_BUTTON_WHEEL_UP else 0.80
				var nz := clampf(zoom_level * mul, 1.0, 4.0)
				if not is_equal_approx(nz, zoom_level):
					zoom_level = nz
					var su := (mb.position.x - r.position.x) / maxf(1.0, r.size.x)
					var sv := (mb.position.y - r.position.y) / maxf(1.0, r.size.y)
					var span := 1.0 / zoom_level
					pan_uv = Vector2(before_uv.x - (su - 0.5) * span, before_uv.y - (sv - 0.5) * span)
					_clamp_pan()
					queue_redraw()
					zoom_changed.emit(zoom_level)
				accept_event()
		elif event is InputEventMouseMotion:
			var mm := event as InputEventMouseMotion
			var r := _get_draw_rect()
			var uv := _screen_to_uv(mm.position, r)
			if uv.x >= 0.0 and uv.x <= 1.0 and uv.y >= 0.0 and uv.y <= 1.0:
				hover_tile = Vector2i(clampi(int(floor(uv.x * float(map_size_x))), 0, maxi(0, map_size_x - 1)), clampi(int(floor(uv.y * float(map_size_y))), 0, maxi(0, map_size_y - 1)))
			else:
				hover_tile = Vector2i(-1, -1)
			hover_changed.emit(hover_tile.x, hover_tile.y)
			if _lmb_nav:
				_emit_nav_for_pos(mm.position)
			elif _rmb_pan and zoom_level > 1.01:
				var delta := mm.position - _rmb_last
				_rmb_last = mm.position
				var span := 1.0 / zoom_level
				pan_uv.x -= (delta.x / maxf(1.0, r.size.x)) * span
				pan_uv.y -= (delta.y / maxf(1.0, r.size.y)) * span
				_clamp_pan()
				queue_redraw()

	func _draw() -> void:
		var r := _get_draw_rect()
		draw_rect(Rect2(Vector2.ZERO, size), Color(0.03, 0.05, 0.09, 0.90))
		if map_tex != null:
			var tw := float(map_tex.get_width())
			var th := float(map_tex.get_height())
			var span := 1.0 / zoom_level
			var src := Rect2(
				(pan_uv.x - span * 0.5) * tw,
				(pan_uv.y - span * 0.5) * th,
				span * tw,
				span * th
			)
			draw_texture_rect_region(map_tex, r, src)
		draw_rect(r, Color(0.55, 0.78, 0.98, 0.30), false, 1.5)

		# Town name pills (with overlap avoidance)
		if show_towns and font_label != null and not towns.is_empty():
			var placed_rects: Array[Rect2] = []
			for tm in towns:
				var d := tm as Dictionary
				var u := float(d.get("u", 0.5))
				var v := float(d.get("v", 0.5))
				var sp := _uv_to_screen(u, v, r)
				if not r.has_point(sp):
					continue
				var nm := String(d.get("name", ""))
				var txt_sz := font_label.get_string_size(nm, HORIZONTAL_ALIGNMENT_LEFT, -1, 11)
				var pill := Rect2(sp - Vector2(txt_sz.x * 0.5 + 4.0, txt_sz.y * 0.5 + 1.5), Vector2(txt_sz.x + 8.0, txt_sz.y + 3.0))
				if not r.encloses(pill):
					continue
				var overlaps := false
				for pr in placed_rects:
					if pr.grow(2.0).intersects(pill):
						overlaps = true
						break
				if overlaps:
					continue
				placed_rects.append(pill)
				draw_rect(pill, Color(0.04, 0.06, 0.11, 0.80))
				draw_rect(pill, Color(0.55, 0.78, 0.98, 0.30), false, 1.0)
				draw_string(font_label, Vector2(pill.position.x + 4.0, pill.position.y + pill.size.y - 3.0), nm, HORIZONTAL_ALIGNMENT_LEFT, -1, 11, Color(0.95, 0.97, 1.0, 0.96))

		# Live camera reticle + viewport frame
		var cu := cam_gx / float(maxi(1, map_size_x))
		var cv := cam_gz / float(maxi(1, map_size_y))
		var cp := _uv_to_screen(cu, cv, r)
		var view_tiles := clampf(cam_distance * 1.15, 10.0, float(maxi(1, map_size_x)) * 0.65)
		var bw := maxf(16.0, (view_tiles / float(maxi(1, map_size_x))) * r.size.x * zoom_level)
		var bh := maxf(12.0, (view_tiles / float(maxi(1, map_size_y))) * r.size.y * zoom_level)
		var cam_rect := Rect2(cp - Vector2(bw * 0.5, bh * 0.5), Vector2(bw, bh))
		draw_rect(cam_rect, Color(0.35, 0.86, 1.0, 0.14))
		draw_rect(cam_rect, Color(1.0, 0.95, 0.55, 0.96), false, 2.0)
		draw_line(cp + Vector2(-5.0, 0.0), cp + Vector2(5.0, 0.0), Color(1.0, 1.0, 1.0, 0.95), 1.5, true)
		draw_line(cp + Vector2(0.0, -5.0), cp + Vector2(0.0, 5.0), Color(1.0, 1.0, 1.0, 0.95), 1.5, true)

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

var panel: PanelContainer = null
var glass: ColorRect = null
var map_size_badge: Label = null
var towns_btn: Button = null
var zoom_lbl: Label = null
var mode_buttons: Array[Button] = []
var map_canvas: MapCanvas = null
var legend_vbox: VBoxContainer = null
var coord_lbl: Label = null

var _font_medium: SystemFont = null
var _font_bold: SystemFont = null

var _sb_pill_norm: StyleBoxFlat = null
var _sb_pill_hov: StyleBoxFlat = null
var _sb_pill_act: StyleBoxFlat = null
var _sb_close_norm: StyleBoxFlat = null
var _sb_close_hov: StyleBoxFlat = null

var _map_image: Image = null
var _map_texture: ImageTexture = null
var _last_img_msec: int = 0
var _last_img_mode: int = -1
var _last_sig: String = ""
var _was_open: bool = false
var _dragging: bool = false
var _drag_offset: Vector2 = Vector2.ZERO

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
	_font_medium = SystemFont.new()
	_font_medium.font_names = families
	_font_medium.font_weight = 500
	_font_medium.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_font_bold = SystemFont.new()
	_font_bold.font_names = families
	_font_bold.font_weight = 700
	_font_bold.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_sb_pill_norm = _make_sb(Color(0.11, 0.16, 0.24, 0.78), Color(0.68, 0.80, 0.96, 0.16), 9, 10, 5, 10, 5)
	_sb_pill_hov = _make_sb(Color(0.18, 0.26, 0.38, 0.94), Color(0.45, 0.78, 0.98, 0.55), 9, 10, 5, 10, 5)
	_sb_pill_act = _make_sb(Color(0.06, 0.50, 0.82, 0.92), Color(0.45, 0.84, 1.0, 0.86), 9, 10, 5, 10, 5)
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
	panel.name = "WorldMapCard"
	panel.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	panel.custom_minimum_size = Vector2(720.0, 480.0)
	panel.size = Vector2(820.0, 548.0)

	var p_sb := StyleBoxFlat.new()
	p_sb.bg_color = Color(0.0, 0.0, 0.0, 0.0)
	p_sb.set_corner_radius_all(18)
	p_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.62)
	p_sb.shadow_size = 28
	p_sb.shadow_offset = Vector2(0.0, 10.0)
	panel.add_theme_stylebox_override("panel", p_sb)
	add_child(panel)

	glass = _create_glass_rect("WorldMapGlass", 18.0)
	panel.add_child(glass)
	panel.resized.connect(_update_glass)

	var pad := MarginContainer.new()
	pad.add_theme_constant_override("margin_left", 18)
	pad.add_theme_constant_override("margin_right", 18)
	pad.add_theme_constant_override("margin_top", 14)
	pad.add_theme_constant_override("margin_bottom", 14)
	panel.add_child(pad)

	var root_vbox := VBoxContainer.new()
	root_vbox.add_theme_constant_override("separation", 10)
	pad.add_child(root_vbox)

	# Draggable Header
	var hdr := HBoxContainer.new()
	hdr.add_theme_constant_override("separation", 8)
	hdr.mouse_default_cursor_shape = Control.CURSOR_MOVE
	hdr.gui_input.connect(_on_header_gui_input)
	root_vbox.add_child(hdr)

	var map_ic: MenuIconScript = MenuIconScript.new()
	map_ic.icon_name = "map"
	map_ic.icon_color = Color(0.45, 0.82, 0.99, 0.96)
	map_ic.custom_minimum_size = Vector2(20, 20)
	map_ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	hdr.add_child(map_ic)

	var title_lbl := Label.new()
	title_lbl.text = "World Map"
	title_lbl.mouse_filter = Control.MOUSE_FILTER_IGNORE
	title_lbl.add_theme_font_override("font", _font_bold)
	title_lbl.add_theme_font_size_override("font_size", 18)
	title_lbl.add_theme_color_override("font_color", Color(0.96, 0.98, 1.0, 1.0))
	hdr.add_child(title_lbl)

	map_size_badge = Label.new()
	map_size_badge.text = "256×256"
	map_size_badge.mouse_filter = Control.MOUSE_FILTER_IGNORE
	map_size_badge.add_theme_font_override("font", _font_medium)
	map_size_badge.add_theme_font_size_override("font_size", 12)
	map_size_badge.add_theme_color_override("font_color", Color(0.62, 0.78, 0.94, 0.90))
	hdr.add_child(map_size_badge)

	var hdr_sp := Control.new()
	hdr_sp.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	hdr_sp.mouse_filter = Control.MOUSE_FILTER_IGNORE
	hdr.add_child(hdr_sp)

	towns_btn = Button.new()
	towns_btn.text = "Town Names"
	towns_btn.focus_mode = Control.FOCUS_NONE
	towns_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	towns_btn.add_theme_font_override("font", _font_medium)
	towns_btn.add_theme_font_size_override("font_size", 13)
	towns_btn.add_theme_color_override("font_color", Color(0.95, 0.98, 1.0, 1.0))
	towns_btn.add_theme_stylebox_override("normal", _sb_pill_act)
	towns_btn.add_theme_stylebox_override("hover", _sb_pill_hov)
	towns_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.worldmap_toggle_towns()
			_last_sig = ""
	)
	hdr.add_child(towns_btn)

	var z_out := Button.new()
	z_out.text = "−"
	z_out.custom_minimum_size = Vector2(28, 28)
	z_out.focus_mode = Control.FOCUS_NONE
	z_out.tooltip_text = "Zoom Out Map"
	z_out.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	z_out.add_theme_font_override("font", _font_bold)
	z_out.add_theme_stylebox_override("normal", _sb_pill_norm)
	z_out.add_theme_stylebox_override("hover", _sb_pill_hov)
	z_out.pressed.connect(func() -> void:
		map_canvas.set_zoom_centered(map_canvas.zoom_level * 0.80)
	)
	hdr.add_child(z_out)

	zoom_lbl = Label.new()
	zoom_lbl.text = "1.0×"
	zoom_lbl.custom_minimum_size = Vector2(36.0, 0.0)
	zoom_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	zoom_lbl.add_theme_font_override("font", _font_medium)
	zoom_lbl.add_theme_font_size_override("font_size", 12)
	zoom_lbl.add_theme_color_override("font_color", Color(0.86, 0.92, 0.98, 0.95))
	hdr.add_child(zoom_lbl)

	var z_in := Button.new()
	z_in.text = "+"
	z_in.custom_minimum_size = Vector2(28, 28)
	z_in.focus_mode = Control.FOCUS_NONE
	z_in.tooltip_text = "Zoom In Map"
	z_in.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	z_in.add_theme_font_override("font", _font_bold)
	z_in.add_theme_stylebox_override("normal", _sb_pill_norm)
	z_in.add_theme_stylebox_override("hover", _sb_pill_hov)
	z_in.pressed.connect(func() -> void:
		map_canvas.set_zoom_centered(map_canvas.zoom_level * 1.25)
	)
	hdr.add_child(z_in)

	var center_btn := Button.new()
	center_btn.custom_minimum_size = Vector2(30, 28)
	center_btn.focus_mode = Control.FOCUS_NONE
	center_btn.tooltip_text = "Center Map on Camera"
	center_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	center_btn.add_theme_stylebox_override("normal", _sb_pill_norm)
	center_btn.add_theme_stylebox_override("hover", _sb_pill_hov)
	var tgt_ic: MenuIconScript = MenuIconScript.new()
	tgt_ic.icon_name = "target"
	tgt_ic.icon_color = Color(0.45, 0.82, 0.99, 0.95)
	tgt_ic.set_anchors_preset(Control.PRESET_CENTER)
	tgt_ic.custom_minimum_size = Vector2(15, 15)
	tgt_ic.offset_left = -7.5
	tgt_ic.offset_top = -7.5
	tgt_ic.offset_right = 7.5
	tgt_ic.offset_bottom = 7.5
	center_btn.add_child(tgt_ic)
	center_btn.pressed.connect(func() -> void:
		var cu := map_canvas.cam_gx / float(maxi(1, map_canvas.map_size_x))
		var cv := map_canvas.cam_gz / float(maxi(1, map_canvas.map_size_y))
		map_canvas.center_on_uv(cu, cv)
	)
	hdr.add_child(center_btn)

	var close_btn := Button.new()
	close_btn.custom_minimum_size = Vector2(30, 28)
	close_btn.focus_mode = Control.FOCUS_NONE
	close_btn.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
	close_btn.add_theme_stylebox_override("normal", _sb_close_norm)
	close_btn.add_theme_stylebox_override("hover", _sb_close_hov)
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
			openttd.worldmap_close()
	)
	hdr.add_child(close_btn)

	# View Mode Pills
	var modes_row := HBoxContainer.new()
	modes_row.add_theme_constant_override("separation", 6)
	root_vbox.add_child(modes_row)

	for m_idx in range(MODE_LABELS.size()):
		var mb := Button.new()
		mb.text = MODE_LABELS[m_idx]
		mb.focus_mode = Control.FOCUS_NONE
		mb.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
		mb.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		mb.add_theme_font_override("font", _font_medium)
		mb.add_theme_font_size_override("font_size", 13)
		mb.add_theme_color_override("font_color", Color(0.95, 0.98, 1.0, 1.0))
		mb.add_theme_stylebox_override("normal", _sb_pill_norm)
		mb.add_theme_stylebox_override("hover", _sb_pill_hov)
		var mode_val := m_idx
		mb.pressed.connect(func() -> void:
			if openttd != null:
				openttd.worldmap_set_mode(mode_val)
				_last_img_mode = -1
				_last_sig = ""
		)
		modes_row.add_child(mb)
		mode_buttons.append(mb)

	# Content Area: Map Canvas (Left) + Legend Sidebar (Right)
	var body := HBoxContainer.new()
	body.size_flags_vertical = Control.SIZE_EXPAND_FILL
	body.add_theme_constant_override("separation", 12)
	root_vbox.add_child(body)

	var map_frame := PanelContainer.new()
	map_frame.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	map_frame.size_flags_vertical = Control.SIZE_EXPAND_FILL
	map_frame.size_flags_stretch_ratio = 2.05
	map_frame.add_theme_stylebox_override("panel", _make_sb(Color(0.03, 0.05, 0.09, 0.85), Color(0.68, 0.80, 0.96, 0.16), 12, 6, 6, 6, 6))
	body.add_child(map_frame)

	map_canvas = MapCanvas.new()
	map_canvas.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	map_canvas.size_flags_vertical = Control.SIZE_EXPAND_FILL
	map_canvas.font_label = _font_medium
	map_canvas.tile_navigate.connect(func(tx: int, ty: int) -> void:
		if world_3d != null:
			world_3d.jump_to_tile(tx, ty)
	)
	map_canvas.hover_changed.connect(func(tx: int, ty: int) -> void:
		if tx >= 0 and ty >= 0:
			coord_lbl.text = "Tile (%d, %d)  ·  Click or drag to move camera  ·  Scroll to zoom map" % [tx, ty]
		else:
			coord_lbl.text = "Click or drag on map to move camera  ·  Scroll to zoom map"
	)
	map_canvas.zoom_changed.connect(func(nz: float) -> void:
		zoom_lbl.text = "%.1f×" % nz
	)
	map_frame.add_child(map_canvas)

	var leg_panel := PanelContainer.new()
	leg_panel.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	leg_panel.size_flags_vertical = Control.SIZE_EXPAND_FILL
	leg_panel.size_flags_stretch_ratio = 1.0
	leg_panel.add_theme_stylebox_override("panel", _make_sb(Color(0.06, 0.09, 0.15, 0.72), Color(0.68, 0.80, 0.96, 0.14), 12, 12, 10, 10, 10))
	body.add_child(leg_panel)

	var leg_outer := VBoxContainer.new()
	leg_outer.add_theme_constant_override("separation", 6)
	leg_panel.add_child(leg_outer)

	var leg_hdr := Label.new()
	leg_hdr.text = "LEGEND"
	leg_hdr.add_theme_font_override("font", _font_bold)
	leg_hdr.add_theme_font_size_override("font_size", 11)
	leg_hdr.add_theme_color_override("font_color", Color(0.58, 0.72, 0.88, 0.90))
	leg_outer.add_child(leg_hdr)

	var leg_scroll := ScrollContainer.new()
	leg_scroll.size_flags_vertical = Control.SIZE_EXPAND_FILL
	leg_scroll.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	leg_outer.add_child(leg_scroll)

	legend_vbox = VBoxContainer.new()
	legend_vbox.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	legend_vbox.add_theme_constant_override("separation", 5)
	leg_scroll.add_child(legend_vbox)

	coord_lbl = Label.new()
	coord_lbl.text = "Click or drag on map to move camera  ·  Scroll to zoom map"
	coord_lbl.add_theme_font_override("font", _font_medium)
	coord_lbl.add_theme_font_size_override("font_size", 12)
	coord_lbl.add_theme_color_override("font_color", Color(0.66, 0.78, 0.90, 0.88))
	root_vbox.add_child(coord_lbl)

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
			openttd.worldmap_close()
			get_viewport().set_input_as_handled()

func _process(_delta: float) -> void:
	if openttd == null or not openttd.is_running() or not openttd.is_modern_menu_enabled():
		visible = false
		_was_open = false
		return

	var st: Dictionary = openttd.get_worldmap_state()
	if not bool(st.get("open", false)):
		visible = false
		_was_open = false
		_last_sig = ""
		return

	visible = true
	if not _was_open:
		_was_open = true
		_center_panel()
		_last_img_msec = 0

	var sx := int(st.get("map_size_x", 256))
	var sy := int(st.get("map_size_y", 256))
	var cur_mode := int(st.get("mode", 0))
	var show_towns := bool(st.get("show_towns", true))

	map_canvas.map_size_x = sx
	map_canvas.map_size_y = sy
	map_canvas.show_towns = show_towns
	map_canvas.towns = st.get("towns", [])

	if world_3d != null:
		var ca: Dictionary = world_3d.get_camera_angles()
		map_canvas.cam_gx = float(ca.get("target_gx", float(sx) * 0.5))
		map_canvas.cam_gz = float(ca.get("target_gz", float(sy) * 0.5))
		map_canvas.cam_distance = float(ca.get("distance", 32.0))
	map_canvas.queue_redraw()

	var now := Time.get_ticks_msec()
	if cur_mode != _last_img_mode or (now - _last_img_msec) >= 450:
		_last_img_mode = cur_mode
		_last_img_msec = now
		var img: Image = openttd.get_worldmap_image(cur_mode, 512, 512)
		if img != null:
			_map_image = img
			if _map_texture == null:
				_map_texture = ImageTexture.create_from_image(img)
			else:
				_map_texture.update(img)
			map_canvas.map_tex = _map_texture
			map_canvas.queue_redraw()

	var leg: Array = st.get("legend", [])
	var sig := "%d|%d|%d|%d|%d" % [sx, sy, cur_mode, 1 if show_towns else 0, leg.size()]
	for li in leg:
		sig += "|%s" % String((li as Dictionary).get("label", ""))
	if sig == _last_sig:
		return
	_last_sig = sig

	map_size_badge.text = "%d×%d" % [sx, sy]
	towns_btn.add_theme_stylebox_override("normal", _sb_pill_act if show_towns else _sb_pill_norm)
	for i in range(mode_buttons.size()):
		mode_buttons[i].add_theme_stylebox_override("normal", _sb_pill_act if i == cur_mode else _sb_pill_norm)

	_rebuild_legend(leg)
	_update_glass()

func _center_panel() -> void:
	var vp := get_viewport_rect().size
	var pw := clampf(820.0, 620.0, vp.x - 24.0)
	var ph := clampf(548.0, 420.0, vp.y - 84.0)
	panel.size = Vector2(pw, ph)
	panel.position = Vector2((vp.x - pw) * 0.5, maxf(80.0, (vp.y - ph) * 0.5))
	_update_glass()

func _rebuild_legend(leg: Array) -> void:
	for c in legend_vbox.get_children():
		c.queue_free()

	for li in leg:
		var d := li as Dictionary
		var row := HBoxContainer.new()
		row.add_theme_constant_override("separation", 8)

		var sw_wrap := PanelContainer.new()
		sw_wrap.custom_minimum_size = Vector2(14.0, 14.0)
		sw_wrap.size_flags_vertical = Control.SIZE_SHRINK_CENTER
		sw_wrap.add_theme_stylebox_override("panel", _make_sb(d.get("color", Color.WHITE) as Color, Color(1, 1, 1, 0.35), 4))
		row.add_child(sw_wrap)

		var lbl := Label.new()
		lbl.text = String(d.get("label", ""))
		lbl.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		lbl.clip_text = true
		lbl.add_theme_font_override("font", _font_medium)
		lbl.add_theme_font_size_override("font_size", 13)
		lbl.add_theme_color_override("font_color", Color(0.90, 0.95, 1.0, 0.96))
		row.add_child(lbl)

		legend_vbox.add_child(row)
