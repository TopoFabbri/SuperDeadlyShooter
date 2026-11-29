#include "Pickups/SDSPickupDataAsset.h"

#include "Core/SDSGameplayTags.h"
#include "Sound/SoundBase.h"

namespace
{
	USDSPickupDataAsset* CreatePickupPreset(
		UObject* Outer,
		const TCHAR* Name,
		const FGameplayTag& TypeTag,
		float Value,
		const FLinearColor& Color,
		const FVector& Scale)
	{
		UObject* ResolvedOuter = Outer ? Outer : GetTransientPackage();
		USDSPickupDataAsset* Preset = NewObject<USDSPickupDataAsset>(ResolvedOuter);
		Preset->PickupName = FText::FromString(Name);
		Preset->PickupTypeTag = TypeTag;
		Preset->Value = Value;
		Preset->DropProbability = 0.5f;
		Preset->ProximityRadius = 140.0f;
		Preset->TintColor = Color;
		Preset->MeshScale = Scale;
		return Preset;
	}
}

USDSPickupDataAsset* USDSPickupDataAsset::CreateDefaultHealthPackPreset(UObject* Outer)
{
	USDSPickupDataAsset* Preset = CreatePickupPreset(
		Outer,
		TEXT("Health Pack"),
		SDSGameplayTags::Pickup_Type_Health,
		50.0f,
		FLinearColor(0.1f, 0.95f, 0.25f, 1.0f),
		FVector(0.5f, 0.5f, 0.35f));
	if (Preset)
	{
		Preset->PickupSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Pickup_Health.SC_Pickup_Health"));
	}
	return Preset;
}

USDSPickupDataAsset* USDSPickupDataAsset::CreateDefaultMainArmAmmoPreset(UObject* Outer)
{
	USDSPickupDataAsset* Preset = CreatePickupPreset(
		Outer,
		TEXT("Main Arm Ammo"),
		SDSGameplayTags::Pickup_Type_Ammo_MainArm,
		15.0f,
		FLinearColor(0.15f, 0.55f, 1.0f, 1.0f),
		FVector(0.45f, 0.35f, 0.45f));
	if (Preset)
	{
		Preset->PickupSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Pickup_Ammo.SC_Pickup_Ammo"));
	}
	return Preset;
}

USDSPickupDataAsset* USDSPickupDataAsset::CreateDefaultSideArmAmmoPreset(UObject* Outer)
{
	USDSPickupDataAsset* Preset = CreatePickupPreset(
		Outer,
		TEXT("Side Arm Ammo"),
		SDSGameplayTags::Pickup_Type_Ammo_SideArm,
		12.0f,
		FLinearColor(0.15f, 0.9f, 0.95f, 1.0f),
		FVector(0.35f, 0.3f, 0.35f));
	if (Preset)
	{
		Preset->PickupSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/Cues/SC_Pickup_Ammo.SC_Pickup_Ammo"));
	}
	return Preset;
}
