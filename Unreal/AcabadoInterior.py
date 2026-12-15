"""Generate original upholstery grain and refractive windscreen materials in UE."""
import unreal as u
assets=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
folder="/Game/Shoto/Acabados"
def begin(name):
    global m
    path=folder+"/"+name
    if assets.does_asset_exist(path):
        m=assets.load_asset(path)
        edit.delete_all_material_expressions(m)
    else:
        m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes",True)
def node(cls,x,y,**props):
    n=edit.create_material_expression(m,cls,x,y)
    for k,v in props.items(): n.set_editor_property(k,v)
    return n
def out(n,key):
    assert edit.connect_material_property(n,"",getattr(u.MaterialProperty,"MP_"+key))
def save():
    edit.recompile_material(m)
    assert assets.save_loaded_asset(m,False)
    u.log("SHOTO_FINISH "+m.get_name())
begin("M_Cuero")
m.set_editor_property("used_with_nanite",True)
uv=node(u.MaterialExpressionTextureCoordinate,-1100,0)
scale=node(u.MaterialExpressionScalarParameter,-1100,180,parameter_name="Escala",default_value=44.)
custom=node(u.MaterialExpressionCustom,-700,0)
inputs=[]
for key in ["Coords","Tiling"]:
    inp=u.CustomInput()
    inp.set_editor_property("input_name",key)
    inputs.append(inp)
custom.set_editor_property("inputs",inputs)
custom.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT1)
custom.set_editor_property("code","""
float2 q=Coords*Tiling;
float2 p=floor(q);
float2 f=frac(q);
float4 k=dot(p,float2(1,71))+float4(0,1,71,72);
float4 h=frac(sin(k)*43758.5453);
float2 s=f*f*(3-2*f);
float n=lerp(lerp(h.x,h.y,s.x),lerp(h.z,h.w,s.x),s.y);
float fade=saturate(1.0-length(fwidth(q))*.42);
float pore=smoothstep(.20,.44,length(f-.5));
return 1+fade*((n-.5)*.74-.18*pore);
""")
for n,key in [(uv,"Coords"),(scale,"Tiling")]:
    assert edit.connect_material_expressions(n,"",custom,key)
for i,(key,prop) in enumerate([("Tono","BASE_COLOR"),("Luz","EMISSIVE_COLOR"),("Grano","ROUGHNESS")]):
    scalar=i==2
    param=node(u.MaterialExpressionScalarParameter if scalar else u.MaterialExpressionVectorParameter,-760,230+i*210,
        parameter_name=key,default_value=.68 if scalar else u.LinearColor(0,0,0,1))
    mul=node(u.MaterialExpressionMultiply,-300,50+i*160)
    edit.connect_material_expressions(param,"",mul,"A")
    edit.connect_material_expressions(custom,"",mul,"B")
    out(mul,prop)
save()
for name,ior,opacity in [("M_Parabrisas",1.002,.024),("M_Gota",1.047,.17)]:
    begin(name)
    m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided",name=="M_Parabrisas")
    mode=next(k for k in dir(u.RefractionMode) if "INDEX" in k)
    m.set_editor_property("refraction_method",getattr(u.RefractionMode,mode))
    out(node(u.MaterialExpressionConstant,-360,300,r=ior),"REFRACTION")
    out(node(u.MaterialExpressionConstant,-360,180,r=opacity),"OPACITY")
    out(node(u.MaterialExpressionConstant3Vector,-360,-80,constant=u.LinearColor(.12,.24,.38,1) if ior>1.01 else u.LinearColor(.003,.006,.009,1)),"EMISSIVE_COLOR")
    save()
