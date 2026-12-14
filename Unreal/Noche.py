import json
data = json.loads((Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "SourceArt/lights.json").read_text())
for a in actors:
    if isinstance(a, u.PointLight):
        c = a.get_component_by_class(u.PointLightComponent)
        pos = a.get_actor_location()
        x,y,z,color,energy,radius = min(data, key=lambda v: abs(v[0]*100-pos.x)+abs(v[2]*100-pos.y))
        c.set_intensity(energy * (1.05 if color == "ff1b16" else 6.2))
        c.set_cast_shadows(abs(z) < 32 and y > 4)
        c.set_source_radius(14.0)
pp = u.get_editor_subsystem(u.EditorActorSubsystem)
volume = pp.spawn_actor_from_class(u.PostProcessVolume, u.Vector())
volume.set_actor_label("Matsukage_Night")
volume.set_editor_property("unbound",True)
settings = volume.get_editor_property("settings")
for key, value in dict(auto_exposure_bias=0.0, bloom_intensity=0.26, vignette_intensity=0.44,
        scene_fringe_intensity=0.26, film_grain_intensity=0.14,
        color_saturation=u.Vector4(0.86,0.91,0.93,1.0)).items():
    settings.set_editor_property("override_"+key,True)
    settings.set_editor_property(key,value)
volume.set_editor_property("settings",settings)
fog = pp.spawn_actor_from_class(u.ExponentialHeightFog,u.Vector())
fc = fog.get_component_by_class(u.ExponentialHeightFogComponent)
fc.set_fog_density(0.072)
fc.set_fog_inscattering_color(u.LinearColor(0.105,0.163,0.22,1))
import sys
sys.path.insert(0,u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
from CalleUtil import prop, lettering, fill, pieces

fill("Kitsune / escaparate",(-520,1570,275),(.54,.84,1),34,740,72)
fill("Kitsune / rebote",(-80,1630,180),(1,.67,.4),12,605,50)
for dx in [-55,55]:
    fill("Kitsune / piloto",(-350+dx,1514,71),(1,.008,.002),0.29,148,10)
fill("Cruce / sodio",(360,530,440),(1,.44,.16),56,1030,22)
fill("Paso / luz fría",(-340,-650,485),(.38,.94,1),43,980,28)
moon = pp.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,2400),u.Rotator(pitch=-54,yaw=32))
sun = moon.get_component_by_class(u.DirectionalLightComponent)
sun.set_mobility(u.ComponentMobility.MOVABLE)
sun.set_light_color(u.LinearColor(.43,.59,.88,1))
sun.set_intensity(.36)

pieces["Matsukage_14"].static_mesh_component.set_visibility(False)
pieces["Matsukage_14"].set_actor_hidden_in_game(True)
for side in [-1,1]:
    for offset in [41,57]:
        x = -350+side*offset
        prop("Bisel",(x,1478,83),(15,15,7),0,True)
        prop("Piloto",(x,1482,83),(11,11,1.5),14,True)
prop("Placa",( -350,1498,65),(37,1,18),0)
lettering("19-96",(-350,1499,65),10)
prop("Fondo local",(-850,670,320),(90,1850,650))
prop("Fondo local",(850,1160,197),(90,1000,400))
for side in [-1,1]:
    for y in [900,1200,1500]:
        prop("Escaparate",(side*786,y,166),(10,283,208),2 if side == -1 else 1)
        for dz in [80,150,243]:
            prop("Perfil",(side*775,y,dz),(15,286,6))
        for dy in [-135,-45,45,135]:
            prop("Perfil",(side*772,y+dy,160),(12,6,218))
    prop("Marquesina",(side*729,1200,302),(150,910,21))
    prop("Tubo",(side*662,1200,286),(8,865,6),8)
    for y in range(830,1600,150):
        prop("Cartela",(side*744,y,277),(129,8,29))
    for y in [860,1160,1460]:
        prop("Lamas",(side*754,y,197),(22,245,37))
        prop("Lamas",(side*754,y,83),(22,245,30))
    prop("Rótulo de esquina",(side*671,781,395),(217,24,89))
    lettering("MATSUKAGE" if side == -1 else "KISSA  24", (side*671,796,394),29)
    prop("Neón",(side*671,796,356),(210,3,4),14 if side == 1 else 8)
    fill("Rótulo",(side*670,863,410),(.5,.9,1) if side == -1 else (1,.36,.18),1.8,240,12)
    fill("Marquesina",(side*672,1180,244),(.4,.83,1) if side<0 else (1,.52,.23),14,650,50)
    for y in [-1700,-660,680,1090]:
        prop("Baliza",(side*510,y,47),(10,10,76),0)
        prop("Reflectante",(side*510,y,72),(11,11,9),4)
for x in range(-2400,2401,160):
    prop("Valla viaducto",(x,-654,882),(6,6,124))
for z in [830,884,940]:
    prop("Valla viaducto",(0,-654,z),(4800,7,6))
prop("Cartel vial",(120,-635,606),(401,17,120))
lettering("SHIBUYA   2 km",(120,-624,624),34)
lettering("MATSUKAGE    01",(120,-624,578),19)
for x in [-44,284]:
    prop("Soporte",(x,-641,700),(11,15,103))
    prop("Luz cartel",(x,-614,669),(54,18,6),8)
fill("Señal",(-30,-530,658),(.42,.82,1),2,360,22).set_specular_scale(0.0)
prop("Semáforo / poste",(-548,104,295),(13,13,590))
prop("Semáforo / brazo",(-319,104,573),(465,11,12))
prop("Semáforo / caja",(-178,104,538),(151,35,54))
for i in range(3):
    prop("Semáforo / aro",(-224+i*46,126,538),(42,42,10),0,True)
    prop("Semáforo / óptica",(-224+i*46,132,538),(30,30,4),14 if i==2 else 3,True)
fill("Rojo",(-132,155,538),(1,.004,.002),3,340,14)
for side in [-1,1]:
    for i in range(6):
        prop("Junta",(side*590,215+i*102,12.2),(164,1.2,0.6))
    for k in [-1,1]:
        prop("Defensa",(side*504,-1200+k*154,59),(61,16,112),4)
        for z in [40,78]:
            prop("Banda",(side*504,-1200+k*165,z),(62,8,17))
prop("Línea de detención",( -230,636,1.2),(432,32,0.8),5)
cam.camera_component.set_field_of_view(84)
