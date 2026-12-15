"""Project-local shaders for enamel, traffic and world-space rain."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
folder="/Game/Shoto/Acabados"
def shader(name):
    path=folder+"/"+name
    if lib.does_asset_exist(path):
        m=lib.load_asset(path)
        edit.delete_all_material_expressions(m)
    else:
        m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    m.set_editor_property("used_with_instanced_static_meshes",True)
    return m
def node(kind,x,y,**args):
    n=edit.create_material_expression(m,kind,x,y)
    for k,v in args.items(): n.set_editor_property(k,v)
    return n
def out(n,prop):
    assert edit.connect_material_property(n,"",getattr(u.MaterialProperty,"MP_"+prop))
def save():
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
for paint in [True,False]:
    m=shader("M_Indigo" if paint else "M_Esmalte")
    m.set_editor_property("used_with_nanite",True)
    color=node(u.MaterialExpressionVectorParameter,-700,-300,parameter_name="Tono",
               default_value=u.LinearColor(.021,.103,.372,1) if paint else u.LinearColor(.1,.1,.1,1))
    if paint:
        def texture(suffix,y,sampler):
            tex=lib.load_asset("/Game/Shoto/Street/Matsukage/Textures/kitsune_1990s_tuner_"+suffix)
            return node(u.MaterialExpressionTextureSample,-770,y,texture=tex,sampler_type=sampler)
        diffuse=texture("diffuse",0,u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        # The atlas also contains glass and trim. Isolate the blue lacquer in linear RGB.
        m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_CLEAR_COAT)
        def layer(body,size,y,**sources):
            pins=[]
            for key in sources:
                pin=u.CustomInput()
                pin.set_editor_property("input_name",key)
                pins.append(pin)
            result=node(u.MaterialExpressionCustom,-340,y,inputs=pins,code=body,
                        output_type=getattr(u.CustomMaterialOutputType,"CMOT_FLOAT"+str(size)))
            for key,src in sources.items():
                assert edit.connect_material_expressions(src,"",result,key)
            return result
        paintmask=layer("return smoothstep(.035,.19,C.b-C.r*1.32);",1,-530,C=diffuse)
        glass=layer("return (1.-B)*smoothstep(.052,.17,C.r);",1,-420,B=paintmask,C=diffuse)
        color=layer("""
float3 base=lerp(C.rgb*.21,float3(.007,.013,.019),G);
float3 enamel=T.rgb*(.19+.38*saturate(C.b));
return lerp(base,enamel,B);
""",3,-230,C=diffuse,B=paintmask,G=glass,T=color)
        normal=texture("normal",420,u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        out(layer("return normalize(float3(N.xy*lerp(.54,.13,max(B,G)),1.));",3,510,N=normal,B=paintmask,G=glass),"NORMAL")
        out(layer("return lerp(lerp(.51,.115,G),.31,B);",1,30,B=paintmask,G=glass),"ROUGHNESS")
        out(layer("return .055+.67*B;",1,150,B=paintmask),"METALLIC")
        out(layer("return max(B,G)*.98;",1,270,B=paintmask,G=glass),"CUSTOM_DATA0")
        out(layer("return lerp(.126,.072,G);",1,390,G=glass),"CUSTOM_DATA1")
    else:
        out(node(u.MaterialExpressionConstant,-210,210,r=.28),"ROUGHNESS")
        out(node(u.MaterialExpressionConstant,-210,315,r=.21),"METALLIC")
    out(color,"BASE_COLOR")
    save()
    if paint and u.SystemLibrary.get_command_line().find("KitsuneOnly")>=0:
        break
if "KitsuneOnly" not in u.SystemLibrary.get_command_line():
    m=shader("M_Llovizna")
    m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    out(node(u.MaterialExpressionConstant3Vector,-300,0,constant=u.LinearColor(.38,.56,.75,1)),"EMISSIVE_COLOR")
    out(node(u.MaterialExpressionConstant,-300,200,r=.22),"OPACITY")
    save()
    u.log("SHOTO_SHADERS_OK")
