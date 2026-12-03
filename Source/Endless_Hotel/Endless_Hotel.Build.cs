// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Endless_Hotel : ModuleRules
{
	public Endless_Hotel(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] 
		{
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "AIModule",
            "MovieScene",
            "LevelSequence",
            "NavigationSystem",
            "UMG",
            "Slate",
            "SlateCore",
            "Niagara",
            "AdvancedWidgets",
            "Chaos",            
            "ChaosSolverEngine",
            "GeometryCollectionEngine",
            "FieldSystemEngine",
            "OnlineSubsystem",
            "OnlineSubsystemUtils"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "CinematicCamera"
        });

        PrivateIncludePaths.Add("Endless_Hotel");
        PublicDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

        DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");
    }
}