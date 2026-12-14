extends CharacterBody3D

signal finished

var route: Array[Vector3] = []
var checkpoint_index := 1
var racing := false
var target_speed := 24.0
var current_speed := 0.0


func _ready() -> void:
	name = "Rival"
	collision_layer = 4
	collision_mask = 1
	_build_collision()
	_build_visual()


func prepare(points: Array[Vector3], level: int, start_position: Vector3, yaw: float) -> void:
	route = points
	checkpoint_index = 1
	target_speed = 23.0 + min(level, 8) * 0.55
	global_position = start_position
	rotation = Vector3(0.0, yaw, 0.0)
	velocity = Vector3.ZERO
	current_speed = 0.0
	racing = false
	visible = true


func _physics_process(delta: float) -> void:
	if not racing or checkpoint_index >= route.size():
		velocity = Vector3.ZERO
		return

	var target := route[checkpoint_index]
	var offset := target - global_position
	offset.y = 0.0
	if offset.length() < 4.4:
		checkpoint_index += 1
		if checkpoint_index >= route.size():
			racing = false
			current_speed = 0.0
			finished.emit()
			return
		target = route[checkpoint_index]
		offset = target - global_position
		offset.y = 0.0

	var desired_angle := atan2(-offset.normalized().x, -offset.normalized().z)
	rotation.y = lerp_angle(rotation.y, desired_angle, min(delta * 3.0, 1.0))
	var corner_factor: float = clamp(abs(angle_difference(rotation.y, desired_angle)) / 1.2, 0.0, 0.32)
	current_speed = move_toward(current_speed, target_speed * (1.0 - corner_factor), 11.0 * delta)
	var forward := -global_transform.basis.z.normalized()
	velocity = Vector3(forward.x * current_speed, -2.0, forward.z * current_speed)
	move_and_slide()
	for collision_index in range(get_slide_collision_count()):
		var collision := get_slide_collision(collision_index)
		if abs(collision.get_normal().y) < 0.45:
			current_speed *= 0.65
			break


func _build_collision() -> void:
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = Vector3(1.82, 1.02, 4.05)
	collision.shape = shape
	collision.position = Vector3(0.0, 0.41, 0.0)
	add_child(collision)


func _build_visual() -> void:
	var imported_resource = load("res://assets/models/akira_orange_drift.glb")
	if imported_resource is PackedScene:
		var imported_model := (imported_resource as PackedScene).instantiate()
		imported_model.name = "AkiraDetailedModel"
		imported_model.scale = Vector3.ONE * 2.05
		imported_model.position = Vector3(0.0, 0.56, 0.0)
		imported_model.rotation.y = PI
		add_child(imported_model)
		_add_night_lights()
		return
	var paint := _material(Color("#23c7d9"), Color("#0a7080"))
	var dark := _material(Color("#071520"), Color("#102d43"))
	var rubber := _material(Color("#07080a"), Color(0, 0, 0, 0))
	var lights := _material(Color("#f2ffff"), Color("#b9f6ff"))
	_add_box(Vector3(1.82, 0.52, 4.0), Vector3(0, 0.68, 0), paint)
	_add_box(Vector3(1.46, 0.56, 1.82), Vector3(0, 1.12, 0.15), dark)
	_add_box(Vector3(1.5, 0.12, 0.95), Vector3(0, 1.43, 0.18), paint)
	_add_box(Vector3(1.88, 0.14, 0.28), Vector3(0, 0.5, -1.98), paint)
	for x_pos in [-0.55, 0.55]:
		_add_box(Vector3(0.4, 0.17, 0.08), Vector3(x_pos, 0.76, -2.03), lights)
	for z_pos in [-1.3, 1.3]:
		for x_pos in [-0.94, 0.94]:
			var wheel := MeshInstance3D.new()
			var mesh := CylinderMesh.new()
			mesh.height = 0.34
			mesh.top_radius = 0.38
			mesh.bottom_radius = 0.38
			mesh.radial_segments = 14
			wheel.mesh = mesh
			wheel.position = Vector3(x_pos, 0.43, z_pos)
			wheel.rotation.z = PI * 0.5
			wheel.material_override = rubber
			add_child(wheel)
	_add_night_lights()


func _add_night_lights() -> void:
	var rear_material := _material(Color("#a80823"), Color("#ff173f"))
	for x_pos in [-0.50, 0.50]:
		_add_box(Vector3(0.21, 0.055, 0.055), Vector3(x_pos * 0.89, 0.68, 1.84), rear_material)
		var headlight := SpotLight3D.new()
		headlight.position = Vector3(x_pos, 0.78, -2.02)
		headlight.light_color = Color("#d8f4ff")
		headlight.light_energy = 3.6
		headlight.spot_range = 24.0
		headlight.spot_angle = 28.0
		headlight.shadow_enabled = false
		add_child(headlight)


func _add_box(size: Vector3, position_value: Vector3, material: Material) -> void:
	var instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	instance.mesh = mesh
	instance.position = position_value
	instance.material_override = material
	add_child(instance)


func _material(color: Color, emission_color: Color) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.roughness = 0.3
	material.metallic = 0.2
	if emission_color.a > 0.0:
		material.emission_enabled = true
		material.emission = emission_color
		material.emission_energy_multiplier = 1.6
	return material
