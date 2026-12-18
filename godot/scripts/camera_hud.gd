extends PanelContainer

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

@onready var margin_container: MarginContainer = $Margin
@onready var mode_btn: Button = $Margin/VBox/TopRow/ModeBtn
@onready var rot_left_btn: Button = $Margin/VBox/TopRow/RotLeftBtn
@onready var rot_right_btn: Button = $Margin/VBox/TopRow/RotRightBtn
@onready var zoom_out_btn: Button = $Margin/VBox/TopRow/ZoomOutBtn
@onready var zoom_in_btn: Button = $Margin/VBox/TopRow/ZoomInBtn
@onready var low_btn: Button = $Margin/VBox/TopRow/LowBtn
@onready var iso_btn: Button = $Margin/VBox/TopRow/IsoBtn
@onready var top_btn: Button = $Margin/VBox/TopRow/TopBtn
@onready var reset_btn: Button = $Margin/VBox/TopRow/ResetBtn
@onready var minimize_btn: Button = $Margin/VBox/TopRow/MinimizeBtn
@onready var angle_label: Label = $Margin/VBox/AngleLabel

var xray_btn: Button = null
var depth_row: HBoxContainer = null
var lvl_l1_btn: Button = null
var lvl_l2_btn: Button = null
var lvl_all_btn: Button = null

var _minimized: bool = false
var _font_medium: SystemFont = null
var _font_bold: SystemFont = null
var _mode_sb_3d_normal: StyleBoxFlat = null
var _mode_sb_3d_hover: StyleBoxFlat = null
var _mode_sb_2d_normal: StyleBoxFlat = null
var _mode_sb_2d_hover: StyleBoxFlat = null
var _xray_sb_active: StyleBoxFlat = null
var _xray_sb_active_hov: StyleBoxFlat = null

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_update_mode_button(openttd.is_render_3d_mode())
	if world_3d != null:
		if not world_3d.underground_view_changed.is_connected(_on_underground_changed):
			world_3d.underground_view_changed.connect(_on_underground_changed)
		_on_underground_changed(world_3d.is_underground_view(), world_3d.get_underground_level())

func _ready() -> void:
	_build_metro_hud_controls()
	_apply_modern_theme()
	mode_btn.pressed.connect(func() -> void:
		if openttd != null:
			openttd.toggle_render_3d_mode()
			_update_mode_button(openttd.is_render_3d_mode())
	)
	rot_left_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.rotate_camera_step(-45.0)
	)
	rot_right_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.rotate_camera_step(45.0)
	)
	zoom_out_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.zoom_camera(1.28)
	)
	zoom_in_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.zoom_camera(0.78)
	)
	low_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_camera_preset("low")
	)
	iso_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_camera_preset("iso")
	)
	top_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_camera_preset("top")
	)
	reset_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_camera_preset("reset")
	)
	minimize_btn.pressed.connect(func() -> void:
		set_minimized(not _minimized)
	)
	set_minimized(false)
	call_deferred("_fit_to_content")

func _build_metro_hud_controls() -> void:
	var top_row := $Margin/VBox/TopRow as HBoxContainer
	var vbox := $Margin/VBox as VBoxContainer
	xray_btn = Button.new()
	xray_btn.name = "UndergroundBtn"
	xray_btn.text = "Metro"
	xray_btn.tooltip_text = "Toggle Underground X-Ray View (U)"
	top_row.add_child(xray_btn)
	top_row.move_child(xray_btn, minimize_btn.get_index())
	xray_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_underground_view(not world_3d.is_underground_view(), world_3d.get_underground_level())
	)

	depth_row = HBoxContainer.new()
	depth_row.name = "UndergroundDepthRow"
	depth_row.alignment = BoxContainer.ALIGNMENT_CENTER
	depth_row.add_theme_constant_override("separation", 4)
	depth_row.visible = false
	vbox.add_child(depth_row)
	vbox.move_child(depth_row, top_row.get_index() + 1)

	lvl_l1_btn = Button.new()
	lvl_l1_btn.name = "Level1Btn"
	lvl_l1_btn.text = "L-1"
	lvl_l1_btn.tooltip_text = "Shallow Underground Level -1"
	lvl_l1_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_underground_view(true, 0)
	)
	depth_row.add_child(lvl_l1_btn)

	lvl_l2_btn = Button.new()
	lvl_l2_btn.name = "Level2Btn"
	lvl_l2_btn.text = "L-2"
	lvl_l2_btn.tooltip_text = "Deep Bore Level -2"
	lvl_l2_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_underground_view(true, 1)
	)
	depth_row.add_child(lvl_l2_btn)

	lvl_all_btn = Button.new()
	lvl_all_btn.name = "LevelAllBtn"
	lvl_all_btn.text = "All"
	lvl_all_btn.tooltip_text = "Show Both L-1 & L-2 Tunnels"
	lvl_all_btn.pressed.connect(func() -> void:
		if world_3d != null:
			world_3d.set_underground_view(true, -1)
	)
	depth_row.add_child(lvl_all_btn)

