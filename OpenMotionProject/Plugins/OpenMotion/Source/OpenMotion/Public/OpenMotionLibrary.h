// Copyright OpenMotion. MIT License.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FabrikStructure.h"
#include "FabrikChain.h"
#include "FabrikBone.h"
#include "FKSolver.h"
#include "OpenMotionLibrary.generated.h"

/**
 * Blueprint-callable utility functions for OpenMotion.
 *
 * Provides convenient Blueprint access to the FABRIK solver (which is
 * otherwise C++-only) and general animation math helpers.
 */
UCLASS()
class OPENMOTION_API UOpenMotionLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    // -----------------------------------------------------------------------
    // FABRIK - quick-start helpers
    // -----------------------------------------------------------------------

    /** Create a new empty FABRIK structure. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FABRIK",
        meta = (WorldContext = "WorldContextObject"))
    static UFabrikStructure* CreateFabrikStructure(UObject* WorldContextObject);

    /** Create a new FABRIK chain, optionally name it. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FABRIK",
        meta = (WorldContext = "WorldContextObject"))
    static UFabrikChain* CreateFabrikChain(UObject* WorldContextObject,
        FName ChainName = NAME_None);

    /**
     * Convenience: create a simple unconstrained chain of NumBones bones,
     * add it to a structure, and return the structure - ready to solve.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FABRIK",
        meta = (WorldContext = "WorldContextObject"))
    static UFabrikStructure* CreateSimpleChain(
        UObject* WorldContextObject,
        FVector   BaseLocation,
        FVector   BoneDirection,
        float     BoneLength,
        int32     NumBones);

    /** Solve a structure toward a target location. Returns solve distance. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FABRIK")
    static float SolveFabrik(UFabrikStructure* Structure, FVector Target);

    /** Get the end-effector location of the first chain in a structure. */
    UFUNCTION(BlueprintPure, Category = "OpenMotion|FABRIK")
    static FVector GetEffectorLocation(UFabrikStructure* Structure);

    /** Get every bone start/end pair as an array of debug line segments. */
    UFUNCTION(BlueprintPure, Category = "OpenMotion|FABRIK")
    static void GetBoneSegments(UFabrikStructure* Structure,
        TArray<FVector>& OutStarts,
        TArray<FVector>& OutEnds);

    // -----------------------------------------------------------------------
    // FK helpers
    // -----------------------------------------------------------------------

    /** Create and initialise an FK solver from a skeletal mesh's reference pose. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK",
        meta = (WorldContext = "WorldContextObject"))
    static UFKSolver* CreateFKSolverFromMesh(
        UObject* WorldContextObject,
        USkinnedMeshComponent* Mesh);

    // -----------------------------------------------------------------------
    // Math helpers
    // -----------------------------------------------------------------------

    /** Predict future positions given a start, velocity, and time steps. */
    UFUNCTION(BlueprintPure, Category = "OpenMotion|Math")
    static TArray<FVector> PredictTrajectory(
        FVector StartPosition,
        FVector Velocity,
        const TArray<float>& TimeSamples);

    /** Rotate a direction vector toward a target direction by MaxDegreesPerSec. */
    UFUNCTION(BlueprintPure, Category = "OpenMotion|Math")
    static FVector RotateDirectionToward(
        FVector Current,
        FVector Target,
        float   MaxDegreesThisFrame);

    /**
     * Two-bone IK: given a root, a mid-joint, and an end target, return
     * the world positions of root, elbow, and end after solving.
     * Returns false if the target is unreachable.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Math")
    static bool TwoBoneIK(
        FVector  RootPosition,
        float    UpperLength,
        float    LowerLength,
        FVector  TargetPosition,
        FVector  PoleVector,
        FVector& OutRoot,
        FVector& OutMid,
        FVector& OutEnd);
};