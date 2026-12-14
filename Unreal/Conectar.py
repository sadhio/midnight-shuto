import unreal as u
import json,struct
from pathlib import Path
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert world.get_name()=="Matsukage_Drive"
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
folder="/Game/Shoto/Passage"
lib=u.EditorAssetLibrary
if not lib.does_directory_exist(folder):
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    raw=(root/"SourceArt/Matsukage.glb").read_bytes()
    n=struct.unpack_from("<I",raw,12)[0]
    src=json.loads(raw[20:20+n])
    data=bytearray()
    doc=dict(asset=src["asset"],scene=0,scenes=[dict(nodes=[0,1,2])],meshes=src["meshes"][:3],
             nodes=src["nodes"][1:4],accessors=[],bufferViews=[])
    for mesh in doc["meshes"]:
        prim=mesh["primitives"][0]
        prim.pop("material")
        for key,table in [(k,prim["attributes"]) for k in prim["attributes"]]+[("indices",prim)]:
            acc=src["accessors"][table[key]]
            view=src["bufferViews"][acc["bufferView"]].copy()
            start=28+n+view.get("byteOffset",0)
            block=bytearray(raw[start:start+view["byteLength"]])
            if key=="POSITION":
                for j in range(acc["count"]):
                    off=acc.get("byteOffset",0)+j*view.get("byteStride",12)+8
                    z=struct.unpack_from("<f",block,off)[0]
                    if z < -90: struct.pack_into("<f",block,off,z-165)
                acc["min"][2]-=165
            table[key]=len(doc["accessors"])
            acc["bufferView"]=len(doc["bufferViews"])
            view["byteOffset"]=len(data)
            data.extend(block)
            data.extend(bytes(-len(data)%4))
            doc["accessors"].append(acc)
            doc["bufferViews"].append(view)
    doc["buffers"]=[dict(byteLength=len(data))]
    head=json.dumps(doc).encode()
    head+=b" "*(-len(head)%4)
    path=root/"Saved/Passage.glb"
    path.write_bytes(struct.pack("<4sIII4s",b"glTF",2,28+len(head)+len(data),len(head),b"JSON")+head+struct.pack("<I4s",len(data),b"BIN\0")+data)
    task=u.AssetImportTask()
    task.filename=str(path)
    task.destination_path=folder
    task.automated=True
    task.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
meshes=[u.load_asset(p) for p in lib.list_assets(folder,recursive=True)]
meshes={m.get_name()[-2:]:m for m in meshes if isinstance(m,u.StaticMesh)}
u.log("SHOTO_MESHES "+str(meshes))
for a in actors.get_all_level_actors():
    name=a.get_actor_label()
    p=a.get_actor_location()
    if name.startswith("Matsukage_") and name[-2:].isdigit():
        a.tags=list(a.tags)+["RoadMat"+name[-2:]]
        if int(name[-2:])<3:
            comp=a.static_mesh_component
            mat=comp.get_material(0)
            comp.set_static_mesh(meshes[name[-2:]])
            comp.set_material(0,mat)
    if -7950<p.y<-7650 and abs(p.x)<500 and name.startswith(("Franja","Diagonal","Luz de obra","Obras","Soporte obra","TextRender")):
        actors.destroy_actor(a)
        continue
    if name.startswith(("Fondo túnel","Muro estacion","Barrera","Reflector","Aviso")) or (name.startswith("Baliza") and p.y>7800) or (name.startswith("Estribo") and abs(p.x)<500):
        actors.destroy_actor(a)
    elif p.y>10000 and name.startswith(("Torre","Antena","Piloto","Oficina")):
        a.set_actor_location(p+u.Vector(0,10500,0),False,False)
assert u.EditorLoadingAndSavingUtils.save_map(world,"/Game/Shoto/Matsukage_Tokyo")
u.log("SHOTO_CONNECTED")
