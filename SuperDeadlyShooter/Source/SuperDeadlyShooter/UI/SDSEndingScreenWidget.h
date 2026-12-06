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

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandleRestartButtonClicked();

	UFUNCTION()
	void HandleMainMenuButtonClicked();

	UPROPERTY()
	TObjectPtr<UBorder> AccentBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> EndingTitleText;

	UPROPERTY()
	TObjectPtr<UTextBlock> RoleSubtitleText;

	UPROPERTY()
	TObjectPtr<UTextBlock> KillCountText;

	UPROPERTY()
	TObjectPtr<UTextBlock> NarrativeLoreText;

	UPROPERTY()
	TObjectPtr<UButton> RestartButton;

	UPROPERTY()
	TObjectPtr<UButton> MainMenuButton;
};
