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
	void SetCameraPerspective(ESDSCameraPerspective NewPerspective);

	/** Toggle between FirstPerson and ThirdPerson. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleCameraPerspective();

	UFUNCTION(BlueprintPure, Category = "Camera")
	ESDSCameraPerspective GetCurrentPerspective() const { return CurrentPerspective; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetLookSensitivity() const;

	const USDSCameraProfileDataAsset* GetEffectiveProfile() const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Camera")
	ESDSCameraPerspective CurrentPerspective = ESDSCameraPerspective::FirstPerson;
};
