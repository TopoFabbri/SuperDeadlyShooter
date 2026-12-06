#include "UI/SDSMainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/SDSGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SuperDeadlyShooter.h"

namespace SDSMainMenuUI
{
	static const FLinearColor BackdropColor(0.02f, 0.02f, 0.04f, 0.96f);
	static const FLinearColor DarkSlateCardColor(0.10f, 0.11f, 0.12f, 0.96f);
	static const FLinearColor DriedCrimsonColor(0.49f, 0.11f, 0.11f, 1.0f);
	static const FLinearColor SecondaryButtonColor(0.18f, 0.20f, 0.22f, 1.0f);
	static const FLinearColor UnselectedCardBorderColor(0.18f, 0.19f, 0.21f, 1.0f);
	static const FLinearColor SelectedCardBorderColor(0.82f, 0.20f, 0.20f, 1.0f);
	static const FLinearColor UnselectedCardButtonColor(0.13f, 0.14f, 0.16f, 1.0f);

	static UTextBlock* CreateMenuText(
		UWidgetTree* Tree,
		const FName& Name,
		const FString& Text,
		int32 FontSize,
		const FLinearColor& Color = FLinearColor::White,
		ETextJustify::Type Justification = ETextJustify::Center)
	{
		UTextBlock* TextBlock = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		TextBlock->SetText(FText::FromString(Text));
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		TextBlock->SetJustification(Justification);
		FSlateFontInfo FontInfo = TextBlock->GetFont();
		FontInfo.Size = FontSize;
		TextBlock->SetFont(FontInfo);
		return TextBlock;
	}

	static UButton* CreateMenuButton(
		UWidgetTree* Tree,
		const FName& ButtonName,
		const FName& LabelName,
		const FString& LabelText,
		const FLinearColor& BackgroundColor,
		int32 FontSize = 18)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName);
		Button->SetBackgroundColor(BackgroundColor);

		UTextBlock* Label = CreateMenuText(Tree, LabelName, LabelText, FontSize, FLinearColor::White, ETextJustify::Center);
		Label->SetMargin(FMargin(24.0f, 10.0f));
		Button->SetContent(Label);
		return Button;
	}

	static UBorder* CreateAccentBar(UWidgetTree* Tree, const FName& Name)
	{
		UBorder* Bar = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		Bar->SetBrushColor(DriedCrimsonColor);
		Bar->SetPadding(FMargin(0.0f, 3.0f));
		return Bar;
	}
}

