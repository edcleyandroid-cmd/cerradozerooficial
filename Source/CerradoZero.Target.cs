// Copyright Cerrado Zero. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

/**
 * Game (packaged / standalone) build target for Cerrado Zero.
 * Uses the UE5 default build settings and include-order so the project
 * always compiles against the latest engine conventions.
 */
public class CerradoZeroTarget : TargetRules
{
	public CerradoZeroTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;

		ExtraModuleNames.Add("CerradoZero");
	}
}
