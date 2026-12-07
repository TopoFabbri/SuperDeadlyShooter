#include "UI/SDSTouchControlsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/SDSCameraComponent.h"
#include "Combat/SDSPlayerMeleeComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SafeZone.h"
#include "Components/TextBlock.h"
#include "Core/SDSGameUserSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Interaction/SDSInteractionScannerComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SDSPlayerCharacter.h"
#include "Player/SDSPlayerController.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

static TAutoConsoleVariable<int32> CVarForceTouchControls(
	TEXT("sds.ForceTouchControls"),
	0,
	TEXT("Force touch controls overlay on non-Android platforms (0 = auto, 1 = force on)."),
	ECVF_Cheat);

bool USDSTouchControlsWidget::ShouldShowTouchControls()
{
#if PLATFORM_ANDROID
	return true;
#else
	if (CVarForceTouchControls.GetValueOnGameThread() != 0)
	{
		return true;
	}
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsFakingTouchEvents())
	{
		return true;
	}
	return UGameplayStatics::GetPlatformName() == TEXT("Android");
#endif
}

TSharedRef<SWidget> USDSTouchControlsWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		RootSafeZone = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("RootSafeZone"));
		RootSafeZone->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WidgetTree->RootWidget = RootSafeZone;

		RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		RootCanvas->SetVisibility(ESlateVisibility::Visible);
		RootSafeZone->SetContent(RootCanvas);

		// Left virtual joystick ring & thumb (idle position above bottom-left HP panel)
		JoystickBase = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("JoystickBase"));
		JoystickBase->SetBrushColor(FLinearColor(0.10f, 0.11f, 0.14f, 0.45f));
		JoystickBase->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* BaseSlot = RootCanvas->AddChildToCanvas(JoystickBase))
		{
			BaseSlot->SetAnchors(FAnchors(0.0f, 1.0f));
			BaseSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			BaseSlot->SetPosition(FVector2D(130.0f, -210.0f));
			BaseSlot->SetSize(FVector2D(150.0f, 150.0f));
		}

		JoystickThumb = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("JoystickThumb"));
		JoystickThumb->SetBrushColor(FLinearColor(0.95f, 0.95f, 0.95f, 0.72f));
		JoystickThumb->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* ThumbSlot = RootCanvas->AddChildToCanvas(JoystickThumb))
		{
			ThumbSlot->SetAnchors(FAnchors(0.0f, 1.0f));
			ThumbSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			ThumbSlot->SetPosition(FVector2D(130.0f, -210.0f));
			ThumbSlot->SetSize(FVector2D(64.0f, 64.0f));
		}

		SprintIndicatorText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SprintIndicatorText"));
		SprintIndicatorText->SetText(FText::FromString(TEXT("SPRINT")));
		SprintIndicatorText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.85f, 0.25f, 0.95f)));
		SprintIndicatorText->SetVisibility(ESlateVisibility::Collapsed);
		FSlateFontInfo SprintFont = SprintIndicatorText->GetFont();
		SprintFont.Size = 12;
		SprintIndicatorText->SetFont(SprintFont);
		if (UCanvasPanelSlot* SprintSlot = RootCanvas->AddChildToCanvas(SprintIndicatorText))
		{
			SprintSlot->SetAnchors(FAnchors(0.0f, 1.0f));
			SprintSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			SprintSlot->SetPosition(FVector2D(130.0f, -295.0f));
			SprintSlot->SetAutoSize(true);
		}

		// Right-hand combat buttons (shifted upward to clear bottom-right weapon/ammo HUD)
		FireButton = CreateTouchButton(RootCanvas, TEXT("FireButton"), TEXT("FIRE"),
			FAnchors(1.0f, 1.0f), FVector2D(0.5f, 0.5f), FVector2D(-115.0f, -275.0f), FVector2D(96.0f, 96.0f),
			FLinearColor(0.65f, 0.12f, 0.12f, 0.78f));

		ADSButton = CreateTouchButton(RootCanvas, TEXT("ADSButton"), TEXT("ADS"),
			FAnchors(1.0f, 1.0f), FVector2D(0.5f, 0.5f), FVector2D(-225.0f, -260.0f), FVector2D(72.0f, 72.0f));

		JumpButton = CreateTouchButton(RootCanvas, TEXT("JumpButton"), TEXT("JUMP"),
			FAnchors(1.0f, 1.0f), FVector2D(0.5f, 0.5f), FVector2D(-105.0f, -390.0f), FVector2D(72.0f, 72.0f));

		ReloadButton = CreateTouchButton(RootCanvas, TEXT("ReloadButton"), TEXT("RLD"),
			FAnchors(1.0f, 1.0f), FVector2D(0.5f, 0.5f), FVector2D(-215.0f, -350.0f), FVector2D(66.0f, 66.0f));

		MeleeButton = CreateTouchButton(RootCanvas, TEXT("MeleeButton"), TEXT("MELEE"),
			FAnchors(1.0f, 1.0f), FVector2D(0.5f, 0.5f), FVector2D(-310.0f, -260.0f), FVector2D(68.0f, 68.0f));

		InteractButton = CreateTouchButton(RootCanvas, TEXT("InteractButton"), TEXT("INTERACT"),
			FAnchors(0.5f, 1.0f), FVector2D(0.5f, 0.5f), FVector2D(0.0f, -155.0f), FVector2D(140.0f, 64.0f),
			FLinearColor(0.18f, 0.45f, 0.22f, 0.85f));
		InteractButton->SetVisibility(ESlateVisibility::Collapsed);

		// Top-center utility buttons (clear of top-left Objective and top-right Kills)
		WeaponSwitchButton = CreateTouchButton(RootCanvas, TEXT("WeaponSwitchButton"), TEXT("WEAPON"),
			FAnchors(0.5f, 0.0f), FVector2D(0.5f, 0.0f), FVector2D(-98.0f, 16.0f), FVector2D(104.0f, 56.0f));

		CameraToggleButton = CreateTouchButton(RootCanvas, TEXT("CameraToggleButton"), TEXT("1P/3P"),
			FAnchors(0.5f, 0.0f), FVector2D(0.5f, 0.0f), FVector2D(0.0f, 16.0f), FVector2D(78.0f, 56.0f));

		PauseButton = CreateTouchButton(RootCanvas, TEXT("PauseButton"), TEXT("II"),
			FAnchors(0.5f, 0.0f), FVector2D(0.5f, 0.0f), FVector2D(80.0f, 16.0f), FVector2D(64.0f, 56.0f));
	}

	return Super::RebuildWidget();
}

