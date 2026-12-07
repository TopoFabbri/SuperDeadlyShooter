#include "UI/SDSMasterHUDWidget.h"

#include "GameFramework/InputDeviceSubsystem.h"
#include "Inventory/SDSInventoryComponent.h"
#include "Inventory/SDSInventoryItemDataAsset.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/SDSAttributeSet.h"
#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Core/SDSGameplayTags.h"
#include "Core/SDSGameUserSettings.h"
#include "EngineUtils.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "Interaction/SDSInteractionScannerComponent.h"
#include "Player/SDSPlayerCharacter.h"
#include "Quest/SDSDestinyDoor.h"
#include "SuperDeadlyShooterGameModeBase.h"
#include "UI/SDSCrosshairInteractionWidget.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"
#include "Weapons/SDSWeaponFireBehavior.h"

void USDSMasterHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleInputHardwareDeviceChanged);
	}

	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleInputHardwareDeviceChanged);
	}
}

void USDSMasterHUDWidget::NativeDestruct()
{
	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleInputHardwareDeviceChanged);
	}

	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleInputHardwareDeviceChanged);
	}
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
		BoundPlayerCharacter->OnAimStateChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleAimStateChanged);
		BoundPlayerCharacter.Reset();
	}

	if (BoundWeaponComp.IsValid())
	{
		BoundWeaponComp->OnAmmoChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleAmmoChanged);
		BoundWeaponComp->OnActiveWeaponChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleActiveWeaponChanged);
		BoundWeaponComp->OnReloadStateChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleReloadStateChanged);
		BoundWeaponComp->OnWeaponFired.RemoveDynamic(this, &USDSMasterHUDWidget::HandleWeaponFired);
	}

	if (BoundInventoryComp.IsValid())
	{
		BoundInventoryComp->OnCurrentObjectChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleCurrentObjectChanged);
		BoundInventoryComp.Reset();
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

void USDSMasterHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!FPSText)
	{
		return;
	}

	const USDSGameUserSettings* Settings = Cast<USDSGameUserSettings>(UGameUserSettings::GetGameUserSettings());
	if (!Settings || !Settings->bShowFPS)
	{
		FPSText->SetVisibility(ESlateVisibility::Collapsed);
		FPSAccumulatedTime = 0.0f;
		FPSAccumulatedFrames = 0;
		return;
	}

	FPSText->SetVisibility(ESlateVisibility::HitTestInvisible);
	FPSAccumulatedTime += InDeltaTime;
	++FPSAccumulatedFrames;

	if (FPSAccumulatedTime >= 0.25f)
	{
		const int32 RoundedFPS = FMath::RoundToInt(static_cast<float>(FPSAccumulatedFrames) / FPSAccumulatedTime);
		FPSText->SetText(FText::FromString(FString::Printf(TEXT("FPS: %d"), RoundedFPS)));
		FPSAccumulatedTime = 0.0f;
		FPSAccumulatedFrames = 0;
	}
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

	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleInputHardwareDeviceChanged);
	}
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
		BoundWeaponComp->OnWeaponFired.RemoveDynamic(this, &USDSMasterHUDWidget::HandleWeaponFired);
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
		BoundPlayerCharacter->OnAimStateChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleAimStateChanged);
		BoundPlayerCharacter.Reset();
	}

	if (!InPlayer)
	{
		return;
	}

	BoundPlayerCharacter = InPlayer;
	InPlayer->OnArchetypeApplied.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleArchetypeApplied);
	InPlayer->OnAimStateChanged.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleAimStateChanged);
	UpdateArchetypeDisplay(InPlayer->GetActiveArchetype());
	if (CrosshairWidget)
	{
		CrosshairWidget->SetAimingState(InPlayer->IsAiming());
	}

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
		WeaponComp->OnWeaponFired.AddUniqueDynamic(this, &USDSMasterHUDWidget::HandleWeaponFired);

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
	if (UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		InputDeviceSubsystem->OnInputHardwareDeviceChanged.RemoveDynamic(this, &USDSMasterHUDWidget::HandleInputHardwareDeviceChanged);
	}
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
	LastObjectItem = NewItem;
	LastObjectIndex = NewIndex;
	LastObjectCount = TotalCount;

	LastObjectItem = NewItem;
	LastObjectIndex = NewIndex;
	LastObjectCount = TotalCount;

	if (!InventoryItemSlotHookText)
	{
		return;
	}

	InventoryItemSlotHookText->SetVisibility(ESlateVisibility::HitTestInvisible);

	const TCHAR* ObjectKeyPrefix = IsUsingGamepad() ? TEXT("[LB]") : TEXT("[Q]");
	if (NewItem && TotalCount > 0 && NewIndex >= 0)
	{
		InventoryItemSlotHookText->SetText(FText::FromString(FString::Printf(
			TEXT("%s OBJECT: %s (%d/%d)"),
			ObjectKeyPrefix,
			*NewItem->ItemName.ToString(),
			NewIndex + 1,
			TotalCount)));
	}
	else
	{
		InventoryItemSlotHookText->SetText(FText::FromString(FString::Printf(TEXT("%s OBJECT: NONE"), ObjectKeyPrefix)));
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
	const bool bUsingGamepad = IsUsingGamepad();

	if (WeaponNameText)
	{
		if (const USDSWeaponDataAsset* ActiveWeapon = BoundWeaponComp->GetActiveWeaponData())
		{
			const TCHAR* SlotPrefix = bUsingGamepad ? TEXT("[Y]") : (bIsSideArmActive ? TEXT("[2]") : TEXT("[1]"));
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
			const TCHAR* SecondaryPrefix = bUsingGamepad ? TEXT("[Y]") : (bIsSideArmActive ? TEXT("[1]") : TEXT("[2]"));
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

void USDSMasterHUDWidget::HandleAimStateChanged(bool bIsAiming)
{
	if (CrosshairWidget)
	{
		CrosshairWidget->SetAimingState(bIsAiming);
	}
}

void USDSMasterHUDWidget::HandleWeaponFired(USDSWeaponDataAsset* WeaponData, const FSDSWeaponFireResult& FireResult)
{
	if (CrosshairWidget)
	{
		CrosshairWidget->TriggerFireBloom();
	}
}

void USDSMasterHUDWidget::HandleInputHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId)
{
	UpdateWeaponSlotDisplays();
	UpdateCurrentObjectDisplay(LastObjectItem.Get(), LastObjectIndex, LastObjectCount);
}

bool USDSMasterHUDWidget::IsUsingGamepad() const
{
	if (const UInputDeviceSubsystem* InputDeviceSubsystem = UInputDeviceSubsystem::Get())
	{
		const FPlatformUserId UserId = GetOwningLocalPlayer() ? GetOwningLocalPlayer()->GetPlatformUserId() : PLATFORMUSERID_NONE;
		const FHardwareDeviceIdentifier Device = InputDeviceSubsystem->GetMostRecentlyUsedHardwareDevice(UserId);
		return Device.PrimaryDeviceType == EHardwareDevicePrimaryType::Gamepad;
	}
	return false;
}
