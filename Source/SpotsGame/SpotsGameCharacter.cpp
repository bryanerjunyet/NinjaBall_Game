// Copyright Epic Games, Inc. All Rights Reserved.

#include "SpotsGameCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Ball.h"
#include "Enemy.h"
#include "Interactable.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "EngineUtils.h"


DEFINE_LOG_CATEGORY(LogTemplateCharacter);



///////////////////////////////////////////IN-BUILT FUNCTIONS///////////////////////////////////////////

/**
 * A Ninja footballer player constructor.
 */
ASpotsGameCharacter::ASpotsGameCharacter()
{
	// Different Ninja skin mesh to put on
	DefaultMaterial1 = nullptr;
	DefaultMaterial2 = nullptr;
	FireMaterial1 = nullptr;
	FireMaterial2 = nullptr;
	LightningMaterial1 = nullptr;
	LightningMaterial2 = nullptr;
	WindMaterial1 = nullptr;
	WindMaterial2 = nullptr;

	// Default Ninja type as not-skilled Ninja
	CurrentNinjaType = ENinjaType::Default;

	// Player marker on mini map
	PlayerMarker = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("PlayerMarker"));
	PlayerMarker->SetupAttachment(RootComponent);
	PlayerMarker->SetRelativeLocation(FVector(0, 0, 200));
	PlayerMarker->SetRelativeRotation(FRotator(90, 0, 0));
	PlayerMarker->SetRelativeScale3D(FVector(1, 1, 1));
	PlayerMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlayerMarker->SetCastShadow(false);
	PlayerMarker->SetVisibleInSceneCaptureOnly(true);
	
	//////////////////////In-built code//////////////////////
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Character moves in the direction of input...	
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f); // ...at this rotation rate

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f; // The camera follows at this distance behind the character	
	CameraBoom->bUsePawnControlRotation = true; // Rotate the arm based on the controller

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName); // Attach the camera to the end of the boom and let the boom adjust to match the controller orientation
	FollowCamera->bUsePawnControlRotation = false; // Camera does not rotate relative to arm
	
	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

/**
 * This function helps with input mapping setup. 
 */
void ASpotsGameCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Add Input Mapping Context
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

/**
 * This function helps with input mapping setup. 
 * @param PlayerInputComponent Player input component
 */
void ASpotsGameCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		// Ninja skin switching
		EnhancedInputComponent->BindAction(FireNinjaAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::ChangeNinjaSkin, ENinjaType::Fire);
		EnhancedInputComponent->BindAction(LightningNinjaAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::ChangeNinjaSkin, ENinjaType::Lightning);
		EnhancedInputComponent->BindAction(WindNinjaAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::ChangeNinjaSkin, ENinjaType::Wind);

		// Pausing Game
		EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::PauseGame);
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASpotsGameCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASpotsGameCharacter::Look);

		// Kicking 
		EnhancedInputComponent->BindAction(KickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::Kick);

		// Sprinting
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::SprintStart);
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::SprintEnd);

		// Using
		EnhancedInputComponent->BindAction(UseAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::Use);

		// Goal kicking
		EnhancedInputComponent->BindAction(GoalKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartGoalKick);

		// Fire kicking
		EnhancedInputComponent->BindAction(FireKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::FireKick);

		EnhancedInputComponent->BindAction(FireUltimateAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartFireShower);
		EnhancedInputComponent->BindAction(FireUltimateAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::EndFireShower);
		
		// Lightning kicking
		EnhancedInputComponent->BindAction(LightningKickLeftAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartLightningKick, true);
		EnhancedInputComponent->BindAction(LightningKickLeftAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::EndLightningKick, true);
		EnhancedInputComponent->BindAction(LightningKickRightAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartLightningKick, false);
		EnhancedInputComponent->BindAction(LightningKickRightAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::EndLightningKick, false);

		EnhancedInputComponent->BindAction(LightningUltimateAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartLightningUltimate);
		EnhancedInputComponent->BindAction(LightningUltimateAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::EndLightningUltimate);
		
		// Dash kicking
		EnhancedInputComponent->BindAction(DashKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::DashKick);
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

/*
 * This function helps with player's default movement.
 */