TSharedRef<SWidget> USDSMainMenuWidget::RebuildWidget()
{
	SetVisibility(ESlateVisibility::Visible);

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		LoadArchetypeOptions();

		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MainMenuRootCanvas"));
		WidgetTree->RootWidget = RootCanvas;

		// Full-screen dark backdrop
		UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MainMenuBackdrop"));
		Backdrop->SetBrushColor(SDSMainMenuUI::BackdropColor);
		if (UCanvasPanelSlot* BackdropSlot = RootCanvas->AddChildToCanvas(Backdrop))
		{
			BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			BackdropSlot->SetOffsets(FMargin(0.0f));
		}

		// Centered Dark Slate Card
		UBorder* MainCardBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MainMenuCardBorder"));
		MainCardBorder->SetBrushColor(SDSMainMenuUI::DarkSlateCardColor);
		MainCardBorder->SetPadding(FMargin(48.0f, 40.0f));
		if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(MainCardBorder))
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CardSlot->SetPosition(FVector2D::ZeroVector);
			CardSlot->SetSize(FVector2D(900.0f, 0.0f));
			CardSlot->SetAutoSize(true);
		}

		MainWidgetSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("MainMenuWidgetSwitcher"));
		MainCardBorder->SetContent(MainWidgetSwitcher);

		// ============================================================
		// View 0: Main Menu
		// ============================================================
		UVerticalBox* MainMenuBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MainMenuViewBox"));
		MainWidgetSwitcher->AddChild(MainMenuBox);

		if (UVerticalBoxSlot* AccentSlot = MainMenuBox->AddChildToVerticalBox(SDSMainMenuUI::CreateAccentBar(WidgetTree, TEXT("MainMenuAccentBar"))))
		{
			AccentSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 24.0f));
		}

		UTextBlock* TitleText = SDSMainMenuUI::CreateMenuText(
			WidgetTree, TEXT("MainMenuTitleText"), TEXT("SUPER DEADLY SHOOTER"), 38, FLinearColor::White);
		if (UVerticalBoxSlot* TitleSlot = MainMenuBox->AddChildToVerticalBox(TitleText))
		{
			TitleSlot->SetHorizontalAlignment(HAlign_Center);
			TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		}

		UTextBlock* SubtitleText = SDSMainMenuUI::CreateMenuText(
			WidgetTree, TEXT("MainMenuSubtitleText"), TEXT("PROJECT OF VIOLENT MASSIVE DESTRUCTION"), 16, FLinearColor(0.75f, 0.78f, 0.84f));
		if (UVerticalBoxSlot* SubSlot = MainMenuBox->AddChildToVerticalBox(SubtitleText))
		{
			SubSlot->SetHorizontalAlignment(HAlign_Center);
			SubSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 36.0f));
		}

		StartGameButton = SDSMainMenuUI::CreateMenuButton(
			WidgetTree, TEXT("StartGameButton"), TEXT("StartGameLabel"), TEXT("START GAME"), SDSMainMenuUI::DriedCrimsonColor, 20);
		StartGameButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleStartGameClicked);
		if (UVerticalBoxSlot* BtnSlot = MainMenuBox->AddChildToVerticalBox(StartGameButton))
		{
			BtnSlot->SetHorizontalAlignment(HAlign_Center);
			BtnSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
		}

		SettingsButton = SDSMainMenuUI::CreateMenuButton(
			WidgetTree, TEXT("SettingsButton"), TEXT("SettingsLabel"), TEXT("SETTINGS"), SDSMainMenuUI::SecondaryButtonColor, 18);
		SettingsButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSettingsClicked);
		if (UVerticalBoxSlot* BtnSlot = MainMenuBox->AddChildToVerticalBox(SettingsButton))
		{
			BtnSlot->SetHorizontalAlignment(HAlign_Center);
			BtnSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
		}

		QuitButton = SDSMainMenuUI::CreateMenuButton(
			WidgetTree, TEXT("QuitButton"), TEXT("QuitLabel"), TEXT("QUIT"), SDSMainMenuUI::SecondaryButtonColor, 18);
		QuitButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleQuitClicked);
		if (UVerticalBoxSlot* BtnSlot = MainMenuBox->AddChildToVerticalBox(QuitButton))
		{
			BtnSlot->SetHorizontalAlignment(HAlign_Center);
		}

		// ============================================================
		// View 1: Start Game / Archetype Select
		// ============================================================
		UVerticalBox* ArchetypeViewBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ArchetypeSelectViewBox"));
		MainWidgetSwitcher->AddChild(ArchetypeViewBox);

		if (UVerticalBoxSlot* AccentSlot = ArchetypeViewBox->AddChildToVerticalBox(SDSMainMenuUI::CreateAccentBar(WidgetTree, TEXT("ArchetypeAccentBar"))))
		{
			AccentSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
		}

		UTextBlock* SelectHeader = SDSMainMenuUI::CreateMenuText(
			WidgetTree, TEXT("ArchetypeHeaderText"), TEXT("SELECT OPERATIVE ARCHETYPE"), 28, FLinearColor::White);
		if (UVerticalBoxSlot* HeaderSlot = ArchetypeViewBox->AddChildToVerticalBox(SelectHeader))
		{
			HeaderSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 24.0f));
		}

		UHorizontalBox* CardsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ArchetypeCardsRow"));
		if (UVerticalBoxSlot* RowSlot = ArchetypeViewBox->AddChildToVerticalBox(CardsRow))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 28.0f));
		}

		ArchetypeCardBorders.Reset();
		ArchetypeSelectButtons.Reset();
		ArchetypeNameTexts.Reset();
		ArchetypeStatsTexts.Reset();

		for (int32 Index = 0; Index < ArchetypeOptions.Num(); ++Index)
		{
			const USDSCharacterArchetypeDataAsset* Archetype = ArchetypeOptions[Index];

			UBorder* CardFrame = WidgetTree->ConstructWidget<UBorder>(
				UBorder::StaticClass(), *FString::Printf(TEXT("ArchetypeCardBorder_%d"), Index));
			CardFrame->SetBrushColor(SDSMainMenuUI::UnselectedCardBorderColor);
			CardFrame->SetPadding(FMargin(3.0f));
			if (UHorizontalBoxSlot* CardRowSlot = CardsRow->AddChildToHorizontalBox(CardFrame))
			{
				CardRowSlot->SetPadding(FMargin(10.0f, 0.0f));
			}

			UButton* CardButton = WidgetTree->ConstructWidget<UButton>(
				UButton::StaticClass(), *FString::Printf(TEXT("ArchetypeCardButton_%d"), Index));
			CardButton->SetBackgroundColor(SDSMainMenuUI::UnselectedCardButtonColor);
			CardFrame->SetContent(CardButton);

			if (Index == 0)
			{
				CardButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSelectBobClicked);
			}
			else if (Index == 1)
			{
				CardButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSelectScoutClicked);
			}
			else
			{
				CardButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSelectHeavyClicked);
			}

			UVerticalBox* CardContent = WidgetTree->ConstructWidget<UVerticalBox>(
				UVerticalBox::StaticClass(), *FString::Printf(TEXT("ArchetypeCardContent_%d"), Index));
			CardButton->SetContent(CardContent);

			const FString ArchetypeTitle = Archetype
				? Archetype->ArchetypeName.ToString().ToUpper()
				: FString::Printf(TEXT("ARCHETYPE %d"), Index + 1);
			UTextBlock* NameText = SDSMainMenuUI::CreateMenuText(
				WidgetTree,
				*FString::Printf(TEXT("ArchetypeCardName_%d"), Index),
				ArchetypeTitle,
				20,
				FLinearColor::White);
			if (UVerticalBoxSlot* NameSlot = CardContent->AddChildToVerticalBox(NameText))
			{
				NameSlot->SetHorizontalAlignment(HAlign_Center);
				NameSlot->SetPadding(FMargin(18.0f, 14.0f, 18.0f, 10.0f));
			}

			const FString StatsString = Archetype
				? FString::Printf(
					TEXT("HP: %d\nSPEED: %d\nMELEE: %d\nRANGED: %d"),
					FMath::RoundToInt(Archetype->MaxHealth),
					FMath::RoundToInt(Archetype->MoveSpeed),
					FMath::RoundToInt(Archetype->BaseMeleeDamage),
					FMath::RoundToInt(Archetype->BaseRangedDamage))
				: TEXT("HP: --\nSPEED: --\nMELEE: --\nRANGED: --");
			UTextBlock* StatsText = SDSMainMenuUI::CreateMenuText(
				WidgetTree,
				*FString::Printf(TEXT("ArchetypeCardStats_%d"), Index),
				StatsString,
				15,
				FLinearColor(0.84f, 0.86f, 0.90f));
			if (UVerticalBoxSlot* StatsSlot = CardContent->AddChildToVerticalBox(StatsText))
			{
				StatsSlot->SetHorizontalAlignment(HAlign_Center);
				StatsSlot->SetPadding(FMargin(18.0f, 0.0f, 18.0f, 14.0f));
			}

			ArchetypeCardBorders.Add(CardFrame);
			ArchetypeSelectButtons.Add(CardButton);
			ArchetypeNameTexts.Add(NameText);
			ArchetypeStatsTexts.Add(StatsText);
		}

		UHorizontalBox* ArchetypeActionsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ArchetypeActionsRow"));
		if (UVerticalBoxSlot* ActionsSlot = ArchetypeViewBox->AddChildToVerticalBox(ArchetypeActionsRow))
		{
			ActionsSlot->SetHorizontalAlignment(HAlign_Center);
		}

		LaunchPurgatoryButton = SDSMainMenuUI::CreateMenuButton(
			WidgetTree, TEXT("LaunchPurgatoryButton"), TEXT("LaunchPurgatoryLabel"), TEXT("LAUNCH PURGATORY"), SDSMainMenuUI::DriedCrimsonColor, 18);
		LaunchPurgatoryButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleLaunchPurgatoryClicked);
		if (UHorizontalBoxSlot* LaunchSlot = ArchetypeActionsRow->AddChildToHorizontalBox(LaunchPurgatoryButton))
		{
			LaunchSlot->SetPadding(FMargin(0.0f, 0.0f, 16.0f, 0.0f));
		}

		ArchetypeBackButton = SDSMainMenuUI::CreateMenuButton(
			WidgetTree, TEXT("ArchetypeBackButton"), TEXT("ArchetypeBackLabel"), TEXT("BACK"), SDSMainMenuUI::SecondaryButtonColor, 18);
		ArchetypeBackButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
		ArchetypeActionsRow->AddChildToHorizontalBox(ArchetypeBackButton);

		// ============================================================
		// View 2: Settings Hook
		// ============================================================
		UVerticalBox* SettingsViewBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SettingsViewBox"));
		MainWidgetSwitcher->AddChild(SettingsViewBox);

		if (UVerticalBoxSlot* AccentSlot = SettingsViewBox->AddChildToVerticalBox(SDSMainMenuUI::CreateAccentBar(WidgetTree, TEXT("SettingsAccentBar"))))
		{
			AccentSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));
		}

		UTextBlock* SettingsHeader = SDSMainMenuUI::CreateMenuText(
			WidgetTree, TEXT("SettingsHeaderText"), TEXT("SETTINGS"), 30, FLinearColor::White);
		if (UVerticalBoxSlot* HeaderSlot = SettingsViewBox->AddChildToVerticalBox(SettingsHeader))
		{
			HeaderSlot->SetHorizontalAlignment(HAlign_Center);
			HeaderSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
		}

		UTextBlock* SettingsPlaceholder = SDSMainMenuUI::CreateMenuText(
			WidgetTree,
			TEXT("SettingsPlaceholderText"),
			TEXT("Audio, graphics, and input settings will be configured here."),
			16,
			FLinearColor(0.84f, 0.86f, 0.90f));
		SettingsPlaceholder->SetAutoWrapText(true);
		SettingsPlaceholder->SetWrapTextAt(660.0f);
		if (UVerticalBoxSlot* BodySlot = SettingsViewBox->AddChildToVerticalBox(SettingsPlaceholder))
		{
			BodySlot->SetHorizontalAlignment(HAlign_Center);
			BodySlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 32.0f));
		}

		SettingsBackButton = SDSMainMenuUI::CreateMenuButton(
			WidgetTree, TEXT("SettingsBackButton"), TEXT("SettingsBackLabel"), TEXT("BACK"), SDSMainMenuUI::DriedCrimsonColor, 18);
		SettingsBackButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
		if (UVerticalBoxSlot* BackSlot = SettingsViewBox->AddChildToVerticalBox(SettingsBackButton))
		{
			BackSlot->SetHorizontalAlignment(HAlign_Center);
		}

		MainWidgetSwitcher->SetActiveWidgetIndex(0);
		RefreshArchetypeSelectionVisuals();
	}

	return Super::RebuildWidget();
}

void USDSMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	LoadArchetypeOptions();

	// Default to Bob (index 0), or preserve an existing GameInstance selection if it matches one of the 3 options
	int32 InitialIndex = 0;
	if (const USDSGameInstance* GI = Cast<USDSGameInstance>(GetGameInstance()))
	{
		if (GI->SelectedPlayerArchetype)
		{
			const int32 FoundIndex = ArchetypeOptions.IndexOfByKey(GI->SelectedPlayerArchetype);
			if (FoundIndex != INDEX_NONE)
			{
				InitialIndex = FoundIndex;
			}
		}
	}
	SelectArchetypeIndex(InitialIndex);
}

void USDSMainMenuWidget::NativeDestruct()
{
	if (StartGameButton)
	{
		StartGameButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleStartGameClicked);
	}
	if (SettingsButton)
	{
		SettingsButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSettingsClicked);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleQuitClicked);
	}
	if (ArchetypeSelectButtons.IsValidIndex(0) && ArchetypeSelectButtons[0])
	{
		ArchetypeSelectButtons[0]->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSelectBobClicked);
	}
	if (ArchetypeSelectButtons.IsValidIndex(1) && ArchetypeSelectButtons[1])
	{
		ArchetypeSelectButtons[1]->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSelectScoutClicked);
	}
	if (ArchetypeSelectButtons.IsValidIndex(2) && ArchetypeSelectButtons[2])
	{
		ArchetypeSelectButtons[2]->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSelectHeavyClicked);
	}
	if (LaunchPurgatoryButton)
	{
		LaunchPurgatoryButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleLaunchPurgatoryClicked);
	}
	if (ArchetypeBackButton)
	{
		ArchetypeBackButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}
	if (SettingsBackButton)
	{
		SettingsBackButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}

	Super::NativeDestruct();
}

