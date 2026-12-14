"""Build the far end of the avenue from the saved night map."""
import unreal as u
from pathlib import Path

pp = u.get_editor_subsystem(u.EditorActorSubsystem)
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_name() == "Matsukage_Noche"
target = "/Game/Shoto/Matsukage_96"
assert not u.EditorAssetLibrary.does_asset_exist(target)
import sys
sys.path.insert(0,u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
from CalleUtil import prop, lettering, fill

for side in [-1,1]:
    prop("Muro lateral",(side*610,-7470,360),(167,2730,720),6)
    for z in [148,164]:
        prop("Guía",(side*520,-7470,z),(16,2700,10),4)
    for y in range(-8500,-6000,400):
        prop("Pilar",(side*525,y,350),(58,65,700))
        prop("Defensa",(side*487,y,58),(38,82,116),4)
        prop("Fluorescente",(side*312,y,542),(32,256,9),8)
        prop("Catadióptrico",(side*472,y+45,88),(10,4,20),14)
    for y in [-3850,-1970,380,2250]:
        fill("Aplique",(side*666,y,235),(.45,.71,.89) if side == -1 else (1,.52,.18),12,605,42)
    for y in [-2760,-2260,-1760]:
        prop("Valla baja",(side*518,y,55),(8,9,95))
    for z in [58,96]:
        prop("Baranda",(side*518,-2260,z),(7,1009,6))
prop("Losa",(0,-7450,606),(3690,2730,108),6)
prop("Portal",(0,-6080,744),(3020,110,338))
prop("Fondo túnel",(0,-8730,305),(1195,15,610))
prop("Calzada túnel",(0,-8370,-14),(1090,800,26),3)
for x in range(-1400,1500,140):
    prop("Costilla",(x,-6015,743),(9,36,333),6)
prop("Panel superior",(0,-5964,742),(875,45,234))
lettering("MATSUKAGE   /   C1",(0,-5936,778),62)
lettering("SHIBUYA    2 km",(0,-5936,689),42)
for x in [-321,0,321]:
    prop("Caja de luz",(x,-5910,871),(86,43,15),8)
    fill("Luz portal",(x,-5740,801),(.46,.77,.93),12,530,21).set_specular_scale(0)
for y in range(-8200,-5900,500):
    fill("Interior túnel",(0,y,458),(1,.47,.15),49,840,32)
for x in [-330,330]:
    prop("Luz acceso",(x,-6018,540),(65,26,16),2)

asset_dir = "/Game/Shoto/Akira"
lib = u.EditorAssetLibrary
if not lib.does_directory_exist(asset_dir):
    task = u.AssetImportTask()
    task.filename = str(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).parent / "assets/models/akira_orange_drift.glb")
    task.destination_path = asset_dir
    task.automated = True
    task.save = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
meshes = [u.load_asset(path) for path in lib.list_assets(asset_dir,recursive=True)]
car = pp.spawn_actor_from_object(next(m for m in meshes if isinstance(m,u.StaticMesh)),u.Vector(361,-2420,57))
car.set_actor_label("Akira / parada nocturna")
car.set_actor_scale3d(u.Vector(2.05,2.05,2.05))
car.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
u.log("SHOTO_AKIRA "+str(car.get_actor_bounds(False)))
fill("Akira / perfil",(144,-2290,370),(1,.53,.21),38,720,58)
for x in [302,420]:
    prop("Faro",(x,-2235,58),(34,5,10),8)
    beam = pp.spawn_actor_from_class(u.SpotLight,u.Vector(x,-2212,61),u.Rotator(yaw=90,pitch=-8))
    c = beam.get_component_by_class(u.SpotLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity(30)
    c.set_attenuation_radius(1500)
    c.set_outer_cone_angle(28)
    c.set_light_color(u.LinearColor(1,.82,.49,1))
assert u.EditorLoadingAndSavingUtils.save_map(world,target)
u.log("SHOTO_DISTRICT_OK")
