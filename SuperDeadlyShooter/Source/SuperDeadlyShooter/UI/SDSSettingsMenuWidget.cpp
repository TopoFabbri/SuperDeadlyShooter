#include "UI/SDSSettingsMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/PanelWidget.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Core/SDSGameUserSettings.h"

namespace
{
	const FString WindowModeOptions[] = { TEXT("Fullscreen"), TEXT("Windowed Fullscreen"), TEXT("Windowed") };
	const FString ResolutionOptions[] = { TEXT("1280x720"), TEXT("1600x900"), TEXT("1920x1080"), TEXT("2560x1440"), TEXT("3840x2160") };
	const FString QualityOptions[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") };

	EWindowMode::Type StringToWindowMode(const FString& Option)
	{
		if (Option == TEXT("Fullscreen")) return EWindowMode::Fullscreen;
		if (Option == TEXT("Windowed")) return EWindowMode::Windowed;
		return EWindowMode::WindowedFullscreen;
	}

	FString WindowModeToString(EWindowMode::Type Mode)
	{
		switch (Mode)
		{
		case EWindowMode::Fullscreen: return TEXT("Fullscreen");
		case EWindowMode::Windowed: return TEXT("Windowed");
		case EWindowMode::WindowedFullscreen:
		default: return TEXT("Windowed Fullscreen");
		}
	}

	FIntPoint StringToResolution(const FString& Option)
	{
		FString Left, Right;
		if (Option.Split(TEXT("x"), &Left, &Right))
		{
			return FIntPoint(FCString::Atoi(*Left), FCString::Atoi(*Right));
		}
		return FIntPoint(1920, 1080);
	}

	int32 StringToQualityLevel(const FString& Option)
	{
		if (Option == TEXT("Low")) return 0;
		if (Option == TEXT("Medium")) return 1;
		if (Option == TEXT("High")) return 2;
		if (Option == TEXT("Epic")) return 3;
		return 2;
	}

	FString QualityLevelToString(int32 Level)
	{
		switch (Level)
		{
		case 0: return TEXT("Low");
		case 1: return TEXT("Medium");
		case 2: return TEXT("High");
		case 3: return TEXT("Epic");
		default: return TEXT("High");
		}
	}
}

void USDSSettingsMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);

	TArray<UWidget*> CollectedControls;
	if (WidgetTree && WidgetTree->RootWidget)
	{
		TFunction<void(UWidget*)> CollectControls = [&](UWidget* Widget)
		{
			if (!Widget)
			{
				return;
			}
			const ESlateVisibility Vis = Widget->GetVisibility();
			if (Vis == ESlateVisibility::Collapsed || Vis == ESlateVisibility::Hidden)
			{
				return;
			}
			if (Widget->IsA<UComboBoxString>() || Widget->IsA<USlider>() || Widget->IsA<UCheckBox>())
			{
				CollectedControls.Add(Widget);
				return;
			}
			if (UPanelWidget* Panel = Cast<UPanelWidget>(Widget))
			{
				const int32 NumChildren = Panel->GetChildrenCount();
				for (int32 i = 0; i < NumChildren; ++i)
				{
					CollectControls(Panel->GetChildAt(i));
				}
			}
		};
		CollectControls(WidgetTree->RootWidget);
	}

	for (int32 i = 0; i + 1 < CollectedControls.Num(); ++i)
	{
		CollectedControls[i]->SetNavigationRuleExplicit(EUINavigation::Down, CollectedControls[i + 1]);
		CollectedControls[i + 1]->SetNavigationRuleExplicit(EUINavigation::Up, CollectedControls[i]);
	}

	FirstNavigableControl = CollectedControls.Num() > 0 ? CollectedControls[0] : nullptr;

	if (CollectedControls.Num() > 0)
	{
		UWidget* LastControl = CollectedControls.Last();
		if (ApplyButton)
		{
			LastControl->SetNavigationRuleExplicit(EUINavigation::Down, ApplyButton);
			ApplyButton->SetNavigationRuleExplicit(EUINavigation::Up, LastControl);
		}
		if (ResetDefaultsButton)
		{
			ResetDefaultsButton->SetNavigationRuleExplicit(EUINavigation::Up, LastControl);
		}
		if (BackButton)
		{
			BackButton->SetNavigationRuleExplicit(EUINavigation::Up, LastControl);
		}
	}

	if (ApplyButton && ResetDefaultsButton)
	{
		ApplyButton->SetNavigationRuleExplicit(EUINavigation::Right, ResetDefaultsButton);
		ResetDefaultsButton->SetNavigationRuleExplicit(EUINavigation::Left, ApplyButton);
	}
	if (ResetDefaultsButton && BackButton)
	{
		ResetDefaultsButton->SetNavigationRuleExplicit(EUINavigation::Right, BackButton);
		BackButton->SetNavigationRuleExplicit(EUINavigation::Left, ResetDefaultsButton);
	}

	PopulateComboBoxes();

	if (MasterVolumeSlider)
	{
		MasterVolumeSlider->SetMinValue(0.0f);
		MasterVolumeSlider->SetMaxValue(1.0f);
		MasterVolumeSlider->OnValueChanged.AddDynamic(this, &USDSSettingsMenuWidget::HandleMasterVolumeChanged);
	}

	if (MusicVolumeSlider)
	{
		MusicVolumeSlider->SetMinValue(0.0f);
		MusicVolumeSlider->SetMaxValue(1.0f);
		MusicVolumeSlider->OnValueChanged.AddDynamic(this, &USDSSettingsMenuWidget::HandleMusicVolumeChanged);
	}

	if (SFXVolumeSlider)
	{
		SFXVolumeSlider->SetMinValue(0.0f);
		SFXVolumeSlider->SetMaxValue(1.0f);
		SFXVolumeSlider->OnValueChanged.AddDynamic(this, &USDSSettingsMenuWidget::HandleSFXVolumeChanged);
	}

	if (MouseSensitivitySlider)
	{
		MouseSensitivitySlider->SetMinValue(0.1f);
		MouseSensitivitySlider->SetMaxValue(3.0f);
		MouseSensitivitySlider->OnValueChanged.AddDynamic(this, &USDSSettingsMenuWidget::HandleMouseSensitivityChanged);
	}

	if (TouchSensitivitySlider)
	{
		TouchSensitivitySlider->SetMinValue(0.2f);
		TouchSensitivitySlider->SetMaxValue(3.0f);
		TouchSensitivitySlider->OnValueChanged.AddDynamic(this, &USDSSettingsMenuWidget::HandleTouchSensitivityChanged);
	}

	if (AimAssistStrengthSlider)
	{
		AimAssistStrengthSlider->SetMinValue(0.0f);
		AimAssistStrengthSlider->SetMaxValue(1.0f);
		AimAssistStrengthSlider->OnValueChanged.AddDynamic(this, &USDSSettingsMenuWidget::HandleAimAssistStrengthChanged);
	}

