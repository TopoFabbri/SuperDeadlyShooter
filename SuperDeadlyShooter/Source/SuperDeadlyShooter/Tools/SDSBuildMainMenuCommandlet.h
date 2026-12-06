#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SDSBuildMainMenuCommandlet.generated.h"

/**
 * Editor-only commandlet that creates and saves /Game/Maps/L_MainMenu
 * with DefaultGameMode set to ASDSMainMenuGameMode.
 */
UCLASS()
class SUPERDEADLYSHOOTER_API USDSBuildMainMenuCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	USDSBuildMainMenuCommandlet();

	virtual int32 Main(const FString& Params) override;
};
