// Fill out your copyright notice in the Description page of Project Settings.


#include "GoalSaveTask.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "GameFramework/Character.h"

/**
 * Perform save ball when enemy infront of goal and sees player with a ball infront.
 * @param OwnerComp Owner comp
 * @param NodeMemory Node
 * @return Succeed save ball task
 */
EBTNodeResult::Type UGoalSaveTask::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	if (!AICon)
		return EBTNodeResult::Failed;

	ACharacter* AIPawn = Cast<ACharacter>(AICon->GetPawn());
	if (!AIPawn)
		return EBTNodeResult::Failed;

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Blackboard)
		return EBTNodeResult::Failed;

	bool bPlayerHasBall = Blackboard->GetValueAsBool("PlayerHasBall");
	bool bInFrontOfGoal = Blackboard->GetValueAsBool("IsInFrontOfGoal");

	if (!(bPlayerHasBall && bInFrontOfGoal))
	{
		return EBTNodeResult::Failed;
	}
	
	// Random left or right jump to save ball
	bool bJumpRight = FMath::RandBool();
	FVector JumpDir = FVector::CrossProduct(AIPawn->GetActorForwardVector(), FVector::UpVector);
	if (!bJumpRight)
	{
		JumpDir *= -1;
	}

	FVector JumpTarget = AIPawn->GetActorLocation() + JumpDir * 300.0f;
	FVector LaunchVelocity = (JumpTarget - AIPawn->GetActorLocation()).GetSafeNormal() * 500.0f + FVector(0, 0, 300.0f);
	AIPawn->LaunchCharacter(LaunchVelocity, true, true);

	if (!Blackboard->GetValueAsBool("PlayerHasBall") ||
	!Blackboard->GetValueAsBool("IsInFrontOfGoal"))
	{
		return EBTNodeResult::Failed; // Abort task
	}

	return EBTNodeResult::Succeeded;
	

}
