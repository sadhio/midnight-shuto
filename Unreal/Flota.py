"""Original coachwork. Cross sections in cm, +X forward. Import as local static meshes."""
import unreal as u
from pathlib import Path
import math, struct, json

parts={}
def shell(name,rings):
    verts,indices=parts.setdefault(name,([],[]))
    start=len(verts)
    n=len(rings[0])
    for i,ring in enumerate(rings):
        for j,(x,y,z) in enumerate(ring):
            verts.append((x*.01,z*.01,y*.01))
            if i:
                a=start+(i-1)*n+j
                b=start+(i-1)*n+(j+1)%n
                indices.extend([a,a+n,b,b,a+n,b+n])
    for j in range(1,n-1):
        a=start+(len(rings)-1)*n
        indices.extend([start,start+j,start+j+1,a,a+j+1,a+j])

def ring(z,back,front,w,r):
    pts=[]
    for x,y,angle in [(front-r,w-r,0),(back+r,w-r,90),(back+r,r-w,180),(front-r,r-w,270)]:
        for j in range(6):
            a=math.radians(angle+18*j)
            pts.append((x+r*math.cos(a),y+r*math.sin(a),z))
    return pts

def panel(name,levels):
    shell(name,[ring(*row) for row in levels])

for kind,length,belt,roof,base,top in [
        ("Taxi",205,89,141,(-156,130),(-102,65)),
        ("Kei",166,96,178,(-161,142),(-155,108)),
        ("Saloon",205,84,130,(-163,139),(-89,52))]:
    L=length
    basew=81 if kind=="Kei" else 83
    panel(kind+"Body",[
        (21,-L+15,L-17,71,21),(25,-L+7,L-8,77,21),
        (39,-L+3,L-4,81,20),(52,-L,L,82,17),
        (59,-L,L,83,15),(belt-16,-L+1,L-2,83,15),
        (belt-9,-L+3,L-4,82,17),(belt-5,-L+6,L-10,81,19),
        (belt-1,base[0]-6,base[1]+9,basew-2,21),(belt,base[0],base[1],basew-4,22)])
    panel(kind+"Glass",[
        (belt-3,*base,basew-3,20),
        (belt+4,base[0]+3,base[1]-4,basew-4,18),
        (roof-8,*top,basew-13,17),(roof-4,top[0]+2,top[1]-2,basew-15,19)])
    panel(kind+"Body",[(roof-7,top[0]-2,top[1]+2,basew-12,19),
        (roof-4,top[0]-2,top[1]+2,basew-12,19),
        (roof-1,top[0]+2,top[1]-4,basew-16,21),
        (roof+1,top[0]+10,top[1]-12,basew-26,22)])
    for z in [39,55]:
        panel(kind+"Trim",[(z,-L-4,L+4,84,18),(z+3,-L-4,L+4,84,18)])
    # Both sides of the greenhouse with a tapered B pillar.
    for s in (-1,1):
        for j in (0,1,2):
            a,b=((base[0]+11,top[0]+9),(base[1]-11,top[1]-9),(-25,-29))[j]
            rings=[]
            for x,y,z in [(a,basew-5,belt-4),(b,basew-14,roof-4)]:
                rings.append([(x+dx,y*s+dy,z) for dx,dy in [(6,3),(-6,3),(-6,-3),(6,-3)]])
            shell(kind+("Trim" if j==2 else "Body"),rings)
    if kind=="Taxi":
        panel(kind+"Body",[(roof+2,-35,1,26,9),(roof+12,-32,-2,22,8)])
    if kind=="Saloon":
        panel(kind+"Body",[(belt-2,-204,-184,76,8),(belt+2,-207,-187,76,9)])

doc=dict(asset=dict(version="2.0"),scene=0,scenes=[dict(nodes=[])],nodes=[],meshes=[],accessors=[],bufferViews=[])
data=bytearray()
for name,(vertices,indices) in parts.items():
    i=len(doc["nodes"])
    doc["scenes"][0]["nodes"].append(i)
    doc["nodes"].append(dict(mesh=i,name=name))
    doc["meshes"].append(dict(name=name,primitives=[dict(attributes=dict(POSITION=2*i),indices=2*i+1)]))
    for values,ispos in [(vertices,True),(indices,False)]:
        offset=len(data)
        for v in values:
            data.extend(struct.pack("<fff",*v) if ispos else struct.pack("<I",v))
        acc=dict(bufferView=len(doc["bufferViews"]),componentType=5126 if ispos else 5125,
                 count=len(values),type="VEC3" if ispos else "SCALAR")
        if ispos: acc.update(min=list(map(min,zip(*vertices))),max=list(map(max,zip(*vertices))))
        doc["accessors"].append(acc)
        doc["bufferViews"].append(dict(buffer=0,byteOffset=offset,byteLength=len(data)-offset))
doc["buffers"]=[dict(byteLength=len(data))]
head=json.dumps(doc).encode()
head+=b" "*(-len(head)%4)
path=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"Fleet.glb"
path.write_bytes(struct.pack("<4sIII4s",b"glTF",2,28+len(head)+len(data),len(head),b"JSON")+head+struct.pack("<I4s",len(data),b"BIN\0")+data)
task=u.AssetImportTask()
task.filename=str(path)
task.destination_path="/Game/Shoto/Traffic"
task.automated=True
task.save=True
task.replace_existing=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
for asset in task.imported_object_paths:
    u.log("FLEET_ASSET "+asset)
