// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "MiniMapMarkerComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SPOTSGAME_API UMiniMapMarkerComponent : public USceneComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UMiniMapMarkerComponent();

	// The sprite component that will be displayed on the minimap
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
	class UPaperSpriteComponent* MarkerSprite;

	// The sprite to use for this marker
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	class UPaperSprite* MarkerTexture;

	// The size of the marker on the minimap
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	FVector2D MarkerSize = FVector2D(32.f, 32.f);

	// Should this marker rotate with the actor?
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap")
	bool bRotateWithActor = false;

	// Initialize the marker with a specific sprite
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void SetupMarker(UPaperSprite* NewMarkerTexture, FVector2D NewMarkerSize, bool bShouldRotate);
	

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
