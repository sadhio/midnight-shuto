"""Layered physical finishes for panels separated by geometry."""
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
    # Evaluate in mesh centimetres so flecks and moulded grooves follow wheel rotation.
    rubber=name=="M_K2Rubber"
    if coat or rubber:
        local=edit.create_material_expression(m,u.MaterialExpressionPreSkinnedPosition,-1450,-280)
        pos=edit.create_material_expression(m,u.MaterialExpressionVertexInterpolator,-1200,-280)
        assert edit.connect_material_expressions(local,"",pos,"")

        def custom(pins,code,vector,x,y):
            n=edit.create_material_expression(m,u.MaterialExpressionCustom,x,y)
            inputs=[]
            for key in pins:
                pin=u.CustomInput()
                pin.set_editor_property("input_name",key)
                inputs.append(pin)
            n.set_editor_property("inputs",inputs)
            n.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1)
            n.set_editor_property("code",code)
            for key,src in pins.items():assert edit.connect_material_expressions(src,"",n,key)
            return n
        grain="""
float3 q=frac(floor(P*5.5)*float3(.1031,.1030,.0973));
q+=dot(q,q.yzx+33.33);
float g=frac((q.x+q.y)*q.z);
float pixel=max(length(ddx(P)),length(ddy(P)));
float fleck=(g-.5)*(1-smoothstep(.09,.46,pixel));
"""
        if coat:
            edge=edit.create_material_expression(m,u.MaterialExpressionFresnel,-930,100)
            color=custom(dict(P=pos,C=tone,F=edge),grain+"""
return C*(.92+.45*F+.34*fleck)+float3(.016,.021,.028)*F+max(fleck-.32,0)*.11;
""",True,-550,-350)
            finish=custom(dict(P=pos),grain+"""
return .135+.016*sin(P.x*1.37+sin(P.y*1.5))*cos(P.z*1.83+P.y)+.044*fleck;
""",False,-470,460)
        else:
            mask=custom(dict(P=pos),grain+"""
float radius=length(P.xz);
float y=abs(P.y);
float phase=atan2(P.z,P.x)*9.5492966;
float rib=abs(frac(phase+.085*y+.12*sign(P.y))-.5);
float aa=clamp(pixel*.14,.012,.12);
float cut=(1-smoothstep(.065-aa,.065+aa,rib))*smoothstep(1.,4.,y)*smoothstep(28.,31.,radius);
float rings=1-smoothstep(.06,.13+pixel*.3,min(abs(radius-23.3),abs(radius-28.2)));
float wall=smoothstep(10.,12.,y)*rings;
return (.5+.36*fleck+.32*wall-.46*cut)*(1-smoothstep(.42,1.8,pixel))+.5*smoothstep(.42,1.8,pixel);
""",False,-810,-390)
            color=custom(dict(C=tone,M=mask),"return C*(.22+2.1*M);",True,-490,-300)
            finish=custom(dict(M=mask),"return .82-.42*M;",False,-490,200)
        assert edit.connect_material_property(finish,"",u.MaterialProperty.MP_CUSTOM_DATA1 if coat else u.MaterialProperty.MP_ROUGHNESS)
    else:color=tone
    assert edit.connect_material_property(color,"",u.MaterialProperty.MP_BASE_COLOR)
    fields=[("METALLIC",metal),("ROUGHNESS",rough)]
    if coat: fields.append(("CUSTOM_DATA0",.97))
    for i,(prop,val) in enumerate(fields):
        if rubber and prop=="ROUGHNESS":continue
        n=edit.create_material_expression(m,u.MaterialExpressionConstant,-255,110+i*100)
        n.set_editor_property("r",val)
        assert edit.connect_material_property(n,"",getattr(u.MaterialProperty,"MP_"+prop))
    edit.recompile_material(m)
    assert lib.save_loaded_asset(m,False)
    u.log("K2_FINISH "+name)
