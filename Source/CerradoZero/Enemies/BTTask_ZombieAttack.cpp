// Copyright Cerrado Zero. All Rights Reserved.

#include "Enemies/BTTask_ZombieAttack.h"
#include "Enemies/CZZombieCharacter.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"

UBTTask_ZombieAttack::UBTTask_ZombieAttack()
{
	NodeName = TEXT("Zombie Melee Attack");
	// We need TickTask to poll for the swing finishing.
	bNotifyTick = true;
}

EBTNodeResult::Type UBTTask_ZombieAttack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	ACZZombieCharacter* Zombie = AICon ? Cast<ACZZombieCharacter>(AICon->GetPawn()) : nullptr;
	if (!Zombie || Zombie->IsDead())
	{
		return EBTNodeResult::Failed;
	}

	// Kick off the lunge. The task then stays InProgress until the swing ends.
	Zombie->PerformAttack();
	return EBTNodeResult::InProgress;
}

void UBTTask_ZombieAttack::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	ACZZombieCharacter* Zombie = AICon ? Cast<ACZZombieCharacter>(AICon->GetPawn()) : nullptr;

	// Finish once the zombie is done swinging (or died mid-swing).
	if (!Zombie || Zombie->IsDead())
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
		return;
	}

	if (!Zombie->IsAttacking())
	{
		FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
	}
}
