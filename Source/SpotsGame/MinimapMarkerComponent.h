// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Paper2D/PaperSpriteComponent.h"
#include "MinimapMarkerComponent.generated.h"

UENUM(BlueprintType)
enum class EMinimapMarkerType : uint8
{
	Player,
	Enemy,
	Ball
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SPOTSGAME_API UMinimapMarkerComponent : public USceneComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UMinimapMarkerComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Type of marker (determines appearance)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	EMinimapMarkerType MarkerType = EMinimapMarkerType::Player;

	// The sprite component that will be rendered in the minimap
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
	UPaperSpriteComponent* MarkerSprite;

	// Initialize the marker with the correct texture
	void SetMarker();

	// Update the marker's visibility based on camera settings
	void UpdateVisibility();
		
};
