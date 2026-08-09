// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CZBulletCasing.generated.h"

class UStaticMeshComponent;
class USoundBase;

/**
 * ACZBulletCasing
 * ---------------
 * A short-lived, physically-simulated spent shell ejected on each shot. Spawns
 * with a randomized ejection impulse+spin, plays a small "tink" when it lands,
 * and self-destructs after a lifespan to keep the scene cheap.
 */
UCLASS()
class CERRADOZERO_API ACZBulletCasing : public AActor
{
	GENERATED_BODY()

public:
	ACZBulletCasing();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnCasingHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	/** The physics-simulated shell mesh (root). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Casing")
	TObjectPtr<UStaticMeshComponent> CasingMesh;

	/** Sideways ejection speed range (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Casing")
	FVector2D EjectSpeedRange = FVector2D(120.f, 220.f);

	/** Random spin applied on spawn (deg/s magnitude). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Casing")
	float SpinStrength = 900.f;

	/** Seconds before the casing despawns. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Casing")
	float CasingLifeSpan = 6.f;

	/** Small metallic bounce sound played once on first ground contact. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Casing")
	TObjectPtr<USoundBase> ImpactSound;

private:
	bool bPlayedImpact = false;
};
