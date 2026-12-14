"""Enable Nanite on project-local parents without changing engine resources."""
import unreal as u
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
parents = {}
def localize(original):
    if original in parents:
        return parents[original]
    local_path = "/Game/Shoto/Acabados/Local_"+original.get_name()
    if original.get_path_name().startswith("/Game/"):
        local = original
    elif assets.does_asset_exist(local_path):
        local = assets.load_asset(local_path)
    else:
        local = assets.duplicate_asset(original.get_path_name(),local_path)
    if isinstance(local,u.Material):
        local.set_editor_property("used_with_nanite",True)
        local.set_editor_property("used_with_instanced_static_meshes",True)
        edit.recompile_material(local)
    else:
        edit.set_material_instance_parent(local,localize(original.get_editor_property("parent")))
        edit.update_material_instance(local)
    assets.save_loaded_asset(local,False)
    parents[original]=local
    return local

for path in assets.list_assets("/Game/Shoto", recursive=True):
    if "/Materials/" not in path:
        continue
    instance = u.load_asset(path)
    if not isinstance(instance,u.MaterialInstanceConstant):
        u.log("SHOTO_TYPE "+instance.get_class().get_name())
        continue
    original = instance.get_editor_property("parent")
    if localize(original) != original:
        edit.set_material_instance_parent(instance,parents[original])
        edit.update_material_instance(instance)
        assets.save_loaded_asset(instance,False)
u.log("SHOTO_PARENTS %d"%len(parents))
