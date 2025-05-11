// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Ball.h"
#include "Components/BoxComponent.h"
#include "MiniMapMarkerComponent.h"
#include "Enemy.generated.h"

UCLASS()
class SPOTSGAME_API AEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemy();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Minimap")
	class UMiniMapMarkerComponent* MinimapMarker;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minimap")
	class UPaperSprite* EnemyMarkerSprite;

	UPROPERTY()
		ABall* Ball;

	UPROPERTY(EditAnywhere)
		float RagdollTime = 5;
	FTimerHandle RagdollTimerHandle;

	UPROPERTY()
		UBoxComponent* SpawnerBounds;
	
	void Ragdoll();
	UFUNCTION()
		void StopRagdoll();

	UPROPERTY(EditAnywhere)
		USoundBase* RagdollSound;

	UFUNCTION()
		void ExplodeAway(FVector ExplosionOrigin, float ExplosionForce);

	UFUNCTION()
		void RecoverFromExplosion();

	UPROPERTY(EditAnywhere)
		float ExplosionDuration = 2.0f;

	UPROPERTY(EditAnywhere)
		float ExplosionUpwardForce = 1000.f;

	UPROPERTY(EditAnywhere)
		USoundBase* ExplodeSound;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
