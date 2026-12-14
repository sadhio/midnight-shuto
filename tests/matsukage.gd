extends SceneTree

var street := Node3D.new()
var batches := {}
var lamps := []
var signs := []

func sign_material(title, color):
	var viewport := SubViewport.new()
	viewport.size = Vector2i(192,768)
	viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	root.add_child(viewport)
	var panel := ColorRect.new()
	panel.size = viewport.size
	panel.color = Color(color)
	viewport.add_child(panel)
	var label := Label.new()
	var font := SystemFont.new()
	font.font_names = PackedStringArray(["Yu Gothic","MS Gothic"])
	font.font_weight = 700
	label.add_theme_font_override("font",font)
	label.add_theme_font_size_override("font_size",120)
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	label.size = viewport.size
	label.text = "\n".join(title.split(""))
	viewport.add_child(label)
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	var img := viewport.get_texture().get_image()
	img.generate_mipmaps()
	var m = mat("ffffff",0.55,1.1)
	m.emission_operator = BaseMaterial3D.EMISSION_OP_MULTIPLY
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.albedo_texture = ImageTexture.create_from_image(img)
	m.emission_texture = m.albedo_texture
	signs.append(m)
	viewport.queue_free()

func _initialize():
	call_deferred("build")

func mat(hex: String, gloss := 0.65, energy := 0.0):
	var m := StandardMaterial3D.new()
	m.albedo_color = Color(hex)
	m.roughness = gloss
	if energy > 0:
		m.emission_enabled = true
		m.emission = m.albedo_color
		m.emission_energy_multiplier = energy
	return m

func append(mesh, transform, material):
	if not batches.has(material):
		var tool := SurfaceTool.new()
		tool.begin(Mesh.PRIMITIVE_TRIANGLES)
		batches[material] = tool
	batches[material].append_from(mesh, 0, transform)

func box(pos, size, material):
	var mesh := BoxMesh.new()
	mesh.size = size
	append(mesh, Transform3D(Basis.IDENTITY, pos), material)

func model(path, pos, scale_factor, yaw):
	var instance = load("res://assets/" + path + ".glb").instantiate()
	root.add_child(instance)
	instance.position = pos
	instance.rotation.y = yaw
	instance.scale = Vector3.ONE * scale_factor
	for part in instance.find_children("*", "MeshInstance3D", true, false):
		append(part.mesh, part.global_transform, part.get_active_material(0))
	instance.free()

func lamp(pos, color, power, radius):
	var light := OmniLight3D.new()
	light.position = pos
	light.light_color = Color(color)
	light.light_energy = power
	light.omni_range = radius
	root.add_child(light)
	lamps.append([pos.x, pos.y, pos.z, color, power, radius])

