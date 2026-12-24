// Copyright OpenMotion. MIT License.
#include "MotionMatchingComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimTypes.h"     // FSkeletonPoseBoneIndex, FAnimExtractContext
#include "Animation/Skeleton.h"      // USkeleton (GetReferenceSkeleton)
#include "OpenMotion.h"

// -----------------------------------------------------------------------
// FMotionFeature::Cost
// -----------------------------------------------------------------------

float FMotionFeature::Cost(const FMotionFeature& Other,
                            const FMotionFeatureWeights& W) const
{
    float C = 0.f;

    for (int32 i = 0; i < FMath::Min(BonePositions.Num(),
                                      Other.BonePositions.Num()); ++i)
    {
        C += W.BonePositionWeight *
             FVector::DistSquared(BonePositions[i], Other.BonePositions[i]);
    }

    for (int32 i = 0; i < FMath::Min(BoneVelocities.Num(),
                                      Other.BoneVelocities.Num()); ++i)
    {
        C += W.BoneVelocityWeight *
             FVector::DistSquared(BoneVelocities[i], Other.BoneVelocities[i]);
    }

    for (int32 i = 0; i < FMath::Min(Trajectory.Num(),
                                      Other.Trajectory.Num()); ++i)
    {
        C += W.TrajectoryPosWeight *
             FVector::DistSquared(Trajectory[i], Other.Trajectory[i]);

        C += W.TrajectoryDirWeight *
             (1.f - FVector::DotProduct(TrajectoryDirs[i].GetSafeNormal(),
                                        Other.TrajectoryDirs[i].GetSafeNormal()));
    }

    return C;
}


// -----------------------------------------------------------------------
// UMotionMatchingComponent
// -----------------------------------------------------------------------

UMotionMatchingComponent::UMotionMatchingComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UMotionMatchingComponent::BeginPlay()
{
    Super::BeginPlay();
    if (bBuildOnBeginPlay)
    {
        BuildDatabase();
    }
}

void UMotionMatchingComponent::TickComponent(
    float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bDatabaseReady || !bAutoSearchOnTick) return;

    ++TicksSinceLastSearch;
    if (TicksSinceLastSearch >= MinFramesBetweenSearch)
    {
        SearchForBestMatch();
        TicksSinceLastSearch = 0;
    }

    // Advance the matched time forward so playback is continuous between
    // searches
    MatchedTime += DeltaTime;
    if (MatchedSequence && MatchedTime > MatchedSequence->GetPlayLength())
    {
        MatchedTime = FMath::Fmod(MatchedTime,
                                   MatchedSequence->GetPlayLength());
    }
}

// -----------------------------------------------------------------------

void UMotionMatchingComponent::BuildDatabase()
{
    Database.Empty();
    bDatabaseReady = false;

    for (int32 AnimIdx = 0; AnimIdx < Animations.Num(); ++AnimIdx)
    {
        UAnimSequence* Seq = Animations[AnimIdx];
        if (!Seq || !Seq->GetSkeleton()) continue;

        const FReferenceSkeleton& RefSkel =
            Seq->GetSkeleton()->GetReferenceSkeleton();

        const float Length    = Seq->GetPlayLength();
        const float LoopTime  = DatabaseSampleRate;
        const float TrajStep  = 0.333f; // trajectory lookahead step (seconds)

        for (float T = 0.f; T < Length; T += LoopTime)
        {
            TMap<FName, FTransform> Poses;
            if (!SampleSequencePose(Seq, T, RefSkel, Poses)) continue;

            FMotionFrame Frame;
            Frame.Time      = T;
            Frame.AnimIndex = AnimIdx;
            Frame.Feature.Init();

            // Hips position in component space (used as local origin)
            FVector HipsPos = GetBoneCSPosition(Poses, BoneSet.Hips);

            // -- Bone positions (hip-relative) --
            TArray<FName> BoneNames = {
                BoneSet.Hips, BoneSet.LeftFoot, BoneSet.RightFoot,
                BoneSet.LeftHand, BoneSet.RightHand
            };
            for (int32 b = 0; b < BoneNames.Num(); ++b)
            {
                Frame.Feature.BonePositions[b] =
                    GetBoneCSPosition(Poses, BoneNames[b]) - HipsPos;
            }

            // -- Bone velocities --
            for (int32 b = 0; b < BoneNames.Num(); ++b)
            {
                Frame.Feature.BoneVelocities[b] =
                    EstimateVelocity(Seq, T, RefSkel, BoneNames[b]);
            }

            // -- Trajectory --
            for (int32 tj = 0; tj < 3; ++tj)
            {
                float FutureT = FMath::Min(T + TrajStep * (tj + 1), Length);
                TMap<FName, FTransform> FuturePoses;
                if (SampleSequencePose(Seq, FutureT, RefSkel, FuturePoses))
                {
                    FVector FutureHips =
                        GetBoneCSPosition(FuturePoses, BoneSet.Hips);
                    Frame.Feature.Trajectory[tj]    = FutureHips - HipsPos;

                    // Facing direction from hips transform
                    const FTransform* HipsTF =
                        FuturePoses.Find(BoneSet.Hips);
                    Frame.Feature.TrajectoryDirs[tj] = HipsTF
                        ? HipsTF->GetRotation().GetForwardVector()
                        : FVector::ForwardVector;
                }
            }

            Database.Add(MoveTemp(Frame));
        }
    }

    bDatabaseReady = (Database.Num() > 0);
    UE_LOG(OpenMotionLog, Log,
        TEXT("UMotionMatchingComponent: built database with %d frames from %d animations."),
        Database.Num(), Animations.Num());
}

