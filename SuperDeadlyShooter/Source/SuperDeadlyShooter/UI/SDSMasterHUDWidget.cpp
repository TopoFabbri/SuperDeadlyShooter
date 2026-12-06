#include "UI/SDSMasterHUDWidget.h"
#include "Inventory/SDSInventoryComponent.h"
#include "Inventory/SDSInventoryItemDataAsset.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Blueprint/WidgetTree.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Interaction/SDSInteractionScannerComponent.h"
#include "Player/SDSPlayerCharacter.h"
#include "Quest/SDSDestinyDoor.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UI/SDSCrosshairInteractionWidget.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

namespace
{
	UTextBlock* CreateHUDText(
		UWidgetTree* Tree,
		const FName& Name,
		int32 FontSize,
		const FLinearColor& Color = FLinearColor::White,
		ESlateVisibility InitialVisibility = ESlateVisibility::HitTestInvisible)
	{
		UTextBlock* TextBlock = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		TextBlock->SetShadowOffset(FVector2D(1.0f, 1.0f));
		TextBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
		TextBlock->SetVisibility(InitialVisibility);

		FSlateFontInfo FontInfo = TextBlock->GetFont();
		FontInfo.Size = FontSize;
		TextBlock->SetFont(FontInfo);
		return TextBlock;
	}

	UImage* CreateHUDIcon(UWidgetTree* Tree, const FName& Name, const TCHAR* TexturePath, float Size)
	{
		UImage* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
		Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		Icon->SetDesiredSizeOverride(FVector2D(Size, Size));
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, TexturePath))
		{
			Icon->SetBrushFromTexture(Tex, false);
		}
		return Icon;
	}

	UBorder* CreateHUDPanel(UWidgetTree* Tree, const FName& Name)
	{
		UBorder* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
		Panel->SetBrushColor(FLinearColor(0.08f, 0.09f, 0.10f, 0.78f));
		Panel->SetPadding(FMargin(12.0f, 8.0f));
		return Panel;
	}
}

