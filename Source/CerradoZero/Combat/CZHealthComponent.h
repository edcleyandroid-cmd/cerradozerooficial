// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/CZTypes.h"
#include "CZHealthComponent.generated.h"

// Broadcast whenever health changes. (NewHealth, Delta, LastDamage)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FCZOnHealthChanged, float, NewHealth, float, Delta, const FCZDamageEvent&, DamageEvent);

// Broadcast once, when health reaches zero. Carries the killing blow so the
// owner can drive ragdoll direction, death montages and score.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCZOnDeath, const FCZDamageEvent&, KillingBlow);

/**
 * CZHealthComponent
 * -----------------
 * A reusable health container attached to any damageable actor (player or
 * zombie). It owns nothing gameplay-specific: it just tracks HP, applies
 * damage, and fires delegates. Reaction (ragdoll, UI, death) lives in the
 * owning actor so this component stays decoupled and reusable.
 *
 * Designers tweak MaxHealth per-actor in the details panel; systems subscribe
 * to OnHealthChanged / OnDeath in C++ or Blueprint.
 */
UCLASS(ClassGroup = (CerradoZero), meta = (BlueprintSpawnableComponent))
class CERRADOZERO_API UCZHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCZHealthComponent();

	/** Maximum (and starting) health. Designer-facing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.f;

	/** Fired on every health change (damage or heal). */
	UPROPERTY(BlueprintAssignable, Category = "CZ|Health")
	FCZOnHealthChanged OnHealthChanged;

	/** Fired exactly once when the owner dies. */
	UPROPERTY(BlueprintAssignable, Category = "CZ|Health")
	FCZOnDeath OnDeath;

	/** Apply a structured damage event. Returns the damage actually applied. */
	UFUNCTION(BlueprintCallable, Category = "CZ|Health")
	float ApplyDamage(const FCZDamageEvent& DamageEvent);

	/** Heal by an amount, clamped to MaxHealth. */
	UFUNCTION(BlueprintCallable, Category = "CZ|Health")
	void Heal(float Amount);

	UFUNCTION(BlueprintPure, Category = "CZ|Health")
	float GetHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "CZ|Health")
	float GetHealthPercent() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category = "CZ|Health")
	bool IsDead() const { return bIsDead; }

protected:
	virtual void BeginPlay() override;

private:
	/** Current hit points. Not directly editable to keep MaxHealth authoritative. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Health", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 100.f;

	/** Latched so OnDeath can never fire twice. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Health", meta = (AllowPrivateAccess = "true"))
	bool bIsDead = false;
};
