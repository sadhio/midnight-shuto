"""Static wheel detailing for the two parked vehicles."""
import sys
import math
import unreal as u
sys.path.insert(0,u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
from CalleUtil import pp, prop

assert u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world().get_name() == "Matsukage_96"
assert not any(a.get_actor_label()=="Aro Kitsune" for a in pp.get_all_level_actors())

def metal(name, rgb, roughness):
    folder = "/Game/Shoto/Acabados"
    if u.EditorAssetLibrary.does_asset_exist(folder+"/"+name):
        return u.load_asset(folder+"/"+name)
    asset = u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    mel = u.MaterialEditingLibrary
    base = mel.create_material_expression(asset,u.MaterialExpressionConstant3Vector,-380,-120)
    base.set_editor_property("constant",u.LinearColor(*rgb,1))
    mel.connect_material_property(base,"",u.MaterialProperty.MP_BASE_COLOR)
    for i,(slot,value) in enumerate([(u.MaterialProperty.MP_METALLIC,.68),(u.MaterialProperty.MP_ROUGHNESS,roughness)]):
        scalar = mel.create_material_expression(asset,u.MaterialExpressionConstant,-390,80+i*100)
        scalar.set_editor_property("r",value)
        mel.connect_material_property(scalar,"",slot)
    mel.recompile_material(asset)
    u.EditorAssetLibrary.save_loaded_asset(asset)
    return asset

silver = metal("M_Aluminio",(.51,.54,.56),.26)
bronze = metal("M_Bronce",(.49,.27,.11),.32)
gunmetal = metal("M_Grafito",(.035,.041,.051),.47)

def part(name, pos, size, finish, circle=False, angle=0):
    actor = prop(name,pos,size,0,circle)
    actor.set_actor_rotation(u.Rotator(pitch=90) if circle else u.Rotator(roll=angle),False)
    actor.static_mesh_component.set_material(0,finish)
    actor.set_folder_path("Matsukage/Llantas")

for car,x,axles,width,z,r,count,finish in [
    ("Kitsune",-350,[1187,1411],104,32,22,5,silver),
    ("Akira",361,[-2529,-2305],86,31,21,6,bronze)
]:
    for side in [-1,1]:
        for y in axles:
            def center(dx):
                return (x+side*(width+dx),y,z)
            part("Aro "+car,center(-1.6),(r*2,r*2,5),silver,True)
            part("Disco",center(.8),(r*1.82,r*1.82,.8),gunmetal,True)
            part("Buje",center(1.6),(10,10,3.2),finish,True)
            part("Tapa",center(3.3),(5,5,.4),gunmetal,True)
            for i in range(count):
                a = math.tau*i/count+.21
                part("Radio",(center(1.75)[0],y+math.sin(a)*r*.5,z+math.cos(a)*r*.5),
                     (1.6,4.1,r*.91),finish,False,math.degrees(a))
for a in pp.get_all_level_actors():
    if a.get_actor_label() in ("Faro","Carcasa"):
        p = a.get_actor_location()
        p.x += -6 if p.x>361 else 6
        p.y += 3
        a.set_actor_location(p,False,False)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
u.log("SHOTO_RIMS_OK")
