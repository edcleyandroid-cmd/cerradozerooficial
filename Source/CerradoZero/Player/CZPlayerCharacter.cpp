// Copyright Cerrado Zero. All Rights Reserved.

#include "Player/CZPlayerCharacter.h"
#include "Weapons/CZWeaponComponent.h"
#include "Combat/CZHealthComponent.h"
#include "CerradoZero.h"

#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"

ACZPlayerCharacter::ACZPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Capsule roughly a standing human.
	GetCapsuleComponent()->InitCapsuleSize(34.f, 92.f);

	// --- Camera at eye height, parented to the capsule so look rotates it. ---
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 70.f)); // eye height
	FirstPersonCamera->bUsePawnControlRotation = true;               // mouse look drives the camera
	FirstPersonCamera->FieldOfView = DefaultFOV;

	// --- First-person arms, visible only to the owning player. ---
	ArmsMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ArmsMesh"));
	ArmsMesh->SetupAttachment(FirstPersonCamera);
	ArmsMesh->SetOnlyOwnerSee(true);       // classic FP: third parties never see the arms
	ArmsMesh->bCastDynamicShadow = false;
	ArmsMesh->CastShadow = false;
	ArmsMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ArmsMesh->SetRelativeLocation(FVector(0.f, 0.f, -12.f));

	// --- Modular weapon, attached to the arms' hand/weapon socket. ---
	WeaponComponent = CreateDefaultSubobject<UCZWeaponComponent>(TEXT("WeaponComponent"));
	WeaponComponent->SetupAttachment(ArmsMesh, TEXT("GripPoint"));
	WeaponComponent->SetOnlyOwnerSee(true);

	// --- Health. ---
	HealthComponent = CreateDefaultSubobject<UCZHealthComponent>(TEXT("HealthComponent"));

	// --- Movement feel: face movement is off (FP), let the controller yaw us. ---
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;

	// Inertia: heavier acceleration and lower friction so starts/stops glide a
	// little instead of snapping. Designers can dial this per-feel.
	GetCharacterMovement()->MaxAcceleration = 1400.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 900.f;
	GetCharacterMovement()->GroundFriction = 6.f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.f;
	GetCharacterMovement()->AirControl = 0.35f;
}

void ACZPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	FirstPersonCamera->FieldOfView = DefaultFOV;
	CameraBaseLocation = FirstPersonCamera->GetRelativeLocation();

	// Register the Enhanced Input mapping context for this player.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	// React to our own death.
	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &ACZPlayerCharacter::HandleDeath);
	}
}

//=============================================================================
// INPUT BINDING
//=============================================================================

void ACZPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		UE_LOG(LogCerradoZero, Error, TEXT("Enhanced Input Component missing — set it as the default in Project Settings > Input."));
		return;
	}

	if (MoveAction)   EIC->BindAction(MoveAction,   ETriggerEvent::Triggered, this, &ACZPlayerCharacter::Input_Move);
	if (LookAction)   EIC->BindAction(LookAction,   ETriggerEvent::Triggered, this, &ACZPlayerCharacter::Input_Look);
	if (JumpAction)
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started,   this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (SprintAction)
	{
		EIC->BindAction(SprintAction, ETriggerEvent::Started,   this, &ACZPlayerCharacter::Input_SprintStart);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &ACZPlayerCharacter::Input_SprintStop);
	}
	if (CrouchAction) EIC->BindAction(CrouchAction, ETriggerEvent::Started, this, &ACZPlayerCharacter::Input_CrouchToggle);
	if (FireAction)
	{
		EIC->BindAction(FireAction, ETriggerEvent::Started,   this, &ACZPlayerCharacter::Input_FireStart);
		EIC->BindAction(FireAction, ETriggerEvent::Completed, this, &ACZPlayerCharacter::Input_FireStop);
	}
	if (AimAction)
	{
		EIC->BindAction(AimAction, ETriggerEvent::Started,   this, &ACZPlayerCharacter::Input_AimStart);
		EIC->BindAction(AimAction, ETriggerEvent::Completed, this, &ACZPlayerCharacter::Input_AimStop);
	}
	if (ReloadAction) EIC->BindAction(ReloadAction, ETriggerEvent::Started, this, &ACZPlayerCharacter::Input_Reload);
}

void ACZPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Controller)
	{
		// Move relative to where we're looking (yaw only).
		const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector Right   = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(Forward, Axis.Y);
		AddMovementInput(Right,   Axis.X);
	}
}

void ACZPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X * LookSensitivity);
	AddControllerPitchInput(Axis.Y * LookSensitivity);
}

void ACZPlayerCharacter::Input_SprintStart(const FInputActionValue&) { bWantsToSprint = true;  UpdateStanceSpeed(); }
void ACZPlayerCharacter::Input_SprintStop(const FInputActionValue&)  { bWantsToSprint = false; UpdateStanceSpeed(); }

void ACZPlayerCharacter::Input_CrouchToggle(const FInputActionValue&)
{
	// Toggle crouch. Uncrouch requires headroom (engine handles the check).
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
	UpdateStanceSpeed();
}

