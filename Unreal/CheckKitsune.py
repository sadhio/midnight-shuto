"""Check KitsuneII.glb using the Python standard library, without starting the editor."""
from pathlib import Path
import json
import math
import struct

raw=(Path(__file__).resolve().parent/"Saved/KitsuneII.glb").read_bytes()
magic,version,length,n,kind=struct.unpack_from("<4sIII4s",raw)
assert magic==b"glTF" and version==2 and length==len(raw) and kind==b"JSON"
doc=json.loads(raw[20:20+n])
assert {m["name"] for m in doc["meshes"]}=={"Coach","Glazing","Tyres","Rolling","Seals","Dash","Buckets","Stitch","Windows","Driver","Helmet","Lip","Spokes"}

def values(index,fmt):
    acc=doc["accessors"][index]
    view=doc["bufferViews"][acc["bufferView"]]
    start=28+n+view["byteOffset"]
    data=list(struct.iter_unpack(fmt,raw[start:start+view["byteLength"]]))
    assert len(data)==acc["count"]
    return data

for mesh in doc["meshes"]:
    name=mesh["name"]
    prim=mesh["primitives"][0]
    points=values(prim["attributes"]["POSITION"],"<fff")
    normals=values(prim["attributes"]["NORMAL"],"<fff")
    indices=values(prim["indices"],"<I")
    assert len(points)==len(normals) and len(indices)%3==0
    assert all(math.isfinite(x) for p in points for x in p)
    assert all(abs(math.hypot(*n)-1)<1e-5 for n in normals)
    assert all(i<len(points) for i, in indices)
    for i in range(0,len(indices),3):
        a,b,c=[points[j] for j, in indices[i:i+3]]
        u,v,w=[x-y for x,y in zip(b,a)]
        x,y,z=[x-y for x,y in zip(c,a)]
        assert math.hypot(v*z-w*y,w*x-u*z,u*y-v*x)>1e-12,(name,i)
    # GLB axes are forward, up, right. Keep helmet inside roof on the RHD side.
    if name in ("Helmet","Driver"):
        assert all(0<right<.7 and .32<up<1.27 for _,up,right in points),name
    if name in ("Lip","Spokes"):
        radii=[math.hypot(x,z) for x,z,y in points]
        assert all(0<y<.045 for x,z,y in points),name
        assert .19<max(radii)<.225 and min(radii)>.039,name
    if name=="Rolling":
        assert abs(max(math.hypot(x,z) for x,z,y in points)-.32)<1e-5
    print(name,len(points),"vertices",len(indices)//3,"triangles")
