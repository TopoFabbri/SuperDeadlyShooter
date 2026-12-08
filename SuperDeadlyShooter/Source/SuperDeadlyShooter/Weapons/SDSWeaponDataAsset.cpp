// Copyright Epic Games, Inc. All Rights Reserved.

#include "Weapons/SDSWeaponDataAsset.h"

#include "Core/SDSGameplayTags.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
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
		Preset->ADSRecoilMultiplier = 0.25f;
		Preset->FireBehavior = NewObject<USDSHitscanFireBehavior>(Preset);
		Preset->WeaponMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Weapons/SM_Weapon_Rifle.SM_Weapon_Rifle"));
		Preset->FireSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Rifle_Fire.SC_Weapon_Rifle_Fire"));
		Preset->ReloadSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Reload.SC_Weapon_Reload"));
		Preset->EmptySound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Empty.SC_Weapon_Empty"));
		Preset->EquipSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Equip.SC_Weapon_Equip"));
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
		Preset->Damage = 120.f;
		Preset->ClipSize = 6;
		Preset->AmmoCapacity = 24;
		Preset->FireRate = 1.2f;
		Preset->bAutomaticFire = false;
		Preset->ReloadDuration = 2.0f;
		Preset->bAutoReloadOnEmpty = true;
		Preset->SlotTag = SDSGameplayTags::Weapon_Slot_MainArm;
		Preset->DamageTypeTag = SDSGameplayTags::Damage_Type_Ranged_Projectile;

		USDSProjectileFireBehavior* LauncherFire = NewObject<USDSProjectileFireBehavior>(Preset);
		if (LauncherFire)
		{
			LauncherFire->ADSLaunchSpeedMultiplier = 1.6f;
		}
		Preset->FireBehavior = LauncherFire;
		Preset->WeaponMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Weapons/SM_Weapon_GrenadeLauncher.SM_Weapon_GrenadeLauncher"));
		Preset->FireSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Launcher_Fire.SC_Weapon_Launcher_Fire"));
		Preset->ReloadSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Reload.SC_Weapon_Reload"));
		Preset->EmptySound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Empty.SC_Weapon_Empty"));
		Preset->EquipSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Equip.SC_Weapon_Equip"));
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
		Preset->ADSSpreadMultiplier = 0.25f;

		USDSHitscanFireBehavior* ShotgunFire = NewObject<USDSHitscanFireBehavior>(Preset);
		if (ShotgunFire)
		{
			ShotgunFire->PelletCount = 8;
			ShotgunFire->SpreadAngleDegrees = 6.5f;
			ShotgunFire->MaxRange = 3500.f;
			ShotgunFire->ADSMaxRangeMultiplier = 1.4f;
			ShotgunFire->TracerColor = FColor(255, 140, 40);
		}
		Preset->FireBehavior = ShotgunFire;
		Preset->WeaponMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Weapons/SM_Weapon_Shotgun.SM_Weapon_Shotgun"));
		Preset->FireSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Shotgun_Fire.SC_Weapon_Shotgun_Fire"));
		Preset->ReloadSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Reload.SC_Weapon_Reload"));
		Preset->EmptySound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Empty.SC_Weapon_Empty"));
		Preset->EquipSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Equip.SC_Weapon_Equip"));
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
		Preset->ADSSpreadMultiplier = 0.0f;
		Preset->ADSDamageMultiplier = 1.25f;
		Preset->ADSMovementSpeedMultiplier = 0.85f;

		USDSHitscanFireBehavior* PistolFire = NewObject<USDSHitscanFireBehavior>(Preset);
		if (PistolFire)
		{
			PistolFire->MaxRange = 6000.f;
			PistolFire->TracerColor = FColor(255, 215, 60);
		}
		Preset->FireBehavior = PistolFire;
		Preset->WeaponMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Weapons/SM_Weapon_Pistol.SM_Weapon_Pistol"));
		Preset->FireSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Pistol_Fire.SC_Weapon_Pistol_Fire"));
		Preset->ReloadSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Reload.SC_Weapon_Reload"));
		Preset->EmptySound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Empty.SC_Weapon_Empty"));
		Preset->EquipSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Weapon_Equip.SC_Weapon_Equip"));
	}
	return Preset;
}
