#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SDSPlayerController.generated.h"

class USDSCrosshairInteractionWidget;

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

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<USDSCrosshairInteractionWidget> CrosshairWidgetClass;

private:
	void RegisterPlayerInputContext();
	void EnsureCrosshairWidget(APawn* InPawn);

	UPROPERTY()
	TObjectPtr<USDSCrosshairInteractionWidget> CrosshairWidget;
};