TSharedRef<SWidget> USDSMasterHUDWidget::RebuildWidget()
{
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRootCanvas"));
		RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
		WidgetTree->RootWidget = RootCanvas;

		// 1. Center: Embedded Crosshair & Interaction Widget
		CrosshairWidget = WidgetTree->ConstructWidget<USDSCrosshairInteractionWidget>(
			USDSCrosshairInteractionWidget::StaticClass(),
			TEXT("EmbeddedCrosshairWidget"));
		CrosshairWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* CrosshairSlot = RootCanvas->AddChildToCanvas(CrosshairWidget))
		{
			CrosshairSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			CrosshairSlot->SetOffsets(FMargin(0.0f));
		}

		// 2. Top-Left: Objective / Key Status
		UBorder* ObjPanel = CreateHUDPanel(WidgetTree, TEXT("ObjectivePanel"));
		if (UCanvasPanelSlot* ObjSlot = RootCanvas->AddChildToCanvas(ObjPanel))
		{
			ObjSlot->SetAnchors(FAnchors(0.0f, 0.0f));
			ObjSlot->SetAlignment(FVector2D(0.0f, 0.0f));
			ObjSlot->SetPosition(FVector2D(24.0f, 22.0f));
			ObjSlot->SetAutoSize(true);
		}
		UHorizontalBox* ObjRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ObjectiveRow"));
		ObjPanel->SetContent(ObjRow);

		KeyStatusIcon = CreateHUDIcon(WidgetTree, TEXT("KeyStatusIcon"), TEXT("/Game/Art/UI/T_Icon_Key.T_Icon_Key"), 26.0f);
		if (UHorizontalBoxSlot* KeyIconSlot = ObjRow->AddChildToHorizontalBox(KeyStatusIcon))
		{
			KeyIconSlot->SetVerticalAlignment(VAlign_Center);
			KeyIconSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}

		ObjectiveStatusText = CreateHUDText(WidgetTree, TEXT("ObjectiveStatusText"), 18, FLinearColor(0.95f, 0.76f, 0.31f));
		ObjectiveStatusText->SetText(FText::FromString(TEXT("OBJECTIVE: FIND PURGATORY KEY [0/1]")));
		if (UHorizontalBoxSlot* ObjTextSlot = ObjRow->AddChildToHorizontalBox(ObjectiveStatusText))
		{
			ObjTextSlot->SetVerticalAlignment(VAlign_Center);
		}

		// 3. Top-Right: Kill Counter
		UBorder* KillPanel = CreateHUDPanel(WidgetTree, TEXT("KillCounterPanel"));
		if (UCanvasPanelSlot* KillSlot = RootCanvas->AddChildToCanvas(KillPanel))
		{
			KillSlot->SetAnchors(FAnchors(1.0f, 0.0f));
			KillSlot->SetAlignment(FVector2D(1.0f, 0.0f));
			KillSlot->SetPosition(FVector2D(-24.0f, 22.0f));
			KillSlot->SetAutoSize(true);
		}
		UHorizontalBox* KillRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("KillCounterRow"));
		KillPanel->SetContent(KillRow);

		KillCounterIcon = CreateHUDIcon(WidgetTree, TEXT("KillCounterIcon"), TEXT("/Game/Art/UI/T_Icon_Skull.T_Icon_Skull"), 26.0f);
		if (UHorizontalBoxSlot* SkullIconSlot = KillRow->AddChildToHorizontalBox(KillCounterIcon))
		{
			SkullIconSlot->SetVerticalAlignment(VAlign_Center);
			SkullIconSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}

		KillCounterText = CreateHUDText(WidgetTree, TEXT("KillCounterText"), 20, FLinearColor(0.85f, 0.22f, 0.22f));
		KillCounterText->SetText(FText::FromString(TEXT("KILLS: 0")));
		if (UHorizontalBoxSlot* KillTextSlot = KillRow->AddChildToHorizontalBox(KillCounterText))
		{
			KillTextSlot->SetVerticalAlignment(VAlign_Center);
		}

		// 4. Bottom-Left: Health Bar + Numeric Value
		UBorder* HealthPanel = CreateHUDPanel(WidgetTree, TEXT("HealthPanel"));
		if (UCanvasPanelSlot* HealthSlot = RootCanvas->AddChildToCanvas(HealthPanel))
		{
			HealthSlot->SetAnchors(FAnchors(0.0f, 1.0f));
			HealthSlot->SetAlignment(FVector2D(0.0f, 1.0f));
			HealthSlot->SetPosition(FVector2D(24.0f, -24.0f));
			HealthSlot->SetAutoSize(true);
		}
		UVerticalBox* HealthBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HealthBox"));
		HealthPanel->SetContent(HealthBox);

		UHorizontalBox* HealthHeader = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HealthHeader"));
		HealthBox->AddChildToVerticalBox(HealthHeader);

		HealthIcon = CreateHUDIcon(WidgetTree, TEXT("HealthIcon"), TEXT("/Game/Art/UI/T_Icon_Health.T_Icon_Health"), 24.0f);
		if (UHorizontalBoxSlot* HealthIconSlot = HealthHeader->AddChildToHorizontalBox(HealthIcon))
		{
			HealthIconSlot->SetVerticalAlignment(VAlign_Center);
			HealthIconSlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}

		HealthValueText = CreateHUDText(WidgetTree, TEXT("HealthValueText"), 20, FLinearColor(0.88f, 0.86f, 0.82f));
		HealthValueText->SetText(FText::FromString(TEXT("HP 100 / 100")));
		if (UHorizontalBoxSlot* HealthTextSlot = HealthHeader->AddChildToHorizontalBox(HealthValueText))
		{
			HealthTextSlot->SetVerticalAlignment(VAlign_Center);
		}

		HealthProgressBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HealthProgressBar"));
		HealthProgressBar->SetPercent(1.0f);
		HealthProgressBar->SetFillColorAndOpacity(FLinearColor(0.72f, 0.11f, 0.14f, 1.0f));
		if (UVerticalBoxSlot* BarSlot = HealthBox->AddChildToVerticalBox(HealthProgressBar))
		{
			BarSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		}

		ArchetypeText = CreateHUDText(WidgetTree, TEXT("ArchetypeText"), 13, FLinearColor(0.78f, 0.82f, 0.88f));
		ArchetypeText->SetText(FText::FromString(TEXT("ARCHETYPE: DEFAULT")));
		if (UVerticalBoxSlot* ArchSlot = HealthBox->AddChildToVerticalBox(ArchetypeText))
		{
			ArchSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		}

		// 5. Bottom-Right: Weapon Name + Clip/Reserve + Reload State
		UBorder* WeaponPanel = CreateHUDPanel(WidgetTree, TEXT("WeaponPanel"));
		if (UCanvasPanelSlot* WeaponSlot = RootCanvas->AddChildToCanvas(WeaponPanel))
		{
			WeaponSlot->SetAnchors(FAnchors(1.0f, 1.0f));
			WeaponSlot->SetAlignment(FVector2D(1.0f, 1.0f));
			WeaponSlot->SetPosition(FVector2D(-24.0f, -24.0f));
			WeaponSlot->SetAutoSize(true);
		}
		UVerticalBox* WeaponBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WeaponBox"));
		WeaponPanel->SetContent(WeaponBox);

		WeaponNameText = CreateHUDText(WidgetTree, TEXT("WeaponNameText"), 16, FLinearColor(0.8f, 0.85f, 0.9f));
		WeaponNameText->SetText(FText::FromString(TEXT("UNARMED")));
		WeaponNameText->SetJustification(ETextJustify::Right);
		WeaponBox->AddChildToVerticalBox(WeaponNameText);

		AmmoCountText = CreateHUDText(WidgetTree, TEXT("AmmoCountText"), 28, FLinearColor::White);
		AmmoCountText->SetText(FText::FromString(TEXT("0 / 0")));
		AmmoCountText->SetJustification(ETextJustify::Right);
		WeaponBox->AddChildToVerticalBox(AmmoCountText);

		ReloadStateText = CreateHUDText(WidgetTree, TEXT("ReloadStateText"), 15, FLinearColor(1.0f, 0.75f, 0.2f), ESlateVisibility::Collapsed);
		ReloadStateText->SetText(FText::FromString(TEXT("RELOADING...")));
		ReloadStateText->SetJustification(ETextJustify::Right);
		WeaponBox->AddChildToVerticalBox(ReloadStateText);

		// 6. Collapsed-by-default extensibility hooks
		SideArmSlotHookText = CreateHUDText(WidgetTree, TEXT("SideArmSlotHookText"), 14, FLinearColor::White, ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* SideArmSlot = RootCanvas->AddChildToCanvas(SideArmSlotHookText))
		{
			SideArmSlot->SetAnchors(FAnchors(1.0f, 1.0f));
			SideArmSlot->SetAlignment(FVector2D(1.0f, 1.0f));
			SideArmSlot->SetPosition(FVector2D(-32.0f, -120.0f));
			SideArmSlot->SetAutoSize(true);
		}

		InventoryItemSlotHookText = CreateHUDText(WidgetTree, TEXT("InventoryItemSlotHookText"), 14, FLinearColor::White, ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* InvSlot = RootCanvas->AddChildToCanvas(InventoryItemSlotHookText))
		{
			InvSlot->SetAnchors(FAnchors(0.0f, 1.0f));
			InvSlot->SetAlignment(FVector2D(0.0f, 1.0f));
			InvSlot->SetPosition(FVector2D(32.0f, -100.0f));
			InvSlot->SetAutoSize(true);
		}

		AlertToastHookText = CreateHUDText(WidgetTree, TEXT("AlertToastHookText"), 18, FLinearColor(1.0f, 0.85f, 0.2f), ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* ToastSlot = RootCanvas->AddChildToCanvas(AlertToastHookText))
		{
			ToastSlot->SetAnchors(FAnchors(0.5f, 0.15f));
			ToastSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			ToastSlot->SetPosition(FVector2D::ZeroVector);
			ToastSlot->SetAutoSize(true);
		}

		SurvivalTimerHookText = CreateHUDText(WidgetTree, TEXT("SurvivalTimerHookText"), 18, FLinearColor::White, ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* TimerSlot = RootCanvas->AddChildToCanvas(SurvivalTimerHookText))
		{
			TimerSlot->SetAnchors(FAnchors(0.5f, 0.0f));
			TimerSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			TimerSlot->SetPosition(FVector2D(0.0f, 28.0f));
			TimerSlot->SetAutoSize(true);
		}
	}

	return Super::RebuildWidget();
}

void USDSMasterHUDWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AlertToastTimerHandle);
	}

	if (BoundScannerComp.IsValid())
	{
		BoundScannerComp->OnInteractionFeedback.RemoveDynamic(this, &USDSMasterHUDWidget::HandleInteractionFeedback);
		BoundScannerComp.Reset();
	}

	if (BoundAttributeSet.IsValid())
	{
		BoundAttributeSet->OnHealthChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleHealthChanged);
	}

	if (BoundPlayerCharacter.IsValid())
	{
		BoundPlayerCharacter->OnArchetypeApplied.RemoveDynamic(this, &USDSMasterHUDWidget::HandleArchetypeApplied);
		BoundPlayerCharacter.Reset();
	}

	if (BoundWeaponComp.IsValid())
	{
		BoundWeaponComp->OnAmmoChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleAmmoChanged);
		BoundWeaponComp->OnActiveWeaponChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleActiveWeaponChanged);
		BoundWeaponComp->OnReloadStateChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleReloadStateChanged);
	}

	if (BoundGameMode.IsValid())
	{
		BoundGameMode->OnKillCountChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleKillCountChanged);
	}

	if (BoundDestinyDoor.IsValid())
	{
		BoundDestinyDoor->OnSurvivalTimerUpdated.RemoveDynamic(this, &USDSMasterHUDWidget::HandleSurvivalTimerUpdated);
		BoundDestinyDoor.Reset();
	}

	if (BoundASC.IsValid() && KeyTagDelegateHandle.IsValid())
	{
		BoundASC->RegisterGameplayTagEvent(SDSGameplayTags::Item_Key_0001, EGameplayTagEventType::NewOrRemoved)
			.Remove(KeyTagDelegateHandle);
		KeyTagDelegateHandle.Reset();
	}

	Super::NativeDestruct();
}

