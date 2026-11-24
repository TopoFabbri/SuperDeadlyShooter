#include "Core/SDSDeveloperSettings.h"

USDSDeveloperSettings::USDSDeveloperSettings()
{
	CategoryName = TEXT("Game");
	SectionName = TEXT("Super Deadly Shooter");
}

const USDSDeveloperSettings* USDSDeveloperSettings::Get()
{
	return GetDefault<USDSDeveloperSettings>();
}
