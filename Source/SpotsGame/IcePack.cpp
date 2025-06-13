// Fill out your copyright notice in the Description page of Project Settings.


#include "IcePack.h"

#include "Enemy.h"
#include "SpotsGameCharacter.h"
#include "Kismet/GameplayStatics.h"


// Sets default values
AIcePack::AIcePack()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = Mesh;
    PointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Point Light"));
    PointLight->SetupAttachment(RootComponent);


}

void AIcePack::OnMeshOverlap(UPrimitiveComponent* OverlapComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int BodyIndex, bool bSweep, const FHitResult& Hit)
{
	ASpotsGameCharacter* PlayerChar = Cast<ASpotsGameCharacter>(OtherActor);
	if (PlayerChar && PlayerChar->GetCurrentNinjaType() == ENinjaType::Wind)
	{
		FreezeNearbyEnemies();

		TArray<AActor*> IceActors;
		UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Ice"), IceActors);
		for (AActor* Actor : IceActors)
		{
			if(FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) > 500)
			{
				continue;
			}
			TArray<UStaticMeshComponent*> MeshComponents;
			Actor->GetComponents<UStaticMeshComponent>(MeshComponents);
			for(UStaticMeshComponent* MeshComp : MeshComponents)
			{
				int32 NumMaterials = MeshComp->GetNumMaterials();
				for(int i = 0; i < NumMaterials; i++)
				{
					UMaterialInterface* MatInterface = MeshComp->GetMaterial(i);
					UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(MatInterface);
					if (!DynMat)
					{
						DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(i);
					}
					if (DynMat)
					{
						DynMat->SetScalarParameterValue(FName("Frost"), 1.0f);
		 			}
				 }
			}
		 }
		Destroy();
	}
}

void AIcePack::FreezeNearbyEnemies()
{
	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
    
	for (AActor* Actor : Enemies)
	{
		if (FVector::Dist(Actor->GetActorLocation(), GetActorLocation()) <= 500)
		{
			AEnemy* Enemy = Cast<AEnemy>(Actor);
			if (Enemy)
			{
				Enemy->Freeze();
			}
		}
	}
}

// Called when the game starts or when spawned
void AIcePack::BeginPlay()
{
	Super::BeginPlay();

	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASpotsGameCharacter::StaticClass(), FoundPlayers);
            
	// Only spawn ice pack if we found a Wind Ninja player
	for (AActor* Actor : FoundPlayers)
	{
		ASpotsGameCharacter* PlayerChar = Cast<ASpotsGameCharacter>(Actor);
		if (PlayerChar && PlayerChar->GetCurrentNinjaType() == ENinjaType::Wind)
		{
			Mesh->SetCollisionProfileName("OverlapAll");
			CurrentLifeTime = MaxLifeTime;
			TargetOffset += GetActorLocation();
			InitialPosition = GetActorLocation();
			PointLight->SetIntensity(StartingIntensity);
			Mesh->OnComponentBeginOverlap.AddDynamic(this, &AIcePack::OnMeshOverlap);

			if(IceMaterialClass)
			{
				IceMaterialInstance = UMaterialInstanceDynamic::Create(IceMaterialClass, this);
				Mesh->SetMaterial(0, IceMaterialInstance);
				FLinearColor PickupColour;
				TArray<FMaterialParameterInfo> MaterialParameters;
				TArray<FGuid> ParameterIDs;
				IceMaterialInstance->GetAllVectorParameterInfo(MaterialParameters,ParameterIDs);
				IceMaterialInstance->GetVectorParameterValue(MaterialParameters[0], PickupColour);
				PointLight->SetLightColor(PickupColour);
			}
		}
	}
	
}

// Called every frame
void AIcePack::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if(Mesh->IsVisible())
	{
		CurrentLifeTime -= DeltaTime;
		AddActorLocalRotation(FRotator(0,50 * DeltaTime,0));
		FVector NextLocation = FVector(InitialPosition.X, InitialPosition.Y, InitialPosition.Z + sin(GetGameTimeSinceCreation()) * 50);
		SetActorLocation(NextLocation);
		PointLight->SetIntensity(StartingIntensity * (CurrentLifeTime / MaxLifeTime));
		if(IceMaterialInstance)
		{
			IceMaterialInstance->SetScalarParameterValue("Emissive", StartingEmissive* (CurrentLifeTime / MaxLifeTime));
			IceMaterialInstance->SetScalarParameterValue("Transparency", StartingTransparency* (CurrentLifeTime / MaxLifeTime));
		}
		if(CurrentLifeTime <= 0)
		{
			Destroy();
		}
	}
}

