// Fill out your copyright notice in the Description page of Project Settings.


#include "Goal.h"
#include "SpotsGameState.h"
#include "SpotsGameCharacter.h"
#include "NiagaraComponent.h"
#include "Kismet/GameplayStatics.h"


/**
 * A goal constructor.
 */
AGoal::AGoal()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	GoalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Collider = CreateDefaultSubobject<UBoxComponent>(TEXT("Collider"));
	RootComponent = GoalMesh;
	Collider->SetupAttachment(GoalMesh);
}

/**
 * Detect for goal by actors.
 * @param HitComp Hit comp.
 * @param OtherActor Otherr actor involved.
 * @param OtherComp Other comp.
 * @param BodyIndex Body index.
 * @param bSweep Sweep.
 * @param Hit Hit.
 */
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
				if(GoalParticleClass)
				{
					UNiagaraComponent* SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), GoalParticleClass, Ball->BallMesh->GetComponentLocation());
					SpawnedEffect->SetColorParameter(FName("User.SpawnColour"), FLinearColor::MakeRandomColor());
				}
				Ball->Spotlight->Destroy();
				TArray<AActor*> Lights;
				UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADynamicSpotlight::StaticClass(), Lights);
				for (AActor* Light : Lights)
				{
					Cast<ADynamicSpotlight>(Light)->TargetActor = nullptr;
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

/**
 * Called when the game starts or when spawned
 */
void AGoal::BeginPlay()
{
	Super::BeginPlay();
	Collider->OnComponentBeginOverlap.AddDynamic(this, &AGoal::OnBeginOverlap);

	// Setup horizontal 4x2 arrangement of goal offsets
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -300, 200)); // Top left corner
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -100, 200)); // Top left center
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  100, 200)); // Top right center
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  300, 200)); // Top right corner
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -300, 100)); // Bottom left corner 
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0, -100, 100)); // Bottom left center
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  100, 100)); // Bottom right center
	GoalKickOffsets.Add(GoalMesh->GetComponentLocation() + FVector(0,  300, 100)); // Bottom right corner
}

/**
 * Called every frame
 */
void AGoal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

