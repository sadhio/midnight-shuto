"""Run inside the UE5 editor with -ExecutePythonScript."""
import json
from pathlib import Path
import unreal as ue

base = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "SourceArt"
level = "/Game/Shoto/Matsukage"
folder = "/Game/Shoto/Street"
assets = ue.EditorAssetLibrary
editor = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
if assets.does_asset_exist(level):
    raise RuntimeError("El nivel ya existe. Ábrelo directamente para conservar los cambios.")

task = ue.AssetImportTask()
task.filename = str(base / "Matsukage.glb")
task.destination_path = folder
task.automated = True
task.save = True
task.replace_existing = False
if not assets.list_assets(folder, recursive=True):
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
meshes = [ue.load_asset(path) for path in assets.list_assets(folder, recursive=True)]
meshes = [m for m in meshes if isinstance(m, ue.StaticMesh)]
if not meshes:
    raise RuntimeError("Interchange no importó las mallas. Revisa el registro de Unreal.")
if not editor.new_level(level):
    raise RuntimeError("No se pudo crear Matsukage")

for mesh in meshes:
    actor = actors.spawn_actor_from_object(mesh, ue.Vector(0, 0, 0))
    actor.set_actor_label(mesh.get_name())
    actor.static_mesh_component.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)

# glTF is in metres, Y up. Unreal uses centimetres, Z up.
def position(x, y, z):
    return ue.Vector(100*x, 100*z, 100*y)

for x, y, z, color, energy, radius in json.loads((base / "lights.json").read_text()):
    actor = actors.spawn_actor_from_class(ue.PointLight, position(x, y, z))
    light = actor.get_component_by_class(ue.PointLightComponent)
    light.set_mobility(ue.ComponentMobility.MOVABLE)
    rgb = [pow(v/255, 2.2) for v in bytes.fromhex(color)]
    light.set_light_color(ue.LinearColor(*rgb, 1.0))
    light.set_intensity(energy * 360)
    light.set_attenuation_radius(radius * 100)
    light.set_cast_shadows(False)

floor = actors.spawn_actor_from_object(ue.load_asset("/Engine/BasicShapes/Cube.Cube"), position(0,-0.51,0))
floor.set_actor_scale3d(ue.Vector(10,160,1))
floor.set_actor_hidden_in_game(True)
floor.set_actor_label("Calzada_Colision")
actors.spawn_actor_from_class(ue.PlayerStart, position(-1,1.1,18), ue.Rotator(yaw=-90))
eye = position(-0.2,1.54,19)
angle = ue.Rotator(pitch=0.9, yaw=-99.6)
camera = actors.spawn_actor_from_class(ue.CameraActor, eye, angle)
camera.set_actor_label("Matsukage_35mm")
ue.get_editor_subsystem(ue.UnrealEditorSubsystem).set_level_viewport_camera_info(eye, angle)
if not editor.save_current_level():
    raise RuntimeError("No se pudo guardar el nivel")
ue.log("MATSUKAGE_OK")
