extends Control

var game


func _ready() -> void:
	queue_redraw()


func _process(_delta: float) -> void:
	queue_redraw()


func _draw() -> void:
	if game == null:
		return
	draw_style_box(_background_style(), Rect2(Vector2.ZERO, size))
	var inner := Rect2(Vector2(10, 10), size - Vector2(20, 20))
	draw_rect(inner, Color("#07101de8"), true)

	for road_position in game.ROAD_POSITIONS:
		var vertical_a := _world_to_map(Vector3(road_position, 0, -100), inner)
		var vertical_b := _world_to_map(Vector3(road_position, 0, 100), inner)
		draw_line(vertical_a, vertical_b, Color("#3d4960"), 6.0)
		var horizontal_a := _world_to_map(Vector3(-100, 0, road_position), inner)
		var horizontal_b := _world_to_map(Vector3(100, 0, road_position), inner)
		draw_line(horizontal_a, horizontal_b, Color("#3d4960"), 6.0)

	for location in game.locations:
		var location_point := _world_to_map(location["position"], inner)
		draw_circle(location_point, 5.0, location["color"])
		draw_circle(location_point, 7.5, Color(location["color"], 0.34), false, 1.5)

	if is_instance_valid(game.rival) and game.rival.visible:
		draw_circle(_world_to_map(game.rival.global_position, inner), 4.5, Color("#ff9a3e"))

	if is_instance_valid(game.player):
		var player_point := _world_to_map(game.player.global_position, inner)
		var forward: Vector3 = -game.player.global_transform.basis.z.normalized()
		var direction := Vector2(forward.x, forward.z).normalized()
		var side := Vector2(-direction.y, direction.x)
		var triangle := PackedVector2Array([
			player_point + direction * 8.0,
			player_point - direction * 5.0 + side * 4.5,
			player_point - direction * 5.0 - side * 4.5,
		])
		draw_colored_polygon(triangle, Color("#ffffff"))
		draw_polyline(PackedVector2Array([triangle[0], triangle[1], triangle[2], triangle[0]]), Color("#ff3e91"), 1.5)

	if bool(game.race.get("active", false)) and game.checkpoint_marker.visible:
		draw_circle(_world_to_map(game.checkpoint_marker.global_position, inner), 7.0, Color("#ff3e91"), false, 2.0)


func _world_to_map(world_position: Vector3, inner: Rect2) -> Vector2:
	var normalized := Vector2(
		clamp((world_position.x + 105.0) / 210.0, 0.0, 1.0),
		clamp((world_position.z + 105.0) / 210.0, 0.0, 1.0)
	)
	return inner.position + normalized * inner.size


func _background_style() -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = Color("#101425ed")
	style.border_color = Color("#364567")
	style.set_border_width_all(1)
	style.set_corner_radius_all(13)
	return style
