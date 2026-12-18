class_name MenuIcon
extends Control

@export var icon_name: String = "play":
	set(v):
		icon_name = v
		queue_redraw()

@export var icon_color: Color = Color(0.89, 0.94, 0.99, 1.0):
	set(v):
		icon_color = v
		queue_redraw()

@export var secondary_color: Color = Color(0.22, 0.74, 0.97, 1.0):
	set(v):
		secondary_color = v
		queue_redraw()

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR

func _draw() -> void:
	var s := minf(size.x, size.y)
	if s <= 2.0:
		return
	var c := size * 0.5
	var col := icon_color
	var lw := clampf(s * 0.082, 1.5, 2.75)

	match icon_name:
		"logo":
			_draw_logo(Rect2(Vector2.ZERO, size))
		"play":
			var r := s * 0.34
			var pts := PackedVector2Array([
				c + Vector2(-r * 0.55, -r * 0.82),
				c + Vector2(r * 0.95, 0.0),
				c + Vector2(-r * 0.55, r * 0.82),
			])
			draw_colored_polygon(pts, col)
		"chevron":
			var r := s * 0.26
			draw_line(c + Vector2(-r * 0.45, -r * 0.8), c + Vector2(r * 0.55, 0.0), col, lw, true)
			draw_line(c + Vector2(r * 0.55, 0.0), c + Vector2(-r * 0.45, r * 0.8), col, lw, true)
		"load":
			var w := s * 0.66
			var h := s * 0.50
			var tl := c - Vector2(w * 0.5, h * 0.45)
			var tab := PackedVector2Array([
				tl + Vector2(0.0, h * 0.18),
				tl,
				tl + Vector2(w * 0.38, 0.0),
				tl + Vector2(w * 0.48, h * 0.18),
			])
			draw_polyline(tab, col, lw, true)
			_draw_rect_outline(Rect2(tl + Vector2(0.0, h * 0.18), Vector2(w, h * 0.82)), col, lw)
		"scenario":
			var r := s * 0.34
			draw_arc(c, r, 0.0, TAU, 24, col, lw, true)
			draw_arc(c, r * 0.52, -PI * 0.5, PI * 0.5, 12, col, lw * 0.8, true)
			draw_line(c - Vector2(r, 0.0), c + Vector2(r, 0.0), col, lw * 0.8, true)
			draw_line(c - Vector2(0.0, r), c + Vector2(0.0, r), col, lw * 0.8, true)
		"heightmap":
			var b := s * 0.36
			var m1 := PackedVector2Array([
				c + Vector2(-b, b * 0.72),
				c + Vector2(-b * 0.25, -b * 0.62),
				c + Vector2(b * 0.28, b * 0.30),
				c + Vector2(b * 0.62, -b * 0.22),
				c + Vector2(b, b * 0.72),
			])
			draw_polyline(m1, col, lw, true)
			draw_line(c + Vector2(-b, b * 0.72), c + Vector2(b, b * 0.72), col, lw, true)
		"multiplayer":
			var r := s * 0.14
			draw_arc(c + Vector2(-s * 0.14, -s * 0.12), r, 0.0, TAU, 16, col, lw, true)
			draw_arc(c + Vector2(s * 0.16, -s * 0.10), r * 0.85, 0.0, TAU, 16, col, lw * 0.9, true)
			draw_arc(c + Vector2(-s * 0.14, s * 0.26), s * 0.22, PI * 1.15, PI * 1.85, 14, col, lw, true)
			draw_arc(c + Vector2(s * 0.16, s * 0.26), s * 0.19, PI * 1.2, PI * 1.85, 14, col, lw * 0.9, true)
		"editor":
			var r := s * 0.32
			draw_line(c + Vector2(-r, r), c + Vector2(r * 0.65, -r * 0.65), col, lw * 1.15, true)
			draw_line(c + Vector2(r * 0.35, -r * 0.95), c + Vector2(r * 0.95, -r * 0.35), col, lw, true)
			draw_line(c + Vector2(-r, r), c + Vector2(-r * 0.45, r * 0.88), col, lw, true)
		"content":
			var r := s * 0.32
			draw_line(c + Vector2(0.0, -r), c + Vector2(0.0, r * 0.55), col, lw, true)
			draw_line(c + Vector2(-r * 0.48, r * 0.12), c + Vector2(0.0, r * 0.60), col, lw, true)
			draw_line(c + Vector2(r * 0.48, r * 0.12), c + Vector2(0.0, r * 0.60), col, lw, true)
			draw_line(c + Vector2(-r * 0.82, r * 0.88), c + Vector2(r * 0.82, r * 0.88), col, lw, true)
		"options":
			var r := s * 0.26
			draw_arc(c, r * 0.62, 0.0, TAU, 18, col, lw, true)
			for i in range(6):
				var a := float(i) * TAU / 6.0
				var dir := Vector2(cos(a), sin(a))
				draw_line(c + dir * (r * 0.82), c + dir * (r * 1.28), col, lw * 1.1, true)
		"highscore":
			var r := s * 0.34
			draw_line(c + Vector2(-r * 0.72, r * 0.25), c + Vector2(-r * 0.72, r * 0.85), col, lw * 1.25, true)
			draw_line(c + Vector2(0.0, -r * 0.55), c + Vector2(0.0, r * 0.85), col, lw * 1.25, true)
			draw_line(c + Vector2(r * 0.72, -r * 0.10), c + Vector2(r * 0.72, r * 0.85), col, lw * 1.25, true)
			draw_line(c + Vector2(-r * 0.95, r * 0.88), c + Vector2(r * 0.95, r * 0.88), col, lw, true)
		"help":
			var r := s * 0.34
			draw_arc(c, r, 0.0, TAU, 24, col, lw, true)
			draw_arc(c + Vector2(0.0, -r * 0.18), r * 0.28, -PI * 0.95, PI * 0.35, 12, col, lw, true)
			draw_circle(c + Vector2(0.0, r * 0.42), lw * 0.55, col)
		"quit":
			var r := s * 0.28
			draw_arc(c, r, -PI * 0.28, PI * 1.28, 22, col, lw, true)
			draw_line(c + Vector2(0.0, -r * 1.15), c + Vector2(0.0, -r * 0.15), col, lw, true)
		"back":
			var r := s * 0.32
			draw_line(c + Vector2(r * 0.8, 0.0), c + Vector2(-r * 0.75, 0.0), col, lw, true)
			draw_line(c + Vector2(-r * 0.15, -r * 0.62), c + Vector2(-r * 0.8, 0.0), col, lw, true)
			draw_line(c + Vector2(-r * 0.15, r * 0.62), c + Vector2(-r * 0.8, 0.0), col, lw, true)
		"cube":
			var r := s * 0.34
			var top_pt := c + Vector2(0.0, -r)
			var ul := c + Vector2(-r * 0.86, -r * 0.48)
			var ur := c + Vector2(r * 0.86, -r * 0.48)
			var lr := c + Vector2(r * 0.86, r * 0.48)
			var ll := c + Vector2(-r * 0.86, r * 0.48)
			var bot := c + Vector2(0.0, r)
			draw_polyline(PackedVector2Array([top_pt, ur, lr, bot, ll, ul, top_pt]), col, lw, true)
			draw_line(ul, c, col, lw, true)
			draw_line(ur, c, col, lw, true)
			draw_line(c, bot, col, lw, true)
		"pause":
			var h := s * 0.32
			var dx := s * 0.14
			draw_line(c + Vector2(-dx, -h), c + Vector2(-dx, h), col, lw * 1.45, true)
			draw_line(c + Vector2(dx, -h), c + Vector2(dx, h), col, lw * 1.45, true)
		"fast_forward":
			var r := s * 0.28
			var p1 := PackedVector2Array([c + Vector2(-r * 1.05, -r * 0.72), c + Vector2(-r * 0.05, 0.0), c + Vector2(-r * 1.05, r * 0.72)])
			var p2 := PackedVector2Array([c + Vector2(0.0, -r * 0.72), c + Vector2(r * 1.0, 0.0), c + Vector2(0.0, r * 0.72)])
			draw_colored_polygon(p1, col)
			draw_colored_polygon(p2, col)
		"save":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c - Vector2(r, r), Vector2(r * 2.0, r * 2.0)), col, lw)
			draw_rect(Rect2(c + Vector2(-r * 0.48, -r * 0.92), Vector2(r * 0.96, r * 0.56)), col, false, lw)
			draw_rect(Rect2(c + Vector2(-r * 0.52, r * 0.14), Vector2(r * 1.04, r * 0.72)), Color(col.r, col.g, col.b, col.a * 0.35), true)
		"map":
			var w := s * 0.36
			var h := s * 0.28
			var pts := PackedVector2Array([
				c + Vector2(-w, -h * 0.75), c + Vector2(-w * 0.32, -h),
				c + Vector2(w * 0.32, -h * 0.65), c + Vector2(w, -h * 0.95),
				c + Vector2(w, h * 0.75), c + Vector2(w * 0.32, h),
				c + Vector2(-w * 0.32, h * 0.65), c + Vector2(-w, h * 0.95),
				c + Vector2(-w, -h * 0.75),
			])
			draw_polyline(pts, col, lw, true)
			draw_line(c + Vector2(-w * 0.32, -h), c + Vector2(-w * 0.32, h * 0.65), col, lw * 0.85, true)
			draw_line(c + Vector2(w * 0.32, -h * 0.65), c + Vector2(w * 0.32, h), col, lw * 0.85, true)
		"towns":
			var r := s * 0.34
			draw_rect(Rect2(c + Vector2(-r * 0.85, -r * 0.15), Vector2(r * 0.65, r * 1.05)), col, false, lw)
			draw_rect(Rect2(c + Vector2(-r * 0.10, -r * 0.78), Vector2(r * 0.88, r * 1.68)), col, false, lw)
			draw_line(c + Vector2(-r, r * 0.92), c + Vector2(r, r * 0.92), col, lw, true)
		"subsidies":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c - Vector2(r * 0.82, r * 0.65), Vector2(r * 1.64, r * 1.30)), col, lw)
			draw_line(c + Vector2(-r * 0.48, -r * 0.16), c + Vector2(r * 0.48, -r * 0.16), col, lw, true)
			draw_line(c + Vector2(-r * 0.48, r * 0.22), c + Vector2(r * 0.28, r * 0.22), col, lw, true)
		"stations":
			var r := s * 0.34
			draw_line(c + Vector2(-r, r * 0.75), c + Vector2(r, r * 0.75), col, lw * 1.15, true)
			draw_arc(c + Vector2(0.0, r * 0.15), r * 0.76, PI, TAU, 16, col, lw, true)
			draw_line(c + Vector2(-r * 0.76, r * 0.15), c + Vector2(-r * 0.76, r * 0.75), col, lw, true)
			draw_line(c + Vector2(r * 0.76, r * 0.15), c + Vector2(r * 0.76, r * 0.75), col, lw, true)
		"finances":
			var r := s * 0.34
			draw_arc(c, r * 0.92, 0.0, TAU, 24, col, lw, true)
			draw_line(c + Vector2(0.0, -r * 0.56), c + Vector2(0.0, r * 0.56), col, lw * 0.95, true)
			draw_arc(c + Vector2(0.0, -r * 0.20), r * 0.24, PI * 0.5, PI * 1.85, 10, col, lw * 0.95, true)
			draw_arc(c + Vector2(0.0, r * 0.20), r * 0.24, -PI * 0.5, PI * 0.85, 10, col, lw * 0.95, true)
		"companies":
			var r := s * 0.32
			draw_rect(Rect2(c + Vector2(-r * 0.85, -r * 0.38), Vector2(r * 1.70, r * 1.18)), col, false, lw)
			draw_rect(Rect2(c + Vector2(-r * 0.34, -r * 0.75), Vector2(r * 0.68, r * 0.37)), col, false, lw)
			draw_line(c + Vector2(-r * 0.85, r * 0.10), c + Vector2(r * 0.85, r * 0.10), col, lw * 0.85, true)
		"story":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c - Vector2(r * 0.85, r * 0.72), Vector2(r * 1.70, r * 1.44)), col, lw)
			draw_line(c, c + Vector2(0.0, -r * 0.72), col, lw * 0.9, true)
			draw_line(c, c + Vector2(0.0, r * 0.72), col, lw * 0.9, true)
		"goals":
			var r := s * 0.34
			draw_line(c + Vector2(-r * 0.55, -r * 0.85), c + Vector2(-r * 0.55, r * 0.88), col, lw * 1.1, true)
			var flag := PackedVector2Array([c + Vector2(-r * 0.55, -r * 0.82), c + Vector2(r * 0.75, -r * 0.42), c + Vector2(-r * 0.55, 0.0)])
			draw_colored_polygon(flag, col)
		"graphs":
			var r := s * 0.34
			draw_line(c + Vector2(-r, -r * 0.85), c + Vector2(-r, r * 0.85), col, lw, true)
			draw_line(c + Vector2(-r, r * 0.85), c + Vector2(r, r * 0.85), col, lw, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.78, r * 0.45),
				c + Vector2(-r * 0.25, -r * 0.10),
				c + Vector2(r * 0.22, r * 0.22),
				c + Vector2(r * 0.82, -r * 0.65),
			]), col, lw * 1.15, true)
		"league":
			var r := s * 0.34
			draw_arc(c + Vector2(0.0, -r * 0.25), r * 0.55, 0.0, PI, 14, col, lw, true)
			draw_line(c + Vector2(-r * 0.55, -r * 0.68), c + Vector2(r * 0.55, -r * 0.68), col, lw, true)
			draw_line(c + Vector2(-r * 0.55, -r * 0.68), c + Vector2(-r * 0.55, -r * 0.25), col, lw, true)
			draw_line(c + Vector2(r * 0.55, -r * 0.68), c + Vector2(r * 0.55, -r * 0.25), col, lw, true)
			draw_line(c + Vector2(0.0, r * 0.30), c + Vector2(0.0, r * 0.82), col, lw, true)
			draw_line(c + Vector2(-r * 0.45, r * 0.82), c + Vector2(r * 0.45, r * 0.82), col, lw, true)
		"industries":
			var r := s * 0.36
			var pts := PackedVector2Array([
				c + Vector2(-r * 0.90, r * 0.82),
				c + Vector2(-r * 0.90, -r * 0.10),
				c + Vector2(-r * 0.30, r * 0.22),
				c + Vector2(-r * 0.30, -r * 0.10),
				c + Vector2(r * 0.30, r * 0.22),
				c + Vector2(r * 0.30, -r * 0.82),
				c + Vector2(r * 0.86, -r * 0.82),
				c + Vector2(r * 0.86, r * 0.82),
				c + Vector2(-r * 0.90, r * 0.82),
			])
			draw_polyline(pts, col, lw, true)
		"train":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.68, -r * 0.82), Vector2(r * 1.36, r * 1.32)), col, lw)
			draw_line(c + Vector2(-r * 0.68, -r * 0.15), c + Vector2(r * 0.68, -r * 0.15), col, lw * 0.85, true)
			draw_circle(c + Vector2(-r * 0.36, r * 0.24), lw * 0.55, col)
			draw_circle(c + Vector2(r * 0.36, r * 0.24), lw * 0.55, col)
			draw_line(c + Vector2(-r * 0.45, r * 0.55), c + Vector2(-r * 0.72, r * 0.92), col, lw, true)
			draw_line(c + Vector2(r * 0.45, r * 0.55), c + Vector2(r * 0.72, r * 0.92), col, lw, true)
		"road_veh":
			var r := s * 0.35
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.88, -r * 0.48), Vector2(r * 1.76, r * 0.92)), col, lw)
			draw_circle(c + Vector2(-r * 0.48, r * 0.62), r * 0.20, col)
			draw_circle(c + Vector2(r * 0.48, r * 0.62), r * 0.20, col)
		"ship":
			var r := s * 0.36
			var hull := PackedVector2Array([
				c + Vector2(-r * 0.90, r * 0.18),
				c + Vector2(r * 0.90, r * 0.18),
				c + Vector2(r * 0.58, r * 0.72),
				c + Vector2(-r * 0.58, r * 0.72),
				c + Vector2(-r * 0.90, r * 0.18),
			])
			draw_polyline(hull, col, lw, true)
			draw_rect(Rect2(c + Vector2(-r * 0.38, -r * 0.48), Vector2(r * 0.76, r * 0.66)), col, false, lw)
		"aircraft":
			var r := s * 0.36
			draw_line(c + Vector2(0.0, -r * 0.90), c + Vector2(0.0, r * 0.85), col, lw * 1.15, true)
			draw_line(c + Vector2(-r * 0.92, r * 0.08), c + Vector2(0.0, -r * 0.26), col, lw * 1.15, true)
			draw_line(c + Vector2(r * 0.92, r * 0.08), c + Vector2(0.0, -r * 0.26), col, lw * 1.15, true)
			draw_line(c + Vector2(-r * 0.38, r * 0.72), c + Vector2(r * 0.38, r * 0.72), col, lw, true)
		"zoom_in":
			var r := s * 0.26
			var cc := c + Vector2(-s * 0.06, -s * 0.06)
			draw_arc(cc, r, 0.0, TAU, 20, col, lw, true)
			draw_line(cc + Vector2(r * 0.72, r * 0.72), c + Vector2(s * 0.36, s * 0.36), col, lw * 1.25, true)
			draw_line(cc + Vector2(-r * 0.45, 0.0), cc + Vector2(r * 0.45, 0.0), col, lw * 0.9, true)
			draw_line(cc + Vector2(0.0, -r * 0.45), cc + Vector2(0.0, r * 0.45), col, lw * 0.9, true)
		"zoom_out":
			var r := s * 0.26
			var cc := c + Vector2(-s * 0.06, -s * 0.06)
			draw_arc(cc, r, 0.0, TAU, 20, col, lw, true)
			draw_line(cc + Vector2(r * 0.72, r * 0.72), c + Vector2(s * 0.36, s * 0.36), col, lw * 1.25, true)
			draw_line(cc + Vector2(-r * 0.45, 0.0), cc + Vector2(r * 0.45, 0.0), col, lw * 0.9, true)
		"build_rail":
			var r := s * 0.35
			draw_line(c + Vector2(-r * 0.55, r * 0.85), c + Vector2(r * 0.25, -r * 0.85), col, lw * 1.1, true)
			draw_line(c + Vector2(r * 0.10, r * 0.85), c + Vector2(r * 0.90, -r * 0.85), col, lw * 1.1, true)
			draw_line(c + Vector2(-r * 0.65, r * 0.42), c + Vector2(r * 0.45, r * 0.42), col, lw, true)
			draw_line(c + Vector2(-r * 0.38, -r * 0.05), c + Vector2(r * 0.72, -r * 0.05), col, lw, true)
			draw_line(c + Vector2(-r * 0.10, -r * 0.52), c + Vector2(r * 0.95, -r * 0.52), col, lw, true)
		"build_road":
			var r := s * 0.35
			draw_line(c + Vector2(-r * 0.72, r * 0.85), c + Vector2(-r * 0.22, -r * 0.85), col, lw * 1.1, true)
			draw_line(c + Vector2(r * 0.72, r * 0.85), c + Vector2(r * 0.22, -r * 0.85), col, lw * 1.1, true)
			draw_line(c + Vector2(0.0, r * 0.62), c + Vector2(0.0, r * 0.20), col, lw, true)
			draw_line(c + Vector2(0.0, -r * 0.15), c + Vector2(0.0, -r * 0.58), col, lw, true)
		"build_tram":
			var r := s * 0.34
			draw_line(c + Vector2(-r * 0.55, -r * 0.82), c + Vector2(r * 0.55, -r * 0.82), col, lw, true)
			draw_line(c + Vector2(0.0, -r * 0.82), c + Vector2(0.0, -r * 0.42), col, lw, true)
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.65, -r * 0.42), Vector2(r * 1.30, r * 1.10)), col, lw)
			draw_line(c + Vector2(-r * 0.72, r * 0.86), c + Vector2(r * 0.72, r * 0.86), col, lw, true)
		"build_metro":
			var r := s * 0.36
			# Subway tunnel arch + stylized M emblem
			draw_arc(c + Vector2(0.0, r * 0.15), r * 0.84, PI, TAU, 18, col, lw * 1.05, true)
			draw_line(c + Vector2(-r * 0.84, r * 0.15), c + Vector2(-r * 0.84, r * 0.78), col, lw * 1.05, true)
			draw_line(c + Vector2(r * 0.84, r * 0.15), c + Vector2(r * 0.84, r * 0.78), col, lw * 1.05, true)
			draw_line(c + Vector2(-r * 0.94, r * 0.78), c + Vector2(r * 0.94, r * 0.78), col, lw, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.42, r * 0.54),
				c + Vector2(-r * 0.42, -r * 0.18),
				c + Vector2(0.0, r * 0.24),
				c + Vector2(r * 0.42, -r * 0.18),
				c + Vector2(r * 0.42, r * 0.54),
			]), col, lw * 1.1, true)
		"build_water":
			var r := s * 0.35
			draw_arc(c + Vector2(-r * 0.45, 0.0), r * 0.45, 0.0, PI, 10, col, lw, true)
			draw_arc(c + Vector2(r * 0.45, 0.0), r * 0.45, 0.0, PI, 10, col, lw, true)
			draw_line(c + Vector2(0.0, -r * 0.82), c + Vector2(0.0, r * 0.48), col, lw, true)
			draw_line(c + Vector2(-r * 0.35, -r * 0.45), c + Vector2(r * 0.35, -r * 0.45), col, lw, true)
		"build_air":
			var r := s * 0.35
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.85, -r * 0.75), Vector2(r * 1.70, r * 1.50)), col, lw)
			draw_line(c + Vector2(-r * 0.45, r * 0.45), c + Vector2(r * 0.45, -r * 0.45), col, lw * 1.2, true)
		"landscape":
			var r := s * 0.36
			var pts := PackedVector2Array([
				c + Vector2(-r * 0.95, r * 0.68),
				c + Vector2(-r * 0.25, -r * 0.62),
				c + Vector2(r * 0.22, r * 0.15),
				c + Vector2(r * 0.56, -r * 0.28),
				c + Vector2(r * 0.95, r * 0.68),
			])
			draw_polyline(pts, col, lw * 1.1, true)
			draw_line(c + Vector2(-r * 0.95, r * 0.68), c + Vector2(r * 0.95, r * 0.68), col, lw, true)
		"music":
			var r := s * 0.32
			draw_circle(c + Vector2(-r * 0.42, r * 0.55), r * 0.24, col)
			draw_circle(c + Vector2(r * 0.48, r * 0.38), r * 0.24, col)
			draw_line(c + Vector2(-r * 0.18, r * 0.55), c + Vector2(-r * 0.18, -r * 0.68), col, lw, true)
			draw_line(c + Vector2(r * 0.72, r * 0.38), c + Vector2(r * 0.72, -r * 0.82), col, lw, true)
			draw_line(c + Vector2(-r * 0.18, -r * 0.68), c + Vector2(r * 0.72, -r * 0.82), col, lw * 1.35, true)
		"news":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c - Vector2(r * 0.85, r * 0.70), Vector2(r * 1.70, r * 1.40)), col, lw)
			draw_rect(Rect2(c + Vector2(-r * 0.56, -r * 0.42), Vector2(r * 0.52, r * 0.45)), col, false, lw * 0.9)
			draw_line(c + Vector2(r * 0.12, -r * 0.36), c + Vector2(r * 0.58, -r * 0.36), col, lw, true)
			draw_line(c + Vector2(r * 0.12, -r * 0.02), c + Vector2(r * 0.58, -r * 0.02), col, lw, true)
			draw_line(c + Vector2(-r * 0.56, r * 0.34), c + Vector2(r * 0.58, r * 0.34), col, lw, true)
		"trees":
			var r := s * 0.36
			var crown := PackedVector2Array([c + Vector2(0.0, -r * 0.88), c + Vector2(r * 0.68, r * 0.32), c + Vector2(-r * 0.68, r * 0.32)])
			draw_colored_polygon(crown, col)
			draw_line(c + Vector2(0.0, r * 0.32), c + Vector2(0.0, r * 0.85), col, lw * 1.25, true)
		"sign":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.82, -r * 0.72), Vector2(r * 1.64, r * 0.86)), col, lw)
			draw_line(c, c + Vector2(0.0, r * 0.85), col, lw, true)
		"check":
			var r := s * 0.30
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.85, r * 0.05),
				c + Vector2(-r * 0.18, r * 0.72),
				c + Vector2(r * 0.92, -r * 0.65),
			]), col, lw * 1.25, true)
		"calendar":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c - Vector2(r * 0.82, r * 0.68), Vector2(r * 1.64, r * 1.44)), col, lw)
			draw_line(c + Vector2(-r * 0.82, -r * 0.16), c + Vector2(r * 0.82, -r * 0.16), col, lw * 0.9, true)
			draw_line(c + Vector2(-r * 0.42, -r * 0.92), c + Vector2(-r * 0.42, -r * 0.52), col, lw, true)
			draw_line(c + Vector2(r * 0.42, -r * 0.92), c + Vector2(r * 0.42, -r * 0.52), col, lw, true)
		"minus":
			var r := s * 0.28
			draw_line(c + Vector2(-r, 0.0), c + Vector2(r, 0.0), col, lw * 1.2, true)
		"plus":
			var r := s * 0.28
			draw_line(c + Vector2(-r, 0.0), c + Vector2(r, 0.0), col, lw * 1.2, true)
			draw_line(c + Vector2(0.0, -r), c + Vector2(0.0, r), col, lw * 1.2, true)
		"close":
			var r := s * 0.26
			draw_line(c + Vector2(-r, -r), c + Vector2(r, r), col, lw * 1.15, true)
			draw_line(c + Vector2(r, -r), c + Vector2(-r, r), col, lw * 1.15, true)
		"home":
			var r := s * 0.34
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.92, -r * 0.05),
				c + Vector2(0.0, -r * 0.88),
				c + Vector2(r * 0.92, -r * 0.05),
			]), col, lw, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.65, -r * 0.24),
				c + Vector2(-r * 0.65, r * 0.80),
				c + Vector2(r * 0.65, r * 0.80),
				c + Vector2(r * 0.65, -r * 0.24),
			]), col, lw, true)
		"folder":
			var w := s * 0.68
			var h := s * 0.50
			var tl := c - Vector2(w * 0.5, h * 0.45)
			var tab := PackedVector2Array([
				tl + Vector2(0.0, h * 0.22),
				tl,
				tl + Vector2(w * 0.38, 0.0),
				tl + Vector2(w * 0.48, h * 0.22),
			])
			draw_polyline(tab, col, lw, true)
			_draw_rect_outline(Rect2(tl + Vector2(0.0, h * 0.22), Vector2(w, h * 0.78)), col, lw)
		"folder_up":
			var r := s * 0.32
			draw_line(c + Vector2(0.0, r * 0.75), c + Vector2(0.0, -r * 0.65), col, lw, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.55, -r * 0.15),
				c + Vector2(0.0, -r * 0.70),
				c + Vector2(r * 0.55, -r * 0.15),
			]), col, lw, true)
		"file":
			var r := s * 0.32
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.65, -r * 0.92),
				c + Vector2(r * 0.25, -r * 0.92),
				c + Vector2(r * 0.70, -r * 0.45),
				c + Vector2(r * 0.70, r * 0.92),
				c + Vector2(-r * 0.65, r * 0.92),
				c + Vector2(-r * 0.65, -r * 0.92),
			]), col, lw, true)
			draw_line(c + Vector2(-r * 0.32, r * 0.02), c + Vector2(r * 0.36, r * 0.02), col, lw * 0.85, true)
			draw_line(c + Vector2(-r * 0.32, r * 0.42), c + Vector2(r * 0.36, r * 0.42), col, lw * 0.85, true)
		"search":
			var r := s * 0.22
			var ctr := c - Vector2(r * 0.35, r * 0.35)
			draw_arc(ctr, r, 0.0, TAU, 20, col, lw, true)
			draw_line(ctr + Vector2(r * 0.72, r * 0.72), ctr + Vector2(r * 1.65, r * 1.65), col, lw * 1.15, true)
		"trash":
			var r := s * 0.32
			draw_line(c + Vector2(-r * 0.82, -r * 0.52), c + Vector2(r * 0.82, -r * 0.52), col, lw, true)
			draw_line(c + Vector2(-r * 0.30, -r * 0.82), c + Vector2(r * 0.30, -r * 0.82), col, lw, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.58, -r * 0.52),
				c + Vector2(-r * 0.46, r * 0.85),
				c + Vector2(r * 0.46, r * 0.85),
				c + Vector2(r * 0.58, -r * 0.52),
			]), col, lw, true)
		"target":
			var r := s * 0.32
			draw_arc(c, r * 0.72, 0.0, TAU, 20, col, lw, true)
			draw_line(c + Vector2(-r * 1.05, 0.0), c + Vector2(-r * 0.40, 0.0), col, lw, true)
			draw_line(c + Vector2(r * 0.40, 0.0), c + Vector2(r * 1.05, 0.0), col, lw, true)
			draw_line(c + Vector2(0.0, -r * 1.05), c + Vector2(0.0, -r * 0.40), col, lw, true)
			draw_line(c + Vector2(0.0, r * 0.40), c + Vector2(0.0, r * 1.05), col, lw, true)
		"sort_asc":
			var r := s * 0.24
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.90, r * 0.45),
				c + Vector2(0.0, -r * 0.45),
				c + Vector2(r * 0.90, r * 0.45),
			]), col, lw * 1.1, true)
		"sort_desc":
			var r := s * 0.24
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.90, -r * 0.45),
				c + Vector2(0.0, r * 0.45),
				c + Vector2(r * 0.90, -r * 0.45),
			]), col, lw * 1.1, true)
		"eye":
			var r := s * 0.36
			draw_arc(c + Vector2(0.0, r * 0.55), r * 1.05, PI * 1.22, PI * 1.78, 12, col, lw, true)
			draw_arc(c - Vector2(0.0, r * 0.55), r * 1.05, PI * 0.22, PI * 0.78, 12, col, lw, true)
			draw_circle(c, r * 0.28, col)
		"reverse":
			var r := s * 0.34
			draw_arc(c + Vector2(r * 0.08, 0.0), r * 0.54, -PI * 0.5, PI * 0.5, 12, col, lw, true)
			draw_line(c + Vector2(-r * 0.72, -r * 0.54), c + Vector2(r * 0.08, -r * 0.54), col, lw, true)
			draw_line(c + Vector2(-r * 0.65, r * 0.54), c + Vector2(r * 0.08, r * 0.54), col, lw, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.28, -r * 0.85),
				c + Vector2(-r * 0.78, -r * 0.54),
				c + Vector2(-r * 0.28, -r * 0.23),
			]), col, lw, true)
		"orders":
			var r := s * 0.34
			for ry in [-r * 0.56, 0.0, r * 0.56]:
				draw_circle(c + Vector2(-r * 0.68, ry), lw * 0.62, col)
				draw_line(c + Vector2(-r * 0.26, ry), c + Vector2(r * 0.84, ry), col, lw, true)
		"details":
			var r := s * 0.36
			draw_arc(c, r * 0.88, 0.0, TAU, 22, col, lw, true)
			draw_circle(c + Vector2(0.0, -r * 0.36), lw * 0.62, col)
			draw_line(c + Vector2(0.0, -r * 0.04), c + Vector2(0.0, r * 0.48), col, lw * 1.15, true)
		"clone":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.82, -r * 0.82), Vector2(r * 1.12, r * 1.12)), col, lw)
			draw_polyline(PackedVector2Array([
				c + Vector2(r * 0.38, -r * 0.28),
				c + Vector2(r * 0.82, -r * 0.28),
				c + Vector2(r * 0.82, r * 0.82),
				c + Vector2(-r * 0.28, r * 0.82),
				c + Vector2(-r * 0.28, r * 0.38),
			]), col, lw, true)
		"rename":
			var r := s * 0.34
			draw_polyline(PackedVector2Array([
				c + Vector2(-r * 0.72, r * 0.72),
				c + Vector2(-r * 0.62, r * 0.22),
				c + Vector2(r * 0.36, -r * 0.76),
				c + Vector2(r * 0.76, -r * 0.36),
				c + Vector2(-r * 0.22, r * 0.62),
				c + Vector2(-r * 0.72, r * 0.72),
			]), col, lw, true)
			draw_line(c + Vector2(r * 0.14, -r * 0.54), c + Vector2(r * 0.54, -r * 0.14), col, lw * 0.85, true)
		"defsize":
			var r := s * 0.30
			_draw_rect_outline(Rect2(c - Vector2(r, r), Vector2(r * 2.0, r * 2.0)), col, lw)
		"sticky":
			var r := s * 0.30
			draw_arc(c, r, 0.0, TAU, 18, col, lw * 1.1, true)
		"sticky_on":
			var r := s * 0.30
			draw_circle(c, r, col)
		"resize_corner":
			var r := s * 0.34
			draw_line(c + Vector2(-r * 0.35, r * 0.85), c + Vector2(r * 0.85, -r * 0.35), col, lw * 0.9, true)
			draw_line(c + Vector2(r * 0.22, r * 0.85), c + Vector2(r * 0.85, r * 0.22), col, lw * 0.9, true)
		"orders_arrow":
			var r := s * 0.36
			draw_line(c + Vector2(-r * 0.82, 0.0), c + Vector2(r * 0.68, 0.0), col, lw * 1.45, true)
			draw_polyline(PackedVector2Array([
				c + Vector2(r * 0.10, -r * 0.62),
				c + Vector2(r * 0.76, 0.0),
				c + Vector2(r * 0.10, r * 0.62),
			]), col, lw * 1.45, true)
		"details_sheet":
			var r := s * 0.34
			_draw_rect_outline(Rect2(c + Vector2(-r * 0.72, -r * 0.86), Vector2(r * 1.44, r * 1.72)), col, lw)
			draw_line(c + Vector2(-r * 0.38, -r * 0.38), c + Vector2(r * 0.38, -r * 0.38), col, lw * 0.9, true)
			draw_line(c + Vector2(-r * 0.38, 0.0), c + Vector2(r * 0.38, 0.0), col, lw * 0.9, true)
			draw_line(c + Vector2(-r * 0.38, r * 0.38), c + Vector2(r * 0.18, r * 0.38), col, lw * 0.9, true)