UButton* USDSTouchControlsWidget::CreateTouchButton(UCanvasPanel* ParentCanvas, const FName& Name, const FString& Label,
	const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position, const FVector2D& Size,
	const FLinearColor& BgColor)
{
	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
	Btn->SetBackgroundColor(BgColor);

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*(Name.ToString() + TEXT("_Label"))));
	Text->SetText(FText::FromString(Label));
	Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Text->SetJustification(ETextJustify::Center);
	FSlateFontInfo FontInfo = Text->GetFont();
	FontInfo.Size = 14;
	Text->SetFont(FontInfo);
	Btn->SetContent(Text);

	if (UCanvasPanelSlot* BtnSlot = ParentCanvas->AddChildToCanvas(Btn))
	{
		BtnSlot->SetAnchors(Anchors);
		BtnSlot->SetAlignment(Alignment);
		BtnSlot->SetPosition(Position);
		BtnSlot->SetSize(Size);
	}
	return Btn;
}

void USDSTouchControlsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (FireButton)
	{
		FireButton->OnPressed.AddDynamic(this, &USDSTouchControlsWidget::HandleFirePressed);
		FireButton->OnReleased.AddDynamic(this, &USDSTouchControlsWidget::HandleFireReleased);
	}
	if (ADSButton)
	{
		ADSButton->OnPressed.AddDynamic(this, &USDSTouchControlsWidget::HandleADSPressed);
		ADSButton->OnReleased.AddDynamic(this, &USDSTouchControlsWidget::HandleADSReleased);
	}
	if (JumpButton)
	{
		JumpButton->OnPressed.AddDynamic(this, &USDSTouchControlsWidget::HandleJumpPressed);
		JumpButton->OnReleased.AddDynamic(this, &USDSTouchControlsWidget::HandleJumpReleased);
	}
	if (ReloadButton) { ReloadButton->OnClicked.AddDynamic(this, &USDSTouchControlsWidget::HandleReloadClicked); }
	if (MeleeButton) { MeleeButton->OnClicked.AddDynamic(this, &USDSTouchControlsWidget::HandleMeleeClicked); }
	if (InteractButton) { InteractButton->OnClicked.AddDynamic(this, &USDSTouchControlsWidget::HandleInteractClicked); }
	if (WeaponSwitchButton) { WeaponSwitchButton->OnClicked.AddDynamic(this, &USDSTouchControlsWidget::HandleWeaponSwitchClicked); }
	if (CameraToggleButton) { CameraToggleButton->OnClicked.AddDynamic(this, &USDSTouchControlsWidget::HandleCameraToggleClicked); }
	if (PauseButton) { PauseButton->OnClicked.AddDynamic(this, &USDSTouchControlsWidget::HandlePauseClicked); }
}

