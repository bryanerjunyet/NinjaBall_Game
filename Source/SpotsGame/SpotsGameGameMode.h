// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Enemy.h"
#include "SpotsGameSaveGame.h"
#include "GameFramework/GameModeBase.h"
#include "SpotsGameGameMode.generated.h"

UCLASS(minimalapi)
class ASpotsGameGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASpotsGameGameMode();
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere)
	TSubclassOf<AEnemy> EnemyClass;
	
    void Save(USpotsGameSaveGame* SaveGame);
    void Load(USpotsGameSaveGame* LoadedGame);
	
    UFUNCTION()
		void PostBeginPlay();


};



