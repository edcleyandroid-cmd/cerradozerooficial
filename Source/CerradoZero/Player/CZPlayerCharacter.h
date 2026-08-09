// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/CZTypes.h"
#include "CZPlayerCharacter.generated.h"

class UCameraComponent;
class USkeletalMeshComponent;
class UCZWeaponComponent;
class UCZHealthComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

/**
 * ACZPlayerCharacter
 * ------------------
 * The first-person survivor. Owns the camera, the first-person arms mesh, the
 * equipped weapon, and the health component. Responsibilities:
 *
 *   - Enhanced-Input driven movement: walk / sprint / crouch with inertia.
 *   - Procedural camera bob (locomotion) + breathing idle sway.
 *   - ADS: interpolates camera FOV and depth-of-field from the equipped weapon.
 *   - Routes fire / aim / reload input into the modular weapon component.
 *
 * All feel values are UPROPERTYs so designers can tune the game from the
 * details panel without recompiling.
 */
UCLASS()
class CERRADOZERO_API ACZPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ACZPlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "CZ|Player")
	ECZStance GetStance() const { return Stance; }

	UFUNCTION(BlueprintPure, Category = "CZ|Player")
	UCZWeaponComponent* GetWeapon() const { return WeaponComponent; }

protected:
	virtual void BeginPlay() override;

	//=========================================================================
	// COMPONENTS
	//=========================================================================

	/** First-person camera at eye height, parented to the capsule. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Components")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	/** First-person arms mesh (owner-only). Plays reload/fire montages. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Components")
	TObjectPtr<USkeletalMeshComponent> ArmsMesh;

	/** The modular weapon (pistol). Attached to the arms' weapon socket. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Components")
	TObjectPtr<UCZWeaponComponent> WeaponComponent;

	/** Player hit points. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CZ|Components")
	TObjectPtr<UCZHealthComponent> HealthComponent;

	//=========================================================================
	// ENHANCED INPUT ASSETS (assigned in the character Blueprint).
	//=========================================================================

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Input")
	TObjectPtr<UInputAction> ReloadAction;

	//=========================================================================
	// MOVEMENT FEEL (designer-tunable)
	//=========================================================================

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Movement", meta = (ClampMin = "0.0"))
	float WalkSpeed = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Movement", meta = (ClampMin = "0.0"))
	float SprintSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Movement", meta = (ClampMin = "0.0"))
	float CrouchSpeed = 170.f;

	/** Mouse/stick look sensitivity multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Movement", meta = (ClampMin = "0.0"))
	float LookSensitivity = 1.f;

	//=========================================================================
	// CAMERA FEEL (bob, breathing, inertia)
	//=========================================================================

	/** Master switch for procedural camera bob. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel")
	bool bEnableCameraBob = true;

	/** Vertical bob amplitude at full walk speed (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel", meta = (ClampMin = "0.0"))
	float BobVerticalAmount = 1.6f;

	/** Horizontal sway amplitude at full walk speed (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel", meta = (ClampMin = "0.0"))
	float BobHorizontalAmount = 1.1f;

	/** Steps per second scalar; higher = faster bob cadence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel", meta = (ClampMin = "0.0"))
	float BobFrequency = 9.f;

	/** Idle breathing vertical amplitude (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel", meta = (ClampMin = "0.0"))
	float BreathAmount = 0.35f;

	/** Idle breathing cycles per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel", meta = (ClampMin = "0.0"))
	float BreathFrequency = 1.1f;

	/** How fast the bob/breath offset blends in and out (higher = snappier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|Camera Feel", meta = (ClampMin = "0.0"))
	float BobBlendSpeed = 10.f;

	//=========================================================================
	// ADS CAMERA (FOV + depth of field)
	//=========================================================================

	/** Hip-fire field of view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|ADS", meta = (ClampMin = "40.0", ClampMax = "120.0"))
	float DefaultFOV = 90.f;

	/** DOF focal distance while aiming (cm). Nearer = stronger background blur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|ADS", meta = (ClampMin = "0.0"))
	float ADSFocalDistance = 600.f;

	/** DOF f-stop while aiming. Lower = shallower depth of field. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CZ|ADS", meta = (ClampMin = "0.5"))
	float ADSAperture = 1.4f;

private:
	//=========================================================================
	// INPUT HANDLERS
	//=========================================================================
	void Input_Move(const FInputActionValue& Value);
	void Input_Look(const FInputActionValue& Value);
	void Input_SprintStart(const FInputActionValue& Value);
	void Input_SprintStop(const FInputActionValue& Value);
	void Input_CrouchToggle(const FInputActionValue& Value);
	void Input_FireStart(const FInputActionValue& Value);
	void Input_FireStop(const FInputActionValue& Value);
	void Input_AimStart(const FInputActionValue& Value);
	void Input_AimStop(const FInputActionValue& Value);
	void Input_Reload(const FInputActionValue& Value);

	//=========================================================================
	// INTERNAL UPDATES
	//=========================================================================
	void UpdateStanceSpeed();
	void UpdateCameraBob(float DeltaSeconds);
	void UpdateADSCamera(float DeltaSeconds);

	/** Death reaction bound to the health component's OnDeath. */
	UFUNCTION()
	void HandleDeath(const FCZDamageEvent& KillingBlow);

	//=========================================================================
	// RUNTIME STATE
	//=========================================================================

	/** Current stance, derived from sprint/crouch input + movement. */
	ECZStance Stance = ECZStance::Standing;

	/** True while the sprint key is held (only applies when moving forward). */
	bool bWantsToSprint = false;

	/** The camera's authored local position; bob is applied as an offset to it. */
	FVector CameraBaseLocation = FVector::ZeroVector;

	/** Phase accumulators for the bob/breath sines. */
	float BobTime = 0.f;
	float BreathTime = 0.f;

	/** Smoothed bob offset currently applied to the camera. */
	FVector CurrentBobOffset = FVector::ZeroVector;
};
