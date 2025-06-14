// Copyright Epic Games, Inc. All Rights Reserved.

#include "BrainComponent.h"
#include "SpotsGameGameMode.h"
#include "EnemyBTController.h"
#include "SpotsGameCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "SpotsGameGameInstance.h"

ASpotsGameGameMode::ASpotsGameGameMode()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != NULL)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
}

void ASpotsGameGameMode::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->GetFirstPlayerController()->SetInputMode(FInputModeGameOnly());
    GetWorld()->GetFirstPlayerController()->SetShowMouseCursor(false);
	GetWorld()->OnWorldBeginPlay.AddUObject(this, &ASpotsGameGameMode::PostBeginPlay);

}

void ASpotsGameGameMode::Save(USpotsGameSaveGame* SaveGame)
{
	ASpotsGameCharacter* PlayerCharacter = Cast<ASpotsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	if (PlayerCharacter && SaveGame)
	{
		SaveGame->PlayerPosition = PlayerCharacter->GetActorLocation();
		SaveGame->PlayerRotation = PlayerCharacter->GetActorRotation();
		SaveGame->PlayerCurrentStamina = PlayerCharacter->CurrentStamina;
		SaveGame->PlayerMaxStamina = PlayerCharacter->MaxStamina;
		SaveGame->PlayerKickPower = PlayerCharacter->KickPower;
		SaveGame->PlayerCurrentEXP = PlayerCharacter->CurrentEXP;
		SaveGame->PlayerEXPToLevel = PlayerCharacter->EXPToLevel;
		SaveGame->PlayerNinjaType = PlayerCharacter->CurrentNinjaType;
		SaveGame->PlayerNinjaFireKickUsage = PlayerCharacter->FireKickUsage;
		SaveGame->PlayerNinjaDashKickUsage = PlayerCharacter->DashKickUsage;
		SaveGame->PlayerNinjaLightningKickUsage = PlayerCharacter->LightningKickUsage;
        // Save ball state
        ABall* Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
        if (Ball)
        {
            SaveGame->BallLocation = Ball->GetActorLocation();
            SaveGame->BallRotation = Ball->GetActorRotation();
            SaveGame->BallVelocity = Ball->BallMesh->GetPhysicsLinearVelocity();
            SaveGame->bIsFireBall = Ball->bIsFireBall;
        }
        
		// Save all enemies
		TArray<AActor*> Enemies;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), Enemies);
		for (AActor* EnemyActor : Enemies)
		{
			AEnemy* Enemy = Cast<AEnemy>(EnemyActor);
			if (Enemy)
			{
				// Save basic transform
				SaveGame->EnemyLocations.Add(Enemy->GetActorLocation());
				SaveGame->EnemyRotations.Add(Enemy->GetActorRotation());
                
				// Save frozen/freezing states
				SaveGame->EnemyFrozenStates.Add(Enemy->bIsFrozen);
				SaveGame->EnemyFreezingStates.Add(Enemy->bIsFreezing);
				SaveGame->EnemyFreezeProgress.Add(Enemy->CurrentFreezeProgress);
                
				// Save ragdoll state and physics data
				bool bIsRagdoll = Enemy->GetMesh()->GetCollisionProfileName() == "Ragdoll";
				SaveGame->EnemyRagdollStates.Add(bIsRagdoll);
				SaveGame->EnemyMeshLocations.Add(Enemy->GetMesh()->GetComponentLocation());
				SaveGame->EnemyMeshVelocities.Add(Enemy->GetMesh()->GetComponentVelocity());
			}
		}
        
        // Save floor frost effects (find all static meshes with frost material)
        TArray<AActor*> AllActors;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActor::StaticClass(), AllActors);
        for (AActor* Actor : AllActors)
        {
            TArray<UStaticMeshComponent*> Components;
            Actor->GetComponents<UStaticMeshComponent>(Components);
            for (UStaticMeshComponent* MeshComp : Components)
            {
                for (int32 i = 0; i < MeshComp->GetNumMaterials(); i++)
                {
                    UMaterialInterface* Material = MeshComp->GetMaterial(i);
                    if (Material)
                    {
                        UMaterialInstanceDynamic* DynMat = Cast<UMaterialInstanceDynamic>(Material);
                        if (DynMat)
                        {
                            float FrostValue;
                            if (DynMat->GetScalarParameterValue(FName("Frost"), FrostValue) && FrostValue >= 1.0f)
                            {
                                SaveGame->FrozenFloorLocations.Add(Actor->GetActorLocation());
                            }
                        }
                    }
                }
            }
        }

		ASpotsGameState* GamePlayState = GetGameState<ASpotsGameState>();
		if (GamePlayState)
		{
			SaveGame->PlayerGameScore = GamePlayState->PlayerScore;
			SaveGame->EnemyGameScore = GamePlayState->EnemyScore;
		}
	}
}

