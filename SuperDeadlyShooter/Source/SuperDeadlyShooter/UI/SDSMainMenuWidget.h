#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SDSMainMenuWidget.generated.h"

class UBorder;
class UButton;
class USDSCharacterArchetypeDataAsset;
class UTextBlock;
class UWidgetSwitcher;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnMainMenuSettingsOpenedSignature);

/**
 * Programmatic UMG Main Menu widget with Main Menu, Archetype Select, and Settings views.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Menu|UI")
	FSDSOnMainMenuSettingsOpenedSignature OnSettingsOpened;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void LoadArchetypeOptions();
	void SelectArchetypeIndex(int32 NewIndex);
	void RefreshArchetypeSelectionVisuals();

	UFUNCTION()
	void HandleStartGameClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleSelectBobClicked();

	UFUNCTION()
	void HandleSelectScoutClicked();

	UFUNCTION()
	void HandleSelectHeavyClicked();

	UFUNCTION()
	void HandleLaunchPurgatoryClicked();

	UFUNCTION()
	void HandleBackToMainMenuClicked();

	UPROPERTY()
	TObjectPtr<UWidgetSwitcher> MainWidgetSwitcher;

	// View 0: Main Menu buttons
	UPROPERTY()
	TObjectPtr<UButton> StartGameButton;

	UPROPERTY()
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY()
	TObjectPtr<UButton> QuitButton;

	// View 1: Archetype Select
	UPROPERTY()
	TArray<TObjectPtr<USDSCharacterArchetypeDataAsset>> ArchetypeOptions;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> ArchetypeCardBorders;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> ArchetypeSelectButtons;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> ArchetypeNameTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> ArchetypeStatsTexts;

	UPROPERTY()
	TObjectPtr<UButton> LaunchPurgatoryButton;

	UPROPERTY()
	TObjectPtr<UButton> ArchetypeBackButton;

	// View 2: Settings Hook
	UPROPERTY()
	TObjectPtr<UButton> SettingsBackButton;

	int32 SelectedArchetypeIndex = 0;
};
