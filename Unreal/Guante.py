"""Generate a smooth fitted glove shell in centimetres, authored around the grip."""
from pathlib import Path
import json, math, struct
import unreal as u

# Wrist to knuckles. Each section gives X, centre Y/Z, thickness and half span.
sections=[
    (-10.3,2.9,-5.1,.08,.1),(-9.9,2.9,-5,2.5,3.0),(-8.3,2.8,-4.3,2.92,3.28),
    (-7.3,2.68,-3.55,2.63,3.32),(-6.4,2.53,-2.76,2.64,3.65),
    (-5.5,2.42,-1.84,2.74,4.06),(-4.4,2.26,-.91,2.69,4.29),
    (-3.25,2.39,-.23,2.42,4.27),(-2.1,2.79,.07,1.95,4.05),
    (-1.02,3.05,.14,1.53,3.96),(-.36,3.08,.2,1.09,3.63),(.04,3.1,.2,.06,2.7)]
def sample(t):
    k=min(int(t),len(sections)-2)
    f=t-k
    a,b,c,d=[sections[max(0,min(i,len(sections)-1))] for i in range(k-1,k+3)]
    return [v+.5*f*((w-u)+f*(2*u-5*v+4*w-x+f*(3*v-u-3*w+x))) for u,v,w,x in zip(a,b,c,d)]
def point(t,angle):
    x,y,z,r,h=sample(t)
    def soft(a): return math.copysign(abs(a)**.79,a)
    height=soft(math.sin(angle))
    y+=r*soft(math.cos(angle))-.24*height
    z+=h*height
    y+=.13*math.cos(z*3.18)*math.exp(-.48*(x+1.7)**2)*max(0,math.cos(angle))
    return (x*.01,z*.01,y*.01)
def sub(a,b): return [x-y for x,y in zip(a,b)]
def normal(a,b):
    v=[a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3)]
    length=math.sqrt(sum(x*x for x in v))
    return tuple(x/length for x in v)
pos,norm,uv,tri=[],[],[],[]
rows,cols=55,48
for i in range(rows+1):
    for j in range(cols+1):
        t=i/5
        a=j*math.tau/cols
        pos.append(point(t,a))
        norm.append(normal(sub(point(min(11,t+.01),a),point(max(0,t-.01),a)),sub(point(t,a+.01),point(t,a-.01))))
        uv.append((i/rows,j/cols))
        if i<rows and j<cols:
            k=i*(cols+1)+j
            tri.extend([k,k+cols+1,k+1,k+1,k+cols+1,k+cols+2])
data=bytearray()
doc=dict(asset=dict(version="2.0"),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(mesh=0,name="Palm")],
         meshes=[dict(name="Palm",primitives=[dict(attributes=dict(POSITION=0,NORMAL=1,TEXCOORD_0=2),indices=3)])],
         accessors=[],bufferViews=[])
for values,kind,fmt in [(pos,"VEC3","3f"),(norm,"VEC3","3f"),(uv,"VEC2","2f"),(tri,"SCALAR","I")]:
    start=len(data)
    for v in values: data.extend(struct.pack("<"+fmt,*((v,) if fmt=="I" else v)))
    doc["accessors"].append(dict(bufferView=len(doc["bufferViews"]),count=len(values),type=kind,componentType=5125 if fmt=="I" else 5126))
    doc["bufferViews"].append(dict(buffer=0,byteOffset=start,byteLength=len(data)-start))
doc["accessors"][0].update(min=list(map(min,zip(*pos))),max=list(map(max,zip(*pos))))
doc["buffers"]=[dict(byteLength=len(data))]
head=json.dumps(doc).encode()
head+=b" "*(-len(head)%4)
path=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"Palm.glb"
path.write_bytes(struct.pack("<4sIII4s",b"glTF",2,28+len(head)+len(data),len(head),b"JSON")+head+struct.pack("<I4s",len(data),b"BIN\0")+data)
task=u.AssetImportTask()
task.filename=str(path)
task.destination_path="/Game/Shoto/Interior"
task.automated=True
task.save=True
task.replace_existing=True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
for asset in task.imported_object_paths:
    obj=u.load_asset(asset)
    if isinstance(obj,u.StaticMesh): u.log("SHOTO_GLOVE "+asset+" "+str(obj.get_bounding_box()))
