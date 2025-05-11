// Fill out your copyright notice in the Description page of Project Settings.


#include "MiniMapCamera.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

// Sets default values
AMiniMapCamera::AMiniMapCamera()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("MiniMapCapture"));
	RootComponent = SceneCapture;

	// Set Capture settings
	SceneCapture->bCaptureEveryFrame = true;
	SceneCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	SceneCapture->OrthoWidth = 2500.0f; // Adjust based on your soccer field
	SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
}

// Called when the game starts or when spawned
void AMiniMapCamera::BeginPlay()
{
	Super::BeginPlay();

	if (!TargetActor)
	{
		APlayerController* Player = GetWorld()->GetFirstPlayerController();
		if (Player && Player->GetPawn())
		{
			TargetActor = Player->GetPawn();
		}
	}
}

// Called every frame
void AMiniMapCamera::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (TargetActor)
	{
		FVector TargetLocation = TargetActor->GetActorLocation();
		FVector DesiredLocation = TargetLocation + Offset;
		FVector NewLocation = FMath::VInterpTo(GetActorLocation(), DesiredLocation, DeltaTime, FollowSpeed);

		SetActorLocation(NewLocation);

		// Always look straight down
		// Match player Yaw rotation, but fix Pitch to -90
		FRotator PlayerRotation = TargetActor->GetActorRotation();
		FRotator NewRotation = FRotator(-90.f, PlayerRotation.Yaw, 0.f);
		SetActorRotation(NewRotation);
	}
}