func _on_underground_changed(enabled: bool, active_level: int) -> void:
	if xray_btn != null and _xray_sb_active != null:
		xray_btn.text = "X-Ray" if enabled else "Metro"
		xray_btn.add_theme_stylebox_override("normal", _xray_sb_active if enabled else _mode_sb_2d_normal)
		xray_btn.add_theme_stylebox_override("hover", _xray_sb_active_hov if enabled else _mode_sb_2d_hover)
	if depth_row != null:
		depth_row.visible = enabled and (not _minimized)
	if lvl_l1_btn != null and _xray_sb_active != null:
		lvl_l1_btn.add_theme_stylebox_override("normal", _xray_sb_active if active_level == 0 else _mode_sb_2d_normal)
		lvl_l2_btn.add_theme_stylebox_override("normal", _xray_sb_active if active_level == 1 else _mode_sb_2d_normal)
		lvl_all_btn.add_theme_stylebox_override("normal", _xray_sb_active if active_level < 0 else _mode_sb_2d_normal)
	call_deferred("_fit_to_content")

func set_minimized(minimized: bool) -> void:
	_minimized = minimized
	for ctrl: Control in [mode_btn, rot_left_btn, rot_right_btn, zoom_out_btn, zoom_in_btn, low_btn, iso_btn, top_btn, reset_btn, xray_btn, angle_label]:
		if ctrl != null:
			ctrl.visible = not _minimized
	if depth_row != null:
		depth_row.visible = (not _minimized) and (world_3d != null and world_3d.is_underground_view())
	if _minimized:
		minimize_btn.text = "▴ View"
		minimize_btn.tooltip_text = "Expand View Options"
		margin_container.add_theme_constant_override("margin_left", 5)
		margin_container.add_theme_constant_override("margin_right", 5)
	else:
		minimize_btn.text = "▾"
		minimize_btn.tooltip_text = "Minimize View Options"
		margin_container.add_theme_constant_override("margin_left", 8)
		margin_container.add_theme_constant_override("margin_right", 8)
	_fit_to_content()
	call_deferred("_fit_to_content")

func is_minimized() -> bool:
	return _minimized

func _fit_to_content() -> void:
	var sz := get_combined_minimum_size()
	offset_right = -14.0
	offset_bottom = -14.0
	offset_left = -14.0 - sz.x
	offset_top = -14.0 - sz.y
	size = sz

