// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/CZTypes.h"
#include "CZZombieCharacter.generated.h"

class UCZHealthComponent;
class UAnimMontage;
class USoundBase;
class UAudioComponent;

/**
 * High-level AI state, mirrored into the Blackboard so the Behavior Tree and
 * the Animation Blueprint can both read a single source of truth.
 */
UENUM(BlueprintType)
enum class ECZZombieState : uint8
{
	Idle    UMETA(DisplayName = "Idle / Wander"),
	Chase   UMETA(DisplayName = "Aggro / Chase"),
	Attack  UMETA(DisplayName = "Attack"),
	Dead    UMETA(DisplayName = "Dead")
};

/**
 * ACZZombieCharacter
 * ------------------
 * The enemy pawn. Owns its health, melee attack, directional hit reactions,
 * and the death->ragdoll transition. The *decision making* (when to wander,
 * chase, attack) lives in the AI controller + Behavior Tree; this class is the
 * "body" those decisions drive.
 */
UCLASS()
class CERRADOZERO_API ACZZombieCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACZZombieCharacter();

	/** Melee swing driven by the Behavior Tree's attack task. */
	UFUNCTION(BlueprintCallable, Category = "CZ|Zombie")
	void PerformAttack();

	/** True while an attack montage is mid-swing (prevents attack spam). */
	UFUNCTION(BlueprintPure, Category = "CZ|Zombie")
	bool IsAttacking() const { return bIsAttacking; }

	UFUNCTION(BlueprintPure, Category = "CZ|Zombie")
	bool IsDead() const;

	/** Distance at which the melee swing can connect (cm). Read by the BT. */
	UFUNCTION(BlueprintPure, Category = "CZ|Zombie")
	float GetAttackRange() const { return AttackRange; }

	//=========================================================================
	// DESIGNER-TUNABLE STATS
	//=========================================================================

	/** Chase movement speed (cm/s). Idle wander uses a fraction of this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Stats", meta = (ClampMin = "0.0"))
	float ChaseSpeed = 340.f;

	/** Shuffling wander speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Stats", meta = (ClampMin = "0.0"))
	float WanderSpeed = 90.f;

	/** Damage dealt to the player per successful melee hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Stats", meta = (ClampMin = "0.0"))
	float MeleeDamage = 14.f;

	/** Reach of the melee attack (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Stats", meta = (ClampMin = "0.0"))
	float AttackRange = 160.f;

	/** Half-angle of the melee hit cone in front of the zombie (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Stats", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float AttackConeHalfAngle = 45.f;

	//=========================================================================
	// REACTION ANIMATIONS (designer-assigned)
	//=========================================================================

	/** Lunging melee attack montage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Anim")
	TObjectPtr<UAnimMontage> AttackMontage;

	/** Flinch when shot in the head (sharp snap-back). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Anim")
	TObjectPtr<UAnimMontage> HeadHitMontage;

	/** Flinch when shot in a limb (stagger / leg buckle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Anim")
	TObjectPtr<UAnimMontage> LimbHitMontage;

	/** Generic body flinch; a directional variant is chosen at runtime. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Anim")
	TObjectPtr<UAnimMontage> BodyHitFrontMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Anim")
	TObjectPtr<UAnimMontage> BodyHitBackMontage;

	//=========================================================================
	// AUDIO
	//=========================================================================

	/** Looping/one-shot idle groans (spatialized). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Audio")
	TObjectPtr<USoundBase> IdleGroanSound;

	/** Aggressive scream when acquiring the player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Zombie|Audio")
	TObjectPtr<USoundBase> AggroScreamSound;

protected:
	virtual void BeginPlay() override;

	/** Health container. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Components")
	TObjectPtr<UCZHealthComponent> HealthComponent;

	/** Bound to HealthComponent->OnHealthChanged for hit-flinch reactions. */
	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float Delta, const FCZDamageEvent& DamageEvent);

	/** Bound to HealthComponent->OnDeath — starts the ragdoll. */
	UFUNCTION()
	void HandleDeath(const FCZDamageEvent& KillingBlow);

private:
	/** Pick and play the correct flinch montage for a hit. */
	void PlayHitReaction(const FCZDamageEvent& DamageEvent);

	/** Convert the mesh into a physically-simulated ragdoll and kick it. */
	void StartRagdoll(const FCZDamageEvent& KillingBlow);

	/** Clears bIsAttacking after the swing window (bound via timer). */
	void EndAttack();

	/** True during an attack montage. */
	bool bIsAttacking = false;

	FTimerHandle AttackTimerHandle;
};
