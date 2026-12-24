#include "FKSolver.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "OpenMotion.h"

int32 UFKSolver::AddBone(FName BoneName, int32 ParentIndex,
                         const FTransform& LocalTransform)
{
    FFKBone Bone;
    Bone.BoneName           = BoneName;
    Bone.ParentIndex        = ParentIndex;
    Bone.LocalTransform     = LocalTransform;
    Bone.ComponentTransform = FTransform::Identity;
    return Bones.Add(Bone);
}

void UFKSolver::InitFromSkeletalMesh(USkinnedMeshComponent* MeshComponent)
{
    if (!MeshComponent)
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("UFKSolver::InitFromSkeletalMesh — null mesh component."));
        return;
    }

    // UE5: GetSkinnedAsset() replaces the deprecated ->SkeletalMesh property
    USkeletalMesh* SkelMesh =
        Cast<USkeletalMesh>(MeshComponent->GetSkinnedAsset());
    if (!SkelMesh)
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("UFKSolver::InitFromSkeletalMesh — component has no skeletal mesh asset."));
        return;
    }

    Reset();

    const FReferenceSkeleton& RefSkel = SkelMesh->GetRefSkeleton();
    const TArray<FTransform>&  RefPose = RefSkel.GetRefBonePose();

    for (int32 i = 0; i < RefSkel.GetNum(); ++i)
    {
        FFKBone Bone;
        Bone.BoneName       = RefSkel.GetBoneName(i);
        Bone.ParentIndex    = RefSkel.GetParentIndex(i);
        Bone.LocalTransform = RefPose[i];
        Bones.Add(Bone);
    }

    Solve();
}

void UFKSolver::Reset()
{
    Bones.Empty();
}

void UFKSolver::SetLocalTransformByIndex(int32 BoneIndex,
                                         const FTransform& LocalTransform)
{
    if (!Bones.IsValidIndex(BoneIndex))
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("UFKSolver::SetLocalTransformByIndex — index %d out of range (%d bones)."),
            BoneIndex, Bones.Num());
        return;
    }
    Bones[BoneIndex].LocalTransform = LocalTransform;
}

bool UFKSolver::SetLocalTransformByName(FName BoneName,
                                        const FTransform& LocalTransform)
{
    const int32 Index = FindBoneIndex(BoneName);
    if (Index == INDEX_NONE) return false;
    Bones[Index].LocalTransform = LocalTransform;
    return true;
}

bool UFKSolver::SetLocalRotationByName(FName BoneName, const FRotator& Rotation)
{
    const int32 Index = FindBoneIndex(BoneName);
    if (Index == INDEX_NONE) return false;
    Bones[Index].LocalTransform.SetRotation(Rotation.Quaternion());
    return true;
}

void UFKSolver::Solve()
{
    for (int32 i = 0; i < Bones.Num(); ++i)
    {
        FFKBone& Bone = Bones[i];
        if (Bone.ParentIndex < 0)
        {
            Bone.ComponentTransform = Bone.LocalTransform;
        }
        else if (Bones.IsValidIndex(Bone.ParentIndex))
        {
            Bone.ComponentTransform =
                Bone.LocalTransform * Bones[Bone.ParentIndex].ComponentTransform;
        }
        else
        {
            UE_LOG(OpenMotionLog, Warning,
                TEXT("UFKSolver::Solve — bone '%s' has invalid parent index %d."),
                *Bone.BoneName.ToString(), Bone.ParentIndex);
            Bone.ComponentTransform = Bone.LocalTransform;
        }
    }
}

FTransform UFKSolver::GetComponentTransformByIndex(int32 BoneIndex) const
{
    if (!Bones.IsValidIndex(BoneIndex)) return FTransform::Identity;
    return Bones[BoneIndex].ComponentTransform;
}

FTransform UFKSolver::GetComponentTransformByName(FName BoneName) const
{
    const int32 Index = FindBoneIndex(BoneName);
    return (Index != INDEX_NONE) ? Bones[Index].ComponentTransform : FTransform::Identity;
}

int32 UFKSolver::FindBoneIndex(FName BoneName) const
{
    for (int32 i = 0; i < Bones.Num(); ++i)
    {
        if (Bones[i].BoneName == BoneName) return i;
    }
    return INDEX_NONE;
}

void UFKSolver::ApplyToMesh(UPoseableMeshComponent* PoseableMesh)
{
    if (!PoseableMesh)
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("UFKSolver::ApplyToMesh — null PoseableMeshComponent. "
                 "Note: USkeletalMeshComponent does not support direct bone writes; "
                 "use UPoseableMeshComponent or drive via an AnimInstance."));
        return;
    }

    for (const FFKBone& Bone : Bones)
    {
        PoseableMesh->SetBoneTransformByName(
            Bone.BoneName,
            Bone.ComponentTransform,
            EBoneSpaces::ComponentSpace);
    }
}