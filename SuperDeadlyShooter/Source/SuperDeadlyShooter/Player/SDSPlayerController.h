#pragma once

#include "CoreMinimal.h"
#include "Endings/SDSEndingConfigurationDataAsset.h"
#include "GameFramework/PlayerController.h"
#include "SDSPlayerController.generated.h"

class USDSEndingScreenWidget;
class USDSMasterHUDWidget;
class USDSPauseMenuWidget;
class USDSTelemetryOverlayWidget;
class USDSTouchControlsWidget;

/**
 * PlayerController for SuperDeadlyShooter.
 * Automatically registers the Enhanced Input Mapping Context and applies
 * GameOnly input mode + camera pitch limits on possess/begin play.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASDSPlayerController();

	UFUNCTION(BlueprintCallable, Category = "UI|Ending")
	void RestartCurrentRun();

	UFUNCTION(BlueprintCallable, Category = "UI|Ending")
	void ReturnToMainMenu();

	UFUNCTION(BlueprintCallable, Category = "UI|Telemetry")
	void ToggleTelemetryOverlay();

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void TogglePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void SetPauseMenuOpen(bool bOpen);

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<USDSMasterHUDWidget> MasterHUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<USDSEndingScreenWidget> EndingScreenWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<USDSTelemetryOverlayWidget> TelemetryOverlayWidgetClass;

private:
	void RegisterPlayerInputContext();
	void EnsureMasterHUDWidget(APawn* InPawn);
	void BindGameModeDelegates();

	UFUNCTION()
	void HandleEndingEvaluated(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount);

	UFUNCTION()
	void HandlePauseResumeRequested();

	UPROPERTY()
	TObjectPtr<USDSMasterHUDWidget> MasterHUDWidget;

	UPROPERTY()
	TObjectPtr<USDSTouchControlsWidget> TouchControlsWidget;

	UPROPERTY()
	TObjectPtr<USDSPauseMenuWidget> PauseMenuWidget;

	UPROPERTY()
	TObjectPtr<USDSEndingScreenWidget> EndingScreenWidget;

	UPROPERTY()
	TObjectPtr<USDSTelemetryOverlayWidget> TelemetryOverlayWidget;

	bool bIsPauseMenuOpen = false;
};
