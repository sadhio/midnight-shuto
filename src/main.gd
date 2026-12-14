extends Node3D

const PlayerCarScript = preload("res://src/player_car.gd")
const RivalCarScript = preload("res://src/rival_car.gd")
const MinimapScript = preload("res://src/minimap.gd")
const ConvenienceStoreScene = preload("res://assets/buildings/japanese_convenience_store.glb")
const CityBuildingScene = preload("res://assets/buildings/japanese_city_building.glb")
const SAVE_PATH := "user://midnight_shoto_save.json"

const ROAD_POSITIONS := [-80.0, -40.0, 0.0, 40.0, 80.0]
const BLOCK_CENTERS := [-60.0, -20.0, 20.0, 60.0]

var player
var rival
var started := false
var test_mode := "--test-mode" in OS.get_cmdline_user_args()
var state: Dictionary = {}
var locations: Array[Dictionary] = []
var traffic: Array[Dictionary] = []
const SIGNAL_X := [-80, 0, 40]
const SIGNAL_Z := [-40, 0, 40]
var signal_time := 0.0
var asphalt: ShaderMaterial
var lenses: Array[StandardMaterial3D] = []
var nearby_location: Dictionary = {}
var race: Dictionary = {"active": false}
var job: Dictionary = {}

var race_route: Array[Vector3] = [
	Vector3(-80, 0.08, 40),
	Vector3(-80, 0.08, -40),
	Vector3(0, 0.08, -40),
	Vector3(80, 0.08, -40),
	Vector3(80, 0.08, 40),
	Vector3(40, 0.08, 40),
	Vector3(40, 0.08, 80),
	Vector3(-40, 0.08, 80),
	Vector3(-40, 0.08, 40),
	Vector3(-80, 0.08, 40),
]

var hud_level: Label
var hud_cash: Label
var hud_speed: Label
var hud_drivetrain: Label
var tachometer := preload("res://src/tachometer.gd").new()
var analog := ColorRect.new()
var touring_panels: Array[Control] = []
var hud_objective: Label
var prompt_label: Label
var countdown_label: Label
var toast_label: Label
var intro_overlay: Control
var modal_overlay: Control
var modal_title: Label
var modal_body: Label
var modal_buttons: VBoxContainer
var job_overlay: PanelContainer
var job_title: Label
var job_instruction: Label
var job_progress: ProgressBar
var job_target: ColorRect
var checkpoint_marker: Node3D
var rain_particles: GPUParticles3D
var toast_time := 0.0


func _ready() -> void:
	seed(1996)
	_register_inputs()
	_load_state()
	_build_environment()
	_build_world()
	_spawn_player()
	_build_rain()
	var film := CanvasLayer.new()
	film.layer = 2
	add_child(film)
	film.add_child(analog)
	analog.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	analog.mouse_filter = Control.MOUSE_FILTER_IGNORE
	analog.material = ShaderMaterial.new()
	analog.material.shader = preload("res://src/analog.gdshader")
	_build_ui()
	_show_intro()


func _process(delta: float) -> void:
	_process_traffic(delta)
	if is_instance_valid(rain_particles) and is_instance_valid(player):
		rain_particles.global_position = Vector3(player.global_position.x, 19.0, player.global_position.z)
	if toast_time > 0.0:
		toast_time -= delta
		if toast_time <= 0.0:
			toast_label.hide()
	if not started:
		return
	if Input.is_action_just_pressed("film"):
		analog.visible = not analog.visible
	if Input.is_action_just_pressed("tour"):
		for panel in touring_panels:
			panel.visible = not panel.visible
	if Input.is_action_just_pressed("toggle_rain") and job.is_empty() and not modal_overlay.visible:
		rain_particles.emitting = not rain_particles.emitting
		asphalt.set_shader_parameter("raining", rain_particles.emitting)
		_show_toast("Lluvia activada" if rain_particles.emitting else "Lluvia desactivada")
	_update_hud()
	_update_nearby_location()
	_update_race(delta)
	_update_job(delta)


func _input(event: InputEvent) -> void:
	if job.is_empty():
		return
	if job.get("type", "") == "gas":
		if event.is_action_pressed("handbrake") and not event.is_echo():
			job["filling"] = true
		if event.is_action_released("handbrake") and bool(job.get("filling", false)):
			job["filling"] = false
			_resolve_gas_round()
	elif job.get("type", "") == "mechanic" and event is InputEventKey and event.pressed and not event.echo:
		var pressed_name := _physical_key_name(event.physical_keycode)
		if pressed_name in ["W", "A", "S", "D"]:
			_resolve_mechanic_step(pressed_name == str(job["sequence"][job["step"]]))


func _register_inputs() -> void:
	_add_key_action("accelerate", [KEY_W, KEY_UP])
	_add_key_action("brake", [KEY_S, KEY_DOWN])
	_add_key_action("steer_left", [KEY_A, KEY_LEFT])
	_add_key_action("steer_right", [KEY_D, KEY_RIGHT])
	_add_key_action("handbrake", [KEY_SPACE])
	_add_key_action("interact", [KEY_E])
	_add_key_action("toggle_rain", [KEY_R])
	_add_key_action("film", [KEY_F])
	_add_key_action("tour", [KEY_H])
	_add_joypad_motion_action("accelerate", JOY_AXIS_TRIGGER_RIGHT, 1.0)
	_add_joypad_motion_action("brake", JOY_AXIS_TRIGGER_LEFT, 1.0)
	_add_joypad_motion_action("steer_left", JOY_AXIS_LEFT_X, -1.0)
	_add_joypad_motion_action("steer_right", JOY_AXIS_LEFT_X, 1.0)
	_add_joypad_button_action("handbrake", JOY_BUTTON_A)
	_add_joypad_button_action("interact", JOY_BUTTON_X)
	_add_joypad_button_action("toggle_rain", JOY_BUTTON_Y)


func _add_key_action(action_name: String, keys: Array) -> void:
	if not InputMap.has_action(action_name):
		InputMap.add_action(action_name)
	for keycode in keys:
		var key_event := InputEventKey.new()
		key_event.physical_keycode = keycode
		InputMap.action_add_event(action_name, key_event)


func _add_joypad_motion_action(action_name: String, axis: JoyAxis, axis_value: float) -> void:
	var motion_event := InputEventJoypadMotion.new()
	motion_event.axis = axis
	motion_event.axis_value = axis_value
	InputMap.action_add_event(action_name, motion_event)


func _add_joypad_button_action(action_name: String, button: JoyButton) -> void:
	var button_event := InputEventJoypadButton.new()
	button_event.button_index = button
	InputMap.action_add_event(action_name, button_event)


func _build_environment() -> void:
	var world_environment := WorldEnvironment.new()
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = Color("#030510")
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color("#545e68")
	environment.ambient_light_energy = 1.0
	environment.reflected_light_source = Environment.REFLECTION_SOURCE_BG
	environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	environment.glow_enabled = true
	environment.glow_intensity = 0.78
	environment.glow_bloom = 0.12
	environment.ssr_enabled = true
	environment.ssr_max_steps = 96
	environment.ssr_fade_in = 0.08
	environment.ssr_fade_out = 1.6
	environment.ssao_enabled = true
	environment.ssao_radius = 2.4
	environment.ssao_intensity = 2.15
	environment.ssil_enabled = true
	environment.ssil_radius = 4.0
	environment.ssil_intensity = 1.35
	environment.sdfgi_enabled = true
	environment.sdfgi_use_occlusion = true
	environment.sdfgi_read_sky_light = true
	environment.fog_enabled = true
	environment.fog_light_color = Color("#10172c")
	environment.fog_light_energy = 0.55
	environment.fog_density = 0.003
	environment.volumetric_fog_enabled = true
	environment.volumetric_fog_density = 0.008
	environment.volumetric_fog_albedo = Color("#506080")
	environment.volumetric_fog_emission = Color("#09101e")
	environment.volumetric_fog_emission_energy = 0.35
	environment.adjustment_enabled = true
	environment.adjustment_brightness = 1.12
	environment.adjustment_contrast = 1.08
	environment.adjustment_saturation = 0.92
	world_environment.environment = environment
	add_child(world_environment)

	var moon := DirectionalLight3D.new()
	moon.name = "Moonlight"
	moon.rotation_degrees = Vector3(-54, -32, 0)
	moon.light_color = Color("#bbd3e1")
	moon.light_energy = 0.78
	moon.shadow_enabled = true
	moon.directional_shadow_max_distance = 120.0
	add_child(moon)


