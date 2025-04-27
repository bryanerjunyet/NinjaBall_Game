// Fill out your copyright notice in the Description page of Project Settings.


#include "SpotsGameState.h"
#include "SpotsGameCharacter.h"
#include "InGameUI.h"

void ASpotsGameState::Score(bool bPlayerTeam, int Amount)
{
	if (bPlayerTeam)
	{
		PlayerScore += Amount;
	}
	else
	{
		EnemyScore += Amount;
	}
	if (Cast<ASpotsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn())->InGameUI)
	{
		Cast<ASpotsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn())->InGameUI->UpdateValues();
	}
}
