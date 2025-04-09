// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "SpotsGameCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config=Game)
class ASpotsGameCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

public:
	ASpotsGameCharacter();

	// Kick & sprint actions
	UPROPERTY(EditAnywhere)
		float KickOffset = 100;
	UPROPERTY(EditAnywhere)
		float KickPower = 5000;
	UPROPERTY(EditAnywhere)
		float KickSpecialPower = 1000;
	UPROPERTY(EditAnywhere)
		float SprintAmount = 500;
	UPROPERTY(EditAnywhere)
		UInputAction* KickAction;
	UPROPERTY(EditAnywhere)
		UInputAction* SprintAction;
	
	UFUNCTION()
		void Kick();
	UFUNCTION()
		void SprintStart();
	UFUNCTION()
		void SprintEnd();

	
	// Use action
	UPROPERTY(EditAnywhere)
		UInputAction* UseAction;
	UPROPERTY(EditAnywhere)
		float UseDistance = 1000;
	
	UFUNCTION()
		void Use();

	
	// Banana kick action
	UPROPERTY(EditAnywhere)
		float MaxKickChargeTime = 1.5f; // Max time to charge kick (seconds)
	UPROPERTY(EditAnywhere)
		float MaxCurveForce = 2000.0f; // Max sideway curve force
	UPROPERTY(EditAnywhere)
		float MaxKickPowerMultiplier = 2.0f; // Max kick power multiplier
	UPROPERTY(EditAnywhere)
		float MaxKickHeightMultiplier = 2.0f; // How much higher the ball can go at max charge
	UPROPERTY(EditAnywhere)
		float SpinToCurveRatio = 5000.0f; // How much spin affects the curve

	UPROPERTY(EditAnywhere)
		UInputAction* BananaKickLeftAction;
	UPROPERTY(EditAnywhere)
		UInputAction* BananaKickRightAction;

	UFUNCTION()
		void BananaKickStart(bool bIsLeftKick);
	UFUNCTION()
		void BananaKickEnd(bool bIsLeftKick);

	// FTimerHandle BananaKickChargeTimerHandle; // Tracks charge duration
	// float CurrentKickChargeTime = 0.0f; // Current charge time (seconds)
	// bool bIsChargingKick = false;
	// bool bIsLeftKick = false;

private:
	float CurrentKickChargeTime = 0.0f;
	bool bIsChargingKick = false;
	bool bIsLeftKick = false;
	
protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);
			

protected:

	virtual void NotifyControllerChanged() override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	virtual void Tick(float DeltaTime) override;

};


