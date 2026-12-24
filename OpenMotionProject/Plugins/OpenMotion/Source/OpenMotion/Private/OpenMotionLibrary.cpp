// Copyright OpenMotion. MIT License.
#include "OpenMotionLibrary.h"
#include "FabrikBone.h"
#include "FabrikUtil.h"
#include "OpenMotion.h"

UFabrikStructure* UOpenMotionLibrary::CreateFabrikStructure(
    UObject* WorldContextObject)
{
    return NewObject<UFabrikStructure>(WorldContextObject);
}

UFabrikChain* UOpenMotionLibrary::CreateFabrikChain(
    UObject* WorldContextObject, FName ChainName)
{
    UFabrikChain* Chain = NewObject<UFabrikChain>(WorldContextObject);
    if (ChainName != NAME_None)
    {
        Chain->Init(ChainName);
    }
    return Chain;
}

UFabrikStructure* UOpenMotionLibrary::CreateSimpleChain(
    UObject* WorldContextObject,
    FVector  BaseLocation,
    FVector  BoneDirection,
    float    BoneLength,
    int32    NumBones)
{
    if (NumBones < 1)
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("CreateSimpleChain: NumBones must be >= 1."));
        return nullptr;
    }

    UFabrikStructure* Structure =
        NewObject<UFabrikStructure>(WorldContextObject);
    UFabrikChain* Chain = NewObject<UFabrikChain>(WorldContextObject);

    BoneDirection.Normalize();
    FVector EndLoc = BaseLocation + BoneDirection * BoneLength;

    UFabrikBone* Base = NewObject<UFabrikBone>(WorldContextObject);
    Base->Init(BaseLocation, EndLoc);
    Chain->AddBone(Base);

    for (int32 i = 1; i < NumBones; ++i)
    {
        Chain->AddConsecutiveBone(BoneDirection, BoneLength);
    }

    Structure->AddChain(Chain);
    return Structure;
}

float UOpenMotionLibrary::SolveFabrik(UFabrikStructure* Structure,
    FVector Target)
{
    if (!Structure)
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("SolveFabrik: null structure."));
        return -1.f;
    }
    Structure->SolveForTarget(Target);

    if (Structure->Chains.Num() > 0 &&
        Structure->Chains[0]->NumBones > 0)
    {
        return FVector::Dist(
            Structure->Chains[0]->GetEffectorLocation(), Target);
    }
    return 0.f;
}

FVector UOpenMotionLibrary::GetEffectorLocation(UFabrikStructure* Structure)
{
    if (!Structure || Structure->Chains.Num() == 0) return FVector::ZeroVector;
    return Structure->Chains[0]->GetEffectorLocation();
}

void UOpenMotionLibrary::GetBoneSegments(UFabrikStructure* Structure,
    TArray<FVector>& OutStarts,
    TArray<FVector>& OutEnds)
{
    OutStarts.Empty();
    OutEnds.Empty();
    if (!Structure) return;

    for (UFabrikChain* Chain : Structure->Chains)
    {
        if (!Chain) continue;
        for (int32 i = 0; i < Chain->NumBones; ++i)
        {
            UFabrikBone* Bone = Chain->GetBone(i);
            if (!Bone) continue;
            OutStarts.Add(Bone->StartLocation);
            OutEnds.Add(Bone->EndLocation);
        }
    }
}

UFKSolver* UOpenMotionLibrary::CreateFKSolverFromMesh(
    UObject* WorldContextObject, USkinnedMeshComponent* Mesh)  // was USkeletalMeshComponent*
{
    UFKSolver* Solver = NewObject<UFKSolver>(WorldContextObject);
    Solver->InitFromSkeletalMesh(Mesh);
    return Solver;
}

TArray<FVector> UOpenMotionLibrary::PredictTrajectory(
    FVector StartPosition, FVector Velocity,
    const TArray<float>& TimeSamples)
{
    TArray<FVector> Result;
    Result.Reserve(TimeSamples.Num());
    for (float T : TimeSamples)
    {
        // Simple linear prediction — extend with drag/gravity as needed
        Result.Add(StartPosition + Velocity * T);
    }
    return Result;
}

FVector UOpenMotionLibrary::RotateDirectionToward(
    FVector Current, FVector Target, float MaxDegreesThisFrame)
{
    Current.Normalize();
    Target.Normalize();

    float AngleBetween = FMath::RadiansToDegrees(
        FMath::Acos(FMath::Clamp(FVector::DotProduct(Current, Target),
            -1.f, 1.f)));

    if (AngleBetween < KINDA_SMALL_NUMBER) return Target;

    float Alpha = FMath::Clamp(MaxDegreesThisFrame / AngleBetween, 0.f, 1.f);
    return FMath::Lerp(Current, Target, Alpha).GetSafeNormal();
}

bool UOpenMotionLibrary::TwoBoneIK(
    FVector  RootPosition,
    float    UpperLength,
    float    LowerLength,
    FVector  TargetPosition,
    FVector  PoleVector,
    FVector& OutRoot,
    FVector& OutMid,
    FVector& OutEnd)
{
    OutRoot = RootPosition;
    OutEnd = TargetPosition;

    float DistToTarget = FVector::Dist(RootPosition, TargetPosition);
    float MaxReach = UpperLength + LowerLength;

    // Clamp target if unreachable
    bool bReachable = (DistToTarget <= MaxReach);
    if (!bReachable)
    {
        FVector Dir = (TargetPosition - RootPosition).GetSafeNormal();
        OutEnd = RootPosition + Dir * MaxReach;
        DistToTarget = MaxReach;
    }

    // Cosine rule to find the elbow angle
    // c² = a² + b² - 2ab·cos(C)  →  cos(C) = (a² + b² - c²) / 2ab
    float A = UpperLength;
    float B = LowerLength;
    float C = FMath::Clamp(DistToTarget, KINDA_SMALL_NUMBER, MaxReach);

    float CosAngle = FMath::Clamp(
        (A * A + C * C - B * B) / (2.f * A * C), -1.f, 1.f);
    float Angle = FMath::Acos(CosAngle); // radians

    // Direction from root to target
    FVector RootToTarget = (OutEnd - RootPosition).GetSafeNormal();

    // Pole vector determines which way the elbow bends
    FVector PoleDir = (PoleVector - RootPosition);
    PoleDir = (PoleDir - RootToTarget *
        FVector::DotProduct(PoleDir, RootToTarget)).GetSafeNormal();

    // Rotate RootToTarget by Angle about the axis perpendicular to both
    // RootToTarget and PoleDir — this gives us the upper arm direction
    FVector RotationAxis = FVector::CrossProduct(RootToTarget, PoleDir);
    if (RotationAxis.SizeSquared() < KINDA_SMALL_NUMBER)
    {
        RotationAxis = FVector::CrossProduct(
            RootToTarget, FVector::UpVector);
    }
    RotationAxis.Normalize();

    FQuat Rot(RotationAxis, -Angle);
    FVector UpperDir = Rot.RotateVector(RootToTarget);

    OutMid = RootPosition + UpperDir * UpperLength;

    return bReachable;
}