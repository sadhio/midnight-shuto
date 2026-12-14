import unreal as u
pp = u.get_editor_subsystem(u.EditorActorSubsystem)
pieces = {a.get_actor_label():a for a in pp.get_all_level_actors() if isinstance(a,u.StaticMeshActor)}
materials = [pieces["Matsukage_%02d"%i].static_mesh_component.get_material(0) for i in range(15)]
cube = u.load_asset("/Engine/BasicShapes/Cube.Cube")
disc = u.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
def fill(name, xyz, rgb, strength, reach, size):
    a = pp.spawn_actor_from_class(u.PointLight,u.Vector(*xyz))
    a.set_actor_label(name)
    c = a.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_light_color(u.LinearColor(*rgb,1))
    c.set_intensity(strength)
    c.set_attenuation_radius(reach)
    c.set_source_radius(size)
    c.set_cast_shadows(False)
    return c

def prop(label,xyz,size,index=0,round_lens=False):
    obj = pp.spawn_actor_from_object(disc if round_lens else cube,u.Vector(*xyz))
    obj.set_actor_label(label)
    obj.set_folder_path("Matsukage/Detalles")
    obj.set_actor_scale3d(u.Vector(*(v/100 for v in size)))
    if round_lens:
        obj.set_actor_rotation(u.Rotator(roll=90),False)
    obj.static_mesh_component.set_material(0,materials[index])
    obj.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return obj

def lettering(name,xyz,height,yaw=90):
    a = pp.spawn_actor_from_class(u.TextRenderActor,u.Vector(*xyz),u.Rotator(yaw=yaw))
    a.set_folder_path("Matsukage/Rotulos")
    text = a.get_component_by_class(u.TextRenderComponent)
    text.set_text(name)
    text.set_world_size(height)
    text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    text.set_vertical_alignment(u.VerticalTextAligment.EVRTA_TEXT_CENTER)
    return text
