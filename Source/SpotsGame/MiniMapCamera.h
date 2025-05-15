// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MiniMapCamera.generated.h"

/**
 * This class represents the mini map camera that captures and display a bird-eye view of football field situation.
 */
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

	// Camera component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		USceneCaptureComponent2D* SceneCapture;

	// Follow player
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		AActor* TargetActor;

	// Height of mini map camera
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		FVector Offset = FVector(0, 0, 1000);

	// Follow speed with player
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
		float FollowSpeed = 5;

};