void ASpotsGameCharacter::Move(const FInputActionValue& Value)
{
	// Input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr && !bIsStunned)
	{
		// Find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// Get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	
		// Get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// Add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

/**
 * This function helps with player's default looking view.
 * @param Value value
 */
void ASpotsGameCharacter::Look(const FInputActionValue& Value)
{
	// Input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// Add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

///////////////////////////////////////////GENERAL FUNCTIONS///////////////////////////////////////////

/**
 * This function setups general game settings before playing.
 */
void ASpotsGameCharacter::BeginPlay()
{
	Super::BeginPlay();

	if(InGameUIClass)
	{
		InGameUI = Cast<UInGameUI>(CreateWidget(GetGameInstance(), InGameUIClass));
		InGameUI->Player = this;
		InGameUI->UpdateValues();
		InGameUI->AddToViewport();
	}
}

/**
 * This function updates all game implementations that operates according to time.
 */
void ASpotsGameCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Stamina status implementation updates
	if(bIsStaminaRegen)
	{
		ReduceStamina(-StaminaRate * DeltaTime * 2);
	}
	
	// Sprint action implementation updates
	if(bIsSprinting)
	{
		ReduceStamina(StaminaRate * DeltaTime);
	}

	// Kick performance UI updates
	if(CurrentKickTimer < KickCooldown)
	{
		CurrentKickTimer += DeltaTime;
		if(InGameUI)
		{
			InGameUI->UpdateValues();
		}
	}

	// Goal kick implementation updates
	if (bQTEActive && TargetGoal)
	{
		// Get mouse position
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		float BestDistance = 50;
		FVector2D MousePosition;
		PC->GetMousePosition(MousePosition.X, MousePosition.Y);

		// Get closest goal offset hovered
		FVector ClosestOffset;
		bool bFound = false;

		// Update hovered goal offsets based on mouse hovered
		for (const FVector& Offset : TargetGoal->GoalKickOffsets)
		{
			FVector2D ScreenPosition;
			if (UGameplayStatics::ProjectWorldToScreen(PC, Offset, ScreenPosition))
			{
				float Distance = FVector2D::Distance(MousePosition, ScreenPosition);
				if (Distance < BestDistance)
				{
					BestDistance = Distance;
					ClosestOffset = Offset;
					bFound = true;
				}
			}
		}

		// Display on screen for any hovered goal offsets
		if (bFound)
		{
			if (!CurrentGoalTarget && GoalTargetClass)
			{
				CurrentGoalTarget = CreateWidget<UUserWidget>(PC, GoalTargetClass);
				if (CurrentGoalTarget)
					CurrentGoalTarget->AddToViewport();
			}

			if (CurrentGoalTarget)
			{
				FVector2D ScreenPos;
				UGameplayStatics::ProjectWorldToScreen(PC, ClosestOffset, ScreenPos);
				Cast<UGoalTarget>(CurrentGoalTarget)->SetScreenPosition(ScreenPos);
			}

			// Click to perform goal kick
			if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
			{
				SelectedTarget = ClosestOffset;
				PerformGoalKick();
				EndGoalKick();
			}
		}
		else
		{
			// Remove from screen for any unhovered goal offsets
			if (CurrentGoalTarget)
			{
				CurrentGoalTarget->RemoveFromParent();
				CurrentGoalTarget = nullptr;
			}
		}
	}
	
	// Ninja skills recharge implementation updates
	if (FireKickUsage < FireKickMax)
		FireKickUsage = FMath::Min(FireKickUsage + KickRechargeRate * DeltaTime, FireKickMax);
	if (DashKickUsage < DashKickMax)
		DashKickUsage = FMath::Min(DashKickUsage + KickRechargeRate * DeltaTime, DashKickMax);
	if (LightningKickUsage < LightningKickMax)
		LightningKickUsage = FMath::Min(LightningKickUsage + KickRechargeRate * DeltaTime, LightningKickMax);

	// Ultimate charge implementation updates
	if (CurrentUltimateCharge < UltimateChargeTime && !bIsChargingUltimate)
	{
		CurrentUltimateCharge = FMath::Min(CurrentUltimateCharge + DeltaTime, UltimateChargeTime);

		if (InGameUI)
		{
			InGameUI->UpdateValues();
		}
	}

	// Update active lightning beam
	if (bIsChargingUltimate && LightningBeamAudioComponent && ActiveLightningBeam)
	{
		LightningBeamAudioComponent->SetWorldLocation(ActiveLightningBeam->GetComponentLocation());

		UpdateLightningBeam(DeltaTime);
	}

	// Add to the Tick function, with other updates
	if (ActiveFireShowers.Num() > 0)
	{
		// Update fire ball positions to follow player in a circle
		for (int i = 0; i < ActiveFireShowers.Num(); i++)
		{
			if (ActiveFireShowers[i])
			{
				float Angle = 2 * PI * i / ActiveFireShowers.Num();
				FVector Offset(FMath::Cos(Angle) * FireShowerRadius, 
							  FMath::Sin(Angle) * FireShowerRadius, 
							  200.0f);
            
				FVector NewLocation = GetActorLocation() + Offset;
				ActiveFireShowers[i]->SetWorldLocation(NewLocation);
			}
		}
	}

	if (FireShowerAudioComponent && FireShowerAudioComponent->IsPlaying())
	{
		FireShowerAudioComponent->SetWorldLocation(GetActorLocation());
	}
	
	// Fire Ninja kick UI updates
	if (bIsChargingKick)
	{
		CurrentKickCharge = FMath::Min(CurrentKickCharge + DeltaTime, MaxKickCharge);
		if (InGameUI)
		{
			InGameUI->UpdateValues();
		}
	}
	
	// All UI updates
	if (InGameUI)
		InGameUI->UpdateValues();
	
}

/**
 *This function implements the pausing of the game.
 */
void ASpotsGameCharacter::PauseGame()
{
	if(!UGameplayStatics::IsGamePaused(GetWorld()))
	{
		UGameplayStatics::SetGamePaused(GetWorld(), true);
		UPauseMenu* PauseMenu = Cast<UPauseMenu>(CreateWidget(GetGameInstance(),PauseMenuClass));
		if(PauseMenu)
		{
			GetWorld()->GetFirstPlayerController()->SetShowMouseCursor(true);
			GetWorld()->GetFirstPlayerController()->SetInputMode(FInputModeUIOnly());
			PauseMenu->AddToViewport();
		}
	}
}



///////////////////////////////////////////PLAYER STATUS UPDATE///////////////////////////////////////////

/**
 * This function implements the earning of experience points for player to increase stamina and kick performance.
 */
void ASpotsGameCharacter::AddEXP(int EXPToAdd)
{
	CurrentEXP += EXPToAdd;
	while(CurrentEXP > EXPToLevel)
	{
		CurrentEXP -= EXPToLevel;
		EXPToLevel *= IncreaseMultiplier;
		KickPower *= IncreaseMultiplier;
		MaxStamina *= IncreaseMultiplier;
		ReduceStamina(-MaxStamina);
	}
	InGameUI->UpdateValues();
}



///////////////////////////////////////////PLAYER MOVEMENT CONSTRAINTS///////////////////////////////////////////

/**
 * This function implements regeneration of player's stamina when player does not sprint.
*/
void ASpotsGameCharacter::StartStaminaRegen()
{
	if (!bIsSprinting)
	{
		bIsStaminaRegen = true;
	}
}

/**
 * This function implements reduction of player's stamina as player sprints.
 */
void ASpotsGameCharacter::ReduceStamina(float Amount)
{
	CurrentStamina = FMath::Clamp(CurrentStamina - Amount,0, MaxStamina);
	if (CurrentStamina == 0)
	{
		SprintEnd();
	}
	if(CurrentStamina == MaxStamina)
	{
		bIsStaminaRegen = false;
	}
	if(InGameUI)
	{
		InGameUI->UpdateValues();
	}
}


///////////////////////////////////////////PLAYER UNIVERSAL SKILLS///////////////////////////////////////////

/**
 * This function implements the sprinting start action of player based on stamina.
 */
void ASpotsGameCharacter::SprintStart()
{
	if (!bIsSprinting)
	{
		if (CurrentStamina > 0)
		{
			GetCharacterMovement()->MaxWalkSpeed += SprintAmount;
			bIsSprinting = true;
			bIsStaminaRegen = false;
		}
	}
}

/**
 * This function implements the sprinting end action of player based on stamina.
 */
void ASpotsGameCharacter::SprintEnd()
{
	if (bIsSprinting)
	{
		GetCharacterMovement()->MaxWalkSpeed -= SprintAmount;
		bIsSprinting = false;
		GetWorld()->GetTimerManager().SetTimer(StaminaRegenHandle, this, &ASpotsGameCharacter::StartStaminaRegen, StaminaRefreshCooldown);
	}
}

/**
 * This function implements the ability of player to interact or use item in the game environment.
 */
void ASpotsGameCharacter::Use()
{
	FVector Start = GetActorLocation();
	FVector End = Start + GetFollowCamera()->GetForwardVector() * UseDistance;
	FHitResult HitData;

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(this);

	FCollisionQueryParams TraceParams;
	TraceParams.bTraceComplex = true;
	TraceParams.bReturnPhysicalMaterial = false;
	TraceParams.AddIgnoredActors(ActorsToIgnore);
	TraceParams.TraceTag = FName("Use Trace Tag");
	GetWorld()->DebugDrawTraceTag = TraceParams.TraceTag;
	bool bSweep = GetWorld()->LineTraceSingleByChannel(HitData, Start, End, ECC_Visibility, TraceParams);
	if (bSweep)
	{
		if (HitData.GetActor())
		{
			UE_LOG(LogTemp, Warning, TEXT("We hit: %s"), *HitData.GetActor()->GetName());
			if (HitData.GetActor()->GetClass()->ImplementsInterface(UInteractable::StaticClass()))
			{
				IInteractable::Execute_Interact(HitData.GetActor());
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Actor not interactable!"));
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("What happened?!"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Didn't hit an actor!"));
	}
	
}

/**
 * This function implements the normal kick action for player to perform basic forward kick to the ball.
 */
void ASpotsGameCharacter::Kick()
{
	if (CurrentKickTimer >= KickCooldown)
	{
		if(KickEffectClass)
		{
			UNiagaraComponent* SpawnedEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), KickEffectClass, GetActorLocation(), GetActorRotation());
			SpawnedEffect->SetColorParameter(FName("User.SpawnColour"), FLinearColor::MakeRandomColor());
		}
		
		CurrentKickTimer = 0;
		FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
		TArray<FHitResult> Hits;
		FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
		GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);
		DrawDebugBox(GetWorld(), Location, Cube.GetExtent(), FColor::White);

		TArray<AActor*> HitEnemies;
		for (FHitResult Hit : Hits)
		{
			if (Hit.GetActor() != this)
			{
				ABall* Ball = Cast<ABall>(Hit.GetActor());
				if (Ball)
				{
					FVector LaunchDirection = Ball->BallMesh->GetComponentLocation() - GetActorLocation();
					LaunchDirection.Normalize();
					LaunchDirection *= 3;
					LaunchDirection += FVector::UpVector;
					Ball->BallMesh->AddImpulse(LaunchDirection*KickPower);
					Ball->LastTouch = this;
					bPlayerKicks = true;
					if (KickSound)
					{
						UGameplayStatics::PlaySoundAtLocation(this, KickSound, GetActorLocation());
					}	
				}
				AEnemy* Enemy = Cast<AEnemy>(Hit.GetActor());
				if (Enemy)
				{
					if (bPlayerKicks == false) // Flag modifier to not kick and ragdoll at the same time
					{

						Enemy->Ragdoll();
						FVector LaunchDirection = Enemy->GetActorLocation() - GetActorLocation();
						LaunchDirection.Normalize();
						LaunchDirection *= 3;
						LaunchDirection += FVector::UpVector;
						Enemy->GetMesh()->AddImpulse(LaunchDirection*KickPower);

						if (!HitEnemies.Contains(Enemy))
						{
							HitEnemies.Add(Enemy);
							if (HitTextClass)
							{
								UHitTextUI* SpawnedHit = Cast<UHitTextUI>(CreateWidget(GetGameInstance(), HitTextClass));
								UGameplayStatics::ProjectWorldToScreen(GetWorld()->GetFirstPlayerController(), Enemy->GetMesh()->GetComponentLocation(), SpawnedHit->CurrentLocation);
								SpawnedHit->HitText->SetText(FText::FromString(SpawnedHit->WordList[FMath::RandRange(0, SpawnedHit->WordList.Num() - 1)]));
								SpawnedHit->TargetLocation += SpawnedHit->CurrentLocation;
								SpawnedHit->AddToViewport();
							}
						}

						if (CurrentNinjaType == ENinjaType::Wind )
						{
							// Reset ultimate charge
							CurrentUltimateCharge = 0.0f;
							if (InGameUI)
							{
								InGameUI->UpdateValues();
							}	
						}
						
					}
				}
			}
		}
	}
	bPlayerKicks = false;
}

//=========================GOAL KICK IMPLEMENTATION=========================//

/**
 * This function implements the start of goal kick for player (any Ninja) to perform precise target position to goal. 
 */
void ASpotsGameCharacter::StartGoalKick()
{
	// Check for player has kick to prevent ragdoll
	bPlayerKicks = true;

	
	//// NO ACTIVATION WHEN!!! ////
	
	// 1. Activated second time!
	if (bQTEActive) return;

	// 2. No goal and no optimum shooting distance
	AGoal* ClosestGoal = nullptr;
	float MinDistance = FLT_MAX;
	for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
	{
		AGoal* Goal = *It;
		float Dist = FVector::Dist(GetActorLocation(), Goal->GetActorLocation());
		if (Dist < MinDistance)
		{
			MinDistance = Dist;
			ClosestGoal = Goal;
		}
	}
	if (!ClosestGoal || MinDistance > 2500.f) return;
	
	// 3. Player not infront of goal
	FVector Forward = GetActorForwardVector();
	FVector ToGoal = (ClosestGoal->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	if (FVector::DotProduct(Forward, ToGoal) < 0.3f) return;
	
	// 4. No ball infront of player
	bool bHasBall = false;
	FVector Location = GetActorLocation() + GetActorForwardVector() * 300;
	TArray<FHitResult> Hits;
	FCollisionShape Sphere = FCollisionShape::MakeSphere(200);
	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Sphere);
	for (const FHitResult& Hit : Hits)
	{
		if (Cast<ABall>(Hit.GetActor()))
		{
			bHasBall = true;
			break;
		}
	}
	if (!bHasBall) return;

	
	//// ONLY ACTIVATE GOAL KICK WITH QTE////

	// Show mouse cursor for precise aim
	TargetGoal = ClosestGoal;
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (PlayerController)
	{
		PlayerController->bShowMouseCursor=true;
	}
	bQTEActive = true;
	
	// Goal target offsets UI updates
	if (CurrentGoalTarget)
	{
		CurrentGoalTarget->RemoveFromParent();
		CurrentGoalTarget = nullptr;
	}
	
	// QTE settings of 1.5s rate for slow-mo effect
	GetWorldTimerManager().SetTimer(QTETimerHandle, this, &ASpotsGameCharacter::EndGoalKick, 1.5f, false);
	FTimerHandle DelayHandle;
	GetWorld()->GetTimerManager().SetTimer(DelayHandle, [this]()
	{
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.2f);
	}, 0.05f, false); 
	
}

/**
 * This function implements the end of goal kick for player (any Ninja) to perform precise target position to goal. 
 */
void ASpotsGameCharacter::EndGoalKick()
{
	// Resets QTE inactive state
	bQTEActive = false;

	// Resets invisible mouse cursor
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (PlayerController)
	{
		PlayerController->bShowMouseCursor=false;
	}	
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	// Removes all goal target offsets UI 
	if (CurrentGoalTarget)
	{
		CurrentGoalTarget->RemoveFromParent();
		CurrentGoalTarget = nullptr;
	}

	// Resets back to normal time
	GetWorldTimerManager().ClearTimer(QTETimerHandle);

	// Resets player without current kick
	bPlayerKicks = false;

}

/**
 *This function implements the part of goal kick implementation for updates on hovered goal target offsets. 
 */
FVector ASpotsGameCharacter::HoveredGoalTarget()
{
	// No hovered goal offsets
	if (!TargetGoal) return FVector::ZeroVector;

	// Determined by mouse position
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	FVector2D MousePos;
	PC->GetMousePosition(MousePos.X, MousePos.Y);

	// Determined by closest hovered goal offsets
	float BestDist = 50.f;
	FVector ClosestOffset = FVector::ZeroVector;
	bool bFound = false;
	
	for (const FVector& Offset : TargetGoal->GoalKickOffsets)
	{
		FVector2D ScreenPos;
		if (UGameplayStatics::ProjectWorldToScreen(PC, Offset, ScreenPos))
		{
			float Dist = FVector2D::Distance(MousePos, ScreenPos);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				ClosestOffset = Offset;
				bFound = true;
			}
		}
	}

	return bFound ? ClosestOffset : FVector::ZeroVector;
}

