// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/CZTypes.h"
#include "CZWeaponComponent.generated.h"

class ACZProjectile;
class UCZImpactEffectSet;
class UNiagaraSystem;
class USoundBase;
class UCameraShakeBase;
class UAnimMontage;
class UAnimInstance;

// Ammo UI hook: (ClipAmmo, ReserveAmmo).
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCZOnAmmoChanged, int32, ClipAmmo, int32, ReserveAmmo);
// Fired every successful shot (drives HUD crosshair kick, etc.).
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCZOnWeaponFired);
// Fired when a reload begins (so the arms AnimBP / HUD can react).
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCZOnReloadStarted, float, ReloadDuration);

/**
 * UCZWeaponComponent
 * ------------------
 * A self-contained, modular firearm. It *is* the weapon's skeletal mesh
 * (attach it to the first-person arms and it renders the gun), and it owns the
 * complete firing pipeline:
 *
 *   input  -> fire gate (fire-rate + ammo) -> ballistics (hitscan/projectile)
 *          -> damage -> feedback (recoil, shake, muzzle flash, casing, sound)
 *
 * Everything a designer would tune is a UPROPERTY, so a whole new gun can be
 * authored as a Blueprint child of this component with different numbers and
 * assets — no C++ required. The pistol is just this component with pistol data.
 *
 * The component asks the owning pawn's controller for the camera view (trace
 * origin) and applies recoil to that controller; it never owns the camera.
 */
