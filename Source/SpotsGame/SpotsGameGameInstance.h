// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SpotsGameGameInstance.generated.h"

/**
 * 
 */
UCLASS()
class SPOTSGAME_API USpotsGameGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	bool bLoadSave = false;

};
