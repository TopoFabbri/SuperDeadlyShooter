#include "UI/SDSEndingScreenWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void USDSEndingScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);

	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &USDSEndingScreenWidget::HandleRestartButtonClicked);
		RestartButton->OnClicked.AddDynamic(this, &USDSEndingScreenWidget::HandleRestartButtonClicked);
	}

	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.RemoveDynamic(this, &USDSEndingScreenWidget::HandleMainMenuButtonClicked);
		MainMenuButton->OnClicked.AddDynamic(this, &USDSEndingScreenWidget::HandleMainMenuButtonClicked);
	}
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

void USDSEndingScreenWidget::FocusDefaultWidget()
{
	if (RestartButton)
	{
		RestartButton->SetUserFocus(GetOwningPlayer());
	}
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
