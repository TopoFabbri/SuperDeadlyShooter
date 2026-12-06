#include "Camera/SDSCameraComponent.h"

#include "Core/SDSDeveloperSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/PlayerCameraManager.h"

USDSCameraComponent::USDSCameraComponent()
{
	bUsePawnControlRotation = true;
	PrimaryComponentTick.bCanEverTick = true;
}

void USDSCameraComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplyCameraProfile();
}

const USDSCameraProfileDataAsset* USDSCameraComponent::GetEffectiveProfile() const
{
	if (CameraProfile)
	{
		return CameraProfile.Get();
	}

	if (const USDSDeveloperSettings* Settings = USDSDeveloperSettings::Get())
	{
		if (Settings->DefaultCameraProfile.IsValid())
		{
			return Settings->DefaultCameraProfile.Get();
		}
		if (!Settings->DefaultCameraProfile.IsNull())
		{
			return Settings->DefaultCameraProfile.LoadSynchronous();
		}
	}

	return GetDefault<USDSCameraProfileDataAsset>();
}

void USDSCameraComponent::ApplyCameraProfile()
{
	const USDSCameraProfileDataAsset* Profile = GetEffectiveProfile();
	if (!Profile)
	{
		return;
	}

	SetFieldOfView(Profile->FOV);
	SetCameraPerspective(Profile->PerspectiveMode, true);

	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		if (APlayerController* PC = Cast<APlayerController>(OwnerPawn->GetController()))
		{
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->ViewPitchMin = Profile->PitchClampMin;
				PC->PlayerCameraManager->ViewPitchMax = Profile->PitchClampMax;
			}
		}
	}
}

void USDSCameraComponent::SetCameraPerspective(ESDSCameraPerspective NewPerspective, bool bInstant)
{
	const bool bChanged = (CurrentPerspective != NewPerspective);
	CurrentPerspective = NewPerspective;

	UpdateTargetCameraOffsets(bInstant);

	if (bChanged)
	{
		OnCameraPerspectiveChanged.Broadcast(CurrentPerspective);
	}
}

void USDSCameraComponent::ToggleCameraPerspective()
{
	const ESDSCameraPerspective Next = (CurrentPerspective == ESDSCameraPerspective::FirstPerson)
		? ESDSCameraPerspective::ThirdPerson
		: ESDSCameraPerspective::FirstPerson;
	SetCameraPerspective(Next, false);
}

void USDSCameraComponent::SwapShoulder()
{
	SetRightShoulder(!bIsRightShoulder);
}

void USDSCameraComponent::SetRightShoulder(bool bInRightShoulder)
{
	if (bIsRightShoulder == bInRightShoulder)
	{
		return;
	}

	bIsRightShoulder = bInRightShoulder;
	UpdateTargetCameraOffsets(false);
}

void USDSCameraComponent::SetAiming(bool bInAiming, float InWeaponADSFOVOverride)
{
	if (bIsAiming == bInAiming && FMath::IsNearlyEqual(WeaponADSFOVOverride, InWeaponADSFOVOverride))
	{
		return;
	}

	bIsAiming = bInAiming;
	WeaponADSFOVOverride = InWeaponADSFOVOverride;
	UpdateTargetCameraOffsets(false);
}

