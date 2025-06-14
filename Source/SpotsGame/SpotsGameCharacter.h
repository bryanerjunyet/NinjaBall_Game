// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "InGameUI.h"
#include "HitTextUI.h"
#include "Ball.h"
#include "Goal.h"
#include "GoalTarget.h"
#include "PaperSpriteComponent.h"
#include "PaperSprite.h"
#include "PauseMenu.h"
#include "NiagaraFunctionLibrary.h"
#include "SpotsGameCharacter.generated.h"

/**
 * This class contains all Ninja types in the field.
 */
UENUM(BlueprintType)
enum class ENinjaType : uint8
{
	Default     UMETA(DisplayName = "Default"),
	Fire        UMETA(DisplayName = "Fire Ninja"),
	Lightning      UMETA(DisplayName = "Lightning Ninja"),
	Wind        UMETA(DisplayName = "Wind Ninja")
};

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

class UInGameUI;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
This class represents the player who is a sports game character that plays as a Ninja footballer in the field.
*/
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

	
	//////////////////////General Settings//////////////////////
	// General methods
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	
	// Pausing game settings
	UPROPERTY(EditAnywhere)
		UInputAction* PauseAction;
	UPROPERTY(EditAnywhere)
		TSubclassOf<UPauseMenu> PauseMenuClass;
	UFUNCTION()
		void PauseGame();


	
	//////////////////////Player Status//////////////////////
	UPROPERTY(EditAnywhere)
	int CurrentEXP = 0;
	UPROPERTY(EditAnywhere)
	int EXPToLevel = 50;
	UPROPERTY(EditAnywhere)
	float IncreaseMultiplier = 1.5;
	void AddEXP(int EXPToAdd);
	
	
	//////////////////////Ninja Customisation Settings//////////////////////
	// Current Ninja type player is on
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		ENinjaType CurrentNinjaType = ENinjaType::Default;
	ENinjaType GetCurrentNinjaType() { return CurrentNinjaType; }


	// Different Ninja skin mesh to put on
	UPROPERTY(EditAnywhere)
		UMaterialInterface* DefaultMaterial1;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* DefaultMaterial2;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* FireMaterial1;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* FireMaterial2;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* LightningMaterial1;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* LightningMaterial2;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* WindMaterial1;
	UPROPERTY(EditAnywhere)
		UMaterialInterface* WindMaterial2;

	// Different Ninja actions
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UInputAction* FireNinjaAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UInputAction* LightningNinjaAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UInputAction* WindNinjaAction;

	// Ninja switching
	UFUNCTION()
		void ChangeNinjaSkin(ENinjaType NewNinjaType);
	UPROPERTY(EditAnywhere)
		USoundBase* SkinChangeSound;


	
	//////////////////////Player Movement Constraints//////////////////////
	// Player stamina system
	UPROPERTY(EditAnywhere)
	float MaxStamina = 100;
	UPROPERTY(EditAnywhere)
	float StaminaRate = 20;
	UPROPERTY(EditAnywhere)
	float StaminaRefreshCooldown = 2;
	UPROPERTY(EditAnywhere)
	float KickCooldown = 0.5;
	float CurrentStamina = MaxStamina;
	float CurrentKickTimer = KickCooldown;
	bool bIsSprinting = false;
	bool bIsStaminaRegen = false;
	FTimerHandle StaminaRegenHandle;
	UFUNCTION()
	void StartStaminaRegen();
	void ReduceStamina(float Amount);


	
	//////////////////////Player Universal Skills//////////////////////
	// Kick action
	UPROPERTY(EditAnywhere)
		float KickOffset = 100;
	UPROPERTY(EditAnywhere)
		float KickPower = 5000;
	UPROPERTY(EditAnywhere)
		UInputAction* KickAction;
	UPROPERTY(EditAnywhere)
		USoundBase* KickSound;
	UPROPERTY()
		bool bPlayerKicks = false;
	UFUNCTION()
		void Kick();
	UPROPERTY(EditAnywhere)
		UNiagaraSystem* KickEffectClass;

	// Sprint action
	UPROPERTY(EditAnywhere)
		float SprintAmount = 500;
	UPROPERTY(EditAnywhere)
		UInputAction* SprintAction;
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

	// Goal kick action
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UInputAction* GoalKickAction;
	UPROPERTY()
		AGoal* TargetGoal = nullptr;
	
	UPROPERTY(EditAnywhere)
		TSubclassOf<UUserWidget> GoalTargetClass;
	UFUNCTION()
		void StartGoalKick();
	UFUNCTION()
		void EndGoalKick();
	UUserWidget* CurrentGoalTarget = nullptr;
	FTimerHandle QTETimerHandle;
	bool bQTEActive = false;
	FVector SelectedTarget;
	FVector HoveredGoalTarget(); 
	void PerformGoalKick();
	FVector ProjectileVelocity(const FVector& StartPosition, const FVector& TargetPosTargetPosition);
	void DrawProjectileArc(FVector StartPosition, FVector Velocity, float TimeStep, float TotalTime);


	
	//////////////////////Ninja Custom Skills//////////////////////
	UPROPERTY(EditAnywhere)
	float UltimateChargeTime = 20.0f;
	float CurrentUltimateCharge = 0.0f;
	bool bIsChargingUltimate = false;
	
	// Ninja kick usage  
	float FireKickUsage = 1;
	float DashKickUsage = 1;
	float LightningKickUsage = 1;
	const float FireKickMax = 1;
	const float DashKickMax = 2;
	const float LightningKickMax = 3;
	const float KickRechargeRate = 0.33;

	
	////// Fire Ninja kick action //////
	// Fire kick action
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* FireKickAction;
	UPROPERTY(EditAnywhere)
	USoundBase* FireKickSound;
	// Fire kick function
	UFUNCTION()
	void FireKick();

	// Fire Ninja Ultimate Action
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* FireUltimateAction;
	UPROPERTY(EditAnywhere)
	UNiagaraSystem* FireShowerEffect;
	UPROPERTY(EditAnywhere)
	float FireShowerRadius = 400.0f;
	UPROPERTY(EditAnywhere)
	float FireShowerDuration = 10.0f;
	UPROPERTY(EditAnywhere)
	float FireShowerPushForce = 1000.0f;
	UPROPERTY(EditAnywhere)
	FVector FireShowerScale = FVector(10.0f, 10.0f, 10.0f);
	
	TArray<UNiagaraComponent*> ActiveFireShowers;
	FTimerHandle FireShowerTimerHandle;
	FTimerHandle FireShowerEffectTimerHandle;

	// Fire ultimate functions
	UFUNCTION()
	void StartFireShower();
	UFUNCTION()
	void EndFireShower();
	UFUNCTION()
	void UpdateFireShower();  // No parameters!

	// Add this to your private members
	FTimerDelegate FireShowerTimerDelegate;

	UPROPERTY(EditAnywhere)
	USoundBase* FireShowerSound; 

	UPROPERTY()
	UAudioComponent* FireShowerAudioComponent;

	
	////// Lightning Ninja kick action //////
	// Lightning kick action
	UPROPERTY(EditAnywhere)
		UInputAction* LightningKickLeftAction;
	UPROPERTY(EditAnywhere)
		UInputAction* LightningKickRightAction;
	UPROPERTY(EditAnywhere)
		USoundBase* LightningKickSound;
	// Kick strength
	UPROPERTY(EditAnywhere)
		float LightningKickPower = 1000;
	UPROPERTY(EditAnywhere)
		float MaxKickCharge = 2;
	UPROPERTY(EditAnywhere)
		float CurveForce = 2000;
	UPROPERTY(EditAnywhere)
		float KickPowerMultiplier = 2;
	float CurrentKickCharge = 0;
	bool bIsChargingKick = false;
	// Ball rotation control
	UPROPERTY(EditAnywhere)
		float SpinUpwardRatio = 0.7;
	UPROPERTY(EditAnywhere)
		float SpinForwardRatio = 0.3;
	UPROPERTY(EditAnywhere)
		float SpinPowerMultiplier = 8;
	// Ball direction control
	UPROPERTY(EditAnywhere)
		float ForwardComponent = 0.9;
	UPROPERTY(EditAnywhere)
		float UpwardComponent = 0.5;
	UPROPERTY(EditAnywhere)
		float SideComponent = 0.2;
	bool bIsLeftKick = false;
	//Lightning kick functions
	UFUNCTION()
		void StartLightningKick(bool bIsLeftKick);
	UFUNCTION()
		void EndLightningKick(bool bIsLeftKick);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UInputAction* LightningUltimateAction;

	// Ultimate power settings
	UPROPERTY(EditAnywhere)
	UNiagaraSystem* LightningBeamEffect;
	UPROPERTY(EditAnywhere)
	float LightningBeamRadius = 300.0f;
	UPROPERTY(EditAnywhere)
	float LightningBeamDamage = 100.0f;
	float CurrentBeamLifeTime = 0.0f;
	FTimerHandle UltimateChargeTimerHandle;
	UNiagaraComponent* ActiveLightningBeam = nullptr;
	UPROPERTY(EditAnywhere)
	USoundBase* LightningBeamSound;
	UPROPERTY()
	UAudioComponent* LightningBeamAudioComponent;

	// Ultimate power functions
	UFUNCTION()
	void StartLightningUltimate();
	UFUNCTION()
	void EndLightningUltimate();
	void UpdateLightningBeam(float DeltaTime);

	
	////// Wind Ninja kick action //////
	// Dash kick action
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
		UInputAction* DashKickAction;
	UPROPERTY(EditAnywhere)
		USoundBase* DashSound;
	// Dash kick values
	UPROPERTY(EditAnywhere)
		float DashDistance = 700;
	UPROPERTY(EditAnywhere)
		float DashDuration = 0.3;
	UPROPERTY(EditAnywhere)
		float BallAttachDistance = 100; 
	UPROPERTY()
		bool bIsDashing = false;
	UPROPERTY()
		FTimerHandle DashTimerHandle;
	UPROPERTY()
		ABall* CurrentlyAttachedBall = nullptr;
	// Dash kick function
	UFUNCTION()
		void DashKick();


	
	//////////////////////Actions on Player//////////////////////
	// Enemy perform stun
	void StartStun();
	UFUNCTION()
		void EndStun();
	bool bIsStunned = false;
	FTimerHandle StunHandle;
	UPROPERTY(EditAnywhere)
		USoundBase* StunSound;


	
	//////////////////////Player UI Settings//////////////////////
	// Player marker on mini map
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UPaperSpriteComponent* PlayerMarker;
	// General UI settings
	UPROPERTY(EditAnywhere)
	TSubclassOf<UInGameUI> InGameUIClass;
	UPROPERTY()
	UInGameUI* InGameUI;
	UPROPERTY(EditAnywhere)
	TSubclassOf<UHitTextUI> HitTextClass;

	
	
protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);
	
	virtual void NotifyControllerChanged() override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;


	
public:
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

};


