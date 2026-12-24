using UnrealBuildTool;
public class TheCallowayEditorTarget : TargetRules
{
	public TheCallowayEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("TheCalloway");
	}
}
