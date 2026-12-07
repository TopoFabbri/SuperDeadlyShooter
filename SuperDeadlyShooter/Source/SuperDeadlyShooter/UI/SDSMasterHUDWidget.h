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

struct FSDSWeaponFireResult;

/**
 * Master HUD Widget base class for SuperDeadlyShooter.
 * Visual layout is authored in Blueprint (WBP_MasterHUD) using BindWidget / BindWidgetOptional.
 * Displays Health (bottom-left), Weapon/Ammo/Reload (bottom-right),
 * Objective/Key status (top-left), Kill Counter (top-right),
 * embedded Crosshair/Interaction widget (center), plus optional extensibility hooks.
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
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USDSCrosshairInteractionWidget> CrosshairWidget;

	// Bottom-Left: Health
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthValueText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ArchetypeText;

	// Bottom-Right: Weapon & Ammo
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> WeaponNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AmmoCountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReloadStateText;

	// Top-Left: Objective / Key
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ObjectiveStatusText;

	// Top-Right: Kill Counter
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> KillCounterText;

	// HUD Icons
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> KeyStatusIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> KillCounterIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> HealthIcon;

	// Optional extensibility hooks
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SideArmSlotHookText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InventoryItemSlotHookText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AlertToastHookText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SurvivalTimerHookText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FPSText;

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

	UFUNCTION()
	void HandleAimStateChanged(bool bIsAiming);

	UFUNCTION()
	void HandleWeaponFired(USDSWeaponDataAsset* WeaponData, const FSDSWeaponFireResult& FireResult);

	UFUNCTION()
	void HandleInputHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId);

	bool IsUsingGamepad() const;

	void UpdateHealthDisplay(float CurrentHealth, float MaxHealth);
	void UpdateArchetypeDisplay(const USDSCharacterArchetypeDataAsset* Archetype);
	void UpdateAmmoDisplay(int32 CurrentClip, int32 CurrentReserve);
	void UpdateWeaponSlotDisplays();
	void UpdateObjectiveDisplay(bool bHasKey);
	void UpdateKillCounterDisplay(int32 KillCount);
	void UpdateCurrentObjectDisplay(USDSInventoryItemDataAsset* NewItem, int32 NewIndex, int32 TotalCount);
	void UpdateSurvivalTimerDisplay(float RemainingSeconds, bool bTimerCompleted);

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
	TWeakObjectPtr<USDSInventoryItemDataAsset> LastObjectItem;
	int32 LastObjectIndex = -1;
	int32 LastObjectCount = 0;

	float FPSAccumulatedTime = 0.0f;
	int32 FPSAccumulatedFrames = 0;
};
