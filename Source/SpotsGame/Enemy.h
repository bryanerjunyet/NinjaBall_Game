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


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
