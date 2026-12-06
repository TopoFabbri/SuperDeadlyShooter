#include "Core/SDSGameInstance.h"

#include "Character/SDSCharacterArchetypeDataAsset.h"
#include "SuperDeadlyShooter.h"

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
