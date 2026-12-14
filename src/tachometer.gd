extends Control

var rpm := 900


func _draw() -> void:
	var center := Vector2(92, 92)
	var ivory := Color("#efeed8")
	var red := Color("#ff493e")
	draw_circle(center, 89, Color("#06080bea"))
	draw_arc(center, 86, 0, TAU, 96, Color("#848587"), 2, true)
	draw_arc(center, 78, deg_to_rad(345), deg_to_rad(405), 40, red, 4, true)
	for i in range(46):
		var axis := Vector2.from_angle(deg_to_rad(135 + i * 6))
		var major := i % 5 == 0
		var tint := red if i >= 35 else ivory
		draw_line(center + axis * (64 if major else 71), center + axis * 76, tint, 2 if major else 1, true)
		if major:
			draw_string(ThemeDB.fallback_font, center + axis * 54 + Vector2(-5, 5), str(i / 5), HORIZONTAL_ALIGNMENT_LEFT, -1, 15, tint)
	draw_string(ThemeDB.fallback_font, Vector2(42, 145), "RPM × 1000", HORIZONTAL_ALIGNMENT_CENTER, 100, 11, ivory)
	var needle := Vector2.from_angle(deg_to_rad(135 + clampi(rpm, 0, 9000) * 0.03))
	draw_line(center - needle * 14, center + needle * 70, red, 3, true)
	draw_circle(center, 8, Color("#49494c"))
	draw_circle(center, 5, Color("#141419"))
