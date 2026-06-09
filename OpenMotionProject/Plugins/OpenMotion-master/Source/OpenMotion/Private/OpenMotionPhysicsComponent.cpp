// Copyright OpenMotion. MIT License.
#include "OpenMotionPhysicsComponent.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "OpenMotion.h"

UOpenMotionPhysicsComponent::UOpenMotionPhysicsComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UOpenMotionPhysicsComponent::BeginPlay()
{
    Super::BeginPlay();

    // Auto-discover mesh on the owner if not already set
    if (!TargetMesh && GetOwner())
    {
        TargetMesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
    }

    EnsurePhysicalAnimComponent();
    if (TargetMesh && PhysicalAnimComponent)
    {
        PhysicalAnimComponent->SetSkeletalMeshComponent(TargetMesh);
    }
}

void UOpenMotionPhysicsComponent::SetTargetMesh(USkeletalMeshComponent* InMesh)
{
    TargetMesh = InMesh;
    EnsurePhysicalAnimComponent();
    if (PhysicalAnimComponent)
    {
        PhysicalAnimComponent->SetSkeletalMeshComponent(TargetMesh);
    }
}

void UOpenMotionPhysicsComponent::ApplyProfile(EPhysicsAnimProfile Profile,
                                                FName RootBoneName)
{
    if (!TargetMesh || !PhysicalAnimComponent)
    {
        UE_LOG(OpenMotionLog, Warning,
            TEXT("UOpenMotionPhysicsComponent::ApplyProfile — "
                 "no target mesh set."));
        return;
    }

    switch (Profile)
    {
    case EPhysicsAnimProfile::FullyAnimated:
        DisableAll();
        break;

    case EPhysicsAnimProfile::FullRagdoll:
    {
        // Strong physics, very weak animation guidance
        FPhysicalAnimationData Data = MakeData(0.02f, false);
        PhysicalAnimComponent->ApplyPhysicalAnimationSettingsBelow(
            NAME_None, Data, true);
        TargetMesh->SetAllBodiesBelowSimulatePhysics(NAME_None, true, true);
        break;
    }

    case EPhysicsAnimProfile::PartialFromBone:
        if (RootBoneName != NAME_None)
        {
            FPhysicalAnimationData Data = MakeData(1.f, false);
            PhysicalAnimComponent->ApplyPhysicalAnimationSettingsBelow(
                RootBoneName, Data, true);
            TargetMesh->SetAllBodiesBelowSimulatePhysics(
                RootBoneName, true, true);
        }
        break;

    case EPhysicsAnimProfile::SecondaryMotion:
    {
        // Light physics — follows animation closely but adds natural lag
        FPhysicalAnimationData Data = MakeData(0.3f, true);
        PhysicalAnimComponent->ApplyPhysicalAnimationSettingsBelow(
            NAME_None, Data, true);
        TargetMesh->SetAllBodiesBelowSimulatePhysics(NAME_None, true, true);
        break;
    }
    }
}

void UOpenMotionPhysicsComponent::SetBonePhysicsSettings(
    const FOpenMotionBonePhysicsSettings& Settings)
{
    if (!PhysicalAnimComponent) return;

    FPhysicalAnimationData Data;
    Data.bIsLocalSimulation          = Settings.bIsLocalSimulation;
    Data.OrientationStrength         = Settings.OrientationStrength;
    Data.AngularVelocityStrength     = Settings.AngularVelocityStrength;
    Data.PositionStrength            = Settings.PositionStrength;
    Data.VelocityStrength            = Settings.VelocityStrength;
    Data.MaxLinearForce              = Settings.MaxLinearForce;
    Data.MaxAngularForce             = Settings.MaxAngularForce;

    PhysicalAnimComponent->ApplyPhysicalAnimationSettings(
        Settings.BoneName, Data);
}

void UOpenMotionPhysicsComponent::SetBoneBlendWeight(FName BoneName,
                                                      float Weight)
{
    if (!PhysicalAnimComponent) return;

    Weight = FMath::Clamp(Weight, 0.f, 1.f);
    FPhysicalAnimationData Data = MakeData(Weight, false);
    PhysicalAnimComponent->ApplyPhysicalAnimationSettings(BoneName, Data);

    if (TargetMesh)
    {
        TargetMesh->SetAllBodiesBelowSimulatePhysics(
            BoneName, Weight > KINDA_SMALL_NUMBER, false);
    }
}

void UOpenMotionPhysicsComponent::SetSimulateBelow(FName BoneName,
                                                    bool bSimulate,
                                                    bool bIncludeSelf)
{
    if (!TargetMesh) return;
    TargetMesh->SetAllBodiesBelowSimulatePhysics(
        BoneName, bSimulate, bIncludeSelf);
}

void UOpenMotionPhysicsComponent::DisableAll()
{
    if (TargetMesh)
    {
        TargetMesh->SetAllBodiesSimulatePhysics(false);
        TargetMesh->SetSimulatePhysics(false);
    }
    if (PhysicalAnimComponent)
    {
        // Apply zero-strength data to suppress any residual forces
        FPhysicalAnimationData ZeroData;
        ZeroData.OrientationStrength     = 0.f;
        ZeroData.AngularVelocityStrength = 0.f;
        ZeroData.PositionStrength        = 0.f;
        ZeroData.VelocityStrength        = 0.f;
        PhysicalAnimComponent->ApplyPhysicalAnimationSettingsBelow(
            NAME_None, ZeroData, true);
    }
}

void UOpenMotionPhysicsComponent::EnsurePhysicalAnimComponent()
{
    if (PhysicalAnimComponent) return;
    AActor* Owner = GetOwner();
    if (!Owner) return;

    PhysicalAnimComponent =
        Owner->FindComponentByClass<UPhysicalAnimationComponent>();

    if (!PhysicalAnimComponent)
    {
        PhysicalAnimComponent =
            NewObject<UPhysicalAnimationComponent>(Owner);
        PhysicalAnimComponent->RegisterComponent();
    }
}

FPhysicalAnimationData UOpenMotionPhysicsComponent::MakeData(
    float StrengthScale, bool bLocalSim) const
{
    FPhysicalAnimationData Data;
    Data.bIsLocalSimulation      = bLocalSim;
    Data.OrientationStrength     = DefaultOrientationStrength  * StrengthScale;
    Data.AngularVelocityStrength = DefaultAngularVelocityStrength * StrengthScale;
    Data.PositionStrength        = DefaultPositionStrength     * StrengthScale;
    Data.VelocityStrength        = DefaultVelocityStrength     * StrengthScale;
    Data.MaxLinearForce          = 0.f;
    Data.MaxAngularForce         = 0.f;
    return Data;
}