extends Control

@onready var openttd: OpenTTDGame = $OpenTTDGame


func _ready() -> void:
	get_tree().set_auto_accept_quit(false)
	openttd.game_exited.connect(_on_game_exited)
	openttd.fatal_error.connect(_on_fatal_error)


func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST:
		openttd.stop_game()
		get_tree().quit()


func _on_game_exited() -> void:
	get_tree().quit()


func _on_fatal_error(message: String) -> void:
	push_error("OpenTTD fatal error: %s" % message)
	get_tree().quit(1)
