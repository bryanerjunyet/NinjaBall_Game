// Fill out your copyright notice in the Description page of Project Settings.


#include "GoalTarget.h"

/**
 * Set goal target UI on goal screen.
 * @param ScreenPosition Exact location target UI spawned.
 */
void UGoalTarget::SetScreenPosition(const FVector2D& ScreenPosition)
{
	// Display goal target UI for player to select
	SetPositionInViewport(ScreenPosition, true);
}