func _build_world() -> void:
	var world := Node3D.new()
	world.name = "ShotoDistrict"
	add_child(world)
	_create_static_box(world, Vector3(210, 1, 210), Vector3(0, -0.53, 0), Color("#08131b"), true)

	var road_material := _asphalt_material()
	asphalt = road_material
	var sidewalk_material := _concrete_material(Color("#555564"))
	var line_material := _material(Color("#e6ac47"), 0.47)
	for road_z in ROAD_POSITIONS:
		_add_box_mesh(world, Vector3(202, 0.08, 10), Vector3(0, 0.03, road_z), road_material)
		_add_box_mesh(world, Vector3(202, 0.09, 1.1), Vector3(0, 0.02, road_z - 5.55), sidewalk_material)
		_add_box_mesh(world, Vector3(202, 0.09, 1.1), Vector3(0, 0.02, road_z + 5.55), sidewalk_material)
		for road_x in range(-96, 97, 12):
			_add_box_mesh(world, Vector3(5.8, 0.025, 0.16), Vector3(road_x, 0.085, road_z), line_material)
	for road_x in ROAD_POSITIONS:
		_add_box_mesh(world, Vector3(10, 0.085, 202), Vector3(road_x, 0.035, 0), road_material)
		_add_box_mesh(world, Vector3(1.1, 0.09, 202), Vector3(road_x - 5.55, 0.025, 0), sidewalk_material)
		_add_box_mesh(world, Vector3(1.1, 0.09, 202), Vector3(road_x + 5.55, 0.025, 0), sidewalk_material)
		for road_z in range(-96, 97, 12):
			_add_box_mesh(world, Vector3(0.16, 0.025, 5.8), Vector3(road_x, 0.09, road_z), line_material)

	_build_city_blocks(world)
	_build_night_market(world)
	_build_street_lights(world)
	_build_crosswalks(world)
	_build_street_details(world)
	_build_skyline(world)
	_build_underpass(world)
	_build_crossing_signals(world)
	_build_locations(world)
	_build_traffic(world)
	_build_checkpoint_marker(world)


func _build_city_blocks(world: Node3D) -> void:
	var building_colors := [
		Color("#1b2435"), Color("#25243a"), Color("#192c36"),
		Color("#30243a"), Color("#202b31"), Color("#29283b")
	]
	var neon_colors := [Color("#ff2e88"), Color("#00d7ff"), Color("#7dffcf"), Color("#ffb000")]
	var sign_texts := ["ラーメン", "カラオケ", "喫茶 ホシ", "中古車", "ゲーム", "居酒屋", "タイヤ", "24時間"]
	var block_index := 0
	for center_x in BLOCK_CENTERS:
		for center_z in BLOCK_CENTERS:
			if center_x == 20.0 and center_z == -20.0:
				_add_detailed_building(
					world,
					ConvenienceStoreScene,
					"MidorimartDetailedBuilding",
					Vector3(center_x, 9.85, center_z),
					10.2,
					0.0,
					Vector3(19.6, 19.5, 19.5)
				)
				block_index += 1
				continue
			if center_x == -20.0 and center_z == -20.0:
				_add_detailed_building(
					world,
					CityBuildingScene,
					"KandaDetailedBuilding",
					Vector3(center_x, 10.95, center_z - 4.8),
					11.5,
					PI,
					Vector3(10.4, 21.4, 7.3)
				)
				block_index += 1
				continue
			var height := randf_range(8.0, 26.0)
			var width := randf_range(22.0, 27.0)
			var depth := randf_range(22.0, 27.0)
			var color: Color = building_colors[randi() % building_colors.size()]
			var building_material := _concrete_material(color.lightened(0.28))
			var body := _create_static_box(
				world,
				Vector3(width, height, depth),
				Vector3(center_x, height * 0.5 + 0.08, center_z),
				color,
				true,
				building_material
			)
			var roof_material := _material(color.lightened(0.08), 0.8)
			_add_box_mesh(body, Vector3(width * 0.82, 0.32, depth * 0.82), Vector3(0, height * 0.5 + 0.18, 0), roof_material)
			_build_windows(body, width, height, depth)
			var neon: Color = neon_colors[randi() % neon_colors.size()]
			var sign_material := _material(neon.darkened(0.18), 0.25, neon)
			_add_box_mesh(
				body,
				Vector3(randf_range(4.0, 8.0), randf_range(1.0, 2.1), 0.16),
				Vector3(0, randf_range(-height * 0.25, height * 0.18), -depth * 0.5 - 0.1),
				sign_material
			)
			var wall_sign := Label3D.new()
			wall_sign.text = sign_texts[block_index % sign_texts.size()]
			wall_sign.position = Vector3(0, randf_range(-height * 0.18, height * 0.22), -depth * 0.5 - 0.21)
			wall_sign.rotation.y = PI
			wall_sign.font_size = 64
			wall_sign.pixel_size = 0.018
			wall_sign.outline_size = 9
			wall_sign.modulate = neon
			wall_sign.outline_modulate = Color("#090b14")
			body.add_child(wall_sign)
			block_index += 1


func _add_detailed_building(
	world: Node3D,
	scene: PackedScene,
	building_name: String,
	position: Vector3,
	uniform_scale: float,
	yaw: float,
	collision_size: Vector3
) -> void:
	var lot := Node3D.new()
	lot.name = building_name
	lot.position = position
	world.add_child(lot)

	var model := scene.instantiate() as Node3D
	model.name = "ArchitectureModel"
	model.scale = Vector3.ONE * uniform_scale
	model.rotation.y = yaw
	lot.add_child(model)

	var collision_body := StaticBody3D.new()
	collision_body.name = "BuildingCollision"
	lot.add_child(collision_body)
	var collision_shape := CollisionShape3D.new()
	var box_shape := BoxShape3D.new()
	box_shape.size = collision_size
	collision_shape.shape = box_shape
	collision_body.add_child(collision_shape)

	var foundation_material := _concrete_material(Color("#4a4b50"))
	_add_box_mesh(
		world,
		Vector3(max(collision_size.x + 4.0, 15.0), 0.18, max(collision_size.z + 4.0, 15.0)),
		Vector3(position.x, 0.07, position.z),
		foundation_material
	)


func _build_windows(building: Node3D, width: float, height: float, depth: float) -> void:
	var lit_material := _material(Color("#8ac7d9"), 0.3, Color("#4b9db8"))
	var warm_material := _material(Color("#e9a548"), 0.35, Color("#d77d2b"))
	var floors := int(clamp(floor(height / 3.2), 2.0, 7.0))
	for floor_index in range(floors):
		var window_y := -height * 0.5 + 2.2 + floor_index * 3.0
		for x_index in range(-2, 3):
			if randf() < 0.7:
				var material := warm_material if randf() < 0.27 else lit_material
				_add_box_mesh(
					building,
					Vector3(1.4, 0.62, 0.08),
					Vector3(x_index * min(width / 6.0, 3.5), window_y, -depth * 0.5 - 0.06),
					material
				)
		for z_index in range(-2, 3):
			if randf() < 0.62:
				var side_material := warm_material if randf() < 0.25 else lit_material
				_add_box_mesh(
					building,
					Vector3(0.08, 0.62, 1.4),
					Vector3(width * 0.5 + 0.06, window_y, z_index * min(depth / 6.0, 3.5)),
					side_material
				)
				_add_box_mesh(
					building,
					Vector3(0.08, 0.62, 1.4),
					Vector3(-width * 0.5 - 0.06, window_y, z_index * min(depth / 6.0, 3.5)),
					side_material
				)


