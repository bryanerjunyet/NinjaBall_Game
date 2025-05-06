// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyBTController.h"
#include "Ball.h"
#include "SpotsGameState.h"
#include "SpotsGameCharacter.h"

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
	TargetPlayer = nullptr;
	BlackboardComponent->SetValueAsBool("ChasePlayer", false);

	TargetBall = nullptr;
	BlackboardComponent->SetValueAsBool("ChaseBall", false);
	
	for(AActor* Actor : UpdatedActors)
	{
		if(APawn* SensedPawn = Cast<APawn>(Actor))
		{
			if(SensedPawn->IsPlayerControlled())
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
