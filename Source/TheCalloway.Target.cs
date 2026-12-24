using UnrealBuildTool;
public class TheCallowayTarget : TargetRules
{
	public TheCallowayTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TheCalloway");
	}
}