#if PLATFORM_ANDROID
	auto CollapseDesktopRow = [](UWidget* Widget)
	{
		if (!Widget) { return; }
		if (UHorizontalBox* ParentRow = Cast<UHorizontalBox>(Widget->GetParent()))
		{
			ParentRow->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Widget->SetVisibility(ESlateVisibility::Collapsed);
		}
	};
	CollapseDesktopRow(WindowModeComboBox);
	CollapseDesktopRow(ResolutionComboBox);
	CollapseDesktopRow(VSyncCheckBox);
#endif

	if (ApplyButton)
	{
		ApplyButton->OnClicked.AddDynamic(this, &USDSSettingsMenuWidget::HandleApplyClicked);
	}

	if (ResetDefaultsButton)
	{
		ResetDefaultsButton->OnClicked.AddDynamic(this, &USDSSettingsMenuWidget::HandleResetDefaultsClicked);
	}

	if (BackButton)
	{
		BackButton->OnClicked.AddDynamic(this, &USDSSettingsMenuWidget::HandleBackClicked);
	}

	RefreshFromSettings();
}

void USDSSettingsMenuWidget::NativeDestruct()
{
	if (MasterVolumeSlider)
	{
		MasterVolumeSlider->OnValueChanged.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleMasterVolumeChanged);
	}
	if (MusicVolumeSlider)
	{
		MusicVolumeSlider->OnValueChanged.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleMusicVolumeChanged);
	}
	if (SFXVolumeSlider)
	{
		SFXVolumeSlider->OnValueChanged.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleSFXVolumeChanged);
	}
	if (MouseSensitivitySlider)
	{
		MouseSensitivitySlider->OnValueChanged.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleMouseSensitivityChanged);
	}
	if (TouchSensitivitySlider)
	{
		TouchSensitivitySlider->OnValueChanged.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleTouchSensitivityChanged);
	}
	if (AimAssistStrengthSlider)
	{
		AimAssistStrengthSlider->OnValueChanged.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleAimAssistStrengthChanged);
	}
	if (ApplyButton)
	{
		ApplyButton->OnClicked.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleApplyClicked);
	}
	if (ResetDefaultsButton)
	{
		ResetDefaultsButton->OnClicked.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleResetDefaultsClicked);
	}
	if (BackButton)
	{
		BackButton->OnClicked.RemoveDynamic(this, &USDSSettingsMenuWidget::HandleBackClicked);
	}

	Super::NativeDestruct();
}

