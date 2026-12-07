#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SDSMainMenuWidget.generated.h"

class UButton;
class USDSCharacterArchetypeDataAsset;
class USDSSettingsMenuWidget;
class UTextBlock;
class UWidgetSwitcher;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnMainMenuSettingsOpenedSignature);

/**
 * UMG Main Menu widget with Main Menu, Archetype Select, and Settings views.
 * Visual layout is authored in WBP_MainMenu and bound via BindWidget properties.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Menu|UI")
	FSDSOnMainMenuSettingsOpenedSignature OnSettingsOpened;

	UFUNCTION(BlueprintCallable, Category = "Menu|UI")
	void FocusDefaultWidget();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> MenuSwitcher;

	// View 0: Main Menu buttons
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> StartGameButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> QuitButton;

	// View 1: Archetype Select buttons & labels
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> BobButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> ScoutButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> HeavyButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> BobNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> BobStatsText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoutNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoutStatsText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> HeavyNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> HeavyStatsText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedArchetypeSummaryText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> LaunchButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> ArchetypeBackButton;

	// View 2: Settings Hook
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<USDSSettingsMenuWidget> SettingsMenuWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> SettingsBackButton;

private:
	void LoadArchetypeOptions();
	void PopulateArchetypeCards();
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
	TArray<TObjectPtr<USDSCharacterArchetypeDataAsset>> ArchetypeOptions;

	int32 SelectedArchetypeIndex = 0;
};
