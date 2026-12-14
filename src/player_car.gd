extends CharacterBody3D

signal speed_updated(kmh: int)

var input_enabled := false
var current_speed := 0.0
var max_forward_speed := 34.0
var max_reverse_speed := 11.0
var acceleration := 16.0
var braking := 25.0
var rolling_drag := 7.0
var turn_speed := 1.9
var grip := 1.0
var displayed_gear := 0
var displayed_rpm := 900

var _wheel_pivots: Array[Node3D] = []
var _wheel_meshes: Array[MeshInstance3D] = []
var _last_safe_transform := Transform3D.IDENTITY
var _model_root: Node3D
var _camera: Camera3D
var _taillight_material: StandardMaterial3D
var _rear_glow: OmniLight3D
var engine_audio := AudioStreamPlayer.new()


func _ready() -> void:
	name = "Kitsune S13"
	collision_layer = 2
	collision_mask = 1
	_build_collision()
	_build_car_visual()
	_build_camera()
	engine_audio.stream = preload("res://assets/audio/kitsune_engine.mp3").duplicate()
	engine_audio.stream.loop = true
	engine_audio.volume_db = -24
	add_child(engine_audio)
	_last_safe_transform = global_transform


func configure_upgrades(upgrades: Dictionary) -> void:
	var engine_level := int(upgrades.get("engine", 0))
	var grip_level := int(upgrades.get("grip", 0))
	var turbo_level := int(upgrades.get("turbo", 0))
	max_forward_speed = 34.0 + engine_level * 2.8 + turbo_level * 2.2
	acceleration = 16.0 + engine_level * 2.1 + turbo_level * 1.1
	turn_speed = 1.9 + grip_level * 0.12
	grip = 1.0 + grip_level * 0.08


func reset_vehicle(new_position: Vector3, yaw: float) -> void:
	global_position = new_position
	rotation = Vector3(0.0, yaw, 0.0)
	velocity = Vector3.ZERO
	current_speed = 0.0
	_last_safe_transform = global_transform


func _physics_process(delta: float) -> void:
	if absf(position.x) > 98 or absf(position.z) > 98 or position.y < -1:
		reset_vehicle(Vector3(clampf(position.x, -94, 94), 0.1, clampf(position.z, -94, 94)), rotation.y + PI)
	var throttle := 0.0
	var steer_input := 0.0
	var handbrake := false
	if input_enabled:
		throttle = Input.get_action_strength("accelerate") - Input.get_action_strength("brake")
		steer_input = Input.get_action_strength("steer_left") - Input.get_action_strength("steer_right")
		handbrake = Input.is_action_pressed("handbrake")

	if throttle > 0.0:
		current_speed = move_toward(current_speed, max_forward_speed, acceleration * throttle * delta)
	elif throttle < 0.0:
		if current_speed > 1.0:
			current_speed = move_toward(current_speed, 0.0, braking * -throttle * delta)
		else:
			current_speed = move_toward(current_speed, -max_reverse_speed, acceleration * 0.65 * -throttle * delta)
	else:
		current_speed = move_toward(current_speed, 0.0, rolling_drag * delta)

	if handbrake:
		current_speed = move_toward(current_speed, 0.0, braking * 0.35 * delta)

	var speed_ratio: float = clamp(abs(current_speed) / 10.0, 0.0, 1.0)
	if speed_ratio > 0.03:
		var reverse_sign := 1.0 if current_speed >= 0.0 else -1.0
		var drift_bonus := 1.35 if handbrake else 1.0
		rotation.y += steer_input * turn_speed * grip * speed_ratio * reverse_sign * drift_bonus * delta

	var forward := -global_transform.basis.z.normalized()
	velocity.x = forward.x * current_speed
	velocity.z = forward.z * current_speed
	velocity.y = -2.0
	var before_move := global_transform
	move_and_slide()

	var hit_wall := false
	for collision_index in range(get_slide_collision_count()):
		var collision := get_slide_collision(collision_index)
		if abs(collision.get_normal().y) < 0.45:
			hit_wall = true
			break
	if hit_wall:
		current_speed *= 0.42
	else:
		_last_safe_transform = before_move

	_update_wheels(delta, steer_input)
	_update_camera_and_body(delta, steer_input, throttle, speed_ratio)
	_update_drivetrain_display(delta)
	_update_brake_lights(throttle < -0.05 or handbrake)
	engine_audio.pitch_scale = 0.78 + displayed_rpm / 5200.0
	engine_audio.volume_db = move_toward(engine_audio.volume_db, -12.0 if throttle > 0 else -24.0, delta * 24)
	speed_updated.emit(roundi(absf(current_speed) * 3.6))


