"""Street surfaces in centimetres, independent of the scaled road segment UVs."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary

def make(name):
    global mat,pos
    folder="/Game/Shoto/Acabados"
    path=folder+"/"+name
    mat=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    for key in ["used_with_instanced_static_meshes","used_with_nanite"]:
        mat.set_editor_property(key,True)
    pos=node(u.MaterialExpressionWorldPosition,-1300,0)

def node(kind,x,y,**args):
    result=edit.create_material_expression(mat,kind,x,y)
    for key,val in args.items(): result.set_editor_property(key,val)
    return result

def code(body,size,x,y,**sources):
    ins=[]
    for key in sources:
        pin=u.CustomInput()
        pin.set_editor_property("input_name",key)
        ins.append(pin)
    result=node(u.MaterialExpressionCustom,x,y,inputs=ins,code=body,
                output_type=getattr(u.CustomMaterialOutputType,"CMOT_FLOAT"+str(size)))
    for key,src in sources.items():
        assert edit.connect_material_expressions(src,"",result,key)
    return result

def out(src,prop):
    assert edit.connect_material_property(src,"",getattr(u.MaterialProperty,"MP_"+prop))

def save():
    edit.recompile_material(mat)
    assert lib.save_loaded_asset(mat,False)
    u.log("SURFACE_"+mat.get_name())

make("M_Ame")
uv=code("return P.xy / 340.;",2,-1050,0,P=pos)
def asphalt(suffix,y,kind):
    path="/Game/Shoto/Street/Matsukage/Textures/Asphalt026C_1K-JPG_"
    tex=node(u.MaterialExpressionTextureSample,-780,y,texture=lib.load_asset(path+suffix),sampler_type=kind)
    assert edit.connect_material_expressions(uv,"",tex,"UVs")
    return tex
base=asphalt("Color",-380,u.MaterialSamplerType.SAMPLERTYPE_COLOR)
normal=asphalt("NormalGL",360,u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
wet=code("""
float2 q=P.xy*.014;
float h=sin(q.x+.76*sin(q.y*1.21))+sin(q.y*.84-q.x*.42)+.44*sin(q.x*2.36+q.y*3.13);
return smoothstep(.15,1.45,h+(A.r-.13)*5.);
""",1,-540,0,P=pos,A=base)
out(code("return (.009+A.rgb*.41)*lerp(1.,.41,W);",3,-210,-320,A=base,W=wet),"BASE_COLOR")
out(code("return lerp(.245+saturate(A.r)*.41,.078,W);",1,-210,0,A=base,W=wet),"ROUGHNESS")
out(code("return normalize(float3(N.xy*lerp(.31,.035,W),1.));",3,-210,310,N=normal,W=wet),"NORMAL")
save()

make("M_Mosaic")
out(code("""
float2 uv=float2(P.x+P.y,P.z)/float2(24.,10.);
float2 id=floor(uv);
float2 edge=min(frac(uv),1.-frac(uv));
float2 seam=smoothstep(0.,max(.001,fwidth(uv)),edge-float2(.017,.045));
float n=frac(52.982*frac(dot(id,float2(.06711,.005837))));
float damp=.72+.16*sin(uv.x*.37+sin(uv.x*2.))+ .12*sin(uv.x*.04+uv.y*.07);
float fade=1.-smoothstep(.12,.8,max(fwidth(uv.x),fwidth(uv.y)));
return float3(.24,.202,.165)*damp*lerp(.84,(.42+.58*seam.x*seam.y)*(.66+n*.55),fade);
""",3,-350,0,P=pos),"BASE_COLOR")
out(node(u.MaterialExpressionConstant,-300,230,r=.42),"ROUGHNESS")
save()

make("M_Shutter")
out(code("""
float u=(P.x+P.y)*.09;
float shade=.74+.16*sin(u*.85+sin(u*2.))+.07*sin(u*3.);
float rib=frac(P.z/7.);
return float3(.19,.224,.25)*shade*(.43+.57*smoothstep(.02,.2,rib))*(.55+.45*saturate((P.z-40.)/80.));
""",3,-330,0,P=pos),"BASE_COLOR")
out(node(u.MaterialExpressionConstant,-300,210,r=.39),"ROUGHNESS")
out(node(u.MaterialExpressionConstant,-300,310,r=.53),"METALLIC")
save()

make("M_Showcase")
eye=node(u.MaterialExpressionCameraVectorWS,-1300,250)
out(code("""
float2 ray=V.xy/max(.43,max(abs(V.x),abs(V.y)));
float along=P.x+P.y;
float2 shelf=float2(along-82.*(ray.x+ray.y),P.z-82.*V.z);
float2 cell=floor(shelf/float2(13.,37.));
float2 f=frac(shelf/float2(13.,37.));
float n=frac(52.982*frac(dot(cell,float2(.06711,.005837))));
float3 ink=lerp(float3(.12,.31,.43),float3(.95,.17,.054),step(.56,n));
ink=lerp(ink,float3(.91,.82,.59),step(.72,n));
float3 ambient=lerp(float3(.85,.46,.18),float3(.29,.54,.68),step(.5,frac(floor(along/1800.)*.618)));
float pack=step(.08,f.x)*step(.12,f.y)*step(f.y,.52+.39*n);
float3 c=ambient*.33+ink*pack*(.38+.45*step(.37,f.y));
c=lerp(c,float3(.045,.036,.033),step(f.y,.08));
c=lerp(c,ambient*1.35,step(198.,shelf.y));
c+=ambient*4.1*step(229.,shelf.y)*step(shelf.y,237.);
return c*lerp(.52,1.,saturate((P.z-70.)/130.));
""",3,-350,0,P=pos,V=eye),"EMISSIVE_COLOR")
out(node(u.MaterialExpressionConstant3Vector,-300,190,constant=u.LinearColor(.025,.04,.05,1)),"BASE_COLOR")
out(node(u.MaterialExpressionConstant,-300,320,r=.115),"ROUGHNESS")
save()
