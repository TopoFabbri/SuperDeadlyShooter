// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSWeaponDataAsset.h"

#include "Core/SDSGameplayTags.h"
#include "UObject/Package.h"
#include "Weapons/SDSHitscanFireBehavior.h"
#include "Weapons/SDSProjectileFireBehavior.h"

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

USDSWeaponDataAsset* USDSWeaponDataAsset::CreateDefaultGrenadeLauncherPreset(UObject* Outer)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSWeaponDataAsset* Preset = NewObject<USDSWeaponDataAsset>(EffectiveOuter);
	if (Preset)
	{
		Preset->WeaponName = FText::FromString(TEXT("Bouncing Grenade Launcher"));
		Preset->Damage = 80.f;
		Preset->ClipSize = 6;
		Preset->AmmoCapacity = 24;
		Preset->FireRate = 1.2f;
		Preset->bAutomaticFire = false;
		Preset->ReloadDuration = 2.0f;
		Preset->bAutoReloadOnEmpty = true;
		Preset->SlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
		Preset->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Projectile;
		Preset->FireBehavior = NewObject<USDSProjectileFireBehavior>(Preset);
	}
	return Preset;
}

USDSWeaponDataAsset* USDSWeaponDataAsset::CreateDefaultShotgunPreset(UObject* Outer)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSWeaponDataAsset* Preset = NewObject<USDSWeaponDataAsset>(EffectiveOuter);
	if (Preset)
	{
		Preset->WeaponName = FText::FromString(TEXT("Purgatory Shotgun"));
		Preset->Damage = 12.f;
		Preset->ClipSize = 6;
		Preset->AmmoCapacity = 30;
		Preset->FireRate = 1.1f;
		Preset->bAutomaticFire = false;
		Preset->ReloadDuration = 2.2f;
		Preset->bAutoReloadOnEmpty = true;
		Preset->SlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
		Preset->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Trace;

		USDSHitscanFireBehavior* ShotgunFire = NewObject<USDSHitscanFireBehavior>(Preset);
		if (ShotgunFire)
		{
			ShotgunFire->PelletCount = 8;
			ShotgunFire->SpreadAngleDegrees = 6.5f;
			ShotgunFire->MaxRange = 3500.f;
			ShotgunFire->TracerColor = FColor(255, 140, 40);
		}
		Preset->FireBehavior = ShotgunFire;
	}
	return Preset;
}

USDSWeaponDataAsset* USDSWeaponDataAsset::CreateDefaultSideArmPistolPreset(UObject* Outer)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSWeaponDataAsset* Preset = NewObject<USDSWeaponDataAsset>(EffectiveOuter);
	if (Preset)
	{
		Preset->WeaponName = FText::FromString(TEXT("Purgatory Sidearm Pistol"));
		Preset->Damage = 18.f;
		Preset->ClipSize = 8;
		Preset->AmmoCapacity = 48;
		Preset->FireRate = 4.f;
		Preset->bAutomaticFire = false;
		Preset->ReloadDuration = 1.2f;
		Preset->bAutoReloadOnEmpty = true;
		Preset->SlotTag = SDSGameplayTags::Weapon_Slot_SideArm;
		Preset->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Trace;

		USDSHitscanFireBehavior* PistolFire = NewObject<USDSHitscanFireBehavior>(Preset);
		if (PistolFire)
		{
			PistolFire->MaxRange = 6000.f;
			PistolFire->TracerColor = FColor(255, 215, 60);
		}
		Preset->FireBehavior = PistolFire;
	}
	return Preset;
}
