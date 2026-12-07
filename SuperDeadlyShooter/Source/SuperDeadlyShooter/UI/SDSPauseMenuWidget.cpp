#include "UI/SDSPauseMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SafeZone.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "UI/SDSSettingsMenuWidget.h"
#include "UObject/SoftObjectPath.h"

TSharedRef<SWidget> USDSPauseMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PauseBackdrop"));
		Backdrop->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.80f));
		WidgetTree->RootWidget = Backdrop;

		USafeZone* SafeZone = WidgetTree->ConstructWidget<USafeZone>(USafeZone::StaticClass(), TEXT("PauseSafeZone"));
		Backdrop->SetContent(SafeZone);

		PauseSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("PauseSwitcher"));
		SafeZone->SetContent(PauseSwitcher);

		// View 0: Main Pause Panel
		UOverlay* CenterOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PauseCenterOverlay"));
		PauseSwitcher->AddChild(CenterOverlay);

		UVerticalBox* ButtonList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseButtonList"));
		if (UOverlaySlot* ListSlot = CenterOverlay->AddChildToOverlay(ButtonList))
		{
			ListSlot->SetHorizontalAlignment(HAlign_Center);
			ListSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PauseTitleText"));
		TitleText->SetText(FText::FromString(TEXT("PAUSED")));
		TitleText->SetJustification(ETextJustify::Center);
		TitleText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		FSlateFontInfo TitleFont = TitleText->GetFont();
		TitleFont.Size = 32;
		TitleText->SetFont(TitleFont);
		if (UVerticalBoxSlot* TitleSlot = ButtonList->AddChildToVerticalBox(TitleText))
		{
			TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 24.0f));
			TitleSlot->SetHorizontalAlignment(HAlign_Center);
		}

		ResumeButton = CreateMenuButton(ButtonList, TEXT("ResumeButton"), TEXT("RESUME"));
		SettingsButton = CreateMenuButton(ButtonList, TEXT("SettingsButton"), TEXT("SETTINGS"));
		RestartButton = CreateMenuButton(ButtonList, TEXT("RestartButton"), TEXT("RESTART RUN"));
		MainMenuButton = CreateMenuButton(ButtonList, TEXT("MainMenuButton"), TEXT("MAIN MENU"));

		// View 1: Settings Menu (prefer WBP_SettingsMenu if available)
		TSubclassOf<USDSSettingsMenuWidget> SettingsClass = USDSSettingsMenuWidget::StaticClass();
		static const FSoftClassPath SettingsBPPath(TEXT("/Game/UI/WBP_SettingsMenu.WBP_SettingsMenu_C"));
		if (UClass* LoadedClass = SettingsBPPath.TryLoadClass<USDSSettingsMenuWidget>())
		{
			SettingsClass = LoadedClass;
		}
		SettingsMenuWidget = WidgetTree->ConstructWidget<USDSSettingsMenuWidget>(SettingsClass, TEXT("PauseSettingsWidget"));
		if (SettingsMenuWidget)
		{
			PauseSwitcher->AddChild(SettingsMenuWidget);
		}
	}

	return Super::RebuildWidget();
}

UButton* USDSPauseMenuWidget::CreateMenuButton(UVerticalBox* ParentBox, const FName& Name, const FString& Label)
{
	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(*(Name.ToString() + TEXT("_Size"))));
	SizeBox->SetWidthOverride(280.0f);
	SizeBox->SetHeightOverride(64.0f);

	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
	Btn->SetBackgroundColor(FLinearColor(0.14f, 0.15f, 0.18f, 0.95f));

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*(Name.ToString() + TEXT("_Label"))));
	Text->SetText(FText::FromString(Label));
	Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Text->SetJustification(ETextJustify::Center);
	FSlateFontInfo FontInfo = Text->GetFont();
	FontInfo.Size = 18;
	Text->SetFont(FontInfo);
	Btn->SetContent(Text);

	SizeBox->SetContent(Btn);
	if (UVerticalBoxSlot* BoxSlot = ParentBox->AddChildToVerticalBox(SizeBox))
	{
		BoxSlot->SetPadding(FMargin(0.0f, 8.0f));
		BoxSlot->SetHorizontalAlignment(HAlign_Center);
	}
	return Btn;
}

void USDSPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);

	if (ResumeButton) { ResumeButton->OnClicked.AddDynamic(this, &USDSPauseMenuWidget::HandleResumeClicked); }
	if (SettingsButton) { SettingsButton->OnClicked.AddDynamic(this, &USDSPauseMenuWidget::HandleSettingsClicked); }
	if (RestartButton) { RestartButton->OnClicked.AddDynamic(this, &USDSPauseMenuWidget::HandleRestartClicked); }
	if (MainMenuButton) { MainMenuButton->OnClicked.AddDynamic(this, &USDSPauseMenuWidget::HandleMainMenuClicked); }
	if (SettingsMenuWidget) { SettingsMenuWidget->OnBackRequested.AddDynamic(this, &USDSPauseMenuWidget::HandleSettingsBackClicked); }

	ResetToMainPauseView();
}

void USDSPauseMenuWidget::NativeDestruct()
{
	if (ResumeButton) { ResumeButton->OnClicked.RemoveDynamic(this, &USDSPauseMenuWidget::HandleResumeClicked); }
	if (SettingsButton) { SettingsButton->OnClicked.RemoveDynamic(this, &USDSPauseMenuWidget::HandleSettingsClicked); }
	if (RestartButton) { RestartButton->OnClicked.RemoveDynamic(this, &USDSPauseMenuWidget::HandleRestartClicked); }
	if (MainMenuButton) { MainMenuButton->OnClicked.RemoveDynamic(this, &USDSPauseMenuWidget::HandleMainMenuClicked); }
	if (SettingsMenuWidget) { SettingsMenuWidget->OnBackRequested.RemoveDynamic(this, &USDSPauseMenuWidget::HandleSettingsBackClicked); }

	Super::NativeDestruct();
}

void USDSPauseMenuWidget::ResetToMainPauseView()
{
	if (PauseSwitcher)
	{
		PauseSwitcher->SetActiveWidgetIndex(0);
	}
	FocusDefaultWidget();
}

void USDSPauseMenuWidget::FocusDefaultWidget()
{
	const int32 ActiveIdx = PauseSwitcher ? PauseSwitcher->GetActiveWidgetIndex() : 0;
	if (ActiveIdx == 1 && SettingsMenuWidget)
	{
		SettingsMenuWidget->FocusDefaultWidget();
	}
	else if (ResumeButton)
	{
		ResumeButton->SetUserFocus(GetOwningPlayer());
	}
}

FReply USDSPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right)
	{
		if (PauseSwitcher && PauseSwitcher->GetActiveWidgetIndex() == 1)
		{
			HandleSettingsBackClicked();
		}
		else
		{
			HandleResumeClicked();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void USDSPauseMenuWidget::HandleResumeClicked()
{
	OnResumeRequested.Broadcast();
}

void USDSPauseMenuWidget::HandleSettingsClicked()
{
	if (SettingsMenuWidget)
	{
		SettingsMenuWidget->RefreshFromSettings();
	}
	if (PauseSwitcher && PauseSwitcher->GetNumWidgets() > 1)
	{
		PauseSwitcher->SetActiveWidgetIndex(1);
	}
	FocusDefaultWidget();
}

void USDSPauseMenuWidget::HandleRestartClicked()
{
	OnRestartRequested.Broadcast();
}

void USDSPauseMenuWidget::HandleMainMenuClicked()
{
	OnMainMenuRequested.Broadcast();
}

void USDSPauseMenuWidget::HandleSettingsBackClicked()
{
	ResetToMainPauseView();
}
