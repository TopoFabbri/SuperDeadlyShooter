#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SDSMainMenuPlayerController.generated.h"

class USDSMainMenuWidget;

/**
 * PlayerController for L_MainMenu: creates USDSMainMenuWidget and enables UI-only cursor input.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API ASDSMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASDSMainMenuPlayerController();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<USDSMainMenuWidget> MainMenuWidgetClass;

private:
	UPROPERTY()
	TObjectPtr<USDSMainMenuWidget> MainMenuWidget;
};
