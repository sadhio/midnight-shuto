"""Satin trim and dimmable dashboard illumination for the right-hand-drive cabin."""
import unreal as u
assets=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
folder="/Game/Shoto/Acabados"
name="M_Cabina"
path=folder+"/"+name
if assets.does_asset_exist(path):
    mat=assets.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
mat.set_editor_property("used_with_instanced_static_meshes",True)
for i,(key,prop) in enumerate([("Tono","BASE_COLOR"),("Luz","EMISSIVE_COLOR"),("Grano","ROUGHNESS")]):
    scalar=i==2
    n=edit.create_material_expression(mat,u.MaterialExpressionScalarParameter if scalar else u.MaterialExpressionVectorParameter,-330,i*235)
    n.set_editor_property("parameter_name",key)
    n.set_editor_property("default_value",.68 if scalar else u.LinearColor(0,0,0,1))
    assert edit.connect_material_property(n,"",getattr(u.MaterialProperty,"MP_"+prop))
edit.recompile_material(mat)
assert assets.save_loaded_asset(mat,False)
name="M_Espejo"
path=folder+"/"+name
if assets.does_asset_exist(path):
    mat=assets.load_asset(path)
    edit.delete_all_material_expressions(mat)
else:
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided",True)
sample=edit.create_material_expression(mat,u.MaterialExpressionTextureSampleParameter2D,-400,40)
sample.set_editor_property("parameter_name","Trasera")
rt=assets.load_asset(folder+"/RT_Trasera") if assets.does_asset_exist(folder+"/RT_Trasera") else u.AssetToolsHelpers.get_asset_tools().create_asset("RT_Trasera",folder,u.TextureRenderTarget2D,u.TextureRenderTargetFactoryNew())
rt.set_editor_property("render_target_format",u.TextureRenderTargetFormat.RTF_RGBA16F)
assets.save_loaded_asset(rt,False)
sample.set_editor_property("texture",rt)
sample.set_editor_property("sampler_type",u.MaterialSamplerType.SAMPLERTYPE_COLOR)
assert edit.connect_material_property(sample,"RGB",u.MaterialProperty.MP_EMISSIVE_COLOR)
edit.recompile_material(mat)
assert assets.save_loaded_asset(mat,False)
u.log("SHOTO_CABINA_OK")
