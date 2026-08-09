// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_ZombieAttack.generated.h"

/**
 * UBTTask_ZombieAttack
 * --------------------
 * Behavior Tree leaf that triggers the possessed zombie's melee swing and
 * waits for it to finish before succeeding. Placed under the "Attack" branch
 * of the tree, guarded by a distance decorator (target within AttackRange).
 */
UCLASS()
class CERRADOZERO_API UBTTask_ZombieAttack : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_ZombieAttack();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
