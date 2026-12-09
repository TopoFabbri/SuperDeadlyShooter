#include "Core/SDSGameInstance.h"

#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "Core/SDSGameUserSettings.h"
#include "SuperDeadlyShooter.h"

void USDSGameInstance::Init()
{
	Super::Init();

	if (USDSGameUserSettings* Settings = USDSGameUserSettings::GetSDSGameUserSettings())
	{
		Settings->LoadSettings(false);
#if PLATFORM_ANDROID || PLATFORM_IOS
		Settings->ApplyNonResolutionSettings();
#else
		Settings->ApplySettings(false);
#endif
	}
}

USDSCharacterArchetypeDataAsset* USDSGameInstance::GetOrLoadSelectedArchetype()
{
	if (IsValid(SelectedPlayerArchetype))
	{
		return SelectedPlayerArchetype;
	}

	SelectedPlayerArchetype = LoadObject<USDSCharacterArchetypeDataAsset>(nullptr, DefaultPlayerArchetypePath);
	if (!SelectedPlayerArchetype)
	{
		SDS_LOG(Warning, TEXT("USDSGameInstance failed to load default archetype at %s"), DefaultPlayerArchetypePath);
	}
	return SelectedPlayerArchetype;
}

void USDSGameInstance::SetSelectedPlayerArchetype(USDSCharacterArchetypeDataAsset* NewArchetype)
{
	SelectedPlayerArchetype = NewArchetype;
}
