#include "Player/SDSPlayerController.h"

#include "Camera/SDSCameraComponent.h"
#include "Core/SDSGameUserSettings.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SDSPlayerCharacter.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UI/SDSEndingScreenWidget.h"
#include "UI/SDSMasterHUDWidget.h"
#include "UI/SDSPauseMenuWidget.h"
#include "UI/SDSTelemetryOverlayWidget.h"
#include "UI/SDSTouchControlsWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/SoftObjectPath.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

namespace
{
	constexpr const TCHAR* MasterHUDBlueprintPath = TEXT("/Game/UI/WBP_MasterHUD.WBP_MasterHUD_C");
	constexpr const TCHAR* EndingScreenBlueprintPath = TEXT("/Game/UI/WBP_EndingScreen.WBP_EndingScreen_C");

	template <typename TWidget>
	void ResolveBlueprintWidgetClass(TSubclassOf<TWidget>& WidgetClass, const TCHAR* BlueprintClassPath)
	{
		if (!WidgetClass || WidgetClass == TWidget::StaticClass())
		{
			const FSoftClassPath SoftClassPath(BlueprintClassPath);
			if (UClass* LoadedClass = SoftClassPath.TryLoadClass<TWidget>())
			{
				WidgetClass = LoadedClass;
			}
			else if (!WidgetClass)
			{
				WidgetClass = TWidget::StaticClass();
			}
		}
	}
}

ASDSPlayerController::ASDSPlayerController()
{
	bShowMouseCursor = false;

	static ConstructorHelpers::FClassFinder<USDSMasterHUDWidget> MasterHUDClassFinder(MasterHUDBlueprintPath);
	MasterHUDWidgetClass = MasterHUDClassFinder.Succeeded() ? MasterHUDClassFinder.Class : TSubclassOf<USDSMasterHUDWidget>(USDSMasterHUDWidget::StaticClass());

	static ConstructorHelpers::FClassFinder<USDSEndingScreenWidget> EndingScreenClassFinder(EndingScreenBlueprintPath);
	EndingScreenWidgetClass = EndingScreenClassFinder.Succeeded() ? EndingScreenClassFinder.Class : TSubclassOf<USDSEndingScreenWidget>(USDSEndingScreenWidget::StaticClass());

	TelemetryOverlayWidgetClass = USDSTelemetryOverlayWidget::StaticClass();
}

void ASDSPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;

	RegisterPlayerInputContext();
	BindGameModeDelegates();

	if (const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings())
	{
		Settings->ApplyAudioSettings(this);
	}

	if (!MasterHUDWidget)
	{
		EnsureMasterHUDWidget(GetPawn());
	}
}

void ASDSPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ASDSPlayerController::ToggleTelemetryOverlay);
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ASDSPlayerController::TogglePauseMenu).bExecuteWhenPaused = true;
		InputComponent->BindKey(EKeys::Android_Back, IE_Pressed, this, &ASDSPlayerController::TogglePauseMenu).bExecuteWhenPaused = true;
		InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ASDSPlayerController::TogglePauseMenu).bExecuteWhenPaused = true;
	}
}

