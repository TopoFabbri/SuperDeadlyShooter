#include "Camera/SDSCameraComponent.h"

#include "Core/SDSDeveloperSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/PlayerCameraManager.h"

USDSCameraComponent::USDSCameraComponent()
{
	bUsePawnControlRotation = true;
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
	SetCameraPerspective(Profile->PerspectiveMode);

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

void USDSCameraComponent::SetCameraPerspective(ESDSCameraPerspective NewPerspective)
{
	const USDSCameraProfileDataAsset* Profile = GetEffectiveProfile();
	const bool bChanged = (CurrentPerspective != NewPerspective);
	CurrentPerspective = NewPerspective;

	if (USpringArmComponent* Boom = Cast<USpringArmComponent>(GetAttachParent()))
	{
		if (NewPerspective == ESDSCameraPerspective::FirstPerson)
		{
			Boom->TargetArmLength = 0.f;
			Boom->SocketOffset = FVector::ZeroVector;
			Boom->bEnableCameraLag = false;
			SetRelativeLocation(Profile ? Profile->CameraOffset : FVector(0.f, 0.f, 64.f));
		}
		else
		{
			Boom->TargetArmLength = Profile ? Profile->TargetArmLength : 260.f;
			Boom->SocketOffset = Profile ? Profile->SocketOffset : FVector(0.f, 55.f, 45.f);
			Boom->bEnableCameraLag = true;
			Boom->CameraLagSpeed = Profile ? Profile->CameraLagSpeed : 12.f;
			SetRelativeLocation(FVector::ZeroVector);
		}
	}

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
	SetCameraPerspective(Next);
}

float USDSCameraComponent::GetLookSensitivity() const
{
	const USDSCameraProfileDataAsset* Profile = GetEffectiveProfile();
	return Profile ? Profile->LookSensitivity : 1.0f;
}
