// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ball.h"
#include "Components/BoxComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Goal.generated.h"

/**
 * This class represents a goal in the football field for characters to score goal.
 */
UCLASS()
class SPOTSGAME_API AGoal : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AGoal();

	//////////////////////Basic Goal Settings//////////////////////
	UPROPERTY(EditAnywhere)
		UStaticMeshComponent* GoalMesh;
	UPROPERTY(EditAnywhere)
		UBoxComponent* Collider;
	UPROPERTY(EditAnywhere)
		TSubclassOf<ABall> BallClass;
	UPROPERTY(EditAnywhere)
		FVector BallSpawn;
	UFUNCTION()
		void OnBeginOverlap(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bSweep, const FHitResult& Hit);
	
	//////////////////////Advanced Goal Settings//////////////////////
	// Goal target offsets for goal kick
	UPROPERTY(EditAnywhere)
		TArray<FVector> GoalKickOffsets; 
	UPROPERTY(EditAnywhere)
		USoundBase* GoalSound;
	UPROPERTY(EditAnywhere)
		UNiagaraSystem* GoalParticleClass;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
