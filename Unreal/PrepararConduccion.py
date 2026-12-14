import unreal as u

world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
dest = "/Game/Shoto/Matsukage_Drive"
assert world.get_name() == "Matsukage_96" and not u.EditorAssetLibrary.does_asset_exist(dest)
counts = [0]*4
total = 0
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    name = a.get_actor_label()
    p = a.get_actor_location()
    wheel = str(a.get_folder_path()).endswith("Llantas") and p.x < 0
    plate = isinstance(a,u.TextRenderActor) and str(a.get_component_by_class(u.TextRenderComponent).get_editor_property("text")) == "19-96"
    rear = isinstance(a,u.PointLight) and abs(p.y-1514)<2
    if wheel or plate or rear or name in ("Matsukage_13","Bisel","Piloto","Placa"):
        tags = ["KitsunePart"]
        if wheel:
            index = (2 if p.y>1300 else 0) + (1 if p.x>-350 else 0)
            tags.append("Rim%d"%index)
            counts[index] += 1
        a.set_editor_property("tags",tags)
        a.get_component_by_class(u.SceneComponent).set_mobility(u.ComponentMobility.MOVABLE)
        total += 1
    if isinstance(a,u.PlayerStart):
        a.set_actor_location(u.Vector(-350,1300,120),False,False)
u.log("SHOTO_TAGS %s %s"%(total,counts))
assert counts==[9]*4 and total==49
assert u.EditorLoadingAndSavingUtils.save_map(world,dest)
