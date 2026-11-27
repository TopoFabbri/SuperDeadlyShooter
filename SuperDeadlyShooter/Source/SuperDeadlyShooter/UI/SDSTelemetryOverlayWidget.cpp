#include "UI/SDSTelemetryOverlayWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/SDSDeveloperSettings.h"
#include "Engine/Engine.h"
#include "Tools/SDSProjectValidatorSubsystem.h"

TSharedRef<SWidget> USDSTelemetryOverlayWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TelemetryRootCanvas"));
		WidgetTree->RootWidget = RootCanvas;

		UBorder* PanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TelemetryBorder"));
		PanelBorder->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.82f));
		PanelBorder->SetPadding(FMargin(14.0f, 10.0f));

		if (UCanvasPanelSlot* BorderSlot = RootCanvas->AddChildToCanvas(PanelBorder))
		{
			BorderSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			BorderSlot->SetOffsets(FMargin(24.0f, 24.0f, 440.0f, 160.0f));
			BorderSlot->SetAutoSize(true);
		}

		UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TelemetryVBox"));
		PanelBorder->SetContent(VBox);

		const FString VersionLabel = USDSDeveloperSettings::Get()
			? USDSDeveloperSettings::Get()->ProjectVersionLabel
			: TEXT("0.14.0-S14");

		HeaderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TelemetryHeaderText"));
		HeaderText->SetText(FText::FromString(FString::Printf(TEXT("TELEMETRY & RUBRIC OVERLAY [%s] (F9)"), *VersionLabel)));
		HeaderText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.85f, 1.0f, 1.0f)));
		HeaderText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 11));
		VBox->AddChildToVerticalBox(HeaderText);

		FPSText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TelemetryFPSText"));
		FPSText->SetText(FText::FromString(TEXT("FPS: --")));
		FPSText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 13));
		VBox->AddChildToVerticalBox(FPSText);

		AuditText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TelemetryAuditText"));
		AuditText->SetText(FText::FromString(TEXT("Rubric Audit: Pending...")));
		AuditText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 12));
		VBox->AddChildToVerticalBox(AuditText);

		DetailsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TelemetryDetailsText"));
		DetailsText->SetText(FText::GetEmpty());
		DetailsText->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.8f, 0.8f, 1.0f)));
		DetailsText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 9));
		VBox->AddChildToVerticalBox(DetailsText);
	}

	return Super::RebuildWidget();
}

void USDSTelemetryOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshAuditReport();
}

void USDSTelemetryOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (InDeltaTime > KINDA_SMALL_NUMBER)
	{
		const float InstantFPS = 1.0f / InDeltaTime;
		SmoothedFPS = FMath::Lerp(SmoothedFPS, InstantFPS, 0.1f);
	}

	RefreshTimer += InDeltaTime;
	if (RefreshTimer >= 0.25f)
	{
		RefreshTimer = 0.0f;
		if (FPSText)
		{
			const FLinearColor FPSColor = (SmoothedFPS >= 60.0f)
				? FLinearColor(0.2f, 1.0f, 0.35f, 1.0f)
				: (SmoothedFPS >= 30.0f ? FLinearColor(1.0f, 0.85f, 0.2f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.25f, 1.0f));

			FPSText->SetColorAndOpacity(FSlateColor(FPSColor));
			FPSText->SetText(FText::FromString(FString::Printf(TEXT("FPS: %.1f FPS (Min 30 | Target >60)"), SmoothedFPS)));
		}
	}
}

void USDSTelemetryOverlayWidget::RefreshAuditReport()
{
	if (!GEngine)
	{
		return;
	}

	if (USDSProjectValidatorSubsystem* Validator = GEngine->GetEngineSubsystem<USDSProjectValidatorSubsystem>())
	{
		const FSDSProjectAuditReport Report = Validator->RunProjectAudit(GetWorld());
		if (AuditText)
		{
			AuditText->SetText(FText::FromString(Report.SummaryText));
			AuditText->SetColorAndOpacity(FSlateColor(Report.bAllPassed
				? FLinearColor(0.2f, 1.0f, 0.35f, 1.0f)
				: FLinearColor(1.0f, 0.3f, 0.3f, 1.0f)));
		}

		if (DetailsText)
		{
			FString Details;
			for (const FString& Item : Report.PassedItems)
			{
				Details += FString::Printf(TEXT("[PASS] %s\n"), *Item);
			}
			for (const FString& Item : Report.FailedItems)
			{
				Details += FString::Printf(TEXT("[FAIL] %s\n"), *Item);
			}
			DetailsText->SetText(FText::FromString(Details.TrimEnd()));
		}
	}
}
