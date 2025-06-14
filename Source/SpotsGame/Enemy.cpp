// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemy.h"

#include "BrainComponent.h"
#include "EnemyBTController.h"
#include "EnemySpawner.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

///////////////////////////////////////////IN-BUILT FUNCTIONS///////////////////////////////////////////

/**
 * A Ninja enemy constructor.
 */
AEnemy::AEnemy()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// Enemy marker on mini map
	EnemyMarker = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("EnemyMarker"));
	EnemyMarker->SetupAttachment(RootComponent);
	EnemyMarker->SetRelativeLocation(FVector(0.f, 0.f, 200.f)); // Hover above ground
	EnemyMarker->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // Flat facing camera
	EnemyMarker->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
	EnemyMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EnemyMarker->SetCastShadow(false);

	FreezingAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("FreezingAudioComponent"));
	FreezingAudioComponent->SetupAttachment(RootComponent);
	FreezingAudioComponent->bAutoActivate = false;
}


/**
 * Called when the game starts or when spawned
 */
void AEnemy::BeginPlay()
{
	Super::BeginPlay();

	Player = Cast<ASpotsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	
	Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
	GetCharacterMovement()->bOrientRotationToMovement = true;

	AActor* Spawner = UGameplayStatics::GetActorOfClass(GetWorld(), AEnemySpawner::StaticClass());
	if (Spawner)
	{
		// Spawns enemy in the field
		SpawnerBounds = Cast<AEnemySpawner>(Spawner)->SpawnBounds;
	}

	// Create dynamic material instance
	if (GetMesh()->GetMaterial(0))
	{
		EnemyMaterialInstance1 = GetMesh()->CreateAndSetMaterialInstanceDynamic(0);
		// Initialize all parameters to 0
		EnemyMaterialInstance1->SetScalarParameterValue("Amount", 0.0f);
		EnemyMaterialInstance1->SetScalarParameterValue("Noise Intensity", 0.0f);
		EnemyMaterialInstance1->SetScalarParameterValue("Frozen Intensity", 0.0f);
	}

	if (GetMesh()->GetMaterial(1))
	{
		EnemyMaterialInstance2 = GetMesh()->CreateAndSetMaterialInstanceDynamic(1);
		// Initialize all parameters to 0
		EnemyMaterialInstance2->SetScalarParameterValue("Amount", 0.0f);
		EnemyMaterialInstance2->SetScalarParameterValue("Noise Intensity", 0.0f);
		EnemyMaterialInstance2->SetScalarParameterValue("Frozen Intensity", 0.0f);
	}

	if (FreezingSound)
	{
		FreezingAudioComponent->SetSound(FreezingSound);
	}
	
}

/**
 * Called every frame
 */
void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bIsFreezing)
	{
		UpdateFreezeEffect(DeltaTime);
	}

}

/**
 *  Called to bind functionality to input
 * @param PlayerInputComponent Player input component.
 */
void AEnemy::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}


///////////////////////////////////////////ENEMY ACTION FUNCTIONS///////////////////////////////////////////

/**
 * Ragdoll start performed by player.
 */
void AEnemy::Ragdoll()
{
	if (Cast<AEnemyBTController>(GetController()))
	{
		Cast<AEnemyBTController>(GetController())->BrainComponent->PauseLogic("Ragdolling!");
	}
	GetMesh()->SetCollisionProfileName("Ragdoll");
	GetMesh()->SetSimulatePhysics(true);
	GetCapsuleComponent()->SetCollisionProfileName("NoCollision");

	if (RagdollSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RagdollSound, GetActorLocation());
	}	
	GetWorld()->GetTimerManager().SetTimer(RagdollTimerHandle, this, &AEnemy::StopRagdoll, RagdollTime);
}

/**
 * Ragdoll end performed by player.
 */
void AEnemy::StopRagdoll()
{
	if (bIsFrozen || bIsFreezing) return; // Don't stop ragdoll if frozen

	if (SpawnerBounds)
	{
		if (!UKismetMathLibrary::IsPointInBox(GetMesh()->GetComponentLocation(), SpawnerBounds->GetComponentLocation(), SpawnerBounds->GetScaledBoxExtent()))
		{
			TArray<AActor*> FoundPlayers;
			UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASpotsGameCharacter::StaticClass(), FoundPlayers);
            
			// Only spawn ice pack if we found a Wind Ninja player
			for (AActor* Actor : FoundPlayers)
			{
				ASpotsGameCharacter* PlayerChar = Cast<ASpotsGameCharacter>(Actor);
				if (PlayerChar && PlayerChar->GetCurrentNinjaType() == ENinjaType::Wind)
				{
					if(IcePackClass)
					{
						FVector SpawnLocation = GetActorLocation() + FVector(0,0,50);
						GetWorld()->SpawnActor(IcePackClass, &SpawnLocation);
					}
				}
			}
			Destroy();
			return;
		}
	}
	GetMesh()->SetSimulatePhysics(false);
	GetMesh()->SetCollisionProfileName("CharacterMesh");
	GetCapsuleComponent()->SetWorldLocation(GetMesh()->GetSocketLocation("pelvis"));
	GetMesh()->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetIncludingScale);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-88), FRotator(0,-90,0));
	GetCapsuleComponent()->SetCollisionProfileName("Pawn");
	AddActorLocalOffset(FVector(0,0,50));

	if (Cast<AEnemyBTController>(GetController()))
	{
		Cast<AEnemyBTController>(GetController())->BrainComponent->ResumeLogic("Moving Again!");
	}

	GetCharacterMovement()->GravityScale = 1;
}

