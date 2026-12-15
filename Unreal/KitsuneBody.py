"""Kitsune II. Dimensions in cm. X points forward, Z is measured from the road."""
from pathlib import Path
from math import sin,cos,pi,sqrt,exp
import struct,json
parts={}
PAINT,GLASS,TRIM,RUBBER="Coach","Glazing","Seals","Tyres"
def mix(a,b,t): return a+(b-a)*t
def steps(n): return [i/n for i in range(n+1)]
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return tuple(a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3))
def unit(v):
    d=sqrt(dot(v,v))
    assert d>1e-10,v
    return tuple(x/d for x in v)
def shape(p):
    x,y,z=p
    # Plan-view corner radii and the roll below the front and rear bumpers.
    end=max(0,min(1,(abs(x)-152)/40))
    corner=max(0,(abs(y)-36)/40)
    cut=(10 if x>0 else 6)*corner**2+max(0,(37-z)/27)**2*3
    if x>0:
        # Sweep the bumper around the wings and turn the bonnet down into the grille.
        bow=3.5*(abs(y)/75)**2+4.5*corner**3
        cut+=bow+max(0,(z-48)/22)**2*6.3
        z-=end*end*(1.6+1.7*corner)*max(0,min(1,(z-46)/22))
        if z<52:cut+=1.6*(1-cos((z-43)*.18))
    if z>96:return p
    return x-(1 if x>0 else -1)*cut*end**2,y,z
def patch(name,us,vs,point,normal):
    verts,normals,idx=parts.setdefault(name,([],[],[]))
    base=len(verts)
    w=len(vs)
    grid=[[shape(point(i,j)) for j in vs] for i in us]
    for i,row in enumerate(grid):
        for j,p in enumerate(row):
            di=sub(grid[min(i+1,len(us)-1)][j],grid[max(i-1,0)][j])
            dj=sub(row[min(j+1,w-1)],row[max(j-1,0)])
            n=unit(cross(di,dj))
            ref=normal(us[i],vs[j]) if callable(normal) else normal
            flip=dot(n,ref)<0
            if flip:n=tuple(-v for v in n)
            verts.append((p[0]/100,p[2]/100,p[1]/100))
            normals.append((n[0],n[2],n[1]))
            if i and j:
                k=base+i*w+j
                face=[k-w-1,k-w,k,k-w-1,k,k-1]
                idx.extend(face[::-1] if flip else face)

def box(name,center,size):
    for a in range(3):
        for s in (-1,1):
            def pt(i,j):
                t=[s,i,j]
                return tuple(center[k]+size[k]*t[(k-a)%3]*.5 for k in range(3))
            axis=lambda k:[2*t-1 for t in steps(max(1,int(size[k%3]/6)))] if abs(center[0])>165 else [-1,1]
            patch(name,axis(a+1),axis(a+2),pt,tuple(s if k==a else 0 for k in range(3)))

def line(name,points,r):
    # Polygonal tube running along each shut line.
    frames=[]
    for i,p in enumerate(points):
        t=unit(sub(points[min(i+1,len(points)-1)],points[max(i-1,0)]))
        u=unit(cross(t,frames[-1][1] if frames else ((0,0,1) if abs(t[2])<.9 else (0,1,0))))
        frames.append((u,unit(cross(u,t))))
    def radial(i,a):
        return tuple(x*cos(a)+y*sin(a) for x,y in zip(*frames[i]))
    patch(name,range(len(points)),[i*pi/4 for i in range(9)],
          lambda i,a:tuple(x+y*r for x,y in zip(points[i],radial(i,a))),radial)

def width(x):return 89+10*exp(-((x+111)/41)**2)+9*exp(-((x-113)/39)**2)-.00009*x*x
def belt(x):return 84-.035*x-.00021*x*x+4*exp(-((x+170)/55)**2)
def shoulder(x):return belt(x)-8
def corner(x):return 13*max(0,(abs(x)-163)/29)**2
def wing(x,z):
    t=(z-12)/(shoulder(x)-12)
    return width(x)-corner(x)-4.6*(1-t)**2-1.9*exp(-((t-.88)/.048)**2)
def lower(x):
    d=min(abs(x+111),abs(x-113))
    return 32+sqrt(max(0,36**2-d*d)) if d<=36 else max(12,32-(d-36)*10)
xs=sorted(set(range(-192,193,2))|{k+d for k in (-111,113) for d in (-35.95,-35.8,-35.5,35.5,35.8,35.95,-38,-37,-36,-35,35,36,37,38)})
def deck(x,t):
    z=belt(x)+2.4*(1-t*t)
    return x,(width(x)-corner(x)-8)*t,z
