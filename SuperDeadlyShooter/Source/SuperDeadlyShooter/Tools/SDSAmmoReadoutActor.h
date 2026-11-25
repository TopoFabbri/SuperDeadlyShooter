#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SDSAmmoReadoutActor.generated.h"

class ASDSPlayerCharacter;
class USDSWeaponDataAsset;
class USDSWeaponEquipmentComponent;
class USceneComponent;
class UTextRenderComponent;

/**
 * In-world 3D ammo readout actor that binds to the local player's weapon equipment component
 * and displays active weapon name, ammo count, and reload status.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSAmmoReadoutActor : public AActor
{
	GENERATED_BODY()

public:
	ASDSAmmoReadoutActor();

	/** Updates ReadoutText based on bound player character's weapon state. */
	UFUNCTION(BlueprintCallable, Category = "Ammo Readout")
	void RefreshDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ammo Readout")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ammo Readout")
	TObjectPtr<UTextRenderComponent> ReadoutText;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void TryBindToPlayer();

	UFUNCTION()
	void HandleAmmoChanged(FGameplayTag SlotTag, int32 CurrentClip, int32 CurrentReserve, int32 ClipSize);

	UFUNCTION()
	void HandleReloadStateChanged(bool bIsReloading, float ReloadDuration);

	UFUNCTION()
	void HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData);

	TWeakObjectPtr<ASDSPlayerCharacter> BoundPlayerCharacter;
	TWeakObjectPtr<USDSWeaponEquipmentComponent> BoundWeaponComponent;
	FTimerHandle BindRetryTimerHandle;
};
