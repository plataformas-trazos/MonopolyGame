using UnrealBuildTool;

public class MonopolyGameEditorTarget : TargetRules
{
	public MonopolyGameEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V4;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("MonopolyGame");
	}
}
