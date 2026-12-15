"""Uniform physical finishes for panels separated by geometry."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
folder="/Game/Shoto/Acabados"
for name,c,metal,rough,coat in [
    ("M_K2Paint",(.016,.064,.22),.51,.36,.15),
    ("M_K2Glass",(.006,.013,.018),.12,.105,0),
    ("M_K2Rubber",(.012,.014,.016),0,.63,0),
    ("M_K2Trim",(.019,.022,.025),.26,.32,0)]:
    path=folder+"/"+name
    m=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(m)
    m.set_editor_property("used_with_nanite",True)
    m.set_editor_property("used_with_instanced_static_meshes",True)
    if coat: m.set_editor_property("shading_model",u.MaterialShadingModel.MSM_CLEAR_COAT)
    tone=edit.create_material_expression(m,u.MaterialExpressionVectorParameter,-430,-120)
    tone.set_editor_property("parameter_name","Tono")
    tone.set_editor_property("default_value",u.LinearColor(*c,1))
    assert edit.connect_material_property(tone,"",u.MaterialProperty.MP_BASE_COLOR)
    fields=[("METALLIC",metal),("ROUGHNESS",rough)]
    if coat: fields.extend([("CUSTOM_DATA0",.94),("CUSTOM_DATA1",coat)])
    for i,(prop,val) in enumerate(fields):
        n=edit.create_material_expression(m,u.MaterialExpressionConstant,-255,110+i*100)
        n.set_editor_property("r",val)
        assert edit.connect_material_property(n,"",getattr(u.MaterialProperty,"MP_"+prop))
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log("K2_FINISH "+name)