void USDSSettingsMenuWidget::PopulateComboBoxes()
{
	if (WindowModeComboBox)
	{
		WindowModeComboBox->ClearOptions();
		for (const FString& Option : WindowModeOptions)
		{
			WindowModeComboBox->AddOption(Option);
		}
	}

	if (ResolutionComboBox)
	{
		ResolutionComboBox->ClearOptions();
		for (const FString& Option : ResolutionOptions)
		{
			ResolutionComboBox->AddOption(Option);
		}
	}

	if (QualityComboBox)
	{
		QualityComboBox->ClearOptions();
		for (const FString& Option : QualityOptions)
		{
			QualityComboBox->AddOption(Option);
		}
	}
}

void USDSSettingsMenuWidget::RefreshFromSettings()
{
	const USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	if (!Settings)
	{
		return;
	}

	if (MasterVolumeSlider)
	{
		MasterVolumeSlider->SetValue(Settings->GetMasterVolume());
		UpdateVolumeText(MasterVolumeValueText, Settings->GetMasterVolume());
	}

	if (MusicVolumeSlider)
	{
		MusicVolumeSlider->SetValue(Settings->GetMusicVolume());
		UpdateVolumeText(MusicVolumeValueText, Settings->GetMusicVolume());
	}

	if (SFXVolumeSlider)
	{
		SFXVolumeSlider->SetValue(Settings->GetSFXVolume());
		UpdateVolumeText(SFXVolumeValueText, Settings->GetSFXVolume());
	}

	if (WindowModeComboBox)
	{
		WindowModeComboBox->SetSelectedOption(WindowModeToString(Settings->GetFullscreenMode()));
	}

	if (ResolutionComboBox)
	{
		const FIntPoint Res = Settings->GetScreenResolution();
		const FString ResString = FString::Printf(TEXT("%dx%d"), Res.X, Res.Y);
		if (ResolutionComboBox->FindOptionIndex(ResString) == INDEX_NONE)
		{
			ResolutionComboBox->AddOption(ResString);
		}
		ResolutionComboBox->SetSelectedOption(ResString);
	}

	if (VSyncCheckBox)
	{
		VSyncCheckBox->SetIsChecked(Settings->IsVSyncEnabled());
	}

	if (QualityComboBox)
	{
		QualityComboBox->SetSelectedOption(QualityLevelToString(Settings->GetOverallScalabilityLevel()));
	}

	if (ShowFPSCheckBox)
	{
		ShowFPSCheckBox->SetIsChecked(Settings->bShowFPS);
	}

	if (MouseSensitivitySlider)
	{
		MouseSensitivitySlider->SetValue(Settings->GetMouseSensitivity());
		UpdateSensitivityText(Settings->GetMouseSensitivity());
	}

	if (InvertYCheckBox)
	{
		InvertYCheckBox->SetIsChecked(Settings->GetInvertY());
	}

	if (TouchSensitivitySlider)
	{
		TouchSensitivitySlider->SetValue(Settings->GetTouchSensitivity());
		if (TouchSensitivityValueText)
		{
			TouchSensitivityValueText->SetText(FText::FromString(FString::Printf(TEXT("%.2fx"), Settings->GetTouchSensitivity())));
		}
	}

	if (AutoFireCheckBox)
	{
		AutoFireCheckBox->SetIsChecked(Settings->GetTouchAutoFire());
	}

	if (ToggleAimCheckBox)
	{
		ToggleAimCheckBox->SetIsChecked(Settings->GetToggleAim());
	}

	if (AimAssistCheckBox)
	{
		AimAssistCheckBox->SetIsChecked(Settings->GetAimAssistEnabled());
	}

	if (AimAssistStrengthSlider)
	{
		const float Strength = Settings->GetAimAssistStrength();
		AimAssistStrengthSlider->SetValue(Strength);
		if (AimAssistStrengthValueText)
		{
			AimAssistStrengthValueText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Strength * 100.0f))));
		}
	}
}

void USDSSettingsMenuWidget::FocusDefaultWidget()
{
	if (UWidget* Target = FirstNavigableControl.Get())
	{
		Target->SetUserFocus(GetOwningPlayer());
	}
	else if (QualityComboBox)
	{
		QualityComboBox->SetUserFocus(GetOwningPlayer());
	}
	else if (ApplyButton)
	{
		ApplyButton->SetUserFocus(GetOwningPlayer());
	}
}

