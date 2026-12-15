"""Generate the street paint without the stationary car plate in Matsukage.glb."""
import unreal as u
import json, struct
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
raw=(root/"SourceArt/Matsukage.glb").read_bytes()
n=struct.unpack_from("<I",raw,12)[0]
src=json.loads(raw[20:20+n])
mesh=src["meshes"][5]
mesh["name"]="WhiteLines"
doc=dict(asset=src["asset"],scene=0,scenes=[dict(nodes=[0])],meshes=[mesh],
         nodes=[dict(mesh=0,name="WhiteLines")],accessors=[],bufferViews=[])
prim=mesh["primitives"][0]
prim.pop("material")
data=bytearray()
for key,table in [(k,prim["attributes"]) for k in prim["attributes"]]+[("indices",prim)]:
    acc=src["accessors"][table[key]].copy()
    view=src["bufferViews"][acc["bufferView"]].copy()
    start=28+n+view.get("byteOffset",0)
    block=raw[start:start+view["byteLength"]]
    offset=acc.get("byteOffset",0)
    if key=="POSITION":
        plate=set()
        for j in range(acc["count"]):
            x,y,z=struct.unpack_from("<fff",block,offset+j*view.get("byteStride",12))
            if abs(x+3.5)<.19 and abs(y-.65)<.09 and abs(z-14.96)<.02:
                plate.add(j)
        assert len(plate)==24
    if key=="indices":
        fmt="<"+{5123:"H",5125:"I"}[acc["componentType"]]
        indices=[x[0] for x in struct.iter_unpack(fmt,block[offset:offset+acc["count"]*struct.calcsize(fmt)])]
        keep=[]
        for j in range(0,len(indices),3):
            tri=indices[j:j+3]
            if plate.isdisjoint(tri): keep.extend(tri)
            else: assert plate.issuperset(tri)
        assert len(indices)-len(keep)==36
        block=b"".join(struct.pack(fmt,i) for i in keep)
        acc.update(count=len(keep),byteOffset=0,min=[min(keep)],max=[max(keep)])
    table[key]=len(doc["accessors"])
    acc["bufferView"]=len(doc["bufferViews"])
    view.update(byteOffset=len(data),byteLength=len(block))
    data.extend(block)
    data.extend(bytes(-len(data)%4))
    doc["accessors"].append(acc)
    doc["bufferViews"].append(view)
doc["buffers"]=[dict(byteLength=len(data))]
head=json.dumps(doc).encode()
head+=b" "*(-len(head)%4)
path=root/"Saved/WhiteLines.glb"
path.write_bytes(struct.pack("<4sIII4s",b"glTF",2,28+len(head)+len(data),len(head),b"JSON")+head+struct.pack("<I4s",len(data),b"BIN\0")+data)
task=u.AssetImportTask()
task.filename=str(path)
task.destination_path="/Game/Shoto/Paint"
task.automated=True
task.save=True
task.replace_existing=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
u.log("SHOTO_PAINT "+str(task.imported_object_paths))