# Cut through the deck at the window sills. Preserve the hood and parcel shelf.
for stations in ([x for x in xs if x<=-114],[x for x in xs if x>=62]):
    patch(PAINT,stations,[mix(-1,1,t) for t in steps(40)],deck,(0,0,1))
for s in (-1,1):
    def sill(x,v):
        t=mix(73/(width(x)-8),1,v)
        return deck(x,s*t)
    patch(PAINT,[x for x in xs if -114<=x<=62],steps(5),sill,(0,0,1))
for side in (-1,1):
    def sidepoint(x,z):return x,side*wing(x,z),z
    patch(PAINT,xs,steps(27),lambda x,v:sidepoint(x,mix(lower(x),shoulder(x),v)),(0,side,0))
    def roll(x,a):
        y=width(x)-corner(x)-8
        return x,side*(y+8*sin(a)),shoulder(x)+8*cos(a)
    patch(PAINT,xs,[t*pi/2 for t in steps(10)],roll,lambda x,a:(0,side*sin(a),cos(a)))
    for axle in (-111,113):
        path=[x for x in xs if abs(x-axle)<=38]
        patch(TRIM,path,[0,1],lambda x,t:(x,side*(wing(x,lower(x))-t*21),lower(x)),(0,0,-1))
        # Folded fender flange: recessed return, highlight and flush outer edge.
        def flange(x,k):
            d=x-axle
            h=max(0,lower(x)-32)
            run,rise=[(0,-1.2),(.25,.72),(1.6,1.08),(2.9,.12),(3.6,-.2)][k]
            u=x+run*d/36
            z=lower(x)+run*h/36
            return u,side*(wing(u,z)+rise),z
        patch(PAINT,path,range(5),flange,(0,side,0))
        line(TRIM,[flange(x,0) for x in path],.36)
    # Sill extrusion and panel gaps follow the curved skin.
    box(TRIM,(1,side*87,11),(148,9,5))
    box(PAINT,(1,side*87,15),(146,8,5))
    for x in (-56,58):
        seam=[sidepoint(x+3*(1-t),mix(18,shoulder(x),t)) for t in steps(26)]
        seam.extend(roll(x,(1-t)*pi/2) for t in steps(8)[1:])
        line(TRIM,seam,.31)
    line(TRIM,[sidepoint(x,18) for x in range(-53,62,2)],.33)
    line(TRIM,[deck(x,side*.76) for x in range(76,193,2)],.36)
    line(PAINT,[deck(x,side*(.42+.001*(x-76))) for x in range(76,183,2)],.61)
    line(TRIM,[deck(x,side*.83) for x in range(-192,-122,2)],.36)
    for sign in (-1,1):
        line(TRIM,[sidepoint(sign*x,49.8) for x in range(146,193)],.28)
    line(TRIM,[deck(76,side*.76*t) for t in steps(18)],.28)
    line(TRIM,[deck(-122,side*.83*t) for t in steps(18)],.28)
    cushion_path=[sidepoint(-39+14*t,69+.65*sin(pi*t)) for t in steps(12)]
    line(TRIM,cushion_path,1.6)
    line(PAINT,[(x,y+side*1.28,z+.5) for x,y,z in cushion_path],.76)
    box(TRIM,(40,side*88,87),(12,16,4))
    # Rounded aerodynamic mirrors.
    patch(TRIM,[i*pi/12 for i in range(25)],[(t-.5)*3.09 for t in steps(12)],
          lambda a,b:(41+7*cos(a)*cos(b),side*(99+11*sin(a)*cos(b)),90+5*sin(b)),
          lambda a,b:(cos(a)*cos(b),side*sin(a)*cos(b),sin(b)))
    box(GLASS,(35,side*99,90),(1,14,5))
WINDOW="Windows"
# Upper cabin, raked pillars and separately shaded side, rear and front glass.
def pane(t,v):
    rear=mix(-130,-68,v)
    front=mix(78,14,v)
    x=mix(rear,front,t)
    z=mix(belt(x)-.6,129+2*sin(t*pi),v)
    return (x,mix(77,61,v)+1.4*sin(v*pi),z)