void USDSCameraComponent::UpdateTargetCameraOffsets(bool bInstant)
{
	const USDSCameraProfileDataAsset* Profile = GetEffectiveProfile();
	USpringArmComponent* Boom = Cast<USpringArmComponent>(GetAttachParent());

	const float BaseFOV = Profile ? Profile->FOV : 90.f;
	if (bIsAiming)
	{
		if (WeaponADSFOVOverride > 0.f)
		{
			TargetFOVGoal = WeaponADSFOVOverride;
		}
		else
		{
			const float Multiplier = Profile ? Profile->ADSFOVMultiplier : 0.75f;
			TargetFOVGoal = BaseFOV * Multiplier;
		}
	}
	else
	{
		TargetFOVGoal = BaseFOV;
	}

	if (bInstant)
	{
		SetFieldOfView(TargetFOVGoal);
	}

	if (CurrentPerspective == ESDSCameraPerspective::FirstPerson)
	{
		TargetArmLengthGoal = 0.f;
		TargetSocketOffsetGoal = FVector::ZeroVector;
		TargetRelativeLocationGoal = Profile ? Profile->CameraOffset : FVector(0.f, 0.f, 64.f);

		if (Boom)
		{
			Boom->bEnableCameraLag = false;
			if (bInstant)
			{
				Boom->TargetArmLength = TargetArmLengthGoal;
				Boom->SocketOffset = TargetSocketOffsetGoal;
			}
		}

		if (bInstant)
		{
			SetRelativeLocation(TargetRelativeLocationGoal);
		}
	}
	else
	{
		const FVector BaseSocketOffset = bIsAiming
			? (Profile ? Profile->ADSSocketOffset : FVector(0.f, 55.f, 15.f))
			: (Profile ? Profile->SocketOffset : FVector(0.f, 55.f, 45.f));
		TargetArmLengthGoal = bIsAiming
			? (Profile ? Profile->ADSTargetArmLength : 150.f)
			: (Profile ? Profile->TargetArmLength : 260.f);
		TargetSocketOffsetGoal = FVector(BaseSocketOffset.X, BaseSocketOffset.Y * GetShoulderSign(), BaseSocketOffset.Z);
		TargetRelativeLocationGoal = FVector::ZeroVector;

		if (Boom)
		{
			Boom->bEnableCameraLag = true;
			Boom->CameraLagSpeed = Profile ? Profile->CameraLagSpeed : 12.f;
			Boom->ProbeSize = Profile ? Profile->SpringArmProbeSize : 12.f;
			Boom->bDoCollisionTest = Profile ? Profile->bDoCollisionTest : true;

			if (bInstant)
			{
				Boom->TargetArmLength = TargetArmLengthGoal;
				Boom->SocketOffset = TargetSocketOffsetGoal;
			}
		}

		if (bInstant)
		{
			SetRelativeLocation(TargetRelativeLocationGoal);
		}
	}
}

void USDSCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const USDSCameraProfileDataAsset* Profile = GetEffectiveProfile();
	const float BlendSpeed = Profile ? Profile->PerspectiveBlendSpeed : 10.f;
	const float ADSBlendSpeed = Profile ? Profile->ADSBlendSpeed : 12.f;

	if (!FMath::IsNearlyEqual(FieldOfView, TargetFOVGoal, 0.05f))
	{
		SetFieldOfView(FMath::FInterpTo(FieldOfView, TargetFOVGoal, DeltaTime, ADSBlendSpeed));
	}
	else if (!FMath::IsNearlyEqual(FieldOfView, TargetFOVGoal))
	{
		SetFieldOfView(TargetFOVGoal);
	}

	if (USpringArmComponent* Boom = Cast<USpringArmComponent>(GetAttachParent()))
	{
		if (!FMath::IsNearlyEqual(Boom->TargetArmLength, TargetArmLengthGoal, 0.1f))
		{
			Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, TargetArmLengthGoal, DeltaTime, BlendSpeed);
		}
		else
		{
			Boom->TargetArmLength = TargetArmLengthGoal;
		}

		if (!Boom->SocketOffset.Equals(TargetSocketOffsetGoal, 0.1f))
		{
			Boom->SocketOffset = FMath::VInterpTo(Boom->SocketOffset, TargetSocketOffsetGoal, DeltaTime, BlendSpeed);
		}
		else
		{
			Boom->SocketOffset = TargetSocketOffsetGoal;
		}
	}

	const FVector CurrentRelLoc = GetRelativeLocation();
	if (!CurrentRelLoc.Equals(TargetRelativeLocationGoal, 0.1f))
	{
		SetRelativeLocation(FMath::VInterpTo(CurrentRelLoc, TargetRelativeLocationGoal, DeltaTime, BlendSpeed));
	}
	else
	{
		SetRelativeLocation(TargetRelativeLocationGoal);
	}
}

float USDSCameraComponent::GetLookSensitivity() const
{
	const USDSCameraProfileDataAsset* Profile = GetEffectiveProfile();
	return Profile ? Profile->LookSensitivity : 1.0f;
}
