// Copyright Cerrado Zero. All Rights Reserved.

#include "Weapons/CZWeaponComponent.h"
#include "Weapons/CZProjectile.h"
#include "Combat/CZHealthComponent.h"
#include "Combat/CZImpactLibrary.h"
#include "Combat/CZImpactEffectSet.h"
#include "CerradoZero.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Animation/AnimInstance.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "CollisionQueryParams.h"

UCZWeaponComponent::UCZWeaponComponent()
{
	// We interpolate ADS, recoil recovery and spread every frame.
	PrimaryComponentTick.bCanEverTick = true;

	// This mesh is cosmetic; it must never block traces or collide with pawns.
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false); // FP weapon: avoid shadow doubling; keep it lightweight.
}

void UCZWeaponComponent::BeginPlay()
{
	Super::BeginPlay();

	// Load the magazine and stock the reserve from the designer values.
	CurrentClipAmmo = MagazineSize;
	CurrentReserveAmmo = StartingReserveAmmo;
	OnAmmoChanged.Broadcast(CurrentClipAmmo, CurrentReserveAmmo);
}

void UCZWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateADSAndRecoil(DeltaTime);
	UpdateSpread(DeltaTime);
}

//=============================================================================
// PUBLIC API
//=============================================================================

void UCZWeaponComponent::StartFire()
{
	bTriggerHeld = true;

	// Fire immediately, then schedule the cadence. This makes the first shot
	// feel instant while still enforcing the fire-rate for held triggers.
	if (CanFire())
	{
		FireOneShot();

		const float FireInterval = 60.f / FMath::Max(RoundsPerMinute, 1.f);
		GetWorld()->GetTimerManager().SetTimer(
			FireTimerHandle, this, &UCZWeaponComponent::FireOneShot, FireInterval, /*loop*/ true);
	}
	else if (CurrentClipAmmo <= 0 && !bIsReloading)
	{
		// Dry click + auto-reload feel: play the empty sound.
		if (DryFireSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DryFireSound, GetComponentLocation());
		}
	}
}

void UCZWeaponComponent::StopFire()
{
	bTriggerHeld = false;
	GetWorld()->GetTimerManager().ClearTimer(FireTimerHandle);
}

void UCZWeaponComponent::Reload()
{
	// No-op if already reloading, magazine full, or no spare rounds.
	if (bIsReloading || CurrentReserveAmmo <= 0 || CurrentClipAmmo >= MagazineSize)
	{
		return;
	}

	bIsReloading = true;
	StopFire();

	// Tactical reload (round still chambered) is faster than an empty reload
	// (slide locked back, must chamber a round). Pick the montage accordingly.
	const bool bEmpty = (CurrentClipAmmo <= 0);
	UAnimMontage* Montage = bEmpty ? EmptyReloadMontage : TacticalReloadMontage;

	float Duration = bEmpty ? 2.4f : 1.8f; // fallback if no montage set
	if (Montage)
	{
		if (UAnimInstance* Anim = GetArmsAnimInstance())
		{
			Duration = Anim->Montage_Play(Montage);
		}
	}

	OnReloadStarted.Broadcast(Duration);

	// Complete the reload when the animation finishes.
	GetWorld()->GetTimerManager().SetTimer(
		ReloadTimerHandle, this, &UCZWeaponComponent::FinishReload, FMath::Max(Duration, 0.1f), false);
}

void UCZWeaponComponent::SetAiming(bool bNewAiming)
{
	bWantsToAim = bNewAiming;
	// The actual FOV/DOF change is driven by the player camera reading
	// GetADSAlpha() each frame; here we only record intent.
}

//=============================================================================
// FIRING PIPELINE
//=============================================================================

bool UCZWeaponComponent::CanFire() const
{
	if (bIsReloading || CurrentClipAmmo <= 0)
	{
		return false;
	}
	// Fire-rate gate.
	const float Now = GetWorld()->GetTimeSeconds();
	const float FireInterval = 60.f / FMath::Max(RoundsPerMinute, 1.f);
	return (Now - LastFireTime) >= FireInterval;
}