void USDSTouchControlsWidget::NativeDestruct()
{
	if (BoundScanner.IsValid())
	{
		BoundScanner->OnFocusedInteractableChanged.RemoveDynamic(this, &USDSTouchControlsWidget::HandleFocusedInteractableChanged);
		BoundScanner.Reset();
	}

	if (FireButton)
	{
		FireButton->OnPressed.RemoveDynamic(this, &USDSTouchControlsWidget::HandleFirePressed);
		FireButton->OnReleased.RemoveDynamic(this, &USDSTouchControlsWidget::HandleFireReleased);
	}
	if (ADSButton)
	{
		ADSButton->OnPressed.RemoveDynamic(this, &USDSTouchControlsWidget::HandleADSPressed);
		ADSButton->OnReleased.RemoveDynamic(this, &USDSTouchControlsWidget::HandleADSReleased);
	}
	if (JumpButton)
	{
		JumpButton->OnPressed.RemoveDynamic(this, &USDSTouchControlsWidget::HandleJumpPressed);
		JumpButton->OnReleased.RemoveDynamic(this, &USDSTouchControlsWidget::HandleJumpReleased);
	}
	if (ReloadButton) { ReloadButton->OnClicked.RemoveDynamic(this, &USDSTouchControlsWidget::HandleReloadClicked); }
	if (MeleeButton) { MeleeButton->OnClicked.RemoveDynamic(this, &USDSTouchControlsWidget::HandleMeleeClicked); }
	if (InteractButton) { InteractButton->OnClicked.RemoveDynamic(this, &USDSTouchControlsWidget::HandleInteractClicked); }
	if (WeaponSwitchButton) { WeaponSwitchButton->OnClicked.RemoveDynamic(this, &USDSTouchControlsWidget::HandleWeaponSwitchClicked); }
	if (CameraToggleButton) { CameraToggleButton->OnClicked.RemoveDynamic(this, &USDSTouchControlsWidget::HandleCameraToggleClicked); }
	if (PauseButton) { PauseButton->OnClicked.RemoveDynamic(this, &USDSTouchControlsWidget::HandlePauseClicked); }

	Super::NativeDestruct();
}

void USDSTouchControlsWidget::BindToPlayer(ASDSPlayerCharacter* InPlayer)
{
	if (BoundScanner.IsValid())
	{
		BoundScanner->OnFocusedInteractableChanged.RemoveDynamic(this, &USDSTouchControlsWidget::HandleFocusedInteractableChanged);
		BoundScanner.Reset();
	}

	BoundPlayer = InPlayer;
	if (InPlayer)
	{
		if (USDSInteractionScannerComponent* Scanner = InPlayer->GetInteractionScannerComponent())
		{
			BoundScanner = Scanner;
			Scanner->OnFocusedInteractableChanged.AddUniqueDynamic(this, &USDSTouchControlsWidget::HandleFocusedInteractableChanged);
		}
	}
}

void USDSTouchControlsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		if (MovePointerIndex != INDEX_NONE && !CurrentMoveAxis.IsNearlyZero())
		{
			if (AController* Ctrl = Player->GetController())
			{
				const FRotator YawRot(0.f, Ctrl->GetControlRotation().Yaw, 0.f);
				const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
				const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
				// Screen Y up is negative local Y
				Player->AddMovementInput(ForwardDir, -CurrentMoveAxis.Y);
				Player->AddMovementInput(RightDir, CurrentMoveAxis.X);
			}
			Player->SetSprinting(CurrentMoveAxis.Size() > SprintThreshold);
		}
		else
		{
			Player->SetSprinting(false);
		}
	}

	if (MovePointerIndex == INDEX_NONE && LookPointerIndex == INDEX_NONE)
	{
		TimeSinceLastTouchInput += InDeltaTime;
	}

	const float TargetOpacity = (TimeSinceLastTouchInput >= TouchFadeDelaySeconds) ? 0.0f : 1.0f;
	CurrentTouchOpacity = FMath::FInterpTo(CurrentTouchOpacity, TargetOpacity, InDeltaTime, TouchFadeInterpSpeed);
	SetRenderOpacity(CurrentTouchOpacity);
}

FReply USDSTouchControlsWidget::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	NotifyTouchActivity();
	const int32 PointerId = InGestureEvent.GetPointerIndex();
	const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InGestureEvent.GetScreenSpacePosition());
	const FVector2D LocalSize = InGeometry.GetLocalSize();

	if (LocalPos.X < LocalSize.X * 0.5f && MovePointerIndex == INDEX_NONE)
	{
		MovePointerIndex = PointerId;
		JoystickOriginLocal = LocalPos;
		CurrentMoveAxis = FVector2D::ZeroVector;
		UpdateJoystickVisuals();
		return FReply::Handled();
	}

	if (LocalPos.X >= LocalSize.X * 0.5f && LookPointerIndex == INDEX_NONE)
	{
		LookPointerIndex = PointerId;
		LastLookPosLocal = LocalPos;
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply USDSTouchControlsWidget::NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	NotifyTouchActivity();
	const int32 PointerId = InGestureEvent.GetPointerIndex();
	const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InGestureEvent.GetScreenSpacePosition());

	if (PointerId == MovePointerIndex)
	{
		const FVector2D Delta = LocalPos - JoystickOriginLocal;
		const float Dist = Delta.Size();
		const FVector2D ClampedDelta = (Dist > JoystickMaxRadius && Dist > KINDA_SMALL_NUMBER)
			? (Delta / Dist) * JoystickMaxRadius
			: Delta;
		CurrentMoveAxis = ClampedDelta / JoystickMaxRadius;
		UpdateJoystickVisuals();
		return FReply::Handled();
	}

	if (PointerId == LookPointerIndex)
	{
		const FVector2D LookDelta = LocalPos - LastLookPosLocal;
		LastLookPosLocal = LocalPos;
		if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
		{
			Player->AddTouchLookInput(LookDelta);
		}
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply USDSTouchControlsWidget::NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	NotifyTouchActivity();
	const int32 PointerId = InGestureEvent.GetPointerIndex();

	if (PointerId == MovePointerIndex)
	{
		ResetJoystick();
		return FReply::Handled();
	}

	if (PointerId == LookPointerIndex)
	{
		LookPointerIndex = INDEX_NONE;
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

void USDSTouchControlsWidget::UpdateJoystickVisuals()
{
	const FVector2D LocalSize = GetCachedGeometry().GetLocalSize();
	if (LocalSize.IsNearlyZero())
	{
		return;
	}

	// Convert top-left local pos to bottom-left anchored offset when active
	const FVector2D BottomLeftPos(JoystickOriginLocal.X, JoystickOriginLocal.Y - LocalSize.Y);
	if (JoystickBase)
	{
		if (UCanvasPanelSlot* BaseSlot = Cast<UCanvasPanelSlot>(JoystickBase->Slot))
		{
			BaseSlot->SetPosition(BottomLeftPos);
		}
	}
	if (JoystickThumb)
	{
		if (UCanvasPanelSlot* ThumbSlot = Cast<UCanvasPanelSlot>(JoystickThumb->Slot))
		{
			ThumbSlot->SetPosition(BottomLeftPos + CurrentMoveAxis * JoystickMaxRadius);
		}
	}
	if (SprintIndicatorText)
	{
		const bool bSprinting = CurrentMoveAxis.Size() > SprintThreshold;
		SprintIndicatorText->SetVisibility(bSprinting ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* SprintSlot = Cast<UCanvasPanelSlot>(SprintIndicatorText->Slot))
		{
			SprintSlot->SetPosition(BottomLeftPos + FVector2D(0.0f, -85.0f));
		}
	}
}

void USDSTouchControlsWidget::ResetTouchState()
{
	ResetJoystick();
	LookPointerIndex = INDEX_NONE;
}

void USDSTouchControlsWidget::ResetJoystick()
{
	MovePointerIndex = INDEX_NONE;
	CurrentMoveAxis = FVector2D::ZeroVector;

	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		Player->SetSprinting(false);
	}

	if (JoystickBase)
	{
		if (UCanvasPanelSlot* BaseSlot = Cast<UCanvasPanelSlot>(JoystickBase->Slot))
		{
			BaseSlot->SetPosition(FVector2D(130.0f, -210.0f));
		}
	}
	if (JoystickThumb)
	{
		if (UCanvasPanelSlot* ThumbSlot = Cast<UCanvasPanelSlot>(JoystickThumb->Slot))
		{
			ThumbSlot->SetPosition(FVector2D(130.0f, -210.0f));
		}
	}
	if (SprintIndicatorText)
	{
		SprintIndicatorText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USDSTouchControlsWidget::NotifyTouchActivity()
{
	TimeSinceLastTouchInput = 0.0f;
}

void USDSTouchControlsWidget::HandleFirePressed()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		if (USDSWeaponEquipmentComponent* WeaponComp = Player->GetWeaponEquipmentComponent())
		{
			WeaponComp->StartFire();
		}
	}
}

void USDSTouchControlsWidget::HandleFireReleased()
{
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		if (USDSWeaponEquipmentComponent* WeaponComp = Player->GetWeaponEquipmentComponent())
		{
			WeaponComp->StopFire();
		}
	}
}