func _build_night_market(world: Node3D) -> void:
	var font := SystemFont.new()
	font.font_names = PackedStringArray(["Yu Gothic", "MS Gothic", "Noto Sans CJK JP"])
	font.font_weight = 700
	var shops := ["中華そば", "喫茶 星", "レコード", "焼き鳥", "カラオケ", "古本", "居酒屋", "ゲーム"]
	var colors := ["#ff5036", "#26c9bc", "#fe4590", "#ff962e", "#687bff", "#ffbd64", "#db343c", "#28baff"]
	var trim := _material(Color("#211d29"), 0.36)
	var pane := _material(Color("#593826"), 0.22, Color("#ffb974"))
	pane.emission_energy_multiplier = 0.36
	var cool := _material(Color("#223646"), 0.18, Color("#81c6ca"))
	cool.emission_energy_multiplier = 0.27
	var lantern := _material(Color("#bf2114"), 0.44, Color("#ff4821"))
	var cloth := _material(Color("#212344"), 0.87)
	var index := 0
	# Each row faces the street along its local +Z axis.
	for row in [Vector3(-9, 0, -20), Vector3(10, 0, -20), Vector3(-90, 0, 20), Vector3(-90, 0, -20), Vector3(-20, 0, -10)]:
		var frontage := StaticBody3D.new()
		frontage.position = row
		frontage.rotation.y = 0.0 if row.z == -10 else signf(-row.x) * PI / 2
		world.add_child(frontage)
		var collider := CollisionShape3D.new()
		var shape := BoxShape3D.new()
		shape.size = Vector3(18 if row.z == -10 else 24, 4, 4)
		collider.shape = shape
		if row.z == -10:
			collider.position.x = -3
		collider.position.y = 2
		frontage.add_child(collider)
		for x in [-9, -3, 3, 9]:
			if row.z == -10 and x == 9:
				continue
			var shop := Node3D.new()
			shop.position.x = x
			frontage.add_child(shop)
			var tint := Color(colors[index % colors.size()])
			var neon := _material(tint.darkened(0.5), 0.32, tint)
			neon.emission_energy_multiplier = 0.46
			_add_box_mesh(shop, Vector3(5.98, 4, 4), Vector3(0, 2, 0), trim)
			var diner := index % 3 == 0
			_add_box_mesh(shop, Vector3(5.4, 2.25, 0.08), Vector3(0, 1.55, 2), pane if diner or index % 2 else cool)
			for mullion in range(-4, 5, 1 if diner else 2):
				_add_box_mesh(shop, Vector3(0.07, 2.35, 0.1), Vector3(mullion * 0.6, 1.55, 2.06), trim)
			_add_box_mesh(shop, Vector3(5.6, 0.09, 0.1), Vector3(0, 2.22, 2.09), trim)
			_add_box_mesh(shop, Vector3(1.13, 2.15, 0.12), Vector3(-0.6, 1.1, 2.11), trim)
			_add_box_mesh(shop, Vector3(0.93, 1.65, 0.05), Vector3(-0.6, 1.21, 2.19), cool if diner else pane)
			if diner:
				for flap in range(5):
					_add_box_mesh(shop, Vector3(0.39, 0.71, 0.05), Vector3(-1.44 + flap * 0.42, 2.05, 2.34), cloth)
				for side in [-1, 1]:
					_add_cylinder_mesh(shop, 0.19, 0.88, Vector3(side * 2.25, 2.34, 2.45), trim)
					_add_cylinder_mesh(shop, 0.24, 0.69, Vector3(side * 2.25, 2.34, 2.45), lantern)
			else:
				for shelf in [0.79, 1.39]:
					_add_box_mesh(shop, Vector3(2.45, 0.07, 0.2), Vector3(1.33, shelf, 2.12), trim)
					for item in range(7):
						var h := 0.18 + 0.08 * ((index + item) % 4)
						_add_box_mesh(shop, Vector3(0.23, h, 0.11), Vector3(0.31 + item * 0.33, shelf + h / 2, 2.15), cloth if item % 3 else neon)
			_add_box_mesh(shop, Vector3(5.6, 0.12, 0.8), Vector3(0, 2.8, 2.3), trim)
			_add_box_mesh(shop, Vector3(5.62, 0.88, 0.18), Vector3(0, 3.35, 2.1), neon)
			var title: String = shops[index % shops.size()]
			_shop_text(shop, font, title, Vector3(0, 3.35, 2.22), 0)
			if index % 2 == 0:
				_add_box_mesh(shop, Vector3(0.22, 4.2, 1.12), Vector3(-2.55, 5.76, 2.51), neon)
				for side in [-1, 1]:
					_shop_text(shop, font, "\n".join(title.split("")), Vector3(-2.55 + side * 0.13, 5.76, 2.51), side * PI / 2)
			var spill := OmniLight3D.new()
			spill.position = Vector3(0, 2.95, 3.2)
			spill.light_color = tint
			spill.light_energy = 2.6
			spill.omni_range = 10
			shop.add_child(spill)
			index += 1


func _shop_text(shop: Node3D, font: Font, title: String, pos: Vector3, yaw: float) -> void:
	var label := Label3D.new()
	label.font = font
	label.text = title
	label.font_size = 84
	label.pixel_size = 0.007
	label.outline_size = 6
	label.position = pos
	label.rotation.y = yaw
	shop.add_child(label)


func _build_street_lights(world: Node3D) -> void:
	var pole_material := _material(Color("#30384a"), 0.4)
	var lamp_material := _material(Color("#e9f5ff"), 0.2, Color("#c9edff"))
	for x in ROAD_POSITIONS:
		for z in ROAD_POSITIONS:
			if (int(abs(x + z)) / 40) % 2 == 0:
				_add_box_mesh(world, Vector3(0.13, 4.0, 0.13), Vector3(x + 5.0, 2.0, z + 5.0), pole_material)
				_add_box_mesh(world, Vector3(0.5, 0.18, 0.5), Vector3(x + 5.0, 4.02, z + 5.0), lamp_material)
				var street_light := OmniLight3D.new()
				street_light.position = Vector3(x + 5.0, 3.85, z + 5.0)
				street_light.light_color = Color("#d8eaff") if int((x - z) / 40.0) % 2 == 0 else Color("#ffd6a1")
				street_light.light_energy = 4.4
				street_light.omni_range = 15.5
				street_light.omni_attenuation = 1.15
				street_light.shadow_enabled = false
				world.add_child(street_light)


func _build_crosswalks(world: Node3D) -> void:
	var paint := _material(Color("#cfd2d2"), 0.56)
	var central_roads := [-40.0, 0.0, 40.0]
	for x in central_roads:
		for z in central_roads:
			var along_z := (int((x + z) / 40.0) & 1) == 0
			for stripe in range(-4, 5):
				if along_z:
					_add_box_mesh(world, Vector3(0.55, 0.022, 7.8), Vector3(x + stripe * 0.9, 0.104, z), paint)
				else:
					_add_box_mesh(world, Vector3(7.8, 0.022, 0.55), Vector3(x, 0.104, z + stripe * 0.9), paint)


func _build_street_details(world: Node3D) -> void:
	var pole_material := _material(Color("#262b32"), 0.58)
	var wire_material := _material(Color("#07090d"), 0.8)
	for road_z in [-74.0, -34.0, 6.0, 46.0, 86.0]:
		for pole_x in [-90, -60, -20, 20, 60, 90]:
			_add_cylinder_mesh(world, 0.12, 7.2, Vector3(pole_x, 3.6, road_z), pole_material)
			_add_box_mesh(world, Vector3(3.2, 0.11, 0.11), Vector3(pole_x, 6.6, road_z), pole_material)
		for wire_y in [6.3, 6.55, 6.8]:
			_add_box_mesh(world, Vector3(180, 0.025, 0.025), Vector3(0, wire_y, road_z), wire_material)

	var vending_positions := [
		Vector3(-46, 0, -20), Vector3(-6, 0, -60), Vector3(34, 0, -20),
		Vector3(74, 0, 20), Vector3(46, 0, 60), Vector3(6, 0, 20),
		Vector3(-34, 0, 60), Vector3(-74, 0, 20)
	]
	var vending_colors := [Color("#b91f42"), Color("#1860a5"), Color("#e8e8df")]
	for index in range(vending_positions.size()):
		var vending := Node3D.new()
		vending.position = vending_positions[index]
		world.add_child(vending)
		var body_color: Color = vending_colors[index % vending_colors.size()]
		_add_box_mesh(vending, Vector3(1.05, 2.0, 0.72), Vector3(0, 1.0, 0), _material(body_color, 0.32))
		_add_box_mesh(vending, Vector3(0.82, 1.22, 0.04), Vector3(0, 1.25, -0.38), _material(Color("#bde7f4"), 0.18, Color("#8cdaf2")))
		_add_box_mesh(vending, Vector3(0.3, 0.2, 0.05), Vector3(0.24, 0.43, -0.4), _material(Color("#1a2430"), 0.55))

	var road_signs := [
		[Vector3(-4.9, 0, -40), "止まれ"], [Vector3(35.1, 0, 0), "P  24h"],
		[Vector3(-44.9, 0, 40), "環状線"], [Vector3(75.1, 0, 80), "湾岸 →"]
	]
	for sign_data in road_signs:
		var sign_root := Node3D.new()
		sign_root.position = sign_data[0]
		world.add_child(sign_root)
		_add_cylinder_mesh(sign_root, 0.08, 2.8, Vector3(0, 1.4, 0), pole_material)
		var sign_label := Label3D.new()
		sign_label.text = sign_data[1]
		sign_label.position = Vector3(0, 2.8, 0)
		sign_label.font_size = 48
		sign_label.pixel_size = 0.015
		sign_label.outline_size = 7
		sign_label.modulate = Color("#e7f4ff")
		sign_label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		sign_root.add_child(sign_label)


