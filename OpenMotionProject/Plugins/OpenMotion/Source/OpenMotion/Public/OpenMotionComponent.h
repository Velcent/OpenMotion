// Copyright (c) Name 2020

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

//

#include "OpenMotionComponent.generated.h"


USTRUCT(BlueprintType)
struct FWorldTransforms
{
	GENERATED_USTRUCT_BODY()

		// any non-UPROPERTY() struct vars are not replicated

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform HeadEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftHandEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightHandEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform Component;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform Shoulder;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftUpperArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftLowerArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightUpperArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightLowerArm;
};


USTRUCT(BlueprintType)
struct FShoulderTransforms
{
	GENERATED_USTRUCT_BODY()

		UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform HeadEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftHandEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightHandEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform Shoulder;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftUpperArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftLowerArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightUpperArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightLowerArm;
};

USTRUCT(BlueprintType)
struct FComponentTransforms
{
	GENERATED_USTRUCT_BODY()

		UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform HeadEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftHandEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightHandEffector;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform Shoulder;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftClavicle;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightClavicle;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftUpperArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LeftLowerArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightUpperArm;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform RightLowerArm;
};


USTRUCT(BlueprintType)
struct FTransformSettings
{
	GENERATED_USTRUCT_BODY()

		UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		bool DrawDebug = true;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float UpperArmsDistance = 30.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float DistinctShoulderRotationMultiplier = 60.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float DistinctShoulderRotationLimit = 45.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float ClavicleOffset = 90.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float ElbowBaseOffsetAngle = 30.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float ElbowYDistanceStart = 0.2f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float ElbowYWeight = 130.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float ElbowHandRotSpeed = 15.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float HeadHandAngleLimit = 50.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float HeadHandAngleOkSpan = 80.f;
};


USTRUCT(BlueprintType)
struct FCharacterSettings
{
	GENERATED_USTRUCT_BODY()

		UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform CharacterBaseTransform;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float ArmLength = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float LowerArmLength = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float UpperArmLength = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float LeftElbowHandAngle = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float RightElbowHandAngle = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float LeftHeadHandAngle = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float RightHeadHandAngle = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		float HeadHandAngleLimitDot = 0.f;
};


USTRUCT(BlueprintType)
struct FArmTransforms
{
	GENERATED_USTRUCT_BODY()

		UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform UpperArmTransform;
	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
		FTransform LowerArmTransform;

	FArmTransforms()
	{
		UpperArmTransform = FTransform();
		LowerArmTransform = FTransform();
	}

	FArmTransforms(FTransform UpperArm, FTransform LowerArm)
	{
		UpperArmTransform = UpperArm;
		LowerArmTransform = LowerArm;
	}
};


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class OPENMOTION_API UOpenMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UOpenMotionComponent();

	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
	FWorldTransforms WorldTransforms;
	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
	FShoulderTransforms ShoulderTransforms;
	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
	FComponentTransforms ComponentTransforms;
	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
	FTransformSettings TransformSettings;
	UPROPERTY(BlueprintReadWrite, Category = "OpenMotion")
	FCharacterSettings CharacterSettings;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void CustomTick(USkeletalMeshComponent* OwnerMesh);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void ConvertTransforms();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void SetCharacterTransforms(FTransform LeftHandEffector, FTransform RightHandEffector, FTransform HeadEffector, FTransform ComponentTransform);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void SetShoulder();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void SetLeftUpperArm();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void SetRightUpperArm();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void ResetUpperArmsLocation(USkeletalMeshComponent* OwnerMesh);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void SolveArms();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void DebugDraw();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		void Calibrate(float CharacterHeight);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FTransform RotateUpperArm(bool bIsLeftArm, FVector HandLocation);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FArmTransforms SetElbowBasePosition(bool bIsLeftArm, FVector UpperArmLocation, FVector HandLocation);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		float RotateElbowByHandPosition(bool bIsLeftArm, FVector HandLocation);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		float RotateElbowByHandRotation(FTransform LowerArmLocation, FRotator HandRotation);

	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		float CosineRule(float AdjacentA, float AdjacentB, float Opposite);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FArmTransforms RotateElbow(bool bIsLeftArm, float Angle, FArmTransforms UpperAndLowerArms, FVector HandLocation);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		float SafeguardAngle(float Current, float Last, float Threshold);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FTransform RotatePointAroundPivot(FTransform Point, FTransform Pivot, FRotator Delta);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FVector GetDebugValues();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		float GetHeadHandAngle(float LastAngle, FVector HandLocation, FVector HandHeadDelta);
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FTransform GetBaseCharTransform();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FRotator GetShoulderRotationFromHead();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FRotator GetShoulderRotationFromHands();
	UFUNCTION(BlueprintCallable, Category = "OpenMotion")
		FRotator FindBetweenNormals(FVector A, FVector B);
};
