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
 * 
 */
UCLASS()
class SPOTSGAME_API UInGameUI : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
		UProgressBar* StaminaBar;
	UPROPERTY(meta = (BindWidget))
		UProgressBar* KickCooldownBar;
	UPROPERTY(meta = (BindWidget))
		UTextBlock* CurrentStaminaText;
	UPROPERTY(meta = (BindWidget))
		UTextBlock* MaxStaminaText;

	UPROPERTY()
		ASpotsGameCharacter* Player;
    void UpdateValues();

	UPROPERTY(meta = (BindWidget))
		UProgressBar* EXPBar;

	UPROPERTY(meta = (BindWidget))
		UTextBlock* PlayerScoreText;
	UPROPERTY(meta = (BindWidget))
		UTextBlock* EnemyScoreText;
	UPROPERTY()
		ASpotsGameState* GameState;
	
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* BananaKickChargeBar; // Tracks charge percentage

	UPROPERTY(meta = (BindWidget))
	UTextBlock* BananaKickChargeText; // Displays charge as text

	UPROPERTY(meta = (BindWidget))
	USlider* NinjaSlider;

	UPROPERTY(meta = (BindWidget))
	URadialSlider* KickRadialSlider;

	UPROPERTY(meta = (BindWidget))
	UImage* KickTypeIcon;

	UPROPERTY(EditAnywhere)
	UTexture2D* FireKickIcon;
	UPROPERTY(EditAnywhere)
	UTexture2D* DashKickIcon;
	UPROPERTY(EditAnywhere)
	UTexture2D* BananaKickIcon;
	UPROPERTY(EditAnywhere)
	UTexture2D* NoKickIcon;

};