FReply USDSSettingsMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right)
	{
		HandleBackClicked();
		return FReply::Handled();
	}
	if (InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Top)
	{
		HandleApplyClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void USDSSettingsMenuWidget::UpdateVolumeText(UTextBlock* TextWidget, float Value) const
{
	if (TextWidget)
	{
		TextWidget->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.0f))));
	}
}

void USDSSettingsMenuWidget::UpdateSensitivityText(float Value) const
{
	if (MouseSensitivityValueText)
	{
		MouseSensitivityValueText->SetText(FText::FromString(FString::Printf(TEXT("%.2fx"), Value)));
	}
}

void USDSSettingsMenuWidget::HandleMasterVolumeChanged(float Value)
{
	UpdateVolumeText(MasterVolumeValueText, Value);
}

void USDSSettingsMenuWidget::HandleMusicVolumeChanged(float Value)
{
	UpdateVolumeText(MusicVolumeValueText, Value);
}

void USDSSettingsMenuWidget::HandleSFXVolumeChanged(float Value)
{
	UpdateVolumeText(SFXVolumeValueText, Value);
}

void USDSSettingsMenuWidget::HandleMouseSensitivityChanged(float Value)
{
	UpdateSensitivityText(Value);
}

void USDSSettingsMenuWidget::HandleTouchSensitivityChanged(float Value)
{
	if (TouchSensitivityValueText)
	{
		TouchSensitivityValueText->SetText(FText::FromString(FString::Printf(TEXT("%.2fx"), Value)));
	}
}

void USDSSettingsMenuWidget::HandleAimAssistStrengthChanged(float Value)
{
	if (AimAssistStrengthValueText)
	{
		AimAssistStrengthValueText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.0f))));
	}
}

void USDSSettingsMenuWidget::HandleApplyClicked()
{
	USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	if (!Settings)
	{
		return;
	}

	if (MasterVolumeSlider)
	{
		Settings->SetMasterVolume(MasterVolumeSlider->GetValue());
	}
	if (MusicVolumeSlider)
	{
		Settings->SetMusicVolume(MusicVolumeSlider->GetValue());
	}
	if (SFXVolumeSlider)
	{
		Settings->SetSFXVolume(SFXVolumeSlider->GetValue());
	}
#if !PLATFORM_ANDROID
	if (WindowModeComboBox)
	{
		Settings->SetFullscreenMode(StringToWindowMode(WindowModeComboBox->GetSelectedOption()));
	}
	if (ResolutionComboBox)
	{
		Settings->SetScreenResolution(StringToResolution(ResolutionComboBox->GetSelectedOption()));
	}
	if (VSyncCheckBox)
	{
		Settings->SetVSyncEnabled(VSyncCheckBox->IsChecked());
	}
#endif
	if (QualityComboBox)
	{
		Settings->SetOverallScalabilityLevel(StringToQualityLevel(QualityComboBox->GetSelectedOption()));
	}
	if (ShowFPSCheckBox)
	{
		Settings->bShowFPS = ShowFPSCheckBox->IsChecked();
	}
	if (MouseSensitivitySlider)
	{
		Settings->SetMouseSensitivity(MouseSensitivitySlider->GetValue());
	}
	if (InvertYCheckBox)
	{
		Settings->SetInvertY(InvertYCheckBox->IsChecked());
	}
	if (TouchSensitivitySlider)
	{
		Settings->SetTouchSensitivity(TouchSensitivitySlider->GetValue());
	}
	if (AutoFireCheckBox)
	{
		Settings->SetTouchAutoFire(AutoFireCheckBox->IsChecked());
	}
	if (ToggleAimCheckBox)
	{
		Settings->SetToggleAim(ToggleAimCheckBox->IsChecked());
	}
	if (AimAssistCheckBox)
	{
		Settings->SetAimAssistEnabled(AimAssistCheckBox->IsChecked());
	}
	if (AimAssistStrengthSlider)
	{
		Settings->SetAimAssistStrength(AimAssistStrengthSlider->GetValue());
	}

	Settings->ApplyAllSettings(this);
}

void USDSSettingsMenuWidget::HandleResetDefaultsClicked()
{
	USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings();
	if (!Settings)
	{
		return;
	}

	Settings->SetToDefaults();
	Settings->ApplyAllSettings(this);
	RefreshFromSettings();
}

void USDSSettingsMenuWidget::HandleBackClicked()
{
	OnBackRequested.Broadcast();
}