/**
 * Explode away by fire ball from Fire Ninja.
 * @param ExplosionOrigin Explosion origin point
 * @param ExplosionForce Explosion force by fire ball
 */
void AEnemy::ExplodeAway(FVector ExplosionOrigin, float ExplosionForce)
{
	// Explosion force and direction
	FVector ExplosionDirection = GetActorLocation() - ExplosionOrigin;
	ExplosionDirection.Normalize();
	ExplosionDirection.Z += 0.2; 
	ExplosionDirection.Normalize();

	// Disable AI temporarily
	if (auto AIController = Cast<AEnemyBTController>(GetController()))
	{
		AIController->BrainComponent->PauseLogic("Exploded!");
	}

	// Sound effect for fire ball explosion
	if (ExplodeSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplodeSound, GetActorLocation());
	}
	
	// Apply explosion effect
	LaunchCharacter(ExplosionDirection * ExplosionForce, true, true);
	GetWorld()->GetTimerManager().SetTimer(RagdollTimerHandle, this, &AEnemy::RecoverFromExplosion, ExplosionDuration, false);
}

/**
 * Enemy recovered from explosion by fire ball.
 */
void AEnemy::RecoverFromExplosion()
{
	if (bIsFrozen || bIsFreezing) return; // Don't recover if frozen

	// Re-enable AI
	if (auto AIController = Cast<AEnemyBTController>(GetController()))
	{
		AIController->BrainComponent->ResumeLogic("Recovered from explosion!");
	}
}

/**
 * When enemy dead, player gains experience points.
 * @param EndPlayReason End play reason.
 */
void AEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if(IcePackClass)
	{
		FVector SpawnLocation = GetActorLocation() + FVector(0,0,50);
		GetWorld()->SpawnActor(IcePackClass, &SpawnLocation);
	}
	
	if (Player)
	{
		Player->AddEXP(EXPAmount);
	}
}

void AEnemy::UpdateFreezeEffect(float DeltaTime)
{
	if (bIsFrozen) return;
    
	CurrentFreezeProgress = FMath::Clamp(CurrentFreezeProgress + (DeltaTime / FreezeDuration), 0.0f, 1.0f);
    
	if (EnemyMaterialInstance1 && EnemyMaterialInstance2)
	{
		// Gradually increase all parameters
		float CurrentAmount = FMath::Lerp(0.0f, TargetAmount, CurrentFreezeProgress);
		EnemyMaterialInstance1->SetScalarParameterValue("Amount", CurrentAmount);
		EnemyMaterialInstance1->SetScalarParameterValue("Noise Intensity", TargetNoiseIntensity);
		EnemyMaterialInstance1->SetScalarParameterValue("Frozen Intensity", TargetFrozenIntensity);

		EnemyMaterialInstance2->SetScalarParameterValue("Amount", CurrentAmount);
		EnemyMaterialInstance2->SetScalarParameterValue("Noise Intensity", TargetNoiseIntensity);
		EnemyMaterialInstance2->SetScalarParameterValue("Frozen Intensity", TargetFrozenIntensity);
	}

	// Start/continue freezing sound
	if (CurrentFreezeProgress > 0.0f && !bIsFrozen)
	{
		if (FreezingAudioComponent && !FreezingAudioComponent->IsPlaying())
		{
			FreezingAudioComponent->Play();
		}
        
		// Optionally adjust volume/pitch based on freeze progress
		FreezingAudioComponent->SetVolumeMultiplier(FMath::Lerp(0.5f, 1.0f, CurrentFreezeProgress));
		FreezingAudioComponent->SetPitchMultiplier(FMath::Lerp(0.8f, 1.2f, CurrentFreezeProgress));
	}

	// When fully frozen
	if (CurrentFreezeProgress >= 1.0f)
	{
		bIsFrozen = true;

		// Stop freezing sound
		if (FreezingAudioComponent && FreezingAudioComponent->IsPlaying())
		{
			FreezingAudioComponent->Stop();
		}


	}
}

// Modified Freeze function
void AEnemy::Freeze()
{
	if (bIsFrozen) return;

	// Permanently stop the enemy
	if (auto AIController = Cast<AEnemyBTController>(GetController()))
	{
		AIController->BrainComponent->StopLogic("Frozen Forever!");
	}
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetSimulatePhysics(false);

	bIsFreezing = true;
	// Start the freezing process
	CurrentFreezeProgress = 0.0f;
    
	// Immediately set noise and frozen intensity
	if (EnemyMaterialInstance1 && EnemyMaterialInstance2)
	{
		EnemyMaterialInstance1->SetScalarParameterValue("Noise Intensity", TargetNoiseIntensity);
		EnemyMaterialInstance1->SetScalarParameterValue("Frozen Intensity", TargetFrozenIntensity);

		EnemyMaterialInstance2->SetScalarParameterValue("Noise Intensity", TargetNoiseIntensity);
		EnemyMaterialInstance2->SetScalarParameterValue("Frozen Intensity", TargetFrozenIntensity);
	}

	// Start freezing sound if not already playing
	if (FreezingAudioComponent && FreezingSound && !FreezingAudioComponent->IsPlaying())
	{
		FreezingAudioComponent->Play();
	}
	

}

void AEnemy::LightningShock()
{
	// Immediately kill the enemy
	if (Player)
	{
		Player->AddEXP(EXPAmount);
	}
	
	Destroy();
}