func build():
	root.size = Vector2i(1440, 810)
	root.add_child(street)
	root.use_taa = true
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("101821")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("444e61")
	env.ambient_light_energy = 0.67
	env.glow_enabled = true
	env.ssr_enabled = true
	env.ssao_enabled = true
	env.fog_enabled = true
	env.fog_density = 0.009
	env.fog_light_color = Color("111823")
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	root.world_3d.environment = env
	var road = mat("8c9499",0.21)
	road.albedo_texture = load("res://assets/textures/asphalt026c/Asphalt026C_1K-JPG_Color.jpg")
	road.normal_enabled = true
	road.normal_texture = load("res://assets/textures/asphalt026c/Asphalt026C_1K-JPG_NormalGL.jpg")
	road.normal_scale = 0.26
	var white = mat("cccac0")
	var yellow = mat("d79338")
	var steel = mat("393f44",0.38)
	var concrete = mat("70716e")
	concrete.albedo_texture = load("res://assets/textures/concrete046/Concrete046_1K-JPG_Color.jpg")
	var tube = mat("f5edce",0.25,4.0)
	var red = mat("ff2421",0.2,3.0)
	var lit = mat("f5ae68",0.25,0.56)
	var cool = mat("85c4c9",0.25,0.54)
	await sign_material("居酒屋","9d1710")
	await sign_material("カラオケ","074f64")
	await sign_material("松影商店","ae5113")
	for i in range(-3,4):
		var h := 26 + ((i+4)*17)%37
		box(Vector3(i*14,h/2.0,-98),Vector3(13,h,12),steel)
		for y in range(4,h,3):
			for offset in range(-5,6,2):
				if (y*13 + offset*7 + i*3)%11 > 4:
					box(Vector3(i*14+offset,y,-91.92),Vector3(1.1,0.8,0.1),cool if y%2 else lit)
	for z in range(-78,80,4):
		for x in [-2.5,2.5]:
			box(Vector3(x,-0.1,z),Vector3(5,0.2,4),road)
		if abs(z) > 6:
			box(Vector3(0,0.005,z),Vector3(0.11,0.01,2.2),yellow)
	for x in range(-5,6):
		box(Vector3(x*0.82,0.008,4),Vector3(0.44,0.012,3),white)
	for side in [-1,1]:
		box(Vector3(6.5*side,0,0),Vector3(3,0.24,160),concrete)
		box(Vector3(4.65*side,0.01,0),Vector3(0.095,0.01,160),white)
		for z in range(-70,80,20):
			var store = (z+side*10)%40 == 0
			model("buildings/japanese_convenience_store" if store else "buildings/japanese_city_building",Vector3(side*16,6.95 if store else 8.7,z),9.0,-side*PI/2)
			box(Vector3(side*5.32,3.2,z),Vector3(0.12,6.4,0.12),steel)
			box(Vector3(side*4.55,6.3,z),Vector3(1.65,0.09,0.1),steel)
			box(Vector3(side*3.8,6.2,z),Vector3(0.38,0.12,1.12),tube)
			lamp(Vector3(side*3.8,5.75,z),"ffcc85" if side == 1 else "bce8ec",5,13)
			for y in [5.5,5.76,6.05]:
				box(Vector3(side*5.34,y,z),Vector3(0.03,0.03,20),steel)
			for k in [-5,0,5]:
				box(Vector3(side*7.6,0.65,z+k),Vector3(0.13,1.3,0.13),steel)
			if (z+side*10)%40 != 0:
				box(Vector3(side*9.5,2,z),Vector3(3,4,16),steel)
				for k in range(-7,8):
					box(Vector3(side*7.98,1.65,z+k),Vector3(0.08,2.35,0.91),lit if k<0 else cool)
				box(Vector3(side*7.45,3,z),Vector3(1.2,0.16,16),steel)
				for k in [-6,-3,0,3,6]:
					box(Vector3(side*7.3,2.85,z+k),Vector3(0.13,0.1,2.4),tube)
				lamp(Vector3(side*6.7,2.6,z),"ffa451",3,9)
				box(Vector3(side*7.45,5.2,z+6),Vector3(1.12,4.4,0.32),steel)
				var face := QuadMesh.new()
				face.size = Vector2(1.09,4.37)
				for direction in [-1,1]:
					var pose := Transform3D(Basis(Vector3.UP, PI if direction == -1 else 0.0),Vector3(side*7.45,5.2,z+6+direction*0.17))
					append(face,pose,signs[((z+70)/20 + int(side))%3])
				for offset in range(-7,8):
					box(Vector3(side*7.91,1.6,z+offset+0.5),Vector3(0.11,2.6,0.08),steel)
				box(Vector3(side*7.85,1.12,z),Vector3(0.17,0.1,16),steel)
		for z in range(-78,78,6):
			box(Vector3(side*5.2,0.13,z),Vector3(0.31,0.04,5.96),white)
		box(Vector3(side*6.1,3.65,-12),Vector3(1.5,7.3,3),concrete)
	box(Vector3(0,7.7,-12),Vector3(56,1.1,11),concrete)
	for z in [-16,-14,-12,-10,-8]:
		box(Vector3(0,7,z),Vector3(56,0.56,0.37),steel)
	for x in [-3,3]:
		box(Vector3(x,6.62,-12),Vector3(0.23,0.09,9),tube)
		lamp(Vector3(x,5.8,-12),"adffef",5,11)
	model("models/kitsune_1990s_tuner",Vector3(-3.5,0.68,13),2.04,PI)
	box(Vector3(-3.5,0.65,14.96),Vector3(0.36,0.17,0.02),white)
	for x in [-4.07,-2.93]:
		box(Vector3(x,0.91,14.9),Vector3(0.3,0.07,0.06),red)
	lamp(Vector3(-3.5,0.5,15.3),"ff1b16",0.28,3)
	for material in batches:
		var part := MeshInstance3D.new()
		part.mesh = batches[material].commit()
		part.mesh.surface_set_material(0,material)
		part.name = "Matsukage_%02d" % street.get_child_count()
		street.add_child(part)
		part.owner = street
	var doc := GLTFDocument.new()
	var state := GLTFState.new()
	var out := ProjectSettings.globalize_path("res://Unreal/SourceArt/")
	DirAccess.make_dir_recursive_absolute(out)
	if doc.append_from_scene(street,state) != OK or doc.write_to_filesystem(state,out+"Matsukage.glb") != OK:
		quit(1)
		return
	var file := FileAccess.open(out+"lights.json", FileAccess.WRITE)
	file.store_string(JSON.stringify(lamps))
	file.close()
	var camera := Camera3D.new()
	root.add_child(camera)
	camera.position = Vector3(-0.2,1.54,19)
	camera.look_at(Vector3(-2.4,1.75,6))
	camera.fov = 54
	for frame in range(40):
		await process_frame
	await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png(out+"Preview.png")
	print("MATSUKAGE_OK ",street.get_child_count())
	quit()
