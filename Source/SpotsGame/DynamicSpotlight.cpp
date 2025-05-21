// Fill out your copyright notice in the Description page of Project Settings.


#include "DynamicSpotlight.h"

#include "Ball.h"
#include "SpotsGameCharacter.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ADynamicSpotlight::ADynamicSpotlight()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Spotlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Spotlight"));
	RootComponent = Spotlight;

}

// Called when the game starts or when spawned
void ADynamicSpotlight::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ADynamicSpotlight::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if(TargetActor)
	{
		if(Cast<ASpotsGameCharacter>(Cast<ABall>(TargetActor)->LastTouch))
		{
			Spotlight->SetLightColor(FriendlyColour);
		}
		else {
			Spotlight->SetLightColor(EnemyColour);
		}
		FVector TargetDirection = TargetActor->GetActorLocation() - GetActorLocation();
		SetActorRotation(TargetDirection.Rotation());
		if (!bStadiumLight)
		{
			SetActorLocation(TargetActor->GetActorLocation() + ActorOffset);
		}
	}
	else {
		TargetActor = UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass());
	}
}

