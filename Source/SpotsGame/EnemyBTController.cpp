// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyBTController.h"
#include "Ball.h"
#include "SpotsGameState.h"
#include "SpotsGameCharacter.h"
#include "EngineUtils.h"
#include "Goal.h"
#include "ProfilingDebugging/CookStats.h"


AEnemyBTController::AEnemyBTController()
{
	PrimaryActorTick.bCanEverTick = true;
    SightConfiguration = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Sight Configuration"));
    SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception Component")));

	SightConfiguration->SightRadius = SightRadius;
    SightConfiguration->LoseSightRadius = LoseSightRadius;
    SightConfiguration->PeripheralVisionAngleDegrees = FieldOfView;
    SightConfiguration->SetMaxAge(SightAge);

	SightConfiguration->DetectionByAffiliation.bDetectEnemies = true;
    SightConfiguration->DetectionByAffiliation.bDetectFriendlies = true;
    SightConfiguration->DetectionByAffiliation.bDetectNeutrals = true;

	GetPerceptionComponent()->SetDominantSense(*SightConfiguration->GetSenseImplementation());
    GetPerceptionComponent()->ConfigureSense(*SightConfiguration);

}

void AEnemyBTController::BeginPlay()
{
	Super::BeginPlay();

	if (SightConfiguration && GetPerceptionComponent())
	{
		SightConfiguration->SightRadius = SightRadius;
		SightConfiguration->LoseSightRadius = LoseSightRadius;
		SightConfiguration->PeripheralVisionAngleDegrees = FieldOfView;
		SightConfiguration->SetMaxAge(SightAge);

		GetPerceptionComponent()->ConfigureSense(*SightConfiguration);
		GetPerceptionComponent()->SetDominantSense(SightConfiguration->GetSenseImplementation());
	}

	NavigationSystem = Cast<UNavigationSystemV1>(GetWorld()->GetNavigationSystem());
	UseBlackboard(AIBlackboard, BlackboardComponent);
	RunBehaviorTree(BehaviourTree);
	GetPerceptionComponent()->OnPerceptionUpdated.AddDynamic(this, &AEnemyBTController::OnSensesUpdated);
}

void AEnemyBTController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if(TargetPlayer)
	{
		BlackboardComponent->SetValueAsVector("PlayerPosition", TargetPlayer->GetActorLocation());
	}

	if (TargetBall)
	{
		BlackboardComponent->SetValueAsVector("BallPosition", TargetBall->GetActorLocation());
	}


	// Find closest goal to the player
	AGoal* ClosestGoal = nullptr;
	float MinDist = FLT_MAX;

	for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
	{
		if (TargetPlayer && *It)
		{
			float Dist = FVector::Dist(TargetPlayer->GetActorLocation(), It->GetActorLocation());
			if (Dist < MinDist)
			{
				MinDist = Dist;
				ClosestGoal = *It;
			}
		}
	}

	if (ClosestGoal)
	{
		BlackboardComponent->SetValueAsVector("GoalLocation", ClosestGoal->GetActorLocation());
	}

	// Improved: use SweepMultiByChannel to detect ball possession
	if (TargetPlayer && TargetBall)
	{
		TArray<FHitResult> OutHits;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(TargetPlayer);

		bool bHit = GetWorld()->SweepMultiByChannel(
			OutHits,
			TargetPlayer->GetActorLocation(),
			TargetPlayer->GetActorLocation(),
			FQuat::Identity,
			ECC_Pawn, 
			FCollisionShape::MakeSphere(100.f), 
			Params
		);

		bool bHasBall = false;
		if (bHit)
		{
			for (const FHitResult& Hit : OutHits)
			{
				if (Hit.GetActor() && Hit.GetActor() == TargetBall)
				{
					bHasBall = true;
					break;
				}
			}
		}

		BlackboardComponent->SetValueAsBool("PlayerHasBall", bHasBall);
	}

	// Check if enemy is in front of the goal
	if (GetPawn() && ClosestGoal)
	{
		FVector EnemyLocation = GetPawn()->GetActorLocation();
		FVector GoalLocation = ClosestGoal->GetActorLocation();

		FVector GoalToEnemy = (EnemyLocation - GoalLocation).GetSafeNormal();
		FVector EnemyForward = GetPawn()->GetActorForwardVector();

		float Dot = FVector::DotProduct(EnemyForward, GoalToEnemy);
		bool bIsInFront = Dot > 0.7f;
		BlackboardComponent->SetValueAsBool("IsInFrontOfGoal", bIsInFront);
	}
	
	// if (TargetPlayer && TargetBall)
	// {
	// 	// 1. Check if player is holding the ball
	// 	bool bPlayerHasBall = FVector::Dist(TargetPlayer->GetActorLocation(), TargetBall->GetActorLocation()) < 100.0f;
	// 	BlackboardComponent->SetValueAsBool("PlayerHasBall", bPlayerHasBall);
	//
	// 	// 2. Check if player is heading toward the goal
	// 	FVector PlayerForward = TargetPlayer->GetActorForwardVector();
	// 	FVector GoalLocation = BlackboardComponent->GetValueAsVector("GoalLocation");
	// 	FVector PlayerToGoal = (GoalLocation - TargetPlayer->GetActorLocation()).GetSafeNormal();
	// 	float DotToGoal = FVector::DotProduct(PlayerForward, PlayerToGoal);
	//
	// 	bool bHeadingToGoal = DotToGoal > 0.7f;
	// 	BlackboardComponent->SetValueAsBool("PlayerHeadingToGoal", bHeadingToGoal);
	// }
	//
	// // 3. Is the enemy in front of the goal
	// if (GetPawn())
	// {
	// 	FVector EnemyLocation = GetPawn()->GetActorLocation();
	// 	FVector GoalLocation = BlackboardComponent->GetValueAsVector("GoalLocation");
	//
	// 	FVector GoalToEnemy = (EnemyLocation - GoalLocation).GetSafeNormal();
	// 	FVector EnemyForward = GetPawn()->GetActorForwardVector();
	//
	// 	float Dot = FVector::DotProduct(EnemyForward, GoalToEnemy);
	// 	bool bIsInFront = Dot > 0.7f;
	// 	BlackboardComponent->SetValueAsBool("IsInFrontOfGoal", bIsInFront);
	// }






	
	// if (GetPawn())
	// {
	// 	FVector EnemyLocation = GetPawn()->GetActorLocation();
	// 	FVector GoalLocation = BlackboardComponent->GetValueAsVector("GoalLocation");
	//
	// 	FVector GoalToEnemy = (EnemyLocation - GoalLocation).GetSafeNormal();
	// 	FVector EnemyForward = GetPawn()->GetActorForwardVector();
	//
	// 	float Dot = FVector::DotProduct(EnemyForward, GoalToEnemy);
	//
	// 	// If dot > 0.7, it means the goal is behind the enemy, so the enemy is in front of it
	// 	bool bIsInFront = Dot > 0.7f;
	// 	BlackboardComponent->SetValueAsBool("IsInFrontOfGoal", bIsInFront);
	// }

}