void UCZWeaponComponent::FireOneShot()
{
	// Ran out mid-burst, or reload/ADS state changed — stop the cadence.
	if (!CanFire())
	{
		StopFire();
		return;
	}

	LastFireTime = GetWorld()->GetTimeSeconds();

	// Consume a round.
	--CurrentClipAmmo;
	OnAmmoChanged.Broadcast(CurrentClipAmmo, CurrentReserveAmmo);

	// Resolve the shot origin/direction from the player's camera so bullets go
	// exactly where the crosshair points, then add spread jitter.
	FVector CamLoc; FRotator CamRot;
	if (!GetCameraView(CamLoc, CamRot))
	{
		return;
	}
	const FVector AimDir = ApplySpread(CamRot.Vector());

	// Ballistics.
	switch (FireMode)
	{
	case ECZFireMode::Hitscan:    HandleHitscan(CamLoc, AimDir);    break;
	case ECZFireMode::Projectile: HandleProjectile(CamLoc, AimDir); break;
	}

	// Cosmetic + tactile feedback.
	const FVector MuzzleLoc = DoesSocketExist(MuzzleSocketName)
		? GetSocketLocation(MuzzleSocketName) : GetComponentLocation();
	PlayFireFeedback(MuzzleLoc);
	ApplyRecoil();
	ReportGunshotNoise(MuzzleLoc);

	// Spread grows with sustained fire.
	FireSpreadAccumulator = FMath::Min(FireSpreadAccumulator + FireSpreadPerShot, MaxFireSpreadDegrees);

	OnWeaponFired.Broadcast();

	// Auto-stop the cadence if that was the last round.
	if (CurrentClipAmmo <= 0)
	{
		StopFire();
	}
}

void UCZWeaponComponent::HandleHitscan(const FVector& Start, const FVector& AimDir)
{
	const FVector End = Start + AimDir * MaxRange;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CZWeaponTrace), /*bTraceComplex*/ true);
	Params.AddIgnoredActor(GetOwner()); // don't shoot ourselves
	Params.bReturnPhysicalMaterial = true; // needed for surface-based FX

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	const FVector TracerEnd = bHit ? Hit.ImpactPoint : End;

	// Muzzle-to-impact tracer beam (Niagara "Beam End" vector user parameter).
	if (TracerEffect)
	{
		const FVector MuzzleLoc = DoesSocketExist(MuzzleSocketName)
			? GetSocketLocation(MuzzleSocketName) : Start;
		if (UNiagaraComponent* Beam = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), TracerEffect, MuzzleLoc, FRotator::ZeroRotator))
		{
			Beam->SetVectorParameter(TEXT("BeamEnd"), TracerEnd);
		}
	}

	if (!bHit)
	{
		return;
	}

	// Surface-correct impact FX (blood, sparks, dust...).
	UCZImpactLibrary::SpawnImpactEffects(this, ImpactEffectSet, Hit);

	// Deal damage if the target can take it.
	if (AActor* HitActor = Hit.GetActor())
	{
		if (UCZHealthComponent* Health = HitActor->FindComponentByClass<UCZHealthComponent>())
		{
			const ECZHitZone Zone = UCZImpactLibrary::ResolveHitZoneFromBone(Hit.BoneName);
			const float ZoneMult = (Zone == ECZHitZone::Head) ? HeadMultiplier
				: (Zone == ECZHitZone::Limb) ? LimbMultiplier : 1.f;

			FCZDamageEvent DamageEvent;
			DamageEvent.Damage = Damage * ZoneMult;
			DamageEvent.HitZone = Zone;
			DamageEvent.HitLocation = Hit.ImpactPoint;
			DamageEvent.ShotDirection = AimDir;
			DamageEvent.ImpulseStrength = ImpactImpulse;
			DamageEvent.HitBoneName = Hit.BoneName;
			DamageEvent.Instigator = GetOwner();

			Health->ApplyDamage(DamageEvent);
		}
	}
}