func _apply_modern_theme() -> void:
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	var families := PackedStringArray(["SF Pro Display", "SF Pro Text", "Inter", "Helvetica Neue", "Arial", "DejaVu Sans"])
	_font_medium = SystemFont.new()
	_font_medium.font_names = families
	_font_medium.font_weight = 500
	_font_medium.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	_font_bold = SystemFont.new()
	_font_bold.font_names = families
	_font_bold.font_weight = 700
	_font_bold.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	var panel_sb := StyleBoxFlat.new()
	panel_sb.bg_color = Color(0.055, 0.085, 0.135, 0.86)
	panel_sb.border_width_left = 1
	panel_sb.border_width_top = 1
	panel_sb.border_width_right = 1
	panel_sb.border_width_bottom = 1
	panel_sb.border_color = Color(0.68, 0.82, 1.0, 0.22)
	panel_sb.corner_radius_top_left = 12
	panel_sb.corner_radius_top_right = 12
	panel_sb.corner_radius_bottom_right = 12
	panel_sb.corner_radius_bottom_left = 12
	panel_sb.shadow_color = Color(0.0, 0.02, 0.06, 0.45)
	panel_sb.shadow_size = 14
	panel_sb.shadow_offset = Vector2(0.0, 4.0)
	add_theme_stylebox_override("panel", panel_sb)

	var make_btn_sb := func(bg: Color, border: Color) -> StyleBoxFlat:
		var sb := StyleBoxFlat.new()
		sb.bg_color = bg
		sb.border_width_left = 1
		sb.border_width_top = 1
		sb.border_width_right = 1
		sb.border_width_bottom = 1
		sb.border_color = border
		sb.corner_radius_top_left = 7
		sb.corner_radius_top_right = 7
		sb.corner_radius_bottom_right = 7
		sb.corner_radius_bottom_left = 7
		sb.content_margin_left = 8
		sb.content_margin_right = 8
		sb.content_margin_top = 3
		sb.content_margin_bottom = 3
		return sb

	var sb_norm: StyleBoxFlat = make_btn_sb.call(Color(0.12, 0.17, 0.25, 0.80), Color(0.68, 0.80, 0.96, 0.14))
	var sb_hov: StyleBoxFlat = make_btn_sb.call(Color(0.18, 0.26, 0.38, 0.94), Color(0.45, 0.78, 0.98, 0.48))
	var sb_prs: StyleBoxFlat = make_btn_sb.call(Color(0.09, 0.14, 0.21, 0.96), Color(0.45, 0.78, 0.98, 0.65))
	var sb_dis: StyleBoxFlat = make_btn_sb.call(Color(0.08, 0.11, 0.16, 0.45), Color(0.50, 0.60, 0.72, 0.08))

	_mode_sb_3d_normal = make_btn_sb.call(Color(0.06, 0.54, 0.84, 0.90), Color(0.42, 0.85, 1.0, 0.55))
	_mode_sb_3d_hover = make_btn_sb.call(Color(0.11, 0.62, 0.92, 1.0), Color(0.58, 0.90, 1.0, 0.80))
	_mode_sb_2d_normal = sb_norm
	_mode_sb_2d_hover = sb_hov
	_xray_sb_active = make_btn_sb.call(Color(0.05, 0.56, 0.64, 0.92), Color(0.32, 0.92, 1.0, 0.72))
	_xray_sb_active_hov = make_btn_sb.call(Color(0.09, 0.66, 0.74, 1.0), Color(0.52, 0.96, 1.0, 0.88))

	for b in [mode_btn, rot_left_btn, rot_right_btn, zoom_out_btn, zoom_in_btn, low_btn, iso_btn, top_btn, reset_btn, xray_btn, lvl_l1_btn, lvl_l2_btn, lvl_all_btn, minimize_btn]:
		if b == null:
			continue
		b.focus_mode = Control.FOCUS_NONE
		b.mouse_default_cursor_shape = Control.CURSOR_POINTING_HAND
		b.add_theme_font_override("font", _font_medium)
		b.add_theme_font_size_override("font_size", 13)
		b.add_theme_color_override("font_color", Color(0.90, 0.94, 0.99, 1.0))
		b.add_theme_color_override("font_hover_color", Color(1.0, 1.0, 1.0, 1.0))
		b.add_theme_color_override("font_disabled_color", Color(0.48, 0.55, 0.64, 0.55))
		b.add_theme_stylebox_override("normal", sb_norm)
		b.add_theme_stylebox_override("hover", sb_hov)
		b.add_theme_stylebox_override("pressed", sb_prs)
		b.add_theme_stylebox_override("disabled", sb_dis)

	mode_btn.add_theme_font_override("font", _font_bold)
	for icon_btn in [rot_left_btn, rot_right_btn, zoom_out_btn, zoom_in_btn]:
		icon_btn.add_theme_font_size_override("font_size", 15)
	angle_label.add_theme_font_override("font", _font_medium)
	angle_label.add_theme_font_size_override("font_size", 12)
	angle_label.add_theme_color_override("font_color", Color(0.68, 0.77, 0.88, 0.95))
	minimize_btn.add_theme_color_override("font_color", Color(0.74, 0.84, 0.96, 0.96))

func _process(_delta: float) -> void:
	if openttd == null or world_3d == null:
		return
	var menu_st: Dictionary = openttd.get_menu_state()
	var in_menu := bool(menu_st.get("in_title_menu", false))
	if in_menu and bool(menu_st.get("modern_menu_enabled", true)):
		visible = false
		return
	visible = openttd.is_running()
	var is_3d := openttd.is_render_3d_mode()
	_update_mode_button(is_3d)
	if is_3d:
		var a := world_3d.get_camera_angles()
		angle_label.text = "Yaw %d° · Pitch %d° · Zoom %.0f" % [
			int(round(a.get("yaw", 45.0))),
			int(round(a.get("pitch", 38.0))),
			float(a.get("distance", 32.0))
		]
	else:
		angle_label.text = "Classic 2D Mode (F9 for 3D)"

func _update_mode_button(is_3d: bool) -> void:
	mode_btn.text = "3D" if is_3d else "2D"
	if _mode_sb_3d_normal != null:
		mode_btn.add_theme_stylebox_override("normal", _mode_sb_3d_normal if is_3d else _mode_sb_2d_normal)
		mode_btn.add_theme_stylebox_override("hover", _mode_sb_3d_hover if is_3d else _mode_sb_2d_hover)
	rot_left_btn.disabled = not is_3d
	rot_right_btn.disabled = not is_3d
	zoom_out_btn.disabled = not is_3d
	zoom_in_btn.disabled = not is_3d
	low_btn.disabled = not is_3d
	iso_btn.disabled = not is_3d
	top_btn.disabled = not is_3d
	reset_btn.disabled = not is_3d
	if xray_btn != null:
		xray_btn.disabled = not is_3d
		lvl_l1_btn.disabled = not is_3d
		lvl_l2_btn.disabled = not is_3d
		lvl_all_btn.disabled = not is_3d
