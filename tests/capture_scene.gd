extends SceneTree


func _initialize() -> void:
	call_deferred("_capture")


func _capture() -> void:
	root.size = Vector2i(1280, 720)
	var packed_scene := load("res://main.tscn") as PackedScene
	if packed_scene == null:
		push_error("No se pudo cargar main.tscn")
		quit(1)
		return
	var scene := packed_scene.instantiate()
	root.add_child(scene)
	for frame in range(20):
		await process_frame
	scene.call("_start_game")
	var rain = scene.get("rain_particles")
	if rain is GPUParticles3D:
		rain.visible = false
	Input.action_press("accelerate")
	for frame in range(42):
		await physics_frame
	Input.action_release("accelerate")
	for frame in range(12):
		await process_frame
	RenderingServer.force_sync()
	await process_frame
	var image := root.get_texture().get_image()
	var result := image.save_png("res://artifacts/latest-render.png")
	if result != OK:
		push_error("No se pudo guardar la captura: %s" % error_string(result))
		quit(1)
		return
	print("CAPTURE_OK res://artifacts/latest-render.png")
	quit()
