// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/CZTypes.h"
#include "CZProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UCZImpactEffectSet;

/**
 * ACZProjectile
 * -------------
 * A fast-moving bullet used when a weapon runs in Projectile mode (travel-time
 * ballistics with gravity drop). For an instant-hit pistol you can leave the
 * weapon in Hitscan mode and never spawn this — it exists so the same weapon
 * component can drive both models without code changes.
 *
 * On hit it resolves the surface, spawns impact FX, and forwards a structured
 * FCZDamageEvent to the victim's health component.
 */
UCLASS()
class CERRADOZERO_API ACZProjectile : public AActor
{
	GENERATED_BODY()

public:
	ACZProjectile();

	/** Configure ballistics at spawn time from the firing weapon. */
	void InitProjectile(float InDamage, float InImpulse, float InHeadMult, float InLimbMult,
		AActor* InInstigatorActor, UCZImpactEffectSet* InEffectSet);

protected:
	virtual void BeginPlay() override;

	/** Collision + hit resolution. */
	UFUNCTION()
	void OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	/** Spherical collision that drives the hit event. Root component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Projectile")
	TObjectPtr<USphereComponent> CollisionComp;

	/** Visible tracer / bullet mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Projectile")
	TObjectPtr<UStaticMeshComponent> MeshComp;

	/** Handles velocity, gravity scale and homing. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Projectile")
	TObjectPtr<UProjectileMovementComponent> MovementComp;

	/** Muzzle velocity (cm/s). Designer-facing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Projectile")
	float MuzzleSpeed = 12000.f;

	/** Gravity influence; 0 = laser-straight, 1 = full world gravity drop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Projectile")
	float GravityScale = 0.15f;

	/** Auto-despawn after this many seconds if it never hits anything. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Projectile")
	float MaxLifeSeconds = 4.f;

private:
	// Ballistic payload, injected via InitProjectile from the weapon.
	float Damage = 20.f;
	float ImpulseStrength = 25000.f;
	float HeadMultiplier = 2.f;
	float LimbMultiplier = 0.7f;

	UPROPERTY()
	TObjectPtr<AActor> InstigatorActor = nullptr;

	UPROPERTY()
	TObjectPtr<UCZImpactEffectSet> EffectSet = nullptr;
};