void USDSMasterHUDWidget::ShowAlertToast(const FText& Message, const FLinearColor& Color, float DurationSeconds)
{
	if (!AlertToastHookText)
	{
		return;
	}

	AlertToastHookText->SetText(Message);
	AlertToastHookText->SetColorAndOpacity(FSlateColor(Color));
	AlertToastHookText->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AlertToastTimerHandle);
		if (!Message.IsEmpty() && DurationSeconds > 0.0f)
		{
			TWeakObjectPtr<USDSMasterHUDWidget> WeakThis(this);
			World->GetTimerManager().SetTimer(
				AlertToastTimerHandle,
				[WeakThis]()
				{
					if (WeakThis.IsValid() && WeakThis->AlertToastHookText)
					{
						WeakThis->AlertToastHookText->SetText(FText::GetEmpty());
						WeakThis->AlertToastHookText->SetVisibility(ESlateVisibility::Collapsed);
					}
				},
				DurationSeconds,
				false);
		}
	}
}

void USDSMasterHUDWidget::HandleInteractionFeedback(const FText& FeedbackText)
{
	ShowAlertToast(FeedbackText, FLinearColor(1.0f, 0.25f, 0.25f, 1.0f), 3.0f);
}

void USDSMasterHUDWidget::BindToPlayer(ASDSPlayerCharacter* InPlayer)
{
	// Unbind previous
	if (BoundAttributeSet.IsValid())
	{
		BoundAttributeSet->OnHealthChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleHealthChanged);
		BoundAttributeSet.Reset();
	}
	if (BoundWeaponComp.IsValid())
	{
		BoundWeaponComp->OnAmmoChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleAmmoChanged);
		BoundWeaponComp->OnActiveWeaponChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleActiveWeaponChanged);
		BoundWeaponComp->OnReloadStateChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleReloadStateChanged);
		BoundWeaponComp.Reset();
	}
	if (BoundGameMode.IsValid())
	{
		BoundGameMode->OnKillCountChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleKillCountChanged);
		BoundGameMode.Reset();
	}
	if (BoundASC.IsValid() && KeyTagDelegateHandle.IsValid())
	{
		BoundASC->RegisterGameplayTagEvent(SDSGameplayTags::Item_Key_0001, EGameplayTagEventType::NewOrRemoved)
			.Remove(KeyTagDelegateHandle);
		KeyTagDelegateHandle.Reset();
		BoundASC.Reset();
	}

	if (BoundScannerComp.IsValid())
	{
		BoundScannerComp->OnInteractionFeedback.RemoveDynamic(this, &USDSMasterHUDWidget::HandleInteractionFeedback);
		BoundScannerComp.Reset();
	}

	if (BoundDestinyDoor.IsValid())
	{
		BoundDestinyDoor->OnSurvivalTimerUpdated.RemoveDynamic(this, &USDSMasterHUDWidget::HandleSurvivalTimerUpdated);
		BoundDestinyDoor.Reset();
	}

	if (BoundPlayerCharacter.IsValid())
	{
		BoundPlayerCharacter->OnArchetypeApplied.RemoveDynamic(this, &USDSMasterHUDWidget::HandleArchetypeApplied);
		BoundPlayerCharacter.Reset();
	}

	if (!InPlayer)
	{
		return;
	}

	BoundPlayerCharacter = InPlayer;
	InPlayer->OnArchetypeApplied.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleArchetypeApplied);
	UpdateArchetypeDisplay(InPlayer->GetActiveArchetype());

	if (UWorld* World = InPlayer->GetWorld())
	{
		for (TActorIterator<ASDSDestinyDoor> It(World); It; ++It)
		{
			if (ASDSDestinyDoor* Door = *It)
			{
				BoundDestinyDoor = Door;
				Door->OnSurvivalTimerUpdated.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleSurvivalTimerUpdated);
				const float Remaining = Door->GetSurvivalTimerRemainingSeconds();
				if (Remaining >= 0.0f)
				{
					UpdateSurvivalTimerDisplay(Remaining, Remaining <= 0.0f);
				}
				break;
			}
		}
	}

	if (USDSInteractionScannerComponent* ScannerComp = InPlayer->GetInteractionScannerComponent())
	{
		BoundScannerComp = ScannerComp;
		ScannerComp->OnInteractionFeedback.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleInteractionFeedback);
	}

	if (CrosshairWidget)
	{
		CrosshairWidget->BindToScanner(InPlayer->GetInteractionScannerComponent());
	}

	// Bind Health & Key tag via ASC / AttributeSet
	if (UAbilitySystemComponent* ASC = InPlayer->GetAbilitySystemComponent())
	{
		BoundASC = ASC;

		if (USDSAttributeSet* AttrSet = const_cast<USDSAttributeSet*>(ASC->GetSet<USDSAttributeSet>()))
		{
			BoundAttributeSet = AttrSet;
			AttrSet->OnHealthChanged.AddDynamic(this, &USDSMasterHUDWidget::HandleHealthChanged);
			UpdateHealthDisplay(AttrSet->GetHealth(), AttrSet->GetMaxHealth());
		}

		KeyTagDelegateHandle = ASC->RegisterGameplayTagEvent(
			SDSGameplayTags::Item_Key_0001,
			EGameplayTagEventType::NewOrRemoved
		).AddUObject(this, &USDSMasterHUDWidget::HandleKeyTagChanged);

		UpdateObjectiveDisplay(ASC->HasMatchingGameplayTag(SDSGameplayTags::Item_Key_0001));
	}

	// Bind Weapon Equipment
	if (USDSWeaponEquipmentComponent* WeaponComp = InPlayer->GetWeaponEquipmentComponent())
	{
		BoundWeaponComp = WeaponComp;
		WeaponComp->OnAmmoChanged.AddDynamic(this, &USDSMasterHUDWidget::HandleAmmoChanged);
		WeaponComp->OnActiveWeaponChanged.AddDynamic(this, &USDSMasterHUDWidget::HandleActiveWeaponChanged);
		WeaponComp->OnReloadStateChanged.AddDynamic(this, &USDSMasterHUDWidget::HandleReloadStateChanged);

		if (USDSWeaponDataAsset* ActiveWeapon = WeaponComp->GetActiveWeaponData())
		{
			if (WeaponNameText)
			{
				WeaponNameText->SetText(ActiveWeapon->WeaponName);
			}
		}
		UpdateAmmoDisplay(WeaponComp->GetCurrentClipAmmo(), WeaponComp->GetCurrentReserveAmmo());
		UpdateWeaponSlotDisplays();
		HandleReloadStateChanged(WeaponComp->IsReloading(), 0.0f);
	}

	// Bind Inventory Component
	if (BoundInventoryComp.IsValid())
	{
		BoundInventoryComp->OnCurrentObjectChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleCurrentObjectChanged);
		BoundInventoryComp.Reset();
	}
	if (USDSInventoryComponent* InvComp = InPlayer->GetInventoryComponent())
	{
		BoundInventoryComp = InvComp;
		InvComp->OnCurrentObjectChanged.AddDynamic(this, &USDSMasterHUDWidget::HandleCurrentObjectChanged);
		UpdateCurrentObjectDisplay(
			InvComp->GetCurrentEquippedObject(),
			InvComp->GetCurrentEquippedIndex(),
			InvComp->GetStoredItems().Num());
	}
	else
	{
		UpdateCurrentObjectDisplay(nullptr, INDEX_NONE, 0);
	}

	// Bind GameMode Kill Counter
	if (UWorld* World = GetWorld())
	{
		if (ASuperDeadlyShooterGameModeBase* GM = World->GetAuthGameMode<ASuperDeadlyShooterGameModeBase>())
		{
			BoundGameMode = GM;
			GM->OnKillCountChanged.AddDynamic(this, &USDSMasterHUDWidget::HandleKillCountChanged);
			UpdateKillCounterDisplay(GM->GetEnemyKillCount());
		}
	}
}