func _build_underpass(world: Node3D) -> void:
	var concrete := _concrete_material(Color("#898780"))
	var steel := _material(Color("#363938"), 0.42)
	var amber := _material(Color("#d9a448"), 0.49)
	var strip := _material(Color.WHITE, 0.28, Color("#fff2cc"))
	var tile := _concrete_material(Color("#908b7f"))
	# Leave the intersections open and keep supports outside both lanes.
	for z in [-60, -20, 20, 60]:
		_add_box_mesh(world, Vector3(12.8, 0.8, 40), Vector3(80, 6.5, z), concrete)
		for side in [-1, 1]:
			var x: float = 80 + side * 5.48
			_create_static_box(world, Vector3(0.56, 6.1, 27), Vector3(x, 3.05, z), Color.WHITE, true, tile)
			for y in [0.4, 1.5, 3.8]:
				_add_box_mesh(world, Vector3(0.1, 0.16, 27), Vector3(x - side * 0.3, y, z), amber if y == 1.5 else steel)
			for dz in range(-12, 13, 4):
				_add_box_mesh(world, Vector3(0.12, 6, 0.09), Vector3(x - side * 0.29, 3.1, z + dz), steel)
			_add_box_mesh(world, Vector3(0.28, 0.34, 40), Vector3(80 + side * 3.5, 5.95, z), steel)
			for dz in [-15, -5, 5, 15]:
				_add_box_mesh(world, Vector3(0.22, 0.09, 3.4), Vector3(80 + side * 3.5, 5.74, z + dz), strip)
		for dz in [-15, -5, 5, 15]:
			var lamp := SpotLight3D.new()
			lamp.position = Vector3(80, 5.8, z + dz)
			lamp.rotation.x = -PI / 2
			lamp.light_color = Color("#f8e3ac") if dz > 0 else Color("#dbfff1")
			lamp.spot_range = 10
			lamp.spot_angle = 63
			lamp.light_energy = 3.1
			world.add_child(lamp)


func _build_skyline(world: Node3D) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = 1996
	var facade := ShaderMaterial.new()
	facade.shader = preload("res://src/towers.gdshader")
	var beacon := _material(Color.RED, 0.4, Color.RED)
	for side in range(4):
		var row := Node3D.new()
		row.rotation.y = side * PI / 2
		world.add_child(row)
		for i in range(-6, 7):
			var h := rng.randf_range(21, 83)
			var center := Vector3(i * 21, h / 2, -rng.randf_range(127, 163))
			_add_box_mesh(row, Vector3(rng.randf_range(13, 21), h, 18), center, facade)
			if h > 48:
				_add_box_mesh(row, Vector3(0.55, 0.55, 0.55), center + Vector3(0, h / 2, 0), beacon)
	var probe := ReflectionProbe.new()
	probe.size = Vector3(74, 22, 74)
	probe.position = Vector3(0, 5, 0)
	probe.origin_offset.y = -3
	probe.box_projection = true
	probe.intensity = 0.65
	world.add_child(probe)


func _build_crossing_signals(world: Node3D) -> void:
	var metal := _material(Color("#555968"), 0.35)
	var casing := _material(Color("#191e26"), 0.45)
	for axis in range(2):
		for color in [Color("#00ffc8"), Color("#ffb11c"), Color("#ff2420")]:
			lenses.append(_material(Color("#11171b"), 0.24, color))
	var sign := _material(Color("#134cab"), 0.45, Color("#092762"))
	for x in SIGNAL_X:
		for z in SIGNAL_Z:
			var pole := Node3D.new()
			pole.position = Vector3(x - 5.55, 0, z - 5.55)
			world.add_child(pole)
			_add_cylinder_mesh(pole, 0.094, 6.45, Vector3(0, 3.22, 0), metal)
			_add_box_mesh(pole, Vector3(5.4, 0.11, 0.11), Vector3(2.65, 5.55, 0), metal)
			_add_box_mesh(pole, Vector3(1.52, 0.55, 0.34), Vector3(4.45, 5.22, 0), casing)
			for i in range(3):
				var lens := _add_cylinder_mesh(pole, 0.175, 0.1, Vector3(3.99 + i * 0.46, 5.22, 0.18), lenses[i])
				lens.rotation.x = PI / 2
				lens.name = "Lens%d" % i
			for turn in range(1, 4):
				var opposite := pole.duplicate() as Node3D
				opposite.rotation.y = turn * PI / 2
				opposite.position = Vector3(x, 0, z) + opposite.basis * Vector3(-5.55, 0, -5.55)
				if turn % 2 == 1:
					for i in range(3):
						opposite.get_node("Lens%d" % i).material_override = lenses[i + 3]
				world.add_child(opposite)
			_add_box_mesh(pole, Vector3(2.96, 1.12, 0.09), Vector3(1.91, 5.25, 0.15), sign)
			var label := Label3D.new()
			label.position = Vector3(1.91, 5.25, 0.21)
			label.text = "↑  渋谷駅\nShibuya Sta." if z == 0 else "←  松濤\nShoto"
			label.font_size = 70
			label.pixel_size = 0.005
			label.outline_size = 0
			pole.add_child(label)


func _build_rain() -> void:
	rain_particles = GPUParticles3D.new()
	rain_particles.name = "NightRain"
	rain_particles.amount = 4500
	rain_particles.local_coords = true
	rain_particles.lifetime = 1.8
	rain_particles.preprocess = 1.8
	rain_particles.randomness = 0.35
	rain_particles.visibility_aabb = AABB(Vector3(-55, -30, -55), Vector3(110, 60, 110))
	var process_material := ParticleProcessMaterial.new()
	process_material.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_BOX
	process_material.emission_box_extents = Vector3(19, 1, 19)
	process_material.direction = Vector3(0.08, -1.0, 0.02)
	process_material.spread = 4.0
	process_material.initial_velocity_min = 18.0
	process_material.initial_velocity_max = 25.0
	process_material.gravity = Vector3(1.6, -8.0, 0.4)
	rain_particles.process_material = process_material
	var drop := QuadMesh.new()
	drop.size = Vector2(0.021, 0.31)
	var drop_material := ShaderMaterial.new()
	drop_material.shader = preload("res://src/rain.gdshader")
	drop.material = drop_material
	rain_particles.draw_pass_1 = drop
	add_child(rain_particles)


func _build_locations(world: Node3D) -> void:
	locations = [
		{"id": "garage", "name": "TALLER HOSHI", "position": Vector3(-40, 0.1, 0), "color": Color("#00d7ff")},
		{"id": "gas", "name": "GASOLINERA", "position": Vector3(40, 0.1, -40), "color": Color("#7dffcf")},
		{"id": "mechanic", "name": "TRABAJO MECÁNICO", "position": Vector3(0, 0.1, 40), "color": Color("#ffb000")},
		{"id": "race", "name": "CARRERA CALLEJERA", "position": Vector3(-80, 0.1, 40), "color": Color("#ff2e88")},
	]
	for location in locations:
		var marker := Node3D.new()
		marker.name = "Activity_" + location["id"]
		marker.position = location["position"]
		world.add_child(marker)
		var disc := MeshInstance3D.new()
		var cylinder := CylinderMesh.new()
		cylinder.top_radius = 2.5
		cylinder.bottom_radius = 2.5
		cylinder.height = 0.12
		cylinder.radial_segments = 32
		disc.mesh = cylinder
		disc.material_override = _material(location["color"].darkened(0.32), 0.25, location["color"])
		marker.add_child(disc)
		var label := Label3D.new()
		label.text = location["name"]
		label.position = Vector3(0, 2.4, 0)
		label.font_size = 34
		label.outline_size = 8
		label.modulate = location["color"]
		label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		label.no_depth_test = true
		marker.add_child(label)
		var light := OmniLight3D.new()
		light.position.y = 1.2
		light.light_color = location["color"]
		light.light_energy = 2.2
		light.omni_range = 7.5
		light.shadow_enabled = false
		marker.add_child(light)


func _build_traffic(world: Node3D) -> void:
	var colors := [Color("#e9e7df"), Color("#4460aa"), Color("#9b2e45"), Color("#d4a928"), Color("#46515b")]
	for index in range(12):
		var car := _create_traffic_car(colors[index % colors.size()])
		world.add_child(car)
		var horizontal := index % 2 == 0
		var direction := 1.0 if index % 4 < 2 else -1.0
		if horizontal:
			var road_z: float = ROAD_POSITIONS[(index * 2) % ROAD_POSITIONS.size()]
			car.position = Vector3(randf_range(-95, 95), 0.05, road_z - 2.4 * direction)
			car.rotation.y = -PI * 0.5 if direction > 0 else PI * 0.5
		else:
			var road_x: float = ROAD_POSITIONS[(index * 3) % ROAD_POSITIONS.size()]
			car.position = Vector3(road_x + 2.4 * direction, 0.05, randf_range(-95, 95))
			car.rotation.y = PI if direction > 0 else 0.0
		traffic.append({
			"node": car,
			"velocity": 0.0,
			"controlled": (road_lane(car, horizontal) in (SIGNAL_Z if horizontal else SIGNAL_X)),
			"horizontal": horizontal,
			"direction": direction,
			"speed": randf_range(5.0, 8.5),
		})


