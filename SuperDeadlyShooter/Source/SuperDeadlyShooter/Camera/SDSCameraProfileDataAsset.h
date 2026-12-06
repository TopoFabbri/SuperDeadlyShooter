// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SDSCameraProfileDataAsset.generated.h"

/**
 * Camera Perspective Mode enumeration.
 */
UENUM(BlueprintType)
enum class ESDSCameraPerspective : uint8
{
	FirstPerson UMETA(DisplayName = "First Person"),
	ThirdPerson UMETA(DisplayName = "Third Person")
};

/**
 * USDSCameraProfileDataAsset
 * Data asset holding camera configuration settings such as FOV, offset, pitch clamps, sensitivity, and third person spring arm settings.
 */
UCLASS(BlueprintType, Blueprintable)
class SUPERDEADLYSHOOTER_API USDSCameraProfileDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	USDSCameraProfileDataAsset();

	/** Current camera perspective mode (First Person or Third Person). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	ESDSCameraPerspective PerspectiveMode;

	/** Field of View (FOV) for the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "45.0", ClampMax = "120.0"))
	float FOV;

	/** Camera local offset relative to the character root / camera boom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	FVector CameraOffset;

	/** Minimum pitch angle clamp for looking down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "-90.0", ClampMax = "0.0"))
	float PitchClampMin;

	/** Maximum pitch angle clamp for looking up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float PitchClampMax;

	/** Mouse / controller look sensitivity multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float LookSensitivity;

	/** Target arm length for third-person spring arm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ThirdPerson", meta = (EditCondition = "PerspectiveMode == ESDSCameraPerspective::ThirdPerson", ClampMin = "50.0", ClampMax = "1000.0"))
	float TargetArmLength;

	/** Socket offset for third-person spring arm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ThirdPerson", meta = (EditCondition = "PerspectiveMode == ESDSCameraPerspective::ThirdPerson"))
	FVector SocketOffset;

	/** Camera lag speed for smooth third-person movement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ThirdPerson", meta = (EditCondition = "PerspectiveMode == ESDSCameraPerspective::ThirdPerson", ClampMin = "0.0", ClampMax = "50.0"))
	float CameraLagSpeed;

	/** Interpolation speed when blending between FPS and TPS perspectives or swapping shoulders. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float PerspectiveBlendSpeed;

	/** Spring arm collision probe radius for third-person camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ThirdPerson", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float SpringArmProbeSize;

	/** Enable spring arm collision test in third-person to prevent clipping through walls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ThirdPerson")
	bool bDoCollisionTest;

	/** FOV multiplier applied while aiming down sights (ADS). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ADS", meta = (ClampMin = "0.3", ClampMax = "1.0"))
	float ADSFOVMultiplier;

	/** Interpolation speed when blending FOV into and out of ADS. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ADS", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float ADSBlendSpeed;

	/** Target arm length for third-person spring arm while aiming down sights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ADS", meta = (ClampMin = "50.0", ClampMax = "1000.0"))
	float ADSTargetArmLength;

	/** Socket offset for third-person spring arm while aiming down sights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera|ADS")
	FVector ADSSocketOffset;
};