void USDSMasterHUDWidget::HandleHealthChanged(float OldValue, float NewValue, float MaxHealth)
{
	UpdateHealthDisplay(NewValue, MaxHealth);
}

void USDSMasterHUDWidget::HandleArchetypeApplied(USDSCharacterArchetypeDataAsset* AppliedArchetype)
{
	UpdateArchetypeDisplay(AppliedArchetype);
}

void USDSMasterHUDWidget::UpdateArchetypeDisplay(const USDSCharacterArchetypeDataAsset* Archetype)
{
	if (!ArchetypeText)
	{
		return;
	}

	if (!Archetype)
	{
		ArchetypeText->SetText(FText::FromString(TEXT("ARCHETYPE: DEFAULT")));
		return;
	}

	const FString UpperName = Archetype->ArchetypeName.ToString().ToUpper();
	ArchetypeText->SetText(FText::FromString(FString::Printf(
		TEXT("ARCHETYPE: %s  |  SPD %d  |  MEL %d"),
		*UpperName,
		FMath::RoundToInt(Archetype->MoveSpeed),
		FMath::RoundToInt(Archetype->BaseMeleeDamage))));
}

void USDSMasterHUDWidget::HandleAmmoChanged(FGameplayTag SlotTag, int32 CurrentClip, int32 CurrentReserve, int32 ClipSize)
{
	if (BoundWeaponComp.IsValid() && SlotTag == BoundWeaponComp->GetActiveSlotTag())
	{
		UpdateAmmoDisplay(CurrentClip, CurrentReserve);
	}
	UpdateWeaponSlotDisplays();
}

