using UnrealBuildTool;

public class ModContentEditor : ModuleRules
{
    public ModContentEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "DirectoryWatcher"
        });
    }
}
