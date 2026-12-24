// Copyright OpenMotion. MIT License.
using UnrealBuildTool;

public class OpenMotion : ModuleRules
{
    public OpenMotion(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "AnimationCore",      // FBoneContainer, animation math
            "AnimGraphRuntime",   // FAnimationRuntime utilities
            "PhysicsCore",        // FPhysicalAnimationData
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Slate",
            "SlateCore",
        });
    }
}