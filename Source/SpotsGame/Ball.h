// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DynamicSpotlight.h"
#include "GameFramework/Actor.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "Ball.generated.h"

/**
 * This class represents the football that player plays in the field.
 */
UCLASS()
class SPOTSGAME_API ABall : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABall();

	//////////////////////Ball UI Settings//////////////////////
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
		UPaperSpriteComponent* BallMarker;
	UPROPERTY(EditAnywhere)
		TSubclassOf<ADynamicSpotlight> DynamicSpotlightClass;
	UPROPERTY()
		ADynamicSpotlight* Spotlight;

	//////////////////////Ball Material Customisation//////////////////////
	UPROPERTY(EditAnywhere)
		UStaticMeshComponent* BallMesh;
	UPROPERTY()
		UMaterialInterface* OriginalBallMaterial;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* FireBallMaterial;
	UPROPERTY()
		FVector OriginalBallScale;
	UFUNCTION()
		void ResetBallMaterial();

	//////////////////////Ball State Management//////////////////////
	UPROPERTY()
		AActor* LastTouch;
	UFUNCTION()
		void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);


	//////////////////////Ball Action (Fire Ball)//////////////////////
	UPROPERTY(EditAnywhere)
		float FireBallExplosionForce = 500; 
	UPROPERTY(EditAnywhere)
		float FireBallSizeMultiplier = 2; 
	UPROPERTY()
		FTimerHandle FireBallTimerHandle;
	UPROPERTY()
		bool bIsFireBall = false;
	UFUNCTION()
		void SetFireBall(bool bEnabled, float Duration = 2);
	UFUNCTION()
		void OnBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);



protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
