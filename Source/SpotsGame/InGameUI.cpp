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

	if (Player && NinjaSlider)
	{
		float SliderValue = 0.0f;

		switch (Player->CurrentNinjaType)
		{
		case ENinjaType::Fire:
			SliderValue = 0.15f;
			break;
		case ENinjaType::Banana:
			SliderValue = 0.5f;
			break;
		case ENinjaType::Wind:
			SliderValue = 0.81f;
			break;
		case ENinjaType::Default:
		default:
			SliderValue = 0.0f;
			break;
		}
		NinjaSlider->SetValue(SliderValue);
	}

	if 	(Player || KickRadialSlider || KickTypeIcon)
	{
		switch (Player->CurrentNinjaType)
		{
		case ENinjaType::Fire:
			KickRadialSlider->SetValue(Player->FireKickUsage / Player->FireKickMax);
			KickTypeIcon->SetBrushFromTexture(FireKickIcon);
			break;

		case ENinjaType::Wind:
			KickRadialSlider->SetValue(Player->DashKickUsage / Player->DashKickMax);
			KickTypeIcon->SetBrushFromTexture(DashKickIcon);
			break;

		case ENinjaType::Banana:
			KickRadialSlider->SetValue(Player->BananaKickUsage / Player->BananaKickMax);
			KickTypeIcon->SetBrushFromTexture(BananaKickIcon);
			break;

		default:
			KickRadialSlider->SetValue(0.0f);
			KickTypeIcon->SetBrushFromTexture(NoKickIcon);
			break;
		}
	}

}

void UInGameUI::NativeConstruct()
{
	Super::NativeConstruct();

	GameState = Cast<ASpotsGameState>(GetWorld()->GetGameState());
}



