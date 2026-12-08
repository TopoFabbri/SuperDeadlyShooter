#include "Tools/SDSBuildSettingsMenuCommandlet.h"

#include "SuperDeadlyShooter.h"
#include "UI/SDSSettingsMenuWidget.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"
#endif

USDSBuildSettingsMenuCommandlet::USDSBuildSettingsMenuCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

#if WITH_EDITOR
namespace
{
	const FLinearColor DarkSlateBg(0.08f, 0.09f, 0.11f, 0.95f);
	const FLinearColor DriedCrimsonBtn(0.49f, 0.11f, 0.11f, 1.0f);
	const FLinearColor LabelTextColor(0.90f, 0.90f, 0.92f, 1.0f);

	UTextBlock* MakeLabel(UWidgetTree* Tree, const FName& Name, const FString& Text, int32 FontSize = 18)
	{
		UTextBlock* TB = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		TB->SetText(FText::FromString(Text));
		TB->SetColorAndOpacity(FSlateColor(LabelTextColor));
		FSlateFontInfo FontInfo = TB->GetFont();
		FontInfo.Size = FontSize;
		TB->SetFont(FontInfo);
		return TB;
	}

	UButton* MakeButton(UWidgetTree* Tree, const FName& BtnName, const FString& Label)
	{
		UButton* Btn = Tree->ConstructWidget<UButton>(UButton::StaticClass(), BtnName);
		Btn->SetBackgroundColor(DriedCrimsonBtn);
		UTextBlock* TB = MakeLabel(Tree, FName(*(BtnName.ToString() + TEXT("_Label"))), Label, 18);
		Btn->AddChild(TB);
		return Btn;
	}

	UHorizontalBox* MakeRow(UWidgetTree* Tree, const FName& RowName, const FString& LabelText, UWidget* Control, UWidget* ValueWidget = nullptr)
	{
		UHorizontalBox* Row = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), RowName);
		UTextBlock* Label = MakeLabel(Tree, FName(*(RowName.ToString() + TEXT("_Label"))), LabelText, 16);

		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);
			LabelSlot->SetPadding(FMargin(0.0f, 4.0f, 16.0f, 4.0f));
		}

		if (UHorizontalBoxSlot* CtrlSlot = Row->AddChildToHorizontalBox(Control))
		{
			CtrlSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			CtrlSlot->SetVerticalAlignment(VAlign_Center);
			CtrlSlot->SetPadding(FMargin(0.0f, 4.0f, 8.0f, 4.0f));
		}

		if (ValueWidget)
		{
			if (UHorizontalBoxSlot* ValSlot = Row->AddChildToHorizontalBox(ValueWidget))
			{
				ValSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
				ValSlot->SetVerticalAlignment(VAlign_Center);
				ValSlot->SetPadding(FMargin(8.0f, 4.0f, 0.0f, 4.0f));
			}
		}

		return Row;
	}
}
#endif

int32 USDSBuildSettingsMenuCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const FString SettingsPkgPath = TEXT("/Game/UI/WBP_SettingsMenu");
	UPackage* SettingsPkg = CreatePackage(*SettingsPkgPath);
	if (!SettingsPkg)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to create package for %s."), *SettingsPkgPath);
		return 1;
	}
	SettingsPkg->FullyLoad();

	UWidgetBlueprint* SettingsBP = FindObject<UWidgetBlueprint>(SettingsPkg, TEXT("WBP_SettingsMenu"));
	if (!SettingsBP)
	{
		SettingsBP = Cast<UWidgetBlueprint>(
			FKismetEditorUtilities::CreateBlueprint(
				USDSSettingsMenuWidget::StaticClass(),
				SettingsPkg,
				FName(TEXT("WBP_SettingsMenu")),
				BPTYPE_Normal,
				UWidgetBlueprint::StaticClass(),
				UWidgetBlueprintGeneratedClass::StaticClass()));
	}

	if (!SettingsBP || !SettingsBP->WidgetTree)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to create WBP_SettingsMenu WidgetBlueprint."));
		return 1;
	}

	UWidgetTree* Tree = SettingsBP->WidgetTree;
	UBorder* RootBorder = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("RootBorder"));
	RootBorder->SetBrushColor(DarkSlateBg);
	RootBorder->SetPadding(FMargin(32.0f));
	Tree->RootWidget = RootBorder;

	UVerticalBox* MainVBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MainVBox"));
	RootBorder->AddChild(MainVBox);

	MainVBox->AddChildToVerticalBox(MakeLabel(Tree, TEXT("SettingsTitle"), TEXT("SETTINGS"), 28));

	// Audio
	USlider* MasterSlider = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("MasterVolumeSlider"));
	UTextBlock* MasterVal = MakeLabel(Tree, TEXT("MasterVolumeValueText"), TEXT("100%"), 16);
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_MasterVolume"), TEXT("Master Volume"), MasterSlider, MasterVal));

	USlider* MusicSlider = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("MusicVolumeSlider"));
	UTextBlock* MusicVal = MakeLabel(Tree, TEXT("MusicVolumeValueText"), TEXT("100%"), 16);
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_MusicVolume"), TEXT("Music Volume"), MusicSlider, MusicVal));

	USlider* SFXSlider = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("SFXVolumeSlider"));
	UTextBlock* SFXVal = MakeLabel(Tree, TEXT("SFXVolumeValueText"), TEXT("100%"), 16);
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_SFXVolume"), TEXT("SFX Volume"), SFXSlider, SFXVal));

	// Display
	UComboBoxString* WindowModeCB = Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("WindowModeComboBox"));
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_WindowMode"), TEXT("Window Mode"), WindowModeCB));

	UComboBoxString* ResolutionCB = Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("ResolutionComboBox"));
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_Resolution"), TEXT("Resolution"), ResolutionCB));

	UCheckBox* VSyncCB = Tree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), TEXT("VSyncCheckBox"));
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_VSync"), TEXT("VSync"), VSyncCB));

	UComboBoxString* QualityCB = Tree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("QualityComboBox"));
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_Quality"), TEXT("Graphics Quality"), QualityCB));

	// Controls
	USlider* SensSlider = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("MouseSensitivitySlider"));
	UTextBlock* SensVal = MakeLabel(Tree, TEXT("MouseSensitivityValueText"), TEXT("1.00x"), 16);
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_MouseSensitivity"), TEXT("Mouse Sensitivity"), SensSlider, SensVal));

	UCheckBox* InvertYCB = Tree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), TEXT("InvertYCheckBox"));
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_InvertY"), TEXT("Invert Y-Axis"), InvertYCB));

	UCheckBox* AimAssistCB = Tree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(), TEXT("AimAssistCheckBox"));
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_AimAssist"), TEXT("Aim Assist"), AimAssistCB));

	USlider* AimAssistStrengthSlider = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("AimAssistStrengthSlider"));
	UTextBlock* AimAssistStrengthVal = MakeLabel(Tree, TEXT("AimAssistStrengthValueText"), TEXT("70%"), 16);
	MainVBox->AddChildToVerticalBox(MakeRow(Tree, TEXT("Row_AimAssistStrength"), TEXT("Aim Assist Strength"), AimAssistStrengthSlider, AimAssistStrengthVal));

	// Actions
	UHorizontalBox* ActionsRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ActionsRow"));
	ActionsRow->AddChildToHorizontalBox(MakeButton(Tree, TEXT("ApplyButton"), TEXT("APPLY")));
	ActionsRow->AddChildToHorizontalBox(MakeButton(Tree, TEXT("ResetDefaultsButton"), TEXT("RESET DEFAULTS")));
	ActionsRow->AddChildToHorizontalBox(MakeButton(Tree, TEXT("BackButton"), TEXT("BACK")));
	if (UVerticalBoxSlot* ActionsSlot = MainVBox->AddChildToVerticalBox(ActionsRow))
	{
		ActionsSlot->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));
	}

	SettingsBP->WidgetVariableNameToGuidMap.Empty();
	Tree->ForEachWidget([SettingsBP](UWidget* Widget)
	{
		if (Widget)
		{
			SettingsBP->WidgetVariableNameToGuidMap.Add(Widget->GetFName(), FGuid::NewGuid());
		}
	});

	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(SettingsBP);
	FKismetEditorUtilities::CompileBlueprint(SettingsBP);
	FAssetRegistryModule::AssetCreated(SettingsBP);
	SettingsPkg->MarkPackageDirty();

	const FString SettingsFilename = FPackageName::LongPackageNameToFilename(SettingsPkgPath, FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SaveArgs.SaveFlags = SAVE_NoError;
	const bool bSavedSettings = UPackage::SavePackage(SettingsPkg, SettingsBP, *SettingsFilename, SaveArgs);
	if (!bSavedSettings)
	{
		UE_LOG(LogSuperDeadlyShooter, Error, TEXT("Failed to save %s."), *SettingsPkgPath);
		return 1;
	}

	// Embed into WBP_MainMenu View 2 if MenuSwitcher exists
	if (UWidgetBlueprint* MainMenuBP = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/WBP_MainMenu.WBP_MainMenu")))
	{
		if (MainMenuBP->WidgetTree)
		{
			if (UWidgetSwitcher* Switcher = Cast<UWidgetSwitcher>(MainMenuBP->WidgetTree->FindWidget(TEXT("MenuSwitcher"))))
			{
				if (!MainMenuBP->WidgetTree->FindWidget(TEXT("SettingsMenuWidget")) && SettingsBP->GeneratedClass)
				{
					UUserWidget* EmbeddedSettings = MainMenuBP->WidgetTree->ConstructWidget<UUserWidget>(TSubclassOf<UUserWidget>(SettingsBP->GeneratedClass.Get()), TEXT("SettingsMenuWidget"));
					if (EmbeddedSettings)
					{
						if (Switcher->GetNumWidgets() > 2)
						{
							if (UPanelWidget* SettingsViewPanel = Cast<UPanelWidget>(Switcher->GetWidgetAtIndex(2)))
							{
								SettingsViewPanel->ClearChildren();
								SettingsViewPanel->AddChild(EmbeddedSettings);
							}
							else
							{
								Switcher->AddChild(EmbeddedSettings);
							}
						}
						else
						{
							Switcher->AddChild(EmbeddedSettings);
						}
						MainMenuBP->WidgetVariableNameToGuidMap.Remove(TEXT("SettingsHeaderText"));
						MainMenuBP->WidgetVariableNameToGuidMap.Remove(TEXT("SettingsPlaceholderText"));
						MainMenuBP->WidgetVariableNameToGuidMap.Remove(TEXT("SettingsBackButton"));
						FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(MainMenuBP);
						FKismetEditorUtilities::CompileBlueprint(MainMenuBP);
						UPackage* MainMenuPkg = MainMenuBP->GetOutermost();
						MainMenuPkg->MarkPackageDirty();
						const FString MainMenuFilename = FPackageName::LongPackageNameToFilename(TEXT("/Game/UI/WBP_MainMenu"), FPackageName::GetAssetPackageExtension());
						UPackage::SavePackage(MainMenuPkg, MainMenuBP, *MainMenuFilename, SaveArgs);
					}
				}
			}
		}
	}

	UE_LOG(LogSuperDeadlyShooter, Display, TEXT("Successfully built and saved %s."), *SettingsPkgPath);
	return 0;
#else
	return 1;
#endif
}