for side in (-1,1):
    def flank(t,v):
        x,y,z=pane(t,v)
        return x,side*y,z
    for a,b,mat in [(0,.135,PAINT),(.135,.16,TRIM),(.16,.432,WINDOW),(.432,.467,TRIM),(.467,.97,WINDOW),(.97,1,PAINT)]:
        patch(mat,[mix(a,b,t) for t in steps(18)],steps(18),flank,(0,side,0))
    for v in (0,.99):line(TRIM,[flank(t,v) for t in steps(34)],1.12)
    for t in (.14,.978):line(TRIM,[flank(t,v) for v in steps(14)],.76)
    def screen(t,v):
        x,y,z=pane(1 if side==1 else 0,v)
        return x+side*(1-t*t)*mix(6,2,v),t*y,z+(1-t*t)*(2+1.3*v)
    patch(WINDOW,[t*2-1 for t in steps(40)],steps(20),screen,(side,0,1))
    for edge in (-1,1):line(PAINT,[screen(edge,t) for t in steps(18)],2.35)
    for v in (0,1):line(TRIM,[screen(t*2-1,v) for t in steps(32)],1.12)
patch(PAINT,steps(30),[2*t-1 for t in steps(32)],lambda a,b:(mix(-68,14,a)+(2*a-1)*2*(1-b*b),61*b,129+2*sin(pi*a)+3.3*(1-b*b)),(0,0,1))
# Exterior-visible cockpit. Coordinates match the right-hand driver's camera.
PAD,SEAT,ACCENT="Dash","Buckets","Stitch"
def cushion(mat,center,radii,tilt=0):
    def point(a,b):
        x,y,z=cos(a)*cos(b),sin(a)*cos(b),sin(b)
        def rounded(t):return (-1 if t<0 else 1)*abs(t)**.57
        return (center[0]+radii[0]*rounded(x)-tilt*rounded(z),
                center[1]+radii[1]*rounded(y),center[2]+radii[2]*rounded(z))
    patch(mat,[2*pi*t for t in steps(28)],[(t-.5)*3.13 for t in steps(18)],point,
          lambda a,b:(cos(a)*cos(b),sin(a)*cos(b),sin(b)))
# Dark inner shell prevents the single-sided roof and doors disappearing through glass.
box(PAD,(-24,0,30),(180,149,6))
box(PAD,(-25,0,128.4),(83,120,1.4))
box(PAD,(-111,0,57),(8,145,55))
box(PAD,(-101,0,82),(31,145,4))
for side in (-1,1):
    box(PAD,(-26,side*73,56),(179,5,52))
    box(SEAT,(-18,side*70,68),(85,3,10))
    line(PAD,[(12,side*63,126),(76,side*75,81)],2.5)
    line(PAD,[(-67,side*62,127),(-125,side*75,85)],3)
    line(PAD,[(-30,side*62,127),(-37,side*75,85)],2.5)
    y=side*36
    cushion(PAD,(-19,y,46),(28,25,8))
    cushion(PAD,(-45,y,77),(6.5,24,31),6)
    cushion(SEAT,(-39,y,79),(5,18,25),5)
    for k in (-1,1):
        cushion(SEAT,(-38,y+k*19,80),(9,6,24),6)
        line(ACCENT,[(-28,y+k*16,60),(-32,y+k*16,84),(-38,y+k*16,98)],.39)
        line(TRIM,[(-50,y+k*8,100),(-53,y+k*8,115)],1.25)
    cushion(PAD,(-53,y,113),(6.8,16,10),1.7)
    cushion(SEAT,(-47,y,113),(2,13.7,8),1.7)
    line(ACCENT,[(-45,y-8,113),(-45,y+8,113)],.63)
    # Rear speakers, deck and belts.
    cushion(TRIM,(-101,y,84),(10,17,2.4))
    line(PAD,[(-47,y+side*22,103),(-34,y+side*23,70)],2)
    line(PAD,[(-29,side*65,121),(-29,side*73,80)],1.9)
cushion(PAD,(47,0,72),(28,73,10))
cushion(PAD,(26,36,81),(17,25,9))
box(PAD,(8,0,51),(72,21,21))
line(TRIM,[(7,0,58),(6,0,73)],1.7)
cushion(SEAT,(6,0,75),(3.1,3.1,4))
# Interior rear-view mirror and sun shields.
line(TRIM,[(21,0,124),(20,0,115)],1.25)
cushion(TRIM,(20,0,115),(2.5,13,4))
for s in (-1,1):box(PAD,(10,s*34,125),(15,37,2))
# Three-spoke steering wheel, driver on +Y.
def rim(a,r=17.6):
    return (-1+sin(a)*r*.32,36+cos(a)*r,90+sin(a)*r*.947)
line(PAD,[rim(t*2*pi) for t in steps(64)],1.66)
line(ACCENT,[rim(pi*.5-.05),rim(pi*.5+.05)],1.78)
for a in (.12,pi-.12,pi*1.5):
    line(TRIM,[rim(a,3),rim(a,17)],1.54)
