#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Endings/SDSEndingConfigurationDataAsset.h"
#include "SDSEndingScreenWidget.generated.h"

class UBorder;
class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnRestartRunRequestedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSDSOnMainMenuRequestedSignature);

/**
 * Full-screen narrative ending modal displaying the evaluated FSDSEndingTier,
 * Agent Pool role subtitle, final kill count, wrapped narrative lore, and [RESTART RUN].
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSEndingScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ending|UI")
	void SetEndingData(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount);

	UPROPERTY(BlueprintAssignable, Category = "Ending|UI")
	FSDSOnRestartRunRequestedSignature OnRestartRunRequested;

	UPROPERTY(BlueprintAssignable, Category = "Ending|UI")
	FSDSOnMainMenuRequestedSignature OnMainMenuRequested;

	UFUNCTION(BlueprintCallable, Category = "Ending|UI")
	void FocusDefaultWidget();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> AccentBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EndingTitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RoleSubtitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> KillCountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NarrativeLoreText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> MainMenuButton;

private:
	UFUNCTION()
	void HandleRestartButtonClicked();

	UFUNCTION()
	void HandleMainMenuButtonClicked();
};