void USDSMasterHUDWidget::HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData)
{
	UpdateWeaponSlotDisplays();

	if (BoundWeaponComp.IsValid())
	{
		UpdateAmmoDisplay(BoundWeaponComp->GetCurrentClipAmmo(), BoundWeaponComp->GetCurrentReserveAmmo());
	}
}

void USDSMasterHUDWidget::HandleReloadStateChanged(bool bIsReloading, float ReloadDuration)
{
	if (ReloadStateText)
	{
		ReloadStateText->SetVisibility(bIsReloading ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void USDSMasterHUDWidget::HandleKillCountChanged(int32 NewKillCount)
{
	UpdateKillCounterDisplay(NewKillCount);
}

void USDSMasterHUDWidget::HandleKeyTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	UpdateObjectiveDisplay(NewCount > 0);
}

void USDSMasterHUDWidget::HandleCurrentObjectChanged(USDSInventoryItemDataAsset* NewItem, int32 NewIndex, int32 TotalCount)
{
	UpdateCurrentObjectDisplay(NewItem, NewIndex, TotalCount);
}

void USDSMasterHUDWidget::UpdateCurrentObjectDisplay(USDSInventoryItemDataAsset* NewItem, int32 NewIndex, int32 TotalCount)
{
	if (!InventoryItemSlotHookText)
	{
		return;
	}

	InventoryItemSlotHookText->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (NewItem && TotalCount > 0 && NewIndex >= 0)
	{
		InventoryItemSlotHookText->SetText(FText::FromString(FString::Printf(
			TEXT("[Q] OBJECT: %s (%d/%d)"),
			*NewItem->ItemName.ToString(),
			NewIndex + 1,
			TotalCount)));
	}
	else
	{
		InventoryItemSlotHookText->SetText(FText::FromString(TEXT("[Q] OBJECT: NONE")));
	}
}

void USDSMasterHUDWidget::UpdateHealthDisplay(float CurrentHealth, float MaxHealth)
{
	const float SafeMax = FMath::Max(1.0f, MaxHealth);
	const float Percent = FMath::Clamp(CurrentHealth / SafeMax, 0.0f, 1.0f);

	if (HealthProgressBar)
	{
		HealthProgressBar->SetPercent(Percent);
		const FLinearColor BarColor = Percent > 0.35f
			? FLinearColor(0.72f, 0.11f, 0.14f, 1.0f)
			: FLinearColor(0.95f, 0.22f, 0.15f, 1.0f);
		HealthProgressBar->SetFillColorAndOpacity(BarColor);
	}

	if (HealthValueText)
	{
		HealthValueText->SetText(FText::FromString(FString::Printf(
			TEXT("HP %d / %d"),
			FMath::RoundToInt(CurrentHealth),
			FMath::RoundToInt(SafeMax))));
	}
}

void USDSMasterHUDWidget::UpdateAmmoDisplay(int32 CurrentClip, int32 CurrentReserve)
{
	if (AmmoCountText)
	{
		AmmoCountText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CurrentClip, CurrentReserve)));
	}
}

