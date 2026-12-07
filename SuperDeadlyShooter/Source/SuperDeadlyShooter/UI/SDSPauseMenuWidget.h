#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SDSPauseMenuWidget.generated.h"

class UButton;
class USDSSettingsMenuWidget;
class UVerticalBox;
class UWidgetSwitcher;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnPauseResumeRequestedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnPauseRestartRequestedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnPauseMainMenuRequestedSignature);

/**
 * Procedural UMG Pause Menu modal (Resume, Settings, Restart Run, Main Menu).
 * Wrapped in USafeZone with touch-friendly button sizes.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Pause|UI")
	FSDSOnPauseResumeRequestedSignature OnResumeRequested;

	UPROPERTY(BlueprintAssignable, Category = "Pause|UI")
	FSDSOnPauseRestartRequestedSignature OnRestartRequested;

	UPROPERTY(BlueprintAssignable, Category = "Pause|UI")
	FSDSOnPauseMainMenuRequestedSignature OnMainMenuRequested;

	UFUNCTION(BlueprintCallable, Category = "Pause|UI")
	void ResetToMainPauseView();

	UFUNCTION(BlueprintCallable, Category = "Pause|UI")
	void FocusDefaultWidget();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UButton* CreateMenuButton(UVerticalBox* ParentBox, const FName& Name, const FString& Label);

	UFUNCTION()
	void HandleResumeClicked();
	UFUNCTION()
	void HandleSettingsClicked();
	UFUNCTION()
	void HandleRestartClicked();
	UFUNCTION()
	void HandleMainMenuClicked();
	UFUNCTION()
	void HandleSettingsBackClicked();

	UPROPERTY()
	TObjectPtr<UWidgetSwitcher> PauseSwitcher;

	UPROPERTY()
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY()
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY()
	TObjectPtr<UButton> RestartButton;

	UPROPERTY()
	TObjectPtr<UButton> MainMenuButton;

	UPROPERTY()
	TObjectPtr<USDSSettingsMenuWidget> SettingsMenuWidget;
};
