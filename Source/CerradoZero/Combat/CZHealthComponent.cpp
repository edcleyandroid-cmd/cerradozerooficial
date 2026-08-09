// Copyright Cerrado Zero. All Rights Reserved.

#include "Combat/CZHealthComponent.h"
#include "CerradoZero.h"

UCZHealthComponent::UCZHealthComponent()
{
	// Health is event-driven; no per-frame tick needed.
	PrimaryComponentTick.bCanEverTick = false;
}

void UCZHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// Start at full. Done in BeginPlay (not the ctor) so a designer edit to
	// MaxHealth in the details panel is respected before the first frame.
	CurrentHealth = MaxHealth;
	bIsDead = false;
}

float UCZHealthComponent::ApplyDamage(const FCZDamageEvent& DamageEvent)
{
	// Dead things take no further damage; this also prevents double-death.
	if (bIsDead || DamageEvent.Damage <= 0.f)
	{
		return 0.f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageEvent.Damage, 0.f, MaxHealth);
	const float ActualDelta = CurrentHealth - OldHealth; // negative on damage

	OnHealthChanged.Broadcast(CurrentHealth, ActualDelta, DamageEvent);

	UE_LOG(LogCerradoZero, Verbose, TEXT("%s took %.1f dmg (zone %d) -> %.1f HP"),
		*GetNameSafe(GetOwner()), DamageEvent.Damage, (int32)DamageEvent.HitZone, CurrentHealth);

	if (CurrentHealth <= 0.f && !bIsDead)
	{
		bIsDead = true;
		OnDeath.Broadcast(DamageEvent);
	}

	return -ActualDelta;
}

void UCZHealthComponent::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.f)
	{
		return;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.f, MaxHealth);

	// Reuse the damage struct as a neutral payload for the delegate.
	FCZDamageEvent HealEvent;
	HealEvent.HitLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
	OnHealthChanged.Broadcast(CurrentHealth, CurrentHealth - OldHealth, HealEvent);
}
