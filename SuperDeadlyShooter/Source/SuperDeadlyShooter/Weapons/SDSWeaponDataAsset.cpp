// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSWeaponDataAsset.h"

#include "Core/SDSGameplayTags.h"
#include "UObject/Package.h"
#include "Weapons/SDSHitscanFireBehavior.h"

USDSWeaponDataAsset::USDSWeaponDataAsset()
{
	SlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
	DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Trace;
}

USDSWeaponDataAsset* USDSWeaponDataAsset::CreateDefaultMainRiflePreset(UObject* Outer)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSWeaponDataAsset* Preset = NewObject<USDSWeaponDataAsset>(EffectiveOuter);
	if (Preset)
	{
		Preset->WeaponName = FText::FromString(TEXT("Purgatory Assault Rifle"));
		Preset->Damage = 25.f;
		Preset->ClipSize = 10;
		Preset->AmmoCapacity = 30;
		Preset->FireRate = 5.f;
		Preset->bAutomaticFire = true;
		Preset->ReloadDuration = 1.5f;
		Preset->bAutoReloadOnEmpty = true;
		Preset->SlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
		Preset->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Trace;
		Preset->FireBehavior = NewObject<USDSHitscanFireBehavior>(Preset);
	}
	return Preset;
}
