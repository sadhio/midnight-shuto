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
u.log("SHOTO_CABINA_OK")
