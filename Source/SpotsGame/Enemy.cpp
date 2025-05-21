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
}

/**
 * Called every frame
 */
void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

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
	if (SpawnerBounds)
	{
		if (!UKismetMathLibrary::IsPointInBox(GetMesh()->GetComponentLocation(), SpawnerBounds->GetComponentLocation(), SpawnerBounds->GetScaledBoxExtent()))
		{
			if(IcePackClass)
			{
				FVector SpawnLocation = GetActorLocation() + FVector(0,0,50);
				GetWorld()->SpawnActor(IcePackClass, &SpawnLocation);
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
	//Increase this is enemy sticking in the ground on un-ragdoll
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

