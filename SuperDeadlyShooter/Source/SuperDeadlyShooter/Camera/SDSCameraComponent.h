#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "Camera/SDSCameraProfileDataAsset.h"
#include "SDSCameraComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSDSCameraPerspectiveChanged, ESDSCameraPerspective, NewPerspective);

/**
 * Data-driven camera component supporting First-Person (default) and
 * Third-Person perspective hooks configured via USDSCameraProfileDataAsset.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSCameraComponent : public UCameraComponent
{
	GENERATED_BODY()

public:
	USDSCameraComponent();

	/** Profile driving FOV, offsets, pitch clamps, and perspective mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	TObjectPtr<USDSCameraProfileDataAsset> CameraProfile;

	/** Broadcast whenever the active camera perspective changes. */
	UPROPERTY(BlueprintAssignable, Category = "Camera")
	FOnSDSCameraPerspectiveChanged OnCameraPerspectiveChanged;

	/** Apply the active CameraProfile (or CDO defaults if unassigned). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ApplyCameraProfile();

	/** Switch to a specific camera perspective (FPS or TPS hook). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetCameraPerspective(ESDSCameraPerspective NewPerspective, bool bInstant = false);

	/** Toggle between FirstPerson and ThirdPerson. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleCameraPerspective();

	/** Swap between right and left shoulder in ThirdPerson. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SwapShoulder();

	/** Set whether the camera is over the right shoulder (true) or left shoulder (false). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetRightShoulder(bool bInRightShoulder);

	UFUNCTION(BlueprintPure, Category = "Camera")
	bool IsRightShoulder() const { return bIsRightShoulder; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetShoulderSign() const { return bIsRightShoulder ? 1.f : -1.f; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	ESDSCameraPerspective GetCurrentPerspective() const { return CurrentPerspective; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetLookSensitivity() const;

	/** Set aiming down sights (ADS) state and optional per-weapon FOV override (0 = use profile multiplier). */
	UFUNCTION(BlueprintCallable, Category = "Camera|ADS")
	void SetAiming(bool bInAiming, float InWeaponADSFOVOverride = 0.f);

	UFUNCTION(BlueprintPure, Category = "Camera|ADS")
	bool IsAiming() const { return bIsAiming; }

	const USDSCameraProfileDataAsset* GetEffectiveProfile() const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateTargetCameraOffsets(bool bInstant);

	UPROPERTY(VisibleInstanceOnly, Category = "Camera")
	ESDSCameraPerspective CurrentPerspective = ESDSCameraPerspective::FirstPerson;

	UPROPERTY(VisibleInstanceOnly, Category = "Camera")
	bool bIsRightShoulder = true;

	UPROPERTY(VisibleInstanceOnly, Category = "Camera|ADS")
	bool bIsAiming = false;

	float TargetFOVGoal = 90.f;
	float WeaponADSFOVOverride = 0.f;

	float TargetArmLengthGoal = 0.f;
	FVector TargetSocketOffsetGoal = FVector::ZeroVector;
	FVector TargetRelativeLocationGoal = FVector(0.f, 0.f, 64.f);
};