UCLASS(ClassGroup = (CerradoZero), meta = (BlueprintSpawnableComponent))
class CERRADOZERO_API UCZWeaponComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UCZWeaponComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	//=========================================================================
	// PUBLIC API — called by the player character in response to input.
	//=========================================================================

	/** Begin firing. Honors fire-rate for both semi and (future) auto guns. */
	UFUNCTION(BlueprintCallable, Category = "CZ|Weapon")
	void StartFire();

	/** Stop firing (release trigger). */
	UFUNCTION(BlueprintCallable, Category = "CZ|Weapon")
	void StopFire();

	/** Begin a reload. Chooses tactical vs. empty reload automatically. */
	UFUNCTION(BlueprintCallable, Category = "CZ|Weapon")
	void Reload();

	/** Set aim-down-sights state. The player reads GetADSAlpha() for FOV/DOF. */
	UFUNCTION(BlueprintCallable, Category = "CZ|Weapon")
	void SetAiming(bool bNewAiming);

	//=========================================================================
	// QUERIES — consumed by the player camera & HUD.
	//=========================================================================

	/** 0 = full hip, 1 = fully aimed. Smoothly interpolated. Drives FOV/DOF. */
	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	float GetADSAlpha() const { return ADSAlpha; }

	/** Target FOV the player camera should lerp toward while aiming. */
	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	float GetADSFieldOfView() const { return ADSFieldOfView; }

	/** Current crosshair spread in degrees (movement + fire + stance). */
	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	float GetCurrentSpreadDegrees() const { return CurrentSpreadDegrees; }

	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	int32 GetClipAmmo() const { return CurrentClipAmmo; }

	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	int32 GetReserveAmmo() const { return CurrentReserveAmmo; }

	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	bool IsReloading() const { return bIsReloading; }

	UFUNCTION(BlueprintPure, Category = "CZ|Weapon")
	bool IsAiming() const { return bWantsToAim; }

	//=========================================================================
	// DELEGATES
	//=========================================================================

	UPROPERTY(BlueprintAssignable, Category = "CZ|Weapon")
	FCZOnAmmoChanged OnAmmoChanged;

	UPROPERTY(BlueprintAssignable, Category = "CZ|Weapon")
	FCZOnWeaponFired OnWeaponFired;

	UPROPERTY(BlueprintAssignable, Category = "CZ|Weapon")
	FCZOnReloadStarted OnReloadStarted;

	//=========================================================================
	// DESIGNER-TUNABLE CONFIG (grouped for readability in the details panel).
	//=========================================================================

	// --- Ballistics ---------------------------------------------------------
	/** Instant line-trace (Hitscan) or spawned bullet (Projectile). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics")
	ECZFireMode FireMode = ECZFireMode::Hitscan;

	/** Base damage before zone multipliers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics", meta = (ClampMin = "0.0"))
	float Damage = 26.f;

	/** Damage multiplier for head hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics", meta = (ClampMin = "0.0"))
	float HeadMultiplier = 2.5f;

	/** Damage multiplier for limb hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics", meta = (ClampMin = "0.0"))
	float LimbMultiplier = 0.7f;

	/** Rounds per minute. Fire-rate gate = 60 / RoundsPerMinute seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics", meta = (ClampMin = "1.0"))
	float RoundsPerMinute = 360.f;

	/** Max hitscan range (cm). Also the projectile aim-solve distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics", meta = (ClampMin = "100.0"))
	float MaxRange = 15000.f;

	/** Physics impulse imparted to a ragdoll on a killing hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics", meta = (ClampMin = "0.0"))
	float ImpactImpulse = 35000.f;

	/** Projectile class used only when FireMode == Projectile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ballistics")
	TSubclassOf<ACZProjectile> ProjectileClass;

	// --- Ammo ---------------------------------------------------------------
	/** Rounds per magazine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ammo", meta = (ClampMin = "1"))
	int32 MagazineSize = 15;

	/** Rounds carried outside the current magazine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Ammo", meta = (ClampMin = "0"))
	int32 StartingReserveAmmo = 90;

	// --- Recoil / Spread ----------------------------------------------------
	/** Upward camera kick per shot (degrees). This is the muzzle climb. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Recoil", meta = (ClampMin = "0.0"))
	float RecoilPitchPerShot = 1.4f;

	/** Random horizontal kick per shot (+/- degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Recoil", meta = (ClampMin = "0.0"))
	float RecoilYawPerShot = 0.5f;

	/** How fast accumulated muzzle climb recovers back down (deg/sec). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Recoil", meta = (ClampMin = "0.0"))
	float RecoilRecoverySpeed = 8.f;

	/** ADS reduces recoil to this fraction (0.5 = half kick while aiming). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Recoil", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ADSRecoilScale = 0.55f;

	/** Camera shake played on each shot (author as a UCameraShakeBase BP). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Recoil")
	TSubclassOf<UCameraShakeBase> FireCameraShake;

	/** Baseline crosshair spread while standing still, hip-fire (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Spread", meta = (ClampMin = "0.0"))
	float BaseSpreadDegrees = 1.2f;

	/** Extra spread added at full sprint speed (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Spread", meta = (ClampMin = "0.0"))
	float MovementSpreadDegrees = 3.5f;

	/** Spread added per shot; decays over time. Makes rapid fire less accurate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Spread", meta = (ClampMin = "0.0"))
	float FireSpreadPerShot = 0.9f;

	/** Max fire-induced spread the above can accumulate to (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Spread", meta = (ClampMin = "0.0"))
	float MaxFireSpreadDegrees = 5.f;

	/** How fast fire-induced spread decays back to zero (deg/sec). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Spread", meta = (ClampMin = "0.0"))
	float SpreadRecoverySpeed = 6.f;

	/** ADS multiplies total spread by this (near-zero = pinpoint aimed shots). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Spread", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ADSSpreadScale = 0.1f;

	// --- Aim Down Sights ----------------------------------------------------
	/** Camera FOV while aimed (smaller = more zoom). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|ADS", meta = (ClampMin = "20.0", ClampMax = "120.0"))
	float ADSFieldOfView = 55.f;

	/** Seconds to fully raise/lower the sights. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|ADS", meta = (ClampMin = "0.01"))
	float ADSTransitionTime = 0.18f;

	// --- Feedback FX --------------------------------------------------------
	/** Socket on THIS mesh where the muzzle flash / trace originates. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|FX")
	FName MuzzleSocketName = TEXT("Muzzle");

	/** Socket where spent casings are ejected from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|FX")
	FName EjectionSocketName = TEXT("Ejection");

	/** Muzzle flash Niagara system. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|FX")
	TObjectPtr<UNiagaraSystem> MuzzleFlash = nullptr;

	/** Optional smoke/tracer beam Niagara (uses a "Beam End" user param). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|FX")
	TObjectPtr<UNiagaraSystem> TracerEffect = nullptr;

	/** Spent-casing physics actor ejected on each shot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|FX")
	TSubclassOf<AActor> CasingClass;

	/** Centralized surface -> impact FX data asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|FX")
	TObjectPtr<UCZImpactEffectSet> ImpactEffectSet = nullptr;

	// --- Audio --------------------------------------------------------------
	/** Loud, echoing gunshot (spatialized; also the AI's aggro noise event). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Audio")
	TObjectPtr<USoundBase> FireSound = nullptr;

	/** Click when trying to fire on an empty magazine. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Audio")
	TObjectPtr<USoundBase> DryFireSound = nullptr;

	/** Loudness (in cm) of the gunshot as an AI noise event for aggro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Audio", meta = (ClampMin = "0.0"))
	float GunshotNoiseRange = 3500.f;

	// --- Animation ----------------------------------------------------------
	/** First-person arms montage: tactical reload (round still chambered). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Anim")
	TObjectPtr<UAnimMontage> TacticalReloadMontage = nullptr;

	/** First-person arms montage: empty reload (slide locked back). Longer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Anim")
	TObjectPtr<UAnimMontage> EmptyReloadMontage = nullptr;

	/** First-person arms montage: fire recoil pose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Weapon|Anim")
	TObjectPtr<UAnimMontage> FireMontage = nullptr;

protected:
	virtual void BeginPlay() override;

private:
	//=========================================================================
	// INTERNALS
	//=========================================================================

	/** Fire exactly one round (called by the fire timer or single-shot input). */
	void FireOneShot();

	/** Whether the fire-rate gate currently permits a shot. */
	bool CanFire() const;

	/** Hitscan path: line trace from camera, resolve damage + FX. */
	void HandleHitscan(const FVector& Start, const FVector& AimDir);

	/** Projectile path: spawn a bullet actor aimed at the crosshair target. */
	void HandleProjectile(const FVector& Start, const FVector& AimDir);

	/** Fire-time cosmetic feedback: muzzle flash, casing, sound, montage, shake. */
	void PlayFireFeedback(const FVector& MuzzleLocation);

	/** Apply per-shot recoil kick to the owning controller. */
	void ApplyRecoil();

	/** Broadcast a spatial AI noise event so nearby zombies can hear the shot. */
	void ReportGunshotNoise(const FVector& Location);

	/** Finish the reload: move rounds from reserve into the magazine. */
	void FinishReload();

	/** Fetch the player's eye view (trace origin + aim direction). */
	bool GetCameraView(FVector& OutLocation, FRotator& OutRotation) const;

	/** Add spread cone jitter to an aim direction using CurrentSpreadDegrees. */
	FVector ApplySpread(const FVector& AimDir) const;

	/** Recompute CurrentSpreadDegrees from stance/movement/fire this tick. */
	void UpdateSpread(float DeltaTime);

	/** Interpolate ADSAlpha toward the target and recover recoil. */
	void UpdateADSAndRecoil(float DeltaTime);

	/** Convenience: the AnimInstance on the owning pawn's first-person arms. */
	UAnimInstance* GetArmsAnimInstance() const;

	//=========================================================================
	// RUNTIME STATE
	//=========================================================================

	UPROPERTY(VisibleAnywhere, Category = "CZ|Weapon|Runtime", meta = (AllowPrivateAccess = "true"))
	int32 CurrentClipAmmo = 0;

	UPROPERTY(VisibleAnywhere, Category = "CZ|Weapon|Runtime", meta = (AllowPrivateAccess = "true"))
	int32 CurrentReserveAmmo = 0;

	UPROPERTY(VisibleAnywhere, Category = "CZ|Weapon|Runtime", meta = (AllowPrivateAccess = "true"))
	bool bIsReloading = false;

	UPROPERTY(VisibleAnywhere, Category = "CZ|Weapon|Runtime", meta = (AllowPrivateAccess = "true"))
	bool bWantsToAim = false;

	UPROPERTY(VisibleAnywhere, Category = "CZ|Weapon|Runtime", meta = (AllowPrivateAccess = "true"))
	bool bTriggerHeld = false;

	/** 0..1 smoothed aim state. */
	float ADSAlpha = 0.f;

	/** Total crosshair spread this frame (degrees). */
	float CurrentSpreadDegrees = 0.f;

	/** Fire-induced component of spread; decays over time. */
	float FireSpreadAccumulator = 0.f;

	/** Accumulated muzzle climb we still owe recovery on (degrees). */
	float RecoilToRecover = 0.f;

	/** World time the last shot was fired (for the fire-rate gate). */
	float LastFireTime = -1000.f;

	/** Timers for the automatic fire cadence and reload completion. */
	FTimerHandle FireTimerHandle;
	FTimerHandle ReloadTimerHandle;
};