void USDSMasterHUDWidget::UpdateWeaponSlotDisplays()
{
	if (!BoundWeaponComp.IsValid())
	{
		return;
	}

	const FGameplayTag ActiveSlot = BoundWeaponComp->GetActiveSlotTag();
	const bool bIsSideArmActive = (ActiveSlot == SDSGameplayTags::Weapon_Slot_SideArm);

	if (WeaponNameText)
	{
		if (const USDSWeaponDataAsset* ActiveWeapon = BoundWeaponComp->GetActiveWeaponData())
		{
			const TCHAR* SlotPrefix = bIsSideArmActive ? TEXT("[2]") : TEXT("[1]");
			WeaponNameText->SetText(FText::FromString(FString::Printf(TEXT("%s %s"), SlotPrefix, *ActiveWeapon->WeaponName.ToString())));
		}
		else
		{
			WeaponNameText->SetText(FText::FromString(TEXT("UNARMED")));
		}
	}

	if (SideArmSlotHookText)
	{
		const FGameplayTag SecondarySlot = bIsSideArmActive
			? SDSGameplayTags::Weapon_Slot_MainArm
			: SDSGameplayTags::Weapon_Slot_SideArm;
		FSDSWeaponSlotState SecondaryState;
		if (BoundWeaponComp->GetSlotState(SecondarySlot, SecondaryState) && SecondaryState.WeaponData)
		{
			const TCHAR* SecondaryPrefix = bIsSideArmActive ? TEXT("[1]") : TEXT("[2]");
			SideArmSlotHookText->SetText(FText::FromString(FString::Printf(
				TEXT("%s %s: %d / %d"),
				SecondaryPrefix,
				*SecondaryState.WeaponData->WeaponName.ToString(),
				SecondaryState.CurrentClipAmmo,
				SecondaryState.CurrentReserveAmmo)));
			SideArmSlotHookText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.85f, 0.95f)));
			SideArmSlotHookText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			SideArmSlotHookText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void USDSMasterHUDWidget::UpdateObjectiveDisplay(bool bHasKey)
{
	if (ObjectiveStatusText)
	{
		if (bHasKey)
		{
			ObjectiveStatusText->SetText(FText::FromString(TEXT("OBJECTIVE: ESCAPE THROUGH DESTINY DOOR [KEY 1/1]")));
			ObjectiveStatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 1.0f, 0.45f)));
		}
		else
		{
			ObjectiveStatusText->SetText(FText::FromString(TEXT("OBJECTIVE: FIND PURGATORY KEY [0/1]")));
			ObjectiveStatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.85f, 0.35f)));
		}
	}
}

