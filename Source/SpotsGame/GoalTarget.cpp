// Fill out your copyright notice in the Description page of Project Settings.


#include "GoalTarget.h"

void UGoalTarget::SetScreenPosition(const FVector2D& ScreenPosition)
{
	// Display goal target UI for player to select
	SetPositionInViewport(ScreenPosition, true);
}