func road_lane(car: Node3D, horizontal: bool) -> int:
	return roundi((car.position.z if horizontal else car.position.x) / 40.0) * 40


func _create_traffic_car(color: Color) -> Node3D:
	var car := Node3D.new()
	var paint := _material(color, 0.4)
	var glass := _material(Color("#0b1825"), 0.16, Color("#102b3c"))
	_add_box_mesh(car, Vector3(1.6, 0.5, 3.4), Vector3(0, 0.55, 0), paint)
	_add_box_mesh(car, Vector3(1.35, 0.48, 1.55), Vector3(0, 0.98, 0.1), glass)
	_add_box_mesh(car, Vector3(1.39, 0.07, 1.58), Vector3(0, 1.24, 0.1), paint)
	var tire := _material(Color("#11111a"), 0.8)
	var tail := _material(Color.RED, 0.3, Color.RED)
	car.set_meta("tail", tail)
	var beam := SpotLight3D.new()
	beam.position = Vector3(0, 0.68, -1.78)
	beam.rotation.x = -0.12
	beam.light_color = Color("#fff2d6")
	beam.light_energy = 2.7
	beam.spot_angle = 35
	beam.spot_range = 13
	car.add_child(beam)
	for side in [-1, 1]:
		for axle in [-1, 1]:
			var wheel := _add_cylinder_mesh(car, 0.32, 0.2, Vector3(side * 0.75, 0.32, axle * 1.1), tire)
			wheel.rotation.z = PI / 2
		_add_box_mesh(car, Vector3(0.37, 0.13, 0.05), Vector3(side * 0.55, 0.64, 1.71), tail)
		_add_box_mesh(car, Vector3(0.37, 0.13, 0.05), Vector3(side * 0.55, 0.64, -1.71), _material(Color.WHITE, 0.3, Color("#ffefd1")))
	if color == Color("#d4a928"):
		_add_box_mesh(car, Vector3(0.56, 0.2, 0.27), Vector3(0, 1.37, 0), _material(Color.WHITE, 0.3, Color("#ffd059")))
	return car


func _phase(horizontal: bool) -> int:
	var t := fmod(signal_time + (12.0 if horizontal else 0.0), 24.0)
	return 0 if t < 7.5 else (1 if t < 9.0 else 2)


func _process_traffic(delta: float) -> void:
	signal_time = fmod(signal_time + delta, 24.0)
	for i in lenses.size():
		lenses[i].emission_energy_multiplier = 3.5 if i % 3 == _phase(i >= 3) else 0.01
	for entry in traffic:
		var node: Node3D = entry["node"]
		var horizontal: bool = entry.horizontal
		var gap := 100.0
		if entry.controlled and _phase(horizontal) != 0:
			var pos := node.position.x if horizontal else node.position.z
			for crossing in (SIGNAL_X if horizontal else SIGNAL_Z):
				var distance: float = (crossing - pos) * entry.direction - 7.8
				if distance >= 0:
					gap = minf(gap, distance)
		for other in traffic:
			if other.node == node or horizontal != other.horizontal:
				continue
			var offset := node.to_local(other.node.global_position)
			if absf(offset.x) < 1.8 and offset.z < 0:
				gap = minf(gap, maxf(0, -offset.z - 5))
		var target := minf(entry.speed, sqrt(7.0 * gap))
		entry.velocity = move_toward(entry.velocity, target, delta * (3.6 if target < entry.velocity else 2.2))
		node.get_meta("tail").emission_energy_multiplier = 4.0 if target < entry.speed else 0.85
		var amount: float = minf(gap, entry.velocity * delta) * entry.direction
		if entry["horizontal"]:
			node.position.x += amount
			if node.position.x > 104: node.position.x = -104
			if node.position.x < -104: node.position.x = 104
		else:
			node.position.z += amount
			if node.position.z > 104: node.position.z = -104
			if node.position.z < -104: node.position.z = 104


func _build_checkpoint_marker(world: Node3D) -> void:
	checkpoint_marker = Node3D.new()
	checkpoint_marker.visible = false
	world.add_child(checkpoint_marker)
	var disc := MeshInstance3D.new()
	var cylinder := CylinderMesh.new()
	cylinder.top_radius = 3.2
	cylinder.bottom_radius = 3.2
	cylinder.height = 0.13
	cylinder.radial_segments = 32
	disc.mesh = cylinder
	disc.material_override = _material(Color("#5f102f"), 0.2, Color("#ff2e88"))
	checkpoint_marker.add_child(disc)
	var label := Label3D.new()
	label.text = "CHECKPOINT"
	label.position.y = 2.2
	label.font_size = 30
	label.outline_size = 7
	label.modulate = Color("#ff63a7")
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.no_depth_test = true
	checkpoint_marker.add_child(label)


func _spawn_player() -> void:
	player = PlayerCarScript.new()
	add_child(player)
	player.reset_vehicle(Vector3(-2.35, 0.1, 13), 0.0)
	player.configure_upgrades(state)
	player.speed_updated.connect(_on_speed_updated)
	rival = RivalCarScript.new()
	add_child(rival)
	rival.visible = false
	rival.finished.connect(_on_rival_finished)


func _build_ui() -> void:
	var layer := CanvasLayer.new()
	layer.layer = 10
	add_child(layer)

	var hud_panel := PanelContainer.new()
	hud_panel.position = Vector2(24, 22)
	hud_panel.size = Vector2(265, 96)
	hud_panel.add_theme_stylebox_override("panel", _panel_style(Color("#101425e6"), Color("#2b385e"), 14))
	layer.add_child(hud_panel)
	var hud_box := VBoxContainer.new()
	hud_box.add_theme_constant_override("separation", 4)
	hud_panel.add_child(hud_box)
	var brand := _label("SHŌTŌ   /   東京  1996", 16, Color("#f1e9d5"))
	hud_box.add_child(brand)
	hud_level = _label("NIVEL 1", 17, Color("#d7e3ff"))
	hud_box.add_child(hud_level)
	hud_cash = _label("¥12000", 16, Color("#d6dfcc"))
	hud_box.add_child(hud_cash)

	hud_speed = _label("000 km/h", 38, Color("#f4f7ff"))
	hud_speed.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	hud_speed.set_anchors_preset(Control.PRESET_BOTTOM_RIGHT)
	hud_speed.position = Vector2(-300, -90)
	hud_speed.size = Vector2(270, 60)
	layer.add_child(hud_speed)
	hud_drivetrain = _label("N  •  0900 RPM", 16, Color("#8cead8"))
	hud_drivetrain.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	hud_drivetrain.set_anchors_preset(Control.PRESET_BOTTOM_RIGHT)
	hud_drivetrain.position = Vector2(-300, -53)
	hud_drivetrain.size = Vector2(270, 34)
	layer.add_child(hud_drivetrain)

	var objective_panel := PanelContainer.new()
	objective_panel.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	objective_panel.position = Vector2(-374, 22)
	objective_panel.size = Vector2(350, 100)
	objective_panel.add_theme_stylebox_override("panel", _panel_style(Color("#101425dc"), Color("#4b315d"), 13))
	layer.add_child(objective_panel)
	hud_objective = _label("OBJETIVO\nBusca una carrera callejera", 16, Color("#f4d7ed"))
	hud_objective.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	objective_panel.add_child(hud_objective)

	var minimap = MinimapScript.new()
	minimap.game = self
	minimap.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	minimap.position = Vector2(-244, 136)
	minimap.size = Vector2(220, 220)
	minimap.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(minimap)
	tachometer.set_anchors_preset(Control.PRESET_BOTTOM_RIGHT)
	tachometer.position = Vector2(-210, -278)
	tachometer.size = Vector2(184, 184)
	tachometer.mouse_filter = Control.MOUSE_FILTER_IGNORE
	layer.add_child(tachometer)
	touring_panels = [hud_panel, objective_panel, minimap, hud_speed, hud_drivetrain, tachometer]

	prompt_label = _label("", 20, Color("#ffffff"))
	prompt_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	prompt_label.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	prompt_label.position = Vector2(-320, -92)
	prompt_label.size = Vector2(640, 44)
	prompt_label.add_theme_color_override("font_shadow_color", Color("#000000"))
	prompt_label.add_theme_constant_override("shadow_offset_x", 2)
	prompt_label.add_theme_constant_override("shadow_offset_y", 2)
	layer.add_child(prompt_label)

	countdown_label = _label("", 74, Color("#ff3e91"))
	countdown_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	countdown_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	countdown_label.set_anchors_preset(Control.PRESET_CENTER)
	countdown_label.position = Vector2(-220, -100)
	countdown_label.size = Vector2(440, 200)
	countdown_label.hide()
	layer.add_child(countdown_label)

	toast_label = _label("", 18, Color("#071017"))
	toast_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	toast_label.set_anchors_preset(Control.PRESET_CENTER_TOP)
	toast_label.position = Vector2(-260, 34)
	toast_label.size = Vector2(520, 42)
	toast_label.add_theme_stylebox_override("normal", _panel_style(Color("#7dffcfe8"), Color("#d7fff0"), 10))
	toast_label.hide()
	layer.add_child(toast_label)

	_build_intro(layer)
	_build_modal(layer)
	_build_job_ui(layer)


