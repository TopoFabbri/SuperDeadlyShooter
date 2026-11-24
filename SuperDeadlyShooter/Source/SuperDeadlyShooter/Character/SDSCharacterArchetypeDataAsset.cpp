// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "UObject/Package.h"

USDSCharacterArchetypeDataAsset* USDSCharacterArchetypeDataAsset::CreateRuntimePreset(
	UObject* Outer,
	const FText& InName,
	float InMaxHealth,
	float InMoveSpeed,
	float InMeleeDamage,
	float InRangedDamage,
	const FLinearColor& InColor)
{
	UObject* EffectiveOuter = Outer ? Outer : GetTransientPackage();
	USDSCharacterArchetypeDataAsset* Preset = NewObject<USDSCharacterArchetypeDataAsset>(EffectiveOuter);
	if (Preset)
	{
		Preset->ArchetypeName = InName;
		Preset->MaxHealth = InMaxHealth;
		Preset->MoveSpeed = InMoveSpeed;
		Preset->BaseMeleeDamage = InMeleeDamage;
		Preset->BaseRangedDamage = InRangedDamage;
		Preset->DebugColor = InColor;
	}
	return Preset;
}
