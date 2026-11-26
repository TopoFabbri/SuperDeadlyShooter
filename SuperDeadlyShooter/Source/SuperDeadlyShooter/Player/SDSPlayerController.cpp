#include "Player/SDSPlayerController.h"

#include "Camera/SDSCameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Player/SDSPlayerCharacter.h"
#include "UI/SDSCrosshairInteractionWidget.h"

ASDSPlayerController::ASDSPlayerController()
{
	bShowMouseCursor = false;
	CrosshairWidgetClass = USDSCrosshairInteractionWidget::StaticClass();
}

void ASDSPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;

	RegisterPlayerInputContext();
}

void ASDSPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	RegisterPlayerInputContext();

	if (const ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(InPawn))
	{
		if (USDSCameraComponent* Cam = SDSChar->GetSDSCameraComponent())
		{
			Cam->ApplyCameraProfile();
		}
	}

	EnsureCrosshairWidget(InPawn);
}

void ASDSPlayerController::EnsureCrosshairWidget(APawn* InPawn)
{
	if (!IsLocalController())
	{
		return;
	}

	if (!CrosshairWidget && CrosshairWidgetClass)
	{
		CrosshairWidget = CreateWidget<USDSCrosshairInteractionWidget>(this, CrosshairWidgetClass);
		if (CrosshairWidget)
		{
			CrosshairWidget->AddToViewport();
		}
	}

	if (CrosshairWidget)
	{
		if (const ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(InPawn))
		{
			CrosshairWidget->BindToScanner(SDSChar->GetInteractionScannerComponent());
		}
	}
}

void ASDSPlayerController::RegisterPlayerInputContext()
{
	const ULocalPlayer* LP = GetLocalPlayer();
	if (!LP)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	if (ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(GetPawn()))
	{
		SDSChar->EnsureDefaultInputAssets();
		if (UInputMappingContext* IMC = SDSChar->GetDefaultMappingContext())
		{
			if (!Subsystem->HasMappingContext(IMC))
			{
				Subsystem->AddMappingContext(IMC, 0);
			}
		}
	}
}
