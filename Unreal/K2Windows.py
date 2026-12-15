"""Lightly smoked automotive windows. Only the greenhouse uses this finish."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
name="M_K2Windows"
folder="/Game/Shoto/Acabados"
path=folder+"/"+name
m=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(m)
m.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("two_sided",True)
m.set_editor_property("screen_space_reflections",True)
m.set_editor_property("translucency_lighting_mode",u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
def node(cls,x,y,**kwargs):
    n=edit.create_material_expression(m,cls,x,y)
    for k,v in kwargs.items():n.set_editor_property(k,v)
    return n
def output(n,prop):
    assert edit.connect_material_property(n,"",getattr(u.MaterialProperty,"MP_"+prop))
output(node(u.MaterialExpressionConstant3Vector,-340,-350,constant=u.LinearColor(.025,.058,.074,1)),"BASE_COLOR")
output(node(u.MaterialExpressionConstant,-340,-180,r=.115),"ROUGHNESS")
output(node(u.MaterialExpressionConstant,-340,-60,r=.57),"SPECULAR")
f=node(u.MaterialExpressionFresnel,-680,140)
a=node(u.MaterialExpressionLinearInterpolate,-340,140,const_a=.30,const_b=.68)
assert edit.connect_material_expressions(f,"",a,"Alpha")
output(a,"OPACITY")
# Cool environment fill at grazing angles, even outside the screen reflection buffer.
rv=node(u.MaterialExpressionReflectionVectorWS,-870,480)
pin=u.CustomInput()
pin.set_editor_property("input_name","Ray")
fill=node(u.MaterialExpressionCustom,-530,480,inputs=[pin],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
          code="return float3(.045,.083,.115)*(.14+.62*smoothstep(.05,.98,Ray.z));")
assert edit.connect_material_expressions(rv,"",fill,"Ray")
output(fill,"EMISSIVE_COLOR")
edit.recompile_material(m)
assert lib.save_loaded_asset(m,False)
u.log("K2_WINDOWS_OK")
