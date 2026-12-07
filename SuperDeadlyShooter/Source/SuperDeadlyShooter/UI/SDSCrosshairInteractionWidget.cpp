#include "UI/SDSCrosshairInteractionWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Interaction/SDSInteractionScannerComponent.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "UI/SDSTouchControlsWidget.h"

TSharedRef<SWidget> USDSCrosshairInteractionWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		WidgetTree->RootWidget = RootCanvas;

		// Center crosshair reticle (4x4 white dot)
		CrosshairReticle = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CrosshairReticle"));
		CrosshairReticle->SetBrushColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.9f));
		if (UCanvasPanelSlot* ReticleSlot = RootCanvas->AddChildToCanvas(CrosshairReticle))
		{
			ReticleSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			ReticleSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			ReticleSlot->SetPosition(FVector2D::ZeroVector);
			ReticleSlot->SetSize(FVector2D(4.0f, 4.0f));
		}

		// Upper-right interaction prompt relative to center crosshair
		InteractionPromptText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InteractionPromptText"));
		InteractionPromptText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		InteractionPromptText->SetShadowOffset(FVector2D(1.0f, 1.0f));
		InteractionPromptText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
		InteractionPromptText->SetVisibility(ESlateVisibility::Collapsed);

		FSlateFontInfo FontInfo = InteractionPromptText->GetFont();
		FontInfo.Size = 16;
		InteractionPromptText->SetFont(FontInfo);

		if (UCanvasPanelSlot* PromptSlot = RootCanvas->AddChildToCanvas(InteractionPromptText))
		{
			PromptSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			PromptSlot->SetAlignment(FVector2D(0.0f, 1.0f));
			PromptSlot->SetPosition(FVector2D(16.0f, -18.0f));
			PromptSlot->SetAutoSize(true);
		}

		// Temporary interaction feedback text below crosshair
		InteractionFeedbackText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InteractionFeedbackText"));
		InteractionFeedbackText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.35f, 0.35f)));
		InteractionFeedbackText->SetShadowOffset(FVector2D(1.0f, 1.0f));
		InteractionFeedbackText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
		InteractionFeedbackText->SetVisibility(ESlateVisibility::Collapsed);

		FSlateFontInfo FeedbackFontInfo = InteractionFeedbackText->GetFont();
		FeedbackFontInfo.Size = 15;
		InteractionFeedbackText->SetFont(FeedbackFontInfo);

		if (UCanvasPanelSlot* FeedbackSlot = RootCanvas->AddChildToCanvas(InteractionFeedbackText))
		{
			FeedbackSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			FeedbackSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			FeedbackSlot->SetPosition(FVector2D(0.0f, 28.0f));
			FeedbackSlot->SetAutoSize(true);
		}
	}

	return Super::RebuildWidget();
}

void USDSCrosshairInteractionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.AddUniqueDynamic(this, &USDSCrosshairInteractionWidget::HandleInputHardwareDeviceChanged);
	}
}

void USDSCrosshairInteractionWidget::NativeDestruct()
{
	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.RemoveDynamic(this, &USDSCrosshairInteractionWidget::HandleInputHardwareDeviceChanged);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FeedbackClearTimerHandle);
	}

	if (BoundScanner.IsValid())
	{
		BoundScanner->OnFocusedInteractableChanged.RemoveDynamic(this, &USDSCrosshairInteractionWidget::HandleFocusedInteractableChanged);
		BoundScanner.Reset();
	}

	Super::NativeDestruct();
}

void USDSCrosshairInteractionWidget::BindToScanner(USDSInteractionScannerComponent* InScanner)
{
	if (BoundScanner.IsValid())
	{
		BoundScanner->OnFocusedInteractableChanged.RemoveDynamic(this, &USDSCrosshairInteractionWidget::HandleFocusedInteractableChanged);
	}

	BoundScanner = InScanner;

	if (BoundScanner.IsValid())
	{
		BoundScanner->OnFocusedInteractableChanged.AddUniqueDynamic(this, &USDSCrosshairInteractionWidget::HandleFocusedInteractableChanged);
	}

	UpdateInteractionPrompt(false, FText::GetEmpty(), FText::GetEmpty());
}

