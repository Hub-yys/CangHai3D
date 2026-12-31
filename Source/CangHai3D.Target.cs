using UnrealBuildTool;
using System.Collections.Generic;

public class CangHai3DTarget : TargetRules
{
	public CangHai3DTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CangHai3D");
	}
}
