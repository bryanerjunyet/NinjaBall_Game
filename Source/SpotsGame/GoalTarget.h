// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GoalTarget.generated.h"

/**
 * This class represents the UI of goal target offsets when hovering during goal kick.
 */
UCLASS()
class SPOTSGAME_API UGoalTarget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetScreenPosition(const FVector2D& ScreenPosition);
};
