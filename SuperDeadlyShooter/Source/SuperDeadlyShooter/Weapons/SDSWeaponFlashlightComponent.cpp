// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSWeaponFlashlightComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Combat/SDSDamageHandlerComponent.h"
#include "Core/SDSGameplayTags.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Weapons/SDSWeaponDataAsset.h"
#include "Weapons/SDSWeaponEquipmentComponent.h"

USDSWeaponFlashlightComponent::USDSWeaponFlashlightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USDSWeaponFlashlightComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner))
	{
		CachedAbilitySystemComponent = ASI->GetAbilitySystemComponent();
	}
	if (!CachedAbilitySystemComponent.IsValid())
	{
		CachedAbilitySystemComponent = Owner->FindComponentByClass<UAbilitySystemComponent>();
	}

	if (USDSWeaponEquipmentComponent* EquipmentComp = Owner->FindComponentByClass<USDSWeaponEquipmentComponent>())
	{
		CachedEquipmentComponent = EquipmentComp;
		CachedActiveWeapon = EquipmentComp->GetActiveWeaponData();
		EquipmentComp->OnActiveWeaponChanged.AddDynamic(this, &USDSWeaponFlashlightComponent::HandleActiveWeaponChanged);
	}

	if (USDSDamageHandlerComponent* DamageComp = Owner->FindComponentByClass<USDSDamageHandlerComponent>())
	{
		CachedDamageHandlerComponent = DamageComp;
		bIsOwnerDead = DamageComp->IsDead();
		DamageComp->OnCharacterDied.AddDynamic(this, &USDSWeaponFlashlightComponent::HandleCharacterDied);
	}

	EvaluateFlashlightState();
}

void USDSWeaponFlashlightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TurnOffTimerHandle);
	}

	if (USDSWeaponEquipmentComponent* EquipmentComp = CachedEquipmentComponent.Get())
	{
		EquipmentComp->OnActiveWeaponChanged.RemoveDynamic(this, &USDSWeaponFlashlightComponent::HandleActiveWeaponChanged);
	}

	if (USDSDamageHandlerComponent* DamageComp = CachedDamageHandlerComponent.Get())
	{
		DamageComp->OnCharacterDied.RemoveDynamic(this, &USDSWeaponFlashlightComponent::HandleCharacterDied);
	}

	if (bIsFlashlightOn)
	{
		if (UAbilitySystemComponent* ASC = CachedAbilitySystemComponent.Get())
		{
			ASC->RemoveLooseGameplayTag(SDSGameplayTags::State_FlashlightOn);
		}
		bIsFlashlightOn = false;
	}

	ActiveDarkZones.Empty();

	Super::EndPlay(EndPlayReason);
}

void USDSWeaponFlashlightComponent::NotifyEnteredDarkZone(AActor* ZoneSource)
{
	PruneStaleDarkZones();

	if (IsValid(ZoneSource))
	{
		ActiveDarkZones.Add(ZoneSource);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TurnOffTimerHandle);
	}

	EvaluateFlashlightState();
}

void USDSWeaponFlashlightComponent::NotifyExitedDarkZone(AActor* ZoneSource)
{
	if (ZoneSource)
	{
		ActiveDarkZones.Remove(ZoneSource);
	}
	PruneStaleDarkZones();

	if (ActiveDarkZones.Num() == 0 && TurnOffDelaySeconds > 0.f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				TurnOffTimerHandle,
				this,
				&USDSWeaponFlashlightComponent::EvaluateFlashlightState,
				TurnOffDelaySeconds,
				false
			);
			return;
		}
	}

	EvaluateFlashlightState();
}

bool USDSWeaponFlashlightComponent::IsInDarkZone() const
{
	for (const TWeakObjectPtr<AActor>& ZonePtr : ActiveDarkZones)
	{
		if (ZonePtr.IsValid())
		{
			return true;
		}
	}
	return false;
}

void USDSWeaponFlashlightComponent::PruneStaleDarkZones()
{
	for (auto It = ActiveDarkZones.CreateIterator(); It; ++It)
	{
		if (!It->IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void USDSWeaponFlashlightComponent::EvaluateFlashlightState()
{
	PruneStaleDarkZones();

	if (!CachedActiveWeapon && CachedEquipmentComponent.IsValid())
	{
		CachedActiveWeapon = CachedEquipmentComponent->GetActiveWeaponData();
	}

	const bool bDesiredOn = (ActiveDarkZones.Num() > 0)
		&& !bIsOwnerDead
		&& (CachedActiveWeapon != nullptr)
		&& CachedActiveWeapon->FlashlightConfig.bHasFlashlight;

	if (bDesiredOn != bIsFlashlightOn)
	{
		ApplyFlashlightState(bDesiredOn);
	}
}

void USDSWeaponFlashlightComponent::ApplyFlashlightState(bool bNewState)
{
	bIsFlashlightOn = bNewState;

	if (UAbilitySystemComponent* ASC = CachedAbilitySystemComponent.Get())
	{
		if (bIsFlashlightOn)
		{
			ASC->AddLooseGameplayTag(SDSGameplayTags::State_FlashlightOn);
		}
		else
		{
			ASC->RemoveLooseGameplayTag(SDSGameplayTags::State_FlashlightOn);
		}
	}

	USoundBase* SoundToPlay = bIsFlashlightOn ? ToggleOnSound.Get() : ToggleOffSound.Get();
	if (SoundToPlay)
	{
		if (AActor* Owner = GetOwner())
		{
			UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, Owner->GetActorLocation());
		}
	}

	OnFlashlightStateChanged.Broadcast(bIsFlashlightOn);
}

void USDSWeaponFlashlightComponent::HandleActiveWeaponChanged(FGameplayTag NewSlotTag, USDSWeaponDataAsset* NewWeaponData)
{
	CachedActiveWeapon = NewWeaponData;
	EvaluateFlashlightState();
}

void USDSWeaponFlashlightComponent::HandleCharacterDied(AActor* Victim, AActor* Killer, FGameplayTag DamageTypeTag)
{
	bIsOwnerDead = true;
	EvaluateFlashlightState();
}
