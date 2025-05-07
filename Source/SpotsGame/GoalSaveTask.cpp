// Fill out your copyright notice in the Description page of Project Settings.


#include "GoalSaveTask.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "GameFramework/Character.h"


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

	// Jump logic every 2 seconds (optional throttling can be added here)

	// Random left or right jump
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
	
	// AAIController* AICon = OwnerComp.GetAIOwner();
	// if (!AICon)
	// 	return EBTNodeResult::Failed;
	//
	// ACharacter* AIPawn = Cast<ACharacter>(AICon->GetPawn());
	// if (!AIPawn)
	// 	return EBTNodeResult::Failed;
	//
	// UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	// if (!Blackboard)
	// 	return EBTNodeResult::Failed;
	//
	// // Ensure conditions are met
	// bool bPlayerHasBall = Blackboard->GetValueAsBool("PlayerHasBall");
	// bool bHeadingToGoal = Blackboard->GetValueAsBool("PlayerHeadingToGoal");
	// bool bInFrontOfGoal = Blackboard->GetValueAsBool("IsInFrontOfGoal");
	//
	// if (!(bPlayerHasBall && bHeadingToGoal && bInFrontOfGoal))
	// {
	// 	return EBTNodeResult::Failed;
	// }
	//
	// // Randomly decide jump direction: left or right
	// bool bJumpRight = FMath::RandBool();
	// FVector JumpDir = FVector::CrossProduct(AIPawn->GetActorForwardVector(), FVector::UpVector);
	// if (!bJumpRight)
	// {
	// 	JumpDir *= -1;  // Flip to left
	// }
	//
	// // Compute jump target and velocity
	// FVector JumpTarget = AIPawn->GetActorLocation() + JumpDir * 300.0f;
	// FVector LaunchVelocity = (JumpTarget - AIPawn->GetActorLocation()).GetSafeNormal() * 1000.0f + FVector(0, 0, 300.0f);
	//
	// AIPawn->LaunchCharacter(LaunchVelocity, true, true);
	//
	// return EBTNodeResult::Succeeded;





	
	// AAIController* AICon = OwnerComp.GetAIOwner();
	// if (!AICon)
	// 	return EBTNodeResult::Failed;
	//
	// ACharacter* AIPawn = Cast<ACharacter>(AICon->GetPawn());
	// if (!AIPawn)
	// 	return EBTNodeResult::Failed;
	//
	// UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	// if (!Blackboard)
	// 	return EBTNodeResult::Failed;
	//
	// FVector BallLocation = Blackboard->GetValueAsVector("BallPosition");  // Make sure this matches blackboard key name
	// FVector EnemyLocation = AIPawn->GetActorLocation();
	// FVector BallDirection = (BallLocation - EnemyLocation).GetSafeNormal();
	//
	// FVector JumpDir = FVector::CrossProduct(AIPawn->GetActorForwardVector(), FVector::UpVector);
	// FVector JumpTarget = EnemyLocation + JumpDir * 300.0f;
	//
	// // Switch sides based on where the ball is coming from
	// if (FVector::DotProduct(JumpDir, BallDirection) < 0)
	// {
	// 	JumpTarget = EnemyLocation - JumpDir * 300.0f;
	// }
	//
	// FVector LaunchVelocity = (JumpTarget - EnemyLocation).GetSafeNormal() * 1000.0f + FVector(0, 0, 300.0f);
	//
	// AIPawn->LaunchCharacter(LaunchVelocity, true, true);
	//
	// return EBTNodeResult::Succeeded;
}
