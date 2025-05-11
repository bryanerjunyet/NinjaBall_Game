// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MiniMapCamera.generated.h"

UCLASS()
class SPOTSGAME_API AMiniMapCamera : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMiniMapCamera();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;


public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// The camera component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	class USceneCaptureComponent2D* SceneCapture;

	// Who the camera will follow (our player)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	AActor* TargetActor;

	// How high above the player (Z offset)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Offset = FVector(0.f, 0.f, 1000.f);

	// Smooth following speed
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FollowSpeed = 5.f;
	
	UPROPERTY()
	TArray<UMiniMapMarkerComponent*> MinimapMarkers;
	
	// Called when a new minimap marker is added to the world
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void RegisterMinimapMarker(UMiniMapMarkerComponent* Marker);

	// Called when a minimap marker is removed from the world
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void UnregisterMinimapMarker(UMiniMapMarkerComponent* Marker);

};
