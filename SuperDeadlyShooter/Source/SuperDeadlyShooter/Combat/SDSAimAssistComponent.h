#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SDSAimAssistComponent.generated.h"

class ASDSEnemyCharacter;

UENUM(BlueprintType)
enum class ESDSAimInputDevice : uint8
{
	MouseKeyboard,
	Gamepad,
	Touch
};

/**
 * Provides controller-rotation Aim Assist (friction slowdown, rotational magnetism,
 * and ADS snap) for Gamepad and Touch input, reading configuration from USDSGameUserSettings.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSAimAssistComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSAimAssistComponent();

	UFUNCTION(BlueprintCallable, Category = "Aim Assist")
	void SetActiveInputDevice(ESDSAimInputDevice NewDevice);

	UFUNCTION(BlueprintPure, Category = "Aim Assist")
	ESDSAimInputDevice GetActiveInputDevice() const { return ActiveInputDevice; }

	UFUNCTION(BlueprintCallable, Category = "Aim Assist")
	void OnAimStateChanged(bool bIsAiming);

	/** Returns sensitivity multiplier in [MinFrictionMultiplier..1.0f]; 1.0f when inactive or no target. */
	UFUNCTION(BlueprintPure, Category = "Aim Assist")
	float GetFrictionMultiplier() const;

	/** Returns per-frame rotational pull toward the best target while player provides look input. */
	UFUNCTION(BlueprintCallable, Category = "Aim Assist")
	FRotator ComputeMagnetismDelta(float DeltaSeconds, const FVector2D& LookInput);

	/** Returns per-frame clamped rotational delta during an active ADS snap blend. */
	UFUNCTION(BlueprintCallable, Category = "Aim Assist")
	FRotator ConsumeADSSnapDelta(float DeltaSeconds);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|Targeting", meta = (ClampMin = "100.0"))
	float MaxAssistRange = 3500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|Targeting", meta = (ClampMin = "1.0", ClampMax = "45.0"))
	float OuterConeHalfAngleDeg = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|Targeting", meta = (ClampMin = "0.5", ClampMax = "20.0"))
	float InnerConeHalfAngleDeg = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|Friction", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float MinFrictionMultiplier = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|Magnetism", meta = (ClampMin = "0.0"))
	float MagnetismDegreesPerSecond = 28.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|ADS Snap", meta = (ClampMin = "1.0", ClampMax = "45.0"))
	float ADSSnapConeHalfAngleDeg = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|ADS Snap", meta = (ClampMin = "0.01"))
	float ADSSnapDuration = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aim Assist|ADS Snap", meta = (ClampMin = "0.5"))
	float ADSSnapMaxDegreesPerFrame = 8.0f;

private:
	bool IsAimAssistActive(float& OutStrength) const;
	bool GetPlayerView(FVector& OutViewLoc, FRotator& OutViewRot) const;
	ASDSEnemyCharacter* FindBestTarget(float MaxConeHalfAngleDeg, FVector& OutAimPoint, float& OutAngleDeg) const;
	FVector GetEnemyAimPoint(const ASDSEnemyCharacter* Enemy) const;

	ESDSAimInputDevice ActiveInputDevice = ESDSAimInputDevice::MouseKeyboard;
	TWeakObjectPtr<ASDSEnemyCharacter> ADSSnapTarget;
	float ADSSnapTimeRemaining = 0.0f;
};