void ACZPlayerCharacter::Input_FireStart(const FInputActionValue&) { if (WeaponComponent) WeaponComponent->StartFire(); }
void ACZPlayerCharacter::Input_FireStop(const FInputActionValue&)  { if (WeaponComponent) WeaponComponent->StopFire();  }
void ACZPlayerCharacter::Input_AimStart(const FInputActionValue&)  { if (WeaponComponent) WeaponComponent->SetAiming(true);  }
void ACZPlayerCharacter::Input_AimStop(const FInputActionValue&)   { if (WeaponComponent) WeaponComponent->SetAiming(false); }
void ACZPlayerCharacter::Input_Reload(const FInputActionValue&)    { if (WeaponComponent) WeaponComponent->Reload(); }

//=============================================================================
// TICK
//=============================================================================

void ACZPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateStanceSpeed();
	UpdateCameraBob(DeltaSeconds);
	UpdateADSCamera(DeltaSeconds);
}

void ACZPlayerCharacter::UpdateStanceSpeed()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move)
	{
		return;
	}

	// Sprint only counts when crouch-free and actually moving forward-ish.
	const bool bMovingForward = FVector::DotProduct(GetVelocity().GetSafeNormal2D(), GetActorForwardVector()) > 0.5f;
	const bool bCanSprint = bWantsToSprint && !bIsCrouched && bMovingForward && !GetVelocity().IsNearlyZero();

	if (bIsCrouched)
	{
		Stance = ECZStance::Crouching;
		Move->MaxWalkSpeedCrouched = CrouchSpeed;
	}
	else if (bCanSprint)
	{
		Stance = ECZStance::Sprinting;
		Move->MaxWalkSpeed = SprintSpeed;
	}
	else
	{
		Stance = ECZStance::Standing;
		Move->MaxWalkSpeed = WalkSpeed;
	}

	// Aiming while sprinting doesn't make sense — drop out of sprint when ADS.
	if (WeaponComponent && WeaponComponent->IsAiming() && Stance == ECZStance::Sprinting)
	{
		Stance = ECZStance::Standing;
		Move->MaxWalkSpeed = WalkSpeed;
	}
}

//=============================================================================
// CAMERA BOB + BREATHING
//=============================================================================

void ACZPlayerCharacter::UpdateCameraBob(float DeltaSeconds)
{
	if (!bEnableCameraBob || !FirstPersonCamera)
	{
		return;
	}

	const float Speed2D = GetVelocity().Size2D();
	const float MaxSpeed = FMath::Max(GetCharacterMovement()->GetMaxSpeed(), 1.f);
	const float SpeedAlpha = FMath::Clamp(Speed2D / MaxSpeed, 0.f, 1.f);

	FVector TargetOffset = FVector::ZeroVector;

	if (SpeedAlpha > 0.05f)
	{
		// LOCOMOTION BOB: advance the bob phase with speed, then sample sines.
		// Vertical uses 2x the horizontal frequency so the head "bobs" twice
		// per stride while swaying once — the classic walk-cycle figure-8.
		BobTime += DeltaSeconds * BobFrequency * (0.5f + SpeedAlpha);
		const float Vert = FMath::Sin(BobTime * 2.f) * BobVerticalAmount * SpeedAlpha;
		const float Horiz = FMath::Cos(BobTime) * BobHorizontalAmount * SpeedAlpha;
		TargetOffset = FVector(0.f, Horiz, Vert);
	}
	else
	{
		// IDLE BREATHING: slow vertical sway when essentially stationary.
		BreathTime += DeltaSeconds * BreathFrequency;
		const float Breath = FMath::Sin(BreathTime * 2.f * PI) * BreathAmount;
		TargetOffset = FVector(0.f, 0.f, Breath);
	}

	// Smoothly blend toward the target offset so transitions never pop.
	CurrentBobOffset = FMath::VInterpTo(CurrentBobOffset, TargetOffset, DeltaSeconds, BobBlendSpeed);
	FirstPersonCamera->SetRelativeLocation(CameraBaseLocation + CurrentBobOffset);
}

//=============================================================================
// ADS CAMERA (FOV + DOF)
//=============================================================================

void ACZPlayerCharacter::UpdateADSCamera(float DeltaSeconds)
{
	if (!WeaponComponent || !FirstPersonCamera)
	{
		return;
	}

	// The weapon already smooths its ADS alpha; we just consume it.
	const float Alpha = WeaponComponent->GetADSAlpha();

	// FOV zoom: hip -> weapon's ADS FOV.
	const float TargetFOV = FMath::Lerp(DefaultFOV, WeaponComponent->GetADSFieldOfView(), Alpha);
	FirstPersonCamera->SetFieldOfView(TargetFOV);

	// Depth of field: engage a shallow focus when aimed so the background
	// softens cinematically. Blended by the same alpha.
	FPostProcessSettings& PP = FirstPersonCamera->PostProcessSettings;
	PP.bOverride_DepthOfFieldFocalDistance = true;
	PP.bOverride_DepthOfFieldFstop = true;

	// f/22 is effectively no blur; interpolate down to the aimed aperture.
	PP.DepthOfFieldFocalDistance = ADSFocalDistance;
	PP.DepthOfFieldFstop = FMath::Lerp(22.f, ADSAperture, Alpha);
}

//=============================================================================
// DEATH
//=============================================================================

void ACZPlayerCharacter::HandleDeath(const FCZDamageEvent& KillingBlow)
{
	UE_LOG(LogCerradoZero, Log, TEXT("Player died."));

	// Disable input and let the game mode / HUD handle the death screen.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
	if (WeaponComponent)
	{
		WeaponComponent->StopFire();
	}
	// A full game would trigger a death camera / respawn flow here.
}
