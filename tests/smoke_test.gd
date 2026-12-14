extends SceneTree

var failures := 0
var checks := 0


func _initialize() -> void:
	call_deferred("_run_tests")


func _run_tests() -> void:
	var packed_scene := load("res://main.tscn") as PackedScene
	_check(packed_scene != null, "La escena principal carga")
	if packed_scene == null:
		quit(1)
		return

	var game = packed_scene.instantiate()
	root.add_child(game)
	for frame in range(5):
		await process_frame

	_check(game.player != null, "Se crea el auto del jugador")
	_check(game.rival != null, "Se crea el rival")
	_check(game.locations.size() == 4, "Existen las cuatro actividades del distrito")
	_check(game.player.has_node("CarModel/KitsuneDetailedModel"), "Se usa el modelo 3D detallado")
	_check(game.has_node("ShotoDistrict/MidorimartDetailedBuilding/ArchitectureModel"), "Se carga la tienda japonesa detallada")
	_check(game.has_node("ShotoDistrict/KandaDetailedBuilding/ArchitectureModel"), "Se carga el edificio urbano detallado")
	_check(int(game.state["cash"]) == 12000, "La economía parte con ¥12000")

	game.call("_start_game")
	_check(game.started and game.player.input_enabled, "El juego inicia y habilita la conducción")
	var starting_position: Vector3 = game.player.global_position
	Input.action_press("accelerate")
	for frame in range(75):
		await physics_frame
	Input.action_release("accelerate")
	_check(game.player.global_position.distance_to(starting_position) > 3.0, "El auto acelera y avanza")
	_check(game.player.displayed_gear > 0 and game.player.displayed_rpm > 1000, "La transmisión calcula marcha y RPM")
	_check(InputMap.action_get_events("accelerate").any(func(event): return event is InputEventJoypadMotion), "La conducción admite gatillos de mando")
	var starting_yaw: float = game.player.rotation.y
	Input.action_press("accelerate")
	Input.action_press("steer_left")
	for frame in range(45):
		await physics_frame
	Input.action_release("steer_left")
	Input.action_release("accelerate")
	_check(abs(angle_difference(starting_yaw, game.player.rotation.y)) > 0.08, "La dirección modifica el rumbo")

	game.state["cash"] = 20000
	game.call("_buy_upgrade", "engine")
	_check(int(game.state["engine"]) == 1, "La mejora de motor sube de nivel")
	_check(int(game.state["cash"]) == 16500, "La mejora descuenta su costo")

	game.state["cash"] = 10000
	game.call("_start_race", 3000)
	_check(bool(game.race["active"]), "La carrera queda activa")
	_check(int(game.state["cash"]) == 7000, "La apuesta se deposita antes de correr")
	_check(game.rival.visible, "El rival aparece en la parrilla")
	var nose: Vector3 = game.rival.get_node("AkiraDetailedModel").global_basis.z.normalized()
	_check(nose.dot(game.race_route[0].direction_to(game.race_route[1])) > 0.99, "El frontal de Akira mira al primer control")
	_check(not game.get_node("ShotoDistrict/Activity_race").visible, "Parrilla despejada")
	var rival_start: Vector3 = game.rival.global_position
	game.rival.racing = true
	for frame in range(60):
		await physics_frame
	_check(game.rival.global_position.distance_to(rival_start) > 2.0, "El rival conduce hacia los checkpoints")
	game.race["active"] = false
	game.rival.racing = false
	game.rival.visible = false
	game.checkpoint_marker.visible = false

	game.state["cash"] = 0
	game.call("_start_gas_job")
	for round_index in range(3):
		game.job["value"] = game.job["target"]
		game.call("_resolve_gas_round")
	_check(game.job.is_empty(), "El turno de gasolinera termina tras tres clientes")
	_check(int(game.state["cash"]) == 4200, "Un turno perfecto paga ¥4200")

	game.state["cash"] = 0
	game.call("_start_mechanic_job")
	for step_index in range(6):
		game.call("_resolve_mechanic_step", true)
	_check(game.job.is_empty(), "La reparación termina tras seis diagnósticos")
	_check(int(game.state["cash"]) == 3750, "Una reparación perfecta paga ¥3750")

	game.state["cash"] = 10000
	game.state["wins"] = 0
	game.call("_start_race", 1000)
	game.call("_finish_race", true)
	_check(int(game.state["cash"]) == 11000, "Ganar entrega la apuesta propia y la del rival")
	_check(int(game.state["wins"]) == 1, "La victoria queda registrada")

	game.state["xp"] = 800
	game.state["level"] = 1
	game.call("_add_xp", 100)
	_check(int(game.state["level"]) == 2, "La experiencia permite subir de nivel")
	_check(int(game.state["xp"]) == 50, "El excedente de XP se conserva")

	_check(game.player.engine_audio.playing and game.player.engine_audio.stream.get_length() > 20, "Motor en reproducción")
	game.state["cash"] = 5000
	game.call("_start_race", 3000)
	for tick in range(3600):
		await physics_frame
		if not game.race["active"]:
			break
	_check(not game.race["active"] and game.modal_title.text == "DERROTA", "Akira completa el circuito")
	_check(game.state["cash"] == 2000, "La derrota descuenta una sola apuesta")
	_check(game.get_node("ShotoDistrict/Activity_race").visible, "Se puede volver a desafiar a Akira")
	var sedan = game.traffic[0]
	sedan.node.position = Vector3(-16, 0.05, -2.4)
	sedan.controlled = true
	sedan.velocity = 6.0
	game.signal_time = 0.0
	for tick in range(240):
		game._process_traffic(1.0 / 60)
	_check(absf(sedan.node.position.x + 7.8) < 0.05 and sedan.velocity < 0.1, "El tráfico se detiene antes del cruce en rojo")
	game.signal_time = 10.0
	_check(game._phase(true) == 2 and game._phase(false) == 2, "La intersección se despeja antes de cambiar de sentido")
	game.signal_time = 12.0
	for tick in range(90):
		game._process_traffic(1.0 / 60)
	_check(sedan.node.position.x > -6.0, "El tráfico vuelve a avanzar en verde")
	game.player.engine_audio.stop()
	game.player.engine_audio.stream = null
	game.queue_free()
	await process_frame
	# El mezclador utiliza tiempo real incluso con --fixed-fps.
	OS.delay_msec(180)
	await process_frame
	if failures == 0:
		print("SMOKE_TEST_OK — %d comprobaciones superadas" % checks)
	else:
		push_error("SMOKE_TEST_FAILED — %d comprobaciones fallaron" % failures)
	quit(1 if failures > 0 else 0)


func _check(condition: bool, description: String) -> void:
	checks += 1
	if condition:
		print("[OK] %s" % description)
	else:
		failures += 1
		push_error("[FALLO] %s" % description)
