// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "GoalSaveTask.generated.h"

/**
 * AI behaviour that performs goal save task when enemy infront of goal and sees player with a ball infront.
 */
UCLASS()
class SPOTSGAME_API UGoalSaveTask : public UBTTaskNode
{
	GENERATED_BODY()

public:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
};
