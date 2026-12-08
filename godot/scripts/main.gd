extends Control

@onready var world_viewport_container: SubViewportContainer = $WorldViewportContainer
@onready var world_3d: OpenTTDWorld3D = $WorldViewportContainer/WorldViewport/OpenTTDWorld3D
@onready var openttd: OpenTTDGame = $OpenTTDGame
@onready var main_menu: Control = $MainMenu
@onready var game_toolbar: Control = $GameToolbar
@onready var worldmap_panel: Control = $WorldMapPanel
@onready var finances_panel: Control = $FinancesPanel
@onready var saveload_panel: Control = $SaveLoadPanel
@onready var camera_hud: PanelContainer = $CameraHUD

func _ready() -> void:
	get_tree().set_auto_accept_quit(false)
	openttd.set_world_3d_node(world_3d)
	openttd.set_hud_control(camera_hud)
	main_menu.setup(openttd, world_3d)
	game_toolbar.setup(openttd, world_3d)
	worldmap_panel.setup(openttd, world_3d)
	finances_panel.setup(openttd, world_3d)
	saveload_panel.setup(openttd, world_3d)
	camera_hud.setup(openttd, world_3d)

	openttd.render_mode_changed.connect(_on_render_mode_changed)
	openttd.game_exited.connect(_on_game_exited)
	openttd.fatal_error.connect(_on_fatal_error)
	_on_render_mode_changed(openttd.is_render_3d_mode())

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