func _build_intro(layer: CanvasLayer) -> void:
	intro_overlay = ColorRect.new()
	intro_overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	intro_overlay.color = Color("#02040bdc")
	intro_overlay.mouse_filter = Control.MOUSE_FILTER_STOP
	layer.add_child(intro_overlay)
	var card := PanelContainer.new()
	card.set_anchors_preset(Control.PRESET_CENTER)
	card.position = Vector2(-350, -270)
	card.size = Vector2(700, 540)
	card.add_theme_stylebox_override("panel", _panel_style(Color("#111527f2"), Color("#ff3e91"), 20))
	intro_overlay.add_child(card)
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation", 14)
	card.add_child(box)
	var title := _label("MIDNIGHT SHŌTŌ", 46, Color("#ff3e91"))
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	box.add_child(title)
	var subtitle := _label("TOKIO, 1996  •  RPG DE CONDUCCIÓN 3D", 18, Color("#7dffcf"))
	subtitle.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	box.add_child(subtitle)
	var intro := _label(
		"Empiezas con un Kitsune S13 y ¥12000. Recorre el distrito, trabaja, mejora el auto y apuesta contra corredores callejeros para subir de nivel.\n\nCONTROLES\nWASD / flechas — conducir\nEspacio — freno de mano\nE — interactuar con lugares\nR — activar o desactivar lluvia\n\nEsta es la primera versión jugable: el arte y los sistemas seguirán evolucionando a medida que crezca el juego.",
		17,
		Color("#dfe7ff")
	)
	intro.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	intro.custom_minimum_size = Vector2(0, 300)
	box.add_child(intro)
	var start_button := _button("ENTRAR AL DISTRITO", Color("#ff3e91"))
	start_button.pressed.connect(_start_game)
	box.add_child(start_button)


func _build_modal(layer: CanvasLayer) -> void:
	modal_overlay = ColorRect.new()
	modal_overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	modal_overlay.color = Color("#01030ac4")
	modal_overlay.mouse_filter = Control.MOUSE_FILTER_STOP
	modal_overlay.hide()
	layer.add_child(modal_overlay)
	var card := PanelContainer.new()
	card.set_anchors_preset(Control.PRESET_CENTER)
	card.position = Vector2(-330, -245)
	card.size = Vector2(660, 490)
	card.add_theme_stylebox_override("panel", _panel_style(Color("#101526fa"), Color("#315071"), 18))
	modal_overlay.add_child(card)
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation", 12)
	card.add_child(box)
	modal_title = _label("", 30, Color("#7dffcf"))
	box.add_child(modal_title)
	modal_body = _label("", 17, Color("#dfe7ff"))
	modal_body.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	modal_body.custom_minimum_size = Vector2(0, 190)
	box.add_child(modal_body)
	modal_buttons = VBoxContainer.new()
	modal_buttons.add_theme_constant_override("separation", 8)
	box.add_child(modal_buttons)


func _build_job_ui(layer: CanvasLayer) -> void:
	job_overlay = PanelContainer.new()
	job_overlay.set_anchors_preset(Control.PRESET_CENTER)
	job_overlay.position = Vector2(-330, -175)
	job_overlay.size = Vector2(660, 350)
	job_overlay.add_theme_stylebox_override("panel", _panel_style(Color("#101526fa"), Color("#ffb000"), 18))
	job_overlay.hide()
	layer.add_child(job_overlay)
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation", 18)
	job_overlay.add_child(box)
	job_title = _label("", 29, Color("#ffbf38"))
	job_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	box.add_child(job_title)
	job_instruction = _label("", 18, Color("#e8edff"))
	job_instruction.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	job_instruction.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	job_instruction.custom_minimum_size = Vector2(0, 78)
	box.add_child(job_instruction)
	job_progress = ProgressBar.new()
	job_progress.min_value = 0
	job_progress.max_value = 100
	job_progress.show_percentage = false
	job_progress.custom_minimum_size = Vector2(0, 54)
	job_progress.add_theme_stylebox_override("background", _panel_style(Color("#252b3d"), Color("#39435f"), 8))
	job_progress.add_theme_stylebox_override("fill", _panel_style(Color("#ff3e91"), Color("#ff91be"), 8))
	box.add_child(job_progress)
	job_target = ColorRect.new()
	job_target.color = Color("#7dffcfaa")
	job_target.mouse_filter = Control.MOUSE_FILTER_IGNORE
	job_progress.add_child(job_target)
	var cancel_button := _button("ABANDONAR TURNO", Color("#39435f"))
	cancel_button.pressed.connect(_cancel_job)
	box.add_child(cancel_button)


func _show_intro() -> void:
	intro_overlay.show()
	player.input_enabled = false


func _start_game() -> void:
	player.engine_audio.play()
	intro_overlay.hide()
	started = true
	player.input_enabled = true
	_show_toast("El distrito está abierto. Busca los letreros de neón.")


func _update_hud() -> void:
	var threshold := _xp_threshold(int(state["level"]))
	hud_level.text = "NIVEL %d  •  XP %d/%d" % [int(state["level"]), int(state["xp"]), threshold]
	hud_cash.text = "¥%d  •  VICTORIAS %d" % [int(state["cash"]), int(state["wins"])]
	if bool(race.get("active", false)):
		hud_objective.text = "CARRERA ACTIVA\nCheckpoint %d/%d  •  Apuesta ¥%d" % [int(race.get("player_cp", 1)), race_route.size() - 1, int(race.get("bet", 0))]
	elif int(state["wins"]) == 0:
		hud_objective.text = "OBJETIVO\nVe al punto rosa y gana tu primera carrera"
	else:
		hud_objective.text = "VIDA NOCTURNA\nTrabaja, tunea el auto y vuelve a competir"


func _on_speed_updated(kmh: int) -> void:
	if tachometer.rpm != player.displayed_rpm:
		tachometer.rpm = player.displayed_rpm
		tachometer.queue_redraw()
	if is_instance_valid(hud_speed):
		hud_speed.text = "%03d km/h" % kmh
	if is_instance_valid(hud_drivetrain):
		var gear_text := "R" if player.displayed_gear < 0 else ("N" if player.displayed_gear == 0 else str(player.displayed_gear))
		hud_drivetrain.text = "%s  •  %04d RPM" % [gear_text, player.displayed_rpm]


func _update_nearby_location() -> void:
	nearby_location = {}
	prompt_label.text = ""
	if modal_overlay.visible or job_overlay.visible or bool(race.get("active", false)):
		return
	var nearest_distance := 999.0
	for location in locations:
		var distance: float = player.global_position.distance_to(location["position"])
		if distance < 6.2 and distance < nearest_distance:
			nearby_location = location
			nearest_distance = distance
	if not nearby_location.is_empty():
		prompt_label.text = "[ E ]  %s" % nearby_location["name"]
		if Input.is_action_just_pressed("interact"):
			_open_location(nearby_location["id"])


func _open_location(location_id: String) -> void:
	match location_id:
		"garage": _open_garage()
		"gas": _open_gas_station()
		"mechanic": _open_mechanic()
		"race": _open_race_challenge()


