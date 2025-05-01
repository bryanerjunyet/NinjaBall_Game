// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GoalTarget.generated.h"

/**
 * 
 */
UCLASS()
class SPOTSGAME_API UGoalTarget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetScreenPosition(const FVector2D& ScreenPosition);
};
