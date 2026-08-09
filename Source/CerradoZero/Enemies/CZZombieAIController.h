// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h" // FAIStimulus (needed by the UFUNCTION)
#include "CZZombieAIController.generated.h"

class UBehaviorTree;
class UBlackboardComponent;
class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;

/**
 * ACZZombieAIController
 * ---------------------
 * The zombie's "brain". It wires AI Perception (Sight + Hearing) to the
 * Blackboard and runs the Behavior Tree that implements the state machine:
 *
 *      Idle/Wander  --(sees or hears player)-->  Chase  --(in range)-->  Attack
 *           ^-----------------(loses player, timeout)------------------------|
 *
 * Perception writes three Blackboard values that the tree reads:
 *   - TargetActor    (Object)  : the player, when sensed; cleared on loss.
 *   - LastKnownLocation (Vector): where we last saw/heard the player.
 *   - State          (Enum)    : ECZZombieState for anim + tree branching.
 *
 * The controller only translates *stimuli into blackboard state*; the actual
 * behavior (move-to, attack, wander) lives in the Behavior Tree + BT tasks.
 */
UCLASS()
class CERRADOZERO_API ACZZombieAIController : public AAIController
{
	GENERATED_BODY()

public:
	ACZZombieAIController();

	virtual void OnPossess(APawn* InPawn) override;

	//=========================================================================
	// BLACKBOARD KEY NAMES — must match the Blackboard asset exactly.
	// Exposed so the same string literals are never duplicated by hand.
	//=========================================================================
	static const FName BBKey_TargetActor;
	static const FName BBKey_LastKnownLocation;
	static const FName BBKey_State;
	static const FName BBKey_HomeLocation;

protected:
	/** The Behavior Tree asset to run (assign in the AI controller Blueprint). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CZ|AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/** Perception component owning the sight + hearing senses. */
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "CZ|AI")
	TObjectPtr<UAIPerceptionComponent> PerceptionComponent;

	//=========================================================================
	// SENSE TUNING (designer-facing)
	//=========================================================================

	/** How far the zombie can see (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CZ|AI|Sight", meta = (ClampMin = "0.0"))
	float SightRadius = 1600.f;

	/** Distance at which an already-seen target is lost (cm). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CZ|AI|Sight", meta = (ClampMin = "0.0"))
	float LoseSightRadius = 2000.f;

	/** Field of view for sight (full angle, degrees). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CZ|AI|Sight", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float SightFOV = 110.f;

	/** How long a lost target is remembered before giving up (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "CZ|AI", meta = (ClampMin = "0.0"))
	float TargetForgetTime = 6.f;

private:
	/** Perception callback: routes sight/hearing stimuli into the Blackboard. */
	UFUNCTION()
	void OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	/** Timer callback: clears the target after TargetForgetTime with no senses. */
	void ForgetTarget();

	// Sense configs, held so we can tune them from the UPROPERTYs above.
	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	FTimerHandle ForgetTimerHandle;
};