func _draw_rect_outline(r: Rect2, col: Color, lw: float) -> void:
	var tl := r.position
	var tr := r.position + Vector2(r.size.x, 0.0)
	var br := r.position + r.size
	var bl := r.position + Vector2(0.0, r.size.y)
	draw_polyline(PackedVector2Array([tl, tr, br, bl, tl]), col, lw, true)

func _draw_logo(rect: Rect2) -> void:
	var s := minf(rect.size.x, rect.size.y)
	var c := rect.size * 0.5
	var half := s * 0.46
	var radius := s * 0.24

	# Rounded gradient-style badge using layered rounded polygons
	_draw_rounded_fill(Rect2(c - Vector2(half, half), Vector2(half * 2.0, half * 2.0)), radius, Color(0.04, 0.52, 0.84, 1.0))
	_draw_rounded_fill(Rect2(c - Vector2(half, half), Vector2(half * 2.0, half * 1.15)), radius, Color(0.14, 0.72, 0.96, 0.42))

	# Crisp stylized rail sleepers + converging perspective tracks in white
	var white := Color(0.97, 0.99, 1.0, 0.96)
	var accent := Color(0.55, 0.95, 0.82, 0.95)
	var lw := maxf(2.0, s * 0.065)

	# Horizon arch
	draw_arc(c + Vector2(0.0, s * 0.08), s * 0.28, PI, TAU, 20, accent, lw * 0.85, true)
	# Twin converging rails
	draw_line(c + Vector2(-s * 0.22, s * 0.26), c + Vector2(-s * 0.06, -s * 0.20), white, lw, true)
	draw_line(c + Vector2(s * 0.22, s * 0.26), c + Vector2(s * 0.06, -s * 0.20), white, lw, true)
	# Crossbars / ties
	draw_line(c + Vector2(-s * 0.14, s * 0.02), c + Vector2(s * 0.14, s * 0.02), white, lw * 0.85, true)
	draw_line(c + Vector2(-s * 0.21, s * 0.17), c + Vector2(s * 0.21, s * 0.17), white, lw * 0.85, true)

func _draw_rounded_fill(r: Rect2, radius: float, col: Color) -> void:
	var pts := PackedVector2Array()
	var rad := minf(radius, minf(r.size.x, r.size.y) * 0.5)
	var corners := [
		Vector2(r.position.x + r.size.x - rad, r.position.y + rad),
		Vector2(r.position.x + r.size.x - rad, r.position.y + r.size.y - rad),
		Vector2(r.position.x + rad, r.position.y + r.size.y - rad),
		Vector2(r.position.x + rad, r.position.y + rad),
	]
	var angles := [
		[-PI * 0.5, 0.0],
		[0.0, PI * 0.5],
		[PI * 0.5, PI],
		[PI, PI * 1.5],
	]
	for idx in range(4):
		var ctr: Vector2 = corners[idx]
		var a0: float = angles[idx][0]
		var a1: float = angles[idx][1]
		for step in range(6):
			var t := float(step) / 5.0
			var a := lerpf(a0, a1, t)
			pts.append(ctr + Vector2(cos(a), sin(a)) * rad)
	draw_colored_polygon(pts, col)