// -----------------------------------------------------------------------

void UMotionMatchingComponent::SetQueryFromMesh(
    USkeletalMeshComponent* Mesh,
    FVector PredictedVelocity,
    const TArray<FVector>& FutureTrajectoryPositions,
    const TArray<FVector>& FutureTrajectoryDirections)
{
    if (!Mesh) return;

    CurrentQuery.Init();

    // Bone positions in component space, hip-relative
    FVector HipsCS = Mesh->GetBoneLocation(
        BoneSet.Hips, EBoneSpaces::ComponentSpace);

    TArray<FName> BoneNames = {
        BoneSet.Hips, BoneSet.LeftFoot, BoneSet.RightFoot,
        BoneSet.LeftHand, BoneSet.RightHand
    };
    for (int32 b = 0; b < BoneNames.Num(); ++b)
    {
        FVector P = Mesh->GetBoneLocation(
            BoneNames[b], EBoneSpaces::ComponentSpace);
        CurrentQuery.BonePositions[b]  = P - HipsCS;
        CurrentQuery.BoneVelocities[b] = PredictedVelocity; // uniform approx
    }

    // Trajectory
    const int32 NumTraj = FMath::Min(
        FMath::Min(FutureTrajectoryPositions.Num(),
                   FutureTrajectoryDirections.Num()), 3);
    for (int32 t = 0; t < NumTraj; ++t)
    {
        CurrentQuery.Trajectory[t]    = FutureTrajectoryPositions[t];
        CurrentQuery.TrajectoryDirs[t] = FutureTrajectoryDirections[t];
    }
}

void UMotionMatchingComponent::SetQueryManually(const FMotionFeature& Feature)
{
    CurrentQuery = Feature;
}

void UMotionMatchingComponent::SearchForBestMatch()
{
    if (!bDatabaseReady || Database.Num() == 0) return;

    float   BestCost  = FLT_MAX;
    int32   BestIndex = 0;

    for (int32 i = 0; i < Database.Num(); ++i)
    {
        float C = CurrentQuery.Cost(Database[i].Feature, Weights);
        if (C < BestCost)
        {
            BestCost  = C;
            BestIndex = i;
        }
    }

    MatchedFrameIndex = BestIndex;
    MatchedCost       = BestCost;
    MatchedTime       = Database[BestIndex].Time;

    const int32 AIdx = Database[BestIndex].AnimIndex;
    MatchedSequence = Animations.IsValidIndex(AIdx) ? Animations[AIdx] : nullptr;
}

// -----------------------------------------------------------------------
// Private helpers
// -----------------------------------------------------------------------

bool UMotionMatchingComponent::SampleSequencePose(
    UAnimSequence* Seq, float Time,
    const FReferenceSkeleton& RefSkel,
    TMap<FName, FTransform>& OutComponentTransforms)
{
    if (!Seq) return false;

    const int32 NumBones = RefSkel.GetNum();
    TArray<FTransform> LocalTransforms;
    LocalTransforms.SetNum(NumBones);

    // UE5 API: FSkeletonPoseBoneIndex wraps the skeleton bone index.
    // GetBoneTransform falls back to reference pose automatically
    // if the sequence has no track for that bone.
    for (int32 b = 0; b < NumBones; ++b)
    {
        Seq->GetBoneTransform(
            LocalTransforms[b],
            FSkeletonPoseBoneIndex(b),  // explicit constructor required
            static_cast<double>(Time),  // UE5 uses double for time
            false);                     // bUseRawData
    }

    // Forward pass: local → component space
    TArray<FTransform> ComponentTransforms;
    ComponentTransforms.SetNum(NumBones);
    for (int32 b = 0; b < NumBones; ++b)
    {
        const int32 Parent = RefSkel.GetParentIndex(b);
        if (Parent < 0)
        {
            ComponentTransforms[b] = LocalTransforms[b];
        }
        else
        {
            ComponentTransforms[b] =
                LocalTransforms[b] * ComponentTransforms[Parent];
        }
        OutComponentTransforms.Add(RefSkel.GetBoneName(b), ComponentTransforms[b]);
    }

    return true;
}

FVector UMotionMatchingComponent::GetBoneCSPosition(
    const TMap<FName, FTransform>& Poses, FName BoneName) const
{
    const FTransform* TF = Poses.Find(BoneName);
    return TF ? TF->GetLocation() : FVector::ZeroVector;
}

FVector UMotionMatchingComponent::EstimateVelocity(
    UAnimSequence* Seq, float Time,
    const FReferenceSkeleton& RefSkel,
    FName BoneName, float DeltaT)
{
    TMap<FName, FTransform> PosesA, PosesB;
    float T0 = FMath::Max(0.f, Time - DeltaT);
    float T1 = FMath::Min(Seq->GetPlayLength(), Time + DeltaT);

    SampleSequencePose(Seq, T0, RefSkel, PosesA);
    SampleSequencePose(Seq, T1, RefSkel, PosesB);

    FVector P0 = GetBoneCSPosition(PosesA, BoneName);
    FVector P1 = GetBoneCSPosition(PosesB, BoneName);

    float Span = T1 - T0;
    return (Span > KINDA_SMALL_NUMBER) ? (P1 - P0) / Span : FVector::ZeroVector;
}