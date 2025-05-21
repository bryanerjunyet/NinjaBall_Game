// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/Actor.h"
#include "DynamicSpotlight.generated.h"

UCLASS()
class SPOTSGAME_API ADynamicSpotlight : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ADynamicSpotlight();

	UPROPERTY(EditAnywhere)
		USpotLightComponent* Spotlight;
    UPROPERTY()
		AActor* TargetActor;
    UPROPERTY(EditAnywhere)
		bool bStadiumLight = false;
    UPROPERTY(EditAnywhere)
		FVector ActorOffset = FVector(0,0,500);
    UPROPERTY(EditAnywhere)
		FLinearColor FriendlyColour;
    UPROPERTY(EditAnywhere)
		FLinearColor EnemyColour;


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
