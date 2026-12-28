using UnrealBuildTool;

public class ProtisvitWorkshop : ModuleRules
{
    public ProtisvitWorkshop(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "UnrealEd", "AssetRegistry", "StaticMeshDescription", "MeshDescription",
            "ImageCore", "ImageWrapper", "RenderCore", "RHI", "MaterialEditor"
        });
    }
}
