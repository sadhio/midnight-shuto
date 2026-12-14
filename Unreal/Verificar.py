"""Comprobación de solo lectura del nivel guardado."""
import unreal as ue

editor = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
assert editor.load_level("/Game/Shoto/Matsukage")
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
lights = [a for a in actors if isinstance(a, ue.PointLight)]
pieces = [a for a in actors if isinstance(a, ue.StaticMeshActor)
          and a.get_actor_label() != "Calzada_Colision"]
assert len(pieces) == 15 and len(lights) == 27, (len(pieces), len(lights))
assert any(isinstance(a, ue.PlayerStart) for a in actors)
assert any(isinstance(a, ue.CameraActor) for a in actors)
for part in pieces:
    component = part.static_mesh_component
    assert component.static_mesh and component.get_material(0)
    center, extent = part.get_actor_bounds(False)
    ue.log(f"SHOTO_MESH {part.get_actor_label()} {center} {extent}")
ue.log("SHOTO_VERIFICADO")

assert editor.load_level("/Game/Shoto/Matsukage_96")
night = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
labels = [a.get_actor_label() for a in night]
for name in ("Matsukage_Night", "Akira / parada nocturna", "Matsukage_35mm", "Kitsune_Key"):
    assert name in labels, name
assert any(str(a.get_component_by_class(ue.TextRenderComponent).get_editor_property("text")) == "ROAD CLOSED"
           for a in night if isinstance(a, ue.TextRenderActor))
for car in ("Kitsune", "Akira"):
    assert labels.count("Aro " + car) == 4
for a in night:
    if isinstance(a, ue.StaticMeshActor):
        assert a.static_mesh_component.static_mesh and a.static_mesh_component.get_material(0), a.get_actor_label()
assert len([a for a in night if isinstance(a, ue.SpotLight)]) >= 2
assert any(isinstance(a, ue.ExponentialHeightFog) for a in night)
assert any(isinstance(a, ue.PostProcessVolume) and a.get_editor_property("unbound") for a in night)
ue.log("SHOTO_96_VERIFICADO %d actores" % len(night))
