// Fill out your copyright notice in the Description page of Project Settings.


#include "MiniMapCamera.h"
#include "Components/SceneCaptureComponent2D.h"
#include "PaperSpriteComponent.h"
#include "MiniMapMarkerComponent.h"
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
		
		// Update all minimap markers
		for (UMiniMapMarkerComponent* Marker : MinimapMarkers)
		{
			if (Marker && Marker->GetOwner())
			{
				// Get the owner's location
				FVector OwnerLocation = Marker->GetOwner()->GetActorLocation();
                
				// Position the marker at the owner's X,Y but at camera's Z
				Marker->SetWorldLocation(FVector(OwnerLocation.X, OwnerLocation.Y, GetActorLocation().Z));
                
				// Update rotation if needed
				if (Marker->bRotateWithActor)
				{
					FRotator OwnerRotation = Marker->GetOwner()->GetActorRotation();
					Marker->MarkerSprite->SetWorldRotation(FRotator(90.f, 0.f, -OwnerRotation.Yaw));
				}
			}
		}
	}
}

void AMiniMapCamera::RegisterMinimapMarker(UMiniMapMarkerComponent* Marker)
{
	if (Marker && !MinimapMarkers.Contains(Marker))
	{
		MinimapMarkers.Add(Marker);
        
		// Attach the marker to the camera so it appears in the render target
		if (Marker->GetOwner())
		{
			Marker->AttachToComponent(SceneCapture, FAttachmentTransformRules::KeepWorldTransform);
            
			// Position the marker at the same location as its owner, but at camera height
			FVector OwnerLocation = Marker->GetOwner()->GetActorLocation();
			Marker->SetWorldLocation(FVector(OwnerLocation.X, OwnerLocation.Y, GetActorLocation().Z));
		}
	}
}

void AMiniMapCamera::UnregisterMinimapMarker(UMiniMapMarkerComponent* Marker)
{
	if (Marker)
	{
		MinimapMarkers.Remove(Marker);
	}
}