func _open_garage() -> void:
	var engine_level := int(state["engine"])
	var grip_level := int(state["grip"])
	var turbo_level := int(state["turbo"])
	var actions: Array[Dictionary] = []
	for upgrade_data in [
		["engine", "Motor", engine_level],
		["grip", "Neumáticos", grip_level],
		["turbo", "Turbo", turbo_level],
	]:
		var upgrade_id: String = upgrade_data[0]
		var display_name: String = upgrade_data[1]
		var level: int = upgrade_data[2]
		if level < 3:
			var cost := 3500 * (level + 1)
			actions.append({
				"label": "%s NIVEL %d  —  ¥%d" % [display_name.to_upper(), level + 1, cost],
				"call": _buy_upgrade.bind(upgrade_id),
				"disabled": int(state["cash"]) < cost,
			})
	var description := "KITSUNE S13\n\nMotor: %d/3   Neumáticos: %d/3   Turbo: %d/3\n\nCada mejora aumenta de forma permanente la aceleración, la velocidad máxima o el control. Tu progreso se guarda automáticamente." % [engine_level, grip_level, turbo_level]
	_open_panel("TALLER HOSHI", description, actions)


func _buy_upgrade(upgrade_id: String) -> void:
	var current_level := int(state[upgrade_id])
	if current_level >= 3:
		return
	var cost := 3500 * (current_level + 1)
	if int(state["cash"]) < cost:
		_show_toast("No tienes suficiente dinero.")
		return
	state["cash"] = int(state["cash"]) - cost
	state[upgrade_id] = current_level + 1
	player.configure_upgrades(state)
	_save_state()
	_show_toast("Mejora instalada en el Kitsune.")
	_open_garage()


func _open_gas_station() -> void:
	_open_panel(
		"TURNO EN LA GASOLINERA",
		"Atiende a tres clientes. Mantén ESPACIO para cargar combustible y suelta dentro de la zona verde. Cuanto más preciso seas, mayor será la paga.\n\nPago estimado: ¥1200–¥4200  •  XP: 240",
		[{"label": "COMENZAR TURNO", "call": _start_gas_job}]
	)


func _open_mechanic() -> void:
	_open_panel(
		"AYUDANTE DE MECÁNICO",
		"Completa una secuencia rápida de diagnóstico usando W, A, S y D. Tendrás poco tiempo para cada paso.\n\nPago estimado: ¥1500–¥3750  •  XP: 280",
		[{"label": "COMENZAR REPARACIÓN", "call": _start_mechanic_job}]
	)


func _open_race_challenge() -> void:
	var rival_name := "AKIRA"
	var actions: Array[Dictionary] = []
	for bet in [1000, 3000, 5000]:
		actions.append({
			"label": "APOSTAR ¥%d" % bet,
			"call": _start_race.bind(bet),
			"disabled": int(state["cash"]) < bet,
		})
	_open_panel(
		"DESAFÍO DE %s" % rival_name,
		"Una vuelta por el circuito urbano. Ambos corredores ponen la misma cantidad; el ganador se lleva el pozo completo.\n\nVictoria: 650 XP  •  Derrota: 180 XP\nTu rival mejora a medida que subes de nivel.",
		actions
	)


func _open_panel(title: String, body: String, actions: Array[Dictionary]) -> void:
	player.input_enabled = false
	modal_title.text = title
	modal_body.text = body
	for child in modal_buttons.get_children():
		child.free()
	for action in actions:
		var button := _button(action["label"], Color("#24506a"))
		button.disabled = bool(action.get("disabled", false))
		button.pressed.connect(action["call"])
		modal_buttons.add_child(button)
	var close_button := _button("VOLVER", Color("#33394c"))
	close_button.pressed.connect(_close_panel)
	modal_buttons.add_child(close_button)
	modal_overlay.show()


func _close_panel() -> void:
	modal_overlay.hide()
	if started and job.is_empty() and not bool(race.get("active", false)):
		player.input_enabled = true


func _start_race(bet: int) -> void:
	if int(state["cash"]) < bet:
		return
	state["cash"] = int(state["cash"]) - bet
	_save_state()
	modal_overlay.hide()
	var yaw := _yaw_toward(race_route[0], race_route[1])
	player.reset_vehicle(race_route[0] + Vector3(1.35, 0.02, 0), yaw)
	player.input_enabled = false
	rival.prepare(race_route, int(state["level"]), race_route[0] + Vector3(-1.35, 0.02, 0), yaw)
	rival.visible = true
	rival.racing = false
	race = {
		"active": true,
		"started": false,
		"countdown": 3.0,
		"go_flash": 0.0,
		"player_cp": 1,
		"bet": bet,
	}
	$ShotoDistrict/Activity_race.hide()
	checkpoint_marker.position = race_route[1]
	checkpoint_marker.visible = true
	countdown_label.show()
	countdown_label.text = "3"


func _update_race(delta: float) -> void:
	if not bool(race.get("active", false)):
		return
	if not bool(race.get("started", false)):
		race["countdown"] = float(race["countdown"]) - delta
		if float(race["countdown"]) > 0.0:
			countdown_label.text = str(int(ceil(float(race["countdown"]))))
		else:
			race["started"] = true
			race["go_flash"] = 0.75
			countdown_label.text = "¡YA!"
			player.input_enabled = true
			rival.racing = true
		return
	if float(race.get("go_flash", 0.0)) > 0.0:
		race["go_flash"] = float(race["go_flash"]) - delta
		if float(race["go_flash"]) <= 0.0:
			countdown_label.hide()

	var checkpoint_index := int(race["player_cp"])
	if checkpoint_index < race_route.size():
		var flat_player: Vector3 = player.global_position
		flat_player.y = race_route[checkpoint_index].y
		if flat_player.distance_to(race_route[checkpoint_index]) < 5.0:
			checkpoint_index += 1
			race["player_cp"] = checkpoint_index
			if checkpoint_index >= race_route.size():
				_finish_race(true)
			else:
				checkpoint_marker.position = race_route[checkpoint_index]


func _on_rival_finished() -> void:
	if bool(race.get("active", false)) and bool(race.get("started", false)):
		_finish_race(false)


func _finish_race(won: bool) -> void:
	if not bool(race.get("active", false)):
		return
	var bet := int(race["bet"])
	$ShotoDistrict/Activity_race.show()
	race["active"] = false
	player.input_enabled = false
	rival.racing = false
	rival.visible = false
	checkpoint_marker.visible = false
	countdown_label.hide()
	if won:
		state["cash"] = int(state["cash"]) + bet * 2
		state["wins"] = int(state["wins"]) + 1
		_add_xp(650)
		_open_panel(
			"VICTORIA",
			"Cruzaste la meta primero. Recuperas tu apuesta y ganas la de Akira.\n\nPremio total: ¥%d  •  XP: 650" % (bet * 2),
			[]
		)
	else:
		_add_xp(180)
		_open_panel(
			"DERROTA",
			"Akira llegó primero y se queda con el pozo. Mejora el auto, gana dinero trabajando y vuelve a intentarlo.\n\nXP de participación: 180",
			[]
		)
	_save_state()


func _start_gas_job() -> void:
	modal_overlay.hide()
	player.input_enabled = false
	job = {"type": "gas", "round": 0, "score": 0, "value": 0.0, "target": 70.0, "filling": false}
	job_overlay.show()
	job_title.text = "TURNO DE NOCHE  •  CLIENTE 1/3"
	job_target.show()
	_next_gas_round()


func _next_gas_round() -> void:
	job["value"] = 0.0
	job["filling"] = false
	job["target"] = randf_range(56.0, 86.0)
	job_progress.value = 0
	var left_anchor := (float(job["target"]) - 5.0) / 100.0
	var right_anchor := (float(job["target"]) + 5.0) / 100.0
	job_target.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	job_target.anchor_left = left_anchor
	job_target.anchor_right = right_anchor
	job_target.offset_left = 0
	job_target.offset_right = 0
	job_instruction.text = "Mantén ESPACIO para cargar. Suelta dentro de la franja verde."


func _resolve_gas_round() -> void:
	if job.is_empty() or job.get("type", "") != "gas":
		return
	var accuracy: float = abs(float(job["value"]) - float(job["target"]))
	var points := int(clamp(100.0 - accuracy * 12.0, 0.0, 100.0))
	job["score"] = int(job["score"]) + points
	job["round"] = int(job["round"]) + 1
	_show_toast("Servicio: %d/100" % points)
	if int(job["round"]) >= 3:
		_finish_job()
	else:
		job_title.text = "TURNO DE NOCHE  •  CLIENTE %d/3" % (int(job["round"]) + 1)
		_next_gas_round()


func _start_mechanic_job() -> void:
	modal_overlay.hide()
	player.input_enabled = false
	var sequence := []
	var possible := ["W", "A", "S", "D"]
	for index in range(6):
		sequence.append(possible[randi() % possible.size()])
	job = {"type": "mechanic", "step": 0, "success": 0, "time": 1.8, "sequence": sequence}
	job_overlay.show()
	job_target.hide()
	_show_mechanic_step()


