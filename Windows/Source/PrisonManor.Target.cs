using UnrealBuildTool;

public class PrisonManorTarget : TargetRules
{
    public PrisonManorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("PrisonManor");
    }
}