line(PAD,[(-1,36,90),(23,36,80)],5.2)
cushion(PAD,(-2,36,90),(4,7,6))
# Seated driver with pearl helmet, wraparound visor and harness.
SUIT="Driver"
cushion(SUIT,(-24,36,77),(10,17,22),4)
for sign in (-1,1):
    y=36+sign*16
    cushion(SUIT,(-24,y,90),(7,6,7))
    elbow=(-18,y+sign*4,77)
    hand=rim(.32 if sign==1 else pi-.32)
    line(SUIT,[(-26,y,91),elbow,(-13,y+sign*4,82),hand],4.4)
    cushion(SUIT,elbow,(4.6,4.6,5))
    cushion(TRIM,hand,(4,3.6,5.2))
    line(ACCENT,[(hand[0]-3,hand[1],hand[2]-3),hand],1.4)
    line(SEAT,[(-28,y-sign*6,98),(-18,y-sign*7,91),(-13,36+sign*4,69)],2)
    cushion(SUIT,(-7,36+sign*9,57),(23,8,7))
cushion(TRIM,(-26,36,98),(8,8,6))
cushion("Helmet",(-26,36,111),(13,11.7,13))
cushion(GLASS,(-18,36,112),(7,11.9,5.4))
for sign in (-1,1):
    cushion(TRIM,(-24,36+sign*11.8,112),(2,.7,2))
    line(SEAT,[(-36,36+sign*9,107),(-26,36+sign*11.8,106),(-15,36+sign*9,105)],.66)
# Rear demister lines are fixed to the inside of the raked backlight.
for v in (.2,.32,.44,.56,.68,.8):
    x,y,z=pane(0,v)
    line(TRIM,[(x-(1-t*t)*mix(6,2,v)+.22,t*y,z+(1-t*t)*(2+1.3*v)) for t in [mix(-.92,.92,q) for q in steps(20)]],.085)
# Fascias carry the optics separately, leaving sharp cut lines around the bumpers.
for side in (-1,1):
    x=192*side
    w=width(x)-corner(x)
    def end(t,v):
        y=t*w
        z=belt(x)+2.4*(1-min(1,abs(y)/(w-8))**2)
        if abs(y)>w-8:z+=sqrt(max(0,64-(abs(y)-w+8)**2))-8
        return x,y,mix(12,z,v)
    patch(PAINT,[2*t-1 for t in steps(72)],steps(12),end,(side,0,0))
    if side>0:
        # Rounded splitter lip. Each point follows the same plan curvature as the fascia.
        for z,r in ((11,2.2),(47,1.45)):
            line(TRIM if z==11 else PAINT,[(195,mix(-w,w,t),z) for t in steps(48)],r)
    else:
        box(TRIM,(x,0,11),(10,2*w+1,4))
    if side<0:box(PAINT,(x,0,45),(6,2*w,9))
    else:
        patch(PAINT,steps(56),steps(14),lambda t,v:(192+4*sin(v*pi),mix(-w,w,t),39+11*v),(1,0,0))
    box(TRIM,(x,0,50),(6,2*w-2,1.15))
    if side<0:continue
    box(TRIM,(x,0,30),(2,85,23))
    for y in (-58,58):box(TRIM,(x,y,30),(3,19,17))
    for z in range(20,41,3):box(TRIM,(x+side*2,0,z),(1.2,81,.86))
box(GLASS,(-193,0,75),(2.8,144,22))
box(TRIM,(-194,0,75),(2,51,4))
box(TRIM,(193,0,60),(3,141,15))
for s in (-1,1):
    box(GLASS,(194.6,53*s,60),(1.4,38,12))
    box(TRIM,(194.4,31*s,60),(1.4,2.5,13))
    box(TRIM,(-193.6,54*s,34),(3,30,6))
    box(TRIM,(2,87*s,17),(144,8,1))
    for axle in (-111,113):
        patch(RUBBER,steps(38),[0,1],lambda t,v:(axle+37*cos(pi*t),s*74,mix(13,32+37*sin(pi*t),v)),(0,s,0))
    line(TRIM,[(-169,58*s,87),(-162,47*s,116)],1.1)
    line(TRIM,[(52,82*s,82),(40,94*s,90)],1.65)
for d in (-.41,.41):
    path=[screen(d-.35+.70*t,.086+.02*t) for t in steps(14)]
    line(TRIM,[(x+.6,y,z+.65) for x,y,z in path],.74)
    x,y,z=path[7]
    line(TRIM,[(x+1,y,z+.8),(x+5,y-18,z-2.3),(x+7,y-25,z-4)],.86)
