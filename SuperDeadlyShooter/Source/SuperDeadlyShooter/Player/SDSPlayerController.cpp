#include "Player/SDSPlayerController.h"

#include "Camera/SDSCameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SDSPlayerCharacter.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UI/SDSEndingScreenWidget.h"
#include "UI/SDSMasterHUDWidget.h"
#include "UI/SDSTelemetryOverlayWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

ASDSPlayerController::ASDSPlayerController()
{
	bShowMouseCursor = false;

	static ConstructorHelpers::FClassFinder<USDSMasterHUDWidget> MasterHUDClassFinder(TEXT("/Game/UI/WBP_MasterHUD.WBP_MasterHUD_C"));
	MasterHUDWidgetClass = MasterHUDClassFinder.Succeeded() ? MasterHUDClassFinder.Class : TSubclassOf<USDSMasterHUDWidget>(USDSMasterHUDWidget::StaticClass());

	static ConstructorHelpers::FClassFinder<USDSEndingScreenWidget> EndingScreenClassFinder(TEXT("/Game/UI/WBP_EndingScreen.WBP_EndingScreen_C"));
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
}

void ASDSPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &ASDSPlayerController::ToggleTelemetryOverlay);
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

	if (ASDSPlayerCharacter* SDSChar = Cast<ASDSPlayerCharacter>(GetPawn()))
	{
		if (USDSWeaponEquipmentComponent* WeaponComp = SDSChar->GetWeaponEquipmentComponent())
		{
			WeaponComp->StopFire();
		}
	}

	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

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
