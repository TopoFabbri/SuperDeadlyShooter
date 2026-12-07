#include "Player/SDSMainMenuPlayerController.h"

#include "UI/SDSMainMenuWidget.h"
#include "UObject/SoftObjectPath.h"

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

	if (!MainMenuWidgetClass || MainMenuWidgetClass == USDSMainMenuWidget::StaticClass())
	{
		static const FSoftClassPath DefaultMainMenuWidgetPath(TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu_C"));
		if (UClass* LoadedWidgetClass = DefaultMainMenuWidgetPath.TryLoadClass<USDSMainMenuWidget>())
		{
			MainMenuWidgetClass = LoadedWidgetClass;
		}
		else if (!MainMenuWidgetClass)
		{
			MainMenuWidgetClass = USDSMainMenuWidget::StaticClass();
		}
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
	if (MainMenuWidget)
	{
		MainMenuWidget->FocusDefaultWidget();
	}
	bShowMouseCursor = true;
}
