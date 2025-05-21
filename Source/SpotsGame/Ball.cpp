// Fill out your copyright notice in the Description page of Project Settings.


#include "Ball.h"
#include "Enemy.h"
#include "Kismet/GameplayStatics.h"


///////////////////////////////////////////IN-BUILT FUNCTIONS///////////////////////////////////////////

/**
 * A football constructor.
 */
ABall::ABall()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball Mesh"));
    RootComponent = BallMesh;

	// Football marker on mini map
	BallMarker = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("BallMarker"));
	BallMarker->SetupAttachment(RootComponent);
	BallMarker->SetRelativeLocation(FVector(0.f, 0.f, 200.f)); // Hover above ground
	BallMarker->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // Flat facing camera
	BallMarker->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
	BallMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BallMarker->SetCastShadow(false);

}

/**
 * Called when the game starts or when spawned
 */
void ABall::BeginPlay()
{
	Super::BeginPlay();
	BallMesh->SetSimulatePhysics(true);
	BallMesh->OnComponentHit.AddDynamic(this, &ABall::OnHit);
	BallMesh->OnComponentBeginOverlap.AddDynamic(this, &ABall::OnBeginOverlap);
	
	OriginalBallMaterial = BallMesh->GetMaterial(0);
	OriginalBallScale = BallMesh->GetRelativeScale3D();
	
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
	for (int i = 0; i < Enemies.Num(); i++)
	{
		Cast<AEnemy>(Enemies[i])->Ball = this;
	}

	if(DynamicSpotlightClass)
	{
		FVector SpawnLocation = GetActorLocation();
		Spotlight = Cast<ADynamicSpotlight>(GetWorld()->SpawnActor(DynamicSpotlightClass, &SpawnLocation));
		Spotlight->TargetActor = this;
	}
}

/**
 * Called every frame
 */
void ABall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}


///////////////////////////////////////////BALL BASIC FUNCTIONS///////////////////////////////////////////

/**
 * When ball on hit.
 * @param HitComp Hit comp
 * @param OtherActor Other actor
 * @param OtherComp Other comp
 * @param NormalImpulse Normal impulse
 * @param Hit Hit
 */
void ABall::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && OtherActor != this)
	{
		ACharacter* HitChar = Cast<ACharacter>(OtherActor);
		if (HitChar)
		{
			// Character hit on ball
			LastTouch = HitChar;
		}
	}
}


///////////////////////////////////////////FIRE BALL FUNCTION (BY FIRE NINJA)///////////////////////////////////////////

/**
 * This functions implements the action of explode away for any enemy that touches the fire ball.
 * @param OverlappedComp Overlapped comp
 * @param OtherActor Other actor involved
 * @param OtherComp Other comp
 * @param OtherBodyIndex Other body index
 * @param bFromSweep Sweep
 * @param SweepResult Result
 */
void ABall::OnBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bIsFireBall && OtherActor && OtherActor != this)
	{
		AEnemy* HitEnemy = Cast<AEnemy>(OtherActor);
		if (HitEnemy)
		{
			HitEnemy->ExplodeAway(GetActorLocation(), FireBallExplosionForce);
		}
	}
}

/**
 * This function setups custom material, scale and collision of the fire ball
 * @param bEnabled Fireball activation
 * @param Duration Lasting duration
 */
void ABall::SetFireBall(bool bEnabled, float Duration)
{
	bIsFireBall = bEnabled;
    
	if (BallMesh)
	{
		if (bEnabled)
		{
			// Setup fire ball properties
			BallMesh->SetMaterial(0, FireBallMaterial);
			BallMesh->SetRelativeScale3D(OriginalBallScale * FireBallSizeMultiplier);
            
			// Fire ball penetration through actors
			BallMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
            
			// Reset back everything
			GetWorld()->GetTimerManager().SetTimer(FireBallTimerHandle, this, &ABall::ResetBallMaterial, Duration, false);
		}
		else
		{
			// Reset back normal ball
			ResetBallMaterial();
		}
	}
}

/**
 * This function resets the fire ball back to normal ball after effect.
 */
void ABall::ResetBallMaterial()
{
	if (BallMesh && OriginalBallMaterial)
	{
		BallMesh->SetMaterial(0, OriginalBallMaterial);
		BallMesh->SetRelativeScale3D(OriginalBallScale);
		BallMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		bIsFireBall = false;

	}
}






