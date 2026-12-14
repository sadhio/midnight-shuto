"""Build the railway terminus on the playable map only."""
import sys
import random
import unreal as u
sys.path.insert(0,u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
from CalleUtil import prop, lettering, fill, pieces

world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_name()=="Matsukage_Drive" and "Anden Matsukage" not in pieces
rng=random.Random(1996)
prop("Anden Matsukage",(0,8850,620),(6900,970,136),6)
prop("Asfalto estacion",(0,9000,-22),(6000,2150,40),3)
prop("Muro estacion",(0,9540,280),(6600,90,580),6)
for x in range(-2700,2800,900):
    prop("Estribo",(x,8750,283),(135,530,566))
    prop("Tubo",(x+440,8480,536),(305,19,9),8)
    fill("Anden",(x+440,8420,440),(.36,.7,1),43,850,55)
for x in range(-480,490,120):
    prop("Barrera",(x,7900,43),(118,60,86),6)
    prop("Reflector",(x,7868,63),(79,3,18),14)
for x in [-420,420]:
    prop("Baliza",(x,7900,110),(18,18,47),14)
    fill("Aviso",(x,7835,122),(1,.09,.02),9,430,14)
prop("Cartel estacion",(0,8350,622),(882,45,143))
lettering("MATSUKAGE    STA.",(0,8325,627),65,-90)
for x in [-1910,0,1910]:
    prop("Vagon",(x,8720,864),(1880,325,329),6)
    prop("Franja",(x,8555,812),(1875,9,29),14)
    prop("Techo",(x,8720,1029),(1850,312,22))
    for dx in range(-825,826,150):
        prop("Ventana tren",(x+dx,8554,922),(114,10,95),8)
        prop("Marco",(x+dx,8547,925),(119,4,5))
    for dx in [-600,0,600]:
        prop("Climatizador",(x+dx,8720,1057),(306,180,48))
for x in range(-3000,3001,1500):
    prop("Catenaria",(x,8450,1020),(15,15,731))
for z in [1180,1320]:
    prop("Cable",(0,8450,z),(6900,5,5))
for i,x in enumerate(range(-6300,6301,1800)):
    h=rng.randrange(6,16)*360
    y=rng.randrange(10500,13400)
    prop("Torre",(x,y,h/2),(1680,1200,h),i%2*6)
    prop("Antena",(x,y,h+210),(18,18,420))
    prop("Piloto",(x,y,h+426),(32,32,32),14)
    for z in range(1440,h,360):
        for k in range(-2,3):
            if rng.random()<.43:
                prop("Oficina",(x+k*300,y-606,z),(215,12,104),8)
assert u.EditorLoadingAndSavingUtils.save_map(world,"/Game/Shoto/Matsukage_Drive")
u.log("SHOTO_ESTACION_OK")
