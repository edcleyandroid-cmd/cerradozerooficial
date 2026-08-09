// Copyright Cerrado Zero. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_FindWanderLocation.generated.h"

/**
 * UBTTask_FindWanderLocation
 * --------------------------
 * Picks a random reachable point on the NavMesh within WanderRadius of the
 * zombie's home location and writes it to a Blackboard vector key. The tree
 * then runs a MoveTo on that key for aimless shuffling in the Idle state.
 */
UCLASS()
class CERRADOZERO_API UBTTask_FindWanderLocation : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_FindWanderLocation();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	/** Blackboard vector key to receive the chosen wander destination. */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	struct FBlackboardKeySelector DestinationKey;

	/** Blackboard vector key holding the zombie's home/anchor location. */
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	struct FBlackboardKeySelector HomeKey;

	/** How far from home the zombie is allowed to wander (cm). */
	UPROPERTY(EditAnywhere, Category = "Wander", meta = (ClampMin = "100.0"))
	float WanderRadius = 800.f;
};
