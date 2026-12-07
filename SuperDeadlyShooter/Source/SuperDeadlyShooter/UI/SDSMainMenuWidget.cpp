#include "UI/SDSMainMenuWidget.h"

#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Core/SDSGameInstance.h"
#include "Core/SDSGameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SuperDeadlyShooter.h"
#include "UI/SDSSettingsMenuWidget.h"

namespace SDSMainMenuUI
{
	static const FLinearColor DriedCrimsonColor(0.49f, 0.11f, 0.11f, 1.0f);
	static const FLinearColor UnselectedCardButtonColor(0.13f, 0.14f, 0.16f, 1.0f);
	static const FLinearColor SelectedNameColor(1.0f, 0.92f, 0.65f, 1.0f);
}

void USDSMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);

	LoadArchetypeOptions();
	PopulateArchetypeCards();

	if (StartGameButton)
	{
		StartGameButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleStartGameClicked);
	}
	if (SettingsButton)
	{
		SettingsButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSettingsClicked);
	}
	if (QuitButton)
	{
#if PLATFORM_ANDROID
		QuitButton->SetVisibility(ESlateVisibility::Collapsed);
#else
		QuitButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleQuitClicked);
#endif
	}
	if (BobButton)
	{
		BobButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSelectBobClicked);
	}
	if (ScoutButton)
	{
		ScoutButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSelectScoutClicked);
	}
	if (HeavyButton)
	{
		HeavyButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleSelectHeavyClicked);
	}
	if (LaunchButton)
	{
		LaunchButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleLaunchPurgatoryClicked);
	}
	if (ArchetypeBackButton)
	{
		ArchetypeBackButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}
	if (SettingsBackButton)
	{
		SettingsBackButton->OnClicked.AddDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}
	if (SettingsMenuWidget)
	{
		SettingsMenuWidget->OnBackRequested.AddDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}

	if (const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings())
	{
		Settings->ApplyAudioSettings(this);
	}

	if (MenuSwitcher)
	{
		MenuSwitcher->SetActiveWidgetIndex(0);
	}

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
	FocusDefaultWidget();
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
	if (BobButton)
	{
		BobButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSelectBobClicked);
	}
	if (ScoutButton)
	{
		ScoutButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSelectScoutClicked);
	}
	if (HeavyButton)
	{
		HeavyButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleSelectHeavyClicked);
	}
	if (LaunchButton)
	{
		LaunchButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleLaunchPurgatoryClicked);
	}
	if (ArchetypeBackButton)
	{
		ArchetypeBackButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}
	if (SettingsBackButton)
	{
		SettingsBackButton->OnClicked.RemoveDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
	}
	if (SettingsMenuWidget)
	{
		SettingsMenuWidget->OnBackRequested.RemoveDynamic(this, &USDSMainMenuWidget::HandleBackToMainMenuClicked);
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

void USDSMainMenuWidget::PopulateArchetypeCards()
{
	UTextBlock* NameTexts[3] = { BobNameText.Get(), ScoutNameText.Get(), HeavyNameText.Get() };
	UTextBlock* StatsTexts[3] = { BobStatsText.Get(), ScoutStatsText.Get(), HeavyStatsText.Get() };

	for (int32 Index = 0; Index < 3; ++Index)
	{
		const USDSCharacterArchetypeDataAsset* Archetype = ArchetypeOptions.IsValidIndex(Index)
			? ArchetypeOptions[Index].Get()
			: nullptr;

		if (NameTexts[Index])
		{
			const FString ArchetypeTitle = Archetype
				? Archetype->ArchetypeName.ToString().ToUpper()
				: FString::Printf(TEXT("ARCHETYPE %d"), Index + 1);
			NameTexts[Index]->SetText(FText::FromString(ArchetypeTitle));
		}

		if (StatsTexts[Index])
		{
			const FString StatsString = Archetype
				? FString::Printf(
					TEXT("HP: %d\nSPEED: %d\nMELEE: %d\nRANGED: %d"),
					FMath::RoundToInt(Archetype->MaxHealth),
					FMath::RoundToInt(Archetype->MoveSpeed),
					FMath::RoundToInt(Archetype->BaseMeleeDamage),
					FMath::RoundToInt(Archetype->BaseRangedDamage))
				: TEXT("HP: --\nSPEED: --\nMELEE: --\nRANGED: --");
			StatsTexts[Index]->SetText(FText::FromString(StatsString));
		}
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
	UButton* ArchetypeButtons[3] = { BobButton.Get(), ScoutButton.Get(), HeavyButton.Get() };
	UTextBlock* NameTexts[3] = { BobNameText.Get(), ScoutNameText.Get(), HeavyNameText.Get() };

	for (int32 Index = 0; Index < 3; ++Index)
	{
		const bool bIsSelected = (Index == SelectedArchetypeIndex);
		if (ArchetypeButtons[Index])
		{
			ArchetypeButtons[Index]->SetBackgroundColor(bIsSelected
				? SDSMainMenuUI::DriedCrimsonColor
				: SDSMainMenuUI::UnselectedCardButtonColor);
		}
		if (NameTexts[Index])
		{
			NameTexts[Index]->SetColorAndOpacity(FSlateColor(bIsSelected
				? SDSMainMenuUI::SelectedNameColor
				: FLinearColor::White));
		}
	}

	if (SelectedArchetypeSummaryText)
	{
		const USDSCharacterArchetypeDataAsset* SelectedArchetype = ArchetypeOptions.IsValidIndex(SelectedArchetypeIndex)
			? ArchetypeOptions[SelectedArchetypeIndex].Get()
			: nullptr;
		if (SelectedArchetype)
		{
			const FString Summary = FString::Printf(
				TEXT("SELECTED: %s (HP %d | SPD %d)"),
				*SelectedArchetype->ArchetypeName.ToString().ToUpper(),
				FMath::RoundToInt(SelectedArchetype->MaxHealth),
				FMath::RoundToInt(SelectedArchetype->MoveSpeed));
			SelectedArchetypeSummaryText->SetText(FText::FromString(Summary));
		}
		else
		{
			SelectedArchetypeSummaryText->SetText(FText::GetEmpty());
		}
	}
}

void USDSMainMenuWidget::HandleStartGameClicked()
{
	if (MenuSwitcher)
	{
		MenuSwitcher->SetActiveWidgetIndex(1);
	}
	RefreshArchetypeSelectionVisuals();
	FocusDefaultWidget();
}

void USDSMainMenuWidget::HandleSettingsClicked()
{
	if (MenuSwitcher)
	{
		MenuSwitcher->SetActiveWidgetIndex(2);
	}
	if (SettingsMenuWidget)
	{
		SettingsMenuWidget->RefreshFromSettings();
	}
	OnSettingsOpened.Broadcast();
	FocusDefaultWidget();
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
	if (MenuSwitcher)
	{
		MenuSwitcher->SetActiveWidgetIndex(0);
	}
	FocusDefaultWidget();
}

void USDSMainMenuWidget::FocusDefaultWidget()
{
	const int32 ActiveIdx = MenuSwitcher ? MenuSwitcher->GetActiveWidgetIndex() : 0;
	if (ActiveIdx == 1)
	{
		if (BobButton)
		{
			BobButton->SetUserFocus(GetOwningPlayer());
		}
	}
	else if (ActiveIdx == 2)
	{
		if (SettingsMenuWidget)
		{
			SettingsMenuWidget->FocusDefaultWidget();
		}
		else if (SettingsBackButton)
		{
			SettingsBackButton->SetUserFocus(GetOwningPlayer());
		}
	}
	else if (StartGameButton)
	{
		StartGameButton->SetUserFocus(GetOwningPlayer());
	}
}

FReply USDSMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right)
	{
		const int32 ActiveIdx = MenuSwitcher ? MenuSwitcher->GetActiveWidgetIndex() : 0;
		if (ActiveIdx == 1 || ActiveIdx == 2)
		{
			HandleBackToMainMenuClicked();
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