void USDSMainMenuWidget::LoadArchetypeOptions()
{
	if (ArchetypeOptions.Num() == 3)
	{
		return;
	}

	ArchetypeOptions.Reset();
	static const TCHAR* ArchetypePaths[3] = {
		TEXT("/Game/Characters/Player/DA_PlayerArchetype_Bob.DA_PlayerArchetype_Bob"),
		TEXT("/Game/Characters/Player/DA_Character_Scout.DA_Character_Scout"),
		TEXT("/Game/Characters/Player/DA_Character_Heavy.DA_Character_Heavy")
	};

	for (const TCHAR* Path : ArchetypePaths)
	{
		USDSCharacterArchetypeDataAsset* Loaded = LoadObject<USDSCharacterArchetypeDataAsset>(nullptr, Path);
		if (!Loaded)
		{
			SDS_LOG(Warning, TEXT("USDSMainMenuWidget failed to load archetype asset at %s"), Path);
		}
		ArchetypeOptions.Add(Loaded);
	}
}

void USDSMainMenuWidget::SelectArchetypeIndex(int32 NewIndex)
{
	if (ArchetypeOptions.IsValidIndex(NewIndex))
	{
		SelectedArchetypeIndex = NewIndex;
	}
	else
	{
		SelectedArchetypeIndex = 0;
	}
	RefreshArchetypeSelectionVisuals();
}