void USDSCrosshairInteractionWidget::UpdateInteractionPrompt(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt)
{
	bLastHasTarget = bHasTarget;
	LastDisplayName = DisplayName;
	LastActionPrompt = ActionPrompt;

	if (!InteractionPromptText)
	{
		return;
	}

	if (bHasTarget)
	{
		FText PromptTemplate;
		if (USDSTouchControlsWidget::ShouldShowTouchControls())
		{
			PromptTemplate = NSLOCTEXT("SDSInteraction", "TouchPromptFormat", "{0} - [TAP] {1}");
		}
		else if (IsUsingGamepad())
		{
			PromptTemplate = NSLOCTEXT("SDSInteraction", "GamepadPromptFormat", "{0} - [B] {1}");
		}
		else
		{
			PromptTemplate = NSLOCTEXT("SDSInteraction", "PromptFormat", "{0} - [E] {1}");
		}

		const FText Formatted = FText::Format(
			PromptTemplate,
			DisplayName,
			ActionPrompt);
		InteractionPromptText->SetText(Formatted);
		InteractionPromptText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		InteractionPromptText->SetText(FText::GetEmpty());
		InteractionPromptText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USDSCrosshairInteractionWidget::HandleFocusedInteractableChanged(bool bHasTarget, const FText& DisplayName, const FText& ActionPrompt)
{
	UpdateInteractionPrompt(bHasTarget, DisplayName, ActionPrompt);
}

void USDSCrosshairInteractionWidget::HandleInteractionFeedback(const FText& FeedbackText)
{
	if (!InteractionFeedbackText)
	{
		return;
	}

	InteractionFeedbackText->SetText(FeedbackText);
	InteractionFeedbackText->SetVisibility(FeedbackText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FeedbackClearTimerHandle);
		if (!FeedbackText.IsEmpty())
		{
			World->GetTimerManager().SetTimer(
				FeedbackClearTimerHandle,
				this,
				&USDSCrosshairInteractionWidget::ClearInteractionFeedback,
				2.5f,
				false);
		}
	}
}

void USDSCrosshairInteractionWidget::ClearInteractionFeedback()
{
	if (InteractionFeedbackText)
	{
		InteractionFeedbackText->SetText(FText::GetEmpty());
		InteractionFeedbackText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USDSCrosshairInteractionWidget::SetAimingState(bool bInAiming)
{
	TargetBaseScale = bInAiming ? 0.6f : 1.0f;
	if (CrosshairReticle)
	{
		CrosshairReticle->SetBrushColor(bInAiming ? FLinearColor(1.0f, 1.0f, 1.0f, 1.0f) : FLinearColor(1.0f, 1.0f, 1.0f, 0.9f));
	}
}

void USDSCrosshairInteractionWidget::TriggerFireBloom(float BloomAmount)
{
	CurrentBloomOffset = FMath::Min(CurrentBloomOffset + FMath::Max(BloomAmount, 0.0f), 0.6f);
}

void USDSCrosshairInteractionWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	CurrentBloomOffset = FMath::FInterpTo(CurrentBloomOffset, 0.0f, InDeltaTime, 14.0f);
	const float DesiredScale = TargetBaseScale + CurrentBloomOffset;
	CurrentReticleScale = FMath::FInterpTo(CurrentReticleScale, DesiredScale, InDeltaTime, 18.0f);

	if (CrosshairReticle)
	{
		CrosshairReticle->SetRenderScale(FVector2D(CurrentReticleScale, CurrentReticleScale));
	}
}

void USDSCrosshairInteractionWidget::HandleInputHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId)
{
	UpdateInteractionPrompt(bLastHasTarget, LastDisplayName, LastActionPrompt);
}

bool USDSCrosshairInteractionWidget::IsUsingGamepad() const
{
	if (const UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		const FPlatformUserId UserId = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetPlatformUserId() : PLATFORMUSERID_NONE;
		const FHardwareDeviceIdentifier Device = InputDeviceSubsystem->GetMostRecentlyUsedHardwareDevice(UserId);
		return Device.PrimaryDeviceType == EHardwareDevicePrimaryType::Gamepad;
	}
	return false;
}
