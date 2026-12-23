using UnrealBuildTool;

public class PrisonManor : ModuleRules
{
    public PrisonManor(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Json", "EnhancedInput", "PhysicsCore" });
    }
}
