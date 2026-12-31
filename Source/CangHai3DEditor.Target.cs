using UnrealBuildTool;
using System.Collections.Generic;

public class CangHai3DEditorTarget : TargetRules
{
	public CangHai3DEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CangHai3D");
	}
}
