#include "UI/SDSEndingScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

TSharedRef<SWidget> USDSEndingScreenWidget::RebuildWidget()
{
	SetVisibility(ESlateVisibility::Visible);

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("EndingRootCanvas"));
		WidgetTree->RootWidget = RootCanvas;

		// Full-screen dark backdrop
		UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("EndingBackdrop"));
		Backdrop->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.04f, 0.92f));
		if (UCanvasPanelSlot* BackdropSlot = RootCanvas->AddChildToCanvas(Backdrop))
		{
			BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			BackdropSlot->SetOffsets(FMargin(0.0f));
		}

		// Centered content container (Dark Slate Purgatory Card)
		UBorder* CardBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("EndingCardBorder"));
		CardBorder->SetBrushColor(FLinearColor(0.10f, 0.11f, 0.12f, 0.96f));
		CardBorder->SetPadding(FMargin(48.0f, 36.0f));
		if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(CardBorder))
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CardSlot->SetPosition(FVector2D::ZeroVector);
			CardSlot->SetSize(FVector2D(760.0f, 0.0f));
			CardSlot->SetAutoSize(true);
		}

		UVerticalBox* ContentBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("EndingContentBox"));
		CardBorder->SetContent(ContentBox);

		// Theme-colored top accent bar
		AccentBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("EndingAccentBar"));
		AccentBar->SetBrushColor(FLinearColor::White);
		AccentBar->SetPadding(FMargin(0.0f, 3.0f));
		if (UVerticalBoxSlot* AccentSlot = ContentBox->AddChildToVerticalBox(AccentBar))
		{
			AccentSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
		}

		// Ending Title
		EndingTitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("EndingTitleText"));
		EndingTitleText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		EndingTitleText->SetJustification(ETextJustify::Center);
		FSlateFontInfo TitleFont = EndingTitleText->GetFont();
		TitleFont.Size = 34;
		EndingTitleText->SetFont(TitleFont);
		if (UVerticalBoxSlot* TitleSlot = ContentBox->AddChildToVerticalBox(EndingTitleText))
		{
			TitleSlot->SetHorizontalAlignment(HAlign_Center);
			TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}

		// Agent Pool Role Subtitle
		RoleSubtitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RoleSubtitleText"));
		RoleSubtitleText->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.85f, 0.9f)));
		RoleSubtitleText->SetJustification(ETextJustify::Center);
		FSlateFontInfo SubFont = RoleSubtitleText->GetFont();
		SubFont.Size = 20;
		RoleSubtitleText->SetFont(SubFont);
		if (UVerticalBoxSlot* SubSlot = ContentBox->AddChildToVerticalBox(RoleSubtitleText))
		{
			SubSlot->SetHorizontalAlignment(HAlign_Center);
			SubSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
		}

		// Total Kills
		KillCountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("EndingKillCountText"));
		KillCountText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.8f, 0.35f)));
		KillCountText->SetJustification(ETextJustify::Center);
		FSlateFontInfo KillFont = KillCountText->GetFont();
		KillFont.Size = 18;
		KillCountText->SetFont(KillFont);
		if (UVerticalBoxSlot* KillSlot = ContentBox->AddChildToVerticalBox(KillCountText))
		{
			KillSlot->SetHorizontalAlignment(HAlign_Center);
			KillSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
		}

		// Wrapped Narrative Lore
		NarrativeLoreText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NarrativeLoreText"));
		NarrativeLoreText->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.88f, 0.9f)));
		NarrativeLoreText->SetAutoWrapText(true);
		NarrativeLoreText->SetWrapTextAt(660.0f);
		NarrativeLoreText->SetJustification(ETextJustify::Center);
		FSlateFontInfo LoreFont = NarrativeLoreText->GetFont();
		LoreFont.Size = 16;
		NarrativeLoreText->SetFont(LoreFont);
		if (UVerticalBoxSlot* LoreSlot = ContentBox->AddChildToVerticalBox(NarrativeLoreText))
		{
			LoreSlot->SetHorizontalAlignment(HAlign_Center);
			LoreSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 32.0f));
		}

		// Action Buttons Row: [RESTART RUN] + [MAIN MENU]
		UHorizontalBox* ActionsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("EndingActionsRow"));
		if (UVerticalBoxSlot* ActionsSlot = ContentBox->AddChildToVerticalBox(ActionsRow))
		{
			ActionsSlot->SetHorizontalAlignment(HAlign_Center);
			ActionsSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
		}

		// [RESTART RUN] Button (Dried Crimson / Fresh Blood)
		RestartButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RestartRunButton"));
		RestartButton->SetBackgroundColor(FLinearColor(0.49f, 0.11f, 0.11f, 1.0f));
		RestartButton->OnClicked.AddDynamic(this, &USDSEndingScreenWidget::HandleRestartButtonClicked);

		UTextBlock* ButtonLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RestartRunButtonLabel"));
		ButtonLabel->SetText(FText::FromString(TEXT("RESTART RUN")));
		ButtonLabel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		ButtonLabel->SetJustification(ETextJustify::Center);
		ButtonLabel->SetMargin(FMargin(18.0f, 8.0f));
		FSlateFontInfo BtnFont = ButtonLabel->GetFont();
		BtnFont.Size = 18;
		ButtonLabel->SetFont(BtnFont);
		RestartButton->SetContent(ButtonLabel);

		if (UHorizontalBoxSlot* RestartSlot = ActionsRow->AddChildToHorizontalBox(RestartButton))
		{
			RestartSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
		}

		// [MAIN MENU] Button (Dark Slate Secondary)
		MainMenuButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("MainMenuButton"));
		MainMenuButton->SetBackgroundColor(FLinearColor(0.18f, 0.20f, 0.22f, 1.0f));
		MainMenuButton->OnClicked.AddDynamic(this, &USDSEndingScreenWidget::HandleMainMenuButtonClicked);

		UTextBlock* MainMenuLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MainMenuButtonLabel"));
		MainMenuLabel->SetText(FText::FromString(TEXT("MAIN MENU")));
		MainMenuLabel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		MainMenuLabel->SetJustification(ETextJustify::Center);
		MainMenuLabel->SetMargin(FMargin(18.0f, 8.0f));
		FSlateFontInfo MenuBtnFont = MainMenuLabel->GetFont();
		MenuBtnFont.Size = 18;
		MainMenuLabel->SetFont(MenuBtnFont);
		MainMenuButton->SetContent(MainMenuLabel);

		ActionsRow->AddChildToHorizontalBox(MainMenuButton);
	}

	return Super::RebuildWidget();
}

