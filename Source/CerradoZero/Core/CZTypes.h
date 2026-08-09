// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "CZTypes.generated.h"

/**
 * CZTypes.h
 * ---------
 * Shared, engine-light enums and structs used across the player, weapon and
 * enemy systems. Keeping these in one header avoids circular dependencies
 * between the gameplay modules and gives designers a single place to reason
 * about the data contracts that flow between systems.
 */

/**
 * Custom surface types. These MUST be mirrored 1:1 in
 * Project Settings > Physics > Physical Surface (see Docs/EditorSetup.md).
 * The numeric order here is only for readability; the *name* is what binds to
 * the editor's SurfaceType slots by index.
 */
UENUM(BlueprintType)
enum class ECZSurfaceType : uint8
{
	Default   UMETA(DisplayName = "Default"),
	Flesh     UMETA(DisplayName = "Zombie Flesh"),   // blood splatter + wet impact
	Concrete  UMETA(DisplayName = "Concrete"),        // dust puff + grey decal
	Metal     UMETA(DisplayName = "Metal"),           // sparks + ricochet ping
	Wood      UMETA(DisplayName = "Wood"),            // splinters + chip decal
	Dirt      UMETA(DisplayName = "Dirt")             // dust + soft thud
};

/**
 * Where on the body a bullet landed. Drives both damage multipliers and the
 * directional hit-reaction montage the zombie plays.
 */
UENUM(BlueprintType)
enum class ECZHitZone : uint8
{
	Body   UMETA(DisplayName = "Body"),
	Head   UMETA(DisplayName = "Head"),
	Limb   UMETA(DisplayName = "Limb")
};

/**
 * High-level firing model for a weapon. Hitscan is instantaneous line trace;
 * Projectile spawns a fast-moving actor for travel-time ballistics.
 */
UENUM(BlueprintType)
enum class ECZFireMode : uint8
{
	Hitscan     UMETA(DisplayName = "Hitscan"),
	Projectile  UMETA(DisplayName = "Projectile")
};

/**
 * Player movement stance. Consumed by the camera-bob and speed logic and
 * exposed to the Animation Blueprint for pose selection.
 */
UENUM(BlueprintType)
enum class ECZStance : uint8
{
	Standing  UMETA(DisplayName = "Standing"),
	Crouching UMETA(DisplayName = "Crouching"),
	Sprinting UMETA(DisplayName = "Sprinting")
};

/**
 * A compact description of a single damage event. Passed from the weapon into
 * the victim's health component so every consumer (ragdoll, hit reactions,
 * damage numbers) works from the same authoritative data.
 */
USTRUCT(BlueprintType)
struct FCZDamageEvent
{
	GENERATED_BODY()

	/** Final damage after zone multipliers and falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Damage")
	float Damage = 0.f;

	/** Which body zone was struck. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Damage")
	ECZHitZone HitZone = ECZHitZone::Body;

	/** World-space point of impact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Damage")
	FVector HitLocation = FVector::ZeroVector;

	/** Normalized direction the shot was travelling (for ragdoll impulse). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Damage")
	FVector ShotDirection = FVector::ZeroVector;

	/** Impulse magnitude to apply to the ragdoll on a lethal hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Damage")
	float ImpulseStrength = 0.f;

	/** Name of the skeletal bone that was hit (drives per-bone ragdoll impulse). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Damage")
	FName HitBoneName = NAME_None;

	/** The actor that caused the damage (usually the player). */
	UPROPERTY(BlueprintReadWrite, Category = "CZ|Damage")
	TObjectPtr<AActor> Instigator = nullptr;
};