for z in (55,59,63):box(TRIM,(195,0,z),(2,55,1.3))
box(RUBBER,(0,0,15),(380,145,6))
# Rear aerofoil with a shallow camber and vertical end plates.
for s in (-1,1):
    box(TRIM,(-160,46*s,102),(7,3,34))
    box(TRIM,(-161,46*s,87),(18,7,3))
    box(TRIM,(-160,90*s,116),(31,2,17))
box(TRIM,(-160,0,118),(29,181,3))
box(TRIM,(-173,0,120),(3,181,3))
# Tyre cross section revolves around local Y. Its pivot is on the suspension.
section=[(-12,21),(-12.4,24),(-12,28),(-11,30),(-9,31.5),(-7,32)]
for y in (-6,-2,2,6):section.extend([(y-.42,32),(y-.31,31.4),(y+.31,31.4),(y+.42,32)])
section+= [(7,32),(9,31.5),(11,30),(12,28),(12.4,24),(12,21),(-12,21)]
for j in range(len(section)-1):
    y,r=section[j];ny,nr=section[j+1]
    patch("Rolling",[t*2*pi for t in steps(72)],[0,1],
          lambda a,t:(mix(r,nr,t)*cos(a),mix(y,ny,t),mix(r,nr,t)*sin(a)),
          lambda a,t:((ny-y)*cos(a),r-nr,(ny-y)*sin(a)))
# Turned outer lip and concave split spokes, local +Y faces out.
def lathe(name,profile):
    for (r,y),(nr,ny) in zip(profile,profile[1:]):
        patch(name,[2*pi*t for t in steps(96)],[0,1],
              lambda a,t:(mix(r,nr,t)*cos(a),mix(y,ny,t),mix(r,nr,t)*sin(a)),
              lambda a,t:((y-ny)*cos(a),nr-r,(y-ny)*sin(a)))
lathe("Lip",[(18.8,.3),(19.2,2.9),(20.6,3.4),(20.9,4),(21.7,4),(22.1,3.55),(22,1)])

for j in range(5):
    a=pi*(.05+.4*j)
    for sign in (-1,1):
        def spoke(t,b):
            r=4+15.7*t
            w=sign*(.94+3.2*t*t)+(.96-.26*t)*cos(b)
            return r*cos(a)-w*sin(a),1.5+1.65*t*t+.74*sin(b),r*sin(a)+w*cos(a)
        patch("Spokes",steps(16),[2*pi*t for t in steps(12)],spoke,
              lambda t,b:(-sin(a)*cos(b),sin(b),cos(a)*cos(b)))
doc=dict(asset=dict(version="2.0"),scene=0,scenes=[dict(nodes=[])],nodes=[],meshes=[],accessors=[],bufferViews=[])
data=bytearray()
for name,(verts,normals,indices) in parts.items():
    i=len(doc["nodes"])
    doc["scenes"][0]["nodes"].append(i)
    doc["nodes"].append(dict(mesh=i,name=name))
    doc["meshes"].append(dict(name=name,primitives=[dict(attributes=dict(POSITION=3*i,NORMAL=3*i+1),indices=3*i+2)]))
    for values in [verts,normals,indices]:
        vec=values is not indices
        offset=len(data)
        for v in values:data.extend(struct.pack("<fff",*v) if vec else struct.pack("<I",v))
        acc=dict(bufferView=len(doc["bufferViews"]),componentType=5126 if vec else 5125,count=len(values),type="VEC3" if vec else "SCALAR")
        if values is verts:acc.update(min=list(map(min,zip(*verts))),max=list(map(max,zip(*verts))))
        doc["accessors"].append(acc)
        doc["bufferViews"].append(dict(buffer=0,byteOffset=offset,byteLength=len(data)-offset))
doc["buffers"]=[dict(byteLength=len(data))]
head=json.dumps(doc).encode()
head+=b" "*(-len(head)%4)
path=Path(__file__).resolve().parent/"Saved/KitsuneII.glb"
path.write_bytes(struct.pack("<4sIII4s",b"glTF",2,28+len(head)+len(data),len(head),b"JSON")+head+struct.pack("<I4s",len(data),b"BIN\0")+data)
if "unreal" in __import__("sys").modules:
    import unreal as u
    task=u.AssetImportTask()
    task.filename=str(path)
    task.destination_path="/Game/Shoto/K2"
    task.automated=True
    task.save=True
    task.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    for asset in task.imported_object_paths:u.log("K2_IMPORTED "+asset)