void UCZWeaponComponent::HandleProjectile(const FVector& Start, const FVector& AimDir)
{
	if (!ProjectileClass)
	{
		UE_LOG(LogCerradoZero, Warning, TEXT("%s: FireMode is Projectile but ProjectileClass is unset."), *GetName());
		return;
	}

	// Spawn from the muzzle, but aim along the camera direction so the bullet
	// converges on the crosshair rather than the weapon's forward vector.
	const FVector MuzzleLoc = DoesSocketExist(MuzzleSocketName)
		? GetSocketLocation(MuzzleSocketName) : Start;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = Cast<APawn>(GetOwner());
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ACZProjectile* Proj = GetWorld()->SpawnActor<ACZProjectile>(
		ProjectileClass, MuzzleLoc, AimDir.Rotation(), SpawnParams))
	{
		Proj->InitProjectile(Damage, ImpactImpulse, HeadMultiplier, LimbMultiplier, GetOwner(), ImpactEffectSet);
	}
}

//=============================================================================
// FEEDBACK
//=============================================================================

void UCZWeaponComponent::PlayFireFeedback(const FVector& MuzzleLocation)
{
	// Muzzle flash, attached so it tracks the moving weapon for its lifetime.
	if (MuzzleFlash && DoesSocketExist(MuzzleSocketName))
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			MuzzleFlash, this, MuzzleSocketName, FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget, /*bAutoDestroy*/ true);
	}

	// Eject a physical bullet casing from the ejection port.
	if (CasingClass && DoesSocketExist(EjectionSocketName))
	{
		const FTransform EjectTM = GetSocketTransform(EjectionSocketName);
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.Owner = GetOwner();
		GetWorld()->SpawnActor<AActor>(CasingClass, EjectTM, SpawnParams);
	}

	// Loud, echoing gunshot.
	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, MuzzleLocation);
	}

	// First-person recoil pose on the arms.
	if (FireMontage)
	{
		if (UAnimInstance* Anim = GetArmsAnimInstance())
		{
			Anim->Montage_Play(FireMontage);
		}
	}

	// Camera shake sells the concussion; scaled down while aiming for control.
	if (FireCameraShake)
	{
		if (APawn* Pawn = Cast<APawn>(GetOwner()))
		{
			if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
			{
				const float ShakeScale = FMath::Lerp(1.f, ADSRecoilScale, ADSAlpha);
				PC->ClientStartCameraShake(FireCameraShake, ShakeScale);
			}
		}
	}
}

void UCZWeaponComponent::ApplyRecoil()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}
	AController* Controller = Pawn->GetController();
	if (!Controller)
	{
		return;
	}

	// ADS tightens recoil.
	const float Scale = FMath::Lerp(1.f, ADSRecoilScale, ADSAlpha);

	// Vertical muzzle climb (negative pitch input = camera rotates up in UE).
	const float PitchKick = RecoilPitchPerShot * Scale;
	// Horizontal jitter, biased randomly left/right for an organic pattern.
	const float YawKick = FMath::FRandRange(-RecoilYawPerShot, RecoilYawPerShot) * Scale;

	Pawn->AddControllerPitchInput(-PitchKick);
	Pawn->AddControllerYawInput(YawKick);

	// Remember the vertical kick so Tick can smoothly recover it (auto-recenter).
	RecoilToRecover += PitchKick;
}

void UCZWeaponComponent::ReportGunshotNoise(const FVector& Location)
{
	// Zombies with AI Hearing perception pick this up and switch to Chase.
	// The player instigator is the noise maker; range is designer-tunable.
	UAISense_Hearing::ReportNoiseEvent(
		this, Location, /*Loudness*/ 1.f, GetOwner(), GunshotNoiseRange, TEXT("Gunshot"));
}

//=============================================================================
// RELOAD
//=============================================================================

void UCZWeaponComponent::FinishReload()
{
	// Move as many rounds as needed from reserve into the magazine.
	const int32 Needed = MagazineSize - CurrentClipAmmo;
	const int32 ToLoad = FMath::Min(Needed, CurrentReserveAmmo);

	CurrentClipAmmo += ToLoad;
	CurrentReserveAmmo -= ToLoad;

	bIsReloading = false;
	OnAmmoChanged.Broadcast(CurrentClipAmmo, CurrentReserveAmmo);

	// If the trigger is still held after reloading, resume firing.
	if (bTriggerHeld)
	{
		StartFire();
	}
}

//=============================================================================
// PER-FRAME UPDATES
//=============================================================================

