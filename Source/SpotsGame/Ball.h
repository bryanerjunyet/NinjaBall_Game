// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "Ball.generated.h"

UCLASS()
class SPOTSGAME_API ABall : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABall();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UPaperSpriteComponent* BallMarker;
	
	UPROPERTY(EditAnywhere)
		UStaticMeshComponent* BallMesh;

	UPROPERTY()
		AActor* LastTouch;
	UFUNCTION()
		void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(EditAnywhere)
		UMaterialInterface* FireBallMaterial;

	UPROPERTY()
		UMaterialInterface* OriginalBallMaterial;

	UPROPERTY()
		FTimerHandle FireBallTimerHandle;

	UFUNCTION()
		void ResetBallMaterial();

	UPROPERTY(EditAnywhere)
		float FireKickExplosionForce = 1000.f;

	UPROPERTY(EditAnywhere)
		float FireKickUpwardForce = 500.f;

	UPROPERTY()
		bool bIsFireBall = false;

	UFUNCTION()
		void SetFireBallState(bool bEnabled, float Duration = 2.0f);

	UFUNCTION()
		void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(EditAnywhere)
		float FireBallPassThroughForce = 500.f; 

	UPROPERTY(EditAnywhere)
		float FireBallSizeMultiplier = 2.f; 

	UPROPERTY()
		FVector OriginalBallScale;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
