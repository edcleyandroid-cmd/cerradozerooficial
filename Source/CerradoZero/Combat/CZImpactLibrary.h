// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/CZTypes.h"
#include "CZImpactLibrary.generated.h"

class UCZImpactEffectSet;

/**
 * UCZImpactLibrary
 * ----------------
 * Stateless helpers for turning a hit into audiovisual feedback. Kept as a
 * BlueprintFunctionLibrary so both C++ (weapon fire) and Blueprint (design
 * experiments) spawn identical, surface-correct impact effects.
 */
UCLASS()
class CERRADOZERO_API UCZImpactLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Spawn the surface-appropriate particles, decal and sound for a hit.
	 * Resolves the physical surface from the hit's PhysicalMaterial, so a
	 * zombie's "flesh" material yields blood while concrete yields dust.
	 *
	 * @param WorldContext  Any live object (used to resolve the UWorld).
	 * @param EffectSet     The centralized surface->effect data asset.
	 * @param Hit           The trace/overlap result that produced the impact.
	 */
	UFUNCTION(BlueprintCallable, Category = "CZ|Impact", meta = (WorldContext = "WorldContext"))
	static void SpawnImpactEffects(const UObject* WorldContext, const UCZImpactEffectSet* EffectSet, const FHitResult& Hit);

	/**
	 * Classify which body zone a bone belongs to using a name heuristic that
	 * works with the standard UE5 Mannequin / Mixamo skeletons. Centralized so
	 * hitscan and projectile paths agree on head/limb/body classification.
	 */
	UFUNCTION(BlueprintPure, Category = "CZ|Impact")
	static ECZHitZone ResolveHitZoneFromBone(FName BoneName);
};