void UCZWeaponComponent::UpdateADSAndRecoil(float DeltaTime)
{
	// Smoothly move ADSAlpha toward the intent (1 aimed, 0 hip).
	const float ADSSpeed = (ADSTransitionTime > 0.f) ? (1.f / ADSTransitionTime) : 100.f;
	const float TargetAlpha = bWantsToAim ? 1.f : 0.f;
	ADSAlpha = FMath::FInterpConstantTo(ADSAlpha, TargetAlpha, DeltaTime, ADSSpeed);

	// Recover accumulated muzzle climb by rotating the view back down.
	if (RecoilToRecover > KINDA_SMALL_NUMBER)
	{
		if (APawn* Pawn = Cast<APawn>(GetOwner()))
		{
			const float Recover = FMath::Min(RecoilToRecover, RecoilRecoverySpeed * DeltaTime);
			// Positive pitch input rotates the camera back down toward neutral.
			Pawn->AddControllerPitchInput(Recover);
			RecoilToRecover -= Recover;
		}
	}
}

void UCZWeaponComponent::UpdateSpread(float DeltaTime)
{
	// Decay the fire-induced portion of spread over time.
	FireSpreadAccumulator = FMath::FInterpConstantTo(FireSpreadAccumulator, 0.f, DeltaTime, SpreadRecoverySpeed);

	// Movement contribution: scale by current planar speed vs. max speed.
	float MoveFactor = 0.f;
	if (const ACharacter* Ch = Cast<ACharacter>(GetOwner()))
	{
		if (const UCharacterMovementComponent* Move = Ch->GetCharacterMovement())
		{
			const float Speed = Move->Velocity.Size2D();
			const float MaxSpeed = FMath::Max(Move->GetMaxSpeed(), 1.f);
			MoveFactor = FMath::Clamp(Speed / MaxSpeed, 0.f, 1.f);
		}
	}

	// Sum the contributions, then let ADS collapse the cone to near-zero.
	float Spread = BaseSpreadDegrees + MovementSpreadDegrees * MoveFactor + FireSpreadAccumulator;
	const float ADSMult = FMath::Lerp(1.f, ADSSpreadScale, ADSAlpha);
	CurrentSpreadDegrees = Spread * ADSMult;
}

//=============================================================================
// HELPERS
//=============================================================================

bool UCZWeaponComponent::GetCameraView(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return false;
	}

	// Prefer the player camera manager so the trace matches the rendered view
	// exactly (including any camera lag/offsets).
	if (const APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			OutLocation = PC->PlayerCameraManager->GetCameraLocation();
			OutRotation = PC->PlayerCameraManager->GetCameraRotation();
			return true;
		}
	}

	// Fallback: pawn eyes (e.g. AI-driven weapons).
	Pawn->GetActorEyesViewPoint(OutLocation, OutRotation);
	return true;
}

FVector UCZWeaponComponent::ApplySpread(const FVector& AimDir) const
{
	if (CurrentSpreadDegrees <= KINDA_SMALL_NUMBER)
	{
		return AimDir;
	}
	// Random unit vector inside a cone whose half-angle is the current spread.
	const float HalfAngleRad = FMath::DegreesToRadians(CurrentSpreadDegrees);
	return FMath::VRandCone(AimDir, HalfAngleRad);
}

UAnimInstance* UCZWeaponComponent::GetArmsAnimInstance() const
{
	// The reload/fire montages live on the first-person ARMS mesh. The weapon is
	// attached to that mesh (at GripPoint), so its attach parent IS the arms —
	// this keeps us decoupled from how the character names its mesh components.
	if (USkeletalMeshComponent* ArmsMesh = Cast<USkeletalMeshComponent>(GetAttachParent()))
	{
		if (UAnimInstance* Anim = ArmsMesh->GetAnimInstance())
		{
			return Anim;
		}
	}
	// Fallback: the character's default mesh, then our own.
	if (const ACharacter* Ch = Cast<ACharacter>(GetOwner()))
	{
		if (USkeletalMeshComponent* Mesh = Ch->GetMesh())
		{
			if (UAnimInstance* Anim = Mesh->GetAnimInstance())
			{
				return Anim;
			}
		}
	}
	return GetAnimInstance();
}
