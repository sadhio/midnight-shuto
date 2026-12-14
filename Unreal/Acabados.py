"""One-time detailing pass for the Matsukage_96 level."""
import sys
import unreal as u

sys.path.insert(0,u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
from CalleUtil import prop, lettering, fill, pp, materials

world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_name() == "Matsukage_96"
actors = pp.get_all_level_actors()
assert not any(a.get_actor_label()=="Kitsune_Key" for a in actors)
for a in actors:
    name = a.get_actor_label()
    if name == "Faro":
        side = 1 if a.get_actor_location().x > 361 else -1
        angle = u.Rotator(yaw=side*26)
        a.set_actor_location_and_rotation(u.Vector(361+side*52,-2246,56),angle,False,False)
        a.set_actor_scale3d(u.Vector(.29,.035,.069))
        prop("Carcasa",(361+side*50,-2254,56),(34,16,12)).set_actor_rotation(angle,False)
    elif isinstance(a,u.SpotLight):
        beam = a.get_component_by_class(u.SpotLightComponent)
        beam.set_intensity(160)
        beam.set_outer_cone_angle(24)
        beam.set_inner_cone_angle(11)
    elif name == "Fondo local" and a.get_actor_location().x < 0:
        a.set_actor_scale3d(u.Vector(.9,18.5,3.9))
        a.set_actor_location(u.Vector(-850,670,196),False,False)
    elif name == "SHIBUYA   2 km":
        a.get_component_by_class(u.TextRenderComponent).set_world_size(41)
    elif name == "Fondo túnel":
        a.set_actor_location(u.Vector(0,-8870,305),False,False)
    elif name == "Interior túnel" and a.get_actor_location().y < -8000:
        a.get_component_by_class(u.PointLightComponent).set_attenuation_radius(515)

fill("Kitsune_Key",(-185,1210,245),(.46,.72,.94),8,475,56)
fill("Panel de dirección",(163,-477,628),(.53,.86,1),10,320,35).set_specular_scale(0)
for side in [-1,1]:
    for y in [-2900,-4700,2850]:
        cx = side*231
        prop("Dirección",(cx,y,0.9),(15,189,.4),5)
        for wing in [-1,1]:
            arrow = prop("Punta",(cx+wing*24,y+side*79,0.9),(13,128,.4),5)
            arrow.set_actor_rotation(u.Rotator(yaw=wing*side*23),False)
    for y in [-5030,-3030,-1030,970,2970]:
        prop("Canaleta",(side*487,y,0.4),(21,66,.5))
        for j in range(7):
            prop("Rejilla",(side*487,y+8*j-24,0.8),(20,2,.6),6)
    for y in [-4400,-3000,100,1840]:
        prop("Poste de señal",(side*534,y,153),(7,7,292))
        prop("Señal reflectante",(side*534,y,285),(44,44,5),4,True)
        prop("Disco",(side*534,y+3,285),(36,36,1),0,True)
        lettering("40",(side*534,y+4,285),20)
    for i in range(8):
        prop("Separador",(side*482,-5100-i*150,43),(8,8,80),4)
        prop("Anillo",(side*482,-5100-i*150,65),(8.5,8.5,8),5)

for x in [-372,-124,124,372]:
    prop("Barrera",(x,-7910,58),(245,45,115),6)
    prop("Franja",(x,-7886,86),(240,4,41),4)
    for n in range(-2,3):
        obj = prop("Diagonal",(x+n*47,-7881,86),(19,4,45))
        obj.set_actor_rotation(u.Rotator(pitch=27),False)
    prop("Luz de obra",(x,-7910,130),(15,16,22),14)
    fill("Aviso",(x,-7840,138),(1,.055,.01),2,210,12)
prop("Obras",(0,-7880,239),(522,20,134))
lettering("ROAD CLOSED",(0,-7868,245),56)
fill("Obras",(0,-7690,310),(1,.68,.42),12,461,23).set_specular_scale(0)
for x in [-250,250]:
    prop("Soporte obra",(x,-7880,151),(9,9,145))

for side in [-1,1]:
    for y in [-5100,-2740,-1200,1140]:
        for i in range(6):
            prop("Bandera",(side*739,y+30*i,213),(4,28,62),0)
            prop("Ribete",(side*736,y+30*i,188),(4,26,5),4)
        prop("Barra",(side*738,y+75,248),(7,202,6))
        for j in [-31,180]:
            prop("Farol",(side*719,y+j,212),(23,23,42),14)
            for h in [190,233]:
                prop("Aro",(side*719,y+j,h),(24,24,5))
        fill("Faroles",(side*650,y+65,205),(1,.085,.02),5,345,24)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
u.log("SHOTO_DETALLE_OK")
