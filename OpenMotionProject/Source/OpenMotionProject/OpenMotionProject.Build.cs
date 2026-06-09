// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class OpenMotionProject : ModuleRules
{
	public OpenMotionProject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"OpenMotionProject",
			"OpenMotionProject/Variant_Platforming",
			"OpenMotionProject/Variant_Platforming/Animation",
			"OpenMotionProject/Variant_Combat",
			"OpenMotionProject/Variant_Combat/AI",
			"OpenMotionProject/Variant_Combat/Animation",
			"OpenMotionProject/Variant_Combat/Gameplay",
			"OpenMotionProject/Variant_Combat/Interfaces",
			"OpenMotionProject/Variant_Combat/UI",
			"OpenMotionProject/Variant_SideScrolling",
			"OpenMotionProject/Variant_SideScrolling/AI",
			"OpenMotionProject/Variant_SideScrolling/Gameplay",
			"OpenMotionProject/Variant_SideScrolling/Interfaces",
			"OpenMotionProject/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
