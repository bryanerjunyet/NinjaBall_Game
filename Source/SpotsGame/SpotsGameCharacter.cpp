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

		EnhancedInputComponent->BindAction(GoalKickAction, ETriggerEvent::Started, this, &ASpotsGameCharacter::StartGoalKick);



	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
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

void ASpotsGameCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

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
		DrawDebugBox(GetWorld(), Location, Cube.GetExtent(), FColor::Blue);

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

void ASpotsGameCharacter::BananaKickStart(bool bLeftKick)
{
	bIsChargingKick = true;
	this->bIsLeftKick = bLeftKick;
	CurrentKickCharge = 0;
	if (InGameUI)
	{
		InGameUI->UpdateValues();
	}
}



void ASpotsGameCharacter::BananaKickEnd(bool bLeftKick)
{
	// No charging kick 
	if (!bIsChargingKick)
		return;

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
				DrawDebugLine(GetWorld(), Ball->GetActorLocation(), Ball->GetActorLocation() + TotalImpulse.GetSafeNormal() * 500, FColor::Blue, false, 2, 0, 2);
				Ball->BallMesh->AddImpulse(TotalImpulse, NAME_None, true);
			
				// ***Curve Shot*** //
				// Spin ball
				FVector SpinAxis = (FVector::UpVector * SpinUpwardRatio + GetActorForwardVector() * SpinForwardRatio) * (bLeftKick ? -1 : 1);
				SpinAxis.Normalize();
				float SpinStrength = CurveForce * SpinPowerMultiplier * ChargeRatio;

				// Add rotational force/ torque to spin ball 
				Ball->BallMesh->AddTorqueInRadians(SpinAxis * SpinStrength, NAME_None, true);

				Ball->LastTouch = this;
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
    // if (bQTEActive) 
    // {
    //     UE_LOG(LogTemp, Warning, TEXT("QTE already active"));
    //     return;
    // }
    //
    // // Find closest goal
    // AGoal* ClosestGoal = nullptr;
    // float MinDist = FLT_MAX;
    // for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
    // {
    //     float Dist = FVector::Dist(GetActorLocation(), (*It)->GetActorLocation());
    //     if (Dist < MinDist)
    //     {
    //         MinDist = Dist;
    //         ClosestGoal = *It;
    //     }
    // }
    //
    // // Debug: Show all goals in world
    // for (TActorIterator<AGoal> It(GetWorld()); It; ++It)
    // {
    //     DrawDebugSphere(GetWorld(), (*It)->GetActorLocation(), 100.f, 12, FColor::Silver, false, 5.f);
    // }
    //
    // // Check distance
    // if (!ClosestGoal || MinDist > 2500.f) 
    // {
    //     UE_LOG(LogTemp, Warning, TEXT("No goal nearby (Distance: %.0f)"), MinDist);
    //     DrawDebugSphere(GetWorld(), GetActorLocation(), 2500.f, 32, FColor::Red, false, 5.f);
    //     return;
    // }
    //
    // // Debug: Show distance to goal
    // DrawDebugLine(GetWorld(), GetActorLocation(), ClosestGoal->GetActorLocation(), 
    //     FColor::Yellow, false, 5.f, 0, 2.f);
    //
    // // Check facing
    // FVector ToGoal = (ClosestGoal->GetActorLocation() - GetActorLocation()).GetSafeNormal();
    // float DotToGoal = FVector::DotProduct(GetActorForwardVector(), ToGoal);
    // if (DotToGoal < 0.3f)
    // {
    //     UE_LOG(LogTemp, Warning, TEXT("Not facing goal (Dot: %.2f)"), DotToGoal);
    //     DrawDebugDirectionalArrow(GetWorld(), GetActorLocation(), 
    //         GetActorLocation() + GetActorForwardVector() * 500.f, 
    //         100.f, FColor::Red, false, 5.f, 0, 2.f);
    //     DrawDebugDirectionalArrow(GetWorld(), GetActorLocation(), 
    //         GetActorLocation() + ToGoal * 500.f, 
    //         100.f, FColor::Blue, false, 5.f, 0, 2.f);
    //     return;
    // }
    //
    // // Find nearest ball
    // ABall* NearestBall = nullptr;
    // float BallDist = FLT_MAX;
    // TArray<FHitResult> Hits;
    // FCollisionShape Sphere = FCollisionShape::MakeSphere(300);
    // GetWorld()->SweepMultiByChannel(Hits, GetActorLocation(), GetActorLocation(), 
    //     GetActorQuat(), ECC_WorldDynamic, Sphere);
    //
    // // Debug: Show ball detection sphere
    // DrawDebugSphere(GetWorld(), GetActorLocation(), 300.f, 16, FColor::Green, false, 5.f);
    //
    // for (const FHitResult& Hit : Hits)
    // {
    //     if (ABall* Ball = Cast<ABall>(Hit.GetActor()))
    //     {
    //         float Dist = FVector::Dist(GetActorLocation(), Ball->GetActorLocation());
    //         if (Dist < BallDist)
    //         {
    //             BallDist = Dist;
    //             NearestBall = Ball;
    //         }
    //     }
    // }
    //
    // if (!NearestBall)
    // {
    //     UE_LOG(LogTemp, Warning, TEXT("No ball nearby"));
    //     return;
    // }
    //
    // // Debug: Show ball position
    // DrawDebugSphere(GetWorld(), NearestBall->GetActorLocation(), 50.f, 12, FColor::Cyan, false, 5.f);
    //
    // // Check if ball is in front
    // FVector ToBall = (NearestBall->GetActorLocation() - GetActorLocation()).GetSafeNormal();
    // float DotToBall = FVector::DotProduct(GetActorForwardVector(), ToBall);
    // if (DotToBall < 0.2f)
    // {
    //     UE_LOG(LogTemp, Warning, TEXT("Ball not in front (Dot: %.2f)"), DotToBall);
    //     DrawDebugDirectionalArrow(GetWorld(), GetActorLocation(), 
    //         GetActorLocation() + GetActorForwardVector() * 300.f, 
    //         100.f, FColor::Red, false, 5.f, 0, 2.f);
    //     DrawDebugDirectionalArrow(GetWorld(), GetActorLocation(), 
    //         GetActorLocation() + ToBall * 300.f, 
    //         100.f, FColor::Orange, false, 5.f, 0, 2.f);
    //     return;
    // }
    //
    // // All checks passed - activate QTE
    // TargetGoal = ClosestGoal;
    // bQTEActive = true;
    //
    // // SUCCESS DEBUG VISUALS
    // // 1. Big green sphere at player location
    // DrawDebugSphere(GetWorld(), GetActorLocation(), 100.f, 16, FColor::Green, false, 5.f);
    //
    // // 2. Line to goal
    // DrawDebugLine(GetWorld(), GetActorLocation(), TargetGoal->GetActorLocation(), 
    //     FColor::Green, false, 5.f, 0, 5.f);
    //
    // // 3. Line to ball
    // DrawDebugLine(GetWorld(), GetActorLocation(), NearestBall->GetActorLocation(), 
    //     FColor::Emerald, false, 5.f, 0, 5.f);
    //
    // // 4. Forward vector
    // DrawDebugDirectionalArrow(GetWorld(), GetActorLocation(), 
    //     GetActorLocation() + GetActorForwardVector() * 500.f, 
    //     100.f, FColor::Green, false, 5.f, 0, 5.f);
    //
    // // 5. Message on screen
    // GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, 
    //     TEXT("GOAL KICK QTE ACTIVATED!"));
    //
    // if (CurrentGoalTarget)
    // {
    //     CurrentGoalTarget->RemoveFromParent();
    //     CurrentGoalTarget = nullptr;
    // }
    //
    // GetWorldTimerManager().SetTimer(QTETimerHandle, this, &ASpotsGameCharacter::FinishGoalKick, 1.5f, false);
    //
    // // Delay slow-mo slightly to allow UI to update
    // FTimerHandle DelayHandle;
    // GetWorld()->GetTimerManager().SetTimer(DelayHandle, [this]()
    // {
    //     UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.2f);
    //     
    //     // Additional success debug when slow-mo starts
    //     if (TargetGoal)
    //     {
    //         // Show all target positions
    //         for (const FVector& Offset : TargetGoal->GoalKickOffsets)
    //         {
    //             DrawDebugSphere(GetWorld(), Offset, 20.f, 12, FColor::Magenta, false, 5.f);
    //         }
    //     }
    // }, 0.05f, false);
	   //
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
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

	if (CurrentGoalTarget)
	{
		CurrentGoalTarget->RemoveFromParent();
		CurrentGoalTarget = nullptr;
	}

	GetWorldTimerManager().ClearTimer(QTETimerHandle);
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
	DrawDebugBox(GetWorld(), Location, FVector(50.f, 100.f, 200.f), FQuat::Identity, FColor::Red, false, 5.f, 0, 2.f);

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
		DrawDebugLine(GetWorld(), PreviousPos, CurrentPos, FColor::Orange, false, 5.f, 0, 1.5f);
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
