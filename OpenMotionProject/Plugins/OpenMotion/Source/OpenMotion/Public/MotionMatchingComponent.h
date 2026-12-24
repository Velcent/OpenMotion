// Copyright OpenMotion. MIT License.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Animation/AnimSequence.h"
#include "MotionMatchingComponent.generated.h"

// -----------------------------------------------------------------------
// Feature vector
// -----------------------------------------------------------------------

/**
 * Names of bones used to build the feature vector.
 * Defaults cover a standard humanoid skeleton.
 */
USTRUCT(BlueprintType)
struct OPENMOTION_API FMotionBoneSet
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FName Hips        = TEXT("pelvis");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FName LeftFoot    = TEXT("foot_l");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FName RightFoot   = TEXT("foot_r");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FName LeftHand    = TEXT("hand_l");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FName RightHand   = TEXT("hand_r");
};

/**
 * Feature weights — tune to preference.
 * Higher weight = that feature matters more when finding the best match.
 */
USTRUCT(BlueprintType)
struct OPENMOTION_API FMotionFeatureWeights
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch",
              meta = (ClampMin = "0.0"))
    float BonePositionWeight   = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch",
              meta = (ClampMin = "0.0"))
    float BoneVelocityWeight   = 0.5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch",
              meta = (ClampMin = "0.0"))
    float TrajectoryPosWeight  = 2.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch",
              meta = (ClampMin = "0.0"))
    float TrajectoryDirWeight  = 1.0f;
};

/**
 * Extracted feature vector for a single animation frame.
 * Stored in character-local (hip-relative) space.
 *
 * Layout:
 *   BonePositions[5]  — hips, L foot, R foot, L hand, R hand (local space)
 *   BoneVelocities[5] — matching velocity estimates
 *   Trajectory[3]     — future root positions at +0.33s, +0.67s, +1.0s
 *   TrajectoryDirs[3] — forward-facing direction at each trajectory point
 */
USTRUCT(BlueprintType)
struct OPENMOTION_API FMotionFeature
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") TArray<FVector> BonePositions;   // 5 entries
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") TArray<FVector> BoneVelocities;  // 5 entries
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") TArray<FVector> Trajectory;      // 3 entries
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") TArray<FVector> TrajectoryDirs;  // 3 entries

    void Init()
    {
        BonePositions .Init(FVector::ZeroVector, 5);
        BoneVelocities.Init(FVector::ZeroVector, 5);
        Trajectory    .Init(FVector::ZeroVector, 3);
        TrajectoryDirs.Init(FVector::ForwardVector, 3);
    }

    /** Weighted cost against another feature — lower = better match. */
    float Cost(const FMotionFeature& Other,
               const FMotionFeatureWeights& W) const;
};


/**
 * One indexed frame in the motion database.
 */
USTRUCT(BlueprintType)
struct OPENMOTION_API FMotionFrame
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") FMotionFeature Feature;
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") float  Time         = 0.f;
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion") int32  AnimIndex    = INDEX_NONE;
};


// -----------------------------------------------------------------------
// Component
// -----------------------------------------------------------------------

/**
 * UMotionMatchingComponent
 *
 * Drop onto an Actor alongside a USkeletalMeshComponent.
 *
 * Usage:
 *   1. Add UAnimSequence assets to Animations.
 *   2. Call BuildDatabase() (or set bBuildOnBeginPlay = true).
 *   3. Each tick provide a query via SetQueryFromMesh() or SetQueryManually().
 *   4. Read MatchedSequence + MatchedTime and feed them to your Animation
 *      Blueprint's custom logic (e.g. a "Play Custom Animation" state).
 *
 * The component does NOT directly drive the mesh — it acts as a selector.
 * This keeps it compatible with any Animation Blueprint setup.
 */
UCLASS(ClassGroup=(OpenMotion), meta=(BlueprintSpawnableComponent))
class OPENMOTION_API UMotionMatchingComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMotionMatchingComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType,
        FActorComponentTickFunction* ThisTickFunction) override;

    // -----------------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------------

    /** Animation assets to index into the database. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    TArray<UAnimSequence*> Animations;

    /** Which bones to extract features from. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FMotionBoneSet BoneSet;

    /** Cost function weights. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    FMotionFeatureWeights Weights;

    /** Time step between indexed frames (seconds). Lower = more accurate, more memory. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch",
              meta = (ClampMin = "0.016", ClampMax = "0.1"))
    float DatabaseSampleRate = 0.033f;   // ~30 fps

    /** How many frames must pass before we allow a new match. Prevents thrashing. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch",
              meta = (ClampMin = "1"))
    int32 MinFramesBetweenSearch = 6;

    /** Build the database automatically on BeginPlay. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    bool bBuildOnBeginPlay = true;

    /** If true, search runs every MinFramesBetweenSearch ticks automatically. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MotionMatch")
    bool bAutoSearchOnTick = true;

    // -----------------------------------------------------------------------
    // Build
    // -----------------------------------------------------------------------

    /** (Re-)build the feature database from the current Animations array. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|MotionMatch")
    void BuildDatabase();

    UFUNCTION(BlueprintPure, Category = "OpenMotion|MotionMatch")
    int32 GetDatabaseSize() const { return Database.Num(); }

    // -----------------------------------------------------------------------
    // Query
    // -----------------------------------------------------------------------

    /**
     * Update the current query feature from a live skeletal mesh.
     * Call this before SearchForBestMatch() if using manual control.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|MotionMatch")
    void SetQueryFromMesh(USkeletalMeshComponent* Mesh,
                          FVector PredictedVelocity,
                          const TArray<FVector>& FutureTrajectoryPositions,
                          const TArray<FVector>& FutureTrajectoryDirections);

    /** Override the query feature vector directly. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|MotionMatch")
    void SetQueryManually(const FMotionFeature& Feature);

    /** Run the nearest-neighbour search and update outputs. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|MotionMatch")
    void SearchForBestMatch();

    // -----------------------------------------------------------------------
    // Results — read by Animation Blueprint
    // -----------------------------------------------------------------------

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|MotionMatch")
    UAnimSequence* MatchedSequence = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|MotionMatch")
    float MatchedTime = 0.f;

    /** Raw cost of the best match — useful for debug / blend weight decisions. */
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|MotionMatch")
    float MatchedCost = 0.f;

    /** Index into the Database array of the best match. */
    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|MotionMatch")
    int32 MatchedFrameIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|MotionMatch")
    bool bDatabaseReady = false;

private:
    TArray<FMotionFrame> Database;
    FMotionFeature       CurrentQuery;
    int32                TicksSinceLastSearch = 0;

    /** Extract component-space bone positions from a sequence at a given time. */
    bool SampleSequencePose(UAnimSequence* Seq, float Time,
                             const FReferenceSkeleton& RefSkel,
                             TMap<FName, FTransform>& OutComponentTransforms);

    FVector GetBoneCSPosition(const TMap<FName, FTransform>& Poses,
                               FName BoneName) const;

    FVector EstimateVelocity(UAnimSequence* Seq, float Time,
                              const FReferenceSkeleton& RefSkel,
                              FName BoneName, float DeltaT = 0.033f);
};