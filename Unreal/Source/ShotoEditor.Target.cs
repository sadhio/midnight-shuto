using UnrealBuildTool;
public class ShotoEditorTarget : TargetRules
{
    public ShotoEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Shoto");
    }
}
