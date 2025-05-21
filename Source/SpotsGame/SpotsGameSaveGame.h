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
	float PlayerNinjaBananaKickUsage;

	UPROPERTY()
	TArray<FVector> EnemyLocations;
	UPROPERTY()
	TArray<FRotator> EnemyRotations;
	UPROPERTY()
	TArray<bool> EnemyRagdollStates;
	UPROPERTY()
	TArray<FVector> EnemyMeshLocations;
	UPROPERTY()
	TArray<FVector> EnemyMeshVelocities;
	
};
