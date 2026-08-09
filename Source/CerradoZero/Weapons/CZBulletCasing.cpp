// Copyright Cerrado Zero. All Rights Reserved.

#include "Weapons/CZBulletCasing.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

ACZBulletCasing::ACZBulletCasing()
{
	PrimaryActorTick.bCanEverTick = false;

	CasingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CasingMesh"));
	CasingMesh->SetSimulatePhysics(true);
	CasingMesh->SetNotifyRigidBodyCollision(true); // needs Hit events for the tink
	CasingMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	// Casings shouldn't fight the player's shots or block traces.
	CasingMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CasingMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	CasingMesh->OnComponentHit.AddDynamic(this, &ACZBulletCasing::OnCasingHit);
	RootComponent = CasingMesh;
}

void ACZBulletCasing::BeginPlay()
{
	Super::BeginPlay();

	// Eject sideways (out the port) plus a touch upward, with random spin, so
	// no two casings tumble the same way.
	const float Speed = FMath::FRandRange(EjectSpeedRange.X, EjectSpeedRange.Y);
	const FVector EjectDir = (GetActorRightVector() + FVector(0, 0, 0.4f)).GetSafeNormal();
	CasingMesh->SetPhysicsLinearVelocity(EjectDir * Speed);
	CasingMesh->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * SpinStrength);

	SetLifeSpan(CasingLifeSpan);
}

void ACZBulletCasing::OnCasingHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Only the first, hardest bounce gets a sound; later micro-bounces stay quiet.
	if (bPlayedImpact || !ImpactSound)
	{
		return;
	}
	if (NormalImpulse.SizeSquared() > FMath::Square(20.f))
	{
		bPlayedImpact = true;
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, GetActorLocation(), 0.35f);
	}
}
