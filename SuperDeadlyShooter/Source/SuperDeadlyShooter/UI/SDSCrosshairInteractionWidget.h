#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SDSCrosshairInteractionWidget.generated.h"

class UBorder;
class USDSInteractionScannerComponent;
class UTextBlock;

/**
 * Renders the center crosshair reticle and dynamically shows/hides the upper-right
 * interactable object name and [E] action hint.
 */
UCLASS(Blueprintable)
class SUPERDEADLYSHOOTER_API USDSCrosshairInteractionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Interaction|UI")
	void BindToScanner(USDSInteractionScannerComponent* InScanner);

	UFUNCTION(BlueprintCallable, Category = "Interaction|UI")
	void UpdateInteractionPrompt(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt);

	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	void SetAimingState(bool bInAiming);

	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	void TriggerFireBloom(float BloomAmount = 0.35f);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandleFocusedInteractableChanged(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt);

	UFUNCTION()
	void HandleInteractionFeedback(const FText& FeedbackText);

	UFUNCTION()
	void HandleInputHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId);

	bool IsUsingGamepad() const;
	void ClearInteractionFeedback();

	UPROPERTY()
	TObjectPtr<UBorder> CrosshairReticle;

	UPROPERTY()
	TObjectPtr<UTextBlock> InteractionPromptText;

	UPROPERTY()
	TObjectPtr<UTextBlock> InteractionFeedbackText;

	FTimerHandle FeedbackClearTimerHandle;

	TWeakObjectPtr<USDSInteractionScannerComponent> BoundScanner;

	bool bLastHasTarget = false;
	FText LastDisplayName;
	FText LastActionPrompt;

	float TargetBaseScale = 1.0f;
	float CurrentReticleScale = 1.0f;
	float CurrentBloomOffset = 0.0f;
};
