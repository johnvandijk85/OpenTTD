extends PanelContainer

var openttd: OpenTTDGame = null
var world_3d: OpenTTDWorld3D = null

@onready var mode_btn: Button = $Margin/VBox/TopRow/ModeBtn
@onready var rot_left_btn: Button = $Margin/VBox/TopRow/RotLeftBtn
@onready var rot_right_btn: Button = $Margin/VBox/TopRow/RotRightBtn
@onready var zoom_out_btn: Button = $Margin/VBox/TopRow/ZoomOutBtn
@onready var zoom_in_btn: Button = $Margin/VBox/TopRow/ZoomInBtn
@onready var low_btn: Button = $Margin/VBox/TopRow/LowBtn
@onready var iso_btn: Button = $Margin/VBox/TopRow/IsoBtn
@onready var top_btn: Button = $Margin/VBox/TopRow/TopBtn
@onready var reset_btn: Button = $Margin/VBox/TopRow/ResetBtn
@onready var angle_label: Label = $Margin/VBox/AngleLabel

func setup(p_openttd: OpenTTDGame, p_world_3d: OpenTTDWorld3D) -> void:
	openttd = p_openttd
	world_3d = p_world_3d
	_update_mode_button(openttd.is_render_3d_mode())

func _ready() -> void:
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

func _process(_delta: float) -> void:
	if openttd == null or world_3d == null:
		return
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
	rot_left_btn.disabled = not is_3d
	rot_right_btn.disabled = not is_3d
	zoom_out_btn.disabled = not is_3d
	zoom_in_btn.disabled = not is_3d
	low_btn.disabled = not is_3d
	iso_btn.disabled = not is_3d
	top_btn.disabled = not is_3d
	reset_btn.disabled = not is_3d
