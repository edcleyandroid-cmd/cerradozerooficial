// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Chaos/ChaosEngineInterface.h" // EPhysicalSurface
#include "CZImpactEffectSet.generated.h"

class UNiagaraSystem;
class UMaterialInterface;
class USoundBase;

/**
 * FCZSurfaceEffect
 * ----------------
 * The full audiovisual response for a single physical surface: a particle
 * burst, a decal, and a sound. All fields are optional so a designer can, e.g.,
 * give metal sparks + a ping with no decal.
 */
USTRUCT(BlueprintType)
struct FCZSurfaceEffect
{
	GENERATED_BODY()

	/** Niagara burst spawned at the impact point, oriented to the surface normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Impact")
	TObjectPtr<UNiagaraSystem> ImpactParticles = nullptr;

	/** Decal material projected onto the surface (bullet hole, blood, scorch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Impact")
	TObjectPtr<UMaterialInterface> DecalMaterial = nullptr;

	/** Decal size range; a random value in this range is chosen per hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Impact")
	FVector2D DecalSizeRange = FVector2D(6.f, 12.f);

	/** How long the decal lives before fading (seconds). 0 = permanent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Impact")
	float DecalLifeSpan = 12.f;

	/** Spatialized impact sound (sparks ping, wet flesh thud, concrete crack). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Impact")
	TObjectPtr<USoundBase> ImpactSound = nullptr;
};

/**
 * UCZImpactEffectSet
 * ------------------
 * A single Data Asset that maps every physical surface in the game to its
 * audiovisual impact response. One instance is referenced by all weapons, so
 * art direction is centralized: change the blood VFX once and every gun uses it.
 *
 * Editor: create via Content Browser > Miscellaneous > Data Asset >
 * CZImpactEffectSet (see Docs/EditorSetup.md, "Impact FX").
 */
UCLASS(BlueprintType)
class CERRADOZERO_API UCZImpactEffectSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Surface -> effect map. Keyed by the engine's EPhysicalSurface enum. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CZ|Impact")
	TMap<TEnumAsByte<EPhysicalSurface>, FCZSurfaceEffect> SurfaceEffects;

	/** Used when a hit surface has no explicit entry above. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CZ|Impact")
	FCZSurfaceEffect DefaultEffect;

	/** Looks up the effect for a surface, falling back to DefaultEffect. */
	const FCZSurfaceEffect& GetEffectForSurface(EPhysicalSurface Surface) const
	{
		if (const FCZSurfaceEffect* Found = SurfaceEffects.Find(Surface))
		{
			return *Found;
		}
		return DefaultEffect;
	}
};
