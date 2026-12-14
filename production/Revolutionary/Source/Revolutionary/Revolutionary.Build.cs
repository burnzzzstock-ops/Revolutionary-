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
        if (Target.Type == TargetType.Game)
        {
            foreach (string Plate in new [] { "company_portraits_sheet.jpg", "company_13_24.jpg", "alder_brook.jpg", "refuge.jpg", "doorstep.jpg", "workday.jpg", "care.jpg", "yard.jpg" })
                RuntimeDependencies.Add("$(ProjectDir)/Campaign/" + Plate, StagedFileType.UFS);
        }
    }
}
