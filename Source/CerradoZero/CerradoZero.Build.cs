// Copyright Cerrado Zero. All Rights Reserved.

using UnrealBuildTool;

/**
 * Module build rules for the primary Cerrado Zero gameplay module.
 *
 * Public dependencies are exposed to any module that depends on us.
 * Private dependencies are used only for our own .cpp compilation.
 *
 * Dependency rationale:
 *  - EnhancedInput      : modern Input Mapping Context / Input Action system.
 *  - AIModule           : AAIController, Behavior Trees, Blackboard, perception.
 *  - GameplayTasks      : required transitively by AIModule perception/tasks.
 *  - NavigationSystem   : NavMesh path following for the zombie AI.
 *  - Niagara            : muzzle flash, impact particles, blood VFX.
 *  - PhysicsCore        : physical materials driving surface-based impact FX.
 */
public class CerradoZero : ModuleRules
{
	public CerradoZero(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"GameplayTasks",
			"NavigationSystem",
			"Niagara",
			"PhysicsCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore"
		});

		// Faster iteration: keep non-unity compiles honest about includes.
		bUseUnity = false;
	}
}
