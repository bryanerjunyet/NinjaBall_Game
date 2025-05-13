// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemy.h"

#include "BrainComponent.h"
#include "EnemyBTController.h"
#include "EnemySpawner.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

// Sets default values
AEnemy::AEnemy()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	EnemyMarker = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("EnemyMarker"));
	EnemyMarker->SetupAttachment(RootComponent);
	EnemyMarker->SetRelativeLocation(FVector(0.f, 0.f, 200.f)); // Hover above ground
	EnemyMarker->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // Flat facing camera
	EnemyMarker->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
	EnemyMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EnemyMarker->SetCastShadow(false);
}

void AEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	if (Player)
	{
		Player->AddEXP(EXPAmount);
	}
}

void AEnemy::Ragdoll()
{
	// Check if the player character exists and is performing a kick
	// APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	// if (PC)
	// {
	// 	ASpotsGameCharacter* PlayerCharacter = Cast<ASpotsGameCharacter>(PC->GetPawn());
	// 	if (PlayerCharacter && (PlayerCharacter->bPlayerKicks))
	// 	{
	// 		// Player performing some kick don't ragdoll
	// 		return;
	// 	}
	// }
	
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

void AEnemy::StopRagdoll()
{
	if (SpawnerBounds)
	{
		if (!UKismetMathLibrary::IsPointInBox(GetMesh()->GetComponentLocation(), SpawnerBounds->GetComponentLocation(), SpawnerBounds->GetScaledBoxExtent()))
		{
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

void AEnemy::ExplodeAway(FVector ExplosionOrigin, float ExplosionForce)
{
	// Calculate explosion direction
	FVector ExplosionDirection = GetActorLocation() - ExplosionOrigin;
	ExplosionDirection.Normalize();
    
	// Add some upward force
	ExplosionDirection.Z += 0.2f; // Adjust this value for more/less upward push
	ExplosionDirection.Normalize();

	// Disable AI temporarily
	if (auto AIController = Cast<AEnemyBTController>(GetController()))
	{
		AIController->BrainComponent->PauseLogic("Exploded!");
	}

	if (ExplodeSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplodeSound, GetActorLocation());
	}
	// Launch the character
	LaunchCharacter(ExplosionDirection * ExplosionForce, true, true);

	// Apply effect
	GetWorld()->GetTimerManager().SetTimer(
		RagdollTimerHandle, 
		this, 
		&AEnemy::RecoverFromExplosion, 
		ExplosionDuration, 
		false
	);
}

void AEnemy::RecoverFromExplosion()
{
	// Re-enable AI
	if (auto AIController = Cast<AEnemyBTController>(GetController()))
	{
		AIController->BrainComponent->ResumeLogic("Recovered from explosion!");
	}
}

// Called when the game starts or when spawned
void AEnemy::BeginPlay()
{
	Super::BeginPlay();

	Player = Cast<ASpotsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	
	Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
	GetCharacterMovement()->bOrientRotationToMovement = true;

	AActor* Spawner = UGameplayStatics::GetActorOfClass(GetWorld(), AEnemySpawner::StaticClass());
	if (Spawner)
	{
		SpawnerBounds = Cast<AEnemySpawner>(Spawner)->SpawnBounds;
	}
}

// Called every frame
void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	//
	// if(Ball)
	// {
	// 	FVector TowardsBall = Ball->GetActorLocation() - GetActorLocation();
	// 	AddMovementInput(TowardsBall);
	// }
}

// Called to bind functionality to input
void AEnemy::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

