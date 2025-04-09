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
#include "PhysicsEngine/PhysicsConstraintComponent.h" 

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// ASpotsGameCharacter

ASpotsGameCharacter::ASpotsGameCharacter()
{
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


	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ASpotsGameCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsChargingKick)
	{
		CurrentKickChargeTime += DeltaTime;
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
	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
	TArray<FHitResult> Hits;
	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);
	DrawDebugBox(GetWorld(), Location, Cube.GetExtent(), FColor::Blue);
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
			}
			AEnemy* Enemy = Cast<AEnemy>(Hit.GetActor());
			if (Enemy)
			{
				Enemy->Ragdoll();
				FVector LaunchDirection = Enemy->GetActorLocation() - GetActorLocation();
				LaunchDirection.Normalize();
				LaunchDirection *= 3;
				LaunchDirection += FVector::UpVector;
				Enemy->GetMesh()->AddImpulse(LaunchDirection*KickPower);
			}
		}
	}
}

void ASpotsGameCharacter::BananaKickStart(bool bLeftKick)
{
	bIsChargingKick = true;
	this->bIsLeftKick = bLeftKick;
	CurrentKickChargeTime = 0.0f;

	// // Set up a timer to increment charge time every frame
	// GetWorld()->GetTimerManager().SetTimer(
	// 	BananaKickChargeTimerHandle,
	// 	[this]() 
	// 	{
	// 		CurrentKickChargeTime += GetWorld()->GetDeltaSeconds();
	// 	},
	// 	0.016f, // Roughly 60fps update rate
	// 	true // Loop until cleared
	// );
}



void ASpotsGameCharacter::BananaKickEnd(bool bLeftKick)
{
	if (!bIsChargingKick) return;

	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
	TArray<FHitResult> Hits;
	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);

	for (FHitResult Hit : Hits)
	{
		if (ABall* Ball = Cast<ABall>(Hit.GetActor()))
		{
			// 1. Calculate charge-based multiplier
			float ChargeRatio = FMath::Clamp(CurrentKickChargeTime / MaxKickChargeTime, 0.0f, 1.0f);
			float PowerMultiplier = 1.0f + (MaxKickPowerMultiplier - 1.0f) * ChargeRatio;

			// 2. Forward + upward + side impulse (NEW)
			FVector LaunchDir = GetActorForwardVector() * 0.7f  // Forward component
							  + FVector::UpVector * 0.5f        // Upward component
							  + (bLeftKick ? -GetActorRightVector() : GetActorRightVector()) * 0.2f; // Side component
			LaunchDir.Normalize();

			Ball->BallMesh->AddImpulse(LaunchDir * KickSpecialPower * PowerMultiplier, NAME_None, true);

			// 3. Apply spin (torque) to curve the shot
			// Torque Axis now uses Forward vector for more visible curve
			FVector SpinAxis = (FVector::UpVector * 0.7f + GetActorForwardVector() * 0.3f) * (bLeftKick ? -1.0f : 1.0f);
			SpinAxis.Normalize();
            
			float SpinStrength = MaxCurveForce * ChargeRatio * 6.0f; // Increased multiplier for more curve

			Ball->BallMesh->AddTorqueInRadians(SpinAxis * SpinStrength, NAME_None, true);
		}
	}

	// Reset charging
	bIsChargingKick = false;
	CurrentKickChargeTime = 0.0f;
}

// void ASpotsGameCharacter::BananaKickEnd(bool bLeftKick)
// {
// 	if (!bIsChargingKick) return;
//
// 	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
// 	TArray<FHitResult> Hits;
// 	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
// 	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);
//
// 	for (FHitResult Hit : Hits)
// 	{
// 		if (ABall* Ball = Cast<ABall>(Hit.GetActor()))
// 		{
// 			// 1. Calculate charge-based multiplier
// 			float ChargeRatio = FMath::Clamp(CurrentKickChargeTime / MaxKickChargeTime, 0.0f, 1.0f);
// 			float PowerMultiplier = 1.0f + (MaxKickPowerMultiplier - 1.0f) * ChargeRatio;
//
// 			// 2. Forward + upward impulse
// 			FVector LaunchDir = GetActorForwardVector() * 0.8f + FVector::UpVector * 0.6f;
// 			LaunchDir.Normalize();
//
// 			Ball->BallMesh->AddImpulse(LaunchDir * KickSpecialPower * PowerMultiplier, NAME_None, true);
//
// 			// 3. Apply spin (torque) to curve the shot
// 			// Torque Axis = Z axis for spin, but direction flipped for left/right
// 			FVector SpinAxis = FVector::UpVector * (bLeftKick ? -1.0f : 1.0f);
// 			float SpinStrength = MaxCurveForce * ChargeRatio;
//
// 			Ball->BallMesh->AddTorqueInRadians(SpinAxis * SpinStrength, NAME_None, true);
// 		}
// 	}
//
// 	// Reset charging
// 	bIsChargingKick = false;
// 	CurrentKickChargeTime = 0.0f;
// }



// void ASpotsGameCharacter::BananaKickEnd(bool bLeftKick)
// {
// 	// GetWorld()->GetTimerManager().ClearTimer(BananaKickChargeTimerHandle);
// 	
// 	if (!bIsChargingKick) return;
//
// 	FVector Location = GetActorLocation() + GetActorForwardVector() * KickOffset;
// 	TArray<FHitResult> Hits;
// 	FCollisionShape Cube = FCollisionShape::MakeBox(FVector(KickOffset));
// 	GetWorld()->SweepMultiByChannel(Hits, Location, Location, GetActorQuat(), ECC_WorldDynamic, Cube);
//
// 	for (FHitResult Hit : Hits)
// 	{
// 		if (ABall* Ball = Cast<ABall>(Hit.GetActor()))
// 		{
// 			// Calculate charge multiplier (1.0 to MaxKickPowerMultiplier)
// 			float ChargeMultiplier = FMath::Clamp(CurrentKickChargeTime / MaxKickChargeTime, 0.0f, 1.0f) * MaxKickPowerMultiplier;
//             
// 			// Base kick direction
// 			FVector LaunchDirection = Ball->BallMesh->GetComponentLocation() - GetActorLocation();
// 			LaunchDirection.Normalize();
// 			LaunchDirection *= 3;
// 			LaunchDirection += FVector::UpVector;
//
// 			// Apply curved force (left/right)
// 			FVector CurveDirection = GetActorRightVector() * (bLeftKick ? -1 : 1);
// 			float CurveForce = MaxCurveForce * ChargeMultiplier;
//
// 			// Combine forces
// 			Ball->BallMesh->AddImpulse(LaunchDirection * KickPower * ChargeMultiplier);
// 			Ball->BallMesh->AddTorqueInRadians(CurveDirection * CurveForce, NAME_None, true);
//
// 		}
// 	}
//
// 	bIsChargingKick = false;
// }

void ASpotsGameCharacter::SprintStart()
{
	GetCharacterMovement()->MaxWalkSpeed += SprintAmount;
}

void ASpotsGameCharacter::SprintEnd()
{
	GetCharacterMovement()->MaxWalkSpeed -= SprintAmount;
}

void ASpotsGameCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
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
