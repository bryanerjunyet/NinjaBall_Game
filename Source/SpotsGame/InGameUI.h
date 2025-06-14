// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/RadialSlider.h"
#include "Components/Image.h"
#include "SpotsGameState.h"
#include "InGameUI.generated.h"


class ASpotsGameCharacter;


/**
 * This class contains and operates all the UIs in the game dynamically.
 */
UCLASS()
class SPOTSGAME_API UInGameUI : public UUserWidget
{
	GENERATED_BODY()

public:

	//----Player Stamina UI Updates----//
	UPROPERTY(meta = (BindWidget))
		UProgressBar* StaminaBar;
	UPROPERTY(meta = (BindWidget))
		UTextBlock* CurrentStaminaText;
	UPROPERTY(meta = (BindWidget))
		UTextBlock* MaxStaminaText;
	UPROPERTY(meta = (BindWidget))
		UProgressBar* KickCooldownBar;
		
	//----Player Experiences UI Updates----//
	UPROPERTY(meta = (BindWidget))
		UProgressBar* EXPBar;

	//----Game State UI Updates----//
	UPROPERTY(meta = (BindWidget))
		UTextBlock* PlayerScoreText;
	UPROPERTY(meta = (BindWidget))
		UTextBlock* EnemyScoreText;
	UPROPERTY()
		ASpotsGameState* GameState;

	//----Ninja Skin UI Updates----//
	UPROPERTY(meta = (BindWidget))
		USlider* NinjaSlider;

	//----Ninja Skills UI Updates----//
	// Ultimate Power
	UPROPERTY(meta = (BindWidget))
	URadialSlider* UltimateChargeSlider;
	UPROPERTY(meta = (BindWidget))
	UImage* UltimatePowerIcon;
	UPROPERTY(EditAnywhere)
	UTexture2D* UltiPowerIcon;
	
	// Kick charge UI
	UPROPERTY(meta = (BindWidget))
		URadialSlider* KickRadialSlider;
	UPROPERTY(meta = (BindWidget))
		UImage* KickTypeIcon;
	// Different Ninja kicks UI icon
	UPROPERTY(EditAnywhere)
		UTexture2D* FireKickIcon;
	UPROPERTY(EditAnywhere)
		UTexture2D* DashKickIcon;
	UPROPERTY(EditAnywhere)
		UTexture2D* LightningKickIcon;
	UPROPERTY(EditAnywhere)
		UTexture2D* NoKickIcon;
	// Lightning Ninja's kick charge UI
	UPROPERTY(meta = (BindWidget))
		UProgressBar* LightningKickChargeBar; 
	UPROPERTY(meta = (BindWidget))
		UTextBlock* LightningKickChargeText;
	
	////Reference Dependencies////
	UPROPERTY()
	ASpotsGameCharacter* Player;

	////UI Functions////
	virtual void NativeConstruct() override;
	void UpdateValues();

};
