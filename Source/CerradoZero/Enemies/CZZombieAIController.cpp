// Copyright Cerrado Zero. All Rights Reserved.

#include "Enemies/CZZombieAIController.h"
#include "Enemies/CZZombieCharacter.h"
#include "CerradoZero.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// Blackboard key names — keep these identical to the keys in BB_Zombie.
const FName ACZZombieAIController::BBKey_TargetActor(TEXT("TargetActor"));
const FName ACZZombieAIController::BBKey_LastKnownLocation(TEXT("LastKnownLocation"));
const FName ACZZombieAIController::BBKey_State(TEXT("State"));
const FName ACZZombieAIController::BBKey_HomeLocation(TEXT("HomeLocation"));

ACZZombieAIController::ACZZombieAIController()
{
	// --- Build the perception component with sight + hearing. ---
	PerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("PerceptionComponent"));

	// SIGHT: line-of-sight detection with a forget radius and FOV cone.
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = SightRadius;
	SightConfig->LoseSightRadius = LoseSightRadius;
	SightConfig->PeripheralVisionAngleDegrees = SightFOV * 0.5f;
	SightConfig->SetMaxAge(TargetForgetTime);
	// Zombies are hostile to everything — detect all affiliations.
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	// HEARING: this is what makes gunshots draw the horde.
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 4000.f;
	HearingConfig->SetMaxAge(TargetForgetTime);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	PerceptionComponent->ConfigureSense(*SightConfig);
	PerceptionComponent->ConfigureSense(*HearingConfig);
	PerceptionComponent->SetDominantSense(UAISenseConfig_Sight::StaticClass());
}

void ACZZombieAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// Subscribe to perception updates now that we have a valid pawn.
	if (PerceptionComponent)
	{
		PerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(this, &ACZZombieAIController::OnPerceptionUpdated);
	}

	// Boot the Behavior Tree (this also initializes the Blackboard asset that
	// the tree references).
	if (BehaviorTreeAsset)
	{
		if (UBlackboardComponent* BB = nullptr; UseBlackboard(BehaviorTreeAsset->BlackboardAsset, BB))
		{
			// Seed the "home" location so the wander state roams around spawn.
			BB->SetValueAsVector(BBKey_HomeLocation, InPawn->GetActorLocation());
			BB->SetValueAsEnum(BBKey_State, (uint8)ECZZombieState::Idle);
		}
		RunBehaviorTree(BehaviorTreeAsset);
	}
	else
	{
		UE_LOG(LogCerradoZero, Warning, TEXT("%s has no BehaviorTreeAsset assigned."), *GetName());
	}
}

void ACZZombieAIController::OnPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!BB || !Actor)
	{
		return;
	}

	// Dead zombies don't perceive.
	if (const ACZZombieCharacter* SelfZombie = Cast<ACZZombieCharacter>(GetPawn()))
	{
		if (SelfZombie->IsDead())
		{
			return;
		}
	}

	// Only chase the player pawn (ignore other stimuli sources like corpses).
	const ACharacter* PlayerChar = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (Actor != PlayerChar)
	{
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		// Acquired (or re-acquired) the player: enter Chase and cancel any
		// pending "forget" timer.
		GetWorldTimerManager().ClearTimer(ForgetTimerHandle);

		BB->SetValueAsObject(BBKey_TargetActor, Actor);
		BB->SetValueAsVector(BBKey_LastKnownLocation, Stimulus.StimulusLocation);
		BB->SetValueAsEnum(BBKey_State, (uint8)ECZZombieState::Chase);

		// Snap to chase speed and scream on first acquisition.
		if (ACZZombieCharacter* Zombie = Cast<ACZZombieCharacter>(GetPawn()))
		{
			Zombie->GetCharacterMovement()->MaxWalkSpeed = Zombie->ChaseSpeed;
			if (Zombie->AggroScreamSound)
			{
				UGameplayStatics::SpawnSoundAttached(Zombie->AggroScreamSound, Zombie->GetMesh());
			}
		}
	}
	else
	{
		// Lost the stimulus. Remember the last spot and start a forget timer;
		// the tree will investigate LastKnownLocation until it expires.
		BB->SetValueAsVector(BBKey_LastKnownLocation, Stimulus.StimulusLocation);
		GetWorldTimerManager().SetTimer(
			ForgetTimerHandle, this, &ACZZombieAIController::ForgetTarget, TargetForgetTime, false);
	}
}

void ACZZombieAIController::ForgetTarget()
{
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		BB->ClearValue(BBKey_TargetActor);
		BB->SetValueAsEnum(BBKey_State, (uint8)ECZZombieState::Idle);

		// Drop back to a shuffling wander.
		if (ACZZombieCharacter* Zombie = Cast<ACZZombieCharacter>(GetPawn()))
		{
			Zombie->GetCharacterMovement()->MaxWalkSpeed = Zombie->WanderSpeed;
		}
	}
}