/**
 * This function implements the action of goal kick for player (any Ninja) to perform precise target position to goal. 
 */
void ASpotsGameCharacter::PerformGoalKick()
{
	// No selected target goal position
    if (!TargetGoal || SelectedTarget.IsZero()) return;

    // Check ball infront to kick
    FVector Location = GetActorLocation() + GetActorForwardVector() * 200;
    TArray<FHitResult> Hits;
    FCollisionShape Sphere = FCollisionShape::MakeSphere(200);
    GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Sphere);
	DrawDebugBox(GetWorld(), Location, FVector(50.f, 100.f, 150.f), FQuat::Identity, FColor::White, false, 5.f, 0, 2.f);

    for (FHitResult Hit : Hits)
    {
        if (ABall* Ball = Cast<ABall>(Hit.GetActor()))
        {
            ////// Projectile Trajectory of Goal Kick //////
            FVector StartPosition = Ball->GetActorLocation();
            FVector TargetPosition = SelectedTarget;
            
            // Total launch velocity to target goal offset
            FVector LaunchVelocity = ProjectileVelocity(StartPosition, TargetPosition);
            
            // Draw out projectile trajectory
        	DrawProjectileArc(StartPosition, LaunchVelocity, 0.05f, 2.0f); 

            // Update ball state
            Ball->BallMesh->SetPhysicsLinearVelocity(LaunchVelocity, false);
            Ball->LastTouch = this;
        	
            break;
        }
    }
}

