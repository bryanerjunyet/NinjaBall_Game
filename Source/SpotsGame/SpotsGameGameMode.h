// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SpotsGameGameMode.generated.h"

UCLASS(minimalapi)
class ASpotsGameGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASpotsGameGameMode();
	virtual void BeginPlay() override;

};



