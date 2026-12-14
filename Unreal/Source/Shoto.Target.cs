using UnrealBuildTool;
public class ShotoTarget : TargetRules
{
    public ShotoTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("Shoto");
    }
}