void USDSEndingScreenWidget::NativeDestruct()
{
	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &USDSEndingScreenWidget::HandleRestartButtonClicked);
	}

	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.RemoveDynamic(this, &USDSEndingScreenWidget::HandleMainMenuButtonClicked);
	}

	Super::NativeDestruct();
}

void USDSEndingScreenWidget::SetEndingData(const FSDSEndingTier& EvaluatedEnding, int32 FinalKillCount)
{
	if (AccentBar)
	{
		AccentBar->SetBrushColor(EvaluatedEnding.ThemeColor);
	}

	if (EndingTitleText)
	{
		EndingTitleText->SetText(EvaluatedEnding.EndingTitle);
		EndingTitleText->SetColorAndOpacity(FSlateColor(EvaluatedEnding.ThemeColor));
	}

	if (RoleSubtitleText)
	{
		RoleSubtitleText->SetText(EvaluatedEnding.AgentPoolRoleSubtitle);
	}

	if (KillCountText)
	{
		KillCountText->SetText(FText::FromString(FString::Printf(TEXT("TOTAL KILLS: %d"), FinalKillCount)));
	}

	if (NarrativeLoreText)
	{
		NarrativeLoreText->SetText(EvaluatedEnding.NarrativeLoreDescription);
	}
}

void USDSEndingScreenWidget::HandleRestartButtonClicked()
{
	OnRestartRunRequested.Broadcast();
}

void USDSEndingScreenWidget::HandleMainMenuButtonClicked()
{
	OnMainMenuRequested.Broadcast();
}
