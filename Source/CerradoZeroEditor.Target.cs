// Copyright Cerrado Zero. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

/**
 * Editor build target for Cerrado Zero.
 * This is the target you compile when working inside the Unreal Editor.
 */
public class CerradoZeroEditorTarget : TargetRules
{
	public CerradoZeroEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;

		ExtraModuleNames.Add("CerradoZero");
	}
}
