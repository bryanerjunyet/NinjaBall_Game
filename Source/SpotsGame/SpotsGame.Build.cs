// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SpotsGame : ModuleRules
{
	public SpotsGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "NavigationSystem", "AIModule", "GameplayTasks", "Paper2D", "AdvancedWidgets", "Niagara", "PhysicsCore", "AudioMixer" });
	}
}
