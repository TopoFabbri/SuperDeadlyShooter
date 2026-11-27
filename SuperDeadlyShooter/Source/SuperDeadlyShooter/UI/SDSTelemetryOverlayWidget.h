#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "SDSTelemetryOverlayWidget.generated.h"

class UTextBlock;

/**
 * USDSTelemetryOverlayWidget
 *
 * On-screen Performance & Rubric Telemetry Overlay (toggled via F9).
 * Displays live smoothed FPS (verifying >= 30 FPS, targeting > 60 FPS)
 * and the latest USDSProjectValidatorSubsystem Rubric Audit result.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSTelemetryOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Telemetry")
	void RefreshAuditReport();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UTextBlock> HeaderText;

	UPROPERTY()
	TObjectPtr<UTextBlock> FPSText;

	UPROPERTY()
	TObjectPtr<UTextBlock> AuditText;

	UPROPERTY()
	TObjectPtr<UTextBlock> DetailsText;

	float SmoothedFPS = 60.0f;
	float RefreshTimer = 0.0f;
};
