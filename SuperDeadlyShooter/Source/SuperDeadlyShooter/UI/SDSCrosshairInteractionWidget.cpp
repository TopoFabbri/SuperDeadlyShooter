#include "UI/SDSCrosshairInteractionWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Interaction/SDSInteractionScannerComponent.h"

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
	}

	return Super::RebuildWidget();
}

void USDSCrosshairInteractionWidget::NativeDestruct()
{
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
	if (!InteractionPromptText)
	{
		return;
	}

	if (bHasTarget)
	{
		const FText Formatted = FText::Format(
			NSLOCTEXT("SDSInteraction", "PromptFormat", "{0} - [E] {1}"),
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
