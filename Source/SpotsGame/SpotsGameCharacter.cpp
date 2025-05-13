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
#include "Goal.h"
#include "GoalTarget.h"
#include "EngineUtils.h"



// #include "Blueprint/UserWidget.h"
// #include "InGameUI.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// ASpotsGameCharacter

ASpotsGameCharacter::ASpotsGameCharacter()
{
	// Set default materials (you'll need to set these in the editor)
	DefaultMaterial1 = nullptr;
	DefaultMaterial2 = nullptr;
	FireMaterial1 = nullptr;
	FireMaterial2 = nullptr;
	BananaMaterial1 = nullptr;
	BananaMaterial2 = nullptr;
	WindMaterial1 = nullptr;
	WindMaterial2 = nullptr;

	// Set default ninja type
	CurrentNinjaType = ENinjaType::Default;
	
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
	
	PlayerMarker = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("PlayerMarker"));
	PlayerMarker->SetupAttachment(RootComponent);
	PlayerMarker->SetRelativeLocation(FVector(0.f, 0.f, 200.f)); // Hover above ground
	PlayerMarker->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // Flat facing camera
	PlayerMarker->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
	PlayerMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlayerMarker->SetCastShadow(false);
	PlayerMarker->SetVisibleInSceneCaptureOnly(true);

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

//////////////////////////////////////////////////////////////////////////
// Input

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

void ASpotsGameCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {


		// Skin switching
		EnhancedInputComponent->BindAction(FireNinjaAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::ChangeNinjaSkin, ENinjaType::Fire);
		EnhancedInputComponent->BindAction(BananaNinjaAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::ChangeNinjaSkin, ENinjaType::Banana);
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

		// Kicking & Sprinting
		EnhancedInputComponent->BindAction(KickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::Kick);
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::SprintStart);
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::SprintEnd);

		// Using
		EnhancedInputComponent->BindAction(UseAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::Use);

		// Banana kicking
		EnhancedInputComponent->BindAction(BananaKickLeftAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::BananaKickStart, true);
		EnhancedInputComponent->BindAction(BananaKickLeftAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::BananaKickEnd, true);
		EnhancedInputComponent->BindAction(BananaKickRightAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::BananaKickStart, false);
		EnhancedInputComponent->BindAction(BananaKickRightAction, ETriggerEvent::Completed, this, &ASpotsGameCharacter::BananaKickEnd, false);

		EnhancedInputComponent->BindAction(GoalKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartGoalKick);

		// Fire kick
		EnhancedInputComponent->BindAction(FireKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::FireKick);

		// Dash kick
		EnhancedInputComponent->BindAction(DashKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::DashKick);


	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ASpotsGameCharacter::ChangeNinjaSkin(ENinjaType NewNinjaType)
{
	if (GetMesh() && GetMesh()->GetMaterials().Num() >= 2)
	{
		if (SkinChangeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(
				this, 
				SkinChangeSound, 
				GetActorLocation()
			);
		}
		
		CurrentNinjaType = NewNinjaType;
        
		switch (CurrentNinjaType)
		{
		case ENinjaType::Fire:
			GetMesh()->SetMaterial(0, FireMaterial1);
			GetMesh()->SetMaterial(1, FireMaterial2);
			break;
                
		case ENinjaType::Banana:
			GetMesh()->SetMaterial(0, BananaMaterial1);
			GetMesh()->SetMaterial(1, BananaMaterial2);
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
        
		// Update UI
		if (InGameUI)
		{
			InGameUI->UpdateValues();
		}
	}
}

void ASpotsGameCharacter::StartStaminaRegen()
{
	if (!bIsSprinting)
	{
		bIsStaminaRegen = true;
	}
}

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

void ASpotsGameCharacter::StartStun()
{
	bIsStunned = true;
	if (StunSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, StunSound, GetActorLocation());
	}
	GetWorld()->GetTimerManager().SetTimer(StunHandle, this, &ASpotsGameCharacter::EndStun, 2);
}

