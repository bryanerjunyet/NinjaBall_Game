// Fill out your copyright notice in the Description page of Project Settings.


#include "MiniMapMarkerComponent.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"

// Sets default values for this component's properties
UMiniMapMarkerComponent::UMiniMapMarkerComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// Create the sprite component
	MarkerSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("MarkerSprite"));
	MarkerSprite->SetupAttachment(this);
	MarkerSprite->SetRelativeRotation(FRotator(0.f, 0.f, 0.f)); // Face upwards
	MarkerSprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MarkerSprite->SetGenerateOverlapEvents(false);
	MarkerSprite->SetVisibility(true);
	MarkerSprite->SetHiddenInGame(false);
	MarkerSprite->SetSpriteColor(FLinearColor::White);
	MarkerSprite->SetWorldScale3D(FVector(1.f, 1.f, 1.f));
}


void UMiniMapMarkerComponent::SetupMarker(UPaperSprite* NewMarkerTexture, FVector2D NewMarkerSize, bool bShouldRotate)
{
	MarkerTexture = NewMarkerTexture;
	MarkerSize = NewMarkerSize;
	bRotateWithActor = bShouldRotate;

	if (MarkerSprite && MarkerTexture)
	{
		MarkerSprite->SetSprite(MarkerTexture);
		MarkerSprite->SetRelativeScale3D(FVector(MarkerSize.X / 100.f, MarkerSize.Y / 100.f, 1.f));
	}
}

// Called when the game starts
void UMiniMapMarkerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (MarkerTexture)
	{
		MarkerSprite->SetSprite(MarkerTexture);
		MarkerSprite->SetRelativeScale3D(FVector(MarkerSize.X / 100.f, MarkerSize.Y / 100.f, 1.f));
	}	
}


// Called every frame
void UMiniMapMarkerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

