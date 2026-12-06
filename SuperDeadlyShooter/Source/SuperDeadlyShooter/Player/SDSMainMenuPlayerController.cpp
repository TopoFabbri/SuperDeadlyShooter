#include "Player/SDSMainMenuPlayerController.h"

#include "UI/SDSMainMenuWidget.h"

ASDSMainMenuPlayerController::ASDSMainMenuPlayerController()
{
	bShowMouseCursor = true;
	MainMenuWidgetClass = USDSMainMenuWidget::StaticClass();
}

void ASDSMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (!MainMenuWidget && MainMenuWidgetClass)
	{
		MainMenuWidget = CreateWidget<USDSMainMenuWidget>(this, MainMenuWidgetClass);
		if (MainMenuWidget)
		{
			MainMenuWidget->AddToViewport(0);
		}
	}

	FInputModeUIOnly InputMode;
	if (MainMenuWidget)
	{
		InputMode.SetWidgetToFocus(MainMenuWidget->TakeWidget());
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}