void ASpotsGameCharacter::EndStun()
{
	bIsStunned = false; 
}

void ASpotsGameCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Recharge kick usage
	if (FireKickUsage < FireKickMax)
		FireKickUsage = FMath::Min(FireKickUsage + KickRechargeRate * DeltaTime, FireKickMax);

	if (DashKickUsage < DashKickMax)
		DashKickUsage = FMath::Min(DashKickUsage + KickRechargeRate * DeltaTime, DashKickMax);

	if (BananaKickUsage < BananaKickMax)
		BananaKickUsage = FMath::Min(BananaKickUsage + KickRechargeRate * DeltaTime, BananaKickMax);

	if (InGameUI)
		InGameUI->UpdateValues();

	if (bIsChargingKick)
	{
		CurrentKickCharge = FMath::Min(CurrentKickCharge + DeltaTime, MaxKickCharge);
		if (InGameUI)
		{
			InGameUI->UpdateValues();
		}
		
		// // Add debug message display
		// GEngine->AddOnScreenDebugMessage(0, 0.f, FColor::Red,FString::Printf(TEXT("Charging Kick: %.2f / %.2f"), CurrentKickCharge, MaxKickCharge));
	}

	if(bIsSprinting)
    {
		ReduceStamina(StaminaRate * DeltaTime);
    }
    if(bIsStaminaRegen)
    {
    	ReduceStamina(-StaminaRate * DeltaTime * 2);
    }
    if(CurrentKickTimer < KickCooldown)
    {
    	CurrentKickTimer += DeltaTime;
    	if(InGameUI)
    	{
    		InGameUI->UpdateValues();
    	}
    }

	if (bQTEActive && TargetGoal)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		float BestDist = 50.f; // Max screen hover range
		FVector2D MousePos;
		PC->GetMousePosition(MousePos.X, MousePos.Y);

		FVector ClosestOffset;
		bool bFound = false;

		for (const FVector& Offset : TargetGoal->GoalKickOffsets)
		{
			FVector2D ScreenPos;
			if (UGameplayStatics::ProjectWorldToScreen(PC, Offset, ScreenPos))
			{
				float Distance = FVector2D::Distance(MousePos, ScreenPos);
				if (Distance < BestDist)
				{
					BestDist = Distance;
					ClosestOffset = Offset;
					bFound = true;
				}
			}
		}

		// If hovering, show indicator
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

			// Handle mouse click
			if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
			{
				SelectedTarget = ClosestOffset;
				PerformGoalKick();
				FinishGoalKick();
			}
		}
		else
		{
			// Remove if no longer hovering
			if (CurrentGoalTarget)
			{
				CurrentGoalTarget->RemoveFromParent();
				CurrentGoalTarget = nullptr;
			}
		}
	}

}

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

void ASpotsGameCharacter::Kick()
{
	if (CurrentKickTimer >= KickCooldown)
	{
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
					if (bPlayerKicks == false)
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
					}
				}
			}
		}
	}
	bPlayerKicks = false;


}

