extends Control

@onready var world_viewport_container: Control = $WorldViewportContainer
@onready var world_viewport: SubViewport = $WorldViewportContainer/WorldViewport
@onready var world_display: TextureRect = $WorldViewportContainer/WorldDisplay
@onready var world_3d: OpenTTDWorld3D = $WorldViewportContainer/WorldViewport/OpenTTDWorld3D
@onready var openttd: OpenTTDGame = $OpenTTDGame
@onready var main_menu: Control = $MainMenu
@onready var game_toolbar: Control = $GameToolbar
@onready var worldmap_panel: Control = $WorldMapPanel
@onready var finances_panel: Control = $FinancesPanel
@onready var saveload_panel: Control = $SaveLoadPanel
@onready var metro_panel: Control = $MetroPanel
@onready var metro_vehicle_panel: Control = $MetroVehiclePanel
@onready var new_game_panel: Control = $NewGamePanel
@onready var camera_hud: PanelContainer = $CameraHUD

func _ready() -> void:
	get_tree().set_auto_accept_quit(false)
	_apply_modern_theme()
	openttd.set_world_3d_node(world_3d)
	openttd.set_hud_control(camera_hud)
	main_menu.setup(openttd, world_3d)
	game_toolbar.setup(openttd, world_3d)
	worldmap_panel.setup(openttd, world_3d)
	finances_panel.setup(openttd, world_3d)
	saveload_panel.setup(openttd, world_3d)
	metro_panel.setup(openttd, world_3d)
	metro_vehicle_panel.setup(openttd, world_3d)
	new_game_panel.setup(openttd, world_3d)
	camera_hud.setup(openttd, world_3d)
	main_menu.new_game_requested.connect(new_game_panel.open_panel)
	new_game_panel.panel_visibility_changed.connect(main_menu.set_suppressed)
	game_toolbar.metro_button_pressed.connect(metro_panel.toggle_panel)
	metro_panel.panel_visibility_changed.connect(game_toolbar.set_metro_active)
	metro_panel.inspect_train_requested.connect(metro_vehicle_panel.open_train)
	metro_vehicle_panel.inspect_line_requested.connect(metro_panel.open_line_view)

	openttd.render_mode_changed.connect(_on_render_mode_changed)
	openttd.game_exited.connect(_on_game_exited)
	openttd.fatal_error.connect(_on_fatal_error)
	if world_display != null and world_viewport != null:
		world_display.texture = world_viewport.get_texture()
	_sync_world_viewport_size()
	if get_viewport() != null:
		get_viewport().size_changed.connect(_sync_world_viewport_size)
	_on_render_mode_changed(openttd.is_render_3d_mode())

func _apply_modern_theme() -> void:
	var families := PackedStringArray(["SF Pro Text", "SF Pro Display", "Inter", "Helvetica Neue", "Arial", "DejaVu Sans"])
	var f := SystemFont.new()
	f.font_names = families
	f.font_weight = 400
	f.antialiasing = TextServer.FONT_ANTIALIASING_LCD

	var tip_sb := StyleBoxFlat.new()
	tip_sb.bg_color = Color(0.055, 0.086, 0.137, 0.96)
	tip_sb.border_width_left = 1
	tip_sb.border_width_top = 1
	tip_sb.border_width_right = 1
	tip_sb.border_width_bottom = 1
	tip_sb.border_color = Color(0.45, 0.78, 0.98, 0.55)
	tip_sb.set_corner_radius_all(8)
	tip_sb.content_margin_left = 10
	tip_sb.content_margin_right = 10
	tip_sb.content_margin_top = 6
	tip_sb.content_margin_bottom = 6

	var t := Theme.new()
	t.default_font = f
	t.default_font_size = 14
	t.set_font("font", "TooltipLabel", f)
	t.set_font_size("font_size", "TooltipLabel", 13)
	t.set_color("font_color", "TooltipLabel", Color(0.94, 0.97, 1.0, 1.0))
	t.set_stylebox("panel", "TooltipPanel", tip_sb)
	theme = t

func _process(_delta: float) -> void:
	_sync_world_viewport_size()

func _sync_world_viewport_size() -> void:
	if world_viewport == null:
		return
	var target := Vector2i.ZERO
	var win := get_window()
	if win != null and win.size.x >= 64 and win.size.y >= 64:
		target = win.size
	elif get_viewport() != null:
		var r := Vector2i(get_viewport().get_visible_rect().size.round())
		if r.x >= 64 and r.y >= 64:
			target = r
	if target.x >= 64 and target.y >= 64:
		var clamped := Vector2i(clampi(target.x, 640, 3840), clampi(target.y, 480, 2160))
		if world_viewport.size != clamped:
			world_viewport.size = clamped

func _on_render_mode_changed(is_3d: bool) -> void:
	if world_viewport_container != null:
		world_viewport_container.visible = is_3d

func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST:
		openttd.stop_game()
		get_tree().quit()

func _on_game_exited() -> void:
	get_tree().quit()

func _on_fatal_error(message: String) -> void:
	push_error("OpenTTD fatal error: %s" % message)
	get_tree().quit(1)
