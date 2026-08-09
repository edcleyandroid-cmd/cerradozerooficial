// Copyright Cerrado Zero. All Rights Reserved.

#include "Enemies/BTTask_FindWanderLocation.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "NavigationSystem.h"

UBTTask_FindWanderLocation::UBTTask_FindWanderLocation()
{
	NodeName = TEXT("Find Wander Location");

	// Constrain the key selectors to vector keys in the editor UI.
	DestinationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindWanderLocation, DestinationKey));
	HomeKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindWanderLocation, HomeKey));
}

EBTNodeResult::Type UBTTask_FindWanderLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	APawn* Pawn = AICon ? AICon->GetPawn() : nullptr;
	if (!AICon || !BB || !Pawn)
	{
		return EBTNodeResult::Failed;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(Pawn->GetWorld());
	if (!NavSys)
	{
		return EBTNodeResult::Failed;
	}

	// Anchor the wander around home if provided, else around the pawn itself.
	const FVector Origin = BB->IsVectorValueSet(HomeKey.SelectedKeyName)
		? BB->GetValueAsVector(HomeKey.SelectedKeyName)
		: Pawn->GetActorLocation();

	// Sample a random NavMesh-reachable point inside the radius.
	FNavLocation Result;
	if (NavSys->GetRandomReachablePointInRadius(Origin, WanderRadius, Result))
	{
		BB->SetValueAsVector(DestinationKey.SelectedKeyName, Result.Location);
		return EBTNodeResult::Succeeded;
	}

	return EBTNodeResult::Failed;
}
