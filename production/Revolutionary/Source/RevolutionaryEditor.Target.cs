using UnrealBuildTool;
public class RevolutionaryEditorTarget : TargetRules
{
    public RevolutionaryEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Revolutionary");
    }
}
