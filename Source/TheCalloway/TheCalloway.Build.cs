using UnrealBuildTool;
public class TheCalloway : ModuleRules
{
	public TheCalloway(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AIModule", "Slate", "SlateCore", "ProceduralMeshComponent", "AudioMixer", "AssetRegistry", "RenderCore" });
		PrivateIncludePaths.Add(ModuleDirectory);
	}
}
