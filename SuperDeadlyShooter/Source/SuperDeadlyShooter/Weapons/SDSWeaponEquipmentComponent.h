// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Weapons/SDSWeaponFireBehavior.h"
#include "SDSWeaponEquipmentComponent.generated.h"

class UAbilitySystemComponent;
class UNiagaraSystem;
class USoundBase;
class USDSWeaponDataAsset;

/**
 * Runtime ammo and asset state for an equipped weapon slot.
 */
USTRUCT(BlueprintType)
struct SUPERDEADLYSHOOTER_API FSDSWeaponSlotState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|State")
	TObjectPtr<USDSWeaponDataAsset> WeaponData = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|State")
	int32 CurrentClipAmmo = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Weapon|State")
	int32 CurrentReserveAmmo = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FSDSOnAmmoChangedSignature,
	FGameplayTag, SlotTag,
	int32, CurrentClip,
	int32, CurrentReserve,
	int32, ClipSize
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnWeaponFiredSignature,
	USDSWeaponDataAsset*, WeaponData,
	const FSDSWeaponFireResult&, FireResult
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnReloadStateChangedSignature,
	bool, bIsReloading,
	float, ReloadDuration
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FSDSOnActiveWeaponChangedSignature,
	FGameplayTag, NewSlotTag,
	USDSWeaponDataAsset*, NewWeaponData
);

/**
 * Modular weapon equipment component supporting multi-slot weapons (MainArm / SideArm),
 * clip & reserve ammo tracking, fire rate cooldowns, automatic firing, and GAS-tagged reloads.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSWeaponEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSWeaponEquipmentComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Defaults")
	TObjectPtr<USDSWeaponDataAsset> DefaultMainArmWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Defaults")
	TObjectPtr<USDSWeaponDataAsset> DefaultSideArmWeapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Defaults")
	bool bAutoEquipDefaultOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|VFX")
	TObjectPtr<UNiagaraSystem> MuzzleFlashVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> DefaultFireSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> DefaultReloadSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> DefaultEmptySound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> DefaultEquipSound;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Events")
	FSDSOnAmmoChangedSignature OnAmmoChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Events")
	FSDSOnWeaponFiredSignature OnWeaponFired;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Events")
	FSDSOnReloadStateChangedSignature OnReloadStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapon|Events")
	FSDSOnActiveWeaponChangedSignature OnActiveWeaponChanged;

	/** Equips WeaponData into its configured slot and optionally switches active control to that slot. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Equipment")
	void EquipWeapon(USDSWeaponDataAsset* WeaponData, bool bSwitchToSlot = true);

	/** Switches the active weapon to the requested slot tag if a weapon is equipped there. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Equipment")
	bool SwitchToSlot(FGameplayTag SlotTag);

	/** Begins firing the active weapon (and starts automatic fire timer if bAutomaticFire is enabled). */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Combat")
	void StartFire();

	/** Stops firing and clears any active automatic fire timer. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Combat")
	void StopFire();

	/** Begins reloading the active weapon if clip is not full and reserve ammo is available. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Combat")
	void StartReload();

	/** Adds reserve ammo to the specified slot, clamped to AmmoCapacity. Returns the actual amount added. */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Ammo")
	int32 AddReserveAmmo(FGameplayTag SlotTag, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	USDSWeaponDataAsset* GetActiveWeaponData() const;

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	FGameplayTag GetActiveSlotTag() const { return ActiveSlotTag; }

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	int32 GetCurrentClipAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	int32 GetCurrentReserveAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	int32 GetActiveClipSize() const;

	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	bool IsReloading() const { return bIsReloading; }

	/** Looks up the equipped state for a specific weapon slot tag. */
	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	bool GetSlotState(FGameplayTag SlotTag, FSDSWeaponSlotState& OutState) const;

	/** Returns the weapon data equipped in the specified slot tag, or nullptr if empty. */
	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	USDSWeaponDataAsset* GetWeaponInSlot(FGameplayTag SlotTag) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void TryFireOnce();
	void FinishReload();
	void CancelReload();

	UAbilitySystemComponent* ResolveOwnerAbilitySystemComponent() const;
	FSDSWeaponSlotState* GetActiveSlotState();
	const FSDSWeaponSlotState* GetActiveSlotState() const;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon|State")
	TMap<FGameplayTag, FSDSWeaponSlotState> WeaponSlots;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon|State")
	FGameplayTag ActiveSlotTag;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon|State")
	bool bIsReloading = false;

private:
	bool bWantsToFire = false;
	double LastFireTimeSeconds = -1000.0;
	FTimerHandle AutoFireTimerHandle;
	FTimerHandle ReloadTimerHandle;
};
