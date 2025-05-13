// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "InGameUI.h"
#include "HitTextUI.h"
#include "Ball.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "PauseMenu.h"
#include "SpotsGameCharacter.generated.h"

UENUM(BlueprintType)
enum class ENinjaType : uint8
{
	Default     UMETA(DisplayName = "Default"),
	Fire        UMETA(DisplayName = "Fire Ninja"),
	Banana      UMETA(DisplayName = "Banana Ninja"),
	Wind        UMETA(DisplayName = "Wind Ninja")
};

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

class UInGameUI;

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UPaperSpriteComponent* PlayerMarker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ENinjaType CurrentNinjaType = ENinjaType::Default;

	// Material references
	UPROPERTY(EditAnywhere)
	UMaterialInterface* DefaultMaterial1;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* DefaultMaterial2;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* FireMaterial1;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* FireMaterial2;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* BananaMaterial1;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* BananaMaterial2;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* WindMaterial1;
	UPROPERTY(EditAnywhere)
	UMaterialInterface* WindMaterial2;

	// Input Actions for skin switching
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* FireNinjaAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* BananaNinjaAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* WindNinjaAction;

	// Function to change skin
	UFUNCTION()
	void ChangeNinjaSkin(ENinjaType NewNinjaType);

	UPROPERTY(EditAnywhere)
	USoundBase* SkinChangeSound;

	UPROPERTY(EditAnywhere)
		float MaxStamina = 100;
	UPROPERTY(EditAnywhere)
		float StaminaRate = 20;
	UPROPERTY(EditAnywhere)
		float StaminaRefreshCooldown = 2;
	UPROPERTY(EditAnywhere)
		float KickCooldown = 0.5;
	UPROPERTY(EditAnywhere)
		TSubclassOf<UInGameUI> InGameUIClass;
	UPROPERTY()
		UInGameUI* InGameUI;
	
	float CurrentStamina = MaxStamina;
	float CurrentKickTimer = KickCooldown;
	bool bIsSprinting = false;
	bool bIsStaminaRegen = false;
	FTimerHandle StaminaRegenHandle;
	
	UFUNCTION()
		void StartStaminaRegen();
    virtual void Tick(float DeltaTime) override;
    virtual void BeginPlay() override;
    void ReduceStamina(float Amount);

	// Ninja Kick Usage 
	float FireKickUsage = 1.0f;
	float DashKickUsage = 1.0f;
	float BananaKickUsage = 1.0f;

	// Usage constants
	const float FireKickMax = 1.0f;
	const float DashKickMax = 2.0f;
	const float BananaKickMax = 3.0f;

	// Recharge speed per second
	const float KickRechargeRate = 0.33f;

	UPROPERTY(EditAnywhere)
		TSubclassOf<UHitTextUI> HitTextClass;

	UPROPERTY(EditAnywhere)
	int CurrentEXP = 0;
	UPROPERTY(EditAnywhere)
	int EXPToLevel = 50;
	UPROPERTY(EditAnywhere)
	float IncreaseMultiplier = 1.5;
	
	void AddEXP(int EXPToAdd);

	UPROPERTY(EditAnywhere)
	UInputAction* PauseAction;
	UPROPERTY(EditAnywhere)
	TSubclassOf<UPauseMenu> PauseMenuClass;
	
	UFUNCTION()
	void PauseGame();
	
	
	void StartStun();
	UFUNCTION()
		void EndStun();

	bool bIsStunned = false;
	FTimerHandle StunHandle;

	UPROPERTY(EditAnywhere)
	USoundBase* StunSound;

	UPROPERTY()
	bool bPlayerKicks = false;

	
	// Kick & sprint actions
	UPROPERTY(EditAnywhere)
		float KickOffset = 100;
	UPROPERTY(EditAnywhere)
		float KickPower = 5000;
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

	UPROPERTY(EditAnywhere)
	USoundBase* KickSound;
	
	// Use action
	UPROPERTY(EditAnywhere)
		UInputAction* UseAction;
	UPROPERTY(EditAnywhere)
		float UseDistance = 1000;
	
	UFUNCTION()
		void Use();

	
	// Banana kick action
	UPROPERTY(EditAnywhere)
		float KickBananaPower = 1000;
	UPROPERTY(EditAnywhere)
		float MaxKickCharge = 2;
	UPROPERTY(EditAnywhere)
		float CurveForce = 2000;
	UPROPERTY(EditAnywhere)
		float KickPowerMultiplier = 2;
	// Direction control
	UPROPERTY(EditAnywhere)
		float ForwardComponent = 0.9;
	UPROPERTY(EditAnywhere)
		float UpwardComponent = 0.5;
	UPROPERTY(EditAnywhere)
		float SideComponent = 0.2;
	// Rotation control
	UPROPERTY(EditAnywhere)
		float SpinUpwardRatio = 0.7;
	UPROPERTY(EditAnywhere)
		float SpinForwardRatio = 0.3;
	UPROPERTY(EditAnywhere)
		float SpinPowerMultiplier = 8;

	UPROPERTY(EditAnywhere)
		UInputAction* BananaKickLeftAction;
	UPROPERTY(EditAnywhere)
		UInputAction* BananaKickRightAction;

	UFUNCTION()
		void BananaKickStart(bool bIsLeftKick);
	UFUNCTION()
		void BananaKickEnd(bool bIsLeftKick);

	float CurrentKickCharge = 0;
	bool bIsChargingKick = false;
	bool bIsLeftKick = false;

	UPROPERTY(EditAnywhere)
	USoundBase* BananaKickSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* GoalKickAction;
	
	UFUNCTION()
		void StartGoalKick();
	UFUNCTION()
		void FinishGoalKick();

	UPROPERTY(EditAnywhere)
		TSubclassOf<UUserWidget> GoalTargetClass;
	UPROPERTY()
		class AGoal* TargetGoal = nullptr;

	UUserWidget* CurrentGoalTarget = nullptr;

	FTimerHandle QTETimerHandle;
	bool bQTEActive = false;
	FVector SelectedTarget;

	FVector GetHoveredGoalTarget(); 
	void PerformGoalKick();
	FVector CalculateProjectileVelocity(const FVector& StartPos, const FVector& TargetPos);
	void DrawProjectileArc(FVector StartPos, FVector Velocity, float TimeStep, float TotalTime);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* FireKickAction;
	
	// Add fire kick function
	UFUNCTION()
	void FireKick();

	UPROPERTY(EditAnywhere)
	USoundBase* FireKickSound;

	// Add dash kick functtion
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* DashKickAction;

	UPROPERTY(EditAnywhere)
	float DashDistance = 700.f;

	UPROPERTY(EditAnywhere)
	float DashDuration = 0.3f;

	UPROPERTY(EditAnywhere)
	float BallAttachDistance = 100.f; 

	UPROPERTY()
	bool bIsDashing = false;

	UPROPERTY()
	FTimerHandle DashTimerHandle;

	UPROPERTY()
	ABall* CurrentlyAttachedBall = nullptr;

	// Dash kick function
	UFUNCTION()
	void DashKick();

	UPROPERTY(EditAnywhere)
	USoundBase* DashSound;
	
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
	// virtual void Tick(float DeltaTime) override;

};


