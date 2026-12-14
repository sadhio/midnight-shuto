using UnrealBuildTool;
public class Shoto : ModuleRules
{
    public Shoto(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore"});
    }
}
