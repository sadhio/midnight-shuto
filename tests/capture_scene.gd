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
	scene.player.engine_audio.stop()
	scene.toast_label.hide()
	var rain = scene.get("rain_particles")
	if rain is GPUParticles3D:
		rain.visible = false
		scene.asphalt.set_shader_parameter("raining", false)
	var path := "res://artifacts/latest-render.png"
	if "--tunnel" in OS.get_cmdline_user_args():
		path = "res://artifacts/tunnel.png"
		scene.player.reset_vehicle(Vector3(77.65, 0.1, 10), 0)
		rain.visible = true
		scene.asphalt.set_shader_parameter("raining", true)
		for panel in scene.touring_panels:
			panel.hide()
		for frame in range(36):
			await process_frame
	elif "--grid" in OS.get_cmdline_user_args():
		path = "res://artifacts/grid.png"
		rain.visible = true
		scene.asphalt.set_shader_parameter("raining", true)
		rain.preprocess = 1.5
		rain.restart()
		scene.call("_start_race", 1000)
	else:
		Input.action_press("accelerate")
		for frame in range(42):
			await physics_frame
		Input.action_release("accelerate")
	for frame in range(12):
		await process_frame
	RenderingServer.force_sync()
	await process_frame
	var image := root.get_texture().get_image()
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://artifacts"))
	var result := image.save_png(path)
	if result != OK:
		push_error("No se pudo guardar la captura: %s" % error_string(result))
		quit(1)
		return
	print("CAPTURE_OK ", path)
	quit()