func _build_collision() -> void:
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = Vector3(1.82, 1.05, 4.15)
	collision.shape = shape
	collision.position = Vector3(0.0, 0.425, 0.0)
	add_child(collision)


func _build_car_visual() -> void:
	var model := Node3D.new()
	model.name = "CarModel"
	add_child(model)
	_model_root = model
	var imported_resource = load("res://assets/models/kitsune_1990s_tuner.glb")
	if imported_resource is PackedScene:
		var imported_model := (imported_resource as PackedScene).instantiate()
		imported_model.name = "KitsuneDetailedModel"
		imported_model.scale = Vector3.ONE * 2.04
		imported_model.position = Vector3(0.0, 0.68, 0.0)
		imported_model.rotation.y = PI
		model.add_child(imported_model)
		_add_headlights(model)
		_add_taillights(model)
		return

	var paint := _material(Color("#d8214d"), 0.28)
	var dark_paint := _material(Color("#6d0d2c"), 0.34)
	var glass := _material(Color("#0b2035"), 0.08, Color("#163b5a"))
	var rubber := _material(Color("#08090c"), 0.92)
	var chrome := _material(Color("#b9c7d5"), 0.18)
	var headlight := _material(Color("#dff7ff"), 0.15, Color("#bdeeff"))
	var taillight := _material(Color("#ff214f"), 0.22, Color("#ff1744"))

	_add_box(model, Vector3(1.82, 0.52, 4.12), Vector3(0.0, 0.68, 0.0), paint)
	_add_box(model, Vector3(1.48, 0.54, 1.88), Vector3(0.0, 1.12, 0.18), glass)
	_add_box(model, Vector3(1.58, 0.12, 1.05), Vector3(0.0, 1.42, 0.23), dark_paint)
	_add_box(model, Vector3(1.88, 0.16, 0.3), Vector3(0.0, 0.48, -2.05), dark_paint)
	_add_box(model, Vector3(1.9, 0.16, 0.28), Vector3(0.0, 0.5, 2.04), dark_paint)
	_add_box(model, Vector3(1.42, 0.08, 0.36), Vector3(0.0, 1.12, 1.82), dark_paint)
	_add_box(model, Vector3(0.4, 0.18, 0.08), Vector3(-0.55, 0.76, -2.09), headlight)
	_add_box(model, Vector3(0.4, 0.18, 0.08), Vector3(0.55, 0.76, -2.09), headlight)
	_add_box(model, Vector3(0.42, 0.16, 0.08), Vector3(-0.55, 0.72, 2.09), taillight)
	_add_box(model, Vector3(0.42, 0.16, 0.08), Vector3(0.55, 0.72, 2.09), taillight)
	_add_box(model, Vector3(0.56, 0.13, 0.05), Vector3(0.0, 0.49, 2.2), chrome)

	for z_pos in [-1.34, 1.34]:
		for x_pos in [-0.94, 0.94]:
			var pivot := Node3D.new()
			pivot.position = Vector3(x_pos, 0.43, z_pos)
			model.add_child(pivot)
			var wheel := MeshInstance3D.new()
			var cylinder := CylinderMesh.new()
			cylinder.height = 0.34
			cylinder.top_radius = 0.39
			cylinder.bottom_radius = 0.39
			cylinder.radial_segments = 18
			wheel.mesh = cylinder
			wheel.material_override = rubber
			wheel.rotation.z = PI * 0.5
			pivot.add_child(wheel)
			_wheel_meshes.append(wheel)
			if z_pos < 0.0:
				_wheel_pivots.append(pivot)

	_add_headlights(model)
	_add_taillights(model)


func _add_headlights(model: Node3D) -> void:
	for x_pos in [-0.56, 0.56]:
		var light := SpotLight3D.new()
		light.position = Vector3(x_pos, 0.78, -2.03)
		light.light_color = Color("#d8f4ff")
		light.light_energy = 5.2
		light.spot_range = 32.0
		light.spot_angle = 30.0
		light.shadow_enabled = true
		model.add_child(light)


