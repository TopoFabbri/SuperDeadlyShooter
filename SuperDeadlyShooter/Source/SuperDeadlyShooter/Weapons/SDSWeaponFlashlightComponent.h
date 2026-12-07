// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "SDSWeaponFlashlightComponent.generated.h"

class UAbilitySystemComponent;
class USoundBase;
class USDSDamageHandlerComponent;
class USDSWeaponDataAsset;
class USDSWeaponEquipmentComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSDSFlashlightStateChanged, bool, bIsFlashlightOn);

/**
 * Tracks dark zone overlap state with turn-off hysteresis and drives the weapon flashlight
 * state based on dark zone presence, owner alive state, and active weapon config.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SUPERDEADLYSHOOTER_API USDSWeaponFlashlightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USDSWeaponFlashlightComponent();

	/** Delay in seconds before turning off the flashlight after exiting all dark zones. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight", meta = (ClampMin = "0.0"))
	float TurnOffDelaySeconds = 0.15f;

	/** Optional sound played when the flashlight turns on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Audio")
	TObjectPtr<USoundBase> ToggleOnSound;

	/** Optional sound played when the flashlight turns off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flashlight|Audio")
	TObjectPtr<USoundBase> ToggleOffSound;

	/** Broadcast whenever the flashlight state changes. */
	UPROPERTY(BlueprintAssignable, Category = "Flashlight")
	FOnSDSFlashlightStateChanged OnFlashlightStateChanged;

	/** Registers that the owner has entered a dark zone volume. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void NotifyEnteredDarkZone(AActor* ZoneSource);

	/** Registers that the owner has exited a dark zone volume. */
	UFUNCTION(BlueprintCallable, Category = "Flashlight")
	void NotifyExitedDarkZone(AActor* ZoneSource);

	/** Returns true if the flashlight is currently on. */
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsFlashlightOn() const { return bIsFlashlightOn; }

	/** Returns true if the owner is currently inside at least one valid dark zone. */
	UFUNCTION(BlueprintPure, Category = "Flashlight")
	bool IsInDarkZone() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void PruneStaleDarkZones();
	void EvaluateFlashlightState();
	void ApplyFlashlightState(bool bNewState);

	UFUNCTION()
	void HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData);

	UFUNCTION()
	void HandleCharacterDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag);

	TSet<TWeakObjectPtr<AActor>> ActiveDarkZones;
	FTimerHandle TurnOffTimerHandle;
	bool bIsFlashlightOn = false;
	bool bIsOwnerDead = false;

	UPROPERTY(Transient)
	TObjectPtr<USDSWeaponDataAsset> CachedActiveWeapon;

	TWeakObjectPtr<USDSWeaponEquipmentComponent> CachedEquipmentComponent;
	TWeakObjectPtr<USDSDamageHandlerComponent> CachedDamageHandlerComponent;
	TWeakObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;
};
