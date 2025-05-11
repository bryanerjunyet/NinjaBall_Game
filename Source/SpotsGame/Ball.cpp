// Fill out your copyright notice in the Description page of Project Settings.


#include "Ball.h"
#include "Enemy.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ABall::ABall()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball Mesh"));
    RootComponent = BallMesh;

	BallMarker = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("BallMarker"));
	BallMarker->SetupAttachment(RootComponent);
	BallMarker->SetRelativeLocation(FVector(0.f, 0.f, 200.f)); // Hover above ground
	BallMarker->SetRelativeRotation(FRotator(90.f, 0.f, 0.f)); // Flat facing camera
	BallMarker->SetRelativeScale3D(FVector(1.f, 1.f, 1.f));
	BallMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BallMarker->SetCastShadow(false);

}

void ABall::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && OtherActor != this)
	{
		ACharacter* HitChar = Cast<ACharacter>(OtherActor);
		if (HitChar)
		{
			LastTouch = HitChar;
		}
		
	}
	
}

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

void ABall::SetFireBallState(bool bEnabled, float Duration)
{
	bIsFireBall = bEnabled;
    
	if (BallMesh)
	{
		if (bEnabled)
		{
			// Set fire ball properties
			BallMesh->SetMaterial(0, FireBallMaterial);
			BallMesh->SetRelativeScale3D(OriginalBallScale * FireBallSizeMultiplier);
            
			// Change collision to overlap with pawns
			BallMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
            
			// Set timer to revert
			GetWorld()->GetTimerManager().SetTimer(
				FireBallTimerHandle, 
				this, 
				&ABall::ResetBallMaterial, 
				Duration, 
				false
			);
		}
		else
		{
			// Revert to normal ball
			ResetBallMaterial();
		}
	}
}

// Called when the game starts or when spawned
void ABall::BeginPlay()
{
	Super::BeginPlay();
	BallMesh->SetSimulatePhysics(true);
	BallMesh->OnComponentHit.AddDynamic(this, &ABall::OnHit);
	BallMesh->OnComponentBeginOverlap.AddDynamic(this, &ABall::OnOverlapBegin);


	OriginalBallMaterial = BallMesh->GetMaterial(0);
	OriginalBallScale = BallMesh->GetRelativeScale3D();
	
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
	for (int i = 0; i < Enemies.Num(); i++)
	{
		Cast<AEnemy>(Enemies[i])->Ball = this;
	}
}

void ABall::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, 
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bIsFireBall && OtherActor && OtherActor != this)
	{
		AEnemy* HitEnemy = Cast<AEnemy>(OtherActor);
		if (HitEnemy)
		{
			HitEnemy->ExplodeAway(GetActorLocation(), FireBallPassThroughForce);
		}
	}
}

// Called every frame
void ABall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