/**
 * This function implements the part of goal kick implementation to calculate projectile velocity of the goal kick. 
 * @param StartPosition Starting point of ball kicked
 * @param Velocity Total launch velocity
 * @param TimeStep Time step to draw
 * @param TotalTime Total time display
 */
void ASpotsGameCharacter::DrawProjectileArc(FVector StartPosition, FVector Velocity, float TimeStep, float TotalTime)
{
	const FVector GravityVector = FVector(0, 0, GetWorld()->GetGravityZ());
    
	FVector PreviousPos = StartPosition;
	for (float Time = TimeStep; Time <= TotalTime; Time += TimeStep)
	{
		FVector CurrentPos = StartPosition + Velocity * Time + 0.5f * GravityVector * Time * Time;
		DrawDebugLine(GetWorld(), PreviousPos, CurrentPos, FColor::White, false, 5.f, 0, 1.5f);
		PreviousPos = CurrentPos;
	}
}

/**
 * This function implements the part of goal kick implementation to calculate projectile velocity of the goal kick. 
 * @param StartPosition Starting point of ball kicked
 * @param TargetPosition Target point of goal post
 * @return Total launch velocity
 */
FVector ASpotsGameCharacter::ProjectileVelocity(const FVector& StartPosition, const FVector& TargetPosition)
{
    // Physics constants
    const float Gravity = GetWorld()->GetGravityZ() * -1; 
    const float ArcHeight = 300.f;
    
    // Horizontal and vertical distances
    FVector HorizontalDelta = TargetPosition - StartPosition;
    HorizontalDelta.Z = 0; 

	// Eventual distance and height
    float Distance2D = HorizontalDelta.Size();
    float HeightDelta = TargetPosition.Z - StartPosition.Z;
    
    // Initial velocity components
    float Time = FMath::Sqrt(2 * (ArcHeight - HeightDelta) / Gravity) + FMath::Sqrt(2 * ArcHeight / Gravity);

	// Horizontal and vertical speed
    float HorizontalSpeed = Distance2D / Time;
    float VerticalSpeed = FMath::Sqrt(2 * Gravity * ArcHeight);
    
    // Velocity vector
    FVector LaunchVelocity = HorizontalDelta.GetSafeNormal() * HorizontalSpeed;
    LaunchVelocity.Z = VerticalSpeed;
    
    return LaunchVelocity;
}



