// Fill out your copyright notice in the Description page of Project Settings.


#include "InGameUI.h"
#include "SpotsGameCharacter.h"

/**
 * This function implements the updating of all UIs in the game dynamically.
 */
void UInGameUI::UpdateValues()
{
	if (Player)
	{
		// Player stamina state UI
		StaminaBar->SetPercent(Player->CurrentStamina / Player->MaxStamina);
		EXPBar->SetPercent((float)Player->CurrentEXP / Player->EXPToLevel);
		CurrentStaminaText->SetText(FText::FromString(FString::FromInt(Player->CurrentStamina)));
		MaxStaminaText->SetText(FText::FromString(FString::FromInt(Player->MaxStamina)));
		KickCooldownBar->SetPercent(Player->CurrentKickTimer/Player->KickCooldown);

		// Lightning Ninja's kick charge UI
		if (LightningKickChargeBar && LightningKickChargeText)
		{
			float ChargeRatio = Player->CurrentKickCharge / Player->MaxKickCharge;
			LightningKickChargeBar->SetPercent(ChargeRatio);
			LightningKickChargeText->SetText(FText::FromString(FString::Printf(TEXT("%.0f%%"), ChargeRatio * 100)));
		}
	}
	
	// Game state UI
	if (GameState)
	{
		PlayerScoreText->SetText(FText::AsNumber(GameState->PlayerScore));
		EnemyScoreText->SetText(FText::AsNumber(GameState->EnemyScore));
	}

	// Ninja skin choice UI
	if (Player && NinjaSlider)
	{
		float SliderValue = 0.0f;
		switch (Player->CurrentNinjaType)
		{
		case ENinjaType::Fire:
			SliderValue = 0.15f;
			break;
		case ENinjaType::Lightning:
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

	// Ninja skill choice UI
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

		case ENinjaType::Lightning:
			KickRadialSlider->SetValue(Player->LightningKickUsage / Player->LightningKickMax);
			KickTypeIcon->SetBrushFromTexture(LightningKickIcon);
			break;

		default:
			KickRadialSlider->SetValue(0.0f);
			KickTypeIcon->SetBrushFromTexture(NoKickIcon);
			break;
		}
	}

	// Ultimate charge UI
	if (Player || UltimateChargeSlider || UltimatePowerIcon)
	{
		UltimateChargeSlider->SetValue(Player->CurrentUltimateCharge / Player->UltimateChargeTime);
		UltimatePowerIcon->SetBrushFromTexture(UltiPowerIcon);
	}

}

/**
 * Native construct UI.
 */
void UInGameUI::NativeConstruct()
{
	Super::NativeConstruct();

	GameState = Cast<ASpotsGameState>(GetWorld()->GetGameState());
}



