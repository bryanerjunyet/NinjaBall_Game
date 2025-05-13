// Fill out your copyright notice in the Description page of Project Settings.


#include "InGameUI.h"
#include "SpotsGameCharacter.h"

void UInGameUI::UpdateValues()
{
	if (Player)
	{
		StaminaBar->SetPercent(Player->CurrentStamina / Player->MaxStamina);
		EXPBar->SetPercent((float)Player->CurrentEXP / Player->EXPToLevel);
		CurrentStaminaText->SetText(FText::FromString(FString::FromInt(Player->CurrentStamina)));
		MaxStaminaText->SetText(FText::FromString(FString::FromInt(Player->MaxStamina)));
		KickCooldownBar->SetPercent(Player->CurrentKickTimer/Player->KickCooldown);

		// Banana kick charge
		if (BananaKickChargeBar && BananaKickChargeText)
		{
			float ChargeRatio = Player->CurrentKickCharge / Player->MaxKickCharge;
			BananaKickChargeBar->SetPercent(ChargeRatio);
			BananaKickChargeText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), ChargeRatio * 100)));
		}
	}

	if (GameState)
	{
		PlayerScoreText->SetText(FText::AsNumber(GameState->PlayerScore));
		EnemyScoreText->SetText(FText::AsNumber(GameState->EnemyScore));
	}
}

void UInGameUI::NativeConstruct()
{
	Super::NativeConstruct();

	GameState = Cast<ASpotsGameState>(GetWorld()->GetGameState());
}