func _show_mechanic_step() -> void:
	if int(job["step"]) >= job["sequence"].size():
		_finish_job()
		return
	job_title.text = "DIAGNÓSTICO  •  PASO %d/6" % (int(job["step"]) + 1)
	job_instruction.text = "Presiona  [ %s ]" % str(job["sequence"][job["step"]])
	job["time"] = 1.8
	job_progress.value = 100


func _resolve_mechanic_step(success: bool) -> void:
	if success:
		job["success"] = int(job["success"]) + 1
		_show_toast("Diagnóstico correcto")
	else:
		_show_toast("Herramienta equivocada")
	job["step"] = int(job["step"]) + 1
	_show_mechanic_step()


func _update_job(delta: float) -> void:
	if job.is_empty():
		return
	if job.get("type", "") == "gas":
		if bool(job.get("filling", false)):
			job["value"] = min(100.0, float(job["value"]) + delta * 34.0)
			job_progress.value = float(job["value"])
			if float(job["value"]) >= 100.0:
				job["filling"] = false
				_resolve_gas_round()
	elif job.get("type", "") == "mechanic":
		job["time"] = float(job["time"]) - delta
		job_progress.value = clamp(float(job["time"]) / 1.8 * 100.0, 0.0, 100.0)
		if float(job["time"]) <= 0.0:
			_show_toast("Se acabó el tiempo")
			job["step"] = int(job["step"]) + 1
			_show_mechanic_step()


func _finish_job() -> void:
	var title := "TURNO COMPLETADO"
	var reward := 0
	var xp := 0
	var result := ""
	if job.get("type", "") == "gas":
		reward = 1200 + int(job["score"]) * 10
		xp = 240
		result = "Precisión total: %d/300" % int(job["score"])
	else:
		reward = 1500 + int(job["success"]) * 375
		xp = 280
		result = "Diagnósticos correctos: %d/6" % int(job["success"])
	state["cash"] = int(state["cash"]) + reward
	_add_xp(xp)
	job = {}
	job_overlay.hide()
	_save_state()
	_open_panel(title, "%s\n\nPaga: ¥%d  •  XP: %d" % [result, reward, xp], [])


func _cancel_job() -> void:
	job = {}
	job_overlay.hide()
	player.input_enabled = true
	_show_toast("Turno abandonado; no recibiste paga.")


func _add_xp(amount: int) -> void:
	state["xp"] = int(state["xp"]) + amount
	var leveled_up := false
	while int(state["xp"]) >= _xp_threshold(int(state["level"])):
		state["xp"] = int(state["xp"]) - _xp_threshold(int(state["level"]))
		state["level"] = int(state["level"]) + 1
		leveled_up = true
	if leveled_up:
		_show_toast("¡Subiste al nivel %d!" % int(state["level"]))


func _xp_threshold(level: int) -> int:
	return 850 + (level - 1) * 350


func _load_state() -> void:
	state = {
		"cash": 12000,
		"xp": 0,
		"level": 1,
		"wins": 0,
		"engine": 0,
		"grip": 0,
		"turbo": 0,
	}
	if test_mode:
		return
	if not FileAccess.file_exists(SAVE_PATH):
		return
	var file := FileAccess.open(SAVE_PATH, FileAccess.READ)
	var parsed = JSON.parse_string(file.get_as_text())
	if parsed is Dictionary:
		for key in state.keys():
			if parsed.has(key):
				state[key] = int(parsed[key])


func _save_state() -> void:
	if test_mode:
		return
	var file := FileAccess.open(SAVE_PATH, FileAccess.WRITE)
	if file:
		file.store_string(JSON.stringify(state))


func _show_toast(message: String) -> void:
	if not is_instance_valid(toast_label):
		return
	toast_label.text = message
	toast_label.show()
	toast_time = 2.6


func _physical_key_name(keycode: Key) -> String:
	match keycode:
		KEY_W: return "W"
		KEY_A: return "A"
		KEY_S: return "S"
		KEY_D: return "D"
	return ""


func _yaw_toward(from: Vector3, to: Vector3) -> float:
	var direction := (to - from).normalized()
	return atan2(-direction.x, -direction.z)


func _create_static_box(parent: Node, size: Vector3, position_value: Vector3, color: Color, with_collision: bool, custom_material: Material = null) -> StaticBody3D:
	var body := StaticBody3D.new()
	body.position = position_value
	body.collision_layer = 1
	body.collision_mask = 0
	parent.add_child(body)
	var surface_material := custom_material if custom_material != null else _material(color, 0.82)
	_add_box_mesh(body, size, Vector3.ZERO, surface_material)
	if with_collision:
		var collision := CollisionShape3D.new()
		var shape := BoxShape3D.new()
		shape.size = size
		collision.shape = shape
		body.add_child(collision)
	return body


func _add_box_mesh(parent: Node, size: Vector3, position_value: Vector3, material: Material) -> MeshInstance3D:
	var instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	instance.mesh = mesh
	instance.position = position_value
	instance.material_override = material
	parent.add_child(instance)
	return instance


func _add_cylinder_mesh(parent: Node, radius: float, height: float, position_value: Vector3, material: Material) -> MeshInstance3D:
	var instance := MeshInstance3D.new()
	var mesh := CylinderMesh.new()
	mesh.top_radius = radius
	mesh.bottom_radius = radius
	mesh.height = height
	mesh.radial_segments = 12
	instance.mesh = mesh
	instance.position = position_value
	instance.material_override = material
	parent.add_child(instance)
	return instance


func _material(color: Color, roughness_value: float, emission_color := Color(0, 0, 0, 0)) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.roughness = roughness_value
	material.metallic = 0.08 if roughness_value < 0.6 else 0.0
	if color.a < 1.0:
		material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	if emission_color.a > 0.0:
		material.emission_enabled = true
		material.emission = emission_color
		material.emission_energy_multiplier = 2.1
	return material


func _asphalt_material() -> ShaderMaterial:
	var road := ShaderMaterial.new()
	road.shader = preload("res://src/wet_road.gdshader")
	road.set_shader_parameter("surface_color", preload("res://assets/textures/asphalt026c/Asphalt026C_1K-JPG_Color.jpg"))
	road.set_shader_parameter("grain", preload("res://assets/textures/asphalt026c/Asphalt026C_1K-JPG_NormalGL.jpg"))
	road.set_shader_parameter("rough_map", preload("res://assets/textures/asphalt026c/Asphalt026C_1K-JPG_Roughness.jpg"))
	return road


func _concrete_material(tint: Color) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = tint
	material.albedo_texture = load("res://assets/textures/concrete046/Concrete046_1K-JPG_Color.jpg")
	material.normal_enabled = true
	material.normal_scale = 0.58
	material.normal_texture = load("res://assets/textures/concrete046/Concrete046_1K-JPG_NormalGL.jpg")
	material.roughness = 0.8
	material.roughness_texture = load("res://assets/textures/concrete046/Concrete046_1K-JPG_Roughness.jpg")
	material.uv1_triplanar = true
	material.uv1_world_triplanar = true
	material.uv1_scale = Vector3(0.42, 0.42, 0.42)
	return material


func _label(text_value: String, font_size: int, color: Color) -> Label:
	var label := Label.new()
	label.text = text_value
	label.add_theme_font_size_override("font_size", font_size)
	label.add_theme_color_override("font_color", color)
	return label


func _button(text_value: String, accent: Color) -> Button:
	var button := Button.new()
	button.text = text_value
	button.custom_minimum_size = Vector2(0, 44)
	button.add_theme_font_size_override("font_size", 16)
	button.add_theme_color_override("font_color", Color("#f4f7ff"))
	button.add_theme_stylebox_override("normal", _panel_style(accent.darkened(0.38), accent, 9))
	button.add_theme_stylebox_override("hover", _panel_style(accent.darkened(0.2), accent.lightened(0.2), 9))
	button.add_theme_stylebox_override("pressed", _panel_style(accent.darkened(0.48), accent, 9))
	button.add_theme_stylebox_override("disabled", _panel_style(Color("#252938"), Color("#34394c"), 9))
	return button


func _panel_style(background: Color, border: Color, radius: int) -> StyleBoxFlat:
	var style := StyleBoxFlat.new()
	style.bg_color = background
	style.border_color = border
	style.set_border_width_all(1)
	style.corner_radius_top_left = radius
	style.corner_radius_top_right = radius
	style.corner_radius_bottom_left = radius
	style.corner_radius_bottom_right = radius
	style.content_margin_left = 18
	style.content_margin_right = 18
	style.content_margin_top = 14
	style.content_margin_bottom = 14
	return style