///////////////////////////////////////////NINJA CUSTOM SKILLS///////////////////////////////////////////

/**
 * This function implements the switching of Ninja skin based on chosen Ninja type.
 * @param NewNinjaType Ninja type selected to change
 */
void ASpotsGameCharacter::ChangeNinjaSkin(ENinjaType NewNinjaType)
{
	if (GetMesh() && GetMesh()->GetMaterials().Num() >= 2)
	{
		// Sound effect for skin change
		if (SkinChangeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, SkinChangeSound, GetActorLocation());
		}

		// Switch Ninja upper and lower body skin based on chosen Ninja type
		CurrentNinjaType = NewNinjaType;
		switch (CurrentNinjaType)
		{
		case ENinjaType::Fire:
			GetMesh()->SetMaterial(0, FireMaterial1);
			GetMesh()->SetMaterial(1, FireMaterial2);
			break;
                
		case ENinjaType::Lightning:
			GetMesh()->SetMaterial(0, LightningMaterial1);
			GetMesh()->SetMaterial(1, LightningMaterial2);
			break;
                
		case ENinjaType::Wind:
			GetMesh()->SetMaterial(0, WindMaterial1);
			GetMesh()->SetMaterial(1, WindMaterial2);
			break;
                
		case ENinjaType::Default:
		default:
			GetMesh()->SetMaterial(0, DefaultMaterial1);
			GetMesh()->SetMaterial(1, DefaultMaterial2);
			break;
		}
        
		// Update UI for selected Ninja type
		if (InGameUI)
		{
			InGameUI->UpdateValues();
		}
	}
}

//=========================FIRE KICK IMPLEMENTATION=========================//

/**
 * This function implements the action of fire kick for Fire Ninja to perform powerful kick
 * where any enemy that touches the fire ball will be exploded away. 
 */
void ASpotsGameCharacter::FireKick()
{
	// Check for player has kick to prevent ragdoll
	bPlayerKicks = true;

	////// ONLY FIRE NINJA WITH AVAILABLE KICK USAGE //////
	if (CurrentNinjaType != ENinjaType::Fire || FireKickUsage < 1) return;

	// Sound effect for fire kick
	if (FireKickSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireKickSound, GetActorLocation());
	}

	// Check ball infront to kick
	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
	TArray<FHitResult> Hits;
	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);

	for (FHitResult Hit : Hits)
	{
		if (Hit.GetActor() != this)
		{
			ABall* Ball = Cast<ABall>(Hit.GetActor());
			if (Ball)
			{
				// Reduce fire kick usage
				FireKickUsage -= 1;
				
				// Apply fire ball effect
				Ball->SetFireBall(true, 2);

				// Apply powerful forward kick with slight upward angle
				FVector LaunchDirection = (GetActorForwardVector() * 0.5);
				LaunchDirection.Normalize();

				// Update ball state
				Ball->BallMesh->AddImpulse(LaunchDirection * KickPower, NAME_None, true);
				Ball->LastTouch = this;
			}
		}
	}
	// Resets player without current kick
	bPlayerKicks = false;

}


