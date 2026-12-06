// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "SDSWeaponDataAsset.generated.h"

class UStaticMesh;
class USoundBase;
class USDSWeaponFireBehavior;

/**
 * Data asset defining weapon stats, gameplay tags, ammo capacity, and firing behavior.
 */
UCLASS(BlueprintType)
class SUPERDEADLYSHOOTER_API USDSWeaponDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	USDSWeaponDataAsset();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Identity")
	FText WeaponName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Identity")
	FGameplayTag SlotTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat")
	FGameplayTag DamageTypeTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat")
	float Damage = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ammo")
	int32 ClipSize = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ammo")
	int32 AmmoCapacity = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat")
	float FireRate = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat")
	bool bAutomaticFire = true;

	/** Spread multiplier applied while aiming down sights (ADS). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ADSSpreadMultiplier = 0.35f;

	/** Optional per-weapon ADS FOV override (0 = use camera profile ADSFOVMultiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat", meta = (ClampMin = "0.0", ClampMax = "120.0"))
	float ADSFOVOverride = 0.f;

	/** Movement speed multiplier applied while aiming down sights (ADS). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Combat", meta = (ClampMin = "0.2", ClampMax = "1.0"))
	float ADSMovementSpeedMultiplier = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ammo")
	float ReloadDuration = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ammo")
	bool bAutoReloadOnEmpty = true;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Weapon|Behavior")
	TObjectPtr<USDSWeaponFireBehavior> FireBehavior;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Visuals")
	TObjectPtr<UStaticMesh> WeaponMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> ReloadSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> EmptySound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> EquipSound;

	/** Creates a runtime preset configured as the default Purgatory Assault Rifle. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Presets")
	static USDSWeaponDataAsset* CreateDefaultMainRiflePreset(UObject* Outer);

	/** Creates a runtime preset configured as the Bouncing Grenade Launcher. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Presets")
	static USDSWeaponDataAsset* CreateDefaultGrenadeLauncherPreset(UObject* Outer);

	/** Creates a runtime preset configured as the Purgatory Shotgun (multi-pellet). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Presets")
	static USDSWeaponDataAsset* CreateDefaultShotgunPreset(UObject* Outer);

	/** Creates a runtime preset configured as the Purgatory Sidearm Pistol (Weapon.Slot.SideArm). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Presets")
	static USDSWeaponDataAsset* CreateDefaultSideArmPistolPreset(UObject* Outer);
};
