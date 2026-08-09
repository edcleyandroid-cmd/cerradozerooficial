// Copyright Cerrado Zero. All Rights Reserved.

#include "Weapons/CZProjectile.h"
#include "Combat/CZHealthComponent.h"
#include "Combat/CZImpactLibrary.h"
#include "CerradoZero.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

ACZProjectile::ACZProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	// Sphere collision is the root and the thing that reports hits.
	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
	CollisionComp->InitSphereRadius(3.f);
	CollisionComp->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionComp->SetNotifyRigidBodyCollision(true); // enable Hit events
	CollisionComp->OnComponentHit.AddDynamic(this, &ACZProjectile::OnProjectileHit);
	// Fast, small projectiles need CCD to not tunnel through thin geometry.
	CollisionComp->BodyInstance.SetUseCCD(true);
	RootComponent = CollisionComp;

	// Purely visual tracer; must never absorb the hit event.
	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(CollisionComp);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Ballistic movement driver.
	MovementComp = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("MovementComp"));
	MovementComp->UpdatedComponent = CollisionComp;
	MovementComp->bRotationFollowsVelocity = true;
	MovementComp->bShouldBounce = false;
	MovementComp->ProjectileGravityScale = GravityScale;
	MovementComp->InitialSpeed = MuzzleSpeed;
	MovementComp->MaxSpeed = MuzzleSpeed;
}

void ACZProjectile::BeginPlay()
{
	Super::BeginPlay();

	// Keep runtime overrides (InitProjectile / details panel) authoritative.
	MovementComp->ProjectileGravityScale = GravityScale;
	MovementComp->InitialSpeed = MuzzleSpeed;
	MovementComp->MaxSpeed = MuzzleSpeed;
	MovementComp->Velocity = GetActorForwardVector() * MuzzleSpeed;

	SetLifeSpan(MaxLifeSeconds);
}

void ACZProjectile::InitProjectile(float InDamage, float InImpulse, float InHeadMult, float InLimbMult,
	AActor* InInstigatorActor, UCZImpactEffectSet* InEffectSet)
{
	Damage = InDamage;
	ImpulseStrength = InImpulse;
	HeadMultiplier = InHeadMult;
	LimbMultiplier = InLimbMult;
	InstigatorActor = InInstigatorActor;
	EffectSet = InEffectSet;

	// Don't collide with the shooter.
	if (InInstigatorActor)
	{
		CollisionComp->IgnoreActorWhenMoving(InInstigatorActor, true);
	}
}

void ACZProjectile::OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Ignore self-hits entirely.
	if (OtherActor == this || OtherActor == InstigatorActor)
	{
		return;
	}

	const FVector ShotDir = GetActorForwardVector();

	// Audiovisual impact keyed off the surface we struck.
	UCZImpactLibrary::SpawnImpactEffects(this, EffectSet, Hit);

	// If the thing we hit can take damage, build and deliver a structured event.
	if (OtherActor)
	{
		if (UCZHealthComponent* Health = OtherActor->FindComponentByClass<UCZHealthComponent>())
		{
			const ECZHitZone Zone = UCZImpactLibrary::ResolveHitZoneFromBone(Hit.BoneName);
			const float ZoneMult = (Zone == ECZHitZone::Head) ? HeadMultiplier
				: (Zone == ECZHitZone::Limb) ? LimbMultiplier : 1.f;

			FCZDamageEvent DamageEvent;
			DamageEvent.Damage = Damage * ZoneMult;
			DamageEvent.HitZone = Zone;
			DamageEvent.HitLocation = Hit.ImpactPoint;
			DamageEvent.ShotDirection = ShotDir;
			DamageEvent.ImpulseStrength = ImpulseStrength;
			DamageEvent.HitBoneName = Hit.BoneName;
			DamageEvent.Instigator = InstigatorActor;

			Health->ApplyDamage(DamageEvent);
		}
	}

	// One shot, one life.
	Destroy();
}
