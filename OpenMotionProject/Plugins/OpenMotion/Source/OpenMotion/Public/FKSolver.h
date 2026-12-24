// Copyright OpenMotion. MIT License.
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Components/SkinnedMeshComponent.h"   // USkinnedMeshComponent
#include "Components/PoseableMeshComponent.h"  // UPoseableMeshComponent
#include "FKSolver.generated.h"

USTRUCT(BlueprintType)
struct OPENMOTION_API FFKBone
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FK")
    FName BoneName;

    /** Index of parent bone. -1 = root. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FK")
    int32 ParentIndex = -1;

    /** Transform relative to parent bone (or component if root). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FK")
    FTransform LocalTransform = FTransform::Identity;

    /** Computed component-space transform — populated by Solve(). */
    UPROPERTY(BlueprintReadOnly, Category = "FK")
    FTransform ComponentTransform = FTransform::Identity;
};


/**
 * Forward Kinematics solver.
 *
 * Build a flat bone array with parent indices, call SetLocalTransform()
 * to pose individual bones, then call Solve() to propagate component-space
 * transforms from root to leaves.  Optionally drive a USkeletalMeshComponent
 * via ApplyToMesh().
 *
 * All public methods are Blueprint callable so the solver can be created and
 * driven entirely from Blueprint.
 */
UCLASS(BlueprintType, Blueprintable)
class OPENMOTION_API UFKSolver : public UObject
{
    GENERATED_BODY()

public:

    // -----------------------------------------------------------------------
    // Construction helpers
    // -----------------------------------------------------------------------

    /**
     * Add a bone to the hierarchy.
     * @param BoneName     Identifier used when writing back to a skeletal mesh.
     * @param ParentIndex  Index of the parent in the Bones array, or -1 for root.
     * @param LocalTransform  Rest-pose local transform.
     * @return Index of the newly added bone.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    int32 AddBone(FName BoneName, int32 ParentIndex,
                  const FTransform& LocalTransform);

    /**
     * Populate the solver directly from a skeletal mesh's reference skeleton.
     * This gives you a ready-to-use hierarchy in rest pose.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    void InitFromSkeletalMesh(USkinnedMeshComponent* MeshComponent);

    /** Remove all bones and reset solver state. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    void Reset();

    // -----------------------------------------------------------------------
    // Posing
    // -----------------------------------------------------------------------

    /** Set the local transform of a bone by its array index. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    void SetLocalTransformByIndex(int32 BoneIndex, const FTransform& LocalTransform);

    /** Set the local transform of a bone by name. Returns false if not found. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    bool SetLocalTransformByName(FName BoneName, const FTransform& LocalTransform);

    /** Set only the local rotation of a bone by name (preserves translation/scale). */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    bool SetLocalRotationByName(FName BoneName, const FRotator& Rotation);

    // -----------------------------------------------------------------------
    // Solve
    // -----------------------------------------------------------------------

    /**
     * Forward pass: propagate local transforms from root to leaves,
     * computing ComponentTransform for every bone.
     * Call this every frame after posing.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    void Solve();

    // -----------------------------------------------------------------------
    // Query
    // -----------------------------------------------------------------------

    UFUNCTION(BlueprintPure, Category = "OpenMotion|FK")
    FTransform GetComponentTransformByIndex(int32 BoneIndex) const;

    UFUNCTION(BlueprintPure, Category = "OpenMotion|FK")
    FTransform GetComponentTransformByName(FName BoneName) const;

    UFUNCTION(BlueprintPure, Category = "OpenMotion|FK")
    int32 FindBoneIndex(FName BoneName) const;

    UFUNCTION(BlueprintPure, Category = "OpenMotion|FK")
    int32 GetBoneCount() const { return Bones.Num(); }

    // -----------------------------------------------------------------------
    // Output
    // -----------------------------------------------------------------------

    /**
     * Write all computed component-space transforms back to a skeletal mesh
     * using SetBoneTransformByName with EBoneSpaces::ComponentSpace.
     * The mesh's kinematic mode must be set appropriately.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|FK")
    void ApplyToMesh(UPoseableMeshComponent* MeshComponent);

    // -----------------------------------------------------------------------
    // Data
    // -----------------------------------------------------------------------

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|FK")
    TArray<FFKBone> Bones;
};