void ASDSPlayerController::ToggleTelemetryOverlay()
{
	if (!IsLocalController())
	{
		return;
	}

	if (!TelemetryOverlayWidget && TelemetryOverlayWidgetClass)
	{
		TelemetryOverlayWidget = CreateWidget<USDSTelemetryOverlayWidget>(this, TelemetryOverlayWidgetClass);
		if (TelemetryOverlayWidget)
		{
			TelemetryOverlayWidget->AddToViewport(100);
			TelemetryOverlayWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (TelemetryOverlayWidget)
	{
		const bool bIsCurrentlyVisible = TelemetryOverlayWidget->GetVisibility() != ESlateVisibility::Collapsed;
		if (bIsCurrentlyVisible)
		{
			TelemetryOverlayWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			TelemetryOverlayWidget->RefreshAuditReport();
			TelemetryOverlayWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}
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

	EnsureMasterHUDWidget(InPawn);
}

void ASDSPlayerController::EnsureMasterHUDWidget(APawn* InPawn)
{
	if (!IsLocalController())
	{
		return;
	}

	ResolveBlueprintWidgetClass(MasterHUDWidgetClass, MasterHUDBlueprintPath);

	if (!MasterHUDWidget && MasterHUDWidgetClass)
	{
		MasterHUDWidget = CreateWidget<USDSMasterHUDWidget>(this, MasterHUDWidgetClass);
		if (MasterHUDWidget)
		{
			MasterHUDWidget->AddToViewport(0);
		}
	}

	if (MasterHUDWidget)
	{
		if (ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(InPawn))
		{
			MasterHUDWidget->BindToPlayer(SDSChar);
		}
	}

	if (USDSTouchControlsWidget::ShouldShowTouchControls())
	{
		if (!TouchControlsWidget)
		{
			TouchControlsWidget = CreateWidget<USDSTouchControlsWidget>(this, USDSTouchControlsWidget::StaticClass());
			if (TouchControlsWidget)
			{
				TouchControlsWidget->AddToViewport(5);
			}
		}

		if (TouchControlsWidget)
		{
			if (ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(InPawn))
			{
				TouchControlsWidget->BindToPlayer(SDSChar);
			}
		}
	}
}

void ASDSPlayerController::TogglePauseMenu()
{
	if (!IsLocalController())
	{
		return;
	}

	if (EndingScreenWidget && EndingScreenWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		return;
	}

	SetPauseMenuOpen(!bIsPauseMenuOpen);
}

void ASDSPlayerController::SetPauseMenuOpen(bool bOpen)
{
	if (!IsLocalController() || bIsPauseMenuOpen == bOpen)
	{
		return;
	}

	bIsPauseMenuOpen = bOpen;

	if (bOpen && !PauseMenuWidget)
	{
		PauseMenuWidget = CreateWidget<USDSPauseMenuWidget>(this, USDSPauseMenuWidget::StaticClass());
		if (PauseMenuWidget)
		{
			PauseMenuWidget->OnResumeRequested.AddDynamic(this, &ASDSPlayerController::HandlePauseResumeRequested);
			PauseMenuWidget->OnRestartRequested.AddDynamic(this, &ASDSPlayerController::RestartCurrentRun);
			PauseMenuWidget->OnMainMenuRequested.AddDynamic(this, &ASDSPlayerController::ReturnToMainMenu);
			PauseMenuWidget->AddToViewport(20);
			PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (bOpen)
	{
		if (ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(GetPawn()))
		{
			if (USDSWeaponEquipmentComponent* WeaponComp = SDSChar->GetWeaponEquipmentComponent())
			{
				WeaponComp->StopFire();
			}
			SDSChar->SetSprinting(false);
		}
		if (PauseMenuWidget)
		{
			PauseMenuWidget->ResetToMainPauseView();
			PauseMenuWidget->SetVisibility(ESlateVisibility::Visible);
		}
		if (TouchControlsWidget)
		{
			TouchControlsWidget->ResetTouchState();
			TouchControlsWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		SetPause(true);
		FInputModeGameAndUI InputMode;
		if (PauseMenuWidget)
		{
			InputMode.SetWidgetToFocus(PauseMenuWidget->TakeWidget());
		}
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
		if (PauseMenuWidget)
		{
			PauseMenuWidget->FocusDefaultWidget();
		}
		bShowMouseCursor = !USDSTouchControlsWidget::ShouldShowTouchControls();
	}
	else
	{
		if (PauseMenuWidget)
		{
			PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (TouchControlsWidget)
		{
			TouchControlsWidget->SetVisibility(ESlateVisibility::Visible);
		}
		SetPause(false);
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
		bShowMouseCursor = false;
	}
}

void ASDSPlayerController::HandlePauseResumeRequested()
{
	SetPauseMenuOpen(false);
}

void ASDSPlayerController::BindGameModeDelegates()
{
	if (!IsLocalController())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (ASuperDeadlyShooterGameModeBase* GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>())
		{
			GM->OnEndingEvaluated.RemoveDynamic(this, &ASDSPlayerController::HandleEndingEvaluated);
			GM->OnEndingEvaluated.AddDynamic(this, &ASDSPlayerController::HandleEndingEvaluated);
		}
	}
}

void ASDSPlayerController::HandleEndingEvaluated(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount)
{
	if (!IsLocalController())
	{
		return;
	}

	if (MasterHUDWidget)
	{
		MasterHUDWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (TouchControlsWidget)
	{
		TouchControlsWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (bIsPauseMenuOpen)
	{
		SetPauseMenuOpen(false);
	}

	if (ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(GetPawn()))
	{
		if (USDSWeaponEquipmentComponent* WeaponComp = SDSChar->GetWeaponEquipmentComponent())
		{
			WeaponComp->StopFire();
		}
	}

	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	ResolveBlueprintWidgetClass(EndingScreenWidgetClass, EndingScreenBlueprintPath);

	if (!EndingScreenWidget && EndingScreenWidgetClass)
	{
		EndingScreenWidget = CreateWidget<USDSEndingScreenWidget>(this, EndingScreenWidgetClass);
		if (EndingScreenWidget)
		{
			EndingScreenWidget->OnRestartRunRequested.AddDynamic(this, &ASDSPlayerController::RestartCurrentRun);
			EndingScreenWidget->OnMainMenuRequested.AddDynamic(this, &ASDSPlayerController::ReturnToMainMenu);
			EndingScreenWidget->AddToViewport(10);
		}
	}

	if (EndingScreenWidget)
	{
		EndingScreenWidget->SetEndingData(EvaluatedEnding, FinalKillCount);
		EndingScreenWidget->SetVisibility(ESlateVisibility::Visible);

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(EndingScreenWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
		EndingScreenWidget->FocusDefaultWidget();
		bShowMouseCursor = true;
	}
}

void ASDSPlayerController::RestartCurrentRun()
{
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (!LevelName.IsEmpty())
	{
		UGameplayStatics::OpenLevel(this, FName(*LevelName));
	}
}

void ASDSPlayerController::ReturnToMainMenu()
{
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;

	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/L_MainMenu")));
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
