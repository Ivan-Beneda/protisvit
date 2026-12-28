using UnrealBuildTool;

public class ProtisvitEditorTarget : TargetRules
{
    public ProtisvitEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.AddRange(new[] { "Protisvit", "ProtisvitWorkshop" });
    }
}