void ASpotsGameCharacter::DashKick()
{
    // Only allow dash kick if in wind ninja skin
    if (CurrentNinjaType != ENinjaType::Wind || bIsDashing || DashKickUsage < 1.0f)
    {
        return;
    }

	DashKickUsage -= 1.0f;

    // Check if there's a ball in front of the player
    FVector StartLocation = GetActorLocation();
    FVector EndLocation = StartLocation + GetActorForwardVector() * BallAttachDistance;
    
    TArray<FHitResult> Hits;
    FCollisionShape Sphere = FCollisionShape::MakeSphere(100.f); // Adjust sphere radius as needed
    bool bHit = GetWorld()->SweepMultiByChannel(
        Hits,
        StartLocation,
        EndLocation,
        FQuat::Identity,
        ECC_WorldDynamic,
        Sphere
    );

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

    // Attach ball if found
    if (NearbyBall)
    {
        // Disable ball physics temporarily
        NearbyBall->BallMesh->SetSimulatePhysics(false);
        
        // Attach to player (in front)
        FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, false);
        NearbyBall->AttachToComponent(GetMesh(), Rules, FName("hand_r")); // Or create a socket in front of character
        
        // Store reference to attached ball
        CurrentlyAttachedBall = NearbyBall;
    }

    // Start dash
    bIsDashing = true;
    
    // Calculate dash destination
    FVector DashDirection = GetActorForwardVector();
    FVector DashTarget = GetActorLocation() + DashDirection * DashDistance;

    // Perform dash (we'll use a timer for smooth movement)
    float DashTimeElapsed = 0.f;
    FVector DashStartLocation = GetActorLocation();
    
    GetWorld()->GetTimerManager().SetTimer(
        DashTimerHandle,
        [this, DashStartLocation, DashTarget, DashTimeElapsed]() mutable
        {
            DashTimeElapsed += GetWorld()->GetDeltaSeconds();
            float Alpha = FMath::Clamp(DashTimeElapsed / DashDuration, 0.f, 1.f);
            
            // Smooth interpolation (ease out)
            Alpha = FMath::Sin(Alpha * PI * 0.5f);
            
            FVector NewLocation = FMath::Lerp(DashStartLocation, DashTarget, Alpha);
            SetActorLocation(NewLocation, true); // Sweep to avoid clipping through walls
            
            if (Alpha >= 1.f)
            {
                // Dash complete
                bIsDashing = false;
                GetWorld()->GetTimerManager().ClearTimer(DashTimerHandle);
                
                // Release ball if attached
                if (CurrentlyAttachedBall)
                {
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
	
	if (DashSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, DashSound, GetActorLocation());
    }
}

void ASpotsGameCharacter::FireKick()
{
	bPlayerKicks = true;

	// Only allow fire kick if in fire ninja skin
	if (CurrentNinjaType != ENinjaType::Fire || FireKickUsage < 1.0f)
	{
		return;
	}

	if (FireKickSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireKickSound, GetActorLocation());
	}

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
				FireKickUsage -= 1.0f;
				// Apply fire ball effect
				Ball->SetFireBallState(true, 2.0f);

				// Apply powerful forward kick with slight upward angle
				FVector LaunchDirection = (GetActorForwardVector() * 0.5f);
				LaunchDirection.Normalize();
				Ball->BallMesh->AddImpulse(LaunchDirection * KickPower, NAME_None, true);
                
				Ball->LastTouch = this;
			}
		}
	}

	bPlayerKicks = false;

}

void ASpotsGameCharacter::BananaKickStart(bool bLeftKick)
{
	// Only allow banana kick if in banana ninja skin
	if (CurrentNinjaType != ENinjaType::Banana || BananaKickUsage < 1.0f)
	{
		return;
	}

	BananaKickUsage -= 1.0f;
	bIsChargingKick = true;
	this->bIsLeftKick = bLeftKick;
	CurrentKickCharge = 0;
	if (InGameUI)
	{
		InGameUI->UpdateValues();
	}
	bPlayerKicks = true;

}



