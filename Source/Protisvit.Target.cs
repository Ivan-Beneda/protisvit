using UnrealBuildTool;

public class ProtisvitTarget : TargetRules
{
    public ProtisvitTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Protisvit");
    }
}