/**
 * This function implements the action of showering fireballs from mid sky for the ultimate power of Fire Ninja. 
 */
void ASpotsGameCharacter::StartFireShower()
{
	//// Only Fire Ninja with fully charged ultimate ////
	if (CurrentNinjaType != ENinjaType::Fire || 
		CurrentUltimateCharge < UltimateChargeTime || 
		ActiveFireShowers.Num() > 0)
	{
		return;
	}

	if (FireShowerSound)
	{
		FireShowerAudioComponent = UGameplayStatics::SpawnSoundAttached(
			FireShowerSound,
			GetRootComponent(),
			NAME_None,
			FVector::ZeroVector,
			EAttachLocation::KeepRelativeOffset,
			true
		);
        
		if (FireShowerAudioComponent)
		{
			FireShowerAudioComponent->FadeIn(0.5f);
		}
	}

	// Start the fire shower
	CurrentUltimateCharge = 0.0f;
    
	// Spawn 6 fire balls in a circle around the player
	for (int i = 0; i < 8; i++)
	{
		float Angle = 2 * PI * i / 8;
		FVector Offset(FMath::Cos(Angle) * FireShowerRadius, 
					  FMath::Sin(Angle) * FireShowerRadius, 
					  50.0f);
        
		UNiagaraComponent* FireBall = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			FireShowerEffect,
			GetActorLocation() + Offset,
			FRotator(0, Angle * 180/PI, 0),
			FireShowerScale,  // scale parameter
			true,
			true,
			ENCPoolMethod::ManualRelease
		);
        
		if (FireBall)
		{
			ActiveFireShowers.Add(FireBall);
			FireBall->SetWorldRotation(FRotator(0, Angle * 180/PI, 0));
		}
	}

	// Timer setup 
	FireShowerTimerDelegate.BindUObject(this, &ASpotsGameCharacter::UpdateFireShower);
	GetWorld()->GetTimerManager().SetTimer(
		FireShowerTimerHandle, 
		FireShowerTimerDelegate, 
		0.1f, 
		true
	);

	// Set end timer
	GetWorld()->GetTimerManager().SetTimer(
		FireShowerEffectTimerHandle,
		this,
		&ASpotsGameCharacter::EndFireShower,
		FireShowerDuration,
		false
	);
	
    // Update UI
    if (InGameUI)
    {
        InGameUI->UpdateValues();
    }
}

/**
 * This function implements the action of showering fireballs from mid sky for the ultimate power of Fire Ninja. 
 */
void ASpotsGameCharacter::UpdateFireShower()
{
	// Position updates 
	for (int i = 0; i < ActiveFireShowers.Num(); i++)
	{
		if (ActiveFireShowers[i])
		{
			float Angle = 2 * PI * i / ActiveFireShowers.Num();
			FVector Offset(FMath::Cos(Angle) * FireShowerRadius, 
						  FMath::Sin(Angle) * FireShowerRadius, 
						  200.0f);
			ActiveFireShowers[i]->SetWorldLocation(GetActorLocation() + Offset);
		}
	}

	// Enemy detection and push
	TArray<AActor*> OverlappingActors;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
    
	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		GetActorLocation(),
		FireShowerRadius,
		ObjectTypes,
		AEnemy::StaticClass(),
		TArray<AActor*>(),
		OverlappingActors
	);

	for (AActor* Actor : OverlappingActors)
	{
		if (AEnemy* Enemy = Cast<AEnemy>(Actor))
		{
			FVector PushDirection = (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal();
			PushDirection.Z = 0.3f;
			Enemy->LaunchCharacter(PushDirection * FireShowerPushForce, true, true);
		}
	}
}

/**
 * This function implements the action of showering fireballs from mid sky for the ultimate power of Fire Ninja. 
 */
void ASpotsGameCharacter::EndFireShower()
{
	GetWorld()->GetTimerManager().ClearTimer(FireShowerTimerHandle);

	// Remove fire effect
	for (UNiagaraComponent* FireBall : ActiveFireShowers)
	{
		if (FireBall) FireBall->DestroyComponent();
	}
	ActiveFireShowers.Empty();

	if (FireShowerAudioComponent && FireShowerAudioComponent->IsPlaying())
	{
		FireShowerAudioComponent->FadeOut(0.5f, 0.0f);
		FireShowerAudioComponent = nullptr;  
	}

	// Start ultimate recharge
	GetWorld()->GetTimerManager().SetTimer(UltimateChargeTimerHandle, [this]()
	{
		CurrentUltimateCharge += GetWorld()->GetDeltaSeconds();
		if (CurrentUltimateCharge >= UltimateChargeTime)
		{
			GetWorld()->GetTimerManager().ClearTimer(UltimateChargeTimerHandle);
		}
	}, GetWorld()->GetDeltaSeconds(), true);
}


//=========================Lightning KICK IMPLEMENTATION=========================//

/**
 * This function implements the start of Lightning kick for Lightning Ninja to perform curved kick
 * where the kicked ball spins and curve its trajectory.
 * @param bLeftKick Left or right directional kick
 */
void ASpotsGameCharacter::StartLightningKick(bool bLeftKick)
{
	////// ONLY Lightning NINJA WITH AVAILABLE KICK USAGE //////
	if (CurrentNinjaType != ENinjaType::Lightning || LightningKickUsage < 1.0f) return;

	// Check for player has kick to prevent ragdoll
	bPlayerKicks = true;

	// Reduce Lightning kick usage
	LightningKickUsage -= 1.0f;

	// Check Lightning kick state
	bIsChargingKick = true;
	this->bIsLeftKick = bLeftKick;
	CurrentKickCharge = 0;
	
	// Update Lightning kick charging kick UI
	if (InGameUI)
	{
		InGameUI->UpdateValues();
	}

}