void ASpotsGameCharacter::BananaKickEnd(bool bLeftKick)
{
	// No charging kick 
	// Only allow banana kick if in banana ninja skin
	if (CurrentNinjaType != ENinjaType::Banana || !bIsChargingKick)
	{
		return;
	}

	// Marked kick origin
	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
	// Detect collision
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

				// ***Banana Kick*** //
				// Impulse of forward, upward & side  
				FVector LaunchDirection = (GetActorForwardVector() * ForwardComponent) + (FVector::UpVector * UpwardComponent) + ((bLeftKick ? -GetActorRightVector() : GetActorRightVector()) * SideComponent);
				LaunchDirection.Normalize();
				FVector TotalImpulse = LaunchDirection * KickBananaPower * ChargeMultiplier;
				// Imaginary kick trajectory
				DrawDebugLine(GetWorld(), Ball->GetActorLocation(), Ball->GetActorLocation() + TotalImpulse.GetSafeNormal() * 500, FColor::Yellow, false, 2, 0, 2);
				Ball->BallMesh->AddImpulse(TotalImpulse, NAME_None, true);
			
				// ***Curve Shot*** //
				// Spin ball
				FVector SpinAxis = (FVector::UpVector * SpinUpwardRatio + GetActorForwardVector() * SpinForwardRatio) * (bLeftKick ? -1 : 1);
				SpinAxis.Normalize();
				float SpinStrength = CurveForce * SpinPowerMultiplier * ChargeRatio;

				// Add rotational force/ torque to spin ball 
				Ball->BallMesh->AddTorqueInRadians(SpinAxis * SpinStrength, NAME_None, true);

				Ball->LastTouch = this;

				if (BananaKickSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, BananaKickSound, GetActorLocation());
				}
			}
		}
	}

	// Reset charging
	bIsChargingKick = false;
	CurrentKickCharge = 0;

	if (InGameUI)
	{
		InGameUI->UpdateValues();
	}

	bPlayerKicks = false;

}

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

void ASpotsGameCharacter::SprintEnd()
{
	if (bIsSprinting)
	{
		GetCharacterMovement()->MaxWalkSpeed -= SprintAmount;
		bIsSprinting = false;
		GetWorld()->GetTimerManager().SetTimer(StaminaRegenHandle, this, &ASpotsGameCharacter::StartStaminaRegen, StaminaRefreshCooldown);
	}
}

void ASpotsGameCharacter::StartGoalKick()
{

	bPlayerKicks = true;

	if (bQTEActive) return;
	
	AGoal* ClosestGoal = nullptr;
	float MinDist = FLT_MAX;
	for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
	{
		AGoal* Goal = *It;
		float Dist = FVector::Dist(GetActorLocation(), Goal->GetActorLocation());
		if (Dist < MinDist)
		{
			MinDist = Dist;
			ClosestGoal = Goal;
		}
	}
	
	// Don't activate if no goal found
	if (!ClosestGoal || MinDist > 2500.f) return;
	
	// Only activate if player can see the goal
	FVector Forward = GetActorForwardVector();
	FVector ToGoal = (ClosestGoal->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	if (FVector::DotProduct(Forward, ToGoal) < 0.3f) return; // Not in front
	
	// Is there a ball in front?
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
	
	// Activate QTE
	TargetGoal = ClosestGoal;
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (PlayerController)
	{
		PlayerController->bShowMouseCursor=true;
	}
	bQTEActive = true;
	
	// Spawn indicator immediately (in Tick)
	if (CurrentGoalTarget)
	{
		CurrentGoalTarget->RemoveFromParent();
		CurrentGoalTarget = nullptr;
	}
	
	// Set short QTE duration (1.5s)
	GetWorldTimerManager().SetTimer(QTETimerHandle, this, &ASpotsGameCharacter::FinishGoalKick, 1.5f, false);
	
	// Apply slow-mo after widgets can appear
	FTimerHandle DelayHandle;
	GetWorld()->GetTimerManager().SetTimer(DelayHandle, [this]()
	{
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.2f);
	}, 0.05f, false); // Give widgets a tiny frame to load
	


}

void ASpotsGameCharacter::FinishGoalKick()
{
	bQTEActive = false;
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (PlayerController)
	{
		PlayerController->bShowMouseCursor=false;
	}	
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	if (CurrentGoalTarget)
	{
		CurrentGoalTarget->RemoveFromParent();
		CurrentGoalTarget = nullptr;
	}

	GetWorldTimerManager().ClearTimer(QTETimerHandle);
	bPlayerKicks = false;

}

