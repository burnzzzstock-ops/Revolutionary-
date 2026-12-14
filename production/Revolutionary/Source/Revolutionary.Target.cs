using UnrealBuildTool;
public class RevolutionaryTarget : TargetRules
{
    public RevolutionaryTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Revolutionary");
    }
}
