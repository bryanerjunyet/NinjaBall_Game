// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Ball.h"
#include "IcePack.h"
#include "Components/BoxComponent.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "SpotsGameCharacter.h"
#include "Components/AudioComponent.h"
#include "Enemy.generated.h"

/**
 * This class represents the enemy who is the opponent of the sports game character that plays as a enemy Ninja footballer.
 */
UCLASS()
class SPOTSGAME_API AEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemy();

	//////////////////////Enemy UI Settings//////////////////////
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		UPaperSpriteComponent* EnemyMarker;
	
	//////////////////////Enemy Basic Settings//////////////////////
	UPROPERTY()
		UBoxComponent* SpawnerBounds;
	
	//////////////////////Enemy Reference Dependencies//////////////////////
	UPROPERTY()
		ASpotsGameCharacter* Player;
	UPROPERTY()
		ABall* Ball;
	UPROPERTY(EditAnywhere)
		TSubclassOf<AIcePack> IcePackClass;

	
	//////////////////////Actions on Enemy//////////////////////
	
	// Ragdoll action (by Player)
	UPROPERTY(EditAnywhere)
		float RagdollTime = 5;
	UPROPERTY(EditAnywhere)
		USoundBase* RagdollSound;
	FTimerHandle RagdollTimerHandle;
	void Ragdoll();
	UFUNCTION()
		void StopRagdoll();
	
	// Explode action (by Fire Ninja with fire ball)
	UFUNCTION()
		void ExplodeAway(FVector ExplosionOrigin, float ExplosionForce);
	UFUNCTION()
		void RecoverFromExplosion();
	UPROPERTY(EditAnywhere)
		float ExplosionDuration = 2;
	UPROPERTY(EditAnywhere)
		float ExplosionUpwardForce = 1000;
	UPROPERTY(EditAnywhere)
		USoundBase* ExplodeSound;
	
	// Dead action (Player gained experience)
	UPROPERTY(EditAnywhere)
		int EXPAmount = 20;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void Freeze();
    
	UPROPERTY(EditAnywhere)
	float FreezeDuration = 5.0f; // Time to fully freeze (5 seconds)
	UPROPERTY(EditAnywhere)
	float TargetAmount = 10.0f; // Target Amount value for MF_Frozen
	UPROPERTY(EditAnywhere)
	float TargetNoiseIntensity = 1.0f; // Noise Intensity value
	UPROPERTY(EditAnywhere)
	float TargetFrozenIntensity = 10.0f; // Frozen Intensity value

	UPROPERTY()
	UMaterialInstanceDynamic* EnemyMaterialInstance1;
	UPROPERTY()
	UMaterialInstanceDynamic* EnemyMaterialInstance2;
	float CurrentFreezeProgress = 0.0f; // 0-1 progress
	bool bIsFrozen = false;
	bool bIsFreezing = false;
    
	void UpdateFreezeEffect(float DeltaTime);

	UPROPERTY(EditAnywhere, Category = "Sound")
	USoundBase* FreezingSound; 

	UPROPERTY()
	UAudioComponent* FreezingAudioComponent;

	UFUNCTION()
	void LightningShock();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