void ASpotsGameGameMode::Load(USpotsGameSaveGame* LoadedGame)
{
	ASpotsGameCharacter* PlayerCharacter = Cast<ASpotsGameCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn());
	if (PlayerCharacter && LoadedGame)
	{
		PlayerCharacter->SetActorLocationAndRotation(LoadedGame->PlayerPosition, LoadedGame->PlayerRotation);
		PlayerCharacter->KickPower = LoadedGame->PlayerKickPower;
		PlayerCharacter->CurrentStamina = LoadedGame->PlayerCurrentStamina;
		PlayerCharacter->MaxStamina = LoadedGame->PlayerMaxStamina;
		PlayerCharacter->CurrentEXP = LoadedGame->PlayerCurrentEXP;
		PlayerCharacter->EXPToLevel = LoadedGame->PlayerEXPToLevel;
		PlayerCharacter->CurrentNinjaType = LoadedGame->PlayerNinjaType;
		PlayerCharacter->ChangeNinjaSkin(LoadedGame->PlayerNinjaType);
		PlayerCharacter->FireKickUsage = LoadedGame->PlayerNinjaFireKickUsage;
		PlayerCharacter->DashKickUsage = LoadedGame->PlayerNinjaDashKickUsage;
		PlayerCharacter->LightningKickUsage = LoadedGame->PlayerNinjaLightningKickUsage;
		PlayerCharacter->InGameUI->UpdateValues();
		
		ASpotsGameState* GamePlayState = GetGameState<ASpotsGameState>();
		if (GamePlayState)
		{
			GamePlayState->PlayerScore = LoadedGame->PlayerGameScore;
			GamePlayState->EnemyScore = LoadedGame->EnemyGameScore;
            
			if (PlayerCharacter->InGameUI)
			{
				PlayerCharacter->InGameUI->UpdateValues();
			}
		}
		
		// for (int i = 0; i < LoadedGame->EnemyLocations.Num(); i++)
		// {
		// 	FActorSpawnParameters SpawnParameters;
		// 	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		// 	AEnemy* SpawnedEnemy = Cast<AEnemy>(GetWorld()->SpawnActor(EnemyClass, nullptr, nullptr, SpawnParameters));
		// 	if (SpawnedEnemy)
		// 	{
		// 		SpawnedEnemy->SetActorLocationAndRotation(LoadedGame->EnemyLocations[i], LoadedGame->EnemyRotations[i]);
		// 		if (LoadedGame->EnemyRagdollStates[i])
		// 		{
		// 			SpawnedEnemy->Ragdoll();
		// 			SpawnedEnemy->GetCharacterMovement()->GravityScale = 0;
		// 			SpawnedEnemy->GetMesh()->SetWorldLocation(LoadedGame->EnemyMeshLocations[i],false, nullptr, ETeleportType::TeleportPhysics);
		// 			SpawnedEnemy->GetMesh()->SetAllPhysicsLinearVelocity(LoadedGame->EnemyMeshVelocities[i], true);
		// 		}
		// 	}
		// }

		        
        // Load ball state
        ABall* Ball = Cast<ABall>(UGameplayStatics::GetActorOfClass(GetWorld(), ABall::StaticClass()));
        if (Ball)
        {
            Ball->SetActorLocationAndRotation(LoadedGame->BallLocation, LoadedGame->BallRotation);
            Ball->BallMesh->SetPhysicsLinearVelocity(LoadedGame->BallVelocity);
            if (LoadedGame->bIsFireBall)
            {
                Ball->SetFireBall(true, 0); // Duration will be handled by the existing timer
            }
            else
            {
                Ball->ResetBallMaterial();
            }
        }
		
        // Spawn and load all saved enemies
        for (int32 i = 0; i < LoadedGame->EnemyLocations.Num(); i++)
        {
            FActorSpawnParameters SpawnParams;
            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            
            AEnemy* SpawnedEnemy = GetWorld()->SpawnActor<AEnemy>(
                EnemyClass, 
                LoadedGame->EnemyLocations[i], 
                LoadedGame->EnemyRotations[i], 
                SpawnParams
            );

            if (SpawnedEnemy)
            {
                // Restore state variables
                SpawnedEnemy->bIsFrozen = LoadedGame->EnemyFrozenStates[i];
                SpawnedEnemy->bIsFreezing = LoadedGame->EnemyFreezingStates[i];
                SpawnedEnemy->CurrentFreezeProgress = LoadedGame->EnemyFreezeProgress[i];

                // Handle movement disabling for frozen/freezing enemies
                if (SpawnedEnemy->bIsFrozen || SpawnedEnemy->bIsFreezing)
                {
                    SpawnedEnemy->GetCharacterMovement()->DisableMovement();
                    
                    // Stop AI for frozen enemies
                    if (auto AIController = Cast<AEnemyBTController>(SpawnedEnemy->GetController()))
                    {
                        AIController->BrainComponent->StopLogic("Frozen or Freezing");
                    }
                }

                // Handle ragdoll state
                if (LoadedGame->EnemyRagdollStates[i])
                {
                    SpawnedEnemy->Ragdoll();
                    SpawnedEnemy->GetCharacterMovement()->GravityScale = 0;
                    SpawnedEnemy->GetMesh()->SetWorldLocation(
                        LoadedGame->EnemyMeshLocations[i],
                        false,
                        nullptr,
                        ETeleportType::TeleportPhysics
                    );
                    SpawnedEnemy->GetMesh()->SetAllPhysicsLinearVelocity(
                        LoadedGame->EnemyMeshVelocities[i],
                        true
                    );
                }

                // Apply freeze visual effects if needed
                if (SpawnedEnemy->bIsFrozen || SpawnedEnemy->bIsFreezing)
                {
                    if (SpawnedEnemy->EnemyMaterialInstance1 && SpawnedEnemy->EnemyMaterialInstance2)
                    {
                        float Amount = FMath::Lerp(
                            0.0f, 
                            SpawnedEnemy->TargetAmount, 
                            SpawnedEnemy->CurrentFreezeProgress
                        );
                        
                        SpawnedEnemy->EnemyMaterialInstance1->SetScalarParameterValue("Amount", Amount);
                        SpawnedEnemy->EnemyMaterialInstance2->SetScalarParameterValue("Amount", Amount);
                        
                        // Only set these if they're different from default
                        if (SpawnedEnemy->TargetNoiseIntensity > 0)
                        {
                            SpawnedEnemy->EnemyMaterialInstance1->SetScalarParameterValue("Noise Intensity", SpawnedEnemy->TargetNoiseIntensity);
                            SpawnedEnemy->EnemyMaterialInstance2->SetScalarParameterValue("Noise Intensity", SpawnedEnemy->TargetNoiseIntensity);
                        }
                        
                        if (SpawnedEnemy->TargetFrozenIntensity > 0)
                        {
                            SpawnedEnemy->EnemyMaterialInstance1->SetScalarParameterValue("Frozen Intensity", SpawnedEnemy->TargetFrozenIntensity);
                            SpawnedEnemy->EnemyMaterialInstance2->SetScalarParameterValue("Frozen Intensity", SpawnedEnemy->TargetFrozenIntensity);
                        }
                    }
                }
            }
        }
        
        // Load floor frost effects
        TArray<AActor*> AllActors;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), AActor::StaticClass(), AllActors);
        for (AActor* Actor : AllActors)
        {
            TArray<UStaticMeshComponent*> Components;
            Actor->GetComponents<UStaticMeshComponent>(Components);
            for (UStaticMeshComponent* MeshComp : Components)
            {
                // Check if this actor is near any saved frozen location
                for (const FVector& FrozenLoc : LoadedGame->FrozenFloorLocations)
                {
                    if (FVector::Dist(Actor->GetActorLocation(), FrozenLoc) <= 500.0f)
                    {
                        for (int32 i = 0; i < MeshComp->GetNumMaterials(); i++)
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
                        break; // No need to check other locations for this actor
                    }
                }
            }
        }
	}
}

void ASpotsGameGameMode::PostBeginPlay()
{
	USpotsGameGameInstance* GameInstance = Cast<USpotsGameGameInstance>(GetGameInstance());
	if(GameInstance)
	{
		if(GameInstance->bLoadSave)
		{
			USpotsGameSaveGame* LoadedGame = Cast<USpotsGameSaveGame>(UGameplayStatics::LoadGameFromSlot("TestSave",0));
			if(LoadedGame)
			{
				Load(LoadedGame);
			}
		}
	}
}
