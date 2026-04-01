using UnrealBuildTool;

public class MonopolyGameTarget : TargetRules
{
	public MonopolyGameTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V4;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("MonopolyGame");
	}
}