FRotator AEnemyBTController::GetControlRotation() const
{
	if(GetPawn())
	{
		return FRotator(0, GetPawn()->GetActorRotation().Yaw,0);
	}
	return Super::GetControlRotation();
}

void AEnemyBTController::GenerateNewRandomLocation()
{
	if(NavigationSystem && GetPawn())
	{
		FNavLocation ReturnLocation;
		NavigationSystem->GetRandomReachablePointInRadius(GetPawn()->GetActorLocation(), PatrolDistance, ReturnLocation);
		BlackboardComponent->SetValueAsVector("PatrolPoint", ReturnLocation.Location);
	}
}

void AEnemyBTController::OnSensesUpdated(const TArray<AActor*>& UpdatedActors)
{
	UAIPerceptionComponent* PerceptionComp = GetPerceptionComponent();
	if (!PerceptionComp) return;

	// Check if we still see the player
	TArray<AActor*> PerceivedActors;
	PerceptionComp->GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), PerceivedActors);

	TargetPlayer = nullptr;
	TargetBall = nullptr;

	for (AActor* Actor : PerceivedActors)
	{
		if (APawn* SensedPawn = Cast<APawn>(Actor))
		{
			if (SensedPawn->IsPlayerControlled())
			{
				TargetPlayer = SensedPawn;
				BlackboardComponent->SetValueAsBool("ChasePlayer", true);
				BlackboardComponent->SetValueAsVector("PlayerPosition", TargetPlayer->GetActorLocation());
			}
		}

		if (ABall* SensedBall = Cast<ABall>(Actor))
		{
			TargetBall = SensedBall;
			BlackboardComponent->SetValueAsBool("ChaseBall", true);
			BlackboardComponent->SetValueAsVector("BallPosition", TargetBall->GetActorLocation());
		}
	}

	// If either is not perceived anymore, set their blackboard values to false
	if (!TargetPlayer)
	{
		BlackboardComponent->SetValueAsBool("ChasePlayer", false);
	}

	if (!TargetBall)
	{
		BlackboardComponent->SetValueAsBool("ChaseBall", false);
	}
}

void AEnemyBTController::UpdateStunCheck()
{
	ASpotsGameState* GameState = Cast<ASpotsGameState>(GetWorld()->GetGameState());
    if (GameState)
    {
    	if (GameState->EnemyScore < GameState->PlayerScore)
    	{
    		if (TargetPlayer && GetPawn())
    		{
    			if (FVector::Dist(TargetPlayer->GetActorLocation(), GetPawn()->GetActorLocation()) < 100)
    			{
    				BlackboardComponent->SetValueAsBool("StunPossible", true);
    			}
    		}
    	}
    	else
    	{
    		BlackboardComponent->SetValueAsBool("StunPossible", false);
    	}
    }

}

void AEnemyBTController::StunPlayer()
{
	if (TargetPlayer)
	{
		if (Cast<ASpotsGameCharacter>(TargetPlayer))
		{
			Cast<ASpotsGameCharacter>(TargetPlayer)->StartStun();
		}
	}
}
