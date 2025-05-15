// Fill out your copyright notice in the Description page of Project Settings.


#include "MiniMapCamera.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

// Sets default values
AMiniMapCamera::AMiniMapCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	// Setup camera settings
	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("MiniMapCapture"));
	RootComponent = SceneCapture;
	SceneCapture->bCaptureEveryFrame = true;
	SceneCapture->ProjectionType = ECameraProjectionMode::Orthographic;
	SceneCapture->OrthoWidth = 2500; 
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
			// Follow on top of player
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

		// Camera look straight down
		FRotator PlayerRotation = TargetActor->GetActorRotation();
		// Camera match player rotation
		FRotator NewRotation = FRotator(-90.f, PlayerRotation.Yaw, 0.f);
		SetActorRotation(NewRotation);
	}
}