void USDSMasterHUDWidget::UpdateKillCounterDisplay(int32 KillCount)
{
	if (KillCounterText)
	{
		KillCounterText->SetText(FText::FromString(FString::Printf(TEXT("KILLS: %d"), KillCount)));
	}
}

void USDSMasterHUDWidget::HandleSurvivalTimerUpdated(float RemainingSeconds, bool bTimerCompleted)
{
	UpdateSurvivalTimerDisplay(RemainingSeconds, bTimerCompleted);
}

void USDSMasterHUDWidget::UpdateSurvivalTimerDisplay(float RemainingSeconds, bool bTimerCompleted)
{
	if (!SurvivalTimerHookText)
	{
		return;
	}

	SurvivalTimerHookText->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (bTimerCompleted || RemainingSeconds <= 0.0f)
	{
		SurvivalTimerHookText->SetText(FText::FromString(TEXT("SURVIVAL COMPLETE - DOOR UNLOCKED")));
		SurvivalTimerHookText->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 1.0f, 0.45f)));
		return;
	}

	const int32 TotalSeconds = FMath::Max(0, FMath::CeilToInt(RemainingSeconds));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;
	SurvivalTimerHookText->SetText(FText::FromString(FString::Printf(TEXT("SURVIVE: %02d:%02d"), Minutes, Seconds)));
	SurvivalTimerHookText->SetColorAndOpacity(
		TotalSeconds <= 15
			? FSlateColor(FLinearColor(1.0f, 0.45f, 0.25f))
			: FSlateColor(FLinearColor(0.95f, 0.9f, 0.45f)));
}