func _add_taillights(model: Node3D) -> void:
	_taillight_material = _material(Color("#a80823"), 0.22, Color("#ff173f"))
	for x_pos in [-0.57, 0.57]:
		for offset in [-0.09, 0.09]:
			var lens := MeshInstance3D.new()
			lens.mesh = SphereMesh.new()
			lens.scale = Vector3(0.145, 0.145, 0.16)
			lens.position = Vector3(x_pos + offset, 0.91, 1.89)
			lens.material_override = _taillight_material
			model.add_child(lens)
	_add_box(model, Vector3(0.36, 0.17, 0.025), Vector3(0, 0.67, 1.96), _material(Color.WHITE, 0.4))
	var plate := Label3D.new()
	plate.text = "19-96"
	plate.font_size = 42
	plate.pixel_size = 0.0025
	plate.modulate = Color("#10362c")
	plate.outline_size = 0
	plate.position = Vector3(0, 0.67, 1.978)
	model.add_child(plate)
	_rear_glow = OmniLight3D.new()
	_rear_glow.name = "RearLightGlow"
	_rear_glow.position = Vector3(0.0, 0.36, 2.45)
	_rear_glow.light_color = Color("#ff173f")
	_rear_glow.light_energy = 0.24
	_rear_glow.omni_range = 2.9
	_rear_glow.shadow_enabled = false
	model.add_child(_rear_glow)


func _build_camera() -> void:
	var arm := SpringArm3D.new()
	arm.name = "CameraRig"
	arm.position = Vector3(0.0, 1.83, 0.55)
	arm.rotation.x = deg_to_rad(-7.5)
	arm.spring_length = 5.2
	arm.collision_mask = 1
	arm.margin = 0.25
	add_child(arm)
	_camera = Camera3D.new()
	_camera.current = true
	_camera.fov = 66.0
	arm.add_child(_camera)


func _update_wheels(delta: float, steer_input: float) -> void:
	for pivot in _wheel_pivots:
		pivot.rotation.y = lerp(pivot.rotation.y, steer_input * 0.42, min(delta * 8.0, 1.0))
	for wheel in _wheel_meshes:
		wheel.rotate_x(current_speed * delta * 0.7)


func _update_camera_and_body(delta: float, steer_input: float, throttle: float, speed_ratio: float) -> void:
	if is_instance_valid(_camera):
		var target_fov := 66.0 + speed_ratio * 8.0
		_camera.fov = lerp(_camera.fov, target_fov, min(delta * 2.8, 1.0))
	if is_instance_valid(_model_root):
		var target_roll := -steer_input * speed_ratio * 0.055
		var target_pitch := -throttle * speed_ratio * 0.018
		_model_root.rotation.z = lerp(_model_root.rotation.z, target_roll, min(delta * 5.0, 1.0))
		_model_root.rotation.x = lerp(_model_root.rotation.x, target_pitch, min(delta * 4.0, 1.0))


func _update_drivetrain_display(delta: float) -> void:
	if current_speed < -0.4:
		displayed_gear = -1
		displayed_rpm = int(lerp(float(displayed_rpm), 2200.0 + abs(current_speed) * 220.0, min(delta * 8.0, 1.0)))
		return
	if current_speed < 0.45:
		displayed_gear = 0
		displayed_rpm = int(lerp(float(displayed_rpm), 900.0, min(delta * 6.0, 1.0)))
		return
	var kmh := current_speed * 3.6
	var shift_points := [0.0, 31.0, 61.0, 94.0, 126.0, 165.0]
	displayed_gear = clamp(int(floor(kmh / 31.5)) + 1, 1, 5)
	var gear_start: float = shift_points[displayed_gear - 1]
	var gear_end: float = shift_points[displayed_gear]
	var gear_progress: float = clamp((kmh - gear_start) / (gear_end - gear_start), 0.0, 1.0)
	var target_rpm := 1850.0 + gear_progress * 5900.0
	displayed_rpm = int(lerp(float(displayed_rpm), target_rpm, min(delta * 9.0, 1.0)))


func _update_brake_lights(braking_now: bool) -> void:
	if is_instance_valid(_taillight_material):
		_taillight_material.emission_energy_multiplier = 5.5 if braking_now else 2.0
	if is_instance_valid(_rear_glow):
		_rear_glow.light_energy = 0.74 if braking_now else 0.065


func _add_box(parent: Node, size: Vector3, position_value: Vector3, material: Material) -> MeshInstance3D:
	var instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	instance.mesh = mesh
	instance.position = position_value
	instance.material_override = material
	parent.add_child(instance)
	return instance


func _material(color: Color, roughness_value: float, emission_color := Color(0, 0, 0, 0)) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.roughness = roughness_value
	material.metallic = 0.18 if roughness_value < 0.4 else 0.0
	if emission_color.a > 0.0:
		material.emission_enabled = true
		material.emission = emission_color
		material.emission_energy_multiplier = 2.4
	return material
