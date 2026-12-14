using UnrealBuildTool;
public class Revolutionary : ModuleRules
{
    public Revolutionary(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore"
        });
        PrivateIncludePaths.Add(ModuleDirectory);
    }
}