/**
 * This function implements the end of Lightning kick for Lightning Ninja to perform curved kick
 * where the kicked ball spins and curve its trajectory.
 * @param bLeftKick Left or right directional kick
 */
void ASpotsGameCharacter::EndLightningKick(bool bLeftKick)
{
	////// ONLY Lightning NINJA WITH CHARGING KICK //////
	if (CurrentNinjaType != ENinjaType::Lightning || !bIsChargingKick) return;

	// Check ball infront to kick
	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
	TArray<FHitResult> Hits;
	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);

	for (FHitResult Hit : Hits)
	{
		if (Hit.GetActor() != this)
		{
			ABall* Ball = Cast<ABall>(Hit.GetActor());
			if (Ball)
			{
				// ***Charged Kick*** //
				// Maximum charged 100% only
				float ChargeRatio = FMath::Clamp(CurrentKickCharge / MaxKickCharge, 0, 1);
				// Minimum multiplier 1
				float ChargeMultiplier = 1 + (KickPowerMultiplier - 1) * ChargeRatio;
				// Debugging option for charged kick
				GEngine->AddOnScreenDebugMessage(1, 15, FColor::Green,FString::Printf(TEXT("Charge ratio: %.2f and PowerMultiplier: %.2f"), ChargeRatio, ChargeMultiplier));

				// ***Lightning Kick*** //
				// Impulse of forward, upward & side  
				FVector LaunchDirection = (GetActorForwardVector() * ForwardComponent) + (FVector::UpVector * UpwardComponent) + ((bLeftKick ? -GetActorRightVector() : GetActorRightVector()) * SideComponent);
				LaunchDirection.Normalize();
				FVector TotalImpulse = LaunchDirection * LightningKickPower * ChargeMultiplier;
				// Imaginary kick trajectory
				DrawDebugLine(GetWorld(), Ball->GetActorLocation(), Ball->GetActorLocation() + TotalImpulse.GetSafeNormal() * 500, FColor::Yellow, false, 2, 0, 2);
				Ball->BallMesh->AddImpulse(TotalImpulse, NAME_None, true);
			
				// ***Curve Shot*** //
				// Spin ball
				FVector SpinAxis = (FVector::UpVector * SpinUpwardRatio + GetActorForwardVector() * SpinForwardRatio) * (bLeftKick ? -1 : 1);
				SpinAxis.Normalize();
				float SpinStrength = CurveForce * SpinPowerMultiplier * ChargeRatio;

				// Rotational force/ torque to spin ball 
				Ball->BallMesh->AddTorqueInRadians(SpinAxis * SpinStrength, NAME_None, true);
				Ball->LastTouch = this;

				// Sound effect for fire kick
				if (LightningKickSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, LightningKickSound, GetActorLocation());
				}
			}
		}
	}

	// Reset Lightning kick state
	bIsChargingKick = false;
	CurrentKickCharge = 0;

	// Update Lightning kick charging kick UI
	if (InGameUI)
	{
		InGameUI->UpdateValues();
	}

	// Resets player without current kick
	bPlayerKicks = false;

}

/**
 * This function implements the action of striking lightning beam from sky for the ultimate power of Lightning Ninja. 
 */
void ASpotsGameCharacter::StartLightningUltimate()
{
	//// Only Lightning Ninja with fully charged ultimate can use this ////
	if (CurrentNinjaType != ENinjaType::Lightning || 
		CurrentUltimateCharge < UltimateChargeTime || 
		bIsChargingUltimate)
	{
		return;
	}

	// Get ball's last location
	ABall* Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
	if (!Ball)
	{
		return;
	}

	// Start charging ultimate
	bIsChargingUltimate = true;
	CurrentBeamLifeTime = 0.0f;

	// Spawn lightning beam
	ActiveLightningBeam = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		LightningBeamEffect,
		Ball->GetActorLocation(),
		FRotator::ZeroRotator,
		FVector(1.0f),
		true,
		true,
		ENCPoolMethod::ManualRelease
	);

	// Set initial lifetime
	if (ActiveLightningBeam)
	{
		ActiveLightningBeam->SetFloatParameter(FName("BeamLifetime"), 0.1f);
	}

	if (LightningBeamSound)
	{
		LightningBeamAudioComponent = UGameplayStatics::SpawnSoundAttached(
			LightningBeamSound,
			GetRootComponent(),
			NAME_None,
			FVector::ZeroVector,
			EAttachLocation::KeepRelativeOffset,
			true
		);
	}
}

/**
 * This function implements the action of striking lightning beam from sky for the ultimate power of Lightning Ninja. 
 */
void ASpotsGameCharacter::UpdateLightningBeam(float DeltaTime)
{
	if (!bIsChargingUltimate || !ActiveLightningBeam)
	{
		return;
	}

	// Increase lifetime while holding input button 
	CurrentBeamLifeTime = FMath::Min(CurrentBeamLifeTime + DeltaTime, 5.0f);
    
	// Update beam's lifetime parameter
	ActiveLightningBeam->SetFloatParameter(FName("LifeTime"), CurrentBeamLifeTime);

	// Check for enemies in radius
	TArray<AActor*> OverlappingActors;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
    
	UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		ActiveLightningBeam->GetComponentLocation(),
		LightningBeamRadius,
		ObjectTypes,
		AEnemy::StaticClass(),
		TArray<AActor*>(),
		OverlappingActors
	);

	// Kill enemies in radius instantly
	for (AActor* Actor : OverlappingActors)
	{
		if (AEnemy* Enemy = Cast<AEnemy>(Actor))
		{
			Enemy->LightningShock();
		}
	}

	// Automatically end if reached max lifetime
	if (CurrentBeamLifeTime >= 5.0f)
	{
		EndLightningUltimate();
	}
}

