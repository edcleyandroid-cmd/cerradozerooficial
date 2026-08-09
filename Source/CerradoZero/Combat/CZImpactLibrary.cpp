// Copyright Cerrado Zero. All Rights Reserved.

#include "Combat/CZImpactLibrary.h"
#include "Combat/CZImpactEffectSet.h"
#include "CerradoZero.h"

#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Components/DecalComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

void UCZImpactLibrary::SpawnImpactEffects(const UObject* WorldContext, const UCZImpactEffectSet* EffectSet, const FHitResult& Hit)
{
	if (!EffectSet || !WorldContext)
	{
		return;
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return;
	}

	// Resolve which surface we hit from the physical material on the hit component.
	const EPhysicalSurface Surface = UGameplayStatics::GetSurfaceType(Hit);
	const FCZSurfaceEffect& Effect = EffectSet->GetEffectForSurface(Surface);

	// Orient effects to the surface: rotation whose +X points along the normal.
	const FVector ImpactPoint = Hit.ImpactPoint;
	const FRotator ImpactRot = Hit.ImpactNormal.Rotation();

	// 1) Particle burst (blood, sparks, dust, ...).
	if (Effect.ImpactParticles)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World, Effect.ImpactParticles, ImpactPoint, ImpactRot,
			FVector(1.f), /*bAutoDestroy*/ true);
	}

	// 2) Decal projected into the surface (bullet hole / blood splat).
	if (Effect.DecalMaterial)
	{
		const float Size = FMath::FRandRange(Effect.DecalSizeRange.X, Effect.DecalSizeRange.Y);
		// Random roll around the normal so repeated hits don't look tiled.
		FRotator DecalRot = ImpactRot;
		DecalRot.Roll = FMath::FRandRange(0.f, 360.f);

		if (UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(
			World, Effect.DecalMaterial, FVector(Size), ImpactPoint, DecalRot, Effect.DecalLifeSpan))
		{
			// Smooth fade-out over the last 20% of the decal's life.
			Decal->SetFadeScreenSize(0.f);
			if (Effect.DecalLifeSpan > 0.f)
			{
				Decal->SetFadeOut(Effect.DecalLifeSpan * 0.8f, Effect.DecalLifeSpan * 0.2f, false);
			}
		}
	}

	// 3) Spatialized impact sound.
	if (Effect.ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, Effect.ImpactSound, ImpactPoint);
	}
}

ECZHitZone UCZImpactLibrary::ResolveHitZoneFromBone(FName BoneName)
{
	// Empty bone (static mesh hit) -> treat as body.
	if (BoneName.IsNone())
	{
		return ECZHitZone::Body;
	}

	const FString Bone = BoneName.ToString().ToLower();

	// Head shots: skull / neck region.
	if (Bone.Contains(TEXT("head")) || Bone.Contains(TEXT("neck")))
	{
		return ECZHitZone::Head;
	}

	// Limbs: arms and legs (UE5 Mannequin + Mixamo naming).
	static const TCHAR* LimbTokens[] = {
		TEXT("thigh"), TEXT("calf"), TEXT("foot"), TEXT("leg"), TEXT("shin"),
		TEXT("upperarm"), TEXT("lowerarm"), TEXT("forearm"), TEXT("hand"),
		TEXT("arm"), TEXT("clavicle"), TEXT("shoulder"), TEXT("toe")
	};
	for (const TCHAR* Token : LimbTokens)
	{
		if (Bone.Contains(Token))
		{
			return ECZHitZone::Limb;
		}
	}

	// Everything else (spine, pelvis, torso) is body.
	return ECZHitZone::Body;
}