void USDSTouchControlsWidget::HandleADSPressed()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
		const bool bToggle = Settings ? Settings->GetToggleAim() : false;
		Player->SetAiming(bToggle ? !Player->IsAiming() : true);
	}
}

void USDSTouchControlsWidget::HandleADSReleased()
{
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
		const bool bToggle = Settings ? Settings->GetToggleAim() : false;
		if (!bToggle)
		{
			Player->SetAiming(false);
		}
	}
}

void USDSTouchControlsWidget::HandleJumpPressed()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		Player->Jump();
	}
}

void USDSTouchControlsWidget::HandleJumpReleased()
{
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		Player->StopJumping();
	}
}

void USDSTouchControlsWidget::HandleReloadClicked()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		if (USDSWeaponEquipmentComponent* WeaponComp = Player->GetWeaponEquipmentComponent())
		{
			WeaponComp->StartReload();
		}
	}
}

void USDSTouchControlsWidget::HandleMeleeClicked()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		Player->SetAiming(false);
		if (USDSPlayerMeleeComponent* MeleeComp = Player->GetMeleeComponent())
		{
			MeleeComp->TryPerformMelee();
		}
	}
}

void USDSTouchControlsWidget::HandleInteractClicked()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		if (USDSInteractionScannerComponent* Scanner = Player->GetInteractionScannerComponent())
		{
			Scanner->TryInteract();
		}
	}
}

void USDSTouchControlsWidget::HandleWeaponSwitchClicked()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		Player->CycleWeaponSlot();
	}
}

void USDSTouchControlsWidget::HandleCameraToggleClicked()
{
	NotifyTouchActivity();
	if (ASDSPlayerCharacter* Player = BoundPlayer.Get())
	{
		if (USDSCameraComponent* Cam = Player->GetSDSCameraComponent())
		{
			Cam->ToggleCameraPerspective();
		}
	}
}

void USDSTouchControlsWidget::HandlePauseClicked()
{
	NotifyTouchActivity();
	ResetTouchState();
	if (ASDSPlayerController* PC = Cast<ASDSPlayerController>(GetOwningPlayer()))
	{
		PC->TogglePauseMenu();
	}
}

void USDSTouchControlsWidget::HandleFocusedInteractableChanged(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt)
{
	if (InteractButton)
	{
		InteractButton->SetVisibility(bHasTarget ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
