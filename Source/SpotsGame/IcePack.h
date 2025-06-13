// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SpotsGameCharacter.h"
#include "GameFramework/Actor.h"
#include "Components/PointLightComponent.h"
#include "IcePack.generated.h"

UCLASS()
class SPOTSGAME_API AIcePack : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AIcePack();

	UPROPERTY(EditAnywhere)
	UStaticMeshComponent* Mesh;
	UPROPERTY(EditAnywhere)
	UPointLightComponent* PointLight;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* IceMaterialClass;
	UPROPERTY()
	UMaterialInstanceDynamic* IceMaterialInstance;
	
	UPROPERTY(EditAnywhere)
	FVector TargetOffset = FVector(0, 0, 50);
	UPROPERTY(EditAnywhere)
	float StartingIntensity = 5000;
	UPROPERTY(EditAnywhere)
	float StartingEmissive =5;
	UPROPERTY(EditAnywhere)
	float StartingTransparency =1;
	UPROPERTY(EditAnywhere)
	float MaxLifeTime =5;

	float CurrentLifeTime;
	FVector InitialPosition;
	FTimerHandle SpawnTimer;
	
	UFUNCTION()
		void OnMeshOverlap(UPrimitiveComponent* OverlapComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int BodyIndex, bool bSweep, const FHitResult& Hit);

	UFUNCTION()
		void FreezeNearbyEnemies();
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
