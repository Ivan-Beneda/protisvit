using UnrealBuildTool;

public class Protisvit : ModuleRules
{
    public Protisvit(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "ImageCore", "RenderCore", "RHI", "AudioMixer" });
    }
}
