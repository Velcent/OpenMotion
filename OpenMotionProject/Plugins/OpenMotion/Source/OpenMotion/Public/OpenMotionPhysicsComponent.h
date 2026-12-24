// Copyright OpenMotion. MIT License.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"  // defines FPhysicalAnimationData
#include "OpenMotionPhysicsComponent.generated.h"

class UPhysicalAnimationComponent;
class USkeletalMeshComponent;

/**
 * Per-bone physics blend settings.
 * OrientationStrength / AngularVelocityStrength control how strongly
 * the physics tries to match the animated rotation.
 * PositionStrength / VelocityStrength do the same for translation.
 * Setting MaxLinearForce / MaxAngularForce to 0 means unlimited.
 */
USTRUCT(BlueprintType)
struct OPENMOTION_API FOpenMotionBonePhysicsSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
    FName BoneName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics",
              meta = (ClampMin = "0.0"))
    float OrientationStrength = 1000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics",
              meta = (ClampMin = "0.0"))
    float AngularVelocityStrength = 100.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics",
              meta = (ClampMin = "0.0"))
    float PositionStrength = 1000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics",
              meta = (ClampMin = "0.0"))
    float VelocityStrength = 100.f;

    /** Max force applied. 0 = unlimited. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics",
              meta = (ClampMin = "0.0"))
    float MaxLinearForce = 0.f;

    /** Max torque applied. 0 = unlimited. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics",
              meta = (ClampMin = "0.0"))
    float MaxAngularForce = 0.f;

    /** True = forces are applied in bone-local space. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
    bool bIsLocalSimulation = false;
};


/**
 * Preset profiles for common use-cases.
 */
UENUM(BlueprintType)
enum class EPhysicsAnimProfile : uint8
{
    /** Bones follow animation exactly — no physics. */
    FullyAnimated        UMETA(DisplayName = "Fully Animated"),
    /** Full ragdoll — animation provides no guidance. */
    FullRagdoll          UMETA(DisplayName = "Full Ragdoll"),
    /** Physics applies only to bones below the specified root bone. */
    PartialFromBone      UMETA(DisplayName = "Partial From Bone"),
    /** Light secondary motion overlay — slight physical jiggle. */
    SecondaryMotion      UMETA(DisplayName = "Secondary Motion")
};


/**
 * UOpenMotionPhysicsComponent
 *
 * Wraps UPhysicalAnimationComponent with a higher-level API:
 * - Apply preset profiles in one call
 * - Set per-bone blend strengths from Blueprint
 * - Blend between animated IK output and physics simulation
 *
 * Attach to the same Actor as the USkeletalMeshComponent you want to drive.
 */
UCLASS(ClassGroup=(OpenMotion), meta=(BlueprintSpawnableComponent))
class OPENMOTION_API UOpenMotionPhysicsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UOpenMotionPhysicsComponent();

    virtual void BeginPlay() override;

    // -----------------------------------------------------------------------
    // Setup
    // -----------------------------------------------------------------------

    /**
     * Point this component at the skeletal mesh to drive.
     * Must be called before applying any profile.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Physics")
    void SetTargetMesh(USkeletalMeshComponent* InMesh);

    /**
     * Apply a preset physics profile.
     * @param Profile       Which preset to apply.
     * @param RootBoneName  Only used by PartialFromBone — the topmost bone
     *                      that will be simulated.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Physics")
    void ApplyProfile(EPhysicsAnimProfile Profile,
                      FName RootBoneName = NAME_None);

    // -----------------------------------------------------------------------
    // Per-bone control
    // -----------------------------------------------------------------------

    /** Apply custom physics settings to a specific bone. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Physics")
    void SetBonePhysicsSettings(const FOpenMotionBonePhysicsSettings& Settings);

    /**
     * Quick strength setter — scales all four strength values uniformly
     * for the given bone.  0 = fully animated, 1 = default strengths.
     */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Physics")
    void SetBoneBlendWeight(FName BoneName, float Weight);

    /** Enable / disable physics simulation on a bone and its children. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Physics")
    void SetSimulateBelow(FName BoneName, bool bSimulate,
                          bool bIncludeSelf = true);

    /** Disable all physics and return the mesh to fully animated. */
    UFUNCTION(BlueprintCallable, Category = "OpenMotion|Physics")
    void DisableAll();

    // -----------------------------------------------------------------------
    // State
    // -----------------------------------------------------------------------

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|Physics")
    USkeletalMeshComponent* TargetMesh = nullptr;

    UPROPERTY(BlueprintReadOnly, Category = "OpenMotion|Physics")
    UPhysicalAnimationComponent* PhysicalAnimComponent = nullptr;

    /** Default strength values used by SetBoneBlendWeight(). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenMotion|Physics")
    float DefaultOrientationStrength = 1000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenMotion|Physics")
    float DefaultAngularVelocityStrength = 100.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenMotion|Physics")
    float DefaultPositionStrength = 1000.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenMotion|Physics")
    float DefaultVelocityStrength = 100.f;

private:
    void EnsurePhysicalAnimComponent();
    FPhysicalAnimationData MakeData(float StrengthScale,
                                    bool bLocalSim) const;
};