void USDSMainMenuWidget::RefreshArchetypeSelectionVisuals()
{
	for (int32 Index = 0; Index < ArchetypeCardBorders.Num(); ++Index)
	{
		const bool bIsSelected = (Index == SelectedArchetypeIndex);
		if (UBorder* CardFrame = ArchetypeCardBorders[Index])
		{
			CardFrame->SetBrushColor(bIsSelected
				? SDSMainMenuUI::SelectedCardBorderColor
				: SDSMainMenuUI::UnselectedCardBorderColor);
		}
		if (ArchetypeSelectButtons.IsValidIndex(Index) && ArchetypeSelectButtons[Index])
		{
			ArchetypeSelectButtons[Index]->SetBackgroundColor(bIsSelected
				? SDSMainMenuUI::DriedCrimsonColor
				: SDSMainMenuUI::UnselectedCardButtonColor);
		}
		if (ArchetypeNameTexts.IsValidIndex(Index) && ArchetypeNameTexts[Index])
		{
			ArchetypeNameTexts[Index]->SetColorAndOpacity(FSlateColor(bIsSelected
				? FLinearColor(1.0f, 0.92f, 0.65f)
				: FLinearColor::White));
		}
	}
}

void USDSMainMenuWidget::HandleStartGameClicked()
{
	if (MainWidgetSwitcher)
	{
		MainWidgetSwitcher->SetActiveWidgetIndex(1);
	}
	RefreshArchetypeSelectionVisuals();
}

void USDSMainMenuWidget::HandleSettingsClicked()
{
	if (MainWidgetSwitcher)
	{
		MainWidgetSwitcher->SetActiveWidgetIndex(2);
	}
	OnSettingsOpened.Broadcast();
}

void USDSMainMenuWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void USDSMainMenuWidget::HandleSelectBobClicked()
{
	SelectArchetypeIndex(0);
}

void USDSMainMenuWidget::HandleSelectScoutClicked()
{
	SelectArchetypeIndex(1);
}

void USDSMainMenuWidget::HandleSelectHeavyClicked()
{
	SelectArchetypeIndex(2);
}

void USDSMainMenuWidget::HandleLaunchPurgatoryClicked()
{
	if (USDSGameInstance* GI = Cast<USDSGameInstance>(GetGameInstance()))
	{
		USDSCharacterArchetypeDataAsset* ChosenArchetype = ArchetypeOptions.IsValidIndex(SelectedArchetypeIndex)
			? ArchetypeOptions[SelectedArchetypeIndex].Get()
			: nullptr;
		if (!ChosenArchetype)
		{
			ChosenArchetype = GI->GetOrLoadSelectedArchetype();
		}
		GI->SetSelectedPlayerArchetype(ChosenArchetype);
	}

	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/L_Purgatory_Main")));
}

void USDSMainMenuWidget::HandleBackToMainMenuClicked()
{
	if (MainWidgetSwitcher)
	{
		MainWidgetSwitcher->SetActiveWidgetIndex(0);
	}
}
