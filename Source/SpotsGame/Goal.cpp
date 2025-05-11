// Fill out your copyright notice in the Description page of Project Settings.


#include "Goal.h"
#include "SpotsGameState.h"
#include "SpotsGameCharacter.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
AGoal::AGoal()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	GoalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Collider = CreateDefaultSubobject<UBoxComponent>(TEXT("Collider"));
	RootComponent = GoalMesh;
	Collider->SetupAttachment(GoalMesh);
}

void AGoal::OnBeginOverlap(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                           int32 BodyIndex, bool bSweep, const FHitResult& Hit)
{
	if (OtherActor && OtherActor != this)
	{
		ABall* Ball = Cast<ABall>(OtherActor);
		if (Ball)
		{
			FVector BallDirection = Ball->GetVelocity().GetSafeNormal();
			FVector GoalDirection = Collider->GetForwardVector().GetSafeNormal();
			if (BallDirection.Dot(GoalDirection) < 0)
			{
				ASpotsGameState* GameState = Cast<ASpotsGameState>(GetWorld()->GetGameState());
				if (GameState) {
					ASpotsGameCharacter* Player = Cast<ASpotsGameCharacter>(Ball->LastTouch);
					if (Player)
					{
						GameState->Score(true,1);
					}
					else
					{
						GameState->Score(false,1);
					}
				}
				Ball->Destroy();

				if (GoalSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, GoalSound, GetActorLocation());
				}
				
				GetWorld()->SpawnActor(BallClass, &BallSpawn);
			}
		}
	}

}

// Called when the game starts or when spawned
void AGoal::BeginPlay()
{
	Super::BeginPlay();
	Collider->OnComponentBeginOverlap.AddDynamic(this, &AGoal::OnBeginOverlap);

	// Horizontal 4x2 arrangement (4 positions across, 2 heights)
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -300, 200)); // Left High
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -100, 200)); // Left-Center High
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  100, 200)); // Right-Center High
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  300, 200)); // Right High

	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -300, 100)); // Left Low
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -100, 100)); // Left-Center Low
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  100, 100)); // Right-Center Low
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  300, 100)); // Right Low
	
	// for (const FVector& Offset : GoalKickOffsets)
	// {
	// 	DrawDebugSphere(GetWorld(), Offset, 15.f, 12, FColor::Red, false, 100, 0, 2.f);
	// }
}

// Called every frame
void AGoal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

