// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SpotsGameCharacter.h"
#include "GameFramework/SaveGame.h"
#include "SpotsGameSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class SPOTSGAME_API USpotsGameSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FString SaveSlotName;
	UPROPERTY()
	uint32 UserIndex;

	UPROPERTY()
	FVector PlayerPosition;
	UPROPERTY()
	FRotator PlayerRotation;
	UPROPERTY()
	float PlayerCurrentStamina;
	UPROPERTY()
	float PlayerMaxStamina;
	UPROPERTY()
	float PlayerCurrentEXP;
	UPROPERTY()
	float PlayerEXPToLevel;
	UPROPERTY()
	float PlayerKickPower;
	UPROPERTY()
	ENinjaType PlayerNinjaType;
	UPROPERTY()
	float PlayerNinjaFireKickUsage;
	UPROPERTY()
	float PlayerNinjaDashKickUsage;
	UPROPERTY()
	float PlayerNinjaLightningKickUsage;
	UPROPERTY()
	float PlayerNinjaUltiPowerUsage;
	UPROPERTY()
	int32 PlayerGameScore;

	UPROPERTY(VisibleAnywhere)
	FVector BallLocation;
	UPROPERTY(VisibleAnywhere)
	FRotator BallRotation;
	UPROPERTY(VisibleAnywhere)
	FVector BallVelocity;
	UPROPERTY(VisibleAnywhere)
	bool bIsFireBall;
	
	// Enemy states
	UPROPERTY(VisibleAnywhere)
	TArray<FVector> EnemyLocations;
	UPROPERTY(VisibleAnywhere)
	TArray<FRotator> EnemyRotations;
	UPROPERTY(VisibleAnywhere)
	TArray<bool> EnemyFrozenStates;
	UPROPERTY(VisibleAnywhere)
	TArray<bool> EnemyFreezingStates;
	UPROPERTY(VisibleAnywhere)
	TArray<float> EnemyFreezeProgress;
	UPROPERTY(VisibleAnywhere)
	TArray<bool> EnemyRagdollStates;
	UPROPERTY(VisibleAnywhere)
	TArray<FVector> EnemyMeshLocations;
	UPROPERTY(VisibleAnywhere)
	TArray<FVector> EnemyMeshVelocities;
	
	UPROPERTY()
	int32 EnemyGameScore;


	UPROPERTY(VisibleAnywhere)
	TArray<FVector> FrozenFloorLocations;
};
