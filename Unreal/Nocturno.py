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
               default_value=u.LinearColor(.18,.39,.88,1) if paint else u.LinearColor(.1,.1,.1,1))
    if paint:
        def texture(suffix,y,sampler):
            tex=lib.load_asset("/Game/Shoto/Street/Matsukage/Textures/kitsune_1990s_tuner_"+suffix)
            return node(u.MaterialExpressionTextureSample,-770,y,texture=tex,sampler_type=sampler)
        diffuse=texture("diffuse",0,u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        blend=node(u.MaterialExpressionMultiply,-350,-100)
        edit.connect_material_expressions(diffuse,"RGB",blend,"A")
        edit.connect_material_expressions(color,"",blend,"B")
        color=blend
        out(texture("normal",420,u.MaterialSamplerType.SAMPLERTYPE_NORMAL),"NORMAL")
    out(color,"BASE_COLOR")
    out(node(u.MaterialExpressionConstant,-210,210,r=.19 if paint else .28),"ROUGHNESS")
    out(node(u.MaterialExpressionConstant,-210,315,r=.38 if paint else .21),"METALLIC")
    save()
m=shader("M_Llovizna")
m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
out(node(u.MaterialExpressionConstant3Vector,-300,0,constant=u.LinearColor(.38,.56,.75,1)),"EMISSIVE_COLOR")
out(node(u.MaterialExpressionConstant,-300,200,r=.22),"OPACITY")
save()
u.log("SHOTO_SHADERS_OK")
