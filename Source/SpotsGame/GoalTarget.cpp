// Fill out your copyright notice in the Description page of Project Settings.


#include "GoalTarget.h"

void UGoalTarget::SetScreenPosition(const FVector2D& ScreenPosition)
{
	SetPositionInViewport(ScreenPosition, true);

}
