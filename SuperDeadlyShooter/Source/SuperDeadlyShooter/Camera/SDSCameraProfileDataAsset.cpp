// Copyright Epic Games, Inc. All Rights Reserved.

#include "SDSCameraProfileDataAsset.h"

USDSCameraProfileDataAsset::USDSCameraProfileDataAsset()
	: PerspectiveMode(ESDSCameraPerspective::FirstPerson)
	, FOV(90.f)
	, CameraOffset(FVector(0.f, 0.f, 64.f))
	, PitchClampMin(-85.f)
	, PitchClampMax(85.f)
	, LookSensitivity(1.0f)
	, TargetArmLength(260.f)
	, SocketOffset(FVector(0.f, 55.f, 45.f))
	, CameraLagSpeed(12.f)
	, PerspectiveBlendSpeed(10.f)
	, SpringArmProbeSize(12.f)
	, bDoCollisionTest(true)
	, ADSFOVMultiplier(0.75f)
	, ADSBlendSpeed(12.0f)
	, ADSTargetArmLength(150.0f)
	, ADSSocketOffset(FVector(0.f, 55.f, 15.f))
{
}
