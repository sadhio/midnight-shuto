import unreal as u
from pathlib import Path

sub = u.get_editor_subsystem(u.UnrealEditorSubsystem)
world = sub.get_editor_world()
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
cam = next(a for a in actors if isinstance(a, u.CameraActor))
sub.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation())
out = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Shots"
out.mkdir(exist_ok=True)
for cvar in ["r.DynamicGlobalIlluminationMethod", "r.ReflectionMethod", "r.Lumen.DiffuseIndirect.Allow", "r.Lumen.Reflections.Allow", "r.GenerateMeshDistanceFields"]:
    u.log("SHOTO_CVAR %s %s" % (cvar, u.SystemLibrary.get_console_variable_int_value(cvar)))

frames = 0
task = None
target = "/Game/Shoto/Matsukage_Noche"
if world.get_name() == "Matsukage":
    exec((Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Noche.py").read_text(encoding="utf8"))
    if not u.EditorAssetLibrary.does_asset_exist(target):
        assert u.EditorLoadingAndSavingUtils.save_map(world, target)
        u.log("SHOTO_SAVED")
views = [
    ("Matsukage",cam.get_actor_location(),cam.get_actor_rotation(),84),
    ("Salida",u.Vector(-310,1900,184),u.Rotator(pitch=-6,yaw=-88),78),
    ("Viaducto",u.Vector(254,-415,131),u.Rotator(pitch=1,yaw=-98),79),
    ("Calle",u.Vector(153,1640,89),u.Rotator(pitch=4,yaw=-116),88),
    ("Akira",u.Vector(-35,-1690,113),u.Rotator(pitch=1,yaw=-71),76),
    ("Acceso",u.Vector(-224,-4660,119),u.Rotator(pitch=9,yaw=-86),84),
    ("Kitsune",u.Vector(147,1680,93),u.Rotator(pitch=3,yaw=-132),70),
]
u.log("SHOTO_WORLD "+world.get_name())
u.EditorPythonScripting.set_keep_python_script_alive(True)
def tick(dt):
    global frames, task
    frames += 1
    if frames == 1:
        name, loc, angle, fov = views[0]
        cam.set_actor_location_and_rotation(loc,angle,False,False)
        cam.camera_component.set_field_of_view(fov)
        sub.set_level_viewport_camera_info(loc,angle)
    if frames == 100:
        u.log("SHOTO_CAPTURE "+views[0][0])
        task = u.AutomationLibrary.take_high_res_screenshot(1920,1080,str(out/(views[0][0]+".png")),cam)
    if frames > 120 and task and task.is_task_done():
        views.pop(0)
        if views:
            frames = 0
            task = None
            return
        u.unregister_slate_post_tick_callback(handle)
        u.log("SHOTO_DONE")
        u.EditorPythonScripting.set_keep_python_script_alive(False)
handle = u.register_slate_post_tick_callback(tick)