/**
 * This function implements the action of striking lightning beam from sky for the ultimate power of Lightning Ninja. 
 */
void ASpotsGameCharacter::EndLightningUltimate()
{
	if (!bIsChargingUltimate)
	{
		return;
	}

	bIsChargingUltimate = false;
	CurrentUltimateCharge = 0.0f;

	// Immediately deactivate the beam
	if (ActiveLightningBeam)
	{
		ActiveLightningBeam->DeactivateImmediate();
		ActiveLightningBeam = nullptr;
	}

	if (LightningBeamAudioComponent && LightningBeamAudioComponent->IsPlaying())
	{
		LightningBeamAudioComponent->Stop();
		LightningBeamAudioComponent = nullptr;
	}
    
	// Start ultimate recharge
	GetWorld()->GetTimerManager().SetTimer(UltimateChargeTimerHandle, [this]()
	{
		CurrentUltimateCharge += GetWorld()->GetDeltaSeconds();
		if (CurrentUltimateCharge >= UltimateChargeTime)
		{
			GetWorld()->GetTimerManager().ClearTimer(UltimateChargeTimerHandle);
		}
	}, GetWorld()->GetDeltaSeconds(), true);
}


//=========================DASH KICK IMPLEMENTATION=========================//

/**
 * This function implements the action of dash kick for Wind Ninja to perform dashing forward
 * swiftly with the ball carried together or without too.
 */
void ASpotsGameCharacter::DashKick()
{
	////// ONLY WIND NINJA WITH AVAILABLE KICK USAGE //////
    if (CurrentNinjaType != ENinjaType::Wind || DashKickUsage < 1 || bIsDashing ) return;

	// Reduce dash kick usage
	DashKickUsage -= 1;

	// Check ball infront to dash along
    FVector StartLocation = GetActorLocation();
    FVector EndLocation = StartLocation + GetActorForwardVector() * BallAttachDistance;
    TArray<FHitResult> Hits;
    FCollisionShape Sphere = FCollisionShape::MakeSphere(100); // Adjust sphere radius as needed
    bool bHit = GetWorld()->SweepMultiByChannel(Hits,StartLocation,EndLocation,FQuat::Identity,ECC_WorldDynamic,Sphere);
    ABall* NearbyBall = nullptr;
    if (bHit)
    {
        for (FHitResult Hit : Hits)
        {
            NearbyBall = Cast<ABall>(Hit.GetActor());
            if (NearbyBall)
            {
                break;
            }
        }
    }

    if (NearbyBall)
    {
        // Disable ball physics temporarily
        NearbyBall->BallMesh->SetSimulatePhysics(false);
        
        // Attach ball to player to dash along too
        FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, false);
        NearbyBall->AttachToComponent(GetMesh(), Rules, FName("hand_r")); 
    	CurrentlyAttachedBall = NearbyBall;
    }
	bIsDashing = true;
    
    // Dash direction and location
    FVector DashDirection = GetActorForwardVector();
    FVector DashTarget = GetActorLocation() + DashDirection * DashDistance;

    // Dash duration with smooth transition
    float DashTimeElapsed = 0;
    FVector DashStartLocation = GetActorLocation();
    GetWorld()->GetTimerManager().SetTimer(
        DashTimerHandle,
        [this, DashStartLocation, DashTarget, DashTimeElapsed]() mutable
        {
            DashTimeElapsed += GetWorld()->GetDeltaSeconds();
            float Alpha = FMath::Clamp(DashTimeElapsed / DashDuration, 0, 1);
            
            // Smooth interpolation with ease out
            Alpha = FMath::Sin(Alpha * PI * 0.5);
            
            FVector NewLocation = FMath::Lerp(DashStartLocation, DashTarget, Alpha);
            SetActorLocation(NewLocation, true); 
            
            if (Alpha >= 1)
            {
                // Complete dash
                bIsDashing = false;
                GetWorld()->GetTimerManager().ClearTimer(DashTimerHandle);
                
                if (CurrentlyAttachedBall)
                {
                	// Release ball when attached
                    CurrentlyAttachedBall->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
                    CurrentlyAttachedBall->BallMesh->SetSimulatePhysics(true);
                    
                    // Apply forward momentum to ball
                    FVector LaunchDirection = GetActorForwardVector();
                    CurrentlyAttachedBall->BallMesh->AddImpulse(LaunchDirection*1000, NAME_None, true);
                    CurrentlyAttachedBall = nullptr;
                }
            }
        },
        GetWorld()->GetDeltaSeconds(),
        true
    );

	// Sound effect for dash kick
	if (DashSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, DashSound, GetActorLocation());
    }
}



///////////////////////////////////////////ACTIONS ON PLAYER///////////////////////////////////////////

/*
This function implements stunt start action on player by the enemy.
*/
void ASpotsGameCharacter::StartStun()
{
	bIsStunned = true;
	if (StunSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, StunSound, GetActorLocation());
	}
	GetWorld()->GetTimerManager().SetTimer(StunHandle, this, &ASpotsGameCharacter::EndStun, 2);
}

/*
This function implements stunt end action on player by the enemy.
*/
void ASpotsGameCharacter::EndStun()
{
	bIsStunned = false; 
}
















