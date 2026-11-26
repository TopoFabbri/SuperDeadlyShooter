#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SDSPickupDataAsset.generated.h"

class USoundBase;
class UStaticMesh;

/**
 * Designer-configurable DataAsset defining a proximity auto-pickup item (Health or Ammo).
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSPickupDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup")
	FText PickupName = FText::FromString(TEXT("Pickup"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup", meta = (Categories = "Pickup.Type"))
	FGameplayTag PickupTypeTag;

	/** HP restored (for Health) or reserve ammo added (for Ammo types). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "1.0"))
	float Value = 25.0f;

	/** Default probability [0..1] used by loot tables unless overridden per entry. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Loot", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DropProbability = 0.5f;

	/** Proximity sphere radius (in cm) within which the player automatically collects this pickup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Behavior", meta = (ClampMin = "30.0"))
	float ProximityRadius = 140.0f;

	/** Optional display mesh; falls back to an engine primitive shape if unset. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Visuals")
	TObjectPtr<UStaticMesh> DisplayMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Visuals")
	FLinearColor TintColor = FLinearColor(0.2f, 0.9f, 0.3f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Visuals")
	FVector MeshScale = FVector(0.45f, 0.45f, 0.45f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Visuals", meta = (ClampMin = "0.0"))
	float BobAmplitude = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Visuals", meta = (ClampMin = "0.0"))
	float BobFrequency = 2.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Visuals")
	float RotationSpeedDegPerSec = 90.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pickup|Audio")
	TObjectPtr<USoundBase> PickupSound;

	/** Creates a transient +50 HP green Health Pack preset for runtime or verification arena use. */
	UFUNCTION(BlueprintCallable, Category = "Pickup|Presets")
	static USDSPickupDataAsset* CreateDefaultHealthPackPreset(UObject* Outer);

	/** Creates a transient +15 Main Arm Ammo blue preset for runtime or verification arena use. */
	UFUNCTION(BlueprintCallable, Category = "Pickup|Presets")
	static USDSPickupDataAsset* CreateDefaultMainArmAmmoPreset(UObject* Outer);

	/** Creates a transient +12 Side Arm Ammo cyan preset (S16 extensibility hook). */
	UFUNCTION(BlueprintCallable, Category = "Pickup|Presets")
	static USDSPickupDataAsset* CreateDefaultSideArmAmmoPreset(UObject* Outer);
};
