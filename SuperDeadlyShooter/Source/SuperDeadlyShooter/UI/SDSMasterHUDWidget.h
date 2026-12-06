#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "SDSMasterHUDWidget.generated.h"

class ASDSDestinyDoor;
class ASDSPlayerCharacter;
class ASuperDeadlyShooterGameModeBase;
class UAbilitySystemComponent;
class UImage;
class UProgressBar;
class USDSAttributeSet;
class USDSCharacterArchetypeDataAsset;
class USDSCrosshairInteractionWidget;
class USDSInteractionScannerComponent;
class USDSInventoryComponent;
class USDSInventoryItemDataAsset;
class USDSWeaponDataAsset;
class USDSWeaponEquipmentComponent;
class UTextBlock;

/**
 * Programmatic Master HUD Widget for SuperDeadlyShooter.
 * Displays Health (bottom-left), Weapon/Ammo/Reload (bottom-right),
 * Objective/Key status (top-left), Kill Counter (top-right),
 * embedded Crosshair/Interaction widget (center), plus collapsed extensibility hooks.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSMasterHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void BindToPlayer(ASDSPlayerCharacter* InPlayer);

	UFUNCTION(BlueprintPure, Category = "HUD")
	USDSCrosshairInteractionWidget* GetCrosshairWidget() const { return CrosshairWidget; }

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ShowAlertToast(const FText& Message, const FLinearColor& Color = FLinearColor(1.0f, 0.25f, 0.25f, 1.0f), float DurationSeconds = 3.0f);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandleHealthChanged(float OldValue, float NewValue, float MaxHealth);

	UFUNCTION()
	void HandleAmmoChanged(FGameplayTag SlotTag, int32 CurrentClip, int32 CurrentReserve, int32 ClipSize);

	UFUNCTION()
	void HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData);

	UFUNCTION()
	void HandleReloadStateChanged(bool bIsReloading, float ReloadDuration);

	UFUNCTION()
	void HandleKillCountChanged(int32 NewKillCount);

	void HandleKeyTagChanged(const FGameplayTag Tag, int32 NewCount);

	UFUNCTION()
	void HandleCurrentObjectChanged(USDSInventoryItemDataAsset* NewItem, int32 NewIndex, int32 TotalCount);

	UFUNCTION()
	void HandleInteractionFeedback(const FText& FeedbackText);

	UFUNCTION()
	void HandleSurvivalTimerUpdated(float RemainingSeconds, bool bTimerCompleted);

	UFUNCTION()
	void HandleArchetypeApplied(USDSCharacterArchetypeDataAsset* AppliedArchetype);

	void UpdateHealthDisplay(float CurrentHealth, float MaxHealth);
	void UpdateArchetypeDisplay(const USDSCharacterArchetypeDataAsset* Archetype);
	void UpdateAmmoDisplay(int32 CurrentClip, int32 CurrentReserve);
	void UpdateWeaponSlotDisplays();
	void UpdateObjectiveDisplay(bool bHasKey);
	void UpdateKillCounterDisplay(int32 KillCount);
	void UpdateCurrentObjectDisplay(USDSInventoryItemDataAsset* NewItem, int32 NewIndex, int32 TotalCount);
	void UpdateSurvivalTimerDisplay(float RemainingSeconds, bool bTimerCompleted);

	UPROPERTY()
	TObjectPtr<USDSCrosshairInteractionWidget> CrosshairWidget;

	// Bottom-Left: Health
	UPROPERTY()
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> HealthValueText;

	UPROPERTY()
	TObjectPtr<UTextBlock> ArchetypeText;

	// Bottom-Right: Weapon & Ammo
	UPROPERTY()
	TObjectPtr<UTextBlock> WeaponNameText;

	UPROPERTY()
	TObjectPtr<UTextBlock> AmmoCountText;

	UPROPERTY()
	TObjectPtr<UTextBlock> ReloadStateText;

	// Top-Left: Objective / Key
	UPROPERTY()
	TObjectPtr<UTextBlock> ObjectiveStatusText;

	// Top-Right: Kill Counter
	UPROPERTY()
	TObjectPtr<UTextBlock> KillCounterText;

	// HUD Icons
	UPROPERTY()
	TObjectPtr<UImage> KeyStatusIcon;

	UPROPERTY()
	TObjectPtr<UImage> KillCounterIcon;

	UPROPERTY()
	TObjectPtr<UImage> HealthIcon;

	// Collapsed-by-default extensibility hooks
	UPROPERTY()
	TObjectPtr<UTextBlock> SideArmSlotHookText;

	UPROPERTY()
	TObjectPtr<UTextBlock> InventoryItemSlotHookText;

	UPROPERTY()
	TObjectPtr<UTextBlock> AlertToastHookText;

	UPROPERTY()
	TObjectPtr<UTextBlock> SurvivalTimerHookText;

	TWeakObjectPtr<USDSAttributeSet> BoundAttributeSet;
	TWeakObjectPtr<ASDSPlayerCharacter> BoundPlayerCharacter;
	TWeakObjectPtr<USDSWeaponEquipmentComponent> BoundWeaponComp;
	TWeakObjectPtr<USDSInventoryComponent> BoundInventoryComp;
	TWeakObjectPtr<USDSInteractionScannerComponent> BoundScannerComp;
	TWeakObjectPtr<ASuperDeadlyShooterGameModeBase> BoundGameMode;
	TWeakObjectPtr<ASDSDestinyDoor> BoundDestinyDoor;
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
	FDelegateHandle KeyTagDelegateHandle;
	FTimerHandle AlertToastTimerHandle;
};
