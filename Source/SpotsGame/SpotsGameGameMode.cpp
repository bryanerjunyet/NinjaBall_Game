// Copyright Epic Games, Inc. All Rights Reserved.

#include "SpotsGameGameMode.h"
#include "SpotsGameCharacter.h"
#include "UObject/ConstructorHelpers.h"

ASpotsGameGameMode::ASpotsGameGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}
