// Copyright Cerrado Zero. All Rights Reserved.

#include "Enemies/CZZombieCharacter.h"
#include "Combat/CZHealthComponent.h"
#include "CerradoZero.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACZZombieCharacter::ACZZombieCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	// Health.
	HealthComponent = CreateDefaultSubobject<UCZHealthComponent>(TEXT("HealthComponent"));
	HealthComponent->MaxHealth = 120.f;

	// Zombies face where they walk (no controller-yaw lock like the player).
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 320.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = WanderSpeed;

	// Make this pawn perceivable by AI sight AND hearing. Without registering
	// as a stimuli source, other AIs' perception components can't sense us.
	UAIPerceptionStimuliSourceComponent* Stimuli =
		CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("StimuliSource"));
	Stimuli->RegisterForSense(UAISense_Sight::StaticClass());
	Stimuli->RegisterForSense(UAISense_Hearing::StaticClass());

	// Ensure the AI controller possesses us both on spawn and when placed.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Mesh should collide with weapon traces (Visibility) for per-bone hits.
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionObjectType(ECC_Pawn);
}

void ACZZombieCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &ACZZombieCharacter::HandleHealthChanged);
		HealthComponent->OnDeath.AddDynamic(this, &ACZZombieCharacter::HandleDeath);
	}

	// Occasional idle groan for atmosphere (spatialized on the zombie).
	if (IdleGroanSound)
	{
		UGameplayStatics::SpawnSoundAttached(IdleGroanSound, GetMesh());
	}
}

bool ACZZombieCharacter::IsDead() const
{
	return HealthComponent && HealthComponent->IsDead();
}

//=============================================================================
// MELEE ATTACK
//=============================================================================

void ACZZombieCharacter::PerformAttack()
{
	if (bIsAttacking || IsDead())
	{
		return;
	}

	bIsAttacking = true;

	// Play the lunge montage; length gates the next attack.
	float SwingTime = 1.0f;
	if (AttackMontage)
	{
		if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
		{
			SwingTime = Anim->Montage_Play(AttackMontage);
		}
	}

	// Apply the melee hit at the mid-point of the swing. In production you'd
	// drive this off an AnimNotify for frame-perfect timing; a timer at ~40%
	// of the montage is a robust, montage-agnostic default.
	FTimerHandle HitHandle;
	GetWorldTimerManager().SetTimer(HitHandle, [this]()
	{
		if (IsDead())
		{
			return;
		}

		// Find the player and check it's within reach and inside the cone.
		ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
		if (!Player)
		{
			return;
		}

		const FVector ToTarget = Player->GetActorLocation() - GetActorLocation();
		const float Dist = ToTarget.Size();
		if (Dist > AttackRange)
		{
			return; // player stepped out of range mid-swing
		}

		const float Angle = FMath::RadiansToDegrees(
			FMath::Acos(FVector::DotProduct(GetActorForwardVector(), ToTarget.GetSafeNormal())));
		if (Angle > AttackConeHalfAngle)
		{
			return; // not facing the player enough
		}

		if (UCZHealthComponent* PlayerHealth = Player->FindComponentByClass<UCZHealthComponent>())
		{
			FCZDamageEvent Dmg;
			Dmg.Damage = MeleeDamage;
			Dmg.HitZone = ECZHitZone::Body;
			Dmg.HitLocation = Player->GetActorLocation();
			Dmg.ShotDirection = ToTarget.GetSafeNormal();
			Dmg.Instigator = this;
			PlayerHealth->ApplyDamage(Dmg);
		}
	}, SwingTime * 0.4f, false);

	// Free the attack lock when the swing completes.
	GetWorldTimerManager().SetTimer(AttackTimerHandle, this, &ACZZombieCharacter::EndAttack, SwingTime, false);
}

void ACZZombieCharacter::EndAttack()
{
	bIsAttacking = false;
}

//=============================================================================
// HIT REACTIONS
//=============================================================================

void ACZZombieCharacter::HandleHealthChanged(float NewHealth, float Delta, const FCZDamageEvent& DamageEvent)
{
	// Only react to damage (negative delta), and not on the fatal blow — death
	// drives the ragdoll instead of a flinch.
	if (Delta < 0.f && NewHealth > 0.f)
	{
		PlayHitReaction(DamageEvent);
	}
}

void ACZZombieCharacter::PlayHitReaction(const FCZDamageEvent& DamageEvent)
{
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim)
	{
		return;
	}

	// Zone selects the reaction family; body hits additionally pick a direction
	// so a shot from behind snaps the zombie forward and vice-versa.
	UAnimMontage* Montage = nullptr;
	switch (DamageEvent.HitZone)
	{
	case ECZHitZone::Head:
		Montage = HeadHitMontage;
		break;
	case ECZHitZone::Limb:
		Montage = LimbHitMontage;
		break;
	case ECZHitZone::Body:
	default:
	{
		// Dot of shot direction vs. facing: shot travelling the same way we
		// face means it hit our back.
		const float FacingDot = FVector::DotProduct(GetActorForwardVector(), DamageEvent.ShotDirection);
		Montage = (FacingDot > 0.f) ? BodyHitBackMontage : BodyHitFrontMontage;
		break;
	}
	}

	if (Montage)
	{
		Anim->Montage_Play(Montage);
	}
}

//=============================================================================
// DEATH + RAGDOLL
//=============================================================================

void ACZZombieCharacter::HandleDeath(const FCZDamageEvent& KillingBlow)
{
	UE_LOG(LogCerradoZero, Verbose, TEXT("Zombie killed by hit to %s."), *KillingBlow.HitBoneName.ToString());

	// Stop the brain: unpossess so the Behavior Tree halts and movement ceases.
	if (AController* AC = GetController())
	{
		AC->UnPossess();
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// The capsule shouldn't keep colliding with the world once we're a ragdoll.
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	StartRagdoll(KillingBlow);

	// Clean up the corpse after a while to keep the scene cheap.
	SetLifeSpan(12.f);
}

void ACZZombieCharacter::StartRagdoll(const FCZDamageEvent& KillingBlow)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	// Stop the anim graph from fighting physics, then hand the whole skeleton
	// to the physics solver.
	MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComp->SetCollisionObjectType(ECC_PhysicsBody);
	MeshComp->SetCollisionResponseToAllChannels(ECR_Block);
	MeshComp->SetSimulatePhysics(true);
	MeshComp->SetAllBodiesSimulatePhysics(true);
	MeshComp->WakeAllRigidBodies();

	// Apply the bullet's momentum at the exact bone that was hit, along the
	// shot direction, so a headshot whips the head and a leg shot buckles it.
	if (KillingBlow.ImpulseStrength > 0.f)
	{
		const FVector Impulse = KillingBlow.ShotDirection.GetSafeNormal() * KillingBlow.ImpulseStrength;
		const FName Bone = (KillingBlow.HitBoneName != NAME_None) ? KillingBlow.HitBoneName : FName(TEXT("pelvis"));
		MeshComp->AddImpulseAtLocation(Impulse, KillingBlow.HitLocation, Bone);
	}
}