FVector ASpotsGameCharacter::GetHoveredGoalTarget()
{
	if (!TargetGoal) return FVector::ZeroVector;

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	FVector2D MousePos;
	PC->GetMousePosition(MousePos.X, MousePos.Y);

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

void ASpotsGameCharacter::PerformGoalKick()
{
    if (!TargetGoal || SelectedTarget.IsZero())
    {
        UE_LOG(LogTemp, Warning, TEXT("No target selected for goal kick"));
        return;
    }

    // Find the ball to kick
    FVector Location = GetActorLocation() + GetActorForwardVector() * 200;
    TArray<FHitResult> Hits;
    FCollisionShape Sphere = FCollisionShape::MakeSphere(200);
    GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Sphere);

    // Show kick detection area
	DrawDebugBox(GetWorld(), Location, FVector(50.f, 100.f, 150.f), FQuat::Identity, FColor::White, false, 5.f, 0, 2.f);

    for (FHitResult Hit : Hits)
    {
        if (ABall* Ball = Cast<ABall>(Hit.GetActor()))
        {
            // Calculate projectile trajectory to hit the exact target position
            FVector StartPos = Ball->GetActorLocation();
            FVector TargetPos = SelectedTarget;
            
            // Calculate initial velocity needed to reach target
            FVector LaunchVelocity = CalculateProjectileVelocity(StartPos, TargetPos);
            
            // Show calculated trajectory
            // DrawDebugLine(GetWorld(), StartPos, TargetPos, FColor::Orange, false, 5.f, 0, 2.f);
        	DrawProjectileArc(StartPos, LaunchVelocity, 0.05f, 2.0f); 

            // Apply the calculated velocity
            Ball->BallMesh->SetPhysicsLinearVelocity(LaunchVelocity, false);
            Ball->LastTouch = this;

        	
            break;
        }
    }
}

void ASpotsGameCharacter::DrawProjectileArc(FVector StartPos, FVector Velocity, float TimeStep, float TotalTime)
{
	const FVector GravityVector = FVector(0, 0, GetWorld()->GetGravityZ());
    
	FVector PreviousPos = StartPos;
	for (float Time = TimeStep; Time <= TotalTime; Time += TimeStep)
	{
		FVector CurrentPos = StartPos + Velocity * Time + 0.5f * GravityVector * Time * Time;
		DrawDebugLine(GetWorld(), PreviousPos, CurrentPos, FColor::White, false, 5.f, 0, 1.5f);
		PreviousPos = CurrentPos;
	}
}

FVector ASpotsGameCharacter::CalculateProjectileVelocity(const FVector& StartPos, const FVector& TargetPos)
{
    // Physics constants
    const float Gravity = GetWorld()->GetGravityZ() * -1; // Get positive gravity value
    const float DesiredArcHeight = 300.f; // Height of the arc (adjust for desired trajectory)
    
    // Calculate horizontal and vertical distances
    FVector HorizontalDelta = TargetPos - StartPos;
    HorizontalDelta.Z = 0; // Remove vertical component for horizontal distance
    
    float Distance2D = HorizontalDelta.Size();
    float HeightDelta = TargetPos.Z - StartPos.Z;
    
    // Calculate initial velocity components
    float Time = FMath::Sqrt(2 * (DesiredArcHeight - HeightDelta) / Gravity) + 
                 FMath::Sqrt(2 * DesiredArcHeight / Gravity);
    
    float HorizontalSpeed = Distance2D / Time;
    float VerticalSpeed = FMath::Sqrt(2 * Gravity * DesiredArcHeight);
    
    // Create velocity vector
    FVector LaunchVelocity = HorizontalDelta.GetSafeNormal() * HorizontalSpeed;
    LaunchVelocity.Z = VerticalSpeed;
    
    return LaunchVelocity;
}

void ASpotsGameCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr && !bIsStunned)
	{
		// find out which way is forward
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	
		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void ASpotsGameCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